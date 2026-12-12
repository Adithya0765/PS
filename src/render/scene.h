// WHAT REMAINS - scene rendering.
// Rooms are drawn as architecture in silhouette, lit from a single source, with rain
// on the glass. All geometry, no images.
#pragma once
#include "../game/game.h"
#include "../game/script.h"
#include "../core/surface.h"
#include "../core/type.h"

namespace wr {

// ------------------------------------------------------------------ palette
static const Col C_VOID    = Col::mk(10, 11, 15);
static const Col C_WALL    = Col::mk(34, 37, 45);
static const Col C_WALL2   = Col::mk(20, 22, 28);
static const Col C_INK     = Col::mk(230, 225, 212);
static const Col C_INK_DIM = Col::mk(138, 138, 134);
static const Col C_INK_FAINT = Col::mk(78, 80, 84);
static const Col C_WARM    = Col::mk(226, 176, 104);   // lamplight
static const Col C_WARM_HOT= Col::mk(255, 214, 150);
static const Col C_COLD    = Col::mk(96, 132, 172);    // window light
static const Col C_RAIN    = Col::mk(126, 152, 178);
static const Col C_RED     = Col::mk(166, 68, 58);     // memory full

// ------------------------------------------------------------------ rain
struct RainDrop {
    float x, y, len, spd, alpha;
};
struct Rain {
    RainDrop d[220];
    bool init = false;
    void reset() {
        // deterministic spread
        for (int i = 0; i < 220; ++i) {
            float r1 = (float)((i * 7919) % 1000) / 1000.f;
            float r2 = (float)((i * 104729) % 1000) / 1000.f;
            float r3 = (float)((i * 1299709) % 1000) / 1000.f;
            d[i].x = r1 * 1400.f - 60.f;
            d[i].y = r2 * 820.f - 60.f;
            d[i].len = 12.f + r3 * 26.f;
            d[i].spd = 520.f + r3 * 480.f;
            d[i].alpha = 0.05f + r3 * 0.16f;
        }
        init = true;
    }
    void update(float dt) {
        if (!init) reset();
        for (int i = 0; i < 220; ++i) {
            d[i].y += d[i].spd * dt;
            d[i].x -= d[i].spd * dt * 0.16f;
            if (d[i].y > 780.f) { d[i].y = -40.f; d[i].x = (float)((i * 3571) % 1400) - 60.f; }
            if (d[i].x < -60.f) d[i].x += 1400.f;
        }
    }
};
Rain& rainRef();

// ------------------------------------------------------------------ helpers
static void vgradRect(Surface& sf, float x0, float y0, float x1, float y1, Col top, Col bot,
                      float a = 1.f) {
    int iy0 = (int)std::floor(y0), iy1 = (int)std::ceil(y1);
    for (int y = iy0; y < iy1; ++y) {
        float t = clampf(((float)y + 0.5f - y0) / maxf(y1 - y0, 1.f), 0.f, 1.f);
        Col c = mixc(top, bot, t);
        float cov = clampf(minf((float)y + 1.f, y1) - maxf((float)y, y0), 0.f, 1.f);
        sf.rect(x0, (float)y, x1, (float)y + 1.f, c, cov * a);
    }
}

// a rectangle with soft edges - used for doorways, windows, pools of light
static void softRect(Surface& sf, float x0, float y0, float x1, float y1, Col c, float a,
                     float feather) {
    int ix0 = (int)std::floor(x0 - feather), ix1 = (int)std::ceil(x1 + feather);
    int iy0 = (int)std::floor(y0 - feather), iy1 = (int)std::ceil(y1 + feather);
    for (int y = iy0; y <= iy1; ++y) {
        for (int x = ix0; x <= ix1; ++x) {
            float fx = clampf(minf((float)x + 1.f, x1) - maxf((float)x, x0), 0.f, 1.f);
            float fy = clampf(minf((float)y + 1.f, y1) - maxf((float)y, y0), 0.f, 1.f);
            float cx = clampf(((float)x + 0.5f - x0) / maxf(feather, 0.01f), 0.f, 1.f);
            float cxx = clampf((x0 + feather - ((float)x + 0.5f)) / maxf(feather, 0.01f), 0.f, 1.f);
            float cy = clampf(((float)y + 0.5f - y0) / maxf(feather, 0.01f), 0.f, 1.f);
            float cyy = clampf((y0 + feather - ((float)y + 0.5f)) / maxf(feather, 0.01f), 0.f, 1.f);
            float m = fx * fy;
            m *= minf(minf(cx, cxx), 1.f);
            m *= minf(minf(cy, cyy), 1.f);
            if (m > 0.f) sf.blend(x, y, c, m * a);
        }
    }
}

// ------------------------------------------------------------------ rooms
// Each room is a composition: a room-shaped void, one light source, and silhouettes.
// Shared architectural shell: wall value, floor plane, panel divisions.
// Gives every room the same sense of real space before furniture goes in.
static void roomShell(Surface& sf, float wallTop, float wallBot, float floorY,
                      Col tintTop, Col tintBot, Col floorCol, float lightX, float lightY) {
    // back wall
    vgradRect(sf, 0, 0, 1280, floorY, tintTop, tintBot);
    // floor: perspective boards converging on a vanishing point
    vgradRect(sf, 0, floorY, 1280, 720, floorCol, mulc(floorCol, 0.55f));
    float vx = lightX;
    for (int i = -14; i <= 14; ++i) {
        float x0 = vx + (float)i * 96.f;
        float x1 = vx + (float)i * 300.f;
        sf.line(V2(x0, floorY), V2(x1, 720.f), 1.0f, mulc(floorCol, 1.35f), 0.5f);
    }
    // floor/wall junction shadow
    for (int i = 0; i < 16; ++i)
        sf.rect(0, floorY - 8.f + (float)i, 1280, floorY - 7.f + (float)i, Col::mk(8, 8, 11),
                0.10f * (1.f - (float)i / 16.f));
    // skirting board
    sf.rect(0, floorY - 9, 1280, floorY - 2, mulc(floorCol, 1.5f), 0.5f);
    // subtle wall panel divisions
    for (int i = 0; i <= 8; ++i) {
        float x = (float)i * 160.f;
        sf.line(V2(x, 0), V2(x, floorY - 9.f), 1.0f, Col::mk(0, 0, 0), 0.20f);
    }
    // big soft light falloff across the wall
    sf.glow(V2(lightX, lightY), 620.f, C_WARM, 0.13f, 2.6f);
    (void)wallTop; (void)wallBot;
}

// silhouette helper: filled convex-ish blob, anti-aliased, so furniture reads as mass
static void silh(Surface& sf, const V2* pts, int n, Col col, float a) {
    float minx = pts[0].x, maxx = pts[0].x, miny = pts[0].y, maxy = pts[0].y;
    for (int i = 1; i < n; ++i) {
        minx = minf(minx, pts[i].x); maxx = maxf(maxx, pts[i].x);
        miny = minf(miny, pts[i].y); maxy = maxf(maxy, pts[i].y);
    }
    for (int y = (int)miny; y <= (int)maxy; ++y) {
        float fy = (float)y + 0.5f;
        float xs[16];
        int cnt = 0;
        for (int i = 0; i < n; ++i) {
            V2 p = pts[i], q = pts[(i + 1) % n];
            if ((p.y <= fy && q.y > fy) || (q.y <= fy && p.y > fy)) {
                float tt = (fy - p.y) / (q.y - p.y);
                if (cnt < 16) xs[cnt++] = p.x + (q.x - p.x) * tt;
            }
        }
        std::sort(xs, xs + cnt);
        for (int i = 0; i + 1 < cnt; i += 2) sf.rect(xs[i], (float)y, xs[i + 1], (float)y + 1.f, col, a);
    }
}

static void drawHall(Surface& sf, float t, int loops) {
    roomShell(sf, 0, 500, 500, Col::mk(38, 40, 48), Col::mk(24, 26, 32),
              Col::mk(30, 28, 27), 330.f, 140.f);

    // ---- lamp: a bare bulb on a flex, the only real light
    V2 lamp(330.f, 132.f);
    sf.line(V2(330, 0), V2(330, lamp.y - 8.f), 1.2f, Col::mk(24, 22, 22), 1.f);
    sf.glow(lamp, 300.f, C_WARM, 0.30f, 2.8f);
    sf.glow(lamp, 90.f, C_WARM, 0.55f, 2.2f);
    sf.disc(lamp, 9.f, C_WARM_HOT, 1.f);
    sf.disc(lamp, 26.f, C_WARM, 0.10f);
    // light cone falling on the floor
    for (int i = 0; i < 120; ++i) {
        float f = (float)i / 120.f;
        float y = 150.f + f * 380.f;
        float spread = 20.f + f * 190.f;
        sf.line(V2(lamp.x - spread, y), V2(lamp.x + spread, y), 1.f, C_WARM, 0.020f * 3.f * (1.f - f * 0.8f));
    }
    // warm pool on the floorboards
    softRect(sf, 180, 500, 520, 640, Col::mk(56, 46, 34), 0.30f, 70.f);

    // ---- the coat: a real silhouette hanging on the hook
    {
        V2 hook(392, 182);
        // hook plate
        sf.rect(384, 172, 400, 186, Col::mk(52, 50, 46), 1.f);
        sf.line(V2(392, 186), V2(392, 200), 2.6f, Col::mk(60, 58, 54), 1.f);
        // coat mass: shoulders -> body -> hem, drawn as one filled shape
        V2 coat[10] = {
            V2(360, 200), V2(392, 192), V2(424, 200),   // shoulders
            V2(440, 228), V2(448, 380), V2(452, 470),   // right side down to hem
            V2(332, 470), V2(336, 380), V2(344, 228),   // left side back up
            V2(360, 200)};
        silh(sf, coat, 10, Col::mk(26, 27, 32), 1.f);
        // collar
        V2 collar[4] = {V2(376, 196), V2(392, 208), V2(408, 196), V2(392, 190)};
        silh(sf, collar, 4, Col::mk(34, 34, 38), 1.f);
        // vertical seam / placket
        sf.line(V2(392, 210), V2(392, 466), 1.2f, Col::mk(16, 17, 20), 0.9f);
        // buttons catching the lamp
        for (int i = 0; i < 5; ++i) sf.disc(V2(392, 236 + i * 42.f), 2.2f, Col::mk(78, 72, 62), 0.9f);
        // wet sheen: a cold highlight down the lit edge
        sf.line(V2(348, 232), V2(342, 462), 1.6f, C_COLD, 0.30f);
        sf.line(V2(350, 236), V2(346, 400), 0.9f, Col::mk(170, 195, 220), 0.16f);
        // sleeves as darker masses
        V2 sl[4] = {V2(352, 210), V2(372, 214), V2(366, 340), V2(348, 336)};
        silh(sf, sl, 4, Col::mk(20, 21, 25), 1.f);
        V2 sr[4] = {V2(412, 214), V2(432, 210), V2(436, 336), V2(418, 340)};
        silh(sf, sr, 4, Col::mk(20, 21, 25), 1.f);
        // a drip forming at the hem
        float drip = std::fmod(t * 0.5f, 2.4f);
        if (drip < 1.7f) sf.disc(V2(356, 470 + drip * 24.f), 1.7f, C_RAIN, 0.55f);
        // floor puddle under it
        sf.disc(V2(360, 480), 26.f, Col::mk(40, 42, 48), 0.30f);
    }

    // ---- chimney breast / alcove on the right, adds depth
    softRect(sf, 700, 120, 960, 500, Col::mk(30, 32, 39), 1.f, 6.f);
    sf.line(V2(700, 120), V2(700, 500), 1.2f, Col::mk(20, 21, 26), 0.8f);
    sf.line(V2(960, 120), V2(960, 500), 1.2f, Col::mk(20, 21, 26), 0.8f);

    // ---- clock on the chimney breast
    {
        V2 c(830, 250);
        sf.disc(c, 66.f, Col::mk(30, 25, 22), 1.f);
        sf.ring(c, 66.f, 2.4f, Col::mk(78, 70, 60), 1.f);
        sf.ring(c, 58.f, 0.9f, Col::mk(52, 47, 42), 0.9f);
        // roman-ish hour marks
        for (int i = 0; i < 12; ++i) {
            float a = (float)i / 12.f * TAU - PI * 0.5f;
            V2 p1 = c + V2(std::cos(a), std::sin(a)) * 50.f;
            V2 p2 = c + V2(std::cos(a), std::sin(a)) * 57.f;
            sf.line(p1, p2, 1.4f, Col::mk(66, 60, 52), 0.9f);
        }
        // stopped at 6:40
        float hr = (6.f + 40.f / 60.f) / 12.f * TAU - PI * 0.5f;
        float mr = 40.f / 60.f * TAU - PI * 0.5f;
        sf.line(c, c + V2(std::cos(hr), std::sin(hr)) * 34.f, 3.2f, Col::mk(120, 110, 96), 1.f);
        sf.line(c, c + V2(std::cos(mr), std::sin(mr)) * 49.f, 2.0f, Col::mk(120, 110, 96), 1.f);
        sf.disc(c, 3.f, Col::mk(130, 120, 104), 1.f);
        sf.glow(c, 90.f, C_WARM, 0.05f, 2.f);
    }

    // ---- letter on the mat, catching a little light
    {
        // the mat and the letter sit inside the room, above the hud strip
        V2 mat[4] = {V2(846, 486), V2(966, 482), V2(986, 524), V2(862, 530)};
        silh(sf, mat, 4, Col::mk(24, 22, 21), 0.9f);
        V2 l[4] = {V2(880, 496), V2(940, 492), V2(948, 516), V2(886, 520)};
        silh(sf, l, 4, Col::mk(198, 192, 174), 0.5f);
        sf.line(V2(880, 496), V2(940, 492), 1.f, Col::mk(224, 218, 202), 0.6f);
        sf.line(V2(882, 500), V2(938, 496), 0.7f, Col::mk(140, 134, 120), 0.4f);
        // a thin cold light catching the paper, so it reads as the lit thing in the hall
        sf.glow(V2(912, 506), 60.f, Col::mk(150, 170, 200), 0.07f, 2.f);
    }

    // ---- front door, left: dark with cold light bleeding under it
    {
        softRect(sf, 36, 236, 150, 500, Col::mk(21, 22, 27), 1.f, 3.f);
        sf.line(V2(150, 236), V2(150, 500), 1.6f, Col::mk(40, 40, 46), 1.f);
        // panel detail
        sf.line(V2(60, 250), V2(126, 250), 1.f, Col::mk(30, 31, 37), 1.f);
        sf.line(V2(60, 262), V2(126, 262), 1.f, Col::mk(30, 31, 37), 1.f);
        sf.disc(V2(138, 372), 4.f, Col::mk(86, 80, 70), 1.f);
        // light under the door
        for (int i = 0; i < 20; ++i)
            sf.rect(36, 500.f + (float)i, 150, 501.f + (float)i, C_COLD, 0.05f * (1.f - (float)i / 20.f));
    }

    // ---- mirror: a tall pale void that reflects nothing
    {
        softRect(sf, 1140, 200, 1236, 470, Col::mk(44, 50, 62), 1.f, 4.f);
        sf.line(V2(1140, 200), V2(1140, 470), 2.f, Col::mk(64, 70, 82), 1.f);
        sf.line(V2(1236, 200), V2(1236, 470), 2.f, Col::mk(64, 70, 82), 1.f);
        sf.line(V2(1140, 200), V2(1236, 200), 2.f, Col::mk(64, 70, 82), 1.f);
        sf.line(V2(1140, 470), V2(1236, 470), 2.f, Col::mk(64, 70, 82), 1.f);
        // a gradient inside: the room, inverted, almost invisible
        vgradRect(sf, 1144, 204, 1232, 466, Col::mk(52, 58, 70), Col::mk(30, 33, 41), 0.6f);
        // the shape of a man, suggested then withdrawn
        float ph = std::fmod(t, 8.f);
        if (ph > 4.6f) {
            float a = (ph - 4.6f) / 3.4f;
            float vis = std::sin(clampf(a, 0.f, 1.f) * PI) * 0.5f;
            V2 head(1188, 300);
            sf.disc(head, 20.f, Col::mk(66, 72, 84), 0.30f * vis);
            V2 body[4] = {V2(1168, 330), V2(1208, 330), V2(1220, 460), V2(1156, 460)};
            silh(sf, body, 4, Col::mk(60, 66, 78), 0.24f * vis);
        }
    }
    (void)loops;
}

static void drawKitchen(Surface& sf, float t, int loops) {
    roomShell(sf, 0, 470, 470, Col::mk(30, 33, 40), Col::mk(19, 21, 27),
              Col::mk(26, 25, 26), 320.f, 300.f);

    // ---- the window: the only cold light in the house
    float wx0 = 150, wx1 = 476, wy0 = 140, wy1 = 452;
    softRect(sf, wx0, wy0, wx1, wy1, Col::mk(30, 42, 58), 1.f, 3.f);
    // night + rain beyond
    vgradRect(sf, wx0 + 4, wy0 + 4, wx1 - 4, wy1 - 4, Col::mk(26, 38, 54), Col::mk(16, 24, 36), 1.f);
    for (int i = 0; i < 220; ++i) {
        const RainDrop& d = rainRef().d[i];
        float x = wx0 + std::fmod(d.x * 0.34f + d.y * 0.06f, wx1 - wx0);
        float y = wy0 + std::fmod(d.y * 0.78f, wy1 - wy0);
        if (x < wx0 + 2 || x > wx1 - 2) continue;
        sf.line(V2(x, y), V2(x - d.len * 0.16f, y + d.len), 0.9f, C_RAIN, d.alpha * 1.9f);
    }
    // garden silhouette outside: hedge + gate posts
    sf.rect(wx0 + 4, wy0 + 250, wx1 - 4, wy1 - 4, Col::mk(12, 17, 25), 0.85f);
    sf.glow(V2(380, 300), 130.f, C_COLD, 0.14f, 2.4f);
    // window mullions
    sf.rect(wx0, wy0, wx1, wy0 + 7, Col::mk(44, 46, 52), 1.f);
    sf.rect(wx0, wy1 - 7, wx1, wy1, Col::mk(44, 46, 52), 1.f);
    sf.rect(wx0, wy0, wx0 + 7, wy1, Col::mk(44, 46, 52), 1.f);
    sf.rect(wx1 - 7, wy0, wx1, wy1, Col::mk(44, 46, 52), 1.f);
    sf.rect((wx0 + wx1) * 0.5f - 3, wy0, (wx0 + wx1) * 0.5f + 3, wy1, Col::mk(40, 42, 48), 1.f);
    sf.rect(wx0, wy0 + 150, wx1, wy0 + 156, Col::mk(40, 42, 48), 1.f);
    // drizzle running down the inside of the pane
    for (int i = 0; i < 22; ++i) {
        float seed = (float)i * 12.9898f;
        float x = wx0 + 12.f + std::fmod(seed * 37.f, wx1 - wx0 - 24.f);
        float f = std::fmod(t * 0.09f + (float)i * 0.17f, 1.f);
        float y = wy0 + 10.f + f * (wy1 - wy0 - 30.f);
        sf.line(V2(x, y), V2(x, y + 14.f), 1.1f, Col::mk(150, 175, 200), 0.16f);
    }
    sf.glow(V2(313, 300), 340.f, C_COLD, 0.16f, 2.6f);

    // light thrown across the floor from the window
    for (int i = 0; i < 150; ++i) {
        float f = (float)i / 150.f;
        float y = 470.f + f * 230.f;
        float spread = f * 165.f;
        sf.line(V2(wx0 - spread, y), V2(wx1 + spread, y), 1.f, C_COLD, 0.030f * (1.f - f * 0.7f));
    }
    softRect(sf, 120, 480, 560, 660, Col::mk(34, 46, 62), 0.22f, 80.f);

    // ---- upper cabinets: the thing that makes a room read as a kitchen
    {
        // a row of doors, with a faint lit lip along the bottom edge
        for (int i = 0; i < 5; ++i) {
            float x0 = 636.f + (float)i * 122.f;
            float x1 = x0 + 112.f;
            sf.rect(x0, 62.f, x1, 176.f, Col::mk(25, 27, 32), 0.92f);
            sf.line(V2(x0, 62.f), V2(x1, 62.f), 1.f, Col::mk(40, 42, 48), 0.8f);
            sf.line(V2(x1, 62.f), V2(x1, 176.f), 1.f, Col::mk(18, 19, 23), 0.9f);
            // a recessed handle, catching the window
            sf.line(V2(x0 + 26.f, 168.f), V2(x1 - 26.f, 168.f), 2.2f, Col::mk(52, 56, 64), 0.55f);
            sf.line(V2(x0 + 26.f, 166.f), V2(x1 - 26.f, 166.f), 1.f, Col::mk(96, 104, 118), 0.25f);
        }
        // the shadow the cabinets throw on the wall beneath them
        for (int i = 0; i < 18; ++i)
            sf.rect(630.f, 176.f + (float)i, 1250.f, 177.f + (float)i, Col::mk(8, 9, 12),
                    0.03f * (1.f - (float)i / 18.f));
    }

    // ---- tiled splashback behind the counter
    {
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 11; ++c) {
                float x0 = 632.f + (float)c * 56.f;
                float y0 = 300.f + (float)r * 44.f;
                // only a hairline grid: tiles read through the grout, not the faces
                sf.line(V2(x0, y0), V2(x0 + 56.f, y0), 1.f, Col::mk(44, 48, 56), 0.30f);
                sf.line(V2(x0, y0), V2(x0, y0 + 44.f), 1.f, Col::mk(44, 48, 56), 0.30f);
                // a faint specular on the tiles nearest the window
                float lit = clampf(1.f - (x0 - 632.f) / 500.f, 0.f, 1.f);
                if (lit > 0.05f)
                    sf.line(V2(x0 + 3.f, y0 + 4.f), V2(x0 + 30.f, y0 + 4.f), 1.4f,
                            Col::mk(120, 140, 164), 0.10f * lit);
            }
        }
    }

    // ---- hanging rail with two utensils: clean silhouettes, no clutter
    {
        sf.line(V2(650.f, 206.f), V2(1010.f, 206.f), 2.0f, Col::mk(48, 50, 57), 0.9f);
        sf.line(V2(650.f, 205.f), V2(1010.f, 205.f), 1.f, Col::mk(96, 100, 110), 0.22f);
        // a ladle
        sf.line(V2(742.f, 206.f), V2(742.f, 236.f), 1.6f, Col::mk(56, 58, 66), 0.85f);
        sf.disc(V2(742.f, 244.f), 10.f, Col::mk(30, 31, 37), 0.95f);
        sf.ring(V2(742.f, 244.f), 10.f, 1.2f, Col::mk(66, 70, 80), 0.6f);
        // a spatula
        sf.line(V2(812.f, 206.f), V2(812.f, 240.f), 1.6f, Col::mk(56, 58, 66), 0.85f);
        V2 blade[4] = {V2(804.f, 240.f), V2(820.f, 240.f), V2(818.f, 258.f), V2(806.f, 258.f)};
        silh(sf, blade, 4, Col::mk(38, 40, 46), 0.95f);
        // and one hook left empty, at the far end
        sf.ring(V2(986.f, 216.f), 6.f, 1.4f, Col::mk(54, 56, 64), 0.7f);
    }

    // ---- counter along the right, with a sink
    {
        softRect(sf, 600, 486, 1240, 512, Col::mk(42, 44, 50), 1.f, 2.f);
        vgradRect(sf, 620, 512, 1240, 700, Col::mk(28, 28, 32), Col::mk(18, 18, 22));
        sf.line(V2(600, 486), V2(1240, 486), 2.0f, Col::mk(74, 78, 86), 0.95f);
        sf.line(V2(600, 489), V2(1240, 489), 1.0f, Col::mk(40, 42, 48), 0.8f);
        // vertical panel lines in the cabinet
        for (int i = 0; i < 7; ++i)
            sf.line(V2(680 + i * 90.f, 512), V2(680 + i * 90.f, 700), 1.2f, Col::mk(20, 20, 24), 0.7f);
        // sink basin
        softRect(sf, 700, 470, 830, 500, Col::mk(22, 24, 28), 1.f, 3.f);
        sf.line(V2(700, 470), V2(830, 470), 1.f, Col::mk(56, 58, 64), 0.9f);
        // tap
        sf.line(V2(765, 470), V2(765, 436), 3.4f, Col::mk(72, 74, 80), 1.f);
        sf.line(V2(765, 436), V2(792, 436), 2.6f, Col::mk(72, 74, 80), 1.f);
        sf.glow(V2(792, 440), 22.f, C_COLD, 0.10f, 2.f);
    }

    // ---- the two cups on the drainer, lit from the window side
    {
        V2 c[2] = {V2(452, 452), V2(514, 456)};
        for (int k = 0; k < 2; ++k) {
            V2 p = c[k];
            // saucer
            sf.line(V2(p.x - 30, p.y + 22), V2(p.x + 30, p.y + 22), 1.6f, Col::mk(120, 122, 126), 0.7f);
            // body
            V2 body[4] = {V2(p.x - 19, p.y - 22), V2(p.x + 19, p.y - 22),
                          V2(p.x + 14, p.y + 20), V2(p.x - 14, p.y + 20)};
            silh(sf, body, 4, Col::mk(176, 176, 172), 0.30f);
            // rim catches light
            sf.line(V2(p.x - 19, p.y - 22), V2(p.x + 19, p.y - 22), 1.8f, Col::mk(214, 214, 208), 0.8f);
            sf.line(V2(p.x - 19, p.y - 22), V2(p.x - 14, p.y + 20), 1.4f, Col::mk(196, 198, 196), 0.55f);
            // handle
            sf.ring(V2(p.x + 22, p.y - 2), 9.f, 1.6f, Col::mk(186, 188, 186), 0.6f);
            // one is wet: a cold glint inside the base
            if (k == 1) {
                sf.rect(p.x - 13, p.y + 6, p.x + 13, p.y + 19, Col::mk(150, 190, 220), 0.30f);
                sf.line(V2(p.x - 8, p.y + 10), V2(p.x + 6, p.y + 10), 1.f, Col::mk(210, 235, 255), 0.5f);
            }
        }
        // drainer ridges
        for (int i = 0; i < 9; ++i)
            sf.line(V2(424 + i * 16.f, 476), V2(424 + i * 16.f, 486), 1.f, Col::mk(74, 76, 82), 0.6f);
    }

    // ---- telephone on the wall, cord pulled taut toward the window
    {
        V2 p(900, 330);
        // cord arcing to the window
        V2 prev = V2(p.x - 40, p.y + 8);
        for (int i = 1; i <= 24; ++i) {
            float f = (float)i / 24.f;
            V2 q(lerpf(p.x - 40, 480, f), p.y + 8 + std::sin(f * PI) * 130.f);
            sf.line(prev, q, 1.3f, Col::mk(34, 34, 40), 1.f);
            prev = q;
        }
        softRect(sf, p.x - 40, p.y - 26, p.x + 40, p.y + 30, Col::mk(28, 28, 34), 1.f, 2.f);
        sf.line(V2(p.x - 40, p.y + 30), V2(p.x + 40, p.y + 30), 1.2f, Col::mk(48, 48, 54), 1.f);
        // handset across the top
        sf.line(V2(p.x - 46, p.y - 32), V2(p.x + 46, p.y - 32), 7.f, Col::mk(22, 22, 28), 1.f);
        sf.disc(V2(p.x - 46, p.y - 30), 6.f, Col::mk(26, 26, 32), 1.f);
        sf.disc(V2(p.x + 46, p.y - 30), 6.f, Col::mk(26, 26, 32), 1.f);
        // dial
        sf.ring(V2(p.x, p.y + 4), 13.f, 1.4f, Col::mk(56, 56, 62), 1.f);
        for (int i = 0; i < 10; ++i) {
            float a = (float)i / 10.f * TAU;
            sf.disc(V2(p.x + std::cos(a) * 8.f, p.y + 4 + std::sin(a) * 8.f), 1.5f,
                    Col::mk(50, 50, 56), 1.f);
        }
    }

    // ---- kettle, still warm
    {
        V2 p(1000, 470);
        V2 body[5] = {V2(p.x - 34, p.y), V2(p.x - 26, p.y - 44), V2(p.x + 26, p.y - 44),
                      V2(p.x + 34, p.y), V2(p.x, p.y + 6)};
        silh(sf, body, 5, Col::mk(46, 48, 54), 1.f);
        sf.line(V2(p.x - 26, p.y - 44), V2(p.x + 26, p.y - 44), 1.6f, Col::mk(74, 76, 82), 0.9f);
        // spout
        sf.line(V2(p.x + 28, p.y - 30), V2(p.x + 52, p.y - 44), 3.f, Col::mk(52, 54, 60), 1.f);
        // handle
        sf.ring(V2(p.x - 4, p.y - 58), 20.f, 2.2f, Col::mk(50, 52, 58), 0.9f);
        // steam, faint
        for (int i = 0; i < 9; ++i) {
            float f = std::fmod(t * 0.55f + (float)i * 0.11f, 1.f);
            float x = p.x + 40 + std::sin(t * 1.1f + (float)i * 1.7f) * 11.f;
            float y = p.y - 56 - f * 96.f;
            sf.disc(V2(x, y), 4.f + f * 9.f, Col::mk(200, 210, 220), 0.045f * (1.f - f));
        }
        // a warm ember of light through the metal
        sf.glow(V2(p.x, p.y - 20), 60.f, C_WARM, 0.05f, 2.f);
    }

    // ---- the gate beyond the glass, ajar
    {
        V2 g(1120, 330);
        // dark garden band
        softRect(sf, 1040, 250, 1240, 470, Col::mk(14, 18, 26), 0.9f, 26.f);
        sf.line(V2(g.x - 60, g.y + 90), V2(g.x - 60, g.y - 40), 2.2f, Col::mk(52, 58, 68), 0.85f);
        // the gate itself, swung open
        sf.line(V2(g.x - 60, g.y - 40), V2(g.x + 10, g.y - 20), 2.0f, Col::mk(52, 58, 68), 0.85f);
        sf.line(V2(g.x - 60, g.y + 90), V2(g.x + 14, g.y + 60), 2.0f, Col::mk(52, 58, 68), 0.85f);
        for (int i = 1; i < 6; ++i) {
            float f = (float)i / 6.f;
            V2 a(lerpf(g.x - 60, g.x + 10, f), lerpf(g.y - 40, g.y - 20, f));
            V2 b(lerpf(g.x - 60, g.x + 14, f), lerpf(g.y + 90, g.y + 60, f));
            sf.line(a, b, 1.2f, Col::mk(48, 54, 64), 0.7f);
        }
        sf.glow(V2(g.x - 20, g.y + 30), 80.f, C_COLD, 0.07f, 2.2f);
    }
    (void)loops;
}

