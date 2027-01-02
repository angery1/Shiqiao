#include "actions.h"
#include <uxtheme.h>
constexpr wchar_t cls[] = L"Shiqiao.Main.v1";
View v;
static int enumFont(const LOGFONTW *, const TEXTMETRICW *, DWORD, LPARAM n) {
    *(bool *)n = true;
    return 0;
}
static LRESULT CALLBACK searchProc(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if ((msg == WM_PAINT || msg == WM_PRINTCLIENT) && !GetWindowTextLengthW(h) && GetFocus() != h) {
        PAINTSTRUCT ps{};
        HDC dc = msg == WM_PAINT ? BeginPaint(h, &ps) : (HDC)w;
        RECT r;
        GetClientRect(h, &r);
        FillRect(dc, &r, v.searchBrush);
        auto old = SelectObject(dc, v.fonts.get(v.p(14)));
        SetTextColor(dc, cr(v.t.quiet));
        SetBkMode(dc, TRANSPARENT);
        DrawTextW(dc, L"搜索技能或用途", -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        SelectObject(dc, old);
        if (msg == WM_PAINT)
            EndPaint(h, &ps);
        return 0;
    }
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS)
        InvalidateRect(h, nullptr, TRUE);
    return DefSubclassProc(h, msg, w, l);
}
static void setup(HWND h) {
    v.win = h;
    HDC dc = GetDC(h);
    LOGFONTW font = {};
    font.lfCharSet = DEFAULT_CHARSET;
    wcscpy(font.lfFaceName, L"MiSans");
    bool installed = false;
    EnumFontFamiliesExW(dc, &font, enumFont, (LPARAM)&installed, 0);
    ReleaseDC(h, dc);
    if (installed)
        v.fonts.face = L"MiSans";
    int corner = 2;
    DwmSetWindowAttribute(h, 33, &corner, sizeof(corner));
    MARGINS m = {0, 0, 1, 0};
    DwmExtendFrameIntoClientArea(h, &m);
    auto editor = [&](DWORD flags) -> HWND {
        return CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_TABSTOP | flags, 0, 0, 0, 0, h, nullptr,
                               GetModuleHandleW(nullptr), nullptr);
    };
    v.edit = editor(WS_VISIBLE | ES_AUTOHSCROLL);
    v.note = editor(ES_AUTOHSCROLL);
    v.raw = editor(WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_NOHIDESEL);
    SendMessageW(v.edit, EM_SETLIMITTEXT, 180, 0);
    SetWindowSubclass(v.edit, searchProc, 1, 0);
    SendMessageW(v.raw, EM_SETLIMITTEXT, 600000, 0);
    for (auto e : {v.edit, v.raw, v.note})
        SendMessageW(e, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
    v.tips = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                             CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, h, nullptr,
                             GetModuleHandleW(nullptr), nullptr);
    v.setTheme();
    v.arrange();
    if (!SkillUpdates::recover(parent(v.cfg.file) + L"\\skill-data"))
        v.flash(L"有一次更新未完成，请检查备份目录");
    v.refresh(true);
    if (v.cfg.skillCheck)
        SetTimer(h, 2, 1500, nullptr);
}
static LRESULT CALLBACK wnd(HWND h, UINT msg, WPARAM w, LPARAM l) {
    auto mx = v.dip(GET_X_LPARAM(l)), my = v.dip(GET_Y_LPARAM(l));
    switch (msg) {
    case WM_NCCALCSIZE:
        if (w) {
            if (IsZoomed(h)) {
                MONITORINFO mi{};
                mi.cbSize = sizeof(mi);
                GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi);
                ((NCCALCSIZE_PARAMS *)l)->rgrc[0] = mi.rcWork;
            }
            return 0;
        }
        return 0;
    case WM_CREATE:
        setup(h);
        return 0;
    case WM_GETMINMAXINFO: {
        auto m = (MINMAXINFO *)l;
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi);
        LONG xx = mi.rcWork.right - mi.rcWork.left, yy = mi.rcWork.bottom - mi.rcWork.top;
        m->ptMinTrackSize = {std::min<LONG>(v.p(830), xx), std::min<LONG>(v.p(512), yy)};
        m->ptMaxPosition = {mi.rcWork.left - mi.rcMonitor.left, mi.rcWork.top - mi.rcMonitor.top};
        m->ptMaxSize = {xx, yy};
        return 0;
    }
    case WM_NCHITTEST: {
        POINT pt = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ScreenToClient(h, &pt);
        int x = v.dip(pt.x), y = v.dip(pt.y);
        if (v.modal)
            return HTCLIENT;
        if (!IsZoomed(h)) {
            bool r = x >= v.W - 5, b = y >= v.H - 5;
            if (y < 5)
                return x < 8 ? HTTOPLEFT : r ? HTTOPRIGHT : HTTOP;
            if (b)
                return x < 8 ? HTBOTTOMLEFT : r ? HTBOTTOMRIGHT : HTBOTTOM;
            if (x < 5)
                return HTLEFT;
            if (r)
                return HTRIGHT;
        }
        if (v.checks.open && x >= v.L && y < 46)
            return v.hit(x, y) ? HTCLIENT : HTCAPTION;
        if (x >= v.D && y < 43 && v.hit(x, y) == CHINESE)
            return HTCLIENT;
        if ((x < v.L && y < 65) || (x >= v.D && y < 43 && x < v.W - 124) || (x >= v.L && x < v.D && y < 14))
            return HTCAPTION;
        return HTCLIENT;
    }
    case WM_DPICHANGED: {
        Canvas::clearSprites();
        v.zoom = HIWORD(w) / 96.f;
        RECT r = *(RECT *)l;
        SetWindowPos(h, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top,
                     SWP_NOACTIVATE | SWP_NOZORDER);
        v.arrange();
        v.keepVisible();
        return 0;
    }
    case WM_SIZE:
        if (w != SIZE_MINIMIZED && v.edit) {
            v.arrange();
            v.sideY = v.infoY = 0;
            v.keepVisible();
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)w;
        bool find = (HWND)l == v.edit;
        SetTextColor(dc, cr(v.t.ink));
        SetBkColor(dc, cr(find ? v.t.bg : v.t.canvas));
        return (LRESULT)(find ? v.searchBrush : v.paperBrush);
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        if (v.edit)
            v.paint(dc, ps.rcPaint);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_COMMAND:
        if ((HWND)l == v.edit) {
            if (HIWORD(w) == EN_CHANGE) {
                if (v.inRaw)
                    v.toggleRaw();
                v.q = contentOf(v.edit);
                v.arrange();
                v.rebuild();
            } else if (HIWORD(w) == EN_KILLFOCUS || HIWORD(w) == EN_SETFOCUS)
                v.redraw();
        }
        return 0;
    case WM_MOUSEWHEEL: {
        POINT pt{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ScreenToClient(h, &pt);
        if (pt.x >= v.p(v.D) && v.inRaw) {
            SendMessageW(v.raw, EM_LINESCROLL, 0, -(GET_WHEEL_DELTA_WPARAM(w) * 4 / 120));
            return 0;
        }
        v.wheel(v.dip(pt.x), GET_WHEEL_DELTA_WPARAM(w));
        return 0;
    }
    case WM_LBUTTONDOWN: {
        v.pressed = v.hit(mx, my);
        if (!v.modal)
            SetFocus(h);
        SetCapture(h);
        if (v.pressed == SCROLLLIST || v.pressed == SCROLLSIDE || v.pressed == SCROLLDETAIL || v.pressed == CHECKSCROLL) {
            v.drag = v.pressed;
            v.startDrag = my;
            v.dragValue = v.drag == CHECKSCROLL ? v.checks.scroll : v.drag == SCROLLLIST ? v.offset : v.drag == SCROLLSIDE ? v.sideY : v.infoY;
        }
        v.redraw();
        return 0;
    }
    case WM_LBUTTONUP: {
        int item = v.hit(mx, my), pressed = v.pressed;
        v.pressed = v.drag = 0;
        ReleaseCapture();
        if (pressed == item)
            v.command(item);
        v.redraw();
        return 0;
    }
    case WM_CAPTURECHANGED:
        v.pressed = v.drag = 0;
        return 0;
    case WM_RBUTTONUP: {
        if (v.modal || v.checks.open)
            return 0;
        int id = v.hit(mx, my);
        if (id < ROW)
            return 0;
        if (v.inRaw)
            v.toggleRaw();
        v.setIndex(id - ROW, false);
        if (!v.sel())
            return 0;
        int n = pick(h, {v.sel()->starred(v.cfg) ? L"取消收藏" : L"加入收藏", L"更改分类…", L"个人备注…", L"",
                         L"复制指令或名称", L"复制文件路径", L"查看原文", L"打开目录",
                         v.sel()->cached() ? L"" : L"检查这项技能的更新…"});
        const int ids[] = {FAV, CATEG, EDITNOTE, 0, COPYCMD, COPYLOC, RAW, LOCATION, CHECKFROMROW};
        if (n >= 0 && n < 9)
            v.command(ids[n]);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!v.tracking) {
            TRACKMOUSEEVENT ev{sizeof(ev), TME_LEAVE, h, 0};
            TrackMouseEvent(&ev);
            v.tracking = true;
        }
        if (v.drag) {
            v.scrollTo(my);
            return 0;
        }
        int id = v.hit(mx, my);
        v.setHover(id);
        SetCursor(LoadCursorW(nullptr, id ? IDC_HAND : IDC_ARROW));
        return 0;
    }
    case WM_MOUSELEAVE:
        v.tracking = false;
        v.setHover(NONE);
        return 0;
    case WM_TIMER:
        if (w == 2) {
            KillTimer(h, 2);
            v.kickoff();
        }
        if (w == 1) {
            KillTimer(h, 1);
            v.tip.clear();
            v.redraw();
        }
        return 0;
    case SkillUpdates::appliedMessage:
        v.gotInstall();
        return 0;
    case SkillUpdates::message:
        v.gotChecks();
        return 0;
    case Updates::message:
        if (auto result = Updates::completed.exchange(nullptr))
            v.gotUpdate(result);
        return 0;
    case WM_CLOSE:
        if (v.checks.deployment) {
            v.closing = true;
            v.checks.deployment->cancel = true;
            ShowWindow(h, SW_HIDE);
            return 0;
        }
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        v.checks.discard();
        Canvas::clearSprites();
        DeleteObject(v.paperBrush);
        DeleteObject(v.searchBrush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int show) {
    HWND prev = FindWindowW(cls, nullptr);
    if (prev) {
        if (IsIconic(prev))
            ShowWindow(prev, SW_RESTORE);
        SetForegroundWindow(prev);
        PostMessageW(prev, WM_KEYDOWN, VK_F5, 0);
        return 0;
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    ULONG_PTR gdip{};
    GdiplusStartupInput si;
    GdiplusStartup(&gdip, &si, nullptr);
    InitCommonControls();
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = inst;
    wc.lpfnWndProc = wnd;
    wc.lpszClassName = cls;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(101));
    wc.hIconSm = (HICON)LoadImageW(inst, MAKEINTRESOURCEW(101), IMAGE_ICON, 20, 20, LR_DEFAULTCOLOR);
    RegisterClassExW(&wc);
    v.cfg.load();
    UINT(WINAPI * dpi)() = nullptr;
    auto proc = GetProcAddress(GetModuleHandleW(L"user32"), "GetDpiForSystem");
    static_assert(sizeof(dpi) == sizeof(proc), "Unexpected function pointer size");
    memcpy(&dpi, &proc, sizeof(dpi));
    v.zoom = dpi ? dpi() / 96.f : 1.f;
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int aw = work.right - work.left, ah = work.bottom - work.top;
    int w = std::min(v.p(1030), std::max(v.p(830), aw - 36)),
        height = std::min(v.p(676), std::max(v.p(512), ah - 32));
    HWND h = CreateWindowExW(WS_EX_APPWINDOW, cls, L"拾巧 · 本机技能库",
                             WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, work.left + (aw - w) / 2,
                             work.top + (ah - height) / 2, w, height, nullptr, nullptr, inst, nullptr);
    if (!h)
        return 1;
    SetWindowPos(h, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    ShowWindow(h, show);
    UpdateWindow(h);
    if (v.cfg.autoUpdate)
        v.checkForUpdates(false);
    MSG m{};
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN) {
            bool ctrl = GetKeyState(VK_CONTROL) < 0;
            int k = (int)m.wParam;
            bool global =
                (k == VK_ESCAPE || k == VK_F5 || k == VK_F2 || (ctrl && (k == 'K' || k == 'F' || k == 'D' || k == 'U')));
            if (v.modal) {
                if (k == VK_ESCAPE || k == VK_RETURN) {
                    v.key(k, ctrl);
                    continue;
                }
            } else if (global || m.hwnd == h ||
                       (m.hwnd == v.edit &&
                        (k == VK_RETURN || k == VK_UP || k == VK_DOWN || k == VK_PRIOR || k == VK_NEXT))) {
                if (!v.checks.open && m.hwnd == h && !ctrl && (k == VK_OEM_2 || (k >= L'0' && k <= L'Z'))) {
                    SetFocus(v.edit);
                    if (k != VK_OEM_2) {
                        m.hwnd = v.edit;
                        TranslateMessage(&m);
                        DispatchMessageW(&m);
                    }
                    continue;
                }
                v.key(k, ctrl);
                continue;
            }
        }
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    GdiplusShutdown(gdip);
    CoUninitialize();
    return 0;
}
