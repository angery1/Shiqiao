#pragma once
#include "graphics.h"
#include <memory>
struct Canvas {
    HDC dc;
    float z;
    Fonts &fonts;
    RECT dirty;
    Graphics g;
    Canvas(HDC d, float scale, Fonts &fs, RECT update) : dc(d), z(scale), fonts(fs), dirty(update), g(d) {
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        SetBkMode(dc, TRANSPARENT);
    }
    int p(int u) { return lroundf(u * z); }
    int px(int x) { return p(x) - dirty.left; }
    int py(int y) { return p(y) - dirty.top; }
    RECT rc(R r) { return {px(r.x), py(r.y), px(r.x + r.w), py(r.y + r.h)}; }
    bool touches(R r) {
        return p(r.x - 3) < dirty.right && p(r.x + r.w + 3) > dirty.left && p(r.y - 3) < dirty.bottom &&
               p(r.y + r.h + 3) > dirty.top;
    }
    void cut(R r) {
        RECT a = rc(r);
        IntersectClipRect(dc, a.left, a.top, a.right, a.bottom);
        g.SetClip(Rect(a.left, a.top, a.right - a.left, a.bottom - a.top));
    }
    void release() {
        SelectClipRgn(dc, nullptr);
        g.ResetClip();
    }
    void block(R r, C col) {
        if (!touches(r))
            return;
        RECT a = rc(r);
        HBRUSH br = CreateSolidBrush(cr(col));
        FillRect(dc, &a, br);
        DeleteObject(br);
    }
    void rule(int x, int y, int w, C c, bool vert = false) {
        RECT a = {px(x), py(y), vert ? px(x) + 1 : px(x + w), vert ? py(y + w) : py(y) + 1};
        HBRUSH br = CreateSolidBrush(cr(c));
        FillRect(dc, &a, br);
        DeleteObject(br);
    }
    void box(R r, float rad, C col, C edge = 0, float width = 1.0f) {
        if (r.w < 1 || r.h < 1 || !touches(r))
            return;
        GraphicsPath a;
        rounded(a, px(r.x) + .5f, py(r.y) + .5f, p(r.w) - 1.f, p(r.h) - 1.f, z * rad);
        SolidBrush b(rgb(col));
        g.FillPath(&b, &a);
        if (edge) {
            Pen pen(rgb(edge), width * z);
            g.DrawPath(&pen, &a);
        }
    }
    void circle(int x, int y, int size, C col) {
        if (!touches({x, y, size, size}))
            return;
        SolidBrush b(rgb(col));
        g.FillEllipse(&b, px(x), py(y), p(size), p(size));
    }
    void icon(const S &type, int x, int y, int size, C cc, float wt = 1.8f, bool solid = false) {
        if (!touches({x, y, size, size}))
            return;
        symbol(g, type, cc, px(x), py(y), p(size), wt, solid);
    }
    // Cache only small transparent glyphs. No full-window or per-row buffers survive a frame.
    static inline std::map<std::pair<S, int>, std::unique_ptr<Bitmap>> sprites;
    static inline int pixels = 0;
    static void clearSprites() {
        sprites.clear();
        pixels = 0;
    }
    template <class Paint> void sprite(S name, int x, int y, int n, Paint paint) {
        int side = p(n) + 4;
        if (side * side > 131072) {
            paint(g, px(x), py(y));
            return;
        }
        auto key = std::make_pair(std::move(name), side);
        auto it = sprites.find(key);
        if (it == sprites.end()) {
            // Only the current detail icon needs a large copy.
            if (n > 40) {
                auto old = std::find_if(sprites.begin(), sprites.end(),
                                        [&](const auto &s) { return s.first.second == side; });
                if (old != sprites.end()) {
                    pixels -= side * side;
                    sprites.erase(old);
                }
            }
            if (pixels + side * side > 131072 || sprites.size() >= 48)
                clearSprites();
            auto image = std::make_unique<Bitmap>(side, side, PixelFormat32bppPARGB);
            if (image->GetLastStatus() != Ok) {
                paint(g, px(x), py(y));
                return;
            }
            {
                Graphics draw(image.get());
                draw.Clear(Color(0, 0, 0, 0));
                draw.SetSmoothingMode(SmoothingModeAntiAlias);
                draw.SetPixelOffsetMode(PixelOffsetModeHalf);
                paint(draw, 2, 2);
            }
            pixels += side * side;
            it = sprites.emplace(std::move(key), std::move(image)).first;
        }
        g.DrawImage(it->second.get(), px(x) - 2, py(y) - 2, 0, 0, side, side, UnitPixel);
    }
    void badge(int app, int x, int y, int n) {
        if (!touches({x, y, n, n}))
            return;
        sprite(L"badge-" + num(app), x, y, n, [&](Graphics &g, int px, int py) {
            auto state = g.Save();
            g.TranslateTransform(px, py);
            g.ScaleTransform(p(n) / 24.f, p(n) / 24.f);
            if (app == 0) {
                GraphicsPath pth;
                pth.AddBezier(2, 13, 1, 10, 3, 7, 6, 7);
                pth.AddBezier(6, 7, 8, 0, 18, 2, 19, 8);
                pth.AddBezier(19, 8, 25, 9, 24, 20, 18, 21);
                pth.AddLine(18, 21, 7, 21);
                pth.AddBezier(7, 21, 2, 21, 1, 16, 2, 13);
                LinearGradientBrush b(PointF(4, 2), PointF(16, 21), rgb(0x46d0ff), rgb(0x2363ee));
                g.FillPath(&b, &pth);
                Pen pen(rgb(0xffffff), 1.85);
                stroke(pen);
                g.DrawLine(&pen, 7, 10, 10, 13);
                g.DrawLine(&pen, 10, 13, 7, 16);
                g.DrawLine(&pen, 13, 16, 17, 16);
            } else if (app == 1) {
                Pen a(rgb(0x3b87ff), 3.8), b(rgb(0x2abd81), 3.8), c(rgb(0xff724f), 3.8),
                    d(rgb(0xffb332), 3.8);
                stroke(a);
                stroke(b);
                stroke(c);
                stroke(d);
                g.DrawBezier(&a, 3, 19, 8, 19, 8, 5, 12, 5);
                g.DrawBezier(&b, 12, 5, 15, 5, 15, 11, 17, 14);
                g.DrawLine(&d, 17, 14, 19, 18);
                g.DrawLine(&c, 19, 18, 21, 19);
            } else {
                Pen a(rgb(0xde7955), 2.2f);
                stroke(a);
                for (int i = 0; i < 12; i++) {
                    float t = i * .523599f + .1f;
                    float r = 9.8f + (i % 3 - 1) * .7f;
                    g.DrawLine(&a, 12.f, 12.f, 12 + r * cosf(t), 12 + r * sinf(t));
                }
            }
            g.Restore(state);
        });
    }
    void tile(const Skill &s, int x, int y, int size) {
        if (!touches({x, y, size, size}))
            return;
        static const std::map<S, std::pair<C, C>> colors = {
            {L"target", {0xff995f, 0xf14551}}, {L"spark", {0xb492ff, 0x7740eb}},
            {L"layers", {0x63baff, 0x1768ec}}, {L"flag", {0xffbe56, 0xf87925}},
            {L"flask", {0x3ad8c4, 0x049f98}},  {L"chat", {0xc987fc, 0x9451dc}},
            {L"note", {0x5ab7fc, 0x1578e5}},   {L"code", {0x69a2ff, 0x424ddf}},
            {L"slide", {0xff9854, 0xfc533d}},  {L"picture", {0xff91ba, 0xee427d}},
            {L"play", {0xfe818f, 0xe83955}},   {L"chart", {0x45d6b1, 0x01a085}},
            {L"search", {0x50d2a7, 0x03a771}}, {L"box", {0x7e9fb8, 0x455f86}},
            {L"book", {0x65cdf5, 0x287dd3}},   {L"plus", {0x59cefd, 0x2876e4}}};
        auto it = colors.find(s.icon);
        auto c = it == colors.end() ? std::make_pair(0x809cffU, 0x5963e9U) : it->second;
        auto paint = [&](Graphics &g, float l, float t) {
            float w = p(size);
            GraphicsPath path;
            rounded(path, l, t, w, w, .255f * w);
            LinearGradientBrush b(PointF(l, t), PointF(l + w * .59f, t + w * 1.23f), rgb(c.first),
                                  rgb(c.second));
            g.FillPath(&b, &path);
            Pen edge(Color(30, 80, 100, 140), 1.f);
            g.DrawPath(&edge, &path);
            symbol(g, s.icon, 0xffffff, l + w * .185f, t + w * .185f, w * .63f, 1.9f);
        };
        sprite(L"tile-" + s.icon, x, y, size, paint);
    }
    void text(const S &s, R r, int size, C col, int bold = 400, UINT align = 0, bool mono = false) {
        if (s.empty() || r.w <= 0 || r.h <= 0 || !touches(r))
            return;
        // Consolas lacks CJK glyphs. Draw the entire mixed-script command with
        // the same UI font as the skill name instead of relying on GDI font linking.
        if (mono && std::any_of(s.begin(), s.end(), [](wchar_t ch) { return ch > 127; }))
            mono = false;
        auto old = SelectObject(dc, fonts.get(p(size), bold, mono));
        SetTextColor(dc, cr(col));
        auto a = rc(r);
        DrawTextW(dc, s.c_str(), (int)s.size(), &a,
                  align | DT_NOPREFIX | DT_VCENTER | DT_END_ELLIPSIS | DT_SINGLELINE);
        SelectObject(dc, old);
    }
    int length(const S &s, int size, int bold = 400) {
        auto old = SelectObject(dc, fonts.get(p(size), bold));
        SIZE wh{};
        GetTextExtentPoint32W(dc, s.data(), (int)s.size(), &wh);
        SelectObject(dc, old);
        return (int)ceil(wh.cx / z);
    }
    int para(S s, int x, int y, int w, int lh, int size, C color, int limit = 100) {
        auto old = SelectObject(dc, fonts.get(p(size)));
        int n = 0;
        s = trim(s);
        while (!s.empty() && n < limit) {
            int len = 0;
            SIZE wh{};
            GetTextExtentExPointW(dc, s.data(), (int)s.size(), p(w) - 1, &len, nullptr, &wh);
            len = std::max(len, 1);
            if (len < (int)s.size() && n + 1 < limit) {
                if (s[len] < 128 && iswalnum(s[len]) && s[len - 1] < 128 && iswalnum(s[len - 1])) {
                    int i = len;
                    while (i > len / 2 && s[i - 1] < 128 && iswalnum(s[i - 1]))
                        --i;
                    if (i > len / 2)
                        len = i;
                }
                if (wcschr(L"，。！？；、）》：", s[len]) && len > 1)
                    --len;
            }
            S part = n + 1 == limit ? s : s.substr(0, len);
            text(part, {x, y + n * lh, w, lh}, size, color);
            ++n;
            s = trim(s.substr(len));
        }
        SelectObject(dc, old);
        return n * lh;
    }
};