static void drawStudy(Surface& sf, float t, int loops) {
    roomShell(sf, 0, 540, 540, Col::mk(31, 29, 30), Col::mk(19, 18, 20),
              Col::mk(26, 24, 22), 420.f, 200.f);
    // a rug
    softRect(sf, 200, 560, 900, 700, Col::mk(40, 34, 32), 0.30f, 40.f);

    // ---- desk lamp: the only light, low, warm, close
    V2 lamp(420.f, 196.f);
    sf.line(V2(300, 540), V2(360, 300), 3.f, Col::mk(34, 32, 30), 1.f);
    sf.line(V2(360, 300), V2(410, 214), 3.f, Col::mk(34, 32, 30), 1.f);
    sf.glow(lamp, 340.f, C_WARM, 0.26f, 2.8f);
    sf.glow(lamp, 110.f, C_WARM, 0.42f, 2.3f);
    // shade: a cone
    V2 shade[4] = {V2(lamp.x - 46, lamp.y + 16), V2(lamp.x - 20, lamp.y - 30),
                   V2(lamp.x + 20, lamp.y - 30), V2(lamp.x + 46, lamp.y + 16)};
    silh(sf, shade, 4, Col::mk(38, 34, 28), 1.f);
    sf.line(V2(lamp.x - 20, lamp.y - 30), V2(lamp.x + 20, lamp.y - 30), 2.f, Col::mk(56, 50, 40), 0.9f);
    sf.line(V2(lamp.x - 46, lamp.y + 16), V2(lamp.x + 46, lamp.y + 16), 2.4f, C_WARM_HOT, 0.9f);
    // the cone of light thrown down onto the desk
    for (int i = 0; i < 90; ++i) {
        float f = (float)i / 90.f;
        float y = lamp.y + 20.f + f * 300.f;
        float spread = 44.f + f * 210.f;
        sf.line(V2(lamp.x - spread, y), V2(lamp.x + spread, y), 1.f, C_WARM,
                0.016f * (1.f - f * 0.55f));
    }
    // pool on the desk surface
    softRect(sf, 250, 460, 700, 560, Col::mk(64, 50, 32), 0.30f, 80.f);

    // ---- desk mass
    {
        softRect(sf, 160, 512, 780, 536, Col::mk(48, 40, 31), 1.f, 2.f);
        sf.line(V2(160, 512), V2(780, 512), 2.f, Col::mk(104, 84, 60), 0.8f);
        vgradRect(sf, 176, 536, 764, 690, Col::mk(30, 26, 22), Col::mk(17, 15, 14));
        // drawers
        for (int i = 0; i < 3; ++i) {
            float y = 546 + i * 46.f;
            sf.line(V2(190, y), V2(750, y), 1.2f, Col::mk(22, 20, 18), 0.9f);
            sf.line(V2(430, y), V2(430, y + 46), 1.2f, Col::mk(22, 20, 18), 0.7f);
            sf.disc(V2(470, y + 22), 3.f, Col::mk(90, 76, 56), 0.9f);
            sf.disc(V2(300, y + 22), 3.f, Col::mk(90, 76, 56), 0.9f);
        }
        // legs
        sf.line(V2(186, 690), V2(186, 720), 6.f, Col::mk(22, 20, 18), 1.f);
        sf.line(V2(754, 690), V2(754, 720), 6.f, Col::mk(22, 20, 18), 1.f);
    }

    // ---- photograph, propped against a book, catching the lamp
    {
        V2 p(392, 470);
        sf.rect(p.x - 68, p.y - 52, p.x + 68, p.y + 44, Col::mk(206, 198, 178), 0.36f);
        sf.line(V2(p.x - 68, p.y - 52), V2(p.x + 68, p.y - 52), 1.2f, Col::mk(236, 230, 214), 0.5f);
        // the harbour
        sf.rect(p.x - 60, p.y - 44, p.x + 60, p.y + 2, Col::mk(96, 110, 126), 0.30f);
        sf.rect(p.x - 60, p.y + 2, p.x + 60, p.y + 36, Col::mk(58, 52, 42), 0.32f);
        // two figures: one solid, one barely there
        V2 f1[4] = {V2(p.x - 26, p.y - 10), V2(p.x - 12, p.y - 10), V2(p.x - 12, p.y + 18), V2(p.x - 26, p.y + 18)};
        silh(sf, f1, 4, Col::mk(24, 22, 20), 0.75f);
        sf.disc(V2(p.x - 19, p.y - 16), 6.f, Col::mk(24, 22, 20), 0.75f);
        V2 f2[4] = {V2(p.x + 4, p.y - 8), V2(p.x + 18, p.y - 8), V2(p.x + 18, p.y + 18), V2(p.x + 4, p.y + 18)};
        silh(sf, f2, 4, Col::mk(24, 22, 20), 0.28f);
        sf.disc(V2(p.x + 11, p.y - 14), 6.f, Col::mk(24, 22, 20), 0.24f);
        // the folded corner
        V2 fold[3] = {V2(p.x + 68, p.y + 22), V2(p.x + 44, p.y + 44), V2(p.x + 68, p.y + 44)};
        silh(sf, fold, 3, Col::mk(30, 28, 24), 0.55f);
    }

    // ---- her handwriting, a single page
    {
        V2 p(596, 486);
        V2 page[4] = {V2(p.x - 74, p.y - 40), V2(p.x + 74, p.y - 46), V2(p.x + 78, p.y + 28),
                      V2(p.x - 70, p.y + 32)};
        silh(sf, page, 4, Col::mk(212, 206, 190), 0.22f);
        for (int i = 0; i < 9; ++i) {
            float y = p.y - 30 + (float)i * 7.2f;
            float w = 46.f + std::sin((float)i * 2.3f) * 18.f;
            float x0 = p.x - 58 + std::sin((float)i * 1.1f) * 5.f;
            sf.line(V2(x0, y), V2(x0 + w, y), 1.0f, Col::mk(48, 44, 40), 0.55f);
        }
        // a signature that trails off
        sf.line(V2(p.x + 6, p.y + 24), V2(p.x + 48, p.y + 22), 1.2f, Col::mk(40, 36, 34), 0.5f);
    }

    // ---- sister ruth's card
    {
        V2 p(300, 560);
        V2 card[4] = {V2(p.x - 34, p.y - 22), V2(p.x + 34, p.y - 24), V2(p.x + 36, p.y + 12),
                      V2(p.x - 32, p.y + 14)};
        silh(sf, card, 4, Col::mk(200, 204, 212), 0.20f);
        sf.line(V2(p.x - 30, p.y - 12), V2(p.x + 20, p.y - 13), 0.9f, Col::mk(40, 42, 48), 0.4f);
        sf.line(V2(p.x - 30, p.y - 2), V2(p.x + 26, p.y - 3), 0.9f, Col::mk(40, 42, 48), 0.35f);
        sf.line(V2(p.x - 30, p.y + 8), V2(p.x + 4, p.y + 8), 0.9f, Col::mk(40, 42, 48), 0.3f);
    }

    // ---- doorway to the bedroom: a tall cold rectangle, the other light source.
    // It is deliberately dim: a doorway is a hole in the room, not a blue slab.
    {
        softRect(sf, 860, 190, 1100, 600, Col::mk(24, 27, 34), 1.f, 6.f);
        vgradRect(sf, 866, 196, 1094, 596, Col::mk(24, 28, 36), Col::mk(13, 15, 19));
        // the bed is visible through it, made, with one side untouched
        vgradRect(sf, 900, 372, 1064, 470, Col::mk(30, 33, 40), Col::mk(20, 22, 27));
        sf.line(V2(900, 372), V2(1064, 372), 1.6f, Col::mk(58, 62, 72), 0.55f);
        sf.line(V2(900, 338), V2(900, 372), 2.f, Col::mk(50, 54, 62), 0.6f);
        sf.line(V2(1064, 338), V2(1064, 372), 2.f, Col::mk(50, 54, 62), 0.6f);
        V2 pil[4] = {V2(946, 344), V2(1010, 344), V2(1014, 366), V2(942, 366)};
        silh(sf, pil, 4, Col::mk(46, 50, 58), 0.7f);
        sf.glow(V2(980, 400), 240.f, C_COLD, 0.16f, 2.3f);
        sf.line(V2(860, 190), V2(860, 600), 2.f, Col::mk(44, 48, 58), 0.9f);
        sf.line(V2(1100, 190), V2(1100, 600), 2.f, Col::mk(44, 48, 58), 0.9f);
        sf.line(V2(860, 190), V2(1100, 190), 2.f, Col::mk(52, 58, 70), 0.9f);
        // light spilling onto the study floor
        for (int i = 0; i < 40; ++i) {
            float f = (float)i / 40.f;
            sf.rect(860 - f * 90.f, 600, 1100 + f * 10.f, 601.f + f * 3.f,
                    Col::mk(70, 90, 120), 0.03f * (1.f - f));
        }
        // ---- the bed: flat, made, no hollow anywhere
        {
            V2 b(984, 470);
            V2 frame[4] = {V2(b.x - 116, b.y - 30), V2(b.x + 116, b.y - 30), V2(b.x + 122, b.y + 76),
                           V2(b.x - 122, b.y + 76)};
            silh(sf, frame, 4, Col::mk(38, 42, 52), 0.85f);
            // duvet
            V2 duvet[4] = {V2(b.x - 112, b.y - 26), V2(b.x + 112, b.y - 26), V2(b.x + 118, b.y + 40),
                           V2(b.x - 118, b.y + 40)};
            silh(sf, duvet, 4, Col::mk(58, 66, 82), 0.75f);
            sf.line(V2(b.x - 112, b.y - 26), V2(b.x + 112, b.y - 26), 1.6f, Col::mk(92, 102, 122), 0.6f);
            // pillows: both plumped, neither used
            for (int k = 0; k < 2; ++k) {
                float px = b.x + (k ? 44.f : -68.f);
                V2 pil[4] = {V2(px - 26, b.y - 46), V2(px + 26, b.y - 46), V2(px + 24, b.y - 24),
                             V2(px - 24, b.y - 24)};
                silh(sf, pil, 4, Col::mk(96, 106, 126), 0.55f);
                sf.line(V2(px - 26, b.y - 46), V2(px + 26, b.y - 46), 1.2f, Col::mk(130, 142, 164), 0.5f);
            }
            // headboard
            V2 hb[4] = {V2(b.x - 126, b.y - 96), V2(b.x + 126, b.y - 96), V2(b.x + 126, b.y - 34),
                        V2(b.x - 126, b.y - 34)};
            silh(sf, hb, 4, Col::mk(32, 35, 44), 0.9f);
            sf.line(V2(b.x - 126, b.y - 96), V2(b.x + 126, b.y - 96), 1.4f, Col::mk(60, 66, 80), 0.6f);
        }
    }

    // ---- the armchair, dragged in front of the bed, with a blanket
    {
        V2 c(700, 590);
        V2 back[4] = {V2(c.x - 62, c.y - 108), V2(c.x + 62, c.y - 108), V2(c.x + 58, c.y - 12),
                      V2(c.x - 58, c.y - 12)};
        silh(sf, back, 4, Col::mk(34, 30, 28), 1.f);
        sf.ring(V2(c.x, c.y - 62), 44.f, 3.f, Col::mk(30, 27, 25), 0.9f);
        V2 seat[4] = {V2(c.x - 70, c.y - 16), V2(c.x + 70, c.y - 16), V2(c.x + 66, c.y + 30),
                      V2(c.x - 66, c.y + 30)};
        silh(sf, seat, 4, Col::mk(42, 36, 32), 1.f);
        // arms
        V2 armL[4] = {V2(c.x - 84, c.y - 56), V2(c.x - 60, c.y - 56), V2(c.x - 58, c.y + 20),
                      V2(c.x - 80, c.y + 20)};
        silh(sf, armL, 4, Col::mk(38, 33, 29), 1.f);
        V2 armR[4] = {V2(c.x + 60, c.y - 56), V2(c.x + 84, c.y - 56), V2(c.x + 80, c.y + 20),
                      V2(c.x + 58, c.y + 20)};
        silh(sf, armR, 4, Col::mk(38, 33, 29), 1.f);
        // folded blanket, sunken where a body has been sitting
        V2 bl[4] = {V2(c.x - 56, c.y - 60), V2(c.x + 56, c.y - 64), V2(c.x + 50, c.y + 6),
                    V2(c.x - 50, c.y + 8)};
        silh(sf, bl, 4, Col::mk(62, 52, 44), 0.9f);
        sf.line(V2(c.x - 56, c.y - 56), V2(c.x + 56, c.y - 58), 1.4f, Col::mk(92, 78, 64), 0.5f);
        sf.line(V2(c.x - 50, c.y - 26), V2(c.x + 52, c.y - 28), 1.2f, Col::mk(40, 34, 30), 0.6f);
        // legs
        sf.line(V2(c.x - 60, c.y + 30), V2(c.x - 64, c.y + 70), 5.f, Col::mk(24, 21, 19), 1.f);
        sf.line(V2(c.x + 60, c.y + 30), V2(c.x + 64, c.y + 70), 5.f, Col::mk(24, 21, 19), 1.f);
    }
    (void)loops;
}

