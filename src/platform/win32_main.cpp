// WHAT REMAINS - Windows platform layer.
// Win32 window + DIB blitting + WASAPI ambience. No frameworks, no assets.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <atomic>

#include "../game/main_loop.h"

#include <mmdeviceapi.h>
#include <audioclient.h>

static const GUID CLSID_MMDeviceEnumerator_ = {
    0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
static const GUID IID_IMMDeviceEnumerator_ = {
    0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
static const GUID IID_IAudioClient_ = {
    0x1CB9AD4C, 0xDBFA, 0x4C32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}};
static const GUID IID_IAudioRenderClient_ = {
    0xF294ACFC, 0x3146, 0x4483, {0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2}};

using namespace wr;

static const int VW = 1280, VH = 720;

// ------------------------------------------------------------------ ambience
// A slow, low drone plus filtered noise for rain. Everything is synthesised, so the
// game ships with no audio files, and the rain can swell when you step into the garden.
namespace ambience {

struct State {
    std::atomic<int> lock{0};
    float ph1 = 0.f, ph2 = 0.f, ph3 = 0.f;
    float rainLp = 0.f, roomLp = 0.f;
    float rainAmt = 0.0f, rainTarget = 0.0f;
    float warmAmt = 0.0f, warmTarget = 0.0f;
    uint32_t noise = 22222u;
    float master = 0.7f;
    bool on = true;
};

static State S;

inline void lock() {
    int e = 0;
    while (!S.lock.compare_exchange_weak(e, 1)) e = 0;
}
inline void unlock() { S.lock.store(0); }

inline void setRain(float v) { S.rainTarget = v < 0 ? 0 : (v > 1 ? 1 : v); }
inline void setWarm(float v) { S.warmTarget = v < 0 ? 0 : (v > 1 ? 1 : v); }
inline void setMaster(float v) { S.master = v; }
inline void toggle() { S.on = !S.on; }
inline bool enabled() { return S.on; }

inline void mix(float* out, int frames) {
    lock();
    for (int i = 0; i < frames; ++i) {
        // smooth the ambience parameters so nothing snaps
        S.rainAmt += (S.rainTarget - S.rainAmt) * 0.00006f;
        S.warmAmt += (S.warmTarget - S.warmAmt) * 0.00004f;

        // ---- low drone: three detuned sines, very slow beating
        S.ph1 += 6.283185f * 43.65f / 44100.f;   // F1
        S.ph2 += 6.283185f * 43.9f / 44100.f;
        S.ph3 += 6.283185f * 65.4f / 44100.f;    // C2
        if (S.ph1 > 6.283185f) S.ph1 -= 6.283185f;
        if (S.ph2 > 6.283185f) S.ph2 -= 6.283185f;
        if (S.ph3 > 6.283185f) S.ph3 -= 6.283185f;
        float drone = std::sin(S.ph1) * 0.30f + std::sin(S.ph2) * 0.22f + std::sin(S.ph3) * 0.10f;
        // a slow amplitude breath
        float breath = 0.75f + 0.25f * std::sin(S.ph3 * 0.02f);

        // ---- rain: white noise through a low-pass, gently modulated
        S.noise ^= S.noise << 13; S.noise ^= S.noise >> 17; S.noise ^= S.noise << 5;
        float n = ((S.noise >> 8) & 0xFFFF) / 32768.f - 1.f;
        S.rainLp += (n - S.rainLp) * 0.16f;
        S.roomLp += (S.rainLp - S.roomLp) * 0.02f;
        float rain = S.roomLp * S.rainAmt * 1.6f;

        // ---- a warm low hum for interior rooms, like a fridge or a boiler
        float warm = std::sin(S.ph1 * 2.f) * 0.03f * S.warmAmt;

        float s = (drone * 0.28f * breath + rain + warm) * S.master;
        // slow fade at the very top so the drone never clips
        s = std::tanh(s * 1.3f);
        out[i] = S.on ? s : 0.f;
    }
    unlock();
}

} // namespace ambience

// ------------------------------------------------------------------ audio thread
struct AudioEngine {
    HANDLE thread = nullptr;
    HANDLE event = nullptr;
    volatile LONG running = 0;
    IAudioClient* client = nullptr;
    IAudioRenderClient* render = nullptr;
    UINT32 bufferFrames = 0;
    std::vector<float> scratch;

    bool init() {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        IMMDeviceEnumerator* devEnum = nullptr;
        HRESULT hr = CoCreateInstance(CLSID_MMDeviceEnumerator_, nullptr, CLSCTX_ALL,
                                      IID_IMMDeviceEnumerator_, (void**)&devEnum);
        if (FAILED(hr) || !devEnum) return false;
        IMMDevice* dev = nullptr;
        hr = devEnum->GetDefaultAudioEndpoint(eRender, eConsole, &dev);
        devEnum->Release();
        if (FAILED(hr) || !dev) return false;
        hr = dev->Activate(IID_IAudioClient_, CLSCTX_ALL, nullptr, (void**)&client);
        dev->Release();
        if (FAILED(hr) || !client) return false;

        WAVEFORMATEX fmt{};
        fmt.wFormatTag = WAVE_FORMAT_PCM;
        fmt.nChannels = 2;
        fmt.nSamplesPerSec = 44100;
        fmt.wBitsPerSample = 16;
        fmt.nBlockAlign = 4;
        fmt.nAvgBytesPerSec = 44100 * 4;
        hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, &fmt, nullptr);
        if (FAILED(hr)) { client->Release(); client = nullptr; return false; }
        if (FAILED(client->GetBufferSize(&bufferFrames))) return false;
        if (FAILED(client->GetService(IID_IAudioRenderClient_, (void**)&render)) || !render)
            return false;

        scratch.assign(4096, 0.f);
        event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        client->SetEventHandle(event);
        client->Start();
        running = 1;
        thread = CreateThread(nullptr, 0, &AudioEngine::threadMain, this, 0, nullptr);
        if (thread) SetThreadPriority(thread, THREAD_PRIORITY_TIME_CRITICAL);
        return true;
    }
    static DWORD WINAPI threadMain(LPVOID self) { return ((AudioEngine*)self)->run(); }
    DWORD run() {
        while (running) {
            if (WaitForSingleObject(event, 200) != WAIT_OBJECT_0) continue;
            if (!running) break;
            UINT32 padding = 0;
            if (FAILED(client->GetCurrentPadding(&padding))) continue;
            UINT32 avail = bufferFrames - padding;
            if (!avail) continue;
            if (avail > scratch.size()) avail = (UINT32)scratch.size();
            ambience::mix(scratch.data(), (int)avail);
            BYTE* data = nullptr;
            if (FAILED(render->GetBuffer(avail, &data)) || !data) continue;
            int16_t* out = (int16_t*)data;
            for (UINT32 i = 0; i < avail; ++i) {
                float f = scratch[i];
                if (f > 1.f) f = 1.f;
                if (f < -1.f) f = -1.f;
                int16_t s = (int16_t)(f * 30000.f);
                out[i * 2] = s;
                out[i * 2 + 1] = s;
            }
            render->ReleaseBuffer(avail, 0);
        }
        return 0;
    }
    void shutdown() {
        running = 0;
        if (event) SetEvent(event);
        if (thread) { WaitForSingleObject(thread, 500); CloseHandle(thread); }
        if (client) client->Stop();
        if (render) render->Release();
        if (client) client->Release();
        if (event) CloseHandle(event);
    }
};

