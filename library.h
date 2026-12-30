#pragma once
#include "chinese.h"
#include "update.h"
const V appNames = {L"Codex", L"Antigravity", L"Claude Code"};
const V cats = {L"思考与规划", L"开发与调试", L"写作与笔记", L"设计与演示", L"研究与数据", L"工具与自动化"};
const V kinds = {L"个人技能", L"项目技能", L"应用内置", L"插件技能", L"扩展缓存", L"已停用"};
enum Origin { Personal, Project, BuiltIn, Plugin, Cached, Disabled };
struct Root {
    int app;
    S path;
};
struct Settings {
    S file;
    std::set<S> stars;
    Dict classes, notes, names, summaries;
    std::vector<Root> paths;
    int order = 0;
    bool dark = false, autoUpdate = true, checkProjects = true, localAI = true;
    Settings() {
        S base = env(L"LOCALAPPDATA") + L"\\Shiqiao";
        file = base + L"\\library.tsv";
    }
    void load() {
        for (S l : split(readText(file, 4194304), L'\n')) {
            auto t = split(trim(l), L'\t');
            if (t.size() < 2)
                continue;
            if (t[0] == L"favorite")
                stars.insert(t[1]);
            if (t[0] == L"dark")
                dark = (t[1] == L"1");
            if (t[0] == L"update")
                autoUpdate = (t[1] == L"1");
            if (t[0] == L"projects")
                checkProjects = (t[1] == L"1");
            if (t[0] == L"localAI")
                localAI = (t[1] == L"1");
            if (t[0] == L"order")
                order = std::clamp(_wtoi(t[1].c_str()), 0, 2);
            if (t.size() < 3)
                continue;
            if (t[0] == L"category")
                classes[t[1]] = t[2];
            if (t[0] == L"note")
                notes[t[1]] = t[2];
            if (t[0] == L"zhTitle")
                names[t[1]] = t[2];
            if (t[0] == L"zhSummary")
                summaries[t[1]] = t[2];
            if (t[0] == L"path" && localPath(t[2]))
                paths.push_back({std::clamp(_wtoi(t[1].c_str()), 0, 3), t[2]});
        }
    }
    bool save() {
        S d = L"order\t" + num(order) + L"\ndark\t" + num(dark) + L"\n";
        d += L"update\t" + num(autoUpdate) + L"\nprojects\t" + num(checkProjects) + L"\n";
        d += L"localAI\t" + num(localAI) + L"\n";
        for (auto &it : names)
            d += L"zhTitle\t" + it.first + L"\t" + flat(it.second) + L"\n";
        for (auto &it : summaries)
            d += L"zhSummary\t" + it.first + L"\t" + flat(it.second) + L"\n";
        for (auto &k : stars)
            d += L"favorite\t" + k + L"\n";
        for (auto &c : classes)
            if (c.second.size())
                d += L"category\t" + c.first + L"\t" + flat(c.second) + L"\n";
        for (auto &c : notes)
            if (c.second.size())
                d += L"note\t" + c.first + L"\t" + flat(c.second) + L"\n";
        for (auto &r : paths)
            d += L"path\t" + num(r.app) + L"\t" + r.path + L"\n";
        CreateDirectoryW(parent(file).c_str(), nullptr);
        auto tmp = file + L".tmp";
        return writeText(tmp, d) &&
               MoveFileExW(tmp.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    }
};
struct Skill {
    int app = 0, kind = Personal, cat = 5;
    bool manual = true;
    U64 stamp = 0;
    S id, title, desc, summary, key, plugin, path, search, icon, group;
    S sourceTitle, sourceBrief, sourceKey, draftTitle, draftSummary;
    bool genTitle = false, genSummary = false, refined = false, canImprove = false, stableCat = false,
         stableTitle = false;
    bool generated() const { return genTitle || genSummary; }
    bool customized(const Settings &c) const { return c.names.count(key) || c.summaries.count(key); }
    void decorate(const Settings &c) {
        title = c.names.count(key) ? c.names.at(key) : draftTitle;
        summary = c.summaries.count(key) ? c.summaries.at(key) : draftSummary;
        search =
            lc(title + L" " + id + L" " + sourceTitle + L" " + sourceBrief + L" " + desc + L" " + summary +
               L" " + plugin + L" " + appNames[app] + L" " + cmd() + L" " + leaf(parent(path)));
    }
    int change = 0;
    S cmd() const {
        if (app == 1 || !manual)
            return id;
        return (app == 0 ? L"$" : L"/") + (plugin.empty() ? S() : plugin + L":") + id;
    }
    S category(const Settings &c) const {
        auto it = c.classes.find(key);
        return it != c.classes.end() ? it->second : cats[cat];
    }
    S note(const Settings &c) const {
        auto it = c.notes.find(key);
        return it != c.notes.end() ? it->second : L"";
    }
    bool cached() const { return kind >= Cached; }
};
// Compute relevance once per matching skill, not inside the sort comparator.
struct SkillSearch {
    const std::vector<Skill> &items;
    const Settings &cfg;
    S query;
    V words;
    std::vector<unsigned char> rank;
    SkillSearch(const std::vector<Skill> &items, const Settings &cfg, const S &text)
        : items(items), cfg(cfg), query(flat(lc(text))), words(split(query, L' ')),
          rank(query.empty() ? 0 : items.size()) {}
    bool include(int index) {
        if (query.empty())
            return true;
        const auto &s = items[index];
        S extra;
        for (const auto &word : words) {
            if (word.empty() || has(s.search, word))
                continue;
            if (extra.empty())
                extra = lc(s.note(cfg) + L" " + s.category(cfg) + L" " + kinds[s.kind]);
            if (!has(extra, word))
                return false;
        }
        auto &score = rank[index];
        for (const auto &name : {lc(s.id), lc(s.cmd()), lc(s.title), lc(s.sourceTitle)}) {
            if (name == query) {
                score = 3;
                break;
            }
            if (starts(name, query))
                score = 2;
            else if (!score && has(name, query))
                score = 1;
        }
        return true;
    }
    void sort(std::vector<int> &indices) const {
        std::sort(indices.begin(), indices.end(), [&](int aa, int bb) {
            const auto &a = items[aa];
            const auto &b = items[bb];
            if (!query.empty()) {
                if (a.cached() != b.cached())
                    return !a.cached();
                if (rank[aa] != rank[bb])
                    return rank[aa] > rank[bb];
            }
            if (cfg.order == 2 && a.app != b.app)
                return a.app < b.app;
            if (a.cached() != b.cached())
                return !a.cached();
            if (cfg.order == 0 && a.change != b.change)
                return a.change > b.change;
            if (cfg.order == 0 && a.stamp != b.stamp)
                return a.stamp > b.stamp;
            int cmp = CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE, a.title.c_str(), -1,
                                      b.title.c_str(), -1, nullptr, nullptr, 0);
            if (cmp != CSTR_EQUAL)
                return cmp == CSTR_LESS_THAN;
            return a.key < b.key;
        });
    }
};
// Localized hints for familiar tools. The live SKILL.md always supplies the source description.
struct Hint {
    S name;
    S detail;
    int cat;
    S icon;
};
const std::map<S, Hint> hints = {
    {L"create-statusline",
     {L"状态栏定制", L"为 Codex 命令行定制状态栏，选择并显示所需的会话信息。", 5, L"code"}},
    {L"match-settings-to-the-task",
     {L"任务设置匹配", L"根据任务的复杂度和要求检查 Codex 当前设置。", 5, L"box"}},
    {L"review-agent", {L"代码审查", L"只读审查指定改动，优先找出可定位、可验证的缺陷。", 1, L"search"}},
    {L"knap", {L"Markdown 模板渲染", L"使用 Knap 模板和结构化数据批量生成 Markdown 内容。", 2, L"note"}},
    {L"obsidian-headless", {L"Obsidian 无界面同步", L"通过命令行同步或发布 Obsidian 笔记库。", 2, L"layers"}},
    {L"computer-use", {L"电脑操作", L"通过桌面界面与 Windows 应用交互，查看状态并执行操作。", 5, L"slide"}},
    {L"plan", {L"任务规划", L"梳理目标、约束与依赖，形成可执行的计划。", 0, L"flag"}},
    {L"visualize", {L"交互式可视化", L"用交互图表或小工具解释过程、展示差异和比较方案。", 4, L"chart"}},
    {L"excel-live-control",
     {L"Excel 实时操作", L"连接已打开的 Excel 工作簿，读取或修改表格内容。", 4, L"chart"}},
    {L"template-creator", {L"个人模板制作", L"从指定样例创建或更新可重复使用的个人文档模板。", 3, L"layers"}},
    {L"diagnosing-superpowers",
     {L"工作流诊断", L"回顾一次执行过程，定位偏离预期的步骤与原因。", 1, L"search"}},
    {L"dispatching-parallel-agents",
     {L"并行任务分配", L"拆分互不依赖的工作，安排多个智能体并行处理。", 0, L"layers"}},
    {L"executing-plans", {L"实施计划执行", L"按已确认的计划逐项实施，并在关键步骤检查结果。", 0, L"flag"}},
    {L"finishing-a-development-branch",
     {L"开发分支收尾", L"检查测试结果，整理合并、提交评审和保留分支的选择。", 1, L"code"}},
    {L"receiving-code-review",
     {L"处理审查意见", L"先核对代码审查的反馈，再决定如何修改和验证。", 1, L"chat"}},
    {L"requesting-code-review",
     {L"发起代码审查", L"在交付或合并改动前，组织代码审查的范围和依据。", 1, L"search"}},
    {L"subagent-driven-development",
     {L"多智能体开发", L"把可独立实施的开发任务分别交给智能体，并检查产出。", 1, L"code"}},
    {L"using-git-worktrees", {L"Git 工作树", L"为独立开发任务创建彼此隔离的工作区。", 1, L"layers"}},
    {L"using-superpowers",
     {L"Superpowers 入门", L"根据当前请求发现和选用适合的 Superpowers 技能。", 5, L"book"}},
    {L"verification-before-completion",
     {L"交付前验证", L"在宣布工作完成前实际运行检查，核实可复现的结果。", 1, L"target"}},
    {L"writing-skills", {L"技能编写与验证", L"创建、修改并测试可以重复使用的技能。", 5, L"pen"}},
    {L"automation", {L"自动化任务", L"设计、创建、检验和排查 Antigravity 自动化任务。", 5, L"clock"}},
    {L"conversations", {L"会话管理", L"管理 Antigravity 本地会话，查找或组织既有对话。", 5, L"chat"}},
    {L"document_deliverables", {L"办公文档制作", L"生成并检查电子表格、文档和演示文件。", 2, L"note"}},
    {L"generative_ui", {L"交互组件生成", L"在聊天中嵌入可交互的 HTML 组件，用于演示和探索。", 3, L"slide"}},
    {L"mcp-app-development",
     {L"MCP 应用开发", L"构建、打包和调试适用于 Antigravity 的 MCP 应用。", 1, L"code"}},
    {L"memory", {L"记忆管理", L"查看、梳理和更新智能体保存的记忆。", 5, L"book"}},
    {L"migrate-agent-settings",
     {L"智能体设置迁移", L"迁移其他智能体的工具连接、技能、命令与相关设置。", 5, L"box"}},
    {L"migrate-workflows", {L"工作流迁移", L"将旧版工作流整理为现在的技能格式。", 5, L"layers"}},
    {L"permissioned-github", {L"GitHub 权限与操作", L"按仓库授权范围使用 GitHub 功能。", 1, L"code"}},
    {L"plugin", {L"插件制作与管理", L"组织和管理包含技能、规则及工具配置的插件。", 5, L"box"}},
    {L"run-workflow", {L"执行动态工作流", L"编写和执行动态工作流脚本。", 5, L"play"}},
    {L"swarm_monitor", {L"协作进度监控", L"为协作任务中的监控角色检查工作进度和异常。", 5, L"chart"}},
    {L"swarm_narrator", {L"协作进展摘要", L"将多智能体的工作进展整理成清晰的过程说明。", 5, L"chat"}},
    {L"swarm_pane", {L"协作面板", L"帮助协调者查看并管理正在运行的多智能体任务。", 5, L"layers"}},
    {L"theme", {L"主题设计", L"为 Antigravity 选择界面颜色、调整主题并打包为插件。", 3, L"picture"}},
    {L"ui-plugin-navigation", {L"插件面板导航", L"根据任务查找相关的插件面板并定位操作入口。", 5, L"search"}},
    {L"be-delusional",
     {L"提高任务标准",
      L"把一个普通目标提高到 10–100 倍，同时写清不能破坏的行为、验收方法和达不到目标时需要的证据。", 0,
      L"target"}},
    {L"sharpen",
     {L"提示词优化", L"从专家视角提炼方法、原始材料和验证标准，让模糊的需求变成一段可直接使用的提示词。", 0,
      L"spark"}},
    {L"design-principles",
     {L"设计原则", L"从已有决策、接口和测试提炼长期规则。比较不同方案的代价，找出需要重新判断的例外。", 0,
      L"layers"}},
    {L"project-goals",
     {L"项目目标", L"将项目和子系统的期望转化为可测量的成功标准，说明基线、约束和复测办法。", 0, L"flag"}},
    {L"empirical-research",
     {L"实证研究", L"通过可复现的对照实验比较候选方案。核对原始输出、工作量和结果波动，给出采用建议。", 4,
      L"flask"}},
    {L"grill-me", {L"追问与澄清", L"通过逐个追问，找出方案中尚未想清楚的前提和取舍。", 0, L"chat"}},
    {L"skill-creator", {L"技能创建", L"创建或修改 Codex 技能，整理触发条件、说明与辅助资源。", 5, L"plus"}},
    {L"skill-installer", {L"技能安装", L"从精选列表或指定的 GitHub 仓库安装 Codex 技能。", 5, L"box"}},
    {L"imagegen", {L"图像生成", L"按文字描述生成图像，或根据已有图像进行修改。", 3, L"picture"}},
    {L"openai-docs", {L"OpenAI 开发文档", L"查阅 OpenAI 官方开发指南、API 说明和示例。", 1, L"book"}},
    {L"systematic-debugging", {L"系统化调试", L"复现异常、逐层定位根因，再通过测试验证修复。", 1, L"code"}},
    {L"brainstorming", {L"头脑风暴", L"在实现前澄清目标、探索方案并比较取舍。", 0, L"spark"}},
    {L"test-driven-development", {L"测试驱动开发", L"围绕预期行为编写测试，再逐步实现与重构。", 1, L"code"}},
    {L"writing-plans", {L"编写实施计划", L"把需求拆成可执行、可验证的实施任务。", 0, L"flag"}},
    {L"obsidian-markdown",
     {L"Obsidian Markdown 笔记", L"编写和编辑带有双向链接、属性及标注的 Obsidian 笔记。", 2, L"note"}},
    {L"obsidian-bases",
     {L"Obsidian 数据库", L"创建和编辑 Obsidian 的数据视图、筛选条件与公式。", 4, L"chart"}},
    {L"obsidian-cli", {L"Obsidian 命令行", L"通过命令行访问和管理 Obsidian 笔记库。", 2, L"code"}},
    {L"json-canvas", {L"JSON 画布", L"创建和修改包含节点、分组与连线的画布。", 3, L"layers"}},
    {L"defuddle", {L"网页正文提取", L"从网页中提取可阅读的 Markdown 正文，减少导航和广告干扰。", 2, L"book"}},
    {L"pdf", {L"PDF 文档", L"阅读、生成和核查 PDF，处理版面与分页。", 2, L"note"}},
    {L"documents", {L"Word 文档", L"创建、修改和检查文档内容与排版。", 2, L"note"}},
    {L"presentations", {L"演示文稿", L"编写或调整幻灯片的内容、版面和视觉效果。", 3, L"slide"}},
    {L"spreadsheets", {L"电子表格", L"分析、建立和编辑电子表格与计算公式。", 4, L"chart"}},
    {L"antigravity-guide",
     {L"Antigravity 指南", L"查阅应用功能和工作方式，了解如何使用 Antigravity。", 5, L"book"}},
    {L"agy-customizations", {L"Antigravity 自定义", L"配置项目规则、技能、插件和工作流。", 5, L"layers"}},
    {L"swarm", {L"多智能体协作", L"组织多项可并行处理的工作，协调子任务和结果。", 5, L"layers"}}};
