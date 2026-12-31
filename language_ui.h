#pragma once

void View::languageMenu() {
    auto s = sel();
    if (!s)
        return;
    S key = s->key;
    V menu = {L"修改中文名称…\tF2", L"修改中文简介…\tCtrl + F2", L"恢复默认名称和简介", L"", L"查看技能原文",
              L"了解中文显示"};
    int option = pick(win, menu);
    if (!sel() || sel()->key != key)
        return;
    if (option == 0)
        setupInput(3);
    else if (option == 1)
        setupInput(4);
    else if (option == 2) {
        sel()->setValue(cfg.names);
        sel()->setValue(cfg.summaries);
        save();
        sel()->decorate(cfg);
        rebuild(key);
        flash(L"已恢复默认显示");
    } else if (option == 4)
        command(RAW);
    else if (option == 5) {
        MessageBoxW(
            win,
            L"拾巧根据名称和说明，使用内置词表与规则生成中文名、简介和用途分类。整个过程离线完成，"
            L"不调用模型，也不上传技能内容。\n\n"
            L"自动概括可能有误。可以查看原文核对，按 F2 改名，按 Ctrl + F2 修改简介，点“用途分类”调整分组。"
            L"手动修改优先，原始文件和调用指令保持不变。",
            L"拾巧    ·    中文显示", MB_OK);
    }
}
