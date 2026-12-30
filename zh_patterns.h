#pragma once
#include "base.h"

namespace Chinese {
struct Result {
    S title, summary;
    int cat = 5;
    bool uncertain = false;
};

// Match combinations of subjects, actions and qualifiers in the source text.
// An empty result lets the general title and summary composer handle the entry.
template <class Topic, class Phrase, class Action>
inline Result describe(Topic topic, Phrase says, Action does) {
    auto make = [](int cat, S name, S summary) { return Result{std::move(name), summary + L"。", cat}; };
    const bool compare = does(L"对比"), summarize = does(L"摘要"),
               check = does(L"检查") || does(L"校验") || does(L"审查");
    const bool create = does(L"生成") || does(L"编写") || does(L"绘制") || does(L"设计");
    const bool analyse = does(L"分析") || does(L"评估");
    const bool publish = does(L"导出") || says(L"save as|output as");
    const bool readOnly =
        says(L"read only|without modifying|never modify|do not modify|no changes|do not change");
    auto language = [&]() -> S {
        for (auto l : {L"Python", L"Rust", L"TypeScript", L"JavaScript", L"Java", L"Go", L"Swift"})
            if (topic(l))
                return S(l) + L" ";
        return {};
    };

    // Planning and writing
    if (topic(L"路线图") && (create || does(L"规划") || does(L"排序"))) {
        S s = topic(L"项目目标") || topic(L"目标") ? L"根据项目目标制定路线图" : L"制定项目路线图";
        if (topic(L"里程碑"))
            s += L"，列出关键里程碑";
        if (does(L"排序") || topic(L"优先级"))
            s += says(L"impact") && says(L"cost") ? L"，按影响和成本排列需求优先级" : L"，整理需求优先级";
        return make(0, L"项目路线图", s);
    }
    if (topic(L"甘特图")) {
        S s = topic(L"项目排期") ? L"根据项目排期绘制甘特图" : L"用甘特图展示任务进度";
        if (says(L"critical path"))
            s += L"，标出关键路径";
        else if (says(L"critical tasks"))
            s += L"，标出关键任务";
        if (says(L"dependencies"))
            s += L"，展示任务依赖";
        return make(0, L"甘特图制作", s);
    }
    if (topic(L"项目进度") && (does(L"跟踪") || summarize || does(L"汇总"))) {
        S s = does(L"跟踪") ? L"跟踪项目进展" : L"汇总项目进展";
        if (says(L"weekly"))
            s += does(L"推送") ? L"，每周发送进度简报" : L"，整理成周报";
        return make(0, L"项目进度跟踪", s);
    }
    if (topic(L"用户反馈") && (does(L"分类") || analyse || summarize || does(L"整理"))) {
        S s = L"整理用户反馈";
        if (does(L"分类"))
            s += says(L"complaint|complaints") ? L"，对投诉进行分类" : L"，按主题分类";
        if (says(L"recurring|common|frequent"))
            s += L"，汇总反复出现的问题";
        return make(0, L"用户反馈整理", s);
    }
    if ((topic(L"合并请求") || topic(L"提交记录")) && topic(L"发布日志") && create)
        return make(1, L"发布日志生成",
                    topic(L"合并请求") && topic(L"提交记录") ? L"根据合并请求和提交记录编写发布日志"
                    : topic(L"合并请求")                     ? L"根据合并请求编写发布日志"
                                                             : L"根据提交记录撰写发布日志");
    if (topic(L"SQL 查询") && (does(L"优化") || topic(L"执行计划"))) {
        S s = does(L"优化") ? L"优化 SQL 查询" : L"分析 SQL 查询";
        if (topic(L"执行计划"))
            s += L"，检查查询执行计划";
        if (topic(L"执行耗时"))
            s += compare ? L"，对比执行耗时" : L"，检查执行耗时";
        return make(1, does(L"优化") ? L"SQL 查询优化" : L"SQL 查询分析", s);
    }
    if (topic(L"测试覆盖率") && topic(L"单元测试") && !topic(L"合并请求") && !topic(L"代码审查") &&
        (says(L"gap|gaps|missing|uncovered") || check)) {
        S s = L"找出测试未覆盖的代码";
        if (create)
            s += L"，补写" + (language().empty() ? S() : L" " + language()) + L"单元测试";
        else if (does(L"推荐"))
            s += L"，给出补测建议";
        return make(1, language() + L"测试覆盖率检查", s);
    }
    if ((topic(L"集成测试") || topic(L"单元测试")) && create && !topic(L"合并请求") && !topic(L"代码审查")) {
        S type = topic(L"集成测试") ? L"集成测试" : L"单元测试";
        S s = says(L"rest api|rest apis") ? L"为 REST 接口" : topic(L"接口") ? L"为接口" : L"";
        if (says(L"pytest"))
            s += L"使用 pytest ";
        else if (!language().empty())
            s += L"使用 " + language();
        return make(1, language() + type, s + L"编写" + type);
    }
    if (topic(L"问题跟踪") && says(L"github") && !topic(L"合并请求") &&
        (does(L"去重") || says(L"priority|priorities|triage"))) {
        S s = L"整理 GitHub 问题单";
        if (does(L"去重"))
            s += L"，归并相似报告";
        if (says(L"priority|priorities"))
            s += L"，标注优先级";
        return make(1, L"GitHub 问题整理", s);
    }
    if (topic(L"错误日志") && (check || analyse || does(L"诊断"))) {
        S s = says(L"crash logs|crash log") ? L"检查崩溃日志" : L"检查错误日志";
        if (says(L"stack trace|stack traces"))
            s += L"，分析调用栈";
        if (topic(L"函数"))
            s += L"，定位出错函数";
        if (does(L"推荐") && says(L"fix|fixes|solution"))
            s += L"，给出修复建议";
        return make(1, L"错误日志分析", s);
    }
    if ((topic(L"程序性能") || topic(L"性能瓶颈")) && (check || analyse || does(L"优化"))) {
        S s = does(L"优化") ? L"优化程序性能" : L"排查程序性能瓶颈";
        if (topic(L"内存占用") && says(L"reduce|lower|decrease|save"))
            s += L"，分析如何降低内存占用";
        if (readOnly)
            s += L"，不改动源文件";
        return make(1, does(L"优化") ? L"程序性能优化" : L"程序性能分析", s);
    }
    if (topic(L"软件架构") && (check || does(L"设计") || topic(L"UML 图"))) {
        bool design = does(L"设计");
        S s = design ? L"设计软件架构" : check ? L"审查软件架构" : L"梳理软件架构";
        if (design && does(L"校验"))
            s += L"，验证架构方案";
        if (topic(L"UML 图"))
            s += L"，用 UML 图展示结构";
        return make(1, design ? L"软件架构设计" : check ? L"软件架构审查" : L"软件架构图", s);
    }
    if ((topic(L"会议录音") || topic(L"录音") || topic(L"音频")) && topic(L"会议纪要") &&
        (does(L"转换") || does(L"转写") || summarize || create))
        return make(2, L"录音转会议纪要", L"将录音内容整理成会议纪要");
    if (topic(L"学习卡片") && (create || does(L"转换"))) {
        S s = topic(L"课堂讲稿") || topic(L"听课笔记") ? L"将课堂笔记整理成"
              : topic(L"笔记")                         ? L"将笔记整理成"
                                                       : L"制作";
        s += says(L"questions|answers|q a") ? L"问答式学习卡片" : L"学习卡片";
        return make(2, L"学习卡片制作", s);
    }
    if (topic(L"手写笔记") && (topic(L"文字识别") || does(L"转换") || does(L"识别")))
        return make(2, L"手写笔记识别",
                    says(L"searchable") ? L"识别手写笔记并转换为可搜索的文字" : L"将手写笔记转换为文字");
    if (topic(L"播客") && summarize)
        return make(2, L"播客摘要",
                    says(L"timestamp|timestamps") ? L"概括播客要点并标出对应时间"
                                                  : L"提炼播客节目的主要内容");
    if (topic(L"新闻") && (topic(L"每日简报") || topic(L"简报") || summarize)) {
        S s = L"汇总新闻要点";
        if (does(L"分类"))
            s += L"，按主题分类";
        if (topic(L"每日简报"))
            s += L"，生成每日简报";
        return make(2, topic(L"每日简报") ? L"每日新闻简报" : L"新闻摘要", s);
    }
    if (topic(L"邮件") && (does(L"回复") || says(L"reply|replies|response|responses")) && create)
        return make(2, L"邮件回复起草",
                    says(L"context|conversation") ? L"结合上下文起草邮件回复" : L"根据来信内容起草回复");
    if (topic(L"笔记") && says(L"obsidian") && (does(L"整理") || topic(L"文件链接"))) {
        S s = L"整理 Obsidian 笔记";
        if (topic(L"文件链接") && does(L"修复"))
            s += L"，修复失效链接";
        if (topic(L"标签"))
            s += L"，处理笔记标签";
        return make(2, L"Obsidian 笔记整理", s);
    }
    if ((topic(L"学术写作") || topic(L"英文写作")) && does(L"润色"))
        return make(2, topic(L"学术写作") ? L"学术写作润色" : L"英文写作润色",
                    (topic(L"英文") || topic(L"英文写作")) ? L"润色英文表达，提升行文清晰度"
                                                           : L"润色学术写作中的表达");
    if (topic(L"保险条款") && compare) {
        S s = L"比较不同保险条款";
        if (says(L"eligibility"))
            s += L"，核对适用条件";
        if (says(L"coverage|limits"))
            s += L"，比较保障范围";
        if (says(L"exclusions"))
            s += L"及免责条款";
        return make(2, L"保险条款对比", s);
    }
    if ((topic(L"合同") || topic(L"合同条款")) && compare) {
        S s = L"对照合同条款，标出差异";
        if (topic(L"截止日期"))
            s += L"，核对截止日期";
        if (says(L"obligations"))
            s += topic(L"截止日期") ? L"和履约义务" : L"，核对履约义务";
        if (says(L"penalties"))
            s += L"，比较违约责任";
        return make(2, L"合同条款对比", s);
    }

    // Visual content and structured documents
    if ((topic(L"音频") || topic(L"视频") || says(L"speech|voice")) &&
        (topic(L"音频降噪") || says(L"background noise|denoise|remove noise|reduce noise|remove echo")) &&
        !says(L"do not remove|do not reduce|without removing")) {
        S s = says(L"speech|voice") ? L"降低人声录音的背景噪声" : L"减少音频中的背景噪声";
        if (says(L"echo|echoes|reverb"))
            s += L"，减轻回声";
        return make(3, L"音频降噪", s);
    }
    if (topic(L"图像对比") && (topic(L"图片") || topic(L"照片") || says(L"retouch|photo|image")))
        return make(3, L"图片前后对比", L"将原图和编辑后的图片并排展示，方便比较修改效果");
    if (says(L"template|templates") && topic(L"PDF 文档") && says(L"design|print ready|printable"))
        return make(3, L"设计模板转 PDF", L"按模板制作设计稿并导出 PDF 文件");
    if ((topic(L"设计模板") || topic(L"视觉设计")) && says(L"template|templates") && create)
        return make(3, L"模板设计", L"根据现有模板制作视觉设计稿");
    if (topic(L"情绪板") && (create || does(L"整理")))
        return make(3, L"灵感素材整理", L"将参考素材整理到设计情绪板中");
    if (topic(L"数据可视化") && !topic(L"仪表板")) {
        if (does(L"测试") || says(L"testing|test cases"))
            return make(4, L"图表测试", L"测试数据可视化图表的显示效果和交互行为");
        if (says(L"accessibility|accessible|inclusive"))
            return make(4, L"无障碍图表设计", L"从可读性和无障碍使用的角度改进数据图表");
        for (auto name :
             {L"d3", L"threejs", L"react", L"typescript", L"canvas2d", L"canvas 2d", L"three js"}) {
            if (!says(name))
                continue;
            S lib = S(name) == L"d3"           ? L"D3"
                    : S(name) == L"react"      ? L"React"
                    : S(name) == L"typescript" ? L"TypeScript"
                    : starts(name, L"three")   ? L"Three.js"
                                               : L"Canvas 2D";
            return make(4, lib + L" 数据可视化", L"使用 " + lib + L" 将数据绘制成图表");
        }
        if (says(L"critique|strategy|review|assess"))
            return make(4, L"图表方案评估", L"评估图表的选型和信息表达效果");
        return make(4, L"数据可视化", L"将数据整理为便于比较和理解的可视化图表");
    }
    if (topic(L"PDF 文档") && topic(L"表格") && does(L"提取")) {
        S s = says(L"scanned|scan|ocr") ? L"从扫描版 PDF 中识别并提取表格" : L"从 PDF 文档中提取表格";
        if (topic(L"CSV 表格"))
            s += L"，导出为 CSV 文件";
        else if (topic(L"Excel 表格") || topic(L"电子表格"))
            s += L"，整理成电子表格";
        return make(4, L"PDF 表格提取", s);
    }
    if (topic(L"PDF 文档") && does(L"拆分"))
        return make(2, L"PDF 拆分",
                    topic(L"章节") ? L"按章节把 PDF 拆分为多个文件" : L"将 PDF 文档拆分为多个文件");
    if (topic(L"演示文稿") && (does(L"优化") || does(L"润色") || does(L"编辑")) && !does(L"转换")) {
        S s = L"优化现有演示文稿";
        if (topic(L"布局") && says(L"keep|maintain|preserve|retain"))
            s += L"，保持原有布局";
        if (topic(L"字体"))
            s += L"，调整字体排版";
        return make(3, L"PPT 排版优化", s);
    }
    if (topic(L"人像照片") && (does(L"修图") || does(L"规范化") || does(L"编辑"))) {
        S s = does(L"修图") ? L"修饰人像照片" : L"统一人像照片的样式";
        if (says(L"backgrounds|background") && does(L"规范化"))
            s += L"，统一背景";
        return make(3, L"人像照片处理", s);
    }
    if (!says(L"background noise|background music") &&
        (topic(L"图片") || topic(L"照片") || topic(L"产品照片")) &&
        (topic(L"背景移除") ||
         says(L"remove the background|remove backgrounds|remove background|cut out|cutout")) &&
        !says(L"do not remove|without removing|never remove")) {
        S s = topic(L"产品照片") ? L"移除产品照片背景" : L"移除图片背景";
        if (says(L"png") && topic(L"透明背景"))
            s += L"，导出透明背景的 PNG 图片";
        return make(3, L"图片背景移除", s);
    }
    if ((topic(L"视频封面") || topic(L"缩略图")) && (create || says(L"thumbnail maker"))) {
        S s = topic(L"截图") ? L"用截图制作" : L"制作";
        s += says(L"youtube") ? L" YouTube 视频缩略图" : topic(L"视频") ? L"视频缩略图" : L"缩略图";
        return make(3, topic(L"视频") || topic(L"视频封面") ? L"视频缩略图制作" : L"缩略图制作", s);
    }
    if ((topic(L"图片") || topic(L"照片") || topic(L"图像压缩")) && (does(L"压缩") || does(L"调整尺寸"))) {
        S s = does(L"调整尺寸") ? L"调整图片尺寸" : L"压缩图片";
        if (says(L"webp"))
            s += L"，转换为 WebP 格式";
        if (says(L"lossless|without losing quality"))
            s += L"，保持图像质量";
        if (readOnly || says(L"original files|leave originals"))
            s += L"，保留原文件";
        return make(3, does(L"调整尺寸") ? L"图片尺寸调整" : L"图片压缩", s);
    }
    if ((topic(L"图片") || topic(L"照片")) && does(L"扩展"))
        return make(3, L"图片扩展", L"扩展原图边界，补充画面内容");
    if (topic(L"图片素材") && does(L"检索"))
        return make(3, L"图片素材检索",
                    says(L"license|licensing") ? L"搜索图片素材并查看授权选项" : L"查找符合需要的图片素材");
    if (topic(L"截图") && topic(L"网站") && does(L"裁剪"))
        return make(3, L"网页截图裁剪", L"为指定网页截图并裁剪画面");
    // Research, data and file handling
    if ((topic(L"研究论文") || topic(L"论文") || topic(L"文献")) && !does(L"检索") && !does(L"翻译") &&
        (analyse || compare || summarize || check) && !topic(L"文献综述") && !topic(L"参考文献")) {
        bool method = topic(L"方法") || topic(L"论文方法");
        bool detail = topic(L"研究发现") || says(L"findings|key results|main results|conclusions");
        S s = analyse     ? L"分析研究论文"
              : compare   ? L"梳理相关论文"
              : summarize ? L"概括论文要点"
                          : L"审阅研究论文";
        if (method && compare)
            s += topic(L"数据集") ? L"，比较研究方法和数据集" : L"，比较研究方法";
        else if (compare)
            s += L"，比较各篇论文的异同";
        if (detail && summarize)
            s += L"，总结主要发现";
        if (says(L"contributions|contribution|novelty|innovations"))
            s += L"，提炼创新点";
        if (says(L"limitations|weaknesses|shortcomings"))
            s += L"，说明局限性";
        return make(4,
                    analyse     ? L"研究论文分析"
                    : compare   ? L"研究论文对比"
                    : summarize ? L"论文摘要"
                                : L"研究论文审阅",
                    s);
    }
    if ((topic(L"文献库") || topic(L"参考文献")) && !does(L"检索") && does(L"整理")) {
        S s = says(L"zotero") ? L"整理 Zotero 文献库" : L"整理参考文献";
        if (says(L"duplicate|duplicates"))
            s += L"，查找重复引用";
        return make(4, L"参考文献整理", s);
    }
    if (topic(L"文献库") && does(L"整理") && says(L"duplicate|duplicates"))
        return make(4, L"文献去重检查", L"整理文献库并查找重复引用");
    if (topic(L"参考文献") &&
        (says(L"missing references|missing citations|broken citations") || does(L"修复"))) {
        S s = L"检查参考文献和正文引用";
        if (says(L"missing|broken"))
            s += L"，找出缺失项";
        if (says(L"bibtex") && says(L"correct|fix|repair|normalize"))
            s += L"，修正 BibTeX 引用键";
        return make(4, L"文献引用检查", s);
    }
    if (topic(L"仪表板") && create) {
        S s = topic(L"电子表格") || topic(L"Excel 表格") ? L"根据电子表格数据"
              : topic(L"业务指标")                       ? L"根据业务指标"
                                                         : L"";
        s += says(L"interactive") ? L"制作交互式仪表板" : L"制作数据仪表板";
        if (topic(L"时间序列"))
            s += L"，展示数据随时间的变化";
        if (publish && topic(L"PDF 文档"))
            s += L"，导出为 PDF";
        return make(4, L"数据仪表板制作", s);
    }
    if (topic(L"调查问卷") && (analyse || summarize)) {
        S s = L"分析调查问卷结果";
        if (says(L"themes|topics|common responses"))
            s += L"，归纳常见主题";
        if (summarize)
            s += L"，汇总主要发现";
        return make(4, L"问卷分析", s);
    }
    if (topic(L"CSV 表格") && compare && !does(L"转换")) {
        S s = L"比较 CSV 文件中的数据";
        if (says(L"row|rows"))
            s += L"，标注不一致的行";
        if (summarize)
            s += L"，汇总差异";
        return make(4, L"CSV 数据对比", s);
    }
    if ((topic(L"数据集") || topic(L"数据清洗") || topic(L"电子表格") || topic(L"数据质量")) &&
        (does(L"清理") || topic(L"缺失值") || topic(L"异常值"))) {
        bool clean = does(L"清理") && !readOnly;
        S s = clean ? L"清洗数据" : L"检查数据质量";
        if (topic(L"缺失值"))
            s += L"，查找缺失值";
        if (topic(L"异常值"))
            s += L"，标出异常值";
        if (says(L"duplicate|duplicates") || topic(L"重复数据"))
            s += !readOnly && (does(L"移除") || does(L"去重")) ? L"，去除重复项" : L"，检查重复项";
        if (readOnly)
            s += L"，不改动原数据";
        return make(4, clean ? L"数据清洗" : L"数据质量检查", s);
    }
    if (topic(L"潮汐") && (does(L"预测") || does(L"估算"))) {
        S s =
            says(L"harmonic constituents|harmonic component|harmonic components") ? L"根据潮汐调和常数" : L"";
        s +=
            says(L"harbor|harbors|port|ports|harbour|harbours") ? L"预测港口附近的潮汐变化" : L"预测潮汐变化";
        return make(4, says(L"coastal") ? L"沿海潮汐预测" : L"潮汐预测", s);
    }
    if (topic(L"天气") && (topic(L"趋势") || says(L"rainfall") || topic(L"温度")) &&
        (analyse || compare || does(L"整理"))) {
        S s = topic(L"温度") && says(L"rainfall") ? L"整理温度和降雨数据" : L"整理天气数据";
        if (compare)
            s += L"，比较变化趋势";
        if (topic(L"图表"))
            s += L"，绘制图表";
        return make(4, L"气象数据分析", s);
    }
    if ((topic(L"低轨卫星") || topic(L"卫星") || topic(L"卫星切换")) &&
        (says(L"handover|handovers|handoff|handoffs") || topic(L"卫星切换")) && does(L"仿真")) {
        S s = topic(L"低轨卫星") ? L"模拟低轨卫星切换" : L"模拟卫星切换";
        if (topic(L"信噪比"))
            s += does(L"绘制") ? L"，绘制链路信噪比曲线" : L"，分析信噪比";
        return make(4, L"卫星切换仿真", s);
    }
    if (topic(L"信道容量") && topic(L"误码率") && (does(L"估算") || does(L"计算") || does(L"绘制"))) {
        S s = does(L"估算") ? L"估算信道容量" : L"分析信道容量";
        s += does(L"绘制") ? L"，绘制" : L"，分析";
        if (says(L"bpsk"))
            s += L" BPSK ";
        return make(4, L"信道容量与误码率分析", s + L"误码率" + (does(L"绘制") ? L"曲线" : L""));
    }
    if ((topic(L"丢包率") || topic(L"吞吐量")) && (analyse || compare || does(L"监测"))) {
        S s = does(L"监测") ? L"监测" : compare ? L"对比" : L"分析";
        if (topic(L"无线网络"))
            s += L"无线网络的";
        s += topic(L"丢包率") && topic(L"吞吐量") ? L"丢包率和吞吐量"
             : topic(L"丢包率")                   ? L"丢包率"
                                                  : L"吞吐量";
        if (topic(L"统计分布"))
            s += L"分布";
        if (does(L"绘制"))
            s += L"，绘制结果图";
        return make(4, L"网络性能分析", s);
    }
    if ((topic(L"频谱") || topic(L"波形") || topic(L"射频信号")) && analyse) {
        S s = topic(L"射频信号") ? L"分析射频信号" : topic(L"波形") ? L"分析信号波形" : L"分析信号频谱";
        if (says(L"peak|peaks|peak frequencies"))
            s += L"，找出频谱峰值";
        return make(4, topic(L"频谱") ? L"信号频谱分析" : L"信号波形分析", s);
    }
    if (topic(L"预订") && says(L"overlap|overlaps|overlapping|conflict|conflicts|clash|clashes")) {
        S s = L"检查预订日期是否冲突";
        if (says(L"alternatives|alternative|alternate|other dates") && does(L"推荐"))
            s += L"，推荐备选方案";
        return make(5, L"预订冲突检查", s);
    }
    if ((topic(L"日历事件") || topic(L"日程") || topic(L"日历")) && topic(L"时区") && does(L"转换")) {
        S s = L"在不同时区之间换算日程时间";
        if (topic(L"日程冲突") || says(L"conflict|conflicts|overlap|overlaps"))
            s += L"，标记冲突";
        return make(5, L"日程时区换算", s);
    }
    if ((topic(L"骑行") || topic(L"骑行路线")) && (check || does(L"估算") || does(L"规划"))) {
        S s = says(L"climb|climbs|elevation|ascent") ? L"检查骑行路线的爬坡路段" : L"分析骑行路线";
        if (says(L"wind speed|wind speeds"))
            s += L"，考虑风速影响";
        if (does(L"估算") && says(L"how long|time|duration"))
            s += L"，估算骑行时间";
        return make(5, L"骑行路线分析", s);
    }
    if ((topic(L"出行时间") && !topic(L"列车时刻")) && (does(L"估算") || does(L"计算") || does(L"预测")))
        return make(5, L"出行时间估算",
                    says(L"landmark|landmarks") ? L"估算不同地标之间的出行时间" : L"估算行程所需时间");
    if (topic(L"路程") &&
        (topic(L"公园") || says(L"openstreetmap|routing|walking distance|driving distance"))) {
        S s = says(L"openstreetmap") ? L"根据 OpenStreetMap 路径" : L"";
        s += topic(L"公园") ? L"计算公园之间的距离" : L"计算路线距离";
        if (says(L"sort|rank|sorts"))
            s += L"，按距离排序";
        return make(5, L"路线距离计算", s);
    }
    if (topic(L"列车时刻")) {
        S s = L"查询列车时刻";
        if (topic(L"车票") && compare)
            s += L"，比较票价";
        if (topic(L"出行时间"))
            s += L"，估算用时";
        return make(5, L"列车行程查询", s);
    }
    if (topic(L"机票") && compare) {
        S s = L"比较机票价格";
        if (topic(L"行程") && create)
            s += L"，制定出行计划";
        return make(5, L"机票比价", s);
    }
    if (topic(L"磁盘空间") && (does(L"监测") || check)) {
        S s = does(L"监测") ? L"监测磁盘空间使用情况" : L"检查可用磁盘空间";
        if (does(L"推送") || topic(L"通知") || topic(L"自动提醒"))
            s += says(L"low|threshold|below") ? L"，空间不足时发送提醒" : L"，发送提醒";
        return make(5, L"磁盘空间检查", s);
    }
    if ((topic(L"目录") || topic(L"文件夹")) && compare && !topic(L"重复文件")) {
        S s = L"对比目录中的文件";
        if (says(L"new|added") && says(L"changed|modified") && says(L"removed|deleted"))
            s += L"，列出新增、修改和移除的文件";
        if (readOnly)
            s += L"，不修改原文件";
        return make(5, L"目录差异对比", s);
    }
    if ((topic(L"日志") || topic(L"运行日志")) && (does(L"压缩") || does(L"归档"))) {
        S s = says(L"older than|old|expired") ? L"归档旧日志" : L"整理日志文件";
        if (does(L"压缩"))
            s += says(L"zip") ? L"，压缩为 ZIP 文件" : L"，压缩保存";
        return make(5, L"日志归档", s);
    }

    return {};
}
} // namespace Chinese
