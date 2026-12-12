// BURN RATE - Windows entry point.
// Pure Win32 + WASAPI. No SDL, no frameworks, no asset files.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../sim/sim.h"
#include "../render/render.h"
#include "../audio/audio.h"

// --- WASAPI without extra link libs: declare the GUIDs we need.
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

using namespace br;

static const int VW = 1280, VH = 720;

// ------------------------------------------------------------------ audio thread
struct AudioEngine {
    HANDLE thread = nullptr;
    HANDLE event = nullptr;
    volatile LONG running = 0;
    IAudioClient* client = nullptr;
    IAudioRenderClient* render = nullptr;
    UINT32 bufferFrames = 0;
    bool ready = false;
    std::vector<float> scratch;
    std::vector<int16_t> pcm;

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
        fmt.nSamplesPerSec = audio::SAMPLE_RATE;
        fmt.wBitsPerSample = 16;
        fmt.nBlockAlign = (WORD)(fmt.nChannels * fmt.wBitsPerSample / 8);
        fmt.nAvgBytesPerSec = fmt.nSamplesPerSec * fmt.nBlockAlign;
        fmt.cbSize = 0;

        hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, 0, 1000000, 0, &fmt, nullptr);
        if (FAILED(hr)) { client->Release(); client = nullptr; return false; }
        hr = client->GetBufferSize(&bufferFrames);
        if (FAILED(hr)) return false;
        hr = client->GetService(IID_IAudioRenderClient_, (void**)&render);
        if (FAILED(hr) || !render) return false;

        scratch.assign(4096, 0.f);
        pcm.assign(8192, 0);
        event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        client->SetEventHandle(event);
        client->Start();
        ready = true;
        running = 1;
        thread = CreateThread(nullptr, 0, &AudioEngine::threadMain, this, 0, nullptr);
        if (thread) SetThreadPriority(thread, THREAD_PRIORITY_TIME_CRITICAL);
        return true;
    }

    static DWORD WINAPI threadMain(LPVOID self) { return ((AudioEngine*)self)->run(); }

    DWORD run() {
        while (running) {
            DWORD wait = WaitForSingleObject(event, 200);
            if (wait != WAIT_OBJECT_0) continue;
            if (!running) break;
            UINT32 padding = 0;
            if (FAILED(client->GetCurrentPadding(&padding))) continue;
            UINT32 avail = bufferFrames - padding;
            if (avail == 0) continue;
            if (avail > scratch.size()) avail = (UINT32)scratch.size();
            audio::mix(scratch.data(), (int)avail);
            BYTE* data = nullptr;
            if (FAILED(render->GetBuffer(avail, &data)) || !data) continue;
            int16_t* out = (int16_t*)data;
            for (UINT32 i = 0; i < avail; ++i) {
                float f = scratch[i];
                if (f > 1.f) f = 1.f;
                if (f < -1.f) f = -1.f;
                int16_t s = (int16_t)(f * 32000.f);
                out[i * 2 + 0] = s;
                out[i * 2 + 1] = s;
            }
            render->ReleaseBuffer(avail, 0);
        }
        return 0;
    }

    void shutdown() {
        running = 0;
        if (event) SetEvent(event);
        if (thread) { WaitForSingleObject(thread, 500); CloseHandle(thread); thread = nullptr; }
        if (client) client->Stop();
        if (render) { render->Release(); render = nullptr; }
        if (client) { client->Release(); client = nullptr; }
        if (event) { CloseHandle(event); event = nullptr; }
    }
};

static AudioEngine g_audio;

// ------------------------------------------------------------------ save data
struct SaveData {
    float best = 0.f;
    int muted = 0;
    int fullscreen = 0;
    float volume = 0.8f;
    int runs = 0;
};

static std::string savePath() {
    const char* appdata = getenv("APPDATA");
    if (!appdata) appdata = ".";
    std::string dir = std::string(appdata) + "\\BurnRate";
    CreateDirectoryA(dir.c_str(), nullptr);
    return dir + "\\profile.cfg";
}

static void loadSave(SaveData& s) {
    FILE* f = fopen(savePath().c_str(), "rb");
    if (!f) return;
    if (fread(&s, sizeof(SaveData), 1, f) != 1) s = SaveData{};
    fclose(f);
}
static void writeSave(const SaveData& s) {
    FILE* f = fopen(savePath().c_str(), "wb");
    if (!f) return;
    fwrite(&s, sizeof(SaveData), 1, f);
    fclose(f);
}

// ------------------------------------------------------------------ game
enum class Screen { Title, Help, Play, Death };

