#pragma once
#include "duplicates.h"
struct Library {
    std::vector<Skill> all;
    std::set<S> seen, walked, denied, disabledAgPlugins;
    Dict plugins;
    LocalHints localHints;
    std::set<S> projectRoots;
    int errors = 0, walks = 0;
    S codex, claude, gemini;
    static S root(const wchar_t *var, S alt) {
        S p = env(var);
        return norm(p.empty() ? home() + alt : p);
    }
    void parseToml(const S &file) {
        S header, disabledPath;
        bool dis = false;
        auto store = [&]() {
            if (dis && !disabledPath.empty())
                denied.insert(lc(norm(disabledPath)));
        };
        for (S row : split(readText(file, 2097152), L'\n')) {
            S line = trim(row);
            if (line.empty() || line[0] == L'#')
                continue;
            if (line[0] == L'[') {
                store();
                dis = false;
                disabledPath.clear();
                header = line;
                if (starts(line, L"[projects.") && line.back() == L']') {
                    S p = scalar(line.substr(10, line.size() - 11));
                    if (starts(p, L"\\\\?\\"))
                        p = p.substr(4);
                    if (localPath(p))
                        projectRoots.insert(lc(norm(p)));
                }
                if (starts(line, L"[plugins.")) {
                    auto end = line.find_last_of(L']');
                    if (end > 9) {
                        header = lc(scalar(line.substr(9, end - 9)));
                        plugins[header] = L"true";
                    }
                }
                continue;
            }
            auto pos = line.find(L'=');
            if (pos == S::npos)
                continue;
            S k = trim(line.substr(0, pos)), v = scalar(line.substr(pos + 1));
            if (k == L"enabled" && plugins.count(header))
                plugins[header] = v;
            if (header == L"[[skills.config]]") {
                if (k == L"path")
                    disabledPath = v;
                if (k == L"enabled")
                    dis = (v == L"false");
            }
        }
        store();
    }
    static S snippet(const S &text) {
        bool front = starts(trim(text), L"---");
        bool first = true;
        S heading;
        for (auto &raw : split(text, L'\n')) {
            auto line = trim(raw);
            if (line.empty())
                continue;
            if (front) {
                if (!first && line == L"---")
                    front = false;
                first = false;
                continue;
            }
            if (line[0] == L'#') {
                if (heading.empty())
                    heading = trim(line.substr(
                        line.find_first_not_of(L'#') == S::npos ? 1 : line.find_first_not_of(L'#')));
                continue;
            }
            if (starts(line, L"<!--") || starts(line, L"---"))
                continue;
            return line.substr(0, 800);
        }
        return heading;
    }
    void one(const S &dir, int app, int k, const S &pl, const S &label, S canonical) {
        S file = dir + L"\\SKILL.md";
        if (!exists(file))
            return;
        S key = num(app) + L"|" + lc(canonical);
        if (!seen.insert(key).second)
            return;
        Skill s;
        s.path = file;
        s.app = app;
        s.kind = k;
        s.plugin = pl;
        s.key = key;
        s.group = label;
        if (denied.count(lc(norm(file))) || denied.count(lc(norm(dir))))
            s.kind = Disabled;
        S t = readText(file, 131072, &s.stamp);
        if (t.empty())
            ++errors;
        auto meta = fields(t), ui = fields(readText(dir + L"\\agents\\openai.yaml", 32768), true);
        s.id = meta[L"name"].empty() ? leaf(dir) : meta[L"name"];
        if (s.id.size() > 255)
            s.id = s.id.substr(0, 255);
        s.manual = lc(meta[L"user-invocable"]) != L"false";
        s.desc = meta[L"description"];
        if (s.desc.empty())
            s.desc = snippet(t);
        if (s.desc.empty())
            s.desc = L"没有可读的说明，可打开所在文件夹核对 SKILL.md。";
        if (s.desc.size() > 4096)
            s.desc.resize(4096);
        if (k == Plugin || k == BuiltIn || k == Cached) {
            s.key = num(app) + L"|" + num(k) + L"|" + lc(pl) + L"|" + lc(s.id);
        }
        s.sourceTitle = ui[L"display_name"];
        s.sourceBrief = ui[L"short_description"];
        all.push_back(std::move(s));
    }
    void tree(const S &dir, int app, int kind, const S &pl = L"", const S &label = L"", int depth = 5) {
        if (depth < 0 || walks > 8000 || !folder(dir))
            return;
        S path = canonicalDir(dir);
        if (path.empty() || !localPath(path)) {
            errors++;
            return;
        }
        S token = num(app) + L"|" + lc(path);
        if (!walked.insert(token).second)
            return;
        ++walks;
        if (exists(dir + L"\\SKILL.md")) {
            one(dir, app, kind, pl, label, path);
            return;
        }
        if (!depth)
            return;
        for (auto &x : dirs(dir)) {
            if (x == L".system" && app == 0) {
                tree(dir + L"\\" + x, 0, BuiltIn, L"", L"Codex", 2);
                continue;
            }
            if (x[0] == L'.' && !exists(dir + L"\\" + x + L"\\SKILL.md"))
                continue;
            tree(dir + L"\\" + x, app, kind, pl, label, depth - 1);
        }
    }
    void plugdirs(const S &base, int app) {
        for (auto &pl : dirs(base)) {
            int k = Plugin;
            if (app == 1 && disabledAgPlugins.count(lc(pl)))
                k = Disabled;
            tree(base + L"\\" + pl + L"\\skills", app, k, pl, pl);
        }
    }
    void cxPlugins() {
        auto base = codex + L"\\plugins\\cache";
        for (auto &market : dirs(base)) {
            auto mp = base + L"\\" + market;
            for (auto &pl : dirs(mp)) {
                S tag = lc(pl + L"@" + market);
                auto x = plugins.find(tag);
                int k = x == plugins.end() ? Cached : x->second == L"false" ? Disabled : Plugin;
                S pp = mp + L"\\" + pl, latest;
                U64 recent = 0;
                for (auto &v : dirs(pp)) {
                    if (!folder(pp + L"\\" + v + L"\\skills"))
                        continue;
                    WIN32_FILE_ATTRIBUTE_DATA a{};
                    if (!GetFileAttributesExW((pp + L"\\" + v).c_str(), GetFileExInfoStandard, &a))
                        continue;
                    U64 ft = ((U64)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime;
                    if (ft >= recent) {
                        latest = v;
                        recent = ft;
                    }
                }
                if (!latest.empty())
                    tree(pp + L"\\" + latest + L"\\skills", 0, k, pl, pl + L"   " + latest);
            }
        }
    }
    void ccPlugins() {
        auto index = jsonfile(claude + L"\\plugins\\installed_plugins.json");
        auto settings = jsonfile(claude + L"\\settings.json");
        for (auto &p : index.get(L"plugins").obj) {
            auto pl = p.first.substr(0, p.first.find(L'@'));
            int k = settings.get(L"enabledPlugins").get(p.first).val == L"false" ? Disabled : Plugin;
            for (auto &ins : p.second.arr) {
                S path = ins.get(L"installPath").val;
                if (path.empty())
                    continue;
                path = norm(path);
                if (!localPath(path))
                    continue;
                S label = pl + L"   " + ins.get(L"version").val;
                tree(path + L"\\skills", 2, k, pl, label);
                auto manifest = jsonfile(path + L"\\.claude-plugin\\plugin.json");
                auto &v = manifest.get(L"skills");
                auto extra = [&](const S &s) {
                    if (starts(s, L"./") && !has(s, L".."))
                        tree(norm(path + L"\\" + s), 2, k, pl, label);
                };
                extra(v.val);
                for (auto &x : v.arr)
                    extra(x.val);
            }
        }
        S b = claude + L"\\plugins\\cache";
        for (auto &mk : dirs(b))
            for (auto &pl : dirs(b + L"\\" + mk)) {
                S d = b + L"\\" + mk + L"\\" + pl;
                for (auto &v : dirs(d))
                    tree(d + L"\\" + v + L"\\skills", 2, Cached, pl, pl + L"   " + v);
            }
    }
    bool allowed(const S &rel, const Json &rule) {
        bool yes = rule.get(L"include_only").arr.empty();
        for (auto &a : rule.get(L"include_only").arr)
            if (a.val == leaf(rel) || ends(rel, replace(a.val, L"/", L"\\")))
                yes = true;
        for (auto &a : rule.get(L"exclude").arr)
            if (a.val == leaf(rel) || ends(rel, replace(a.val, L"/", L"\\")))
                yes = false;
        return yes;
    }
    std::set<S> configs;
    void agConfig(S file, int kind, bool forPlugins, int depth = 0, std::vector<Json> filters = {}) {
        if (!exists(file) || depth > 6 || !configs.insert(lc(file)).second)
            return;
        Json sc = jsonfile(file);
        auto resolve = [&](const Json &j) {
            S rp = replace(j.get(L"path").val, L"/", L"\\");
            if (rp.empty() || starts(rp, L"\\\\"))
                return S();
            if (rp[0] != L'~' && (rp.size() < 2 || rp[1] != L':')) {
                S base = kind == Project ? parent(parent(file)) : parent(file);
                rp = base + L"\\" + rp;
            }
            S p = norm(rp);
            return localPath(p) ? p : S();
        };
        for (auto &entry : sc.get(L"entries").arr) {
            S p = resolve(entry);
            if (p.empty())
                continue;
            for (auto &name : dirs(p)) {
                S sub = p + L"\\" + name;
                bool show = allowed(sub, entry);
                for (auto &rule : filters)
                    if (!allowed(sub, rule))
                        show = false;
                if (!show)
                    continue;
                if (forPlugins)
                    tree(sub + L"\\skills", 1, Plugin, name, name);
                else
                    tree(sub, 1, kind, L"", L"skills.json", 0);
            }
        }
        for (auto &r : sc.get(L"inherits").arr) {
            auto sub = resolve(r);
            if (sub.empty())
                continue;
            auto rules = filters;
            rules.push_back(r);
            agConfig(sub, kind, forPlugins, depth + 1, rules);
        }
    }
    void agBase(const S &p, int kind) {
        tree(p + L"\\skills", 1, kind);
        plugdirs(p + L"\\plugins", 1);
        agConfig(p + L"\\skills.json", kind, false);
        agConfig(p + L"\\plugins.json", kind, true);
    }
    static S uriPath(const S &uri) {
        if (!starts(uri, L"file:///"))
            return L"";
        std::string b = utf8(uri.substr(8)), out;
        for (size_t i = 0; i < b.size(); i++) {
            if (b[i] == '%' && i + 2 < b.size() && isxdigit((unsigned char)b[i + 1]) &&
                isxdigit((unsigned char)b[i + 2])) {
                int v = (int)strtol(b.substr(i + 1, 2).c_str(), nullptr, 16);
                if (v == 0)
                    return L"";
                out.push_back((char)v);
                i += 2;
            } else
                out += b[i];
        }
        return replace(wide(out), L"/", L"\\");
    }
    void registeredProjects() {
        auto index = jsonfile(home() + L"\\.claude.json");
        for (auto &path : index.get(L"projects").obj) {
            S p = replace(path.first, L"/", L"\\");
            if (localPath(p))
                projectRoots.insert(lc(norm(p)));
        }
        S b = gemini + L"\\config\\projects\\";
        WIN32_FIND_DATAW fd{};
        HANDLE find = FindFirstFileW((b + L"*.json").c_str(), &fd);
        if (find != INVALID_HANDLE_VALUE) {
            do {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                    continue;
                Json m = jsonfile(b + fd.cFileName);
                for (auto &resource : m.get(L"projectResources").get(L"resources").arr) {
                    S p = uriPath(resource.get(L"folderUri").val);
                    if (localPath(p))
                        projectRoots.insert(lc(norm(p)));
                }
            } while (FindNextFileW(find, &fd));
            FindClose(find);
        }
        for (auto &p : projectRoots) {
            if (p.size() <= 3 || p == lc(home()) || !localPath(p) ||
                GetDriveTypeW(p.substr(0, 3).c_str()) != DRIVE_FIXED || !folder(p))
                continue;
            if (GetFileAttributesW(p.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT)
                continue;
            project(p);
        }
    }
    void project(S p) {
        tree(p + L"\\.agents\\skills", 0, Project);
        tree(p + L"\\.codex\\skills", 0, Project);
        tree(p + L"\\.claude\\skills", 2, Project);
        for (const S &n : V{L".agents", L".agent", L"_agents", L"_agent"})
            if (folder(p + L"\\" + n))
                agBase(p + L"\\" + n, Project);
    }
    void scan(const Settings &cfg) {
        *this = Library();
        localHints = readHints(parent(cfg.file) + L"\\labels.tsv");
        codex = root(L"CODEX_HOME", L"\\.codex");
        claude = root(L"CLAUDE_CONFIG_DIR", L"\\.claude");
        gemini = home() + L"\\.gemini";
        parseToml(codex + L"\\config.toml");
        tree(codex + L"\\skills", 0, Personal);
        tree(home() + L"\\.agents\\skills", 0, Personal);
        tree(claude + L"\\skills", 2, Personal);
        if (!env(L"ProgramData").empty())
            tree(env(L"ProgramData") + L"\\ClaudeCode\\skills", 2, Personal);
        auto conf = jsonfile(gemini + L"\\config\\config.json");
        for (auto &p : conf.get(L"plugins").obj)
            if (p.second.get(L"enabled").val == L"false" || p.second.get(L"disabled").val == L"true")
                disabledAgPlugins.insert(lc(p.first));
        for (auto &n : V{L"config", L"antigravity", L"antigravity-ide", L"antigravity-cli"})
            agBase(gemini + L"\\" + n, Personal);
        tree(home() + L"\\.antigravity\\skills", 1, Personal);
        for (auto &r : cfg.paths)
            if (localPath(r.path)) {
                if (!folder(r.path)) {
                    errors++;
                    continue;
                }
                if (r.app == 3)
                    project(r.path);
                else
                    tree(r.path, r.app, Project);
            }
        if (cfg.checkProjects)
            registeredProjects();
        cxPlugins();
        ccPlugins();
        for (auto &n : V{L"antigravity", L"antigravity-ide", L"antigravity-cli"})
            tree(gemini + L"\\" + n + L"\\builtin\\skills", 1, BuiltIn, L"", L"Antigravity");
        std::set<S> merged;
        all.erase(std::remove_if(all.begin(), all.end(),
                                 [&](const Skill &s) { return !merged.insert(s.key).second; }),
                  all.end());
        Copies::merge(all);
        if (walks > 8000)
            errors++;
        for (auto &s : all)
            present(s, localHints, cfg);
        // Do not keep absolute path indexes after building the in-memory view.
        seen.clear();
        walked.clear();
        plugins.clear();
        localHints.clear();
        denied.clear();
        configs.clear();
    }
};
