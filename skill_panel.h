#pragma once
#include "view.h"

namespace SkillUpdates {
inline S stateName(const Entry &e) {
    switch (e.result.state) {
    case State::Unknown:
        return L"未关联";
    case State::Managed:
        return L"随应用";
    case State::Ready:
        return L"待检查";
    case State::Checking:
        return L"检查中";
    case State::Same:
        return e.result.scope == L"仅 SKILL.md" ? L"主文件一致" : e.plugin ? L"版本一致" : L"文件一致";
    case State::Newer:
        return e.result.remote.empty() || compareVersions(e.result.remote, e.version) != 1 ? L"上游变化"
                                                                                           : L"有更新";
    case State::Review:
        return L"需核对";
    case State::Failed:
        return L"未完成";
    }
    return {};
}
inline S titleOf(const Entry &e) {
    if (e.plugin) {
        auto title = e.id;
        if (!title.empty() && title[0] >= L'a' && title[0] <= L'z')
            title[0] -= L'a' - L'A';
        return title;
    }
    return e.title.empty() ? e.id : e.title;
}
inline S subtitle(const Entry &e) {
    return appNames[e.app] + (e.plugin    ? L"  ·  插件包  ·  " + num(e.quantity) + L" 项"
                              : e.builtin ? L"  ·  " + num(e.quantity) + L" 项"
                                          : S());
}
inline S explanation(const Entry &e) {
    if (e.result.state == State::Newer && !e.plugin && !eligible(e)) {
        if (e.multiple)
            return L"检测到多处副本。请逐一核对，拾巧不会自动覆盖合并显示的副本。";
        return L"已检测到上游变化，此目录需通过原安装方式更新。";
    }
    if (!e.result.reason.empty())
        return e.result.reason;
    switch (e.result.state) {
    case State::Unknown:
        return L"没有可核对的公开来源。粘贴作者提供的 GitHub 技能目录或 SKILL.md 链接，即可检查。";
    case State::Managed:
        return e.builtin ? L"内置技能随应用发布。请在 " + appNames[e.app] + L" 中检查软件更新。"
                         : L"没有可核对的公开插件清单。请在 " + appNames[e.app] + L" 的插件管理中查看更新。";
    case State::Checking:
        return L"正在读取公开来源。可继续浏览技能，也可以随时停止。";
    default:
        return e.src.fixed ? L"当前链接指向固定提交。要跟踪后续变化，请设置指向分支的链接。"
               : e.plugin  ? L"根据作者的插件清单核对版本，整包技能只检查一次。"
                           : L"将核对技能目录和版本。没有可比版本时，会区分上游变化与本机差异。";
    }
}
} // namespace SkillUpdates

