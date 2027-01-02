#pragma once
#include "skill_preferences.h"

void View::showChecks(bool show, const S &key) {
    if (show && inRaw)
        toggleRaw();
    checks.open = show;
    if (show && !checks.loaded)
        checks.build(db, cfg, H);
    if (show && !key.empty())
        checks.selectKey(key, H);
    ShowWindow(edit, show ? SW_HIDE : SW_SHOW);
    ShowWindow(raw, SW_HIDE);
    SetFocus(win);
    hover = 0;
    arrange();
}
void View::gotChecks() {
    bool saved = true;
    bool autoRun = cfg.skillCheck && cfg.skillAuto && checks.job && !checks.job->cancel;
    if (checks.receive(H, saved)) {
        if (!saved)
            flash(L"核对记录保存失败，请检查写入权限");
        else if (autoRun)
            installChecks(true, false, true);
        else if (!checks.open && checks.count[2])
            flash(L"发现 " + num(checks.count[2]) + L" 项技能更新，按 Ctrl + U 查看");
        hover = 0;
    }
    redraw();
}
void View::checkCommand(int a) {
    using namespace SkillUpdates;
    auto &b = checks;
    auto e = b.selection();
    if (a == CHECKHUB || a == CHECKFROMROW) {
        showChecks(true, a == CHECKFROMROW && sel() ? sel()->selected().key : S());
        return;
    }
    if (!b.open)
        return;
    if (a == CHECKMODE) {
        checkMode();
    } else if (a >= CHECKBOXROW && !b.busy()) {
        int index = a - CHECKBOXROW;
        if (index < (int)b.catalog.rows.size()) {
            auto &row = b.catalog.rows[index];
            if (eligible(row) && !b.picked.erase(row.binding))
                b.picked.insert(row.binding);
            b.current = index;
        }
    } else if (a == CHECKSELECT && !b.busy()) {
        if ((int)b.picked.size() == b.updatable())
            b.picked.clear();
        else
            for (auto &row : b.catalog.rows)
                if (eligible(row))
                    b.picked.insert(row.binding);
    } else if (a == CHECKINSTALL || a == CHECKINSTALLONE || a == CHECKUNDO) {
        installChecks(a == CHECKINSTALL, a == CHECKUNDO, false);
    } else if (a == CHECKMORE && e && !b.busy()) {
        V menu = {L"重新检查此项", L"设置来源…"};
        std::vector<int> actions = {CHECKONE, CHECKLINK};
        if (e->canRestore) {
            menu.push_back(L"回退上个版本…");
            actions.push_back(CHECKUNDO);
        }
        if (e->trusted || allowTrust(*e)) {
            menu.push_back(e->trusted ? L"取消自动更新授权" : L"授权此项自动更新…");
            actions.push_back(CHECKTRUST);
        }
        if (!e->managedCommand.empty()) {
            menu.push_back(L"复制原应用更新命令");
            actions.push_back(CHECKMANAGED);
        }
        menu.push_back(L"在技能库中查看");
        actions.push_back(CHECKSKILL);
        int result = pick(win, menu);
        if (result >= 0 && result < (int)actions.size())
            checkCommand(actions[result]);
    } else if (a == CHECKTRUST && e && !b.busy() && (e->trusted || allowTrust(*e))) {
        Dict next = b.catalog.trust;
        bool enable = !e->trusted;
        if (enable) {
            S text = L"允许自动更新以下来源？\n\n" + versionLine(*e) +
                     L"\n启用「自动更新」模式后，拾巧可在检查时备份并替换此技能。仅授权你信任的来源。";
            if (MessageBoxW(win, text.c_str(), L"确认来源", MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) !=
                IDYES)
                return;
            next[e->baselineKey()] = L"1";
        } else
            next.erase(e->baselineKey());
        if (writePairs(b.catalog.trustFile, next)) {
            b.catalog.trust = next;
            e->trusted = enable;
            flash(enable ? (cfg.skillAuto ? L"已授权自动更新" : L"已授权，切换到自动更新模式后生效")
                         : L"已取消授权");
        } else
            flash(L"未能保存授权");
    } else if (a == CHECKMANAGED && e && !e->managedCommand.empty()) {
        copy(e->managedCommand);
        flash(L"已复制命令，可在终端手动执行");
    } else if (a >= CHECKROW) {
        if (a - CHECKROW < (int)b.catalog.rows.size())
            b.current = a - CHECKROW;
    } else if (a >= CHECKTAB && a < CHECKTAB + 7) {
        b.tab = a - CHECKTAB;
        b.list(H, true);
    } else if (a == CHECKBACK)
        showChecks(false);
    else if (a == CHECKSKILL && e) {
        S key = e->key;
        showChecks(false);
        changeFilter(0);
        rebuild(key);
    } else if (a == CHECKALL && b.deployment) {
        b.deployment->cancel = true;
    } else if (a == CHECKALL && b.job) {
        b.job->cancel = true;
    } else if ((a == CHECKALL || a == CHECKONE) && !b.busy()) {
        KillTimer(win, 2);
        if (!b.begin(win, H, a == CHECKALL))
            flash(b.count[1] ? L"无法开始检查，请核对来源。" : L"请先设置技能来源。");
    } else if (a == CHECKLINK && e && !e->builtin && !b.busy()) {
        b.error.clear();
        modal = 5;
        arrange();
        SendMessageW(note, EM_SETLIMITTEXT, 1024, 0);
        SetWindowTextW(note, e->link().c_str());
        ShowWindow(note, SW_SHOW);
        SendMessageW(note, EM_SETSEL, 0, -1);
        SetFocus(note);
    } else if (a == CHECKOPEN && e) {
        S url = e->link();
        if (url.empty() || !parseLink(url, false, e->plugin).valid() ||
            (INT_PTR)ShellExecuteW(win, L"open", url.c_str(), nullptr, nullptr, SW_SHOW) < 33)
            flash(L"无法打开来源链接");
    } else if (a == CHECKDIFF && e) {
        S msg = L"以下上游文件与本机不同或在本机缺失。\n\n";
        for (auto &file : e->result.differences)
            msg += file + L"\n";
        if (e->result.differences.size() == 16)
            msg += L"\n最多列出 16 个文件。";
        msg += L"\n拾巧没有修改这些文件。";
        MessageBoxW(win, msg.c_str(), L"拾巧  ·  差异文件", MB_OK);
    } else if (modal == 5 && (a == SAVEEDIT || a == CANCELEDIT || a == CHECKRESET || a == CHECKSKIP)) {
        if (a != CANCELEDIT && e && !b.busy()) {
            S input = a == CHECKRESET ? S() : a == CHECKSKIP ? L"-" : trim(contentOf(note));
            if (a == SAVEEDIT && !parseLink(input, false, e->plugin).valid()) {
                b.error = e->plugin ? L"请输入 https://github.com/ 开头的插件目录或 plugin.json 链接。"
                                    : L"请输入 https://github.com/ 开头的仓库、目录或 SKILL.md 链接。";
                SetFocus(note);
                redraw();
                return;
            }
            if (!b.catalog.setLink(*e, input)) {
                b.error = L"来源未保存，请检查本机写入权限。";
                SetFocus(note);
                redraw();
                return;
            }
            const S key = e->key;
            auto previous = std::move(b.catalog.rows);
            b.catalog.build(db, cfg);
            loadChecks(b.catalog, false);
            b.picked.clear();
            std::map<S, Entry *> results;
            for (auto &old : previous)
                if (old.key != key)
                    results[old.key] = &old;
            for (auto &row : b.catalog.rows) {
                auto it = results.find(row.key);
                if (it != results.end() && it->second->src.link() == row.src.link() &&
                    row.version == it->second->version && row.file == it->second->file)
                    row.result = std::move(it->second->result);
            }
            b.tab = 0;
            b.list(H);
            b.selectKey(key, H);
            flash(a == CHECKRESET  ? L"已恢复自动识别"
                  : a == CHECKSKIP ? L"将跳过这项检查"
                                   : L"来源已保存，可检查此项");
        }
        ShowWindow(note, SW_HIDE);
        modal = 0;
        arrange();
        SetFocus(win);
    }
    redraw();
}
void View::checkKey(int k, bool ctrl) {
    if (k == VK_ESCAPE || (ctrl && k == 'U'))
        showChecks(false);
    else if (ctrl && (k == 'K' || k == 'F')) {
        showChecks(false);
        command(SEARCH);
    } else if (k == VK_F5)
        command(REFRESH);
    else if (k == VK_F1)
        command(HELP);
    else if (k == VK_RETURN) {
        auto e = checks.selection();
        if (!checks.busy() && e)
            checkCommand(e->src.valid() ? CHECKONE : e->builtin ? CHECKSKILL : CHECKLINK);
    } else if (k == VK_UP || k == VK_DOWN || k == VK_PRIOR || k == VK_NEXT || k == VK_HOME || k == VK_END) {
        int amount = k == VK_UP || k == VK_DOWN      ? 1
                     : k == VK_PRIOR || k == VK_NEXT ? std::max(1, checks.height(H) / checks.step)
                                                     : (int)checks.visible.size();
        checks.move(k == VK_UP || k == VK_PRIOR || k == VK_HOME ? -amount : amount, H);
        redraw();
    }
}
