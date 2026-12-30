#pragma once
#include "base.h"
#include "zh_terms.h"
#include "zh_patterns.h"
#include <array>
#include <unordered_map>
namespace Chinese {
inline bool han(wchar_t c) {
    return (c >= 0x3400 && c <= 0x9fff) || (c >= 0xf900 && c <= 0xfaff);
}
inline bool chinese(const S &s) {
    return std::any_of(s.begin(), s.end(), han);
}
inline bool nativeSummary(const S &s) {
    auto h = std::count_if(s.begin(), s.end(), han);
    return h >= 2 && (h * 16 >= (int)s.size() || (h >= 4 && han(s[0])));
}
inline S compact(S text, int maxLen) {
    text = flat(text);
    if ((int)text.size() <= maxLen)
        return text;
    auto pos = text.find_last_of(L".!?。！？；", maxLen - 1);
    if (pos != S::npos && pos >= (size_t)maxLen / 3)
        return trim(text.substr(0, pos + 1));
    pos = text.find_last_of(L" ，,、", maxLen - 2);
    if (pos == S::npos || pos < (size_t)maxLen / 2)
        pos = maxLen - 2;
    if (pos && text[pos - 1] >= 0xd800 && text[pos - 1] <= 0xdbff)
        --pos;
    return trim(text.substr(0, pos)) + L"…";
}
struct Noun {
    S word;
    int category = 5, weight = 0;
};
struct Verb {
    S label, action;
};
struct Lexicon {
    std::unordered_map<S, Noun> objects;
    std::unordered_map<S, Verb> actions;
    std::map<S, int> zh;
    Lexicon() {
        for (auto &row : split(nouns, L'\n')) {
            auto t = split(row, L'|');
            if (t.size() != 3 || t[0].empty())
                continue;
            int cat = t[0][0] - L'0';
            int strength = ends(t[0], L"+") ? 7 : ends(t[0], L"-") ? 1 : 4;
            if (strength > 1 && chinese(t[1]))
                zh.emplace(t[1], cat);
            for (auto &a : split(t[2], L','))
                objects.emplace(a, Noun{t[1], cat, strength});
        }
        for (auto &row : split(verbs, L'\n')) {
            auto t = split(row, L'|');
            if (t.size() != 3)
                continue;
            for (auto &a : split(t[2], L','))
                actions.emplace(a, Verb{t[0], t[1]});
        }
    }
    S stem(S key) const {
        if (key.size() < 4 || actions.count(key) || objects.count(key))
            return key;
        auto known = [&](const S &s) { return objects.count(s) || actions.count(s); };
        for (const auto &end : {L"ies", L"ing", L"ed", L"es", L"s"}) {
            size_t n = wcslen(end);
            if (key.size() <= n + 1 || !ends(key, end))
                continue;
            S root = key.substr(0, key.size() - n);
            if (n == 3 && ends(key, L"ies") && known(root + L"y"))
                return root + L"y";
            if (known(root))
                return root;
            if (known(root + L"e"))
                return root + L"e";
            if (root.size() > 2 && root.back() == root[root.size() - 2] &&
                known(root.substr(0, root.size() - 1)))
                return root.substr(0, root.size() - 1);
        }
        return key;
    }
};
inline const Lexicon &dict() {
    static const Lexicon data;
    return data;
}
inline S tokenize(const S &text, size_t limit) {
    S out;
    out.reserve(std::min(text.size(), limit) + 6);
    wchar_t last = 0;
    for (size_t i = 0; i < text.size() && i < limit; ++i) {
        wchar_t c = text[i], next = i + 1 < text.size() ? text[i + 1] : 0;
        bool upper = c >= L'A' && c <= L'Z';
        if (upper && ((last >= L'a' && last <= L'z') ||
                      (last >= L'A' && last <= L'Z' && next >= L'a' && next <= L'z')))
            out += L' ';
        if (upper)
            out += wchar_t(c + 32);
        else if ((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9'))
            out += c;
        else if (!out.empty() && out.back() != L' ')
            out += L' ';
        last = c;
    }
    // Split CamelCase identifiers while preserving familiar acronyms and product names.
    static const std::pair<const wchar_t *, const wchar_t *> aliases[] = {
        {L" ar xiv ", L" arxiv "},           {L" la te x ", L" latex "},
        {L" la tex ", L" latex "},           {L" web p ", L" webp "},
        {L" type script ", L" typescript "}, {L" java script ", L" javascript "},
        {L" you tube ", L" youtube "},       {L" open street map ", L" openstreetmap "},
        {L" bib te x ", L" bibtex "},        {L" bib tex ", L" bibtex "},
        {L" power shell ", L" powershell "}, {L" power point ", L" powerpoint "},
        {L" git hub ", L" github "},         {L" my sql ", L" mysql "},
        {L" postgre sql ", L" postgresql "}, {L" sq lite ", L" sqlite "},
        {L" geo json ", L" geojson "}};
    out = L" " + out + L" ";
    for (auto &a : aliases)
        if (out.find(a.first) != S::npos)
            out = replace(out, a.first, a.second);
    return trim(out);
}
struct Terms {
    V words;
    S line;
    std::vector<std::pair<int, Noun>> topics;
    std::vector<std::pair<int, Verb>> actions;
    std::array<int, 6> scores{};
    explicit Terms(const S &text, int weight, size_t limit) {
        auto &lex = dict();
        line = tokenize(text, limit);
        words = split(line, L' ');
        line = L" " + line + L" ";
        int through = -1, verbEnd = -1;
        std::set<S> counted;
        for (int i = 0; i < (int)words.size(); ++i) {
            if (words[i].empty())
                continue;
            S phrase;
            int nounLen = 0, verbLen = 0;
            Noun noun;
            Verb verb;
            for (int j = i; j < (int)words.size() && j < i + 4; ++j) {
                if (j != i)
                    phrase += L' ';
                S token = words[j];
                auto term = phrase + token;
                auto a = lex.objects.find(term);
                auto b = lex.actions.find(term);
                if (a == lex.objects.end() || b == lex.actions.end()) {
                    auto stem = lex.stem(token);
                    if (token != stem) {
                        if (a == lex.objects.end())
                            a = lex.objects.find(phrase + stem);
                        if (b == lex.actions.end())
                            b = lex.actions.find(phrase + stem);
                    }
                }
                phrase += token;
                if (a != lex.objects.end()) {
                    noun = a->second;
                    nounLen = j - i + 1;
                }
                if (b != lex.actions.end()) {
                    verb = b->second;
                    verbLen = j - i + 1;
                }
            }
            bool command = i == 0 && verbLen && nounLen == 1 && words.size() > 1 &&
                           (words[i] == L"build" || words[i] == L"design" || words[i] == L"plan" ||
                            words[i] == L"test" || words[i] == L"schedule" || words[i] == L"archive" ||
                            words[i] == L"report" || words[i] == L"tag");
            if (i > through && nounLen && !command) {
                through = i + nounLen - 1;
                if (counted.insert(noun.word).second) {
                    topics.emplace_back(i, noun);
                    scores[noun.category] += noun.weight * weight + (i < 8 ? 1 : 0);
                }
            }
            if (i > verbEnd && verbLen) {
                verbEnd = i + verbLen - 1;
                bool neg = i > 0 && (words[i - 1] == L"not" || words[i - 1] == L"never" ||
                                     words[i - 1] == L"without" || words[i - 1] == L"no" ||
                                     words[i - 1] == L"avoid" || words[i - 1] == L"avoids");
                if (words[i] == L"removed" || words[i] == L"deleted" || words[i] == L"changed")
                    neg = true;
                if (!neg)
                    actions.emplace_back(i, verb);
            }
        }
        if (chinese(text)) {
            S zh = text.substr(0, limit);
            for (auto &item : lex.zh)
                if (has(zh, item.first))
                    scores[item.second] += weight * 4;
        }
    }
    bool contains(const S &s) const { return has(line, L" " + s + L" "); }
    bool action(const S &s) const {
        for (auto &a : actions)
            if (a.second.label == s)
                return true;
        return false;
    }
    bool topic(const S &s) const {
        for (auto &a : topics)
            if (a.second.word == s)
                return true;
        return false;
    }
    Noun best() const {
        Noun n;
        int best = 0;
        for (auto &p : topics) {
            int score = p.second.weight * 3 - std::min(p.first, 16);
            if (score > best) {
                n = p.second;
                best = score;
            }
        }
        return n;
    }
    Verb verb() const {
        for (auto &a : actions)
            if (a.first < 18)
                return a.second;
        return {};
    }
};
inline S join(const V &parts, const S &sep = L"、") {
    S r;
    for (auto &x : parts)
        if (!x.empty()) {
            if (!r.empty())
                r += sep;
            r += x;
        }
    return r;
}
inline S shortForm(S s) {
    if (s == L"PDF 文档")
        return L"PDF";
    if (s == L"Excel 表格")
        return L"Excel";
    if (s == L"CSV 表格")
        return L"CSV";
    if (s == L"Word 文档")
        return L"Word";
    if (s == L"演示文稿")
        return L"PPT";
    return s;
}
inline S gap(const S &a, const S &b) {
    return a.empty() || b.empty() || han(a.back()) == han(b.front()) ? L"" : L" ";
}
inline S together(const S &a, const S &b) {
    return a + gap(a, b) + b;
}
inline bool isFormat(const S &s) {
    static const std::set<S> names = {L"PDF 文档", L"Excel 表格", L"CSV 表格", L"Word 文档",
                                      L"Markdown", L"JSON",       L"YAML",     L"XML",
                                      L"电子表格", L"演示文稿",   L"矢量图"};
    return names.count(s) != 0;
}
inline S usefulPart(S s) {
    s = flat(s);
    S lower = lc(s);
    for (auto &boundary : {L" use when", L" use this skill when", L" triggers:", L" trigger:", L" examples:",
                           L" not for:", L" do not use", L" invoke when", L" use for requests",
                           L" use whenever", L" don't use", L" not intended for", L" including ",
                           L" for example,", L" such as ", L" — ", L" always use ", L" not suitable for "}) {
        size_t pos = lower.find(boundary);
        if (pos >= 20 && pos != S::npos) {
            s.resize(pos);
            lower.resize(pos);
        }
    }
    for (auto &prefix : {L"use this skill when the user wants to ", L"use this skill when you need to ",
                         L"use this skill when ", L"use this skill to ", L"when the user wants to ",
                         L"use when you need to ", L"when asked to ", L"a tool to ", L"a skill for ",
                         L"use when the user wants to ", L"use when ", L"this skill helps you ",
                         L"this skill is designed to ", L"this skill ", L"this tool "}) {
        if (starts(lower, prefix)) {
            s = s.substr(wcslen(prefix));
            break;
        }
    }
    return compact(s, 460);
}
inline Result translate(const S &id, const S &display, const S &description, const S &brief) {
    S body = usefulPart(description), name = display.empty() ? id : display + L" " + id;
    Terms heading(name, 3, 220), text(body, 2, 460), small(brief, 2, 220);
    auto topic = [&](const S &s) { return text.topic(s) || heading.topic(s) || small.topic(s); };
    auto says = [&](const S &s) { return text.contains(s) || heading.contains(s) || small.contains(s); };
    auto scores = heading.scores;
    for (int i = 0; i < 6; i++)
        scores[i] += text.scores[i] + small.scores[i];
    auto add = [&](int c, int w) { scores[c] += w; };
    auto any = [&](const wchar_t *choices) {
        for (auto &s : split(choices, L'|'))
            if (says(s))
                return true;
        return false;
    };
    auto action = [&](const S &s) {
        return text.action(s) || small.action(s) || (text.actions.empty() && heading.action(s));
    };
    auto compound = describe(topic, any, action);
    if (!compound.title.empty())
        return compound;
    if (any(L"refactor|refactoring|bug|debug|compiler|lint|debugger|pull request|test suite|code review|unit "
            L"tests|backend|ci cd|git branches|deploy|deployment|rust"))
        add(1, 23);
    if (any(L"translate|summarize|rewrite|proofread|draft|transcribe|meeting|meetings|grammar"))
        add(2, 11);
    if (any(L"ui design|pitch deck|poster|presentation|slides|design system|logo|color palette|web "
            L"design|webpage design|powerpoint|figma"))
        add(3, 21);
    if (any(L"literature|dataset|datasets|experiments|research|statistical|data "
            L"analysis|prediction|predict|arxiv|academic papers|excel|data visualization"))
        add(4, 17);
    if (any(L"rename|backup|synchronize|sync|notify|schedule|reminder|automate|automatically|backup files"))
        add(5, 12);
    if (any(L"strategy|prioritize|brainstorm|planning|roadmap|plan|decision "
            L"making|requirements|brainstorming|prompt"))
        add(0, 14);
    auto best = std::max_element(scores.begin(), scores.end());
    Result r;
    r.cat = (*best) ? int(best - scores.begin()) : 5;
    auto named = heading.best(), mentioned = text.best(), quick = small.best();
    Noun what = named;
    if (what.weight < 4 || (mentioned.weight > what.weight && mentioned.category == r.cat) ||
        (named.weight <= 4 && mentioned.weight >= 4 && !text.actions.empty() && !text.topic(named.word)))
        what = mentioned;
    if (what.weight < 4 && quick.weight > what.weight)
        what = quick;
    if (named.weight == 4 && mentioned.weight == 4 && named.category != r.cat && mentioned.category == r.cat)
        what = mentioned;
    Verb verb = text.verb();
    if (verb.label.empty())
        verb = small.verb();
    if (verb.label.empty())
        verb = heading.verb();
    auto set = [&](int cat, S name, S summary) {
        r.cat = cat;
        r.title = std::move(name);
        r.summary = std::move(summary);
        return r;
    };
    if (topic(L"书签") && any(L"duplicate|duplicates|deduplicate|dedupe")) {
        bool rm =
            any(L"remove|removes|delete|deletes|dedupe|deduplicate") && !any(L"without|not|never|read only");
        S s = rm ? L"清理重复的浏览器书签" : L"查找重复的浏览器书签";
        if (any(L"repair|repairs|fix|fixes") && any(L"broken|dead|invalid"))
            s += L"，修复失效链接";
        return set(5, rm ? L"浏览器书签去重" : L"重复书签检查", s + L"。");
    }
    if (topic(L"提交说明") && any(L"generate|generates|write|writes|create|creates|draft")) {
        return set(1, L"Git 提交说明",
                   says(L"staged") ? L"根据 Git 暂存区的改动撰写提交说明。"
                                   : L"根据代码改动撰写 Git 提交说明。");
    }
    if (topic(L"语音合成") || (topic(L"文本") && topic(L"文字配音"))) {
        return set(3, L"文本转语音",
                   says(L"voices") ? L"用不同的声音将文字朗读成音频。" : L"将文本合成为语音。");
    }
    if (topic(L"对比度") || topic(L"配色对比度")) {
        if (!topic(L"品牌配色") && !topic(L"配色方案") &&
            any(L"check|checks|detect|detects|audit|inspect|test")) {
            S place = any(L"website|websites|web|page|pages") ? L"网页" : L"界面";
            return set(3, L"配色对比度检查", L"检查" + place + L"中的颜色对比度，找出不易辨认的配色。");
        }
    }
    if (topic(L"技能") && any(L"find|search|discover|locate|install|installs")) {
        bool install = any(L"install|installs") && !any(L"not|without|never|read only");
        return set(5, install ? L"技能查找与安装" : L"技能查找",
                   install ? L"查找符合需求的 AI 技能并安装。" : L"按需求查找合适的 AI 技能。");
    }
    if ((topic(L"会议纪要") || topic(L"会议")) && topic(L"待办事项")) {
        V things{L"待办事项"};
        if (topic(L"负责人"))
            things.push_back(L"负责人");
        if (topic(L"截止日期"))
            things.push_back(L"截止日期");
        S s = L"从会议记录中提取" + join(things);
        if (topic(L"Markdown"))
            s += L"，整理成 Markdown 清单";
        return set(2, L"会议任务清单", s + L"。");
    }
    if ((topic(L"合并请求") || topic(L"代码审查")) &&
        any(L"review|reviews|check|inspect|reviewer|analyze|audit|find|checks")) {
        S lang;
        for (auto &l : {L"Rust", L"Python", L"Java", L"JavaScript", L"TypeScript"})
            if (topic(l)) {
                lang = l;
                break;
            }
        S s = L"审查" + (lang.empty() ? S() : L" " + lang + L" ") +
              (topic(L"合并请求") ? L"合并请求" : L"代码改动");
        if (topic(L"竞态条件"))
            s += L"，排查竞态条件";
        else if (any(L"regression|regressions"))
            s += L"，排查回归问题";
        else if (topic(L"缺陷") || topic(L"错误"))
            s += L"，查找潜在错误";
        if (topic(L"单元测试"))
            s += any(L"suggest|propose|recommend") ? L"，给出单元测试建议" : L"，关注单元测试";
        else if (topic(L"测试覆盖率"))
            s += L"，检查测试覆盖率";
        else if (any(L"missing tests|untested"))
            s += L"，指出缺少测试的部分";
        if (any(L"recommend fixes|suggest fixes|propose fixes"))
            s += L"，给出修复建议";
        return set(1, together(lang, topic(L"合并请求") ? L"合并请求审查" : L"代码审查"), s + L"。");
    }
    if ((topic(L"Git 分支") || (topic(L"Git") && topic(L"分支"))) &&
        any(L"stale|unused|obsolete|inactive|old")) {
        S s = L"查找长期未使用的 Git 分支";
        if (says(L"large") && topic(L"文件"))
            s += L"，检查大文件";
        if (says(L"cleanup"))
            s += L"，给出清理建议";
        if (says(L"never modify") || says(L"read only") || says(L"without modifying"))
            s += L"。只读检查，不更改仓库";
        return set(1, L"Git 分支检查", s + L"。");
    }
    if (topic(L"发票") && (topic(L"文字识别") || any(L"extract|extracts|read|parse|scanned"))) {
        V fields;
        if (says(L"vendor") || says(L"supplier"))
            fields.push_back(L"供应商");
        if (topic(L"日期"))
            fields.push_back(L"日期");
        if (says(L"tax"))
            fields.push_back(L"税额");
        if (any(L"amount|amounts|total|totals"))
            fields.push_back(L"金额");
        S item = any(L"receipt|receipts") ? L"票据" : L"发票";
        S s = topic(L"文字识别") ? L"用 OCR 识别" + item : L"提取" + item + L"信息";
        if (!fields.empty())
            s += L"中的" + join(fields);
        if (topic(L"Excel 表格") || says(L"excel"))
            s += L"，导出到 Excel 表格";
        else if (topic(L"CSV 表格"))
            s += L"，导出为 CSV 文件";
        return set(4, item + L"信息提取", s + L"。");
    }
    if (topic(L"卫星轨迹") || ((topic(L"卫星") || topic(L"卫星切换")) && topic(L"轨迹"))) {
        S s = (any(L"plot|plots|draw|visualize|draws") ? L"绘制" : L"分析") + S(L"卫星轨迹");
        if (topic(L"信噪比"))
            s += L"，对比信噪比";
        if (topic(L"卫星切换") || says(L"handover"))
            s += topic(L"地面站") ? L"，按地面站汇总切换情况" : L"，汇总切换情况";
        return set(4, L"卫星轨迹分析", s + L"。");
    }
    if (topic(L"星表") && any(L"match|matching|cross match")) {
        S s = says(L"sky position") ? L"按天球位置交叉匹配星表" : L"对不同星表进行交叉匹配";
        if (any(L"duplicate|duplicates"))
            s += L"，报告可能重复的天体";
        return set(4, L"星表交叉匹配", s + L"。");
    }
    if ((topic(L"数据库") || topic(L"PostgreSQL") || topic(L"MySQL") || topic(L"SQLite")) &&
        any(L"back up|backup|backs up|backups") && any(L"restore|restored|restorable|recover|recovery")) {
        S name = topic(L"PostgreSQL") ? L"PostgreSQL"
                 : topic(L"MySQL")    ? L"MySQL"
                 : topic(L"SQLite")   ? L"SQLite"
                                      : L"数据库";
        return set(1, L"数据库备份与恢复",
                   L"备份" + together(name, topic(L"表格") ? L"数据表" : L"数据") + L"，验证备份能否恢复。");
    }
    if ((topic(L"配色方案") || topic(L"品牌配色")) &&
        any(L"create|extract|generate|derive|generates|palette")) {
        S title = topic(L"品牌配色") ? L"品牌配色" : L"配色方案";
        S s = topic(L"产品照片")                 ? L"从产品照片提取"
              : topic(L"图片") || topic(L"照片") ? L"从图片提取"
                                                 : L"生成";
        s += title;
        if (topic(L"对比度"))
            s += says(L"wcag") ? L"，按 WCAG 检查对比度" : L"，检查颜色对比度";
        if (says(L"export") && says(L"design tokens"))
            s += L"，导出设计变量";
        return set(3, title + L"生成", s + L"。");
    }
    if (topic(L"电池寿命") && any(L"predict|predicts|prediction|estimate|estimates")) {
        S s = topic(L"曲线") ? (says(L"discharge") ? L"根据充放电曲线" : L"根据观测曲线") : L"";
        return set(4, L"电池寿命预测",
                   s + L"预测" + (topic(L"锂电池") ? L"锂离子电池" : L"电池") + L"的剩余使用寿命。");
    }
    if ((topic(L"重复文件") || (topic(L"文件") && any(L"duplicates|duplicate|dedupe|deduplicate")))) {
        bool drop = any(L"remove|delete|deletes|removes") && !any(L"never|without|not|no|read only");
        S s = L"在指定目录中查找重复文件";
        if (any(L"hash|hashes|checksum|checksums"))
            s = L"比较文件校验值，识别重复文件";
        if (drop)
            s += L"，清理重复项";
        else if (any(L"without deleting|never delete|read only|do not delete|no deletion"))
            s += L"，不删除原文件";
        return set(5, drop ? L"重复文件清理" : L"重复文件查找", s + L"。");
    }
    if ((topic(L"文献检索") || topic(L"研究论文") || topic(L"论文") || topic(L"文献")) &&
        any(L"search|find|retrieve|searches|finds|look up")) {
        S s = says(L"arxiv") ? L"在 arXiv 检索相关论文" : L"检索相关文献";
        if (any(L"summarize|summaries|summarizes|summary"))
            s += L"，概括研究要点";
        if (says(L"bibtex"))
            s += L"，整理 BibTeX 引用";
        return set(4, says(L"arxiv") ? L"arXiv 论文检索" : L"文献检索", s + L"。");
    }
    if (topic(L"文件名") || topic(L"文件") || topic(L"照片")) {
        if (verb.label == L"重命名" || any(L"rename|renames|renaming|renamer")) {
            S obj = topic(L"照片") ? L"照片" : L"文件";
            S s = any(L"creation date|date created")        ? L"按创建日期"
                  : says(L"exif")                           ? L"按 EXIF 信息"
                  : any(L"date|dates|timestamp|timestamps") ? L"按日期"
                                                            : L"";
            if (any(L"batch|bulk|multiple"))
                s += L"批量";
            s += L"重命名" + obj;
            if (any(L"preview|dry run"))
                s += L"，可先预览改名结果";
            return set(5, obj + L"重命名", s + L"。");
        }
    }
    V formats;
    auto findFormats = [&](const Terms &t) {
        for (auto &a : t.topics) {
            auto &w = a.second.word;
            if (isFormat(w) && std::find(formats.begin(), formats.end(), w) == formats.end())
                formats.push_back(w);
        }
    };
    findFormats(text);
    if (formats.size() < 2)
        findFormats(heading);
    if (formats.size() >= 2 &&
        any(L"convert|converts|converter|conversion|export|exports|transform|turn|to|into|from")) {
        auto from = text.line.find(L" from "), to = text.line.find(L" to "), into = text.line.find(L" into ");
        if (from != S::npos && std::min(to, into) == S::npos &&
            (text.topics.empty() || text.topics.front().first == 0 || !starts(text.line, L" from "))) {
            S left = text.line.substr(0, from);
            Terms output(left, 1, 460);
            if (output.topic(formats[0]))
                std::swap(formats[0], formats[1]);
        }
        auto a = shortForm(formats[0]), b = shortForm(formats[1]);
        S s = together(together(L"将", formats[0]), together(L"转换为", formats[1]));
        if (any(L"preserve|preserving|keep|keeping") && topic(L"布局"))
            s += L"，保留原有布局";
        else if (any(L"preserve|preserving|keep|keeping") && topic(L"表格") &&
                 any(L"formatting|formats|format"))
            s += L"，保留表格和原有格式";
        return set((a == L"PPT" || b == L"PPT")                                     ? 3
                   : (a == L"Excel" || b == L"Excel" || b == L"CSV" || a == L"CSV") ? 4
                                                                                    : 2,
                   a + L" 转 " + b, s + L"。");
    }
    if (topic(L"文献综述"))
        return set(4, L"文献综述", L"围绕研究主题梳理相关文献，整理综述。");
    S object = what.word;
    if (what.weight < 4 || object.empty() || object == L"工具") {
        r.uncertain = true;
        static const V types = {L"规划助手", L"开发助手", L"写作助手", L"设计助手", L"研究助手", L"实用工具"};
        S base = compact(display.empty() ? id : display, 22);
        if (chinese(base))
            r.title = base;
        else
            r.title = types[r.cat] + L" · " + base;
        r.summary = body.empty() && brief.empty()
                        ? L"缺少功能说明。可按 Ctrl + F2 添加中文简介。"
                        : L"用途待核对。原文节选「" + compact(body.empty() ? brief : body, 94) + L"」";
        return r;
    }
    S noun = shortForm(object);
    if (!chinese(noun) && verb.label.empty())
        noun = object;
    if (verb.label.empty())
        verb = heading.verb();
    if (verb.label.empty()) {
        if (object == L"代码审查" || object == L"文献检索" || object == L"文字识别" ||
            object == L"持续集成" || object == L"翻译" || object == L"任务拆解" || object == L"项目规划" ||
            object == L"任务调度" || object == L"网页抓取" || object == L"网页搜索") {
            r.title = object;
            r.summary = L"用于" + object + L"，详见技能原文。";
            return r;
        }
        verb = {L"助手", L"协助处理"};
    }
    S lang;
    for (auto &l : {L"Python", L"Rust", L"React", L"Vue", L"Java", L"JavaScript", L"TypeScript", L"Docker",
                    L"GitHub", L"Excel"}) {
        if (topic(l) && noun != l && named.word == l && noun.size() < 7 && r.cat == 1) {
            lang = l;
            break;
        }
    }
    r.title = ends(noun, verb.label) ? noun : together(noun, verb.label);
    if (!lang.empty())
        r.title = together(lang, r.title);
    if (!chinese(r.title))
        r.title = together(r.title, L"助手");
    r.summary = together(verb.action, object);
    if (object == verb.label || starts(object, verb.action) || ends(object, verb.label)) {
        r.title = object;
        r.summary = L"用于" + object;
    }
    if (verb.label == L"摘要" && object == L"视频")
        r.summary = L"提炼视频中的内容要点";
    if (verb.label == L"摘要" && object == L"会议纪要")
        r.summary = L"将会议记录整理成简明的纪要";
    if (verb.label == L"提取" && topic(L"表格") && object == L"PDF 文档") {
        r.title = L"PDF 表格提取";
        r.summary = L"从 PDF 文档中提取表格";
    }
    if (verb.label == L"转换" && topic(L"图片") && topic(L"演示文稿")) {
        r.title = L"图片转 PPT";
        r.summary = L"将图片转换为演示文稿";
        r.cat = 3;
    }
    if (verb.label == L"测试" && (topic(L"网页应用") || topic(L"网站"))) {
        S s = says(L"playwright") ? L"用 Playwright 测试网页应用" : L"测试网页应用";
        if (topic(L"截图") || topic(L"浏览器截图"))
            s += L"，保存浏览器截图";
        return set(1, L"网页应用测试", s + L"。");
    }
    if (verb.label == L"翻译" && topic(L"英文") && topic(L"中文") && any(L"into chinese|to chinese")) {
        bool paper = topic(L"论文") || topic(L"研究论文");
        S s = paper                ? L"将英文论文翻译成中文"
              : topic(L"技术文档") ? L"将英文技术文档翻译成中文"
                                   : L"将英文内容翻译成中文";
        if (topic(L"数学公式") && any(L"keep|preserve|retain|preserving|without losing"))
            s += L"，保留原有公式";
        return set(2, paper ? L"论文英译中" : L"英译中", s + L"。");
    }
    if (any(L"batch|bulk") && !has(r.summary, L"批量"))
        r.summary = L"批量" + r.summary;
    for (auto &a : text.actions) {
        if (a.second.label == verb.label || a.first < 1 || a.first > 36)
            continue;
        if (text.words[a.first - 1] != L"and" && text.words[a.first - 1] != L"then" &&
            text.words[a.first - 1] != L"also")
            continue;
        if (a.second.label == L"提取" && text.words[a.first] == L"capture")
            continue;
        bool matched = false;
        for (auto &n : text.topics) {
            if (n.first <= a.first || n.first > a.first + 7 || n.second.word == object ||
                n.second.word == a.second.label)
                continue;
            if (has(r.summary, n.second.word))
                continue;
            r.summary += L"，" + together(a.second.action, n.second.word);
            matched = true;
            break;
        }
        if (matched)
            break;
    }
    if (any(L"read only|without modifying|never modify|do not modify|no changes"))
        r.summary += L"，不修改原始内容";
    if (!chinese(r.title))
        r.title += L" 助手";
    r.summary += L"。";
    return r;
}
} // namespace Chinese
