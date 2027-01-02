#pragma once
#include "skill_archive.h"

namespace SkillUpdates {
inline U64 clockSeconds() {
    FILETIME ft{};
    GetSystemTimeAsFileTime(&ft);
    return ((U64(ft.dwHighDateTime) << 32) | ft.dwLowDateTime) / 10000000ULL;
}
inline bool directoryOK(const S &path) {
    auto a = GetFileAttributesW(path.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) &&
           !(a & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_OFFLINE)) && locationOK(path) &&
           lc(canonicalDir(path)) == lc(path);
}
inline bool ensureFolder(const S &path) {
    return (exists(path) || CreateDirectoryW(path.c_str(), nullptr)) && directoryOK(path);
}
inline bool ordinaryTarget(const S &dir) {
    auto name = leaf(dir);
    if (dir.size() < 12 || !localPath(dir) || !safeSegment(name, true) || name.front() == L'.' ||
        lc(norm(dir)) != lc(dir) || dir.find_first_of(L"\n\t\r") != S::npos)
        return false;
    S base = lc(parent(dir));
    return (leaf(base) == L"skills" || base == lc(home() + L"\\.gemini\\config\\plugins")) &&
           (env(L"ProgramData").empty() || !starts(base, lc(env(L"ProgramData")) + L"\\")) &&
           !has(base, L"\\plugins\\cache\\") && !has(base, L"\\.system\\");
}
inline bool direct(const Entry &e) {
    if (e.builtin || e.multiple || e.src.fixed || !e.src.valid() || !objectId(e.binding, 64) ||
        !ordinaryTarget(parent(e.file)) || exists(parent(e.file) + L"\\.git"))
        return false;
    if (e.plugin)
        return e.loosePlugin && e.app == 1 && lc(leaf(parent(e.file))) == lc(e.id) &&
               lc(parent(parent(e.file))) == lc(home() + L"\\.gemini\\config\\plugins") &&
               leaf(e.file) == L"plugin.json";
    return leaf(e.file) == L"SKILL.md" && lc(leaf(parent(parent(e.file)))) == L"skills";
}
inline bool eligible(const Entry &e) {
    return e.result.state == State::Newer && direct(e) && objectId(e.result.remoteFile, 64) &&
           objectId(e.result.localFile, 64) && validPath(e.result.resolvedPath) &&
           (!e.plugin || ends(e.result.resolvedPath, L"/.antigravity-plugin/plugin.json") ||
            e.result.resolvedPath == L".antigravity-plugin/plugin.json");
}
// An independently installed plugin may predate the first local check. The
// version is only a way to find the original package, never proof of a match.
inline bool pluginTagCandidate(const Entry &e) {
    return e.plugin && eligible(e) && compareVersions(e.result.remote, e.version) == 1;
}
inline bool canCheckOriginal(const Entry &e) {
    return regularFile(e.ledger()) || objectId(e.src.installedCommit) || pluginTagCandidate(e);
}
inline bool automatic(const Entry &e) {
    return !e.project && e.trusted && eligible(e) && canCheckOriginal(e);
}
// Never write backup folders inside a skill. Keep the two directory renames on
// the same volume. For other drives the hidden container has no SKILL.md.
inline S vaultBase(const S &dir, const S &data) {
    return lc(dir.substr(0, 3)) == lc(data.substr(0, 3)) ? data : parent(dir) + L"\\.shiqiao";
}
inline S vault(const S &dir, const S &data, const S &id) {
    return vaultBase(dir, data) + L"\\undo-" + id.substr(0, 24);
}
inline bool validTicket(const S &s) {
    return s.size() >= 8 && s.size() <= 45 && s.find_first_not_of(L"0123456789-") == S::npos;
}
inline S lastReceipt(const Entry &e) {
    return e.dataDir + L"\\last-" + e.binding + L".tsv";
}
inline S backupPath(const Entry &e) {
    if (!objectId(e.binding, 64) || !ordinaryTarget(parent(e.file)))
        return {};
    auto record = readPairs(lastReceipt(e));
    if (record[L"origin"] != e.baselineKey() || !validTicket(record[L"ticket"]))
        return {};
    auto base = vault(parent(e.file), e.dataDir, e.binding) + L"\\" + record[L"ticket"];
    return directoryOK(base) && directoryOK(base + L"\\previous") &&
                   regularFile(base + L"\\previous\\" + leaf(e.file))
               ? base
               : S();
}
inline bool writeBytes(const S &path, const Bytes &b) {
    OwnedHandle f(
        CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!f.valid())
        return false;
    DWORD saved = 0;
    return b.empty() || (WriteFile(f.h, b.data(), DWORD(b.size()), &saved, nullptr) && saved == b.size());
}
inline bool makeSubfolders(const S &base, const S &relative, std::set<S> &created) {
    if (base.size() + relative.size() + 2 >= MAX_PATH || !validPath(relative))
        return false;
    S path = base;
    for (auto &name : split(parent(relative), L'/')) {
        if (name.empty())
            continue;
        path += L"\\" + name;
        if (!created.count(path)) {
            if (!CreateDirectoryW(path.c_str(), nullptr) || !directoryOK(path))
                return false;
            created.insert(path);
        }
    }
    return true;
}
inline S inFolder(const S &base, const S &relative) {
    return base + L"\\" + replace(relative, L"/", L"\\");
}
struct LocalFiles {
    std::map<S, std::pair<DWORD, U64>> files;
    std::set<S> names;
    U64 total = 0;
    int budget = 32000;
    bool scan(const S &root, std::atomic<bool> &cancel, const S &prefix = {}, int depth = 0) {
        if (depth > 14 || cancel || !directoryOK(root))
            return false;
        WIN32_FIND_DATAW f{};
        HANDLE h =
            FindFirstFileExW((root + L"\\*").c_str(), FindExInfoBasic, &f, FindExSearchNameMatch, nullptr, 0);
        if (h == INVALID_HANDLE_VALUE)
            return false;
        bool ok = true;
        do {
            S name = f.cFileName;
            if (name == L"." || name == L"..")
                continue;
            S key = prefix + name;
            if (cancel || --budget < 0 || !safeSegment(name, true) || lc(name) == L".git" ||
                (f.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_OFFLINE)) ||
                !names.insert(lc(key)).second) {
                ok = false;
                break;
            }
            if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                if (!scan(root + L"\\" + name, cancel, key + L"/", depth + 1)) {
                    ok = false;
                    break;
                }
            } else {
                if (f.nFileSizeHigh || f.nFileSizeLow > 24 * 1024 * 1024 ||
                    (total += f.nFileSizeLow) > 256ULL * 1024 * 1024) {
                    ok = false;
                    break;
                }
                auto time = f.ftLastWriteTime;
                files.emplace(key, std::make_pair(f.nFileSizeLow,
                                                  (U64(time.dwHighDateTime) << 32) | time.dwLowDateTime));
            }
        } while (FindNextFileW(h, &f));
        ok = ok && GetLastError() == ERROR_NO_MORE_FILES;
        FindClose(h);
        return ok;
    }
};
// Discard only an incomplete stage created in the current invocation. Never
// follow a link or recurse into an existing user installation or its backup.
inline void discardStage(const S &base, const S &path, int depth = 0) {
    if (depth > 16 || leaf(base) != L"stage" || !validTicket(leaf(parent(base))) ||
        !starts(leaf(parent(parent(base))), L"undo-") || (path != base && !starts(path, base + L"\\")) ||
        !directoryOK(path))
        return;
    WIN32_FIND_DATAW f{};
    HANDLE h = FindFirstFileW((path + L"\\*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do {
        S name = f.cFileName;
        if (name == L"." || name == L".." || (f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
            continue;
        auto child = path + L"\\" + name;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            discardStage(base, child, depth + 1);
        else
            DeleteFileW(child.c_str());
    } while (FindNextFileW(h, &f));
    FindClose(h);
    RemoveDirectoryW(path.c_str());
}
inline bool moveDirectory(const S &from, const S &to) {
    return directoryOK(from) && !exists(to) && MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH);
}
inline S pendingFile(const S &data) {
    return data + L"\\pending.tsv";
}
// If power was lost between the two moves, recover the last complete copy
// before discovery. Never replace a present directory during recovery.
inline bool recover(const S &data) {
    auto file = pendingFile(data);
    if (!exists(file))
        return true;
    if (!regularFile(file) || !directoryOK(data))
        return false;
    auto values = readPairs(file);
    auto dir = values[L"dir"], id = values[L"id"], ticket = values[L"ticket"];
    if (!ordinaryTarget(dir) || !objectId(id, 64) || !validTicket(ticket) || !directoryOK(parent(dir)))
        return false;
    if (!exists(dir)) {
        auto base = vault(dir, data, id) + L"\\" + ticket;
        S previous = base + L"\\previous";
        if (!directoryOK(previous) ||
            !(regularFile(previous + L"\\SKILL.md") || regularFile(previous + L"\\plugin.json")) ||
            !moveDirectory(previous, dir))
            return false;
    }
    if (!directoryOK(dir) || !(regularFile(dir + L"\\SKILL.md") || regularFile(dir + L"\\plugin.json")))
        return false;
    return DeleteFileW(file.c_str()) != 0;
}
} // namespace SkillUpdates
