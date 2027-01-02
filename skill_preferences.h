#pragma once
#include "skill_panel.h"

inline S checkModeName(const Settings &cfg) {
    return cfg.skillCheck ? (cfg.skillAuto ? L"自动更新" : L"自动检查") : L"手动检查";
}
inline S versionLine(const SkillUpdates::Entry &e) {
    return L"• " + SkillUpdates::titleOf(e) + L"  ·  " + appNames[e.app] + L"  ·  " + e.src.repo +
           (e.version.empty() || e.result.remote.empty() ? S()
                                                         : L"   " + e.version + L" → " + e.result.remote) +
           L"\n";
}
inline bool allowTrust(const SkillUpdates::Entry &e) {
    return SkillUpdates::direct(e) && !e.project && SkillUpdates::canCheckOriginal(e);
}
void View::kickoff() {
    if (!cfg.skillCheck || closing || modal || checks.busy())
        return;
    if (!checks.loaded)
        checks.build(db, cfg, H);
    checks.begin(win, H, true, true);
    redraw();
}
void View::checkMode() {
    using namespace SkillUpdates;
    auto &b = checks;
    if (b.busy())
        return;
    int currentMode = !cfg.skillCheck ? 0 : cfg.skillAuto ? 2 : 1;
    int mode = pick(
        win,
        {L"仅手动检查", L"启动时自动检查，每天一次", L"自动更新已授权的技能…", L"", L"查看自动更新授权…"},
        currentMode);
    if (mode < 0 || b.busy())
        return;
    Dict trust = b.catalog.trust;
    if (mode == 4) {
        S list;
        for (auto &e : b.catalog.rows)
            if (e.trusted)
                list += versionLine(e);
        if (list.empty())
            list = L"尚未授权。选择自动更新后可确认来源。";
        MessageBoxW(win, (list + L"\n\n可在单项的「更多」菜单中调整授权或回退。").c_str(), L"自动更新授权",
                    MB_OK | MB_ICONINFORMATION);
        return;
    }
    KillTimer(win, 2);
    if (mode == 2) {
        S list;
        int n = 0;
        bool any = false;
        for (auto &e : b.catalog.rows)
            any |= e.trusted;
        for (auto &e : b.catalog.rows) {
            if (!allowTrust(e) || (!e.trusted && (!b.picked.empty() ? !b.picked.count(e.binding) : any)))
                continue;
            trust[e.baselineKey()] = L"1";
            ++n;
            list += versionLine(e);
        }
        if (!n) {
            MessageBoxW(win,
                        L"请先检查技能。只有能核对原始文件并备份的个人技能和独立插件可以自动更新。\n\n"
                        L"项目技能只允许手动选择。由应用管理的插件需通过原应用更新。",
                        L"自动更新", MB_OK);
            return;
        }
        while (list.size() > 950) {
            size_t cut = list.rfind(L'\n', 950);
            if (cut == S::npos)
                cut = 950;
            S part = L"以下是将获得自动更新权限的来源。请确认你信任这些来源，继续查看其余项目。\n\n" +
                     list.substr(0, cut);
            if (MessageBoxW(win, part.c_str(), L"核对自动更新授权", MB_OKCANCEL | MB_DEFBUTTON2) != IDOK)
                return;
            list.erase(0, cut + 1);
        }
        S message =
            L"确认允许以下来源在启动检查时自动更新？\n\n" + list +
            L"\n启用后将立即检查，并更新已有授权项。仅授权你信任的作者。技能可能包含脚本，拾巧不会运行它们。"
            L"\n\n每次先核对原版并备份。无法确认原版、有本机改动或文件冲突时会跳过。";
        if (MessageBoxW(win, message.c_str(), L"确认自动更新来源",
                        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
            return;
        if (!writePairs(b.catalog.trustFile, trust)) {
            flash(L"无法保存授权，未开启自动更新");
            return;
        }
        b.catalog.trust = trust;
        for (auto &e : b.catalog.rows)
            e.trusted = trust.count(e.baselineKey()) && trust.at(e.baselineKey()) == L"1";
    }
    cfg.skillCheck = mode > 0;
    cfg.skillAuto = mode == 2;
    if (!cfg.save()) {
        cfg.skillCheck = currentMode > 0;
        cfg.skillAuto = currentMode == 2;
        flash(L"设置未保存，请检查写入权限");
        return;
    }
    if (mode == 2)
        b.begin(win, H, true);
    else if (mode == 1)
        kickoff();
    flash(L"已切换为" + checkModeName(cfg));
}
void View::installChecks(bool all, bool rollback, bool unattended) {
    using namespace SkillUpdates;
    auto &b = checks;
    if (b.busy() || closing || modal)
        return;
    auto op = std::make_shared<Deployment>();
    op->window = win;
    op->rollback = rollback;
    op->unattended = unattended;
    S list;
    for (auto &e : b.catalog.rows) {
        if (unattended ? (!automatic(e) || !b.inspected.count(e.binding))
                       : (all ? !b.picked.count(e.binding) : &e != b.selection()))
            continue;
        if (rollback ? !e.canRestore : !eligible(e))
            continue;
        op->work.push_back(e);
        if (rollback) {
            Entry prior = e;
            auto dir = backupPath(e);
            auto path = dir + L"\\previous\\" + leaf(e.file);
            prior.result.remote = e.plugin ? plainVersion(jsonfile(path).get(L"version").val)
                                           : header(readText(path, 65536)).version;
            list += versionLine(prior);
        } else
            list += versionLine(e);
    }
    if (op->work.empty()) {
        if (!unattended)
            flash(L"请先勾选可以直接更新的技能");
        return;
    }
    if (!unattended) {
        KillTimer(win, 2);
        S message = rollback
                        ? L"恢复上次备份？\n\n" + list + L"\n当前版本将保留，并取消此项的自动更新授权。"
                        : L"更新以下 " + num(int(op->work.size())) + L" 项？\n\n" + list +
                              L"\n将下载公开仓库中的技能文件，校验后保留旧版。存在冲突的项目会跳过。"
                              L"\n\n技能可能包含脚本，请只选择信任的来源。拾巧不会运行下载的脚本或安装依赖。";
        if (op->work.size() == 1)
            message += L"\n\n" + parent(op->work.front().file);
        if (MessageBoxW(win, message.c_str(), rollback ? L"回退技能" : L"确认更新",
                        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES)
            return;
    }
    if (!Deployment::launch(op)) {
        flash(L"暂时无法启动更新任务");
        return;
    }
    b.deployment = op;
    redraw();
}
void View::gotInstall() {
    using namespace SkillUpdates;
    auto &b = checks;
    auto op = b.deployment;
    if (!op)
        return;
    if (!op->done) {
        redraw();
        return;
    }
    b.deployment.reset();
    S focus = op->work.front().key;
    int success = 0;
    for (auto &r : op->results)
        success += r.ok;
    if (success) {
        auto old = std::move(b.catalog.rows);
        refresh(true);
        if (!b.loaded)
            b.build(db, cfg, H);
        std::map<S, Entry *> prior;
        for (auto &e : old)
            prior[e.binding] = &e;
        for (auto &e : b.catalog.rows) {
            auto prev = prior.find(e.binding);
            if (prev != prior.end() && e.version == prev->second->version &&
                e.src.link() == prev->second->src.link())
                e.result = prev->second->result;
        }
    }
    for (size_t i = 0; i < op->results.size(); ++i) {
        const auto &result = op->results[i];
        const auto &work = op->work[i];
        for (auto &e : b.catalog.rows) {
            if (e.binding != work.binding)
                continue;
            if (result.ok) {
                e.result = {};
                e.result.state = op->rollback ? State::Ready : State::Same;
                e.result.remote = op->rollback ? S() : result.version;
                e.result.scope = op->rollback ? L"已恢复备份" : L"已校验更新包";
                e.result.resolvedPath = work.result.resolvedPath;
                e.result.checked = clockSeconds();
                Bytes primary;
                if (fileBytes(e.file, primary, 1048576))
                    e.result.matchedFile = fileDigest(primary);
                e.baseTree.clear();
            } else {
                e.result.state = State::Review;
                e.result.checked = 0;
                focus = e.key;
            }
            e.result.reason = result.message;
            e.canRestore = !backupPath(e).empty();
        }
    }
    bool saved = b.catalog.remember() && saveChecks(b.catalog);
    b.picked.clear();
    b.tab = 0;
    b.list(H);
    b.selectKey(focus, H);
    if (closing) {
        DestroyWindow(win);
        return;
    }
    int skipped = int(op->work.size()) - success;
    S message = op->rollback ? (success ? L"已回退，已取消此项的自动更新" : L"未能回退，请查看详情")
                             : L"已更新 " + num(success) + L" 项" +
                                   (skipped ? L"，跳过 " + num(skipped) + L" 项" : S());
    flash(saved ? message : L"操作完成，核对记录未能保存");
}