static void drawGarden(Surface& sf, float t, int loops) {
    // ---- sky
    vgradRect(sf, 0, 0, 1280, 430, Col::mk(13, 17, 28), Col::mk(34, 42, 58));
    // cloud bank, lit from below by the moon
    for (int i = 0; i < 8; ++i) {
        float y = 40.f + (float)i * 30.f;
        float a = 0.09f * (1.f - (float)i / 10.f);
        softRect(sf, -120.f + (float)i * 30.f, y, 1400.f - (float)i * 22.f, y + 22.f,
                 Col::mk(56, 66, 86), a, 70.f);
    }
    // ---- the moon: low, full, and the whole reason anything is visible
    V2 moon(980.f, 210.f);
    sf.glow(moon, 420.f, Col::mk(120, 140, 172), 0.16f, 2.3f);
    sf.glow(moon, 150.f, Col::mk(180, 198, 224), 0.20f, 2.2f);
    sf.disc(moon, 34.f, Col::mk(226, 232, 240), 0.92f);
    // craters, just enough to read as a moon
    sf.disc(moon + V2(-10, -8), 7.f, Col::mk(198, 206, 218), 0.55f);
    sf.disc(moon + V2(9, 5), 5.f, Col::mk(202, 210, 220), 0.45f);
    sf.disc(moon + V2(-4, 14), 4.f, Col::mk(206, 214, 224), 0.40f);

    // ---- horizon + sea
    float hy = 336.f;
    sf.line(V2(0, hy), V2(1280, hy), 1.4f, Col::mk(96, 112, 134), 0.55f);
    vgradRect(sf, 0, hy, 1280, 470, Col::mk(24, 32, 46), Col::mk(14, 19, 28));
    // swell lines
    for (int i = 0; i < 44; ++i) {
        float y = hy + (float)i * 2.6f;
        float a = 0.10f * (1.f - (float)i / 48.f);
        float off = std::sin(t * 0.3f + (float)i * 0.55f) * 20.f;
        sf.line(V2(120 + off, y), V2(1160 - off * 0.4f, y), 0.9f, C_COLD, a);
    }
    // ---- the moon's reflection: a broken column of light, wide near the horizon
    for (int i = 0; i < 40; ++i) {
        float f = (float)i / 40.f;
        float y = hy + 4.f + f * 126.f;
        // a broken column: dashes of varying length, always centred on the moon
        float w = 10.f + f * 46.f;
        float a = 0.13f * (1.f - f * 0.92f);
        for (int d = 0; d < 5; ++d) {
            float slot = ((float)d - 2.f) / 2.f;          // -1..1
            float seg = w * 0.46f;
            float cx = moon.x + slot * w * 1.1f;
            float seed = std::sin((float)(i * 7 + d * 13) * 12.9898f) * 43758.5453f;
            float r = seed - std::floor(seed);
            if (r < 0.55f) continue;                       // gaps
            float len = seg * (0.35f + r * 0.65f);
            float jx = std::sin(t * 1.4f + (float)i * 0.9f + (float)d) * 2.5f;
            sf.line(V2(cx - len * 0.5f + jx, y), V2(cx + len * 0.5f + jx, y), 2.2f,
                    Col::mk(198, 214, 234), a * (0.45f + r * 0.5f));
        }
        if (i % 6 == 0)
            sf.glow(V2(moon.x + std::sin(f * 17.f) * w * 0.5f, y), 26.f,
                    Col::mk(180, 200, 226), a * 0.9f, 2.0f);
    }

    // ---- ground mass
    vgradRect(sf, 0, 470, 1280, 720, Col::mk(29, 34, 33), Col::mk(13, 15, 16));
    // grass texture
    for (int i = 0; i < 900; ++i) {
        float sx = (float)((i * 7919) % 1280);
        float sy = 486.f + (float)((i * 104729) % 230);
        float l = 3.f + (float)((i * 37) % 9);
        sf.line(V2(sx, sy), V2(sx + std::sin((float)i * 0.7f) * 2.f, sy - l), 0.9f,
                Col::mk(40, 48, 42), 0.30f);
    }
    // ---- the cliff: a bold dark silhouette cutting across the lower left
    {
        // draw the drop as a filled polygon first
        V2 drop[8] = {V2(620, 470), V2(430, 690), V2(0, 720), V2(0, 470), V2(240, 470), V2(240, 470),
                      V2(240, 470), V2(240, 470)};
        (void)drop;
        for (int i = 0; i < 100; ++i) {
            float f = (float)i / 100.f;
            float x = 600.f - f * 560.f;
            float y = 470.f + f * 250.f;
            sf.disc(V2(x, y), 34.f, Col::mk(9, 10, 12), 0.16f);
        }
        // ragged edge, lit on top
        V2 prev(660, 470);
        for (int i = 0; i <= 70; ++i) {
            float f = (float)i / 70.f;
            float x = 660.f - f * 620.f;
            float y = 470.f + std::sin(f * 7.f) * 4.f + f * f * 190.f;
            sf.line(prev, V2(x, y), 2.2f, Col::mk(62, 70, 68), 0.7f);
            // moonlit rim on the very edge
            sf.line(prev + V2(0, -1), V2(x, y - 1), 0.9f, Col::mk(126, 140, 146), 0.28f);
            prev = V2(x, y);
        }
    }
    // ---- mud path going down toward the water
    for (int i = 0; i < 80; ++i) {
        float f = (float)i / 80.f;
        float x = 760.f - f * 380.f;
        float y = 486.f + f * 180.f;
        sf.disc(V2(x, y), 34.f - f * 14.f, Col::mk(38, 34, 28), 0.16f);
    }
    // puddles catching the moon
    for (int i = 0; i < 5; ++i) {
        float px = 700.f - (float)i * 46.f;
        float py = 500.f + (float)i * 22.f;
        sf.disc(V2(px, py), 22.f - (float)i * 2.f, Col::mk(58, 72, 92), 0.22f);
        sf.line(V2(px - 14, py - 2), V2(px + 10, py - 3), 1.f, Col::mk(170, 190, 214), 0.20f);
    }
    // ---- one set of footprints, going down
    for (int i = 0; i < 11; ++i) {
        float f = (float)i / 11.f;
        float x = 726.f - f * 250.f;
        float y = 502.f + f * 150.f;
        sf.line(V2(x, y), V2(x + 7.f, y + 12.f), 2.8f, Col::mk(58, 54, 46), 0.42f);
        sf.line(V2(x + 12, y + 17), V2(x + 19.f, y + 29.f), 2.8f, Col::mk(58, 54, 46), 0.42f);
    }

    // ---- rain, brighter here than indoors
    for (int i = 0; i < 220; ++i) {
        const RainDrop& d = rainRef().d[i];
        float rnA = d.alpha * 2.2f;
        sf.line(V2(d.x, d.y), V2(d.x - d.len * 0.16f, d.y + d.len), 0.9f, C_RAIN, rnA);
    }

    // ---- bench, facing the water
    {
        V2 b(430, 524);
        V2 back[4] = {V2(b.x - 108, b.y - 52), V2(b.x + 108, b.y - 52), V2(b.x + 108, b.y - 36),
                      V2(b.x - 108, b.y - 36)};
        silh(sf, back, 4, Col::mk(46, 40, 33), 1.f);
        V2 seat[4] = {V2(b.x - 112, b.y - 10), V2(b.x + 112, b.y - 10), V2(b.x + 112, b.y + 8),
                      V2(b.x - 112, b.y + 8)};
        silh(sf, seat, 4, Col::mk(58, 50, 40), 1.f);
        sf.line(V2(b.x - 112, b.y - 10), V2(b.x + 112, b.y - 10), 1.8f, Col::mk(104, 90, 70), 0.9f);
        sf.line(V2(b.x - 108, b.y - 52), V2(b.x + 108, b.y - 52), 1.4f, Col::mk(88, 76, 60), 0.8f);
        for (int i = 0; i < 5; ++i)
            sf.line(V2(b.x - 100 + i * 50.f, b.y - 36), V2(b.x - 100 + i * 50.f, b.y - 10), 2.2f,
                    Col::mk(36, 31, 25), 0.85f);
        sf.line(V2(b.x - 92, b.y + 8), V2(b.x - 92, b.y + 62), 5.f, Col::mk(32, 28, 23), 1.f);
        sf.line(V2(b.x + 92, b.y + 8), V2(b.x + 92, b.y + 62), 5.f, Col::mk(32, 28, 23), 1.f);
        // wet sheen on the seat
        sf.line(V2(b.x - 100, b.y - 8), V2(b.x + 60, b.y - 8), 1.f, Col::mk(150, 166, 186), 0.16f);
        sf.glow(V2(b.x, b.y - 24), 130.f, Col::mk(90, 110, 140), 0.05f, 2.f);
    }

    // ---- the stone, foreground left
    {
        V2 st(196, 572);
        V2 slab[7] = {V2(st.x - 34, st.y + 26), V2(st.x - 31, st.y - 104), V2(st.x - 16, st.y - 134),
                      V2(st.x + 12, st.y - 130), V2(st.x + 28, st.y - 98), V2(st.x + 33, st.y + 26),
                      V2(st.x - 2, st.y + 30)};
        silh(sf, slab, 7, Col::mk(56, 58, 58), 1.f);
        // moonlit top edge
        sf.line(V2(st.x - 31, st.y - 104), V2(st.x - 16, st.y - 134), 2.2f, Col::mk(128, 132, 134), 0.9f);
        sf.line(V2(st.x - 16, st.y - 134), V2(st.x + 12, st.y - 130), 2.2f, Col::mk(128, 132, 134), 0.9f);
        sf.line(V2(st.x + 12, st.y - 130), V2(st.x + 28, st.y - 98), 1.8f, Col::mk(104, 108, 110), 0.7f);
        // the dark side
        sf.line(V2(st.x - 31, st.y - 100), V2(st.x - 33, st.y + 22), 2.f, Col::mk(34, 36, 38), 0.8f);
        // moss
        for (int i = 0; i < 26; ++i)
            sf.disc(V2(st.x + 30 - (float)i * 2.2f, st.y - 44 + std::sin((float)i * 0.8f) * 6.f),
                    2.8f, Col::mk(40, 52, 38), 0.55f);
        // incised letters, unreadable
        for (int i = 0; i < 5; ++i) {
            float y = st.y - 96 + (float)i * 17.f;
            sf.line(V2(st.x - 16, y), V2(st.x + 14, y), 1.2f, Col::mk(32, 34, 34), 0.9f);
        }
        // grass at the base
        for (int i = 0; i < 52; ++i) {
            float x = st.x - 56 + (float)i * 2.4f;
            float h = 7.f + std::sin((float)i * 1.6f) * 6.f;
            sf.line(V2(x, st.y + 28), V2(x + std::sin((float)i) * 3.f, st.y + 28 - h), 1.f,
                    Col::mk(38, 48, 38), 0.65f);
        }
    }
    (void)loops;
}