struct Game {
    Renderer rend;
    World world;
    SaveData save;
    Screen screen = Screen::Title;
    int menuIndex = 0;
    int hoverUpgrade = -1;
    int hoverMenu = -1;
    float clock = 0.f;         // wall time for menus
    float simAccum = 0.f;
    bool running = true;
    uint32_t seed = 1;
    int lastKills = 0;
    float deathDelay = 0.f;

    // input snapshot
    Vec2 mouse{640.f, 360.f};
    bool mouseDown = false;
    bool pauseMenu = false;
    int pauseSel = 0;
    bool keyFirePressed = false;
    bool spacePressed = false, shiftPressed = false;
    float dashBuffer = 0.f, rewindBuffer = 0.f;
};

static Game g;

// ------------------------------------------------------------------ window
static HWND g_hwnd = nullptr;
static HDC g_dibDC = nullptr;
static HBITMAP g_bmp = nullptr;
static void* g_pixels = nullptr;
static int g_winW = VW, g_winH = VH;
static bool g_fullscreen = false;
static WINDOWPLACEMENT g_prevPlacement = {sizeof(WINDOWPLACEMENT)};
static float g_scale = 1.f;
static int g_offX = 0, g_offY = 0;

static void createBackbuffer(HWND hwnd) {
    if (g_dibDC) { DeleteDC(g_dibDC); g_dibDC = nullptr; }
    if (g_bmp) { DeleteObject(g_bmp); g_bmp = nullptr; }
    HDC wdc = GetDC(hwnd);
    g_dibDC = CreateCompatibleDC(wdc);
    ReleaseDC(hwnd, wdc);

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = g_winW;
    bi.bmiHeader.biHeight = -g_winH;   // top-down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    g_bmp = CreateDIBSection(g_dibDC, &bi, DIB_RGB_COLORS, &g_pixels, nullptr, 0);
    SelectObject(g_dibDC, g_bmp);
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
                         mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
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

// ------------------------------------------------------------------ helpers
static Vec2 screenToWorld(int mx, int my) {
    return Vec2(((float)mx - (float)g_offX) / g_scale, ((float)my - (float)g_offY) / g_scale);
}

static void startRun() {
    g.seed = (uint32_t)(GetTickCount64() ^ (uint64_t)(uintptr_t)&g);
    worldReset(g.world, g.seed);
    g.screen = Screen::Play;
    g.pauseMenu = false;
    g.save.runs++;
    audio::sfx(audio::Sfx::WaveStart);
    audio::setMusic(true);
}

static void pickUpgrade(int idx) {
    if (idx < 0 || idx > 2) return;
    int u = g.world.pendingUpgrades[idx];
    if (u < 0) return;
    applyUpgrade(g.world, (Upgrade)u);
    g.world.pendingUpgrades[0] = g.world.pendingUpgrades[1] = g.world.pendingUpgrades[2] = -1;
    g.world.paused = 0;
    startNextWave(g.world);
    audio::sfx(audio::Sfx::Upgrade);
    audio::sfx(audio::Sfx::UiSelect);
}

// ------------------------------------------------------------------ sim input
static Input probeInput() {
    Input in;
    bool w = (GetAsyncKeyState('W') & 0x8000) != 0 || (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
    bool s = (GetAsyncKeyState('S') & 0x8000) != 0 || (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
    bool a = (GetAsyncKeyState('A') & 0x8000) != 0 || (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
    bool d = (GetAsyncKeyState('D') & 0x8000) != 0 || (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
    in.move = Vec2((d ? 1.f : 0.f) - (a ? 1.f : 0.f), (s ? 1.f : 0.f) - (w ? 1.f : 0.f));
    in.aimPoint = g.mouse;
    in.fire = g.mouseDown || (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
    in.dash = g.dashBuffer > 0.f;
    in.rewind = g.rewindBuffer > 0.f;
    return in;
}

// ------------------------------------------------------------------ update
static void update(float dt) {
    g.clock += dt;
    g.hoverUpgrade = -1;
    g.hoverMenu = -1;

    switch (g.screen) {
        case Screen::Title: {
            // mouse hover
            for (int i = 0; i < 3; ++i) {
                float y = 380.f + i * 56.f;
                if (std::fabs(g.mouse.y - (y + 12.f)) < 26.f && std::fabs(g.mouse.x - 640.f) < 150.f)
                    g.hoverMenu = i;
            }
            g.menuIndex = g.hoverMenu >= 0 ? g.hoverMenu : g.menuIndex;
            break;
        }
        case Screen::Help:
            break;
        case Screen::Death: {
            g.deathDelay += dt;
            break;
        }
        case Screen::Play: {
            World& w = g.world;
            if (g.pauseMenu) break;
            if (w.paused) {
                // card hover (1:1 in world space)
                for (int i = 0; i < 3; ++i) {
                    float x = 140.f + (float)i * 350.f, y = 260.f;
                    if (g.mouse.x > x && g.mouse.x < x + 300.f && g.mouse.y > y &&
                        g.mouse.y < y + 260.f)
                        g.hoverUpgrade = i;
                }
                break;  // sim frozen while choosing
            }
            g.dashBuffer = maxf(0.f, g.dashBuffer - dt);
            g.rewindBuffer = maxf(0.f, g.rewindBuffer - dt);

            // fixed timestep simulation, 120 Hz
            const float fixed = 1.f / (float)tune::TICK_HZ;
            g.simAccum += dt;
            int steps = 0;
            while (g.simAccum >= fixed && steps < 10) {
                Input in = probeInput();
                worldStep(w, in, fixed);
                g.simAccum -= fixed;
                steps++;
                // consume one-shot actions
                if (in.dash) g.dashBuffer = 0.f;
                if (in.rewind) g.rewindBuffer = 0.f;
                if (w.paused || w.s.dead) break;
            }
            if (steps == 10) g.simAccum = 0.f;

            // audio tension from remaining time
            float clk = w.s.p.clock;
            audio::setTension(clampf(1.f - clk / 60.f, 0.f, 1.f));

            if (w.s.dead && w.s.deadT > 1.1f) {
                g.screen = Screen::Death;
                g.deathDelay = 0.f;
                if (w.s.score > g.save.best) g.save.best = w.s.score;
                writeSave(g.save);
                audio::sfx(audio::Sfx::Death);
                audio::setMusic(false);
            }
            break;
        }
    }
}

// ------------------------------------------------------------------ draw
static void draw() {
    World& w = g.world;
    switch (g.screen) {
        case Screen::Title:
            renderTitle(g.rend, g.clock, g.menuIndex);
            break;
        case Screen::Help:
            renderHelp(g.rend, g.clock);
            break;
        case Screen::Play:
            if (g.pauseMenu) renderPause(g.rend, w, g.clock, g.pauseSel);
            else renderWorld(g.rend, w, g.hoverUpgrade);
            break;
        case Screen::Death:
            renderWorld(g.rend, w, -1);
            renderDeath(g.rend, w, g.save.best);
            break;
    }
    g.rend.composite(0.32f, 0.028f, 0.03f, (uint32_t)(g.clock * 120.f));
    if (g.screen == Screen::Play && w.s.rewinding) {
        // blue split flash on rewind frames
        for (int i = 0; i < 6; ++i) {
            int y = (int)std::fmod(g.clock * 900.f + i * 120.f, (float)VH);
            g.rend.rect(0, (float)y, (float)VW, 2.f, Color::rgba(150, 225, 255), 0.10f);
        }
    }
    if (audio::muted()) {
        g.rend.text("MUTED", 40.f, 690.f, 1.8f, Color::rgba(120, 140, 165), 0.8f);
    }
}

static void blit() {
    int stride = g_winW;
    uint32_t* dst = (uint32_t*)g_pixels;
    const uint32_t* src = g.rend.main.px.data();
    // fill letterbox
    for (int i = 0; i < g_winW * g_winH; ++i) dst[i] = 0xFF0A0B10u;
    int outW = (int)(VW * g_scale), outH = (int)(VH * g_scale);
    if (g_scale > 0.999f && g_scale < 1.001f) {
        std::memcpy(dst, src, sizeof(uint32_t) * (size_t)VW * VH);
        return;
    }
    // nearest-neighbour integer-ish scaling
    for (int y = 0; y < outH; ++y) {
        int sy = (int)(y / g_scale);
        if (sy >= VH) sy = VH - 1;
        uint32_t* row = dst + (size_t)(y + g_offY) * stride + g_offX;
        const uint32_t* srow = src + (size_t)sy * VW;
        for (int x = 0; x < outW; ++x) {
            int sx = (int)(x / g_scale);
            if (sx >= VW) sx = VW - 1;
            row[x] = srow[sx];
        }
    }
}

// ------------------------------------------------------------------ input events
static void onKeyDown(WPARAM k) {
    const bool enter = (k == VK_RETURN);
    const bool esc = (k == VK_ESCAPE);
    switch (g.screen) {
        case Screen::Title:
            if (k == 'W' || k == VK_UP) {
                g.menuIndex = (g.menuIndex + 2) % 3;
                audio::sfx(audio::Sfx::UiMove);
            } else if (k == 'S' || k == VK_DOWN) {
                g.menuIndex = (g.menuIndex + 1) % 3;
                audio::sfx(audio::Sfx::UiMove);
            } else if (enter || k == VK_SPACE) {
                audio::sfx(audio::Sfx::UiSelect);
                if (g.menuIndex == 0) startRun();
                else if (g.menuIndex == 1) g.screen = Screen::Help;
                else g.running = false;
            }
            break;
        case Screen::Help:
            if (enter || esc || k == VK_SPACE) g.screen = Screen::Title;
            break;
        case Screen::Death:
            if (g.deathDelay > 0.8f && (k == 'R' || enter || k == VK_SPACE)) startRun();
            if (esc) g.screen = Screen::Title;
            break;
        case Screen::Play: {
            World& w = g.world;
            if (g.pauseMenu) break;
            if (w.paused) {
                if (k == '1' || k == '2' || k == '3') pickUpgrade((int)(k - '1'));
                if (k == VK_LEFT || k == VK_RIGHT) audio::sfx(audio::Sfx::UiMove);
            } else {
                if (k == VK_SPACE) g.dashBuffer = 0.12f;
                if (k == VK_SHIFT) g.rewindBuffer = 0.10f;
                if (esc) {
                    // return to title
                    g.screen = Screen::Title;
                    audio::setMusic(false);
                    audio::setTension(0.f);
                }
            }
            break;
        }
    }
    if (k == 'M') {
        audio::setMuted(!audio::muted());
        g.save.muted = audio::muted() ? 1 : 0;
        writeSave(g.save);
    }
    if (k == VK_F11) toggleFullscreen(g_hwnd);
}

static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_CLOSE:
            g.running = false;
            DestroyWindow(hwnd);
            return 0;
        case WM_SIZE:
            if (wp != SIZE_MINIMIZED) {
                g_winW = LOWORD(lp);
                g_winH = HIWORD(lp);
                if (g_winW > 0 && g_winH > 0) createBackbuffer(hwnd);
            }
            return 0;
        case WM_MOUSEMOVE:
            g.mouse = screenToWorld(LOWORD(lp), HIWORD(lp));
            return 0;
        case WM_LBUTTONDOWN:
            g.mouseDown = true;
            g.mouse = screenToWorld(LOWORD(lp), HIWORD(lp));
            if (g.screen == Screen::Title && g.hoverMenu >= 0) {
                g.menuIndex = g.hoverMenu;
                onKeyDown(VK_RETURN);
            } else if (g.screen == Screen::Play && g.pauseMenu) {
                for (int i = 0; i < 2; ++i) {
                    float y = 380.f + i * 58.f;
                    if (std::fabs(g.mouse.y - (y + 12.f)) < 28.f &&
                        std::fabs(g.mouse.x - 640.f) < 200.f) {
                        g.pauseSel = i;
                        onKeyDown(VK_RETURN);
                    }
                }
            } else if (g.screen == Screen::Play && g.world.paused) {
                if (g.hoverUpgrade >= 0) pickUpgrade(g.hoverUpgrade);
            } else if (g.screen == Screen::Death && g.deathDelay > 0.8f) {
                startRun();
            } else if (g.screen == Screen::Help) {
                g.screen = Screen::Title;
            }
            return 0;
        case WM_LBUTTONUP:
            g.mouseDown = false;
            return 0;
        case WM_RBUTTONDOWN:
            g.mouseDown = false;
            return 0;
        case WM_KEYDOWN:
            if (!(lp & (1 << 30))) onKeyDown(wp);   // ignore auto-repeat
            return 0;
        case WM_KILLFOCUS:
            g.mouseDown = false;
            // dying while alt-tabbed would be unforgivable
            if (g.screen == Screen::Play && !g.world.paused && !g.world.s.dead) g.pauseMenu = true;
            return 0;
        case WM_SETCURSOR: {
            bool showPointer = g.pauseMenu || g.screen != Screen::Play || g.world.paused ||
                               g.world.s.dead;
            SetCursor(showPointer ? LoadCursor(nullptr, IDC_ARROW) : nullptr);
            return TRUE;
        }
        case WM_SYSCOMMAND:
            if ((wp & 0xFFF0) == SC_KEYMENU) return 0;
            break;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

static void generateIcon(HICON* big, HICON* small) {
    auto build = [](int size) -> HICON {
        std::vector<uint32_t> px((size_t)size * size, 0);
        float c = size * 0.5f, R = size * 0.38f;
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                float dx = x + 0.5f - c, dy = y + 0.5f - c;
                float d = std::sqrt(dx * dx + dy * dy);
                uint32_t col = 0;
                float ring = std::fabs(d - R);
                if (ring < size * 0.055f) col = 0xFFEEE8D0u;  // warm white ring (BGRA)
                if (d < R - size * 0.075f) {
                    // clock hand
                    float a = std::atan2(dy, dx);
                    float hand = std::fabs(std::fmod(a + 3.14f, 3.14159f));
                    if (d < size * 0.045f) col = 0xFFF0EECC;
                    else if (hand < 0.10f && dy < 0.f && d < R * 0.75f) col = 0xFF60C0FF;  // orange
                }
                px[(size_t)y * size + x] = col;
            }
        // alpha from colour presence
        for (auto& v : px) if ((v & 0x00FFFFFF) != 0) v |= 0xFF000000u;
        BITMAPV5HEADER bi{};
        bi.bV5Size = sizeof(BITMAPV5HEADER);
        bi.bV5Width = size;
        bi.bV5Height = -size;
        bi.bV5Planes = 1;
        bi.bV5BitCount = 32;
        bi.bV5Compression = BI_BITFIELDS;
        bi.bV5RedMask = 0x00FF0000;
        bi.bV5GreenMask = 0x0000FF00;
        bi.bV5BlueMask = 0x000000FF;
        bi.bV5AlphaMask = 0xFF000000;
        HDC dc = GetDC(nullptr);
        HBITMAP bmp = CreateDIBitmap(dc, (BITMAPINFOHEADER*)&bi, CBM_INIT, px.data(),
                                     (BITMAPINFO*)&bi, DIB_RGB_COLORS);
        HBITMAP mask = CreateBitmap(size, size, 1, 1, nullptr);
        ICONINFO ii{};
        ii.fIcon = TRUE;
        ii.hbmColor = bmp;
        ii.hbmMask = mask;
        HICON ic = CreateIconIndirect(&ii);
        DeleteObject(bmp);
        DeleteObject(mask);
        ReleaseDC(nullptr, dc);
        return ic;
    };
    *big = build(32);
    *small = build(16);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    g.save = SaveData{};
    loadSave(g.save);
    audio::setMuted(g.save.muted != 0);
    audio::setMaster(g.save.volume);
    g_audio.init();

    const wchar_t* cls = L"BurnRateWindow";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInst;
    wc.hCursor = nullptr;
    wc.hbrBackground = nullptr;
    wc.lpszClassName = cls;
    generateIcon(&wc.hIcon, &wc.hIconSm);
    RegisterClassExW(&wc);

    RECT rc = {0, 0, VW, VH};
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowExW(0, cls, L"BURN RATE", WS_OVERLAPPEDWINDOW,
                             CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                             nullptr, nullptr, hInst, nullptr);
    if (!g_hwnd) return 1;
    ShowWindow(g_hwnd, nShow);
    UpdateWindow(g_hwnd);
    SetCursor(nullptr);

    g.rend.init(VW, VH);
    worldReset(g.world, 1);
    createBackbuffer(g_hwnd);

    LARGE_INTEGER freq, prev;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&prev);

    // Simulation runs at a fixed 60 Hz. Rendering is decoupled: with vsync ~60 fps we get
    // exactly one step per frame; if vsync drops frames, the extra time stays banked in
    // `accum` and is spent later instead of being thrown away (no slow-motion at low fps).
    const double stepSec = 1.0 / 60.0;
    double accum = 0.0;

    MSG msg{};
    while (g.running) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { g.running = false; break; }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!g.running) break;

        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        double dt = (double)(now.QuadPart - prev.QuadPart) / (double)freq.QuadPart;
        prev = now;
        if (dt > 0.25) dt = 0.25;   // a long hitch (alt-tab, breakpoint) doesn't fast-forward
        accum += dt;

        int steps = 0;
        while (accum >= stepSec && steps < 4) {
            update((float)stepSec);
            accum -= stepSec;
            ++steps;
        }
        // if we're badly behind (window dragged, debugger), drop the backlog rather than spiral
        if (accum > stepSec * 4) accum = 0.0;

        draw();
        blit();
        if (g_dibDC) {
            HDC dc = GetDC(g_hwnd);
            BitBlt(dc, 0, 0, g_winW, g_winH, g_dibDC, 0, 0, SRCCOPY);
            ReleaseDC(g_hwnd, dc);
        }
        Sleep(1);
    }

    writeSave(g.save);
    audio::setMusic(false);
    g_audio.shutdown();
    if (g_dibDC) DeleteDC(g_dibDC);
    if (g_bmp) DeleteObject(g_bmp);
    return 0;
}
