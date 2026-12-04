// Fork: Popcorntuete, solange ein Film laeuft. Eigenes klickdurchlaessiges Fenster ueber der Katze.
#pragma once
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#include <cwchar>
#include <cwctype>
#include <string>

namespace popcorn {

// Ein Happen dauert 3 s: oben schauen, Schnauze in die Tuete, wuehlen, auftauchen, kauen.
inline float g_drop = 0.0f;             // Tuete tiefer (Claude-Krabbe)
inline unsigned long g_pawColor = 0xFF1C1C20;
inline bool g_asleep = false;          // dann steht die Tuete weggestellt neben der Figur
inline bool g_mouseBusy = false; // dann ist die linke Pfote an der Maus statt an der Tuete
constexpr float DipDepth = 34.0f; // so weit senkt sich der Kopf (Katzen-Koordinaten)
inline double seconds() { return GetTickCount64() / 1000.0; }
inline float phase(double t) { return static_cast<float>(std::fmod(t, 3.0) / 3.0); }

// 0 = Kopf oben, 1 = Schnauze im Popcorn
inline float dip(double t) {
    if (g_asleep) return 0.0f;
    const float p = phase(t);
    auto ease = [](float v) { v = v < 0 ? 0 : (v > 1 ? 1 : v); return v * v * (3 - 2 * v); };
    if (p < 0.34f) return ease((p - 0.14f) / 0.20f);
    if (p < 0.50f) return 1.0f;
    return 1.0f - ease((p - 0.50f) / 0.16f);
}

// Zeichnet in Katzen-Koordinaten (360 x 320). mouth = Maul inklusive Abtauchen.
inline void draw(Gdiplus::Graphics& g, double t, Gdiplus::PointF mouth) {
    using namespace Gdiplus;
    SolidBrush white(Color(255, 252, 250, 242)), red(Color(255, 214, 52, 56)), corn(Color(255, 255, 226, 130)),
               light(Color(255, 255, 244, 200)), fur(Color(static_cast<ARGB>(g_pawColor))), tongue(Color(255, 214, 112, 132));
    Pen ink(Color(255, 45, 35, 35), 1.6f), crust(Color(255, 196, 150, 60), 1.0f),
        edge(Color(255, 150, 165, 170), 1.3f), lips(Color(255, 190, 190, 200), 1.3f);

    auto kernel = [&](float x, float y, float r) {
        const float d[4][2] = { { -0.5f, 0.1f }, { 0.45f, 0.15f }, { 0.0f, -0.45f }, { 0.05f, 0.3f } };
        for (int i = 0; i < 4; ++i) {
            RectF blob(x + d[i][0] * r - r * 0.6f, y + d[i][1] * r - r * 0.6f, r * 1.2f, r * 1.2f);
            g.FillEllipse(i == 2 ? &light : &corn, blob);
            g.DrawEllipse(&crust, blob);
        }
    };
    const float p = phase(t);
    const bool rummaging = !g_asleep && p >= 0.34f && p < 0.50f;
    const bool chewing = !g_asleep && (p >= 0.60f || p < 0.10f);

    // Maeulchen beim Kauen (liegt oberhalb der Tuete)
    if (chewing) {
        const float jaw = std::fabs(std::sin(static_cast<float>(t) * 9.0f));
        if (jaw > 0.35f) g.FillEllipse(&tongue, RectF(mouth.X - 3.5f, mouth.Y + 3.0f, 7.0f, 4.0f * jaw));
        g.DrawArc(&lips, RectF(mouth.X - 8.0f, mouth.Y - 3.5f, 8.0f, 7.0f), 20.0f, 140.0f);
        g.DrawArc(&lips, RectF(mouth.X, mouth.Y - 3.5f, 8.0f, 7.0f), 20.0f, 140.0f);
    }

    // Popcornberg und Tuete vor der Katze: die Schnauze verschwindet dahinter
    const GraphicsState placed = g.Save();
    if (g_asleep) g.TranslateTransform(78.0f, 2.0f); // rechts daneben abgestellt
    const float shake = rummaging ? std::sin(static_cast<float>(t) * 38.0f) * 1.6f : 0.0f;
    const float heap[11][2] = { { 163, 180 }, { 175, 174 }, { 187, 172 }, { 199, 175 }, { 207, 181 }, { 169, 185 },
                                { 181, 182 }, { 193, 183 }, { 202, 187 }, { 175, 190 }, { 190, 190 } };
    for (int i = 0; i < 11; ++i) kernel(heap[i][0] + (i % 2 ? shake : -shake), heap[i][1], 9.0f);
    PointF bag[4] = { PointF(154, 187), PointF(214, 187), PointF(205, 240), PointF(163, 240) };
    g.FillPolygon(&white, bag, 4);
    for (int i = 0; i < 3; ++i) {
        const float top = 154 + 10.0f * (2 * i) + 5, bottom = 163 + 7.0f * (2 * i) + 3.5f;
        PointF stripe[4] = { PointF(top, 187), PointF(top + 10, 187), PointF(bottom + 7, 240), PointF(bottom, 240) };
        g.FillPolygon(&red, stripe, 4);
    }
    g.DrawPolygon(&ink, bag, 4);
    for (float x : { 145.0f, 201.0f }) { // beide Pfoten halten die Tuete
        if (g_asleep || (g_mouseBusy && x < 180.0f)) continue;
        const RectF paw(x, 207, 22, 17);
        g.FillEllipse(&fur, paw);
        g.DrawEllipse(&edge, paw);
    }

    // Beim Wuehlen huepfen ein paar Koerner heraus
    if (rummaging) {
        const float q = (p - 0.34f) / 0.16f, hop = std::sin(q * 3.14159f);
        kernel(162 - 22 * q, 176 - 18 * hop + 14 * q * q, 4.5f);
        kernel(207 + 20 * q, 177 - 24 * hop + 18 * q * q, 4.0f);
    }
    // Auftauchen mit einem Puffmais im Maul, der dann verschwindet
    if (!g_asleep && p >= 0.50f && p < 0.72f) kernel(mouth.X, mouth.Y + 3, 6.5f);
    g.Restore(placed);
}
inline bool contains(const std::wstring& text, const wchar_t* const* words, int count) {
    for (int i = 0; i < count; ++i)
        if (text.find(words[i]) != std::wstring::npos) return true;
    return false;
}

// Film = Videoplayer oder Streamingdienst im Vordergrund; YouTube und Mediatheken nur im Vollbild.
inline bool watching() {
    HWND front = GetForegroundWindow();
    if (!front) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(front, &pid);
    std::wstring exe, title;
    if (HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
        wchar_t path[1024] = {};
        DWORD size = 1024;
        if (QueryFullProcessImageNameW(process, 0, path, &size)) {
            const wchar_t* slash = wcsrchr(path, L'\\');
            exe = slash ? slash + 1 : path;
        }
        CloseHandle(process);
    }
    wchar_t caption[512] = {};
    GetWindowTextW(front, caption, 512);
    title = caption;
    for (auto& c : exe) c = static_cast<wchar_t>(std::towlower(c));
    for (auto& c : title) c = static_cast<wchar_t>(std::towlower(c));

    static const wchar_t* players[] = { L"vlc.exe", L"mpv.exe", L"mpc-hc", L"mpc-be", L"potplayer", L"microsoft.media.player.exe", L"video.ui.exe", L"jellyfin" };
    static const wchar_t* services[] = { L"netflix", L"disney+", L"prime video", L"paramount+", L"apple tv", L"crunchyroll", L"jellyfin" };
    static const wchar_t* fullscreenOnly[] = { L"youtube", L"mediathek", L"joyn", L"plex", L"twitch", L"rtl+", L"wow" };
    if (contains(exe, players, 8) || contains(title, services, 7)) return true;

    RECT r = {};
    MONITORINFO mi = { sizeof(mi) };
    GetWindowRect(front, &r);
    GetMonitorInfoW(MonitorFromWindow(front, MONITOR_DEFAULTTONEAREST), &mi);
    const bool full = r.left <= mi.rcMonitor.left && r.top <= mi.rcMonitor.top &&
                      r.right >= mi.rcMonitor.right && r.bottom >= mi.rcMonitor.bottom;
    return full && contains(title, fullscreenOnly, 7);
}

inline HWND g_window = nullptr, g_cat = nullptr;
inline Gdiplus::PointF (*g_mouth)() = nullptr; // aktuelle Position des Mauls

inline void paint() {
    using namespace Gdiplus;
    RECT cat = {};
    GetWindowRect(g_cat, &cat);
    const int w = cat.right - cat.left, h = cat.bottom - cat.top;
    if (w <= 0 || h <= 0) return;
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr), mem = CreateCompatibleDC(screen);
    if (HBITMAP dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0)) {
        HGDIOBJ old = SelectObject(mem, dib);
        {
            Bitmap surface(w, h, w * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(bits));
            Graphics g(&surface);
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            g.ScaleTransform(w / 360.0f, h / 320.0f);
            const double t = seconds();
            PointF mouth = g_mouth ? g_mouth() : PointF(180, 140);
            mouth.Y += dip(t) * DipDepth * (g_drop > 0 ? 0.6f : 1.0f) - g_drop;
            g.TranslateTransform(0.0f, g_drop);
            draw(g, t, mouth);
        }
        POINT dst = { cat.left, cat.top }, src = { 0, 0 };
        SIZE size = { w, h };
        BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        UpdateLayeredWindow(g_window, screen, &dst, &size, mem, &src, 0, &blend, ULW_ALPHA);
        SetWindowPos(g_window, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        SelectObject(mem, old);
        DeleteObject(dib);
    }
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

inline LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_TIMER) {
        if (IsWindow(g_cat) && IsWindowVisible(g_cat)) paint();
        else DestroyWindow(hwnd);
        return 0;
    }
    if (msg == WM_DESTROY) g_window = nullptr;
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// Einmal pro Sekunde aufrufen.
inline void update(HWND cat) {
    // Zum Ausprobieren: Datei popcorn.txt in %APPDATA%\KuroCat zeigt 15 s lang Popcorn.
    static ULONGLONG testUntil = 0;
    wchar_t flag[MAX_PATH] = {};
    if (ExpandEnvironmentStringsW(L"%APPDATA%\\KuroCat\\popcorn.txt", flag, MAX_PATH) && DeleteFileW(flag))
        testUntil = GetTickCount64() + 15000;

    const bool wanted = cat && IsWindowVisible(cat) && (GetTickCount64() < testUntil || watching());
    // Klick auf Katze oder Desktop soll die Tuete nicht flackern lassen: erst nach 5 s wegraeumen.
    static ULONGLONG keepUntil = 0;
    if (wanted) keepUntil = GetTickCount64() + 5000;
    const bool show = cat && GetTickCount64() < keepUntil;

    if (!show) {
        if (g_window) DestroyWindow(g_window);
        return;
    }
    g_cat = cat;
    if (g_window) return;
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"KuroCatPopcorn";
        registered = RegisterClassW(&wc) != 0;
    }
    g_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                               L"KuroCatPopcorn", L"KuroCatPopcorn", WS_POPUP, 0, 0, 1, 1,
                               nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!g_window) return;
    paint();
    ShowWindow(g_window, SW_SHOWNOACTIVATE);
    SetTimer(g_window, 1, 33, nullptr);
}

} // namespace popcorn
