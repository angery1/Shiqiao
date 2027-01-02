#pragma once
#include "scan.h"
#include "canvas.h"
#include "skill_board.h"
#include <windowsx.h>
#include <commctrl.h>
enum Action {
    NONE,
    CLOSE,
    MAXIM,
    MINIM,
    REFRESH,
    THEME,
    MANAGE,
    SEARCH,
    CLEAR,
    SORT,
    FAV,
    COPYCMD,
    LOCATION,
    COPYLOC,
    ORIGIN,
    CATEG,
    SOURCES,
    EDITNOTE,
    ADDNOTE,
    SAVEEDIT,
    CANCELEDIT,
    RAW,
    BACK,
    SCROLLLIST,
    SCROLLSIDE,
    SCROLLDETAIL,
    HELP,
    UPDATES,
    CHINESE,
    EDITNAME,
    EDITSUMMARY,
    CHECKHUB,
    CHECKBACK,
    CHECKALL,
    CHECKONE,
    CHECKLINK,
    CHECKOPEN,
    CHECKFROMROW,
    CHECKDIFF,
    CHECKSCROLL,
    CHECKSKILL,
    CHECKRESET,
    CHECKSKIP,
    CHECKMODE,
    CHECKSELECT,
    CHECKINSTALL,
    CHECKINSTALLONE,
    CHECKUNDO,
    CHECKTRUST,
    CHECKMANAGED,
    CHECKMORE,
    CHECKTAB = 60,
    NAV = 100,
    ROW = 10000,
    CHECKROW = 1000000,
    CHECKBOXROW = 2000000
};
const V sortNames = {L"最近更新", L"名称排序", L"应用排序"};
const V topNames = {L"全部技能", L"个人技能", L"我的收藏", L"扩展缓存"};
const C tints[] = {0x916bf5, 0x4a84f7, 0xff9c38, 0xf16491, 0x18b9a3, 0x73819a};
struct Hit {
    R r;
    int id;
};
struct View {
    HWND win = nullptr, edit = nullptr, note = nullptr, raw = nullptr, tips = nullptr;
    void guide(int id, R r, const wchar_t *s) {
        if (!tips)
            return;
        TOOLINFOW info{};
        info.cbSize = sizeof(info);
        info.hwnd = win;
        info.uId = id;
        info.uFlags = TTF_SUBCLASS;
        info.rect = RECT{p(r.x), p(r.y), p(r.x + r.w), p(r.y + r.h)};
        info.lpszText = const_cast<LPWSTR>(s);
        if (!SendMessageW(tips, TTM_ADDTOOLW, 0, (LPARAM)&info))
            SendMessageW(tips, TTM_NEWTOOLRECTW, 0, (LPARAM)&info);
    }
    float zoom = 1;
    int W = 1016, H = 666, L = 188, M = 348, D = 536, B = 480, top = 105, rowh = 66;
    int current = 0, filter = 0, offset = 0, sideY = 0, infoY = 0, sideMax = 0, infoMax = 0;
    int hover = 0, pressed = 0, modal = 0;
    bool pending = false, manualUpdate = false;
    S nextVersion;
    void checkForUpdates(bool manual) {
        if (!nextVersion.empty()) {
            flash(L"已更新到 " + nextVersion + L"，重新打开后生效");
            return;
        }
        manualUpdate |= manual;
        if (!pending)
            pending = Updates::begin(win);
        if (manual)
            flash(pending ? L"正在检查更新…" : L"无法开始检查，请稍后重试");
    }
    void gotUpdate(Updates::Reply *data) {
        std::unique_ptr<Updates::Reply> r(data);
        pending = false;
        if (!manualUpdate && !cfg.autoUpdate)
            return;
        if (r->status == Updates::Ready) {
            if (Updates::install(r->release)) {
                nextVersion = wide(r->release.ver);
                flash(L"已更新到 " + nextVersion + L"，重新打开后生效");
            } else
                flash(L"更新未安装，请检查文件夹写入权限");
        } else if (r->status == Updates::Rejected)
            flash(L"版本校验未通过，继续使用当前版本");
        else if (manualUpdate)
            flash(r->status == Updates::Latest ? L"当前已是最新版本" : L"暂时无法连接 GitHub");
        manualUpdate = false;
    }
    bool inRaw = false, tracking = false;
    int drag = 0, startDrag = 0, dragValue = 0;
    S q, tip;
    std::vector<Hit> hits;
    std::vector<int> visible;
    V categories;
    int n[7] = {};
    int added = 0, changed = 0, removed = 0;
    static S finger(const S &s) {
        U64 v = 14695981039346656037ULL;
        for (auto c : s) {
            v ^= c;
            v *= 1099511628211ULL;
        }
        return std::to_wstring(v);
    }
    void detect() {
        added = changed = removed = 0;
        S p = parent(cfg.file) + L"\\inventory.tsv", before = readText(p, 4194304);
        // Older inventories have one (path hash, fingerprint) pair per line.
        // Store every location on one line so losing a copy is not a removal.
        Dict last, owner, fingerprints;
        for (auto &line : split(before, L'\n')) {
            auto r = split(line, L'\t');
            if (r.size() < 2 || r.size() % 2 != 0)
                continue;
            last[r[0]] = line;
            for (size_t i = 0; i < r.size(); i += 2) {
                owner[r[i]] = r[0];
                fingerprints[r[i]] = r[i + 1];
            }
        }
        bool first = !exists(p) || before.empty();
        S now = L"v1\n";
        for (auto &s : db.all) {
            if (s.cached())
                continue;
            S base = s.id + L"\n" + (s.generated() ? s.sourceTitle : s.draftTitle) + L"\n" + s.desc + L"\n" +
                     (s.generated() ? s.sourceBrief : s.draftSummary) + L"\n";
            bool known = false, unchanged = false;
            for (int i = 0; i < s.locations(); ++i) {
                const auto &source = s.source(i);
                S id = finger(source.key), fp = finger(base + std::to_wstring(source.stamp));
                if (i)
                    now += L"\t";
                now += id + L"\t" + fp;
                auto it = owner.find(id);
                if (it != owner.end() && last.count(it->second)) {
                    known = true;
                    unchanged |= fingerprints.at(id) == fp;
                }
            }
            now += L"\n";
            for (int i = 0; i < s.locations(); ++i) {
                auto it = owner.find(finger(s.source(i).key));
                if (it != owner.end())
                    last.erase(it->second);
            }
            if (!first && !known) {
                s.change = 2;
                ++added;
            } else if (known && !unchanged) {
                s.change = 1;
                ++changed;
            }
        }
        // A temporarily unavailable directory must not hide healthy new entries, or trigger
        // false removals. Reconcile the remaining fingerprints on the next complete scan.
        if (db.errors == 0)
            removed = (int)last.size();
        else
            for (const auto &row : last)
                now += row.second + L"\n";
        if (before != now) {
            CreateDirectoryW(parent(p).c_str(), nullptr);
            if (writeText(p + L".tmp", now))
                MoveFileExW((p + L".tmp").c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING);
        }
    }
    Fonts fonts;
    Theme t;
    Settings cfg;
    Library db;
    SkillUpdates::Board checks;
    void checkPage(Canvas &c);
    void checkModal(Canvas &c);
    void showChecks(bool show, const S &key = {});
    void checkCommand(int a);
    void gotChecks();
    void kickoff();
    void installChecks(bool all, bool rollback, bool unattended);
    void gotInstall();
    void checkMode();
    bool closing = false;
    void checkKey(int k, bool ctrl);
    void languageMenu();
    HBRUSH searchBrush = nullptr, paperBrush = nullptr;
    int p(int v) const { return lroundf(v * zoom); }
    int dip(int v) const { return lroundf(v / zoom); }
    int size() const { return (int)visible.size(); }
    Skill *sel() { return current >= 0 && current < size() ? &db.all[visible[current]] : nullptr; }
    int listH() const { return H - top - 33; }
    int listMax() const { return std::max(0, size() * rowh - listH()); }
    void redraw() { InvalidateRect(win, nullptr, FALSE); }
    void redraw(R area) {
        RECT r{p(area.x - 2), p(area.y - 2), p(area.x + area.w + 2), p(area.y + area.h + 2)};
        InvalidateRect(win, &r, FALSE);
    }
    void redrawControl(int id) {
        if (!id || id == SEARCH)
            return;
        for (auto &h : hits)
            if (h.id == id) {
                redraw(h.r);
                break;
            }
    }
    void setHover(int id) {
        if (hover != id) {
            redrawControl(hover);
            hover = id;
            redrawControl(id);
        }
    }
    void redrawScrollArea(int which) {
        if (which == CHECKSCROLL)
            redraw({L, checks.top, M, checks.height(H)});
        else if (which == SCROLLLIST)
            redraw({L, top, M, listH()});
        else if (which == SCROLLSIDE)
            redraw({0, 70, L, H - 132});
        else
            redraw({D, 43, B, H - 43});
    }
    int hit(int x, int y) const {
        for (auto i = hits.rbegin(); i != hits.rend(); ++i)
            if (i->r.contains(x, y))
                return i->id;
        return 0;
    }
    void hot(R r, int id) {
        if (!modal || id == SAVEEDIT || id == CANCELEDIT || id == CLOSE || id == CHECKRESET || id == CHECKSKIP)
            hits.push_back({r, id});
    }
    bool over(int a) { return hover == a || (pressed == a && a); }
    void keepVisible() {
        offset = std::clamp(offset, 0, listMax());
        if (!size())
            return;
        if (current * rowh < offset)
            offset = current * rowh;
        if ((current + 1) * rowh > offset + listH())
            offset = std::max(0, (current + 1) * rowh - listH());
    }
    void setIndex(int i, bool reveal = true) {
        current = std::clamp(i, 0, std::max(0, size() - 1));
        infoY = 0;
        if (reveal)
            keepVisible();
        redraw();
    }
    void setTheme() {
        t = Theme(cfg.dark);
        if (searchBrush)
            DeleteObject(searchBrush);
        if (paperBrush)
            DeleteObject(paperBrush);
        searchBrush = CreateSolidBrush(cr(t.bg));
        paperBrush = CreateSolidBrush(cr(t.canvas));
        BOOL d = cfg.dark;
        DwmSetWindowAttribute(win, 20, &d, sizeof(d));
        redraw();
    }
    void rebuild(const S &preserve = L"") {
        std::fill(n, n + 7, 0);
        visible.clear();
        categories = cats;
        for (auto &pair : cfg.classes)
            if (std::find(categories.begin(), categories.end(), pair.second) == categories.end())
                categories.push_back(pair.second);
        if (filter >= 7 + (int)categories.size())
            filter = 0;
        SkillSearch lookup(db.all, cfg, q);
        for (int i = 0; i < (int)db.all.size(); ++i) {
            auto &s = db.all[i];
            bool star = s.starred(cfg);
            if (s.cached())
                n[3]++;
            else {
                n[0]++;
                if (s.kind <= Project)
                    n[1]++;
                n[4 + s.app]++;
            }
            if (star)
                n[2]++;
            if (filter == 2 && !star)
                continue;
            if (filter != 2 && (filter != 0 || lookup.query.empty()) && (s.cached() != (filter == 3)))
                continue;
            if (filter == 1 && s.kind > Project)
                continue;
            if (filter >= 4 && filter < 7 && s.app != filter - 4)
                continue;
            if (filter >= 7 && s.category(cfg) != categories[filter - 7])
                continue;
            if (lookup.include(i))
                visible.push_back(i);
        }
        lookup.sort(visible);
        current = 0;
        offset = 0;
        if (!preserve.empty())
            for (int i = 0; i < size(); i++)
                if (db.all[visible[i]].locate(preserve) >= 0) {
                    current = i;
                    break;
                }
        setIndex(current);
        hover = 0;
    }
    void flash(S text) {
        tip = std::move(text);
        SetTimer(win, 1, 1750, nullptr);
        redraw();
    }
    void refresh(bool silent = false) {
        if (checks.deployment) {
            flash(L"正在切换技能版本，请完成后再刷新");
            return;
        }
        auto key = sel() ? sel()->selected().key : L"";
        V alternatives;
        if (auto s = sel(); s && !s->copies.empty())
            for (int i = 0; i < s->locations(); ++i)
                if (i != s->active)
                    alternatives.push_back(s->source(i).key);
        int prev = n[0];
        db.scan(cfg);
        detect();
        if (checks.open)
            checks.build(db, cfg, H);
        else
            checks.discard();
        if (!silent && cfg.skillCheck)
            SetTimer(win, 2, 800, nullptr);
        rebuild(key);
        if (auto s = sel(); s && !key.empty()) {
            int location = s->locate(key);
            if (location >= 0)
                s->active = location;
            else if (!alternatives.empty()) {
                // The selected location disappeared. Keep the skill in view if a copy remains.
                auto it = std::find_if(visible.begin(), visible.end(), [&](int index) {
                    return std::any_of(alternatives.begin(), alternatives.end(),
                                       [&](const S &k) { return db.all[index].locate(k) >= 0; });
                });
                if (it != visible.end())
                    setIndex(int(it - visible.begin()));
            }
        }
        if (added || changed || removed) {
            S update;
            if (added)
                update += L"新增 " + num(added) + L" 项  ";
            if (changed)
                update += L"更新 " + num(changed) + L" 项  ";
            if (removed)
                update += L"移出 " + num(removed) + L" 项";
            flash(trim(update));
        } else if (!silent) {
            auto d = n[0] - prev;
            S msg = d == 0  ? L"已刷新  ·  " + num(n[0]) + L" 项技能"
                    : d > 0 ? L"新增 " + num(d) + L" 项技能"
                            : L"减少 " + num(-d) + L" 项技能";
            if (db.errors)
                msg = L"已刷新，有 " + num(db.errors) + L" 处目录或文件无法读取";
            flash(msg);
        }
    }
    void changeFilter(int i) {
        filter = i;
        inRaw = false;
        ShowWindow(raw, SW_HIDE);
        SetWindowTextW(edit, L"");
        q.clear();
        SetFocus(win);
        rebuild();
    }
    void arrange() {
        RECT r{};
        GetClientRect(win, &r);
        W = dip(r.right);
        H = dip(r.bottom);
        L = std::clamp((int)(.194f * W), 181, 222);
        M = std::clamp((int)(.344f * W), 285, 446);
        D = L + M;
        B = W - D;
        if (!edit)
            return;
        for (auto h : {edit, note, raw})
            SendMessageW(h, WM_SETFONT, (WPARAM)fonts.get(p(h == raw ? 14 : 14)), FALSE);
        int cut = q.empty() && M >= 312 ? 121 : 101;
        MoveWindow(edit, p(L + 47), p(25), p(M - cut), p(23), TRUE);
        if (modal == 5)
            MoveWindow(note, p(W / 2 - 218), p(H / 2 - 25), p(436), p(26), TRUE);
        else
            MoveWindow(note, p(W / 2 - 155), p(H / 2 - 17), p(310), p(26), TRUE);
        MoveWindow(raw, p(D + 23), p(89), p(B - 42), p(H - 108), TRUE);
        guide(UPDATES, {L - 86, H - 49, 34, 35}, L"软件更新与版本");
        guide(THEME, {L - 48, H - 49, 34, 35}, L"切换浅色或深色外观");
        guide(MANAGE, {12, H - 50, L - 103, 37}, L"管理项目与扫描目录");
        guide(REFRESH, {D - 45, H - 30, 28, 27}, L"重新扫描技能   F5");
        guide(CLOSE, {W - 42, 6, 34, 30}, L"关闭并退出   Alt+F4");
        if (checks.open)
            checks.reveal(H);
        guide(FAV, checks.open ? R{} : R{W - 65, 66, 43, 44}, L"收藏或取消收藏   Ctrl+D");
        offset = std::clamp(offset, 0, listMax());
        redraw();
    }
    void button(Canvas &c, R r, int id, const S &icon, int sz, C color = 0) {
        if (over(id))
            c.box(r, 7, id == CLOSE ? 0xe74747 : t.hover);
        c.icon(icon, r.x + (r.w - sz) / 2, r.y + (r.h - sz) / 2, sz,
               id == CLOSE && over(id) ? 0xffffff
               : color                 ? color
                                       : t.muted,
               1.8f);
        hot(r, id);
    }
    void scrollBar(Canvas &c, int x, int y, int h, int value, int maximum, int id) {
        if (maximum < 1)
            return;
        int hh = std::max(28, h * h / (h + maximum)), dy = int((double)value * (h - hh) / maximum);
        if (id == SCROLLLIST || drag == id || hover == id || maximum > 0)
            c.box({x, y + dy, hover == id || drag == id ? 6 : 4, hh}, 3,
                  over(id) || drag == id ? t.quiet
                  : cfg.dark             ? 0x535864
                                         : 0xd4d9e1);
        hot({x - 3, y, 10, h}, id);
    }
    void sidebar(Canvas &c) {
        c.block({0, 0, L, H}, t.rail);
        c.rule(L - 1, 0, H, t.border, true);
        if (c.touches({21, 22, 32, 32}))
            logo(c.g, c.px(21), c.py(22), p(32));
        c.text(L"拾巧", {63, 15, 53, 45}, 21, t.ink, 700);
        c.text(L"Shiqiao", {113, 20, L - 117, 40}, 13, t.muted, 500);
        int edge = H - 62, y = 73 - sideY;
        c.cut({0, 70, L - 1, edge - 70});
        auto nav = [&](int f, const S &title, const S &ico, C col, int h = 36) {
            int y0 = y;
            y += h;
            if (y0 + h < 70 || y0 >= edge)
                return;
            bool sel = f == -1 ? checks.open : (!checks.open && filter == f);
            int a = f == -1 ? CHECKHUB : NAV + f;
            R r{12, y0, L - 24, h - 2};
            if (sel || over(a))
                c.box(r, 8, sel ? t.side : t.hover);
            if (f >= 7)
                c.circle(27, y0 + h / 2 - 5, 9, col);
            else if (f >= 4)
                c.badge(f - 4, 21, y0 + (h - 21) / 2, 21);
            else
                c.icon(ico, 22, y0 + (h - 20) / 2, 19, sel ? t.blue : col, 1.9f);
            c.text(title, {49, y0 - 1, L - (f < 7 ? 91 : 68), h}, L < 188 && f >= 4 && f <= 6 ? 13 : 14,
                   sel ? t.blue : t.detail, sel ? 650 : 450);
            if (f == -1) {
                if (checks.count[2]) {
                    c.box({L - 50, y0 + 7, 28, 21}, 10, 0x126df0);
                    c.text(num(checks.count[2]), {L - 50, y0 + 6, 28, 22}, 12, 0xffffff, 600, DT_CENTER);
                } else
                    c.text(checks.job ? L"…" : L"Ctrl U", {L - 71, y0 - 1, 46, h}, 11,
                           sel ? t.blue : t.quiet, 450, DT_RIGHT);
            } else if (f < 7)
                c.text(num(n[f]), {L - 53, y0 - 1, 28, h}, 12, sel ? t.blue : t.muted, 450, DT_RIGHT);
            int a0 = std::max(y0, 70), b0 = std::min(y0 + h - 1, edge);
            if (a0 < b0)
                hot({12, a0, L - 24, b0 - a0}, a);
        };
        auto header = [&](S title) {
            y += 10;
            c.text(title, {23, y, L - 40, 25}, 12, t.muted, 500);
            y += 28;
        };
        nav(0, topNames[0], L"grid", t.blue);
        nav(1, topNames[1], L"user", t.muted);
        nav(2, topNames[2], L"star", 0xf0a420);
        nav(-1, L"技能更新", L"refresh", t.blue);
        header(L"应用");
        for (int i = 0; i < 3; i++)
            nav(4 + i, appNames[i], L"", 0);
        header(L"分类");
        for (int i = 0; i < (int)categories.size(); i++)
            nav(i + 7, categories[i], L"", tints[i % 6], 31);
        y += 7;
        nav(3, topNames[3], L"archive", t.muted, 34);
        c.release();
        sideMax = std::max(0, y + sideY - edge + 4);
        scrollBar(c, L - 7, 74, edge - 78, sideY, sideMax, SCROLLSIDE);
        c.rule(19, edge + 3, L - 38, t.border);
        if (over(MANAGE))
            c.box({12, H - 49, L - 103, 36}, 8, t.hover);
        c.icon(L"folder", 23, H - 40, 19, t.muted);
        c.text(L"目录", {50, H - 48, L - 132, 35}, 13, t.detail, 500);
        hot({12, H - 50, L - 103, 37}, MANAGE);
        button(c, {L - 86, H - 49, 34, 35}, UPDATES, L"update", 19);
        if (!nextVersion.empty())
            c.circle(L - 63, H - 44, 7, 0x18b990);
        button(c, {L - 48, H - 49, 34, 35}, THEME, cfg.dark ? L"sun" : L"moon", 18);
    }
    void listing(Canvas &c) {
        c.rule(D - 1, 0, H, t.border, true);
        bool focus = GetFocus() == edit;
        c.box({L + 16, 16, M - 32, 39}, 10, t.bg, focus ? t.blue : t.border, focus ? 1.3f : .8f);
        c.icon(L"search", L + 28, 27, 17, t.muted, 2);
        hot({L + 16, 16, M - 32, 39}, SEARCH);
        if (q.empty() && M >= 312) {
            c.box({D - 67, 25, 41, 21}, 5, t.canvas, t.border, .8f);
            c.text(L"Ctrl K", {D - 67, 24, 41, 22}, 11, t.quiet, 500, DT_CENTER);
        } else if (!q.empty())
            button(c, {D - 48, 23, 25, 25}, CLEAR, L"close", 14);
        S title = filter < 4 ? topNames[filter] : filter < 7 ? appNames[filter - 4] : categories[filter - 7];
        if (!q.empty())
            title = L"搜索结果";
        c.text(title, {L + 22, 66, M - 150, 30}, 17, t.ink, 700);
        int titleW = std::min(c.length(title, 17, 700), M - 150);
        c.text(num(size()), {L + 29 + titleW, 68, 39, 29}, 13, t.quiet, 450);
        if (over(SORT))
            c.box({D - 109, 67, 93, 29}, 7, t.hover);
        c.icon(L"sort", D - 103, 73, 16, t.muted);
        c.text(sortNames[cfg.order], {D - 82, 66, 60, 30}, 12, t.muted, 500);
        c.icon(L"down", D - 34, 74, 14, t.muted, 2.1f);
        hot({D - 110, 64, 96, 34}, SORT);
        c.cut({L + 1, top, M - 2, listH()});
        if (!size()) {
            c.icon(filter == 2 ? L"star" : L"search", L + M / 2 - 18, top + listH() / 2 - 56, 36, t.quiet);
            c.text(q.empty() && filter == 2 ? L"还没有收藏" : L"没有匹配的技能",
                   {L, top + listH() / 2 - 7, M, 25}, 15, t.detail, 600, DT_CENTER);
            c.text(q.empty() ? L"点击技能旁的星标即可收藏" : L"尝试更短的词或更换分类",
                   {L, top + listH() / 2 + 23, M, 21}, 13, t.muted, 400, DT_CENTER);
        }
        for (int i = offset / rowh; i < size(); i++) {
            int y = top + i * rowh - offset;
            if (y >= top + listH())
                break;
            Skill &s = db.all[visible[i]];
            bool star = s.starred(cfg);
            R r = {L + 10, y + 1, M - 21, rowh - 3};
            if (i == current || hover == ROW + i)
                c.box(r, 11, i == current ? t.sel : t.bg);
            c.tile(s, L + 22, y + 13, 39);
            c.text(s.title, {L + 74, y + 8, M - 112 - (s.change || s.cached() ? 32 : 0), 25}, 15, t.ink, 600);
            c.badge(s.app, L + 74, y + 37, 15);
            int badge = s.locations() > 1 ? 48 : 0;
            c.text(s.id, {L + 94, y + 33, M - 126 - badge, 23}, 12, i == current ? t.blue : t.muted);
            if (badge)
                c.text(num(s.locations()) + L" 处", {D - 79, y + 33, 46, 23}, 11, t.muted, 500, DT_RIGHT);
            if (star)
                c.icon(L"star", D - 37, y + 14, 14, 0xf1a923, 1.5, true);
            if (s.change)
                c.text(s.change == 2 ? L"新增" : L"更新", {D - 68, y + 9, 32, 22}, 11, t.blue, 500, DT_RIGHT);
            if (s.cached())
                c.text(s.kind == Disabled ? L"停用" : L"缓存", {D - 68, y + 9, 32, 22}, 11, t.muted, 500,
                       DT_RIGHT);
            hot({r.x, std::max(top, r.y), r.w, std::min(r.y + r.h, top + listH()) - std::max(top, r.y)},
                ROW + i);
        }
        c.release();
        scrollBar(c, D - 7, top, listH() - 2, offset, listMax(), SCROLLLIST);
        c.rule(L, H - 33, M - 1, t.border);
        c.circle(L + 22, H - 20, 7, db.errors ? 0xff962e : 0x28b880);
        c.text(db.errors ? L"有目录未读取" : L"已扫描本机  ·  启动时刷新技能", {L + 36, H - 33, M - 85, 33},
               12, t.muted);
        button(c, {D - 45, H - 30, 28, 27}, REFRESH, L"refresh", 15);
    }
    void detail(Canvas &c);
    void paint(HDC screen, RECT damage);
    void command(int a);
    void popFolder();
    void popCategory();
    void setupInput(int type);
    void save() {
        if (!cfg.save())
            flash(L"整理信息未能保存，请检查写入权限");
    }
    void toggleRaw();
    void copy(const S &content);
    void key(int code, bool ctrl);
    void wheel(int x, int delta);
    void scrollTo(int y);
    void choosePath(int app);
};