static AudioEngine g_audio;

// ------------------------------------------------------------------ window
static App g_app;
static HWND g_hwnd = nullptr;
static HDC g_dc = nullptr;
static HBITMAP g_bmp = nullptr;
static void* g_pixels = nullptr;
static int g_winW = VW, g_winH = VH;
static bool g_fullscreen = false;
static WINDOWPLACEMENT g_prevPlacement = {sizeof(WINDOWPLACEMENT)};
static float g_scale = 1.f;
static int g_offX = 0, g_offY = 0;
static std::vector<uint32_t> g_back;

static void createBackbuffer(HWND hwnd) {
    if (g_dc) { DeleteDC(g_dc); g_dc = nullptr; }
    if (g_bmp) { DeleteObject(g_bmp); g_bmp = nullptr; }
    HDC wdc = GetDC(hwnd);
    g_dc = CreateCompatibleDC(wdc);
    ReleaseDC(hwnd, wdc);

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = g_winW;
    bi.bmiHeader.biHeight = -g_winH;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    g_bmp = CreateDIBSection(g_dc, &bi, DIB_RGB_COLORS, &g_pixels, nullptr, 0);
    SelectObject(g_dc, g_bmp);
    g_scale = (float)g_winW / (float)VW;
    if ((float)g_winH / (float)VH < g_scale) g_scale = (float)g_winH / (float)VH;
    g_offX = (int)((g_winW - VW * g_scale) * 0.5f);
    g_offY = (int)((g_winH - VH * g_scale) * 0.5f);
}