inline S checkModeName(const Settings &cfg);
void View::checkPage(Canvas &c) {
    using namespace SkillUpdates;
    auto &b = checks;
    bool busy = b.busy();
    int progress = b.deployment ? b.deployment->completed.load() : b.completed;
    int planned = b.deployment ? int(b.deployment->work.size()) : b.total;
    const bool small = H < 590;
    auto ink = [&](const Entry &e) -> C {
        switch (e.result.state) {
        case State::Checking:
        case State::Newer:
            return t.blue;
        case State::Review:
            return cfg.dark ? 0xffbf70 : 0xa35a00;
        case State::Failed:
            return cfg.dark ? 0xff9990 : 0xbf3f37;
        case State::Same:
            return e.result.scope == L"仅 SKILL.md" ? t.muted : cfg.dark ? 0x62dcb1 : 0x007a55;
        default:
            return t.muted;
        }
    };
    auto action = [&](R r, int id, const S &text, bool primary = false, bool disabled = false) {
        const bool focus = over(id) && !disabled;
        c.box(r, 9,
              disabled  ? t.bg
              : primary ? (focus ? 0x065dd3 : 0x126df0)
              : focus   ? t.hover
                        : t.bg,
              primary && !disabled ? 0 : t.border, .8f);
        c.text(text, r, 13, disabled ? t.quiet : primary ? 0xffffff : t.detail, 600, DT_CENTER);
        if (!disabled)
            hot(r, id);
    };
    button(c, {W - 118, 6, 34, 30}, MINIM, L"min", 16);
    button(c, {W - 80, 6, 34, 30}, MAXIM, IsZoomed(win) ? L"restore" : L"max", 15);
    button(c, {W - 42, 6, 34, 30}, CLOSE, L"close", 17, t.detail);
    button(c, {L + 12, 11, 32, 32}, CHECKBACK, L"back", 20);
    c.text(L"技能更新", {L + 49, 7, 104, 38}, 21, t.ink, 700);
    S total = busy ? (b.deployment ? S(L"处理中  ") : S(L"检查中  ")) + num(progress) + L" / " + num(planned)
                   : num(n[0]) + L" 项技能  ·  " + num(b.count[0]) + L" 组";
    c.text(total, {L + 148, 10, W - L - 529, 34}, 12, t.muted, 450);
    R options{W - 371, 11, 109, 33};
    c.box(options, 9, over(CHECKMODE) && !busy ? t.hover : t.bg, t.border, .8f);
    c.text(checkModeName(cfg), {options.x + 4, options.y, 81, 33}, 13, busy ? t.muted : t.detail, 550,
           DT_CENTER);
    c.icon(L"down", options.x + 83, 21, 15, t.muted);
    if (!busy)
        hot(options, CHECKMODE);
    S all = busy ? (b.stopping()   ? L"正在停止…"
                    : b.deployment ? L"停止更新"
                                   : L"停止检查")
                 : L"检查全部  " + num(b.count[1]);
    action({W - 252, 11, 114, 33}, CHECKALL, all, !busy, (!busy && !b.count[1]) || b.stopping());
    S about = cfg.skillCheck ? (cfg.skillAuto ? L"每日查新，自动更新已授权项。遇到本机改动会跳过。"
                                              : L"启动时每天检查一次。勾选要更新的技能，确认后备份并替换。")
                             : L"按需查新。选择要更新的技能，确认后备份并替换。";
    c.text(about + L"仅向 GitHub 请求公开来源。", {L + 22, 45, W - L - 38, 24}, 12, t.muted);
    const wchar_t *names[] = {L"全部", L"可检查", L"有更新", L"需核对", L"未关联", L"未完成", L"随应用"};
    int tabW = std::min(105, (W - L - 30) / 7);
    for (int k = 0; k < 7; ++k) {
        R r{L + 16 + k * tabW, 76, tabW - 4, 30};
        bool active = b.tab == k;
        if (active || over(CHECKTAB + k))
            c.box(r, 8, active ? t.side : t.hover);
        c.text(S(names[k]) + L" " + num(b.count[k]), r, tabW < 88 ? 12 : 13,
               active                 ? t.blue
               : k == 2 && b.count[2] ? t.blue
                                      : t.detail,
               active ? 650 : 500, DT_CENTER);
        hot(r, CHECKTAB + k);
    }
    int topY = b.top;
    c.rule(L, topY - 3, W - L, t.border);
    if (busy && planned > 0)
        c.block({L, topY - 4, (W - L) * progress / planned, 2}, t.blue);
    c.rule(D - 1, topY - 3, H - topY + 3, t.border, true);
    int end = topY + b.height(H);
    c.cut({L, topY, M - 1, b.height(H)});
    int first = b.scroll / b.step;
    for (int j = first; j < (int)b.visible.size(); ++j) {
        int y = topY + j * b.step - b.scroll;
        if (y >= end)
            break;
        int i = b.visible[j], id = CHECKROW + i;
        auto &e = b.catalog.rows[i];
        R r{L + 10, y + 2, M - 22, b.step - 4};
        bool active = b.current == i;
        if (active || over(id))
            c.box(r, 9, active ? t.side : t.hover);
        bool choice = eligible(e) && !busy;
        int inset = choice ? 21 : 0;
        c.badge(e.app, L + 21 + inset, y + 18, 25);
        if (choice) {
            bool marked = b.picked.count(e.binding);
            R box{L + 18, y + 22, 16, 16};
            c.box(box, 4, marked ? 0x126df0 : t.canvas, marked || over(CHECKBOXROW + i) ? t.blue : t.muted,
                  1.1f);
            if (marked)
                c.icon(L"check", box.x + 1, box.y + 1, 14, 0xffffff, 2.5f);
        }
        S label = stateName(e);
        int width = std::max(54, c.length(label, 12, 550) + 12);
        c.text(titleOf(e), {L + 57 + inset, y + 5, M - width - 78 - inset, 26}, 14, t.ink, 600);
        c.text(label, {D - width - 23, y + 6, width, 25}, 12, ink(e), 550, DT_RIGHT);
        c.text(subtitle(e), {L + 57 + inset, y + 30, M - 82 - inset, 22}, 12, t.muted);
        int a = std::max(topY, r.y), z = std::min(end, r.y + r.h);
        if (a < z)
            hot({r.x, a, r.w, z - a}, id);
        if (choice && a < z)
            hot({L + 10, a, 31, z - a}, CHECKBOXROW + i);
    }
    if (b.visible.empty())
        c.text(L"当前筛选下没有条目", {L + 10, topY + 30, M - 20, 30}, 14, t.muted, 500, DT_CENTER);
    c.release();
    scrollBar(c, D - 7, topY + 1, b.height(H) - 2, b.scroll, b.maximum(H), CHECKSCROLL);
    c.rule(L, end, M - 1, t.border);
    int selectable = b.updatable(), picked = int(b.picked.size());
    if (selectable && !busy) {
        c.text(picked == selectable ? L"取消全选" : L"全选可更新 " + num(selectable) + L" 项",
               {L + 15, end, M - 163, H - end}, 12, t.blue, 550);
        hot({L + 10, end, M - 156, H - end}, CHECKSELECT);
        action({D - 152, end + 3, 104, 28}, CHECKINSTALL, L"更新所选 " + num(picked), true, !picked);
    } else
        c.text(db.errors ? L"部分目录未读取，按 F5 重试"
                         : L"已略过 " + num(b.catalog.excluded) + L" 项缓存及停用记录",
               {L + 20, end, M - 69, H - end}, 12, t.muted);
    if (!b.deployment)
        button(c, {D - 45, H - 30, 28, 27}, REFRESH, L"refresh", 15);
    auto entry = b.selection();
    if (!entry) {
        c.icon(L"layers", D + B / 2 - 20, (H + topY) / 2 - 56, 40, t.quiet);
        c.text(b.count[0] ? L"可切换左上方筛选查看其他条目" : L"尚未扫描到技能，可先添加目录",
               {D + 8, (H + topY) / 2, B - 16, 32}, 14, t.muted, 500, DT_CENTER);
        return;
    }
    auto &e = *entry;
    const auto &result = e.result;
    int pad = B < 390 ? 20 : 27, x = D + pad, w = B - 2 * pad;
    int y = topY + (small ? 10 : 22);
    int badge = small ? 37 : 43;
    c.box({x, y, badge + 8, badge + 8}, 12, t.bg, t.border, .7f);
    c.badge(e.app, x + 4, y + 4, badge);
    int tx = x + badge + 21, tw = w - badge - 21;
    c.text(titleOf(e), {tx, y - 2, tw, 29}, small ? 18 : 20, t.ink, 700);
    c.text(e.plugin || e.builtin ? subtitle(e) : appNames[e.app] + L"  ·  " + e.id, {tx, y + 25, tw, 23}, 12,
           t.muted);
    y += small ? 55 : 69;
    c.circle(x + 1, y + 8, 8, ink(e));
    c.text(stateName(e), {x + 17, y, w - 142, 25}, 15, ink(e), 650);
    if (!result.differences.empty()) {
        c.text(L"查看差异文件", {x + w - 128, y, 108, 25}, 13, t.blue, 550, DT_RIGHT);
        c.icon(L"right", x + w - 15, y + 5, 14, t.blue);
        hot({x + w - 128, y, 128, 27}, CHECKDIFF);
    }
    y += 28;
    int lh = small ? 18 : 21;
    int used = c.para(explanation(e), x, y, w, lh, small ? 12 : 14, t.detail, 3);
    y += std::max(lh * 2, used) + (small ? 9 : 17);
    const bool can = e.src.valid();
    const bool skip = b.catalog.bindings.count(e.binding) && b.catalog.bindings.at(e.binding) == L"-";
    const bool allow = !e.builtin && !e.binding.empty();
    int line = small ? 28 : 34;
    c.box({x, y, w, 4 * line + 8}, 12, t.bg, t.border, .8f);
    auto field = [&](int index, const S &key, const S &val, C color = 0) {
        int yy = y + 4 + index * line;
        if (index)
            c.rule(x + 14, yy, w - 28, t.border);
        c.text(key, {x + 14, yy, 65, line}, 12, t.muted);
        c.text(val, {x + 82, yy, w - 96, line}, 13, color ? color : t.detail, 500, DT_RIGHT);
    };
    field(0, L"本机版本", e.version.empty() ? L"未标注" : e.version);
    field(1, L"上游版本",
          !result.remote.empty() ? result.remote
          : result.state == State::Same || result.state == State::Review || result.state == State::Newer
              ? L"未标注"
              : L"—",
          result.state == State::Newer ? t.blue : 0);
    field(2, L"来源",
          can                     ? e.src.repo
          : skip                  ? L"已跳过"
          : e.builtin || e.plugin ? appNames[e.app]
                                  : L"未关联");
    field(3, L"核对范围",
          !result.scope.empty() ? result.scope
          : !can                ? L"—"
          : e.plugin            ? L"插件版本"
                                : L"技能目录或 SKILL.md");
    y += 4 * line + (small ? 21 : 28);
    int btnH = small ? 34 : 39;
    if (can) {
        bool update = eligible(e), delegate = e.result.state == State::Newer && !e.managedCommand.empty();
        int first = (w - 56) / 2;
        action({x, y, first, btnH},
               update     ? CHECKINSTALLONE
               : delegate ? CHECKMANAGED
                          : CHECKONE,
               update     ? L"更新此项"
               : delegate ? L"复制更新命令"
                          : L"检查此项",
               true, busy);
        action({x + first + 9, y, w - first - 56, btnH}, CHECKOPEN, L"查看上游");
        c.box({x + w - 38, y, 38, btnH}, 9, over(CHECKMORE) && !busy ? t.hover : t.bg, t.border);
        c.icon(L"more", x + w - 29, y + (btnH - 20) / 2, 20, busy ? t.quiet : t.detail, 2);
        if (!busy)
            hot({x + w - 38, y, 38, btnH}, CHECKMORE);
    } else if (allow)
        action({x, y, w, btnH}, CHECKLINK, L"设置 GitHub 来源", true, busy);
    else
        action({x, y, w, btnH}, CHECKSKILL, L"在技能库中查看");
    y += btnH + (small ? 9 : 14);
    if (can && allow) {
        if (e.canRestore) {
            c.text(L"回退上个版本", {x, y, 100, 26}, 12, busy ? t.muted : t.blue, 550);
            if (!busy)
                hot({x, y, 100, 26}, CHECKUNDO);
        } else
            c.text(e.src.evidence + L"  ·  " + e.src.ref + (e.trusted ? L"  ·  已授权" : L""),
                   {x, y, w - 97, 26}, 12, t.muted);
        c.icon(L"pen", x + w - 80, y + 5, 15, busy ? t.quiet : t.blue);
        c.text(L"设置来源", {x + w - 68, y, 68, 26}, 13, busy ? t.quiet : t.blue, 500, DT_RIGHT);
        if (!busy)
            hot({x + w - 92, y - 2, 92, 30}, CHECKLINK);
        S path = result.resolvedPath.empty() ? e.src.path : result.resolvedPath;
        if (!path.empty() && y + 50 <= H)
            c.text(path, {x, y + 25, w, 22}, 12, t.quiet);
        if (result.checked && y + 77 <= H)
            c.text(L"上次核对  " + dateStr(result.checked * 10000000ULL), {x, y + 51, w, 22}, 12, t.quiet);
    } else if (allow)
        c.text(L"来源只保存在本机", {x, y, w, 24}, 12, t.muted, 450, DT_CENTER);
}
void View::checkModal(Canvas &c) {
    SolidBrush dim(Color(78, 18, 28, 47));
    c.g.FillRectangle(&dim, c.px(0), c.py(0), p(W), p(H));
    int x = W / 2 - 250, y = H / 2 - 121;
    auto e = checks.selection();
    if (!e)
        return;
    c.box({x, y, 500, 242}, 17, t.canvas, t.border);
    c.text(L"设置来源  ·  " + SkillUpdates::titleOf(*e), {x + 23, y + 12, 454, 36}, 18, t.ink, 650);
    c.text(e->plugin ? L"粘贴公开 GitHub 插件目录或 plugin.json 链接。"
                     : L"粘贴公开 GitHub 技能目录、SKILL.md 链接或仓库主页。",
           {x + 24, y + 50, 454, 27}, 13, t.muted);
    c.box({x + 23, y + 86, 454, 43}, 9, t.canvas, t.blue, 1.2f);
    c.text(checks.error.empty() ? L"仅保存到拾巧。保存后点击「检查此项」即可验证。" : checks.error,
           {x + 24, y + 136, 454, 28}, 12,
           checks.error.empty() ? t.muted
           : cfg.dark           ? 0xff9990
                                : 0xb23b35);
    auto option = [&](int left, int id, const S &label) {
        R r{x + left, y + 183, 88, 36};
        bool primary = id == SAVEEDIT, link = id == CHECKSKIP || id == CHECKRESET;
        if (!link || over(id))
            c.box(r, 8,
                  primary    ? (over(id) ? 0x065dd3 : 0x126df0)
                  : over(id) ? t.hover
                             : t.bg,
                  primary ? 0 : t.border);
        c.text(label, r, 13, primary ? 0xffffff : link ? t.blue : t.detail, 550, DT_CENTER);
        hot(r, id);
    };
    option(14, CHECKRESET, L"恢复自动");
    option(107, CHECKSKIP, L"跳过此项");
    option(286, CANCELEDIT, L"取消");
    option(389, SAVEEDIT, L"保存");
}
