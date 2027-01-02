#pragma once
#include "skill_http.h"

// Only public GitHub GETs. Nothing in this file installs, executes or overwrites a skill.
namespace SkillUpdates {
inline Result problem(const S &why) {
    Result r;
    r.state = State::Failed;
    r.reason = why;
    return r;
}
inline Json responseJson(const Bytes &body) {
    if (!validUtf8(body))
        return {};
    S text = trim(wide(body));
    if (text.size() < 2 || text.front() != L'{' || text.back() != L'}')
        return {};
    return Reader(text).parse();
}
struct Tree {
    int status = 0;
    S root;
    Dict files, dirs;
    static Tree read(const Response &response, const S &dir = {}) {
        Tree t;
        t.status = response.status;
        if (response.status != 200)
            return t;
        auto j = responseJson(response.body);
        const auto &items = j.get(L"tree").arr;
        if (j.get(L"truncated").val != L"false" || !objectId(j.get(L"sha").val) || items.empty() ||
            items.size() > 6500) {
            t.status = -2;
            return t;
        }
        t.root = lc(j.get(L"sha").val);
        if (!dir.empty())
            t.dirs.emplace(dir, t.root);
        for (auto &item : items) {
            auto path = item.get(L"path").val;
            if (!dir.empty() && !path.empty())
                path = dir + L"/" + path;
            const auto &sha = item.get(L"sha").val;
            const auto &type = item.get(L"type").val, &mode = item.get(L"mode").val;
            if (path.empty() || !objectId(sha) || t.dirs.count(path) || t.files.count(path)) {
                t.status = -2;
                t.dirs.clear();
                t.files.clear();
                break;
            }
            if (type == L"tree")
                t.dirs.emplace(path, lc(sha));
            else {
                bool normal = type == L"blob" && (mode == L"100644" || mode == L"100755") && validPath(path);
                t.files.emplace(path, normal ? lc(sha) : S()); // links/submodules limit coverage
            }
        }
        return t;
    }
    S find(const Entry &e) const {
        if (!e.src.path.empty())
            return e.src.path;
        if (status != 200)
            return L"SKILL.md";
        V candidates, named;
        for (auto &it : files) {
            if (leaf(it.first) != L"SKILL.md" || it.second.empty())
                continue;
            candidates.push_back(it.first);
            auto folder = lc(leaf(parent(it.first)));
            if (folder == lc(e.id) || folder == lc(leaf(parent(e.file))))
                named.push_back(it.first);
        }
        if (named.size() == 1)
            return named.front();
        return candidates.size() == 1 ? candidates.front() : S();
    }
};

inline S fileDigest(const Bytes &b) {
    return wide(Updates::hex(Updates::sha256(b)));
}
inline S setDigest(const Dict &files) {
    S data;
    for (auto &it : files)
        data += it.first + L"\t" + it.second + L"\n";
    return digest(data);
}
inline S scopeNote(int status) {
    if (status == 403 || status == 429)
        return L"GitHub 限流，仅核对了主文件。";
    if (status != 200)
        return status == -2 ? L"目录过大或不完整，仅核对了主文件。" : L"未能取得完整目录，仅核对了主文件。";
    return L"目录包含无法核对的文件，仅核对了主文件。";
}

// File names used to open local files come exclusively from a bounded local enumeration.
// Only upstream-tracked files in this skill's own subtree count. Locally added notes,
// translations and changes elsewhere in a shared repository do not trigger an update.
inline void compareFolder(const Entry &e, const Tree &tree, const S &path, Result &r,
                          std::atomic<bool> &stop) {
    auto dir = parent(path);
    S prefix = dir.empty() ? S() : dir + L"/";
    S treeId = dir.empty() ? tree.root : (tree.dirs.count(dir) ? tree.dirs.at(dir) : S());
    if (tree.status != 200 || treeId.empty()) {
        r.reason = L"主文件一致。" + scopeNote(tree.status);
        return;
    }
    const S folder = parent(e.file) + L"\\";
    Copies::Tree local;
    Copies::Budget budget;
    if (!Copies::contents(folder, L"", local, budget)) {
        r.reason = L"主文件一致。" + scopeNote(200);
        return;
    }
    int count = 0, different = 0;
    std::set<S> names;
    Dict known;
    for (auto it = tree.files.lower_bound(prefix); it != tree.files.end() && starts(it->first, prefix);
         ++it) {
        if (stop)
            return;
        const S &remote = it->first;
        S relative = remote.substr(prefix.size());
        if (++count > 256 || it->second.empty() || !names.insert(lc(relative)).second) {
            r.reason = L"主文件一致。" + scopeNote(200);
            return;
        }
        known[relative] = it->second;
        if (remote == path)
            continue;
        auto file = local.find(replace(relative, L"/", L"\\"));
        if (file == local.end()) {
            if (r.differences.size() < 16)
                r.differences.push_back(relative);
            ++different;
            continue;
        }
        Bytes body;
        if (file->second > budget.bytes || !fileBytes(folder + file->first, body, file->second)) {
            r.reason = L"主文件一致。" + scopeNote(200);
            return;
        }
        budget.bytes -= body.size();
        if (!sameBlob(body, it->second)) {
            if (r.differences.size() < 16)
                r.differences.push_back(relative);
            ++different;
        }
    }
    r.scope = L"上游目录 · " + num(count) + L" 个文件";
    r.fileSet = setDigest(known);
    bool changed = !e.baseTree.empty() && treeId != e.baseTree;
    if (!different && !changed)
        r.verified = std::move(known);
    if (!different && !changed) {
        r.matchedTree = treeId;
        r.reason = L"该技能的上游文件均与本机一致。";
    } else if (changed && !e.src.fixed) {
        // Even when all surviving files match, upstream may have removed a file.
        r.state = State::Newer;
        r.reason = L"主文件一致，但上游目录自上次核对后有变化。请核对增删的文件和本机改动。";
        r.matchedFile.clear(); // retain the old ledger until a verified installation
    } else {
        r.state = State::Review;
        r.matchedFile.clear();
        r.reason = L"主文件一致，另有 " + num(different) +
                   (e.baseTree.empty() ? L" 个文件不同或缺失，无法确定先后。" : L" 个本机文件不同或缺失。");
    }
}

template <class Transport> struct Checker {
    Transport &http;
    std::map<S, Tree> trees;
    std::map<S, Response> manifests;
    explicit Checker(Transport &transport) : http(transport) {}
    const Tree &getTree(const Origin &src) {
        // A tree-ish with an explicit directory avoids fetching an entire monorepo.
        S dir = parent(src.path);
        S ref = dir.empty() ? src.ref : src.ref + L":" + encodePath(dir);
        S query = L"/repos/" + src.repo + L"/git/trees/" + ref + L"?recursive=1";
        auto cached = trees.find(query);
        if (cached != trees.end())
            return cached->second;
        if (trees.size() >= 5)
            trees.erase(trees.begin());
        return trees.emplace(query, Tree::read(http.request(true, query, 1500000), dir)).first->second;
    }
    static S rawPath(const Origin &src, const S &path) {
        return L"/" + src.repo + L"/" + src.ref + L"/" + encodePath(path);
    }
    Result package(const Entry &e) {
        V paths;
        auto add = [&](S path) {
            if (validPath(path) && std::find(paths.begin(), paths.end(), path) == paths.end())
                paths.push_back(path);
        };
        const auto &src = e.src;
        S file = src.path.empty() ? L"plugin.json" : src.path;
        S prefix = L"plugins/" + e.id + L"/";
        bool discover = !src.manual && safeSegment(e.id);
        if (discover && e.loosePlugin)
            add(prefix + L".antigravity-plugin/plugin.json");
        if (discover && file == L"plugin.json")
            add(prefix + file);
        add(file);
        if (discover) {
            add(prefix + file);
            add(prefix + L"plugin.json");
            add(L"plugin.json");
        }
        for (auto &path : paths) {
            S resource = rawPath(src, path);
            if (!manifests.count(resource))
                manifests.emplace(resource, http.request(false, resource, 131072));
            const auto &resp = manifests.at(resource);
            if (resp.status == 404)
                continue;
            if (resp.status != 200)
                return problem(failure(resp.status));
            auto j = responseJson(resp.body);
            if (lc(j.get(L"name").val) != lc(e.id))
                return problem(L"清单中的插件名与本机不符，请核对来源。");
            Result r;
            r.scope = L"插件版本 · " + num(e.quantity) + L" 项技能";
            r.resolvedPath = path;
            r.remote = plainVersion(j.get(L"version").val);
            r.remoteFile = fileDigest(resp.body);
            Bytes installed;
            if (fileBytes(e.file, installed, 131072))
                r.localFile = fileDigest(installed);
            int cmp = compareVersions(r.remote, e.version);
            if (r.remote.empty())
                return problem(L"没有读到插件版本，请核对来源。");
            if (cmp == 0 || r.remote == e.version) {
                r.state = State::Same;
                r.reason = L"上游清单中的插件版本与本机相同。";
            } else if (cmp == 1 && !src.fixed) {
                r.state = State::Newer;
                r.reason = e.loosePlugin ? L"发现新版插件。更新前会按原始记录或作者的版本标签核对整组文件。"
                                         : L"此插件由 " + appNames[e.app] + L" 管理，请通过原应用更新整包。";
            } else {
                r.state = State::Review;
                r.reason =
                    cmp == -1 ? L"本机插件版本较高，无需降级。" : L"版本格式不同或来源固定，建议手动核对。";
            }
            return r;
        }
        return problem(failure(404));
    }
    // A skills CLI lock can provide a Git tree rather than a version. Verify
    // the exact installed subtree before inferring that a change is upstream.
    bool lockedBaseline(const Entry &e, const Bytes &local, Result &r) {
        if (!objectId(e.baseTree) || !e.baseFile.empty())
            return false;
        Origin pinned = e.src;
        pinned.ref = e.baseTree;
        pinned.path = L"SKILL.md";
        const auto &old = getTree(pinned);
        if (old.status != 200 || old.root != e.baseTree || !old.files.count(pinned.path) ||
            !sameBlob(local, old.files.at(pinned.path)))
            return false;
        Result prior;
        compareFolder(e, old, pinned.path, prior, http.cancel);
        if (prior.verified.empty())
            return false;
        r.verified = std::move(prior.verified);
        r.matchedFile = fileDigest(local);
        r.matchedTree = e.baseTree;
        return true;
    }
    Result skill(const Entry &e) {
        Bytes local;
        if (!locationOK(e.file) || !fileBytes(e.file, local, 1048576) || !validUtf8(local))
            return problem(L"无法完整读取本机 SKILL.md，请检查文件并按 F5 刷新。");
        S localHash = fileDigest(local);
        if (!objectId(localHash, 64))
            return problem(L"无法计算本机文件摘要。");
        const auto &tree = getTree(e.src);
        S path = tree.find(e);
        if (path.empty() || !validPath(path))
            return problem(L"无法唯一定位技能，请指定准确的 GitHub 目录或 SKILL.md 链接。");
        auto blob = tree.files.find(path);
        if (tree.status == 200 && (blob == tree.files.end() || blob->second.empty()))
            return problem(failure(404));
        Result r;
        r.resolvedPath = path;
        r.scope = L"仅 SKILL.md";
        r.localFile = localHash;
        if (tree.status == 200 && tree.files.size() <= 1024) {
            Dict expected;
            S root = parent(path);
            if (!root.empty())
                root += L"/";
            for (auto &it : tree.files)
                if (starts(it.first, root))
                    expected[it.first.substr(root.size())] = it.second;
            r.fileSet = setDigest(expected);
        }
        bool equal = tree.status == 200 && sameBlob(local, blob->second);
        S upstreamHash;
        if (!equal) {
            auto resp = http.request(false, rawPath(e.src, path), 1048576);
            if (resp.status == 404 && e.src.path.empty() && tree.status != 200)
                return problem(scopeNote(tree.status).substr(0, scopeNote(tree.status).find(L'，')) +
                               L"。请稍后重试，或指定完整的技能链接。");
            if (resp.status != 200)
                return problem(failure(resp.status));
            if (!validUtf8(resp.body) || (tree.status == 200 && !sameBlob(resp.body, blob->second)))
                return problem(L"上游文件与目录记录不符或编码异常，请稍后重试。");
            equal = normalizeLines(local) == normalizeLines(resp.body);
            if (!equal) {
                auto info = header(wide(resp.body));
                auto here = header(wide(local));
                if (info.name.empty() || (lc(info.name) != lc(e.id) && lc(info.name) != lc(here.name)))
                    return problem(L"上游技能名称不匹配，请核对 SKILL.md 链接。");
                r.remote = info.version;
                r.remoteFile = upstreamHash = fileDigest(resp.body);
            }
        }
        if (equal) {
            r.state = State::Same;
            r.reason.clear();
            r.remote = header(wide(local)).version;
            r.matchedFile = localHash;
            r.remoteFile = fileDigest(normalizeLines(local));
            compareFolder(e, tree, path, r, http.cancel);
            if (r.state == State::Newer && e.baseFile.empty() && !e.baseTree.empty() &&
                !lockedBaseline(e, local, r)) {
                r.state = State::Review;
                r.reason = L"上游目录有变化，未能核实安装时的文件。请先核对本机改动。";
            }
            if (e.src.fixed)
                r.reason = L"仅比对固定提交。" + r.reason;
            return r;
        }
        int cmp = compareVersions(r.remote, e.version);
        bool verifiedLock = !e.baseTree.empty() && e.baseFile.empty() && lockedBaseline(e, local, r);
        bool localChanged = !e.baseFile.empty() && localHash != e.baseFile;
        bool upstreamUnchanged = !e.baseFile.empty() && upstreamHash == e.baseFile;
        r.state = State::Review;
        if (e.src.fixed)
            r.reason = L"这是固定提交，文件有差异。可切换到默认分支检查新版。";
        else if (localChanged)
            r.reason = upstreamUnchanged ? L"本机文件有改动，上游主文件仍与原记录一致。"
                                         : L"本机和上游文件都有改动，请先核对你的修改。";
        else if (cmp == -1)
            r.reason = L"本机版本较高，无需降级。";
        else if (!e.baseTree.empty() && e.baseFile.empty() && !verifiedLock)
            r.reason = L"主文件不同，未能核实安装时的原始目录。请先核对本机改动。";
        else if (cmp == 1 || verifiedLock || (!e.baseFile.empty() && !upstreamUnchanged)) {
            r.state = State::Newer;
            r.reason = cmp == 1 ? L"上游 SKILL.md 标注的版本更高。请先查看变更，再决定是否更新。"
                                : L"上游主文件已变化，本机仍与上次确认的文件一致。";
        } else
            r.reason = L"主文件有差异，缺少可比的版本或安装记录，无法确定先后。";
        return r;
    }
    Result check(const Entry &e) {
        if (!e.src.valid() || e.builtin)
            return e.result;
        if (http.cancel)
            return problem(failure(-3));
        Result r = e.plugin ? package(e) : skill(e);
        return http.cancel ? problem(failure(-3)) : r;
    }
};
} // namespace SkillUpdates
