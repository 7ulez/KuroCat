// Fork: Sprechblase ueber der Katze fuer Meldungen von Claude Code.
// Eigenes Fenster ohne Fokus; folgt der Katze, verschwindet nach 8 s oder per Klick.
#pragma once
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

namespace claude_bubble {

inline HWND g_bubble = nullptr, g_cat = nullptr;
inline ULONGLONG g_until = 0;
inline bool g_quiet = false; // stille Zwischenmeldung
inline const wchar_t* g_title = L"";
inline const wchar_t* g_body = L"";

inline float dpiScale(HWND hwnd) {
    using Fn = UINT(WINAPI*)(HWND);
    static Fn fn = reinterpret_cast<Fn>(GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"));
    return fn ? fn(hwnd) / 96.0f : 1.0f;
}

inline void paint() {
    using namespace Gdiplus;
    RECT cat = {};
    GetWindowRect(g_cat, &cat);
    const float s = dpiScale(g_cat);
    const int w = (int)(270 * s), h = (int)(110 * s);

    MONITORINFO mi = { sizeof(mi) };
    GetMonitorInfoW(MonitorFromWindow(g_cat, MONITOR_DEFAULTTONEAREST), &mi);
    int x = (cat.left + cat.right - w) / 2;
    int y = cat.top + (cat.bottom - cat.top) / 8 - h; // ragt etwas in den leeren Rand der Katze
    const bool below = y < mi.rcWork.top;            // kein Platz oben: unter die Katze
    if (below) y = cat.bottom;
    const int tip = (cat.left + cat.right) / 2;
    if (x + w > mi.rcWork.right) x = mi.rcWork.right - w;
    if (x < mi.rcWork.left) x = mi.rcWork.left;

    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
    HBITMAP dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (dib) {
        HGDIOBJ old = SelectObject(mem, dib);
        {
            Bitmap surface(w, h, w * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(bits));
            Graphics g(&surface);
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
            g.ScaleTransform(s, s);

            const float top = below ? 14.0f : 2.0f, bottom = top + 92.0f, r = 18.0f;
            float t = (tip - x) / s;
            t = t < 34 ? 34 : (t > 236 ? 236 : t);
            GraphicsPath path;
            path.AddArc(2.0f, top, r * 2, r * 2, 180, 90);
            if (below) { path.AddLine(t - 11, top, t, top - 12); path.AddLine(t, top - 12, t + 11, top); }
            path.AddArc(268.0f - r * 2, top, r * 2, r * 2, 270, 90);
            path.AddArc(268.0f - r * 2, bottom - r * 2, r * 2, r * 2, 0, 90);
            if (!below) { path.AddLine(t + 11, bottom, t, bottom + 12); path.AddLine(t, bottom + 12, t - 11, bottom); }
            path.AddArc(2.0f, bottom - r * 2, r * 2, r * 2, 90, 90);
            path.CloseFigure();
            SolidBrush white(Color(250, 255, 255, 255)), ink(Color(255, 30, 30, 36));
            Pen rim(Color(255, 30, 30, 36), 2.0f);
            g.FillPath(&white, &path);
            g.DrawPath(&rim, &path);

            Font bold(L"Segoe UI", 15, FontStyleBold, UnitPixel), plain(L"Segoe UI", 13, FontStyleRegular, UnitPixel);
            StringFormat center;
            center.SetAlignment(StringAlignmentCenter);
            g.DrawString(g_title, -1, &bold, RectF(10, top + 9, 250, 22), &center, &ink);
            center.SetTrimming(StringTrimmingEllipsisWord);
            center.SetFormatFlags(StringFormatFlagsLineLimit);
            g.DrawString(g_body, -1, &plain, RectF(14, top + 32, 242, 54), &center, &ink);
        }
        POINT dst = { x, y }, src = { 0, 0 };
        SIZE size = { w, h };
        BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        UpdateLayeredWindow(g_bubble, screen, &dst, &size, mem, &src, 0, &blend, ULW_ALPHA);
        SelectObject(mem, old);
        DeleteObject(dib);
    }
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

// Fenster der Claude-Desktop-App (Claude.exe) suchen und nach vorne holen.
inline BOOL CALLBACK findClaude(HWND hwnd, LPARAM out) {
    if (!IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER) || GetWindowTextLengthW(hwnd) == 0) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return TRUE;
    wchar_t path[1024] = {};
    DWORD size = 1024;
    const BOOL ok = QueryFullProcessImageNameW(process, 0, path, &size);
    CloseHandle(process);
    const wchar_t* name = ok ? wcsrchr(path, L'\\') : nullptr;
    if (!name || _wcsicmp(name + 1, L"claude.exe") != 0) return TRUE;
    *reinterpret_cast<HWND*>(out) = hwnd;
    return FALSE;
}

inline void focusClaude() {
    HWND target = nullptr;
    EnumWindows(findClaude, reinterpret_cast<LPARAM>(&target));
    if (!target) return;
    if (IsIconic(target)) ShowWindow(target, SW_RESTORE);
    SetForegroundWindow(target);
}

inline LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_TIMER) {
        if (GetTickCount64() >= g_until || !IsWindow(g_cat) || !IsWindowVisible(g_cat)) DestroyWindow(hwnd);
        else paint();
        return 0;
    }
    if (msg == WM_LBUTTONUP) { focusClaude(); DestroyWindow(hwnd); return 0; }
    if (msg == WM_RBUTTONUP) { DestroyWindow(hwnd); return 0; }
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_DESTROY) g_bubble = nullptr;
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// false, wenn die Katze nicht sichtbar ist (dann nimmt der Aufrufer das Tray-Symbol).
inline bool show(HWND cat, const wchar_t* title, const wchar_t* body, bool quiet = false) {
    if (!cat || !IsWindowVisible(cat)) return false;
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_HAND);
        wc.lpszClassName = L"KuroCatClaudeBubble";
        registered = RegisterClassW(&wc) != 0;
    }
    g_cat = cat;
    g_title = title;
    g_body = body;
    g_until = GetTickCount64() + (quiet ? 5000 : 8000);
    g_quiet = quiet;
    if (!g_bubble)
        g_bubble = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                   L"KuroCatClaudeBubble", L"KuroCatBubble", WS_POPUP, 0, 0, 1, 1,
                                   nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!g_bubble) return false;
    paint();
    ShowWindow(g_bubble, SW_SHOWNOACTIVATE);
    SetTimer(g_bubble, 1, 50, nullptr);
    if (!quiet) MessageBeep(MB_ICONASTERISK);
    return true;
}

} // namespace claude_bubble
