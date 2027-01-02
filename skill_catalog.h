#pragma once
#include "skill_sources.h"

namespace SkillUpdates {
struct Catalog {
    std::vector<Entry> rows;
    Dict bindings, history, trust;
    S sourceFile, historyFile, trustFile;
    int excluded = 0;

    void prepare(Entry &e) {
        e.dataDir = parent(sourceFile) + L"\\skill-data";
        auto user = bindings.find(e.binding);
        if (user != bindings.end()) {
            auto src = parseLink(user->second, false, e.plugin);
            if (src.valid()) {
                if (lc(src.repo) == lc(e.src.repo) && src.ref == e.src.ref &&
                    (e.src.path.empty() || src.path == e.src.path)) {
                    src.installedFile = e.src.installedFile;
                    src.installedTree = e.src.installedTree;
                    src.installedVersion = e.src.installedVersion;
                    src.installedCommit = e.src.installedCommit;
                }
                e.src = src;
                e.src.manual = true;
                e.src.evidence = L"本机指定";
            } else
                e.src = {};
        }
        if (!e.src.valid()) {
            e.result.state = (e.builtin || e.plugin) ? State::Managed : State::Unknown;
            return;
        }
        e.trusted = trust.count(e.baselineKey()) && trust.at(e.baselineKey()) == L"1";
        e.baseFile = e.src.installedFile;
        e.baseTree = e.src.installedTree;
        const auto it = history.find(e.baselineKey());
        if (it != history.end()) {
            auto values = split(it->second, L'|');
            if (values.size() == 2 && objectId(values[0], 64)) {
                e.baseFile = values[0];
                e.baseTree = objectId(values[1]) ? values[1] : S();
            }
        }
    }
    bool remember() {
        bool changed = false, saved = true;
        for (auto &e : rows) {
            if (!e.result.verified.empty()) {
                if (!writePairs(e.ledger(), e.result.verified))
                    saved = false;
                e.result.verified.clear();
            }
            if (!objectId(e.result.matchedFile, 64))
                continue;
            S key = e.baselineKey();
            if (key.empty())
                continue;
            S tree = e.result.matchedTree;
            if (tree.empty() && e.result.matchedFile == e.baseFile)
                tree = e.baseTree;
            S row = e.result.matchedFile + L"|" + tree;
            if (history[key] != row) {
                history[key] = row;
                changed = true;
            }
            e.baseFile = e.result.matchedFile;
            e.baseTree = tree;
        }
        return (!changed || writePairs(historyFile, history)) && saved;
    }
    bool setLink(const Entry &e, const S &link) {
        if (e.binding.empty() || e.builtin)
            return false;
        auto next = bindings;
        if (link.empty())
            next.erase(e.binding);
        else if (link == L"-")
            next[e.binding] = link; // explicitly skip this source
        else {
            auto value = parseLink(link, false, e.plugin);
            if (!value.valid())
                return false;
            next[e.binding] = value.link();
        }
        if (!writePairs(sourceFile, next))
            return false;
        bindings = std::move(next);
        return true;
    }
    static S findPluginRoot(S dir) {
        for (int i = 0; i < 6 && dir.size() > 4; ++i, dir = parent(dir))
            if (lc(leaf(dir)) == L"skills")
                return parent(dir);
        return {};
    }
    static bool statusOfPlugin(const S &file) {
        if (leaf(file) != L"plugin.json")
            return false;
        auto j = jsonfile(file);
        return starts(j.get(L"$schema").val, L"https://antigravity.google/") && !j.obj.count(L"hooks") &&
               !j.obj.count(L"mcpServers") && !j.obj.count(L"commands");
    }
    static void manifest(Entry &e, const S &root) {
        if (root.empty() || !locationOK(root))
            return;
        V paths = {L"plugin.json", L".codex-plugin/plugin.json", L".claude-plugin/plugin.json",
                   L".antigravity-plugin/plugin.json"};
        if (e.app == 2)
            std::swap(paths[0], paths[2]);
        if (e.app == 1)
            std::swap(paths[0], paths[3]);
        for (auto &rel : paths) {
            S path = root + L"\\" + replace(rel, L"/", L"\\");
            if (!regularFile(path))
                continue;
            auto j = jsonfile(path);
            auto name = j.get(L"name").val;
            if (!safeSegment(name) || lc(name) != lc(e.id))
                continue;
            e.version = plainVersion(j.get(L"version").val);
            e.file = path;
            auto repo = j.get(L"repository").val;
            if (repo.empty())
                repo = j.get(L"repository").get(L"url").val;
            // Bundled/runtime plugins are distributed with the host. Their manifests
            // can refer to internal development repositories, not a public update feed.
            const auto p = lc(root) + L"\\";
            if (has(p, L"\\plugins\\cache\\openai-primary-runtime\\") ||
                has(p, L"\\plugins\\cache\\openai-bundled\\"))
                return;
            auto origin = parseLink(repo, false, true);
            if (!origin.valid() || e.version.empty())
                continue;
            if (origin.path.empty())
                origin.path = rel;
            origin.evidence = L"插件清单";
            e.src = std::move(origin);
            break;
        }
    }
    void build(const Library &db, const Settings &cfg) {
        rows.clear();
        excluded = 0;
        sourceFile = parent(cfg.file) + L"\\skill-sources.tsv";
        historyFile = parent(cfg.file) + L"\\skill-checks.tsv";
        trustFile = parent(cfg.file) + L"\\skill-trust.tsv";
        trust = readPairs(trustFile);
        bindings = readPairs(sourceFile);
        history = readPairs(historyFile);
        S xdg = env(L"XDG_STATE_HOME");
        S global =
            xdg.empty() ? home() + L"\\.agents\\.skill-lock.json" : xdg + L"\\skills\\.skill-lock.json";
        auto lock = locationOK(global) && regularFile(global) ? jsonfile(global) : Json{};
        auto receipts = receiptIndex(db.codex);
        std::map<S, Json> projects;
        std::map<S, size_t> groups;
        for (const auto &s : db.all) {
            if (s.cached()) {
                ++excluded;
                continue;
            }
            Entry e;
            e.app = s.app;
            e.title = s.title;
            e.id = s.id;
            e.key = s.key;
            e.file = s.path;
            e.builtin = s.kind == BuiltIn;
            e.plugin = s.kind == Plugin;
            e.multiple = s.locations() > 1;
            e.project = s.kind == Project;
            for (int i = 0; i < s.locations(); ++i)
                e.keys.push_back(s.source(i).key);
            if (e.plugin || e.builtin) {
                auto pluginRoot = e.plugin ? findPluginRoot(parent(s.path)) : S();
                S id = num(s.app) + (e.plugin ? L"|plugin|" + lc(s.plugin) : S(L"|builtin"));
                auto pos = groups.find(id);
                if (pos != groups.end()) {
                    auto &group = rows[pos->second];
                    group.quantity++;
                    group.keys.push_back(s.key);
                    continue;
                }
                groups[id] = rows.size();
                e.title = e.builtin ? appNames[e.app] + L" 内置技能" : s.plugin;
                e.id = s.plugin;
                e.binding = digest(id);
                if (e.plugin) {
                    manifest(e, pluginRoot);
                    e.loosePlugin = e.app == 1 &&
                                    lc(parent(pluginRoot)) == lc(home() + L"\\.gemini\\config\\plugins") &&
                                    lc(leaf(pluginRoot)) == lc(e.id) && statusOfPlugin(e.file);
                    if (e.app == 2 && safeSegment(e.id)) {
                        S market = leaf(parent(parent(pluginRoot)));
                        if (safeSegment(market) &&
                            lc(parent(parent(parent(pluginRoot)))) == lc(db.claude + L"\\plugins\\cache"))
                            e.managedCommand = L"claude plugin update " + e.id + L"@" + market;
                    }
                }
            } else {
                // Preserve the duplicate merger. A verified source of either identical
                // copy may describe the merged row. A user override wins first.
                int best = -1;
                for (int i = 0; i < s.locations(); ++i) {
                    const auto &src = s.source(i);
                    S dir = parent(src.path), key = lc(norm(dir)), binding = digest(src.key);
                    if (!locationOK(dir))
                        continue;
                    const auto head = header(readText(src.path, 65536));
                    Origin origin;
                    int rank = 0;
                    auto record = receipts.find(key);
                    if (record != receipts.end()) {
                        origin = record->second;
                        rank = 4;
                    }
                    if (src.kind == Project && lc(leaf(parent(dir))) == L"skills") {
                        auto parentRoot = parent(parent(dir));
                        S project = parent(parentRoot);
                        if (leaf(parentRoot) != L".agents" && leaf(parentRoot) != L".agent" &&
                            leaf(parentRoot) != L".claude" && leaf(parentRoot) != L".codex" &&
                            leaf(parentRoot) != L"_agents" && leaf(parentRoot) != L"_agent")
                            project = parentRoot;
                        S f = project + L"\\skills-lock.json";
                        if (!projects.count(f) && projects.size() < 128 && regularFile(f))
                            projects.emplace(f, jsonfile(f));
                        if (projects.count(f)) {
                            auto found = fromLock(projects.at(f), s.id, leaf(dir));
                            if (found.valid()) {
                                origin = found;
                                rank = 5;
                            }
                        }
                    } else if (src.kind == Personal && !origin.valid()) {
                        origin = fromLock(lock, s.id, leaf(dir));
                        if (origin.valid())
                            rank = 3;
                    }
                    if (!origin.valid()) {
                        origin = localGit(dir);
                        if (origin.valid())
                            rank = 2;
                    }
                    if (!origin.valid() && !head.link.empty()) {
                        origin = parseLink(head.link);
                        origin.evidence = L"技能声明";
                        rank = 1;
                    }
                    if (bindings.count(binding))
                        rank = 10;
                    if (rank <= best)
                        continue;
                    best = rank;
                    e.binding = binding;
                    e.file = src.path;
                    e.project = src.kind == Project;
                    e.src = origin;
                    e.version = head.version.empty() ? origin.installedVersion : head.version;
                }
            }
            prepare(e);
            rows.push_back(std::move(e));
        }
    }
};
} // namespace SkillUpdates