static void toggleFullscreen(HWND hwnd) {
    DWORD style = (DWORD)GetWindowLongPtr(hwnd, GWL_STYLE);
    if (!g_fullscreen) {
        MONITORINFO mi = {sizeof(mi)};
        if (GetWindowPlacement(hwnd, &g_prevPlacement) &&
            GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLongPtr(hwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                         mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top,
                         SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
        g_fullscreen = true;
    } else {
        SetWindowLongPtr(hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(hwnd, &g_prevPlacement);
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        g_fullscreen = false;
    }
    RECT rc;
    GetClientRect(hwnd, &rc);
    g_winW = rc.right; g_winH = rc.bottom;
    createBackbuffer(hwnd);
}

static void blit() {
    uint32_t* dst = (uint32_t*)g_pixels;
    for (int i = 0; i < g_winW * g_winH; ++i) dst[i] = 0xFF05060Au;
    if (g_scale > 0.999f && g_scale < 1.001f) {
        std::memcpy(dst, g_app.sf.px.data(), sizeof(uint32_t) * (size_t)VW * VH);
        return;
    }
    int outW = (int)(VW * g_scale), outH = (int)(VH * g_scale);
    for (int y = 0; y < outH; ++y) {
        int sy = (int)(y / g_scale);
        if (sy >= VH) sy = VH - 1;
        uint32_t* row = dst + (size_t)(y + g_offY) * g_winW + g_offX;
        const uint32_t* srow = g_app.sf.px.data() + (size_t)sy * VW;
        for (int x = 0; x < outW; ++x) {
            int sx = (int)(x / g_scale);
            if (sx >= VW) sx = VW - 1;
            row[x] = srow[sx];
        }
    }
}

// ------------------------------------------------------------------ input
static Ctrl g_ctrl;
static wr::V2 worldFromScreen(int mx, int my) {
    return V2(((float)mx - (float)g_offX) / g_scale, ((float)my - (float)g_offY) / g_scale);
}

static void afterPhaseChange() {
    // ambience follows the room: rain outside, warmth inside
    if (g_app.g.phase == Phase::Room || g_app.g.phase == Phase::Release) {
        ambience::setRain(g_app.g.room == R_GARDEN ? 0.85f : 0.22f);
        ambience::setWarm(g_app.g.room == R_GARDEN ? 0.1f : 0.6f);
    } else {
        ambience::setRain(0.45f);
        ambience::setWarm(0.2f);
    }
}

static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_DESTROY: PostQuitMessage(0); return 0;
        case WM_SIZE:
            if (wp != SIZE_MINIMIZED) {
                g_winW = LOWORD(lp); g_winH = HIWORD(lp);
                if (g_winW > 0 && g_winH > 0) createBackbuffer(hwnd);
            }
            return 0;
        case WM_MOUSEMOVE:
            g_ctrl.mouse = worldFromScreen(LOWORD(lp), HIWORD(lp));
            return 0;
        case WM_LBUTTONDOWN:
            g_ctrl.mouse = worldFromScreen(LOWORD(lp), HIWORD(lp));
            g_ctrl.down = true;
            g_ctrl.pressed = true;
            return 0;
        case WM_LBUTTONUP:
            g_ctrl.down = false;
            return 0;
        case WM_KEYDOWN:
            if (!(lp & (1 << 30))) {
                if (wp == VK_TAB) g_ctrl.tab = true;
                else if (wp == VK_SPACE) g_ctrl.space = true;
                else if (wp == VK_ESCAPE) g_ctrl.escape = true;
                else if (wp >= '1' && wp <= '5') g_ctrl.number = (int)(wp - '0');
                else if (wp == VK_F11) toggleFullscreen(g_hwnd);
                else if (wp == 'M') ambience::toggle();
            }
            return 0;
        case WM_SETCURSOR:
            SetCursor(g_app.g.phase == Phase::Room && g_app.g.prose.empty() &&
                              g_app.g.hoverNode < 0
                          ? nullptr
                          : LoadCursor(nullptr, IDC_ARROW));
            return TRUE;
        case WM_SYSCOMMAND:
            if ((wp & 0xFFF0) == SC_KEYMENU) return 0;
            break;
        case WM_CLOSE:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    // a plain procedural icon: the ring of a stopped clock
    const wchar_t* cls = L"WhatRemainsWnd";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInst;
    wc.hCursor = nullptr;
    wc.lpszClassName = cls;
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    RegisterClassExW(&wc);

    RECT rc = {0, 0, VW, VH};
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowExW(0, cls, L"WHAT REMAINS", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                             CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top, nullptr,
                             nullptr, hInst, nullptr);
    if (!g_hwnd) return 1;
    ShowWindow(g_hwnd, nShow);
    UpdateWindow(g_hwnd);

    g_app.init(VW, VH);
    g_back.resize((size_t)g_winW * g_winH, 0);
    createBackbuffer(g_hwnd);
    g_audio.init();
    ambience::setMaster(0.7f);
    ambience::setRain(0.45f);

    LARGE_INTEGER freq, prev;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);
    const double step = 1.0 / 60.0;
    double accum = 0.0;

    MSG msg{};
    bool running = true;
    while (running) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { running = false; break; }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!running) break;

        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        double dt = (double)(now.QuadPart - prev.QuadPart) / (double)freq.QuadPart;
        prev = now;
        if (dt > 0.25) dt = 0.25;
        accum += dt;

        int steps = 0;
        while (accum >= step && steps < 4) {
            Phase before = g_app.g.phase;
            g_app.handle(g_ctrl);
            g_ctrl.pressed = false;
            g_ctrl.tab = false;
            g_ctrl.space = false;
            g_ctrl.escape = false;
            g_ctrl.number = -1;

            g_app.update((float)step);
            g_app.checkTruth();
            if (g_app.g.hasTruth && g_app.g.phase == Phase::Room) {
                // holding the truth opens the final choice
                g_app.g.beginEnding(-1);
                g_app.g.endingChoice = -1;
            }
            if (g_app.g.phase != before) afterPhaseChange();
            accum -= step;
            ++steps;
        }
        if (accum > step * 4) accum = 0;

        g_app.draw();

        // the title and endings stay ungraded so type is crisp; rooms get the film grade
        if (g_app.g.phase == Phase::Room || g_app.g.phase == Phase::Release) {
            gradeFrame(g_app.sf, 0.03f, 1.06f, 0.5f, 0.008f, (uint32_t)(g_app.g.t * 60.f));
        } else {
            gradeFrame(g_app.sf, 0.02f, 1.02f, 0.35f, 0.006f, (uint32_t)(g_app.g.t * 60.f));
        }

        blit();
        if (g_dc) {
            HDC dc = GetDC(g_hwnd);
            BitBlt(dc, 0, 0, g_winW, g_winH, g_dc, 0, 0, SRCCOPY);
            ReleaseDC(g_hwnd, dc);
        }
        Sleep(1);
    }

    g_audio.shutdown();
    if (g_dc) DeleteDC(g_dc);
    if (g_bmp) DeleteObject(g_bmp);
    return 0;
}
