#pragma once
#include "skill_storage.h"
#include "skill_check.h"

namespace SkillUpdates {
struct Outcome {
    bool ok = false;
    S message, version;
    static Outcome fail(const S &message) { return {false, message, {}}; }
};
inline bool compatiblePlugin(const Bytes &manifest, const Entry &e) {
    auto j = responseJson(manifest);
    if (!starts(j.get(L"$schema").val, L"https://antigravity.google/") || j.get(L"name").val != e.id)
        return false;
    for (auto key :
         {L"hooks", L"mcpServers", L"commands", L"agents", L"lspServers", L"scripts", L"install", L"tools"})
        if (j.obj.count(key))
            return false;
    return true;
}
// Verify the exact bytes checked by the user, including the primary file in
// the archive. Source archives are never invoked as programs.
inline bool archiveFiles(const Archive &zip, const Entry &e, Dict &known, std::atomic<bool> &stop,
                         const S &stage = {}, std::set<S> *created = nullptr) {
    for (auto &file : zip.items) {
        if (stop)
            return false;
        Bytes b;
        if (!zip.unpack(file.second, b))
            return false;
        if (file.first == leaf(e.file)) {
            if (!validUtf8(b))
                return false;
            if (e.plugin) {
                if (!compatiblePlugin(b, e))
                    return false;
            } else if (lc(header(wide(b)).name) != lc(e.id))
                return false;
            if (!stage.empty() && fileDigest(b) != e.result.remoteFile &&
                fileDigest(normalizeLines(b)) != e.result.remoteFile)
                return false;
        }
        auto hash = blobId(b);
        if (hash.empty())
            return false;
        known[file.first] = hash;
        if (!stage.empty() && (!created || !makeSubfolders(stage, file.first, *created) ||
                               !writeBytes(inFolder(stage, file.first), b)))
            return false;
    }
    return !known.empty() && known.count(leaf(e.file));
}
inline bool validateOldFiles(const S &root, const Dict &old, std::atomic<bool> &cancel, S &error) {
    if (old.empty())
        return false;
    for (auto &file : old) {
        Bytes data;
        if (cancel)
            return false;
        if (!installPath(file.first) || !objectId(file.second) ||
            !fileBytes(inFolder(root, file.first), data, 24 * 1024 * 1024) || !sameBlob(data, file.second)) {
            error = L"已保护本机改动或缺失文件，未替换。请核对 " + file.first;
            return false;
        }
    }
    return true;
}
struct Transaction {
    S dir, data, id, base, ticket, stage;
    bool staged = false;
    explicit Transaction(const Entry &e) : dir(parent(e.file)), data(e.dataDir), id(e.binding) {}
    ~Transaction() {
        if (staged)
            discardStage(stage, stage);
        if (!base.empty())
            RemoveDirectoryW(base.c_str()); // only if empty
    }
    bool begin(const Entry &e) {
        if (!direct(e) || !directoryOK(dir) || !directoryOK(parent(dir)) || !ensureFolder(data) ||
            !recover(data) || !ensureFolder(vaultBase(dir, data)) || !ensureFolder(vault(dir, data, id)))
            return false;
        static std::atomic<unsigned> sequence{0};
        ticket = std::to_wstring(clockSeconds()) + L"-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                 std::to_wstring(++sequence);
        S next = vault(dir, data, id) + L"\\" + ticket;
        if (!CreateDirectoryW(next.c_str(), nullptr) || !directoryOK(next))
            return false;
        base = next;
        return true;
    }
    bool prepare() {
        stage = base + L"\\stage";
        staged = CreateDirectoryW(stage.c_str(), nullptr) && directoryOK(stage);
        return staged;
    }
    // The journal is durable before moving anything. Old files stay together,
    // so an interrupted download, locked file or move cannot mix two releases.
    bool exchange(const Entry &e, const S &ready, const Dict &verified) {
        if (!directoryOK(ready) || !regularFile(ready + L"\\" + leaf(e.file)) || !directoryOK(dir) ||
            !directoryOK(base) || !ordinaryTarget(dir))
            return false;
        auto previous = base + L"\\previous", pending = pendingFile(data);
        auto before = readPairs(e.ledger());
        auto receipt = lastReceipt(e);
        auto last = readPairs(receipt);
        if (!writePairs(base + L"\\before.tsv", before) || !writePairs(base + L"\\after.tsv", verified) ||
            !writePairs(pending, {{L"dir", dir}, {L"id", id}, {L"ticket", ticket}}))
            return false;
        Dict record = {{L"origin", e.baselineKey()}, {L"ticket", ticket}};
        if (!moveDirectory(dir, previous)) {
            DeleteFileW(pending.c_str());
            return false;
        }
        if (!moveDirectory(ready, dir)) {
            if (moveDirectory(previous, dir))
                DeleteFileW(pending.c_str());
            return false;
        }
        staged = false;
        if (!writePairs(e.ledger(), verified) || !writePairs(receipt, record)) {
            if (moveDirectory(dir, base + L"\\rejected") && moveDirectory(previous, dir)) {
                writePairs(e.ledger(), before);
                writePairs(receipt, last);
                DeleteFileW(pending.c_str());
            }
            return false;
        }
        DeleteFileW(pending.c_str());
        return true;
    }
};
inline OwnedHandle archiveTemp(const S &base, const S &name) {
    return OwnedHandle(
        CreateFileW((base + L"\\" + name).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                    FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE | FILE_FLAG_RANDOM_ACCESS, nullptr));
}
template <class Transport> struct Installer {
    Transport &http;
    explicit Installer(Transport &client) : http(client) {}
    Outcome restore(const Entry &e) {
        auto old = backupPath(e);
        if (old.empty())
            return Outcome::fail(L"没有找到可恢复的备份。");
        Transaction tx(e);
        if (!tx.begin(e))
            return Outcome::fail(L"无法创建回退目录，请检查路径与权限。");
        LocalFiles files;
        if (!files.scan(tx.dir, http.cancel))
            return Outcome::fail(L"目录含链接或不可读文件，已跳过回退。");
        S error;
        auto after = readPairs(old + L"\\after.tsv");
        if (after.empty() || !validateOldFiles(tx.dir, after, http.cancel, error))
            return Outcome::fail(error.empty() ? L"无法校验当前版本，未回退。" : error);
        auto before = readPairs(old + L"\\before.tsv");
        const auto previous = old + L"\\previous";
        LocalFiles original;
        if (before.empty() || !original.scan(previous, http.cancel) ||
            !validateOldFiles(previous, before, http.cancel, error))
            return Outcome::fail(L"备份与原始记录不符，未回退。");
        // Only exchange if user additions have also remained identical. A note
        // added or edited since installation must not vanish from the active copy.
        for (const auto &file : files.files) {
            if (after.count(file.first))
                continue;
            auto prior = original.files.find(file.first);
            if (http.cancel || prior == original.files.end() || prior->second.first != file.second.first ||
                !Copies::sameFile(inFolder(tx.dir, file.first), inFolder(previous, file.first),
                                  file.second.first))
                return Outcome::fail(L"升级后新增或修改了本机文件，已保留当前版本。请核对 " + file.first);
        }
        for (auto &file : original.files)
            if (!before.count(file.first) && !files.files.count(file.first))
                return Outcome::fail(L"升级后删除了本机附加文件，请核对 " + file.first);
        // Persist the revocation before the exchange. A crash cannot silently
        // re-enable an automatic update that the user just rolled back.
        auto trustFile = parent(e.dataDir) + L"\\skill-trust.tsv";
        auto trust = readPairs(trustFile);
        if (trust.erase(e.baselineKey()) && !writePairs(trustFile, trust))
            return Outcome::fail(L"无法停用此项的自动更新，已取消回退。");
        if (http.cancel || !tx.exchange(e, old + L"\\previous", before))
            return Outcome::fail(L"无法回退，请关闭占用技能的程序后重试。");
        return {true, L"已回退到上个版本。重新开启对应应用或会话后生效。", {}};
    }
    Outcome apply(const Entry &e, bool unattended) {
        auto &stop = http.cancel;
        if (stop || !eligible(e) || (unattended && !automatic(e)))
            return Outcome::fail(L"此项当前不能直接更新，请重新检查。");
        Transaction tx(e);
        if (!tx.begin(e))
            return Outcome::fail(L"目录包含链接、不可写或有未恢复的更新，未替换。");
        Bytes primary;
        if (!fileBytes(e.file, primary, 1048576) || fileDigest(primary) != e.result.localFile)
            return Outcome::fail(L"本机文件在检查后有改动，未替换。请重新检查。");
        LocalFiles local;
        if (!local.scan(tx.dir, stop))
            return Outcome::fail(L"本机目录含链接、不支持的文件或超出检查上限。");
        Dict old = readPairs(e.ledger());
        const bool hadLedger = !old.empty();
        bool pinned = objectId(e.src.installedCommit);
        bool tryTag = pluginTagCandidate(e) ||
                      (!unattended && !e.plugin && local.files.size() > 1 &&
                       compareVersions(e.result.remote, e.version) == 1);
        if (old.empty() && (pinned || tryTag)) {
            // Prefer an installation commit. Otherwise verify the author's tagged
            // release against every original file before fetching the new package.
            auto before = archiveTemp(tx.base, L"prior.zip");
            Origin prior = e.src;
            prior.ref = pinned ? e.src.installedCommit : L"v" + plainVersion(e.version);
            if (!before.valid())
                return Outcome::fail(failure(-4));
            int status = http.download(prior, before.h, !pinned);
            // A 404 writes no response body. Only try a second spelling if the
            // first tag does not exist, never on a mismatch or a transport error.
            if (!pinned && status == 404 && !stop) {
                prior.ref = plainVersion(e.version);
                status = http.download(prior, before.h, true);
            }
            if (status != 200)
                return Outcome::fail(status == 404 ? L"缺少原始版本，无法核对本机改动，已跳过。"
                                                   : failure(status));
            Archive original(before.h);
            if (!original.open(e.result.resolvedPath, e.plugin, stop) ||
                (pinned && original.commit != prior.ref) || !archiveFiles(original, e, old, stop))
                return Outcome::fail(L"原始安装记录无法验证，已保留现有版本。");
        }
        if (old.empty() && !unattended && !e.plugin && local.files.size() == 1 &&
            compareVersions(e.result.remote, e.version) == 1) {
            // A single-file skill may have an explicit numeric version but no receipt.
            // The manual confirmation and exact pre-check fingerprint are required.
            old[leaf(e.file)] = blobId(primary);
        }
        if (!old.count(leaf(e.file)))
            return Outcome::fail(L"缺少完整的原版记录，无法排除本机改动。请先核对来源。");
        S error;
        if (!validateOldFiles(tx.dir, old, stop, error))
            return Outcome::fail(error.empty() ? failure(-3) : error);
        if (!hadLedger && !writePairs(e.ledger(), old))
            return Outcome::fail(failure(-4));
        auto tmp = archiveTemp(tx.base, L"source.zip");
        if (!tmp.valid())
            return Outcome::fail(failure(-4));
        int status = http.download(e.src, tmp.h);
        if (status != 200)
            return Outcome::fail(failure(status));
        Archive zip(tmp.h);
        if (!zip.open(e.result.resolvedPath, e.plugin, stop))
            return Outcome::fail(stop ? failure(-3) : L"更新包结构或大小不符合要求，未替换。");
        if (!tx.prepare())
            return Outcome::fail(failure(-4));
        Dict installed;
        std::set<S> made;
        if (!archiveFiles(zip, e, installed, stop, tx.stage, &made) ||
            (!e.result.fileSet.empty() && setDigest(installed) != e.result.fileSet))
            return Outcome::fail(stop ? failure(-3) : L"更新包与检查结果不符或未写入完整，请重新检查。");
        // Keep user additions verbatim. A new upstream file that would collide with
        // a local-only file is a conflict, even if it has a different case.
        for (auto &file : local.files) {
            if (stop)
                return Outcome::fail(failure(-3));
            if (old.count(file.first))
                continue;
            if (!makeSubfolders(tx.stage, file.first, made) ||
                !CopyFileW(inFolder(tx.dir, file.first).c_str(), inFolder(tx.stage, file.first).c_str(),
                           TRUE))
                return Outcome::fail(L"无法保留本机附加文件，已取消更新。请核对 " + file.first);
        }
        LocalFiles latest;
        if (stop || !latest.scan(tx.dir, stop) || local.files != latest.files || latest.names != local.names)
            return Outcome::fail(stop ? failure(-3) : L"准备更新时本机目录有变化，请重新检查。");
        if (stop || !tx.exchange(e, tx.stage, installed))
            return Outcome::fail(stop ? failure(-3) : L"无法切换版本，请关闭占用文件的程序后重试。");
        return {true, L"已更新，旧版可回退。重新开启对应应用或会话后生效。", e.result.remote};
    }
};
} // namespace SkillUpdates
