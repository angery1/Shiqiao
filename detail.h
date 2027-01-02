#pragma once
#include "view.h"
void View::detail(Canvas &c) {
    int pad = B < 395 ? 22 : 31, x = D + pad, w = B - pad * 2;
    button(c, {W - 118, 6, 34, 30}, MINIM, L"min", 16);
    button(c, {W - 80, 6, 34, 30}, MAXIM, IsZoomed(win) ? L"restore" : L"max", 15);
    button(c, {W - 42, 6, 34, 30}, CLOSE, L"close", 17, t.detail);
    auto sk = sel();
    if (!sk) {
        c.icon(L"layers", D + B / 2 - 22, H / 2 - 52, 44, t.quiet);
        c.text(L"选择一项技能查看详情", {D, H / 2 + 7, B, 28}, 15, t.muted, 500, DT_CENTER);
        return;
    }
    auto &s = *sk;
    if (inRaw) {
        button(c, {D + 18, 43, 31, 33}, BACK, L"back", 19);
        c.text(L"SKILL.md  ·  " + s.id, {D + 59, 43, B - 77, 33}, 15, t.ink, 600);
        c.rule(D + 23, 81, B - 46, t.border);
        return;
    }
    bool review = s.needsReview && !s.customized(cfg);
    S mode = s.customized(cfg) ? L"手动中文" : review ? L"待核对" : s.generated() ? L"自动中文" : L"中文显示";
    R chip{x, 10, 113, 27};
    C color = review ? t.detail : s.generated() ? t.blue : t.muted;
    c.box(chip, 9, over(CHINESE) ? t.side : s.generated() && !review ? t.sel : t.bg);
    c.icon(L"globe", x + 9, 16, 15, color, 1.65f);
    c.text(mode, {x + 28, 10, 64, 27}, 12, color, 500, DT_CENTER);
    c.icon(L"down", x + 92, 17, 14, color, 1.8f);
    hot(chip, CHINESE);
    c.cut({D, 43, B, H - 43});
    int y = 57 - infoY;
    auto touch = [&](R r, int a) {
        int top = std::max(r.y, 43), end = std::min(H, r.y + r.h);
        if (end > top)
            hot({r.x, top, r.w, end - top}, a);
    };
    bool isStar = s.starred(cfg);
    if (over(FAV))
        c.box({x + w - 34, y + 13, 35, 35}, 9, t.hover);
    c.icon(L"star", x + w - 29, y + 19, 23, isStar ? 0xf8a51d : t.muted, 1.65f, isStar);
    touch({x + w - 38, y + 10, 42, 41}, FAV);
    c.tile(s, x, y, 64);
    int tw = w - 118;
    int ts = 23;
    while (c.length(s.title, ts, 700) > tw && ts > 17)
        --ts;
    c.text(s.title, {x + 81, y + 1, tw, 34}, ts, t.ink, 700);
    c.text(s.cmd(), {x + 82, y + 35, w - 88, 24}, 14, t.muted, 400, 0, true);
    y += 85;
    int lines = c.para(s.summary, x, y, w, 24, 15, t.detail, 4);
    y += lines + 22;
    auto btn = [&](R r, const S &image, const S &label, int id, bool primary = false) {
        bool on = over(id);
        c.box(r, 10, primary ? (on ? 0x055bd4 : 0x126df0) : (on ? t.hover : t.bg), primary ? 0 : t.border,
              .8f);
        int mid = r.x + (r.w - 25 - c.length(label, 14, 550)) / 2;
        c.icon(image, mid, r.y + 11, 18, primary ? 0xffffff : t.detail, 1.85f);
        c.text(label, {mid + 25, r.y + 1, r.w - 28, r.h - 2}, 14, primary ? 0xffffff : t.detail, 550);
        touch(r, id);
    };
    int a = (w - 10) / 2;
    btn({x, y, a, 40}, L"copy", s.app == 1 || !s.manual ? L"复制名称" : L"复制指令", COPYCMD, true);
    btn({x + a + 10, y, w - a - 10, 40}, L"folder", L"打开目录", LOCATION);
    y += 65;
    c.text(L"技能信息", {x, y, w, 25}, 15, t.ink, 650);
    if (over(RAW))
        c.box({x + w - 88, y - 2, 90, 28}, 7, t.sel);
    c.text(L"查看原文", {x + w - 90, y, 70, 25}, 13, t.blue, 500, DT_RIGHT);
    c.icon(L"right", x + w - 16, y + 5, 14, t.blue, 2.2);
    touch({x + w - 91, y - 3, 95, 30}, RAW);
    y += 34;
    c.box({x, y, w, 147}, 13, t.bg, t.border, .7f);
    auto field = [&](S label, S val, int i, int action = 0) {
        int yy = y + 4 + 35 * i;
        if (action && over(action))
            c.box({x + 4, yy, w - 8, 34}, 7, t.hover);
        c.text(label, {x + 16, yy, 73, 35}, 13, t.muted);
        int right = action ? 38 : 16;
        if (i == 0)
            c.badge(s.app, x + w - 25 - c.length(val, 13, 500) - 18, yy + 8, 18);
        c.text(val, {x + 87, yy, w - 87 - right, 35}, 13, t.detail, 500, DT_RIGHT);
        if (action) {
            c.icon(L"down", x + w - 30, yy + 10, 15, t.muted, 2);
            touch({x + 3, yy, w - 6, 34}, action);
        }
        if (i < 3)
            c.rule(x + 15, yy + 35, w - 30, t.border);
    };
    field(L"所属应用", appNames[s.app], 0);
    const auto &src = s.selected();
    if (s.locations() > 1)
        field(L"技能来源", kinds[src.kind] + L"  ·  共 " + num(s.locations()) + L" 处", 1, SOURCES);
    else
        field(L"技能来源",
              kinds[src.kind] + (src.group.empty() || src.kind == BuiltIn ? S() : L"  ·  " + src.group), 1);
    field(L"用途分类", s.category(cfg), 2, CATEG);
    field(L"更新时间", dateStr(src.stamp), 3);
    y += 163;
    if (s.cached())
        y += c.para(s.kind == Disabled ? L"本地配置标记为停用。"
                                       : L"只在扩展缓存中发现，当前是否可用取决于应用和会话。",
                    x, y, w, 21, 13, t.muted) +
             12;
    auto localNote = s.note(cfg);
    c.text(L"我的备注", {x, y, w, 26}, 15, t.ink, 650);
    if (over(EDITNOTE))
        c.box({x + w - 71, y - 1, 71, 28}, 7, t.sel);
    c.icon(L"pen", x + w - 59, y + 6, 15, t.blue);
    c.text(localNote.empty() ? L"添加" : L"编辑", {x + w - 36, y, 35, 26}, 13, t.blue, 500);
    y += 32;
    int ny = y;
    y += c.para(localNote.empty() ? L"记下适用场景或常用的提示词…" : localNote, x, y, w, 22, 14,
                localNote.empty() ? t.quiet : t.detail, 6);
    touch({x, ny - 33, w, y - ny + 38}, EDITNOTE);
    y += 18;
    c.rule(x, y, w, t.border);
    y += 13;
    c.icon(L"folder", x, y + 4, 16, t.muted);
    S path = src.directoryLabel();
    if (over(COPYLOC))
        c.box({x + w - 26, y - 1, 26, 26}, 6, t.hover);
    c.icon(L"copy", x + w - 21, y + 4, 16, t.muted);
    if (c.length(path, 12) > w - 53)
        path = path.substr(0, 16) + L"…\\" + leaf(parent(path)) + L"\\" + leaf(path);
    c.text(path, {x + 24, y, w - 54, 24}, 12, t.muted);
    touch({x, y - 2, w, 30}, COPYLOC);
    y += 49;
    c.release();
    infoMax = std::max(0, y + infoY - H);
    scrollBar(c, W - 7, 46, H - 51, infoY, infoMax, SCROLLDETAIL);
}
void View::paint(HDC screen, RECT damage) {
    RECT r;
    GetClientRect(win, &r);
    if (!r.right || !r.bottom)
        return;
    if (IsRectEmpty(&damage))
        damage = r;
    HDC mem = CreateCompatibleDC(screen);
    int width = damage.right - damage.left, height = damage.bottom - damage.top;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = -height;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *pixels = nullptr;
    HBITMAP buf = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!buf) {
        DeleteDC(mem);
        return;
    }
    auto old = SelectObject(mem, buf);
    {
        Canvas c(mem, zoom, fonts, damage);
        hits.clear();
        c.block({0, 0, W + 2, H + 2}, t.canvas);
        sidebar(c);
        if (checks.open)
            checkPage(c);
        else {
            listing(c);
            detail(c);
        }
        if (!tip.empty()) {
            int width = std::min(B - 36, c.length(tip, 13, 500) + 48), left = D + (B - width) / 2;
            c.box({left, H - 58, width, 38}, 18, cfg.dark ? 0xf4f6fe : 0x272b35);
            c.text(tip, {left + 10, H - 58, width - 20, 38}, 13, cfg.dark ? 0x202227 : 0xffffff, 500,
                   DT_CENTER);
        }
        if (modal == 5)
            checkModal(c);
        else if (modal) {
            SolidBrush b(Color(68, 18, 28, 47));
            c.g.FillRectangle(&b, 0, 0, r.right, r.bottom);
            int x = W / 2 - 185, y = H / 2 - 98;
            c.box({x, y, 370, 196}, 18, t.canvas, t.border);
            c.text(modal == 1   ? L"个人备注"
                   : modal == 3 ? L"中文名称"
                   : modal == 4 ? L"中文简介"
                                : L"新建分类",
                   {x + 23, y + 11, 320, 44}, 18, t.ink, 650);
            c.text(modal == 1   ? L"仅保存到拾巧，可通过搜索找到。"
                   : modal >= 3 ? L"仅在拾巧中显示，清空后恢复默认内容。"
                                : L"输入分类名，并将当前技能移入此分类。",
                   {x + 24, y + 47, 333, 23}, 13, t.muted);
            c.box({x + 21, y + 75, 328, 38}, 8, t.canvas, t.blue, 1.4f);
            c.box({x + 161, y + 137, 87, 36}, 8, over(CANCELEDIT) ? t.hover : t.bg, t.border);
            c.box({x + 261, y + 137, 87, 36}, 8, over(SAVEEDIT) ? 0x065dd3 : 0x126df0);
            c.text(L"取消", {x + 161, y + 137, 87, 36}, 14, t.detail, 500, DT_CENTER);
            c.text(L"保存", {x + 261, y + 137, 87, 36}, 14, 0xffffff, 500, DT_CENTER);
            hot({x + 161, y + 137, 87, 36}, CANCELEDIT);
            hot({x + 261, y + 137, 87, 36}, SAVEEDIT);
        }
    }
    BitBlt(screen, damage.left, damage.top, width, height, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old);
    DeleteObject(buf);
    DeleteDC(mem);
}
