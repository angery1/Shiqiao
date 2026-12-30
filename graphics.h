#pragma once
#include "base.h"
using namespace Gdiplus;
using C = unsigned int;
inline Color rgb(C v, BYTE a = 255) {
    return Color(a, (v >> 16) & 255, (v >> 8) & 255, v & 255);
}
inline COLORREF cr(C c) {
    return RGB(c >> 16, (c >> 8) & 255, c & 255);
}
struct R {
    int x = 0, y = 0, w = 0, h = 0;
    bool contains(int a, int b) const { return a >= x && a < x + w && b >= y && b < y + h; }
};
struct Theme {
    C canvas = 0xffffff, rail = 0xf3f5f9, bg = 0xf7f8fb, ink = 0x181b23, detail = 0x39404c, muted = 0x707886,
      quiet = 0x767f90, border = 0xe2e6ec, hover = 0xeceff5, blue = 0x126bf5, sel = 0xe9f1ff, side = 0xdfeaff,
      chip = 0xeef1f6;
    explicit Theme(bool dark = false) {
        if (dark) {
            canvas = 0x202227;
            rail = 0x191b20;
            bg = 0x292c33;
            ink = 0xf1f4fa;
            detail = 0xd3d8df;
            muted = 0xa8b1c1;
            quiet = 0x9ea7b6;
            border = 0x353943;
            hover = 0x30343d;
            blue = 0x69a9ff;
            sel = 0x253c5c;
            side = 0x233b5e;
            chip = 0x353a44;
        }
    }
};
struct Fonts {
    std::map<int, HFONT> fs;
    S face = L"Microsoft YaHei UI";
    void reset() {
        for (auto &f : fs)
            DeleteObject(f.second);
        fs.clear();
    }
    ~Fonts() { reset(); }
    HFONT get(int size, int weight = 400, bool mono = false) {
        int k = weight * 10000 + size + (mono ? 5000 : 0);
        auto it = fs.find(k);
        if (it != fs.end())
            return it->second;
        return fs[k] = CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH,
                                   mono ? L"Consolas" : face.c_str());
    }
};
inline void rounded(GraphicsPath &path, float x, float y, float w, float h, float r) {
    float d = std::min({r * 2, w, h});
    if (d <= 0) {
        path.AddRectangle(RectF(x, y, w, h));
        return;
    }
    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(x + w - d, y, d, d, 270, 90);
    path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    path.AddArc(x, y + h - d, d, d, 90, 90);
    path.CloseFigure();
}
inline void stroke(Pen &pen) {
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    pen.SetLineJoin(LineJoinRound);
}
inline void symbol(Graphics &g, const S &type, C colour, float xx, float yy, float size, float weight = 1.8f,
                   bool solid = false) {
    auto state = g.Save();
    g.TranslateTransform(xx, yy);
    g.ScaleTransform(size / 24, size / 24);
    Pen pen(rgb(colour), weight);
    stroke(pen);
    SolidBrush b(rgb(colour));
    auto line = [&](float x, float y, float x1, float y1) { g.DrawLine(&pen, x, y, x1, y1); };
    auto ring = [&](float x, float y, float r) { g.DrawEllipse(&pen, x - r, y - r, r * 2, r * 2); };
    auto dot = [&](float x, float y, float r) { g.FillEllipse(&b, x - r, y - r, r * 2, r * 2); };
    auto rect = [&](float x, float y, float w, float h, float r) {
        GraphicsPath p;
        rounded(p, x, y, w, h, r);
        g.DrawPath(&pen, &p);
    };
    auto path = [&](std::initializer_list<PointF> a, bool close = false, bool fill = false) {
        std::vector<PointF> v(a);
        if (fill)
            g.FillPolygon(&b, v.data(), int(v.size()));
        if (close)
            g.DrawPolygon(&pen, v.data(), int(v.size()));
        else
            g.DrawLines(&pen, v.data(), int(v.size()));
    };
    if (type == L"update") {
        path({{6, 10}, {12, 16}, {18, 10}});
        line(12, 3, 12, 16);
        path({{3, 16}, {3, 20}, {21, 20}, {21, 16}});
    } else if (type == L"search") {
        ring(10, 10, 7);
        line(15, 15, 21, 21);
    } else if (type == L"plus") {
        line(4, 12, 20, 12);
        line(12, 4, 12, 20);
    } else if (type == L"grid") {
        for (int x : {3, 13})
            for (int y : {3, 13}) {
                GraphicsPath p;
                rounded(p, x, y, 8, 8, 2);
                g.FillPath(&b, &p);
            }
    } else if (type == L"star") {
        PointF a[10];
        for (int i = 0; i < 10; i++) {
            float t = (i * 36 - 90) * 0.01745329f;
            float r = i % 2 ? 5.55f : 10.1f;
            a[i] = PointF(12 + cosf(t) * r, 12.4f + sinf(t) * r);
        }
        if (solid)
            g.FillPolygon(&b, a, 10);
        g.DrawPolygon(&pen, a, 10);
    } else if (type == L"user") {
        ring(12, 7.2, 4.1);
        g.DrawBezier(&pen, 4.f, 20.f, 4.f, 12.f, 20.f, 12.f, 20.f, 20.f);
    } else if (type == L"close") {
        line(5, 5, 19, 19);
        line(5, 19, 19, 5);
    } else if (type == L"min") {
        line(4, 12, 20, 12);
    } else if (type == L"max") {
        rect(5, 5, 14, 14, 2);
    } else if (type == L"restore") {
        rect(4, 8, 12, 12, 1);
        path({{8, 5}, {8, 4}, {20, 4}, {20, 16}, {19, 16}});
    } else if (type == L"clock") {
        ring(12, 12, 9);
        path({{12, 6}, {12, 12}, {16, 14}});
    } else if (type == L"copy") {
        rect(8, 8, 13, 13, 2.6);
        path({{5, 16}, {4, 16}, {3, 15}, {3, 5}, {5, 3}, {15, 3}, {16, 4}, {16, 5}});
    } else if (type == L"folder") {
        path(
            {{2, 7}, {2, 18}, {4, 20}, {20, 20}, {22, 18}, {22, 8}, {20, 6}, {11, 6}, {9, 4}, {4, 4}, {2, 6}},
            true);
        line(3, 10, 21, 10);
    } else if (type == L"refresh") {
        g.DrawArc(&pen, 3, 3, 18, 18, -42, 300);
        path({{20, 3}, {20, 9}, {14, 9}});
    } else if (type == L"sort") {
        line(5, 6, 20, 6);
        line(5, 12, 16, 12);
        line(5, 18, 11, 18);
    } else if (type == L"more") {
        dot(5, 12, 1.6);
        dot(12, 12, 1.6);
        dot(19, 12, 1.6);
    } else if (type == L"down") {
        path({{6, 9}, {12, 15}, {18, 9}});
    } else if (type == L"right") {
        path({{9, 6}, {15, 12}, {9, 18}});
    } else if (type == L"back") {
        path({{14, 5}, {7, 12}, {14, 19}});
    } else if (type == L"check") {
        path({{4, 12}, {10, 18}, {20, 6}});
    } else if (type == L"target") {
        ring(11, 13, 9);
        ring(11, 13, 5);
        dot(11, 13, 1.5);
        line(11, 13, 21, 3);
        path({{17, 7}, {17, 4}, {20, 1}, {20, 4}, {23, 4}, {20, 7}}, true, true);
    } else if (type == L"spark") {
        auto star = [&](float x, float y, float r) {
            GraphicsPath p;
            p.AddBezier(x, y - r, x + r * .18f, y - r * .23f, x + r * .23f, y - r * .18f, x + r, y);
            p.AddBezier(x + r, y, x + r * .23f, y + r * .18f, x + r * .18f, y + r * .23f, x, y + r);
            p.AddBezier(x, y + r, x - r * .18f, y + r * .23f, x - r * .23f, y + r * .18f, x - r, y);
            p.AddBezier(x - r, y, x - r * .23f, y - r * .18f, x - r * .18f, y - r * .23f, x, y - r);
            g.FillPath(&b, &p);
        };
        star(10.f, 13.f, 10.f);
        star(18.3f, 5.f, 4.5f);
        star(19.4f, 18.4f, 3.1f);
    } else if (type == L"globe") {
        ring(12, 12, 9.4f);
        g.DrawEllipse(&pen, 8.f, 2.6f, 8.f, 18.8f);
        line(3, 12, 21, 12);
    } else if (type == L"layers") {
        path({{2, 7}, {12, 2}, {22, 7}, {12, 12}}, true);
        for (float y : {12.f, 17.f})
            path({{2, y}, {12, y + 5}, {22, y}});
    } else if (type == L"flag") {
        line(5, 3, 5, 22);
        path({{5, 4}, {13, 3}, {14, 5}, {21, 4}, {21, 14}, {14, 15}, {13, 13}, {5, 14}}, true);
    } else if (type == L"code") {
        path({{7, 6}, {1, 12}, {7, 18}});
        path({{17, 6}, {23, 12}, {17, 18}});
        line(14, 3, 10, 21);
    } else if (type == L"note") {
        rect(4, 2, 16, 20, 3);
        line(8, 8, 16, 8);
        line(8, 12, 16, 12);
        line(8, 16, 13, 16);
    } else if (type == L"slide") {
        rect(2, 4, 20, 14, 2);
        line(12, 18, 12, 21);
        line(8, 21, 16, 21);
        path({{6, 13}, {10, 9}, {13, 12}, {18, 8}});
    } else if (type == L"chart") {
        line(4, 20, 4, 12);
        line(10, 20, 10, 5);
        line(16, 20, 16, 10);
        line(22, 20, 22, 3);
    } else if (type == L"flask") {
        line(8, 3, 16, 3);
        path({{10, 4}, {10, 9}, {4, 19}, {5, 21}, {19, 21}, {20, 19}, {14, 9}, {14, 4}});
        line(8, 14, 16, 14);
    } else if (type == L"play") {
        rect(2, 4, 20, 16, 4);
        path({{10, 8}, {16, 12}, {10, 16}}, true, true);
    } else if (type == L"picture") {
        rect(2, 3, 20, 18, 3);
        ring(8, 9, 2);
        path({{4, 19}, {10, 13}, {13, 16}, {17, 11}, {22, 16}});
    } else if (type == L"book") {
        rect(4, 2, 16, 20, 2);
        line(8, 2, 8, 22);
        line(11, 8, 16, 8);
    } else if (type == L"chat") {
        path({{3, 6}, {5, 4}, {19, 4}, {21, 6}, {21, 16}, {19, 18}, {11, 18}, {6, 22}, {6, 18}, {3, 16}},
             true);
        line(7, 9, 17, 9);
        line(7, 13, 13, 13);
    } else if (type == L"moon") {
        GraphicsPath p;
        p.AddBezier(10, 3, -1, 6, 2, 22, 13, 21);
        p.AddBezier(13, 21, 17, 21, 20, 18, 21, 15);
        p.AddBezier(21, 15, 12, 17, 7, 10, 10, 3);
        g.DrawPath(&pen, &p);
    } else if (type == L"sun") {
        ring(12, 12, 5);
        for (int i = 0; i < 8; ++i) {
            line(12, 2, 12, 4);
            g.TranslateTransform(12, 12);
            g.RotateTransform(45);
            g.TranslateTransform(-12, -12);
        }
    } else if (type == L"pen") {
        path({{4, 16}, {16, 4}, {20, 8}, {8, 20}, {3, 21}}, true);
        line(13, 7, 17, 11);
    } else if (type == L"archive") {
        rect(3, 4, 18, 5, 1);
        rect(5, 9, 14, 11, 1);
        line(10, 13, 14, 13);
    } else {
        path({{12, 2}, {21, 7}, {21, 17}, {12, 22}, {3, 17}, {3, 7}}, true);
        path({{3, 7}, {12, 12}, {21, 7}});
        line(12, 12, 12, 22);
    }
    g.Restore(state);
}
inline void logo(Graphics &g, float x, float y, float w) {
    auto state = g.Save();
    g.TranslateTransform(x, y);
    g.ScaleTransform(w / 64, w / 64);
    GraphicsPath p;
    rounded(p, 0, 0, 64, 64, 16);
    LinearGradientBrush b(PointF(-1, -1), PointF(65, 65), rgb(0x57c6ff), rgb(0x3048e6));
    Color cc[] = {rgb(0x55c3ff), rgb(0x146dff), rgb(0x4035d5)};
    float pos[] = {0, .54, 1};
    b.SetInterpolationColors(cc, pos, 3);
    g.FillPath(&b, &p);
    for (int i = 2; i >= 0; i--) {
        float h = 23 + i * 9.0f;
        PointF poly[] = {{11, h}, {32, h - 11}, {53, h}, {32, h + 11}};
        SolidBrush f(rgb(i == 0 ? 0xffffff : i == 1 ? 0xade2ff : 0x78c0ff));
        Pen k(i == 0 ? rgb(0xffffff) : rgb(0x1a6cf5), i == 0 ? 1.f : 2.2f);
        stroke(k);
        g.FillPolygon(&f, poly, 4);
        g.DrawPolygon(&k, poly, 4);
    }
    g.Restore(state);
}