// ------------------------------------------------------------------ grade
// Final colour grade: lift the blacks out of pure black, push a little blue into the
// shadows and warmth into the highlights, add a gentle S-curve. This single pass is
// most of the difference between "engine output" and "looks composed".
inline void gradeFrame(Surface& sf, float lift = 0.045f, float contrast = 1.10f,
                       float shadowTint = 0.55f, float grain = 0.012f, uint32_t seed = 1) {
    static uint8_t lutR[256], lutG[256], lutB[256];
    static bool built = false;
    static float lp = -1.f, lc = -1.f;
    if (!built || lp != lift || lc != contrast) {
        for (int i = 0; i < 256; ++i) {
            float v = (float)i / 255.f;
            v = v * (1.f - lift) + lift * (0.35f + v * 0.65f);
            v = clampf((v - 0.5f) * contrast + 0.5f, 0.f, 1.f);
            v = std::pow(v, 0.96f);
            // shadow lift colour: slate blue; highlight: warm
            float shadow = 1.f - clampf(v * 1.6f, 0.f, 1.f);
            auto chan = [&](float base, float tint) {
                float c = base * (1.f - shadow * (1.f - tint) * shadowTint * 0.5f);
                return (uint8_t)clampf(c * 255.f + 0.5f, 0.f, 255.f);
            };
            lutR[i] = chan(v, 0.86f);
            lutG[i] = chan(v, 0.94f);
            lutB[i] = chan(v, 1.10f);
        }
        built = true;
        lp = lift; lc = contrast;
    }
    for (int y = 0; y < sf.h; ++y) {
        for (int x = 0; x < sf.w; ++x) {
            uint32_t& d = sf.px[(size_t)y * sf.w + x];
            int r = (int)(d & 255), g = (int)((d >> 8) & 255), b = (int)((d >> 16) & 255);
            r = lutR[r]; g = lutG[g]; b = lutB[b];
            if (grain > 0.f) {
                uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 2246822519u;
                h = (h ^ (h >> 13)) * 1274126177u;
                int n = (int)((h >> 24) & 15) - 8;
                float gm = (float)n * grain;
                r = (int)clampf((float)r + gm, 0.f, 255.f);
                g = (int)clampf((float)g + gm, 0.f, 255.f);
                b = (int)clampf((float)b + gm, 0.f, 255.f);
            }
            d = 0xFF000000u | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
        }
    }
}

static void drawRoomScene(Surface& sf, int room, float t, int loops) {
    switch (room) {
        case R_HALL: drawHall(sf, t, loops); break;
        case R_KITCHEN: drawKitchen(sf, t, loops); break;
        case R_STUDY: drawStudy(sf, t, loops); break;
        case R_GARDEN: drawGarden(sf, t, loops); break;
        default: break;
    }
}

} // namespace wr
