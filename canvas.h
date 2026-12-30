#pragma once
#include "graphics.h"
struct Canvas {
    HDC dc;
    float z;
    Fonts &fonts;
    Graphics g;
    Canvas(HDC d, float scale, Fonts &fs) : dc(d), z(scale), fonts(fs), g(d) {
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        SetBkMode(dc, TRANSPARENT);
    }
    int p(int u) { return lroundf(u * z); }
    RECT rc(R r) { return {p(r.x), p(r.y), p(r.x + r.w), p(r.y + r.h)}; }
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
        RECT a = rc(r);
        HBRUSH br = CreateSolidBrush(cr(col));
        FillRect(dc, &a, br);
        DeleteObject(br);
    }
    void rule(int x, int y, int w, C c, bool vert = false) {
        RECT a = {p(x), p(y), vert ? p(x) + 1 : p(x + w), vert ? p(y + w) : p(y) + 1};
        HBRUSH br = CreateSolidBrush(cr(c));
        FillRect(dc, &a, br);
        DeleteObject(br);
    }
    void box(R r, float rad, C col, C edge = 0, float width = 1.0f) {
        if (r.w < 1 || r.h < 1)
            return;
        GraphicsPath a;
        rounded(a, p(r.x) + .5f, p(r.y) + .5f, p(r.w) - 1.f, p(r.h) - 1.f, z * rad);
        SolidBrush b(rgb(col));
        g.FillPath(&b, &a);
        if (edge) {
            Pen pen(rgb(edge), width * z);
            g.DrawPath(&pen, &a);
        }
    }
    void circle(int x, int y, int size, C col) {
        SolidBrush b(rgb(col));
        g.FillEllipse(&b, p(x), p(y), p(size), p(size));
    }
    void icon(const S &type, int x, int y, int size, C cc, float wt = 1.8f, bool solid = false) {
        symbol(g, type, cc, p(x), p(y), p(size), wt, solid);
    }
    void badge(int app, int x, int y, int n) {
        auto state = g.Save();
        g.TranslateTransform(p(x), p(y));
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
            Pen a(rgb(0x3b87ff), 3.8), b(rgb(0x2abd81), 3.8), c(rgb(0xff724f), 3.8), d(rgb(0xffb332), 3.8);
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
    }
    void tile(const Skill &s, int x, int y, int size) {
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
        float w = p(size), l = p(x), t = p(y);
        GraphicsPath path;
        rounded(path, l, t, w, w, .255f * w);
        LinearGradientBrush b(PointF(l, t), PointF(l + w * .59f, t + w * 1.23f), rgb(c.first), rgb(c.second));
        g.FillPath(&b, &path);
        Pen edge(Color(30, 80, 100, 140), 1.f);
        g.DrawPath(&edge, &path);
        symbol(g, s.icon, 0xffffff, l + w * .185f, t + w * .185f, w * .63f, 1.9f);
    }
    void text(const S &s, R r, int size, C col, int bold = 400, UINT align = 0, bool mono = false) {
        if (s.empty() || r.w <= 0 || r.h <= 0)
            return;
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