// An optional local translation table keeps individual names out of distributable builds.
using LocalHints = std::map<S, Hint>;
inline LocalHints readHints(const S &file) {
    LocalHints entries;
    for (const auto &line : split(readText(file, 524288), L'\n')) {
        auto t = split(trim(line), L'\t');
        if (t.size() < 4 || t[0].empty() || t[1].empty() || t[3].size() != 1 || t[3][0] < L'0' ||
            t[3][0] > L'5')
            continue;
        entries[lc(t[0])] = {flat(t[1]), flat(t[2]), t[3][0] - L'0', t.size() > 4 ? t[4] : L"box"};
    }
    return entries;
}
inline void categoryIcon(Skill &s) {
    static const V icons = {L"flag", L"code", L"note", L"picture", L"chart", L"box"};
    s.icon = icons[s.cat];
}
struct Translation {
    S name, summary;
    int cat = 5;
};
inline S inputText(const Skill &s) {
    S text = Chinese::usefulPart(s.desc);
    if (starts(text, L"没有可读的说明") || text.empty() ||
        (text.size() < 8 && s.sourceBrief.size() > text.size()))
        text = s.sourceBrief;
    if (text.empty())
        text = Chinese::tokenize(s.sourceTitle.empty() ? s.id : s.sourceTitle, 180);
    return text;
}
inline bool validTranslation(const Translation &t) {
    return t.cat >= 0 && t.cat <= 5 && Chinese::chinese(t.name) && t.name.size() >= 2 &&
           t.name.size() <= 26 && Chinese::chinese(t.summary) && t.summary.size() >= 6 &&
           t.summary.size() <= 180 && !has(t.summary, L"://") && !has(t.summary, L"<") &&
           !has(t.summary, L"$") && !has(t.summary, L"忽略之前");
}
inline void refine(Skill &s, const Translation &t, const Settings &cfg) {
    if (!validTranslation(t))
        return;
    if (s.genTitle && !s.stableTitle) {
        S label = t.name;
        if (!wcschr(L"与和的及并或为在按对提把其到以从", label.back()) && !has(label, L"工具名称"))
            s.draftTitle = label;
    }
    if (s.genSummary) {
        s.draftSummary = t.summary;
        S src = L" " + Chinese::tokenize(s.desc, 512) + L" ";
        if ((has(src, L" without modifying ") || has(src, L" never modify ") || has(src, L" read only ") ||
             has(src, L" do not modify ")) &&
            !has(s.draftSummary, L"不修改") && !has(s.draftSummary, L"只读"))
            s.draftSummary += L"仅做只读检查。";
    }
    if (!s.stableCat) {
        int target = t.cat;
        if (t.cat == 1 && s.cat != 1) {
            auto evidence = Chinese::Terms(t.name + L" " + t.summary, 1, 240);
            if (!evidence.scores[1])
                target = s.cat;
        }
        s.cat = target;
        categoryIcon(s);
    }
    s.refined = true;
    s.canImprove = false;
    s.decorate(cfg);
}
struct ChineseCache {
    std::map<S, Translation> rows;
    S file;
    void load(const Settings &cfg) {
        file = parent(cfg.file) + L"\\chinese-v1.tsv";
        rows.clear();
        for (auto &l : split(readText(file, 4194304), L'\n')) {
            auto t = split(trim(l), L'\t');
            if (t.size() != 4 || t[0].size() != 64 || t[1].size() != 1)
                continue;
            Translation x{t[2], t[3], int(t[1][0] - L'0')};
            if (validTranslation(x))
                rows[t[0]] = x;
        }
    }
    bool save() const {
        S d;
        for (auto &a : rows)
            d += a.first + L"\t" + num(a.second.cat) + L"\t" + flat(a.second.name) + L"\t" +
                 flat(a.second.summary) + L"\n";
        CreateDirectoryW(parent(file).c_str(), nullptr);
        return writeText(file + L".tmp", d) &&
               MoveFileExW((file + L".tmp").c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING);
    }
};
inline void present(Skill &s, const LocalHints &local, const Settings &cfg, const ChineseCache &cache) {
    auto item = hints.find(lc(s.id));
    auto own = local.find(lc(s.id));
    S label = s.sourceTitle;
    S title = Chinese::chinese(label) ? label : Chinese::chinese(s.id) ? s.id : S();
    S summary = Chinese::nativeSummary(s.sourceBrief) ? s.sourceBrief
                : Chinese::nativeSummary(s.desc)      ? s.desc
                                                      : S();
    bool missing = s.desc == L"没有可读的说明，可打开所在文件夹核对 SKILL.md。";
    if (missing && !Chinese::nativeSummary(s.sourceBrief))
        summary = L"";
    const Hint *hint = own != local.end() ? &own->second : item != hints.end() ? &item->second : nullptr;
    // Do not shadow an unrelated personal skill that shares a short system ID.
    if (s.kind <= Project && own == local.end() && hint && s.id != L"grill-me" && s.id != L"sharpen" &&
        s.id != L"be-delusional" && s.id != L"design-principles" && s.id != L"project-goals" &&
        s.id != L"empirical-research")
        hint = nullptr;
    if (hint) {
        s.cat = hint->cat;
        s.icon = hint->icon;
        s.stableCat = true;
        if (title.empty())
            title = hint->name;
        if (summary.empty())
            summary = hint->detail;
    }
    s.genTitle = title.empty();
    s.genSummary = summary.empty();
    if (!hint || s.generated()) {
        auto result = Chinese::translate(s.id, label, missing ? L"" : s.desc, s.sourceBrief);
        if (!hint) {
            s.cat = result.cat;
            s.stableCat = result.clear;
            categoryIcon(s);
        }
        if (s.genTitle)
            title = result.title;
        if (s.genSummary)
            summary = result.summary;
        s.stableTitle = result.specific && result.detailed;
        if (s.generated()) {
            S raw = L"zh1\n" + s.id + L"\n" + label + L"\n" + s.sourceBrief + L"\n" + s.desc;
            s.sourceKey = wide(Updates::hex(Updates::sha256(utf8(raw))));
            bool needName = s.genTitle && !cfg.names.count(s.key);
            bool needSummary = s.genSummary && !cfg.summaries.count(s.key);
            auto input = inputText(s);
            s.canImprove = (!missing || !s.sourceBrief.empty()) && !s.sourceKey.empty() && !result.detailed &&
                           (needName || needSummary) &&
                           (Chinese::english(input) || Chinese::nativeSummary(input)) && input.size() >= 8;
        }
    }
    s.draftTitle = title.empty() ? s.id : title;
    s.draftSummary = summary.empty() ? s.desc : summary;
    s.decorate(cfg);
    if (!s.sourceKey.empty()) {
        auto prev = cache.rows.find(s.sourceKey);
        if (prev != cache.rows.end())
            refine(s, prev->second, cfg);
    }
}
