#pragma once
#include "detail.h"
inline S contentOf(HWND h) {
    int n = GetWindowTextLengthW(h);
    S a(n + 1, 0);
    GetWindowTextW(h, &a[0], n + 1);
    a.resize(n);
    return a;
}
inline int pick(HWND win, const V &rows, int checked = -1) {
    auto m = CreatePopupMenu();
    POINT pt;
    GetCursorPos(&pt);
    for (int i = 0; i < (int)rows.size(); ++i) {
        auto s = replace(rows[i], L"&", L"&&");
        AppendMenuW(m, (s.empty() ? MF_SEPARATOR : MF_STRING) | (checked == i ? MF_CHECKED : 0), i + 1,
                    s.c_str());
    }
    int id = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY, pt.x, pt.y, 0, win, nullptr);
    DestroyMenu(m);
    return id - 1;
}
#include "language_ui.h"
#include "skill_actions.h"
void View::copy(const S &s) {
    if (s.empty() || !OpenClipboard(win)) {
        flash(L"剪贴板暂时不可用");
        return;
    }
    auto sz = (s.size() + 1) * sizeof(wchar_t);
    auto mem = GlobalAlloc(GMEM_MOVEABLE, sz);
    bool ok = false;
    if (mem) {
        auto p = GlobalLock(mem);
        if (p) {
            memcpy(p, s.c_str(), sz);
            GlobalUnlock(mem);
            if (EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, mem))
                ok = true;
        }
        if (!ok)
            GlobalFree(mem);
    }
    CloseClipboard();
    flash(ok ? L"已复制到剪贴板" : L"复制失败");
}
void View::toggleRaw() {
    inRaw = !inRaw && sel();
    if (inRaw) {
        auto txt = readText(sel()->selected().path, 524288);
        if (txt.empty())
            txt = L"未能读取该文件，按 F5 刷新。";
        if (GetFileAttributesW(sel()->selected().path.c_str()) != INVALID_FILE_ATTRIBUTES) {
            WIN32_FILE_ATTRIBUTE_DATA attr{};
            if (GetFileAttributesExW(sel()->selected().path.c_str(), GetFileExInfoStandard, &attr) &&
                (attr.nFileSizeHigh || attr.nFileSizeLow > 524288))
                txt += L"\n\n（预览到此处，完整文件请打开技能目录。）";
        }
        txt = replace(replace(txt, L"\r\n", L"\n"), L"\n", L"\r\n");
        SetWindowTextW(raw, txt.c_str());
        SendMessageW(raw, EM_SETSEL, 0, 0);
        ShowWindow(raw, SW_SHOW);
        SetFocus(raw);
    } else {
        ShowWindow(raw, SW_HIDE);
        SetWindowTextW(raw, L"");
        SetFocus(win);
    }
    redraw();
}
void View::setupInput(int type) {
    if (!sel())
        return;
    modal = type;
    ShowWindow(edit, SW_HIDE);
    ShowWindow(raw, SW_HIDE);
    ShowWindow(note, SW_SHOW);
    SendMessageW(note, EM_SETLIMITTEXT, type == 1 || type == 4 ? 180 : type == 3 ? 36 : 22, 0);
    S initial = type == 1   ? sel()->note(cfg)
                : type == 3 ? sel()->title
                : type == 4 ? Chinese::compact(sel()->summary, 180)
                            : S();
    SetWindowTextW(note, initial.c_str());
    SendMessageW(note, EM_SETSEL, 0, -1);
    SetFocus(note);
    redraw();
}
void View::popCategory() {
    if (!sel())
        return;
    V m = categories;
    m.push_back(L"");
    m.push_back(L"新建分类…");
    m.push_back(L"恢复自动分类");
    auto a = pick(win, m, int(std::find(m.begin(), m.end(), sel()->category(cfg)) - m.begin()));
    if (a < 0)
        return;
    if (a == (int)m.size() - 2) {
        setupInput(2);
        return;
    }
    S key = sel()->key;
    if (a == (int)m.size() - 1)
        sel()->setValue(cfg.classes);
    else if (a < (int)categories.size())
        sel()->setValue(cfg.classes, m[a]);
    else
        return;
    if (filter >= 7)
        filter = 0;
    sideY = 0;
    save();
    rebuild(key);
}
void View::choosePath(int app) {
    IFileOpenDialog *dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog))))
        return;
    DWORD opt = 0;
    dialog->GetOptions(&opt);
    dialog->SetOptions(opt | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_DONTADDTORECENT | FOS_PATHMUSTEXIST);
    dialog->SetTitle(app == 3 ? L"选择项目根目录，将自动检查各应用的隐藏技能目录"
                              : L"选择包含技能的目录或单个技能文件夹");
    S path;
    if (SUCCEEDED(dialog->Show(win))) {
        IShellItem *chosen = nullptr;
        PWSTR p = nullptr;
        if (SUCCEEDED(dialog->GetResult(&chosen))) {
            if (SUCCEEDED(chosen->GetDisplayName(SIGDN_FILESYSPATH, &p))) {
                path = norm(p);
                CoTaskMemFree(p);
            }
            chosen->Release();
        }
    }
    dialog->Release();
    if (path.empty())
        return;
    if (!localPath(path) || path.size() <= 3) {
        flash(L"请选择本机的具体技能或项目目录");
        return;
    }
    for (auto &r : cfg.paths)
        if (lc(r.path) == lc(path) && r.app == app) {
            flash(L"此目录已添加");
            return;
        }
    cfg.paths.push_back({app, path});
    save();
    changeFilter(0);
    refresh();
}
void View::popFolder() {
    V m = {L"添加项目根目录…",
           L"",
           L"添加 Codex 技能目录…",
           L"添加 Antigravity 技能目录…",
           L"添加 Claude Code 技能目录…",
           L"",
           L"自动识别本机历史项目",
           L"查看扫描范围与快捷键"};
    int start = 9;
    if (!cfg.paths.empty()) {
        m.push_back(L"");
        for (auto &p : cfg.paths)
            m.push_back(L"移出清单   ·   " + (p.app == 3 ? L"项目" : appNames[p.app]) + L"   " + p.path);
    }
    int act = pick(win, m, cfg.checkProjects ? 6 : -1);
    if (act == 0)
        choosePath(3);
    else if (act >= 2 && act <= 4)
        choosePath(act - 2);
    else if (act == 6) {
        cfg.checkProjects = !cfg.checkProjects;
        save();
        refresh();
    } else if (act == 7)
        command(HELP);
    else if (act >= start && act - start < (int)cfg.paths.size()) {
        cfg.paths.erase(cfg.paths.begin() + act - start);
        save();
        refresh();
        flash(L"已移出清单，原文件保留");
    }
}
void View::command(int a) {
    if (!a)
        return;
    if (modal && a != SAVEEDIT && a != CANCELEDIT && a != CLOSE && a != CHECKRESET && a != CHECKSKIP)
        return;
    if ((modal == 5 && a != CLOSE) || (a >= CHECKHUB && a < NAV) || a >= CHECKROW) {
        checkCommand(a);
        return;
    }
    if (inRaw && a != BACK && a != COPYLOC && a != MINIM && a != MAXIM && a != CLOSE && a != THEME)
        toggleRaw();
    if (a >= ROW) {
        setIndex(a - ROW, false);
        return;
    }
    if (a >= NAV) {
        if (checks.open)
            showChecks(false);
        changeFilter(a - NAV);
        return;
    }
    auto s = sel();
    S key = s ? s->key : S();
    switch (a) {
    case CLOSE:
        PostMessageW(win, WM_CLOSE, 0, 0);
        break;
    case MINIM:
        ShowWindow(win, SW_MINIMIZE);
        break;
    case MAXIM:
        ShowWindow(win, IsZoomed(win) ? SW_RESTORE : SW_MAXIMIZE);
        break;
    case THEME:
        cfg.dark = !cfg.dark;
        setTheme();
        save();
        InvalidateRect(edit, nullptr, TRUE);
        InvalidateRect(raw, nullptr, TRUE);
        break;
    case FAV:
        if (s) {
            s->toggleStar(cfg);
            save();
            rebuild(key);
        }
        break;
    case SORT: {
        int order = pick(win, sortNames, cfg.order);
        if (order >= 0) {
            cfg.order = order;
            save();
            rebuild();
        }
        break;
    }
    case MANAGE:
        if (checks.deployment)
            flash(L"更新完成后可管理目录");
        else
            popFolder();
        break;
    case UPDATES: {
        V options = {L"检查拾巧软件更新    ·    v" + wide(SHIQIAO_VERSION), L"启动时自动更新拾巧", L"",
                     L"GitHub 主页", L"使用说明与快捷键", L"", L"技能更新…    Ctrl+U"};
        int c = pick(win, options, cfg.autoUpdate ? 1 : -1);
        if (c == 0)
            checkForUpdates(true);
        if (c == 1) {
            cfg.autoUpdate = !cfg.autoUpdate;
            save();
            flash(cfg.autoUpdate ? L"已开启启动时更新" : L"已关闭软件自动更新，技能仍会刷新");
        }
        if (c == 3)
            ShellExecuteW(win, L"open", Updates::fullUrl().c_str(), nullptr, nullptr, SW_SHOW);
        if (c == 4)
            command(HELP);
        if (c == 6)
            command(CHECKHUB);
        break;
    }
    case REFRESH:
        refresh();
        break;
    case SEARCH:
        SetFocus(edit);
        SendMessageW(edit, EM_SETSEL, 0, -1);
        break;
    case CLEAR:
        SetWindowTextW(edit, L"");
        SetFocus(edit);
        break;
    case EDITNOTE:
        setupInput(1);
        break;
    case CHINESE:
        languageMenu();
        break;
    case EDITNAME:
        setupInput(3);
        break;
    case EDITSUMMARY:
        setupInput(4);
        break;
    case SOURCES:
        if (s && s->locations() > 1) {
            V menu;
            for (int i = 0; i < s->locations(); ++i) {
                const auto &src = s->source(i);
                menu.push_back(kinds[src.kind] + L"   ·   " + src.directoryLabel());
            }
            int index = pick(win, menu, s->active);
            auto currentSkill = sel();
            if (index >= 0 && currentSkill && currentSkill->key == key && index < currentSkill->locations()) {
                currentSkill->active = index;
                redraw();
            }
        }
        break;
    case CATEG:
        popCategory();
        break;
    case SAVEEDIT:
    case CANCELEDIT: {
        S v = flat(contentOf(note));
        if (a == SAVEEDIT && modal == 2 && v.empty()) {
            SetFocus(note);
            break;
        }
        if (a == SAVEEDIT && s) {
            if (modal == 1)
                s->setValue(cfg.notes, v);
            if (modal == 2) {
                s->setValue(cfg.classes, v);
                if (filter >= 7)
                    filter = 0;
                sideY = 0;
            }
            if (modal == 3 || modal == 4) {
                auto &values = modal == 3 ? cfg.names : cfg.summaries;
                s->setValue(values, v);
                s->decorate(cfg);
            }
            save();
            rebuild(key);
        }
        ShowWindow(note, SW_HIDE);
        ShowWindow(edit, SW_SHOW);
        modal = 0;
        SetFocus(win);
        redraw();
        break;
    }
    case COPYCMD:
        if (s)
            copy(s->cmd());
        break;
    case COPYLOC:
        if (s)
            copy(s->selected().path);
        break;
    case LOCATION:
        if (s) {
            S dir = parent(s->selected().path);
            if (!folder(dir) ||
                (INT_PTR)ShellExecuteW(win, L"open", dir.c_str(), nullptr, nullptr, SW_SHOW) < 33)
                flash(L"目录已变更，请刷新");
        }
        break;
    case BACK:
    case RAW:
        toggleRaw();
        break;
    case HELP: {
        S msg = L"每次启动和按 F5 时重新读取本机的 SKILL.md。\n\nCodex    "
                L"用户、共享、内置及已配置的插件目录\nAntigravity    全局、内置、插件和已添加的项目\nClaude "
                L"Code    "
                L"用户、项目及插件安装记录\n\n扩展缓存单独显示，文件存在不代表当前会话启用。\n添加项目后会扫"
                L"描其 .agents、.agent、.claude 等技能目录。\n移出清单只取消扫描，不删除文件。\n\nCtrl + K  "
                L"搜索      ↑ ↓  选择      Enter  复制指令\nCtrl + D  收藏      F5  刷新      Esc  "
                L"返回或退出\nCtrl + U  技能更新与来源管理\n\n所有整理记录仅保存在本机。关闭窗口后完全退出。";
        if (db.errors)
            msg += L"\n本次有 " + num(db.errors) + L" 项路径不可读或超出扫描范围。";
        MessageBoxW(win, msg.c_str(), L"拾巧    ·    扫描与使用", MB_OK);
        break;
    }
    }
}
void View::key(int k, bool ctrl) {
    if (modal) {
        if (k == VK_ESCAPE)
            command(CANCELEDIT);
        if (k == VK_RETURN)
            command(SAVEEDIT);
        return;
    }
    if (checks.open) {
        checkKey(k,ctrl);
        return;
    }
    if (ctrl && k == 'U') {
        command(CHECKHUB);
        return;
    }
    if (k == VK_ESCAPE) {
        if (inRaw)
            toggleRaw();
        else if (!q.empty())
            command(CLEAR);
        else
            command(CLOSE);
        return;
    }
    if (ctrl && (k == 'K' || k == 'F')) {
        command(SEARCH);
        return;
    }
    if (k == VK_F5) {
        command(REFRESH);
        return;
    }
    if (ctrl && k == 'D') {
        command(FAV);
        return;
    }
    if (k == VK_F2 && !inRaw) {
        command(ctrl ? EDITSUMMARY : EDITNAME);
        return;
    }
    if (inRaw)
        return;
    if (k == VK_UP)
        setIndex(current - 1);
    if (k == VK_DOWN)
        setIndex(current + 1);
    if (k == VK_PRIOR)
        setIndex(current - std::max(1, listH() / rowh));
    if (k == VK_NEXT)
        setIndex(current + std::max(1, listH() / rowh));
    if (k == VK_HOME)
        setIndex(0);
    if (k == VK_END)
        setIndex(size() - 1);
    if (k == VK_RETURN || (ctrl && k == 'C'))
        command(COPYCMD);
    if (k == VK_SPACE)
        command(RAW);
    if (k == VK_F1)
        command(HELP);
}
void View::wheel(int x, int delta) {
    if (modal)
        return;
    if (checks.open && x >= L) {
        checks.scroll = std::clamp(checks.scroll - delta * checks.step * 2 / 120, 0, checks.maximum(H));
        setHover(NONE);
        redrawScrollArea(CHECKSCROLL);
        return;
    }
    int old = sideY + offset + infoY;
    if (x < L)
        sideY = std::clamp(sideY - delta * 72 / 120, 0, sideMax);
    else if (x < D)
        offset = std::clamp(offset - delta * rowh * 2 / 120, 0, listMax());
    else if (!inRaw)
        infoY = std::clamp(infoY - delta * 58 / 120, 0, infoMax);
    if (old != sideY + offset + infoY) {
        setHover(NONE);
        redrawScrollArea(x < L ? SCROLLSIDE : x < D ? SCROLLLIST : SCROLLDETAIL);
    }
}
void View::scrollTo(int y) {
    int &value = drag == CHECKSCROLL ? checks.scroll : drag == SCROLLSIDE ? sideY : drag == SCROLLLIST ? offset : infoY;
    int maximum = drag == CHECKSCROLL ? checks.maximum(H) : drag == SCROLLSIDE ? sideMax : drag == SCROLLLIST ? listMax() : infoMax;
    int h = drag == CHECKSCROLL ? checks.height(H) - 2 : drag == SCROLLSIDE ? H - 140 : drag == SCROLLLIST ? listH() - 2 : H - 51;
    int hh = std::max(28, h * h / std::max(1, h + maximum));
    int next =
        std::clamp(dragValue + int((double)(y - startDrag) * maximum / std::max(1, h - hh)), 0, maximum);
    if (value != next) {
        value = next;
        redrawScrollArea(drag);
    }
}
