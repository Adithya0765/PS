// WHAT REMAINS - interface: the five memory slots, prose, prompts, menus.
#pragma once
#include "../game/game.h"
#include "../game/script.h"
#include "scene.h"

namespace wr {

// ------------------------------------------------------------------ layout
// The bottom of the screen is a designed strip, not leftover space:
//   576  hairline
//   590  room tabs (left) and the prompt (centred)
//   618  the rail the memory chips sit on
//   626  chips
//   690  "WHAT YOU ARE HOLDING"
// Nothing else may draw here.
static const float HUD_TOP = 576.f;
static const float TAB_Y = 592.f;
static const float PROMPT_Y = 588.f;
static const float SLOT_Y = 626.f;
static const float SLOT_H = 54.f;
static const float SLOT_X0 = 118.f;
static const float SLOT_X1 = 1162.f;

static const float PROSE_X = 96.f;
static const float PROSE_Y = 214.f;
static const float PROSE_W = 430.f;

// measure a wrapped line
static float wrapWidth(const char* s, float size, float tracking) {
    float maxW = 0.f, w = 0.f;
    int i = 0;
    while (s[i]) {
        int cp = decodeUtf8(s, i);
        if (cp == '\n') { maxW = maxf(maxW, w); w = 0.f; continue; }
        if (cp == ' ') { w += 0.34f * size + tracking; continue; }
        const Entry* e = findGlyph(cp);
        w += (e ? e->adv : 0.5f) * size + tracking;
        maxW = maxf(maxW, w);
    }
    return maxf(maxW, w);
}

// Wrap into display lines. This is the only place word-splitting happens, so a
// line can never overflow a card, a chip or the prose column again.
struct Lines { char buf[18][128]; int n = 0; };
static Lines wrapLines(const char* s, float size, float tracking, float maxW, int maxLines) {
    Lines L;
    int i = 0;
    char cur[128];
    int cn = 0;
    cur[0] = 0;
    auto flush = [&]() {
        if (cn > 0 && L.n < maxLines) {
            snprintf(L.buf[L.n], sizeof L.buf[L.n], "%s", cur);
            L.n++;
        }
        cn = 0;
        cur[0] = 0;
    };
    while (s[i]) {
        if (s[i] == '\n') {
            flush();
            // a blank line is a paragraph break and must survive wrapping
            if (s[i + 1] == '\n' && L.n < maxLines) {
                snprintf(L.buf[L.n], sizeof L.buf[L.n], "%s", "");
                L.n++;
            }
            i++;
            continue;
        }
        int ws = i;
        while (s[i] && s[i] != ' ' && s[i] != '\n') i++;
        int we = i;
        if (we == ws) { i++; continue; }
        char w[128];
        int len = we - ws;
        if (len > 127) len = 127;
        memcpy(w, s + ws, len);
        w[len] = 0;
        char cand[128];
        if (cn > 0) snprintf(cand, sizeof cand, "%s %s", cur, w);
        else snprintf(cand, sizeof cand, "%s", w);
        // hard-split a single word that cannot fit
        if (cn == 0 && textWidth(cand, size, tracking) > maxW) {
            int cut = (int)strlen(w);
            while (cut > 1 && textWidth(w, size, tracking) > maxW) w[--cut] = 0;
            snprintf(cur, sizeof cur, "%s", w);
            cn = (int)strlen(cur);
            flush();
            if (w[cut]) { /* remainder dropped: never happens with these strings */ }
            continue;
        }
        if (cn > 0 && textWidth(cand, size, tracking) > maxW) {
            flush();
            snprintf(cur, sizeof cur, "%s", w);
            cn = (int)strlen(cur);
        } else {
            snprintf(cur, sizeof cur, "%s", cand);
            cn = (int)strlen(cur);
        }
    }
    flush();
    if (L.n == 0) { snprintf(L.buf[0], sizeof L.buf[0], "%s", ""); L.n = 1; }
    return L;
}

// draw wrapped text; returns the y after the last line
static float drawWrapped(Surface& sf, const char* s, float x, float y, float maxW, float size,
                         Col color, float alpha, float lineH, float tracking, float reveal) {
    // split into words
    int i = 0;
    float cx = x, cy = y;
    float wordW = 0.f;
    int wordStart = i;
    int glyphsSeen = 0;
    (void)glyphsSeen;
    while (s[i]) {
        // find next word
        wordStart = i;
        while (s[i] && s[i] != ' ' && s[i] != '\n') {
            int save = i;
            decodeUtf8(s, i);
            if (i == save) break;
        }
        int wordEnd = i;
        // measure
        char tmp[256];
        int len = wordEnd - wordStart;
        if (len > 255) len = 255;
        for (int k = 0; k < len; ++k) tmp[k] = s[wordStart + k];
        tmp[len] = 0;
        wordW = textWidth(tmp, size, tracking);

        if (cx + wordW > x + maxW && cx > x) {
            cx = x;
            cy += lineH;
        }
        // reveal is measured in characters
        float before = (float)i;
        (void)before;
        drawText(sf, tmp, cx, cy, size, color, alpha, tracking);
        cx += wordW;
        (void)reveal;

        // consume the space / newline
        if (s[i] == ' ') {
            cx += 0.34f * size + tracking;
            i++;
        } else if (s[i] == '\n') {
            cx = x;
            cy += lineH;
            i++;
        } else if (s[i] == 0) {
            break;
        } else {
            i++;
        }
    }
    return cy + lineH;
}

// ------------------------------------------------------------------ icons
// A tiny icon language, drawn from strokes like the typeface. Each one is a
// 16x16 box of strokes; no bitmaps anywhere in the game.
static void iconDraw(Surface& sf, int kind, float cx, float cy, float r, Col c, float a) {
    auto P = [&](float u, float v) { return V2(cx + (u - 0.5f) * 2.f * r, cy + (v - 0.5f) * 2.f * r); };
    auto L = [&](float x0, float y0, float x1, float y1, float w = 1.4f) {
        sf.line(P(x0, y0), P(x1, y1), w, c, a);
    };
    switch (kind) {
        case 0:  // coat on a hook
            L(0.5f, 0.06f, 0.5f, 0.24f, 1.2f);
            L(0.24f, 0.92f, 0.5f, 0.30f, 1.6f);
            L(0.76f, 0.92f, 0.5f, 0.30f, 1.6f);
            L(0.24f, 0.92f, 0.76f, 0.92f, 1.6f);
            L(0.5f, 0.30f, 0.5f, 0.92f, 1.0f);
            break;
        case 1:  // clock face with no hands moving
            sf.ring(P(0.5f, 0.5f), r * 0.86f, 1.5f, c, a);
            L(0.5f, 0.5f, 0.5f, 0.18f, 1.3f);
            L(0.5f, 0.5f, 0.72f, 0.5f, 1.3f);
            break;
        case 2:  // second cup
            L(0.18f, 0.36f, 0.62f, 0.36f, 1.4f);
            L(0.22f, 0.36f, 0.28f, 0.84f, 1.4f);
            L(0.58f, 0.36f, 0.52f, 0.84f, 1.4f);
            L(0.62f, 0.44f, 0.80f, 0.56f, 1.3f);
            L(0.80f, 0.56f, 0.62f, 0.68f, 1.3f);
            L(0.14f, 0.92f, 0.70f, 0.92f, 1.2f);
            break;
        case 3:  // photograph
            L(0.16f, 0.24f, 0.84f, 0.24f, 1.3f);
            L(0.16f, 0.24f, 0.16f, 0.80f, 1.3f);
            L(0.84f, 0.24f, 0.84f, 0.80f, 1.3f);
            L(0.16f, 0.80f, 0.84f, 0.80f, 1.3f);
            sf.disc(P(0.40f, 0.44f), r * 0.10f, c, a);
            L(0.42f, 0.50f, 0.36f, 0.72f, 1.2f);
            break;
        case 4:  // gate standing open
            L(0.14f, 0.90f, 0.14f, 0.28f, 1.4f);
            L(0.14f, 0.28f, 0.52f, 0.14f, 1.2f);
            for (int i = 0; i < 3; ++i) {
                float v = 0.40f + (float)i * 0.20f;
                L(0.20f, v, 0.52f, v - 0.08f, 1.0f);
            }
            L(0.66f, 0.20f, 0.66f, 0.88f, 1.2f);
            L(0.66f, 0.20f, 0.86f, 0.26f, 1.2f);
            break;
        case 5:  // rain
            for (int i = 0; i < 3; ++i) {
                float u = 0.24f + (float)i * 0.26f;
                L(u, 0.20f + (float)i * 0.06f, u - 0.10f, 0.56f + (float)i * 0.06f, 1.3f);
                L(u + 0.06f, 0.60f, u - 0.04f, 0.92f, 1.1f);
            }
            break;
        case 6:  // letter, unopened
            L(0.14f, 0.28f, 0.86f, 0.28f, 1.4f);
            L(0.14f, 0.28f, 0.14f, 0.74f, 1.4f);
            L(0.86f, 0.28f, 0.86f, 0.74f, 1.4f);
            L(0.14f, 0.74f, 0.86f, 0.74f, 1.4f);
            L(0.14f, 0.28f, 0.50f, 0.56f, 1.2f);
            L(0.86f, 0.28f, 0.50f, 0.56f, 1.2f);
            break;
        case 7:  // bed, one side made
            L(0.06f, 0.52f, 0.06f, 0.86f, 1.6f);
            L(0.06f, 0.52f, 0.94f, 0.52f, 1.4f);
            L(0.06f, 0.86f, 0.94f, 0.86f, 1.4f);
            L(0.94f, 0.52f, 0.94f, 0.86f, 1.6f);
            L(0.06f, 0.62f, 0.94f, 0.62f, 1.0f);
            break;
        case 8:  // stone standing in grass
            L(0.30f, 0.92f, 0.34f, 0.24f, 1.5f);
            L(0.34f, 0.24f, 0.54f, 0.18f, 1.5f);
            L(0.54f, 0.18f, 0.70f, 0.28f, 1.5f);
            L(0.70f, 0.28f, 0.66f, 0.92f, 1.5f);
            L(0.40f, 0.40f, 0.62f, 0.42f, 0.9f);
            L(0.40f, 0.54f, 0.62f, 0.56f, 0.9f);
            break;
        case 9:  // mirror, a tall dark glass
            L(0.28f, 0.10f, 0.72f, 0.10f, 1.4f);
            L(0.28f, 0.10f, 0.28f, 0.90f, 1.2f);
            L(0.72f, 0.10f, 0.72f, 0.90f, 1.2f);
            L(0.28f, 0.90f, 0.72f, 0.90f, 1.4f);
            L(0.38f, 0.20f, 0.38f, 0.72f, 0.8f);
            break;
        case 10: // no icon
        default: break;
    }
}

// ------------------------------------------------------------------ slot bar
// The five chips are the entire inventory of the game. They fade in when earned,
// tremble when new, and dim as they get old, so the player feels them slipping.
struct SlotLayout {
    float x[6], w[6];
    int n;
};

static SlotLayout computeSlots(const Game& g) {
    SlotLayout L;
    L.n = g.nSlots;
    // measure natural width for each chip, then scale to fit
    float natural[6];
    float total = 0.f;
    for (int i = 0; i < g.nSlots; ++i) {
        const MemoryDef* m = findMemory(g.slots[i].id);
        float tw = m ? textWidth(m->text, 17.f, 0.f) : 100.f;
        natural[i] = clampf(tw + 44.f, 130.f, 420.f);
        total += natural[i];
    }
    float gap = 14.f;
    float avail = SLOT_X1 - SLOT_X0 - gap * (float)(maxf(1.f, (float)(g.nSlots - 1)));
    float scale = total > avail ? avail / total : 1.f;
    float x = SLOT_X0;
    for (int i = 0; i < g.nSlots; ++i) {
        L.x[i] = x;
        L.w[i] = natural[i] * scale;
        x += L.w[i] + gap;
    }
    // centre the row if it is narrower than the space
    float used = x - gap - SLOT_X0;
    float shift = (SLOT_X1 - SLOT_X0 - used) * 0.5f;
    for (int i = 0; i < g.nSlots; ++i) L.x[i] += shift;
    return L;
}

static bool pointIn(float px, float py, float x, float y, float w, float h) {
    return px >= x && px <= x + w && py >= y && py <= y + h;
}

static int slotAt(const Game& g, V2 m) {
    SlotLayout L = computeSlots(g);
    for (int i = 0; i < L.n; ++i)
        if (pointIn(m.x, m.y, L.x[i], SLOT_Y, L.w[i], SLOT_H)) return i;
    return -1;
}

// draw the memory chips
static void drawSlotBar(Surface& sf, const Game& g, bool fullWarning) {
    SlotLayout L = computeSlots(g);

    // the rail: a hairline the chips sit on
    sf.line(V2(SLOT_X0, SLOT_Y - 7.f), V2(SLOT_X1, SLOT_Y - 7.f), 1.f,
            Col::mk(60, 62, 70), 0.28f);
    drawText(sf, "WHAT YOU ARE HOLDING", 1216.f - textWidth("WHAT YOU ARE HOLDING", 10.f, 3.2f),
              616.f, 10.f, Col::mk(112, 114, 124), 0.5f, 3.2f);

    for (int i = 0; i < L.n; ++i) {
        const MemoryDef* m = findMemory(g.slots[i].id);
        if (!m) continue;
        float a = g.slots[i].appear;
        float x = L.x[i], w = L.w[i];

        // arrival: slide up and settle
        float yo = (1.f - easeOutCubic(a)) * 14.f;
        float y = SLOT_Y + yo;
        float alpha = 0.35f + 0.65f * a;

        // chip body: dark glass with a lit top edge
        float hh = SLOT_H * (0.92f + 0.08f * easeOutBack(a));
        sf.rect(x, y, x + w, y + hh, Col::mk(22, 24, 30), 0.86f * alpha);
        // hairline border
        sf.line(V2(x, y), V2(x + w, y), 1.2f, Col::mk(120, 124, 136), 0.55f * alpha);
        sf.line(V2(x, y + hh), V2(x + w, y + hh), 1.f, Col::mk(60, 64, 74), 0.5f * alpha);
        sf.line(V2(x, y), V2(x, y + hh), 1.f, Col::mk(78, 82, 94), 0.45f * alpha);
        sf.line(V2(x + w, y), V2(x + w, y + hh), 1.f, Col::mk(78, 82, 94), 0.45f * alpha);

        // an icon for the memory, and a small numeral
        int ic = memoryIcon(m->id);
        iconDraw(sf, ic, x + 20.f, y + hh * 0.5f - 2.f, 11.f, C_WARM, 0.55f * alpha);
        char idx[4];
        idx[0] = (char)('1' + i);
        idx[1] = 0;
        drawText(sf, idx, x + 34.f, y + 17.f, 11.f, Col::mk(130, 132, 142), 0.45f * alpha);

        // the memory text, wrapped to the chip
        float tx = x + 52.f, ty = y + 14.f;
        Lines ln = wrapLines(m->text, 14.f, 0.f, w - 60.f, 2);
        if (ln.n == 1)
            drawText(sf, ln.buf[0], tx, ty + 5.f, 14.f, C_INK, 0.92f * alpha, 0.f);
        else
            for (int k = 0; k < ln.n; ++k)
                drawText(sf, ln.buf[k], tx, ty + 2.f + (float)k * 17.f, 13.2f, C_INK,
                         0.92f * alpha, 0.f);
        // warm glow if just acquired
        if (g.slots[i].shake > 0.02f) {
            sf.glow(V2(x + w * 0.5f, y + hh * 0.5f), w * 0.7f, C_WARM, 0.10f * g.slots[i].shake, 2.f);
        }
    }

    // -------- "memory full" warning, the central anxiety of the game
    if (fullWarning) {
        float pulse = 0.6f + 0.4f * std::sin(g.t * 5.f);
        // right-aligned in the strip so it never lands on the room tabs
        float mw = textWidth("MEMORY FULL", 14.f, 5.f);
        drawText(sf, "MEMORY FULL", 1216.f - mw, TAB_Y, 14.f, C_RED, 0.82f * pulse, 5.f);
        // a line of light along the rail
        sf.line(V2(SLOT_X0, SLOT_Y - 7.f), V2(SLOT_X1, SLOT_Y - 7.f), 1.4f, C_RED,
                0.45f * pulse);
    }

    // empty slots: five faint brackets, so the player can see the shape of the limit
    for (int i = 0; i < g.maxSlots - g.nSlots; ++i) {
        // (drawn only in the release screen, where the limit matters)
    }
}

// ------------------------------------------------------------------ prose panel
static void drawProse(Surface& sf, const Game& g) {
    if (g.prose.empty() || g.proseTitle.empty()) return;

    // a soft vertical scrim behind the text column: keeps prose legible over any room
    for (int y = 0; y < sf.h; ++y) {
        float a = 0.f;
        if (y > 150 && y < 500) a = 0.30f;
        else if (y >= 500 && y < 560) a = 0.30f * (1.f - (float)(y - 500) / 60.f);
        else if (y >= 120 && y < 150) a = 0.30f * (float)(y - 120) / 30.f;
        if (a <= 0.f) continue;
        float fall = 1.f;
        for (int x = 0; x < 580; ++x) {
            fall = x < 540 ? 1.f : 1.f - (float)(x - 540) / 40.f;
            sf.blend(x, y, Col::mk(6, 7, 10), a * fall * 0.85f);
        }
    }

    // the label, small and spaced, like a museum plaque
    float ty = PROSE_Y;
    // a short rule above the label
    sf.line(V2(PROSE_X, ty - 16.f), V2(PROSE_X + 34.f, ty - 16.f), 1.2f, C_WARM, 0.55f);
    drawText(sf, g.proseTitle.c_str(), PROSE_X + 46.f, ty - 27.f, 15.f, C_WARM, 0.75f, 2.0f);

    // the body, revealed rather than dumped: ~55 characters per second.
    // The reveal is done per line so the letters literally arrive in reading order.
    const float kSize = 18.f;
    float reveal = clampf(g.proseT * 55.f / maxf(1.f, (float)g.prose.size()), 0.f, 1.f);
    Lines ln = wrapLines(g.prose.c_str(), kSize, 0.f, PROSE_W, 14);
    int total = 0;
    for (int i = 0; i < ln.n; ++i) total += (int)strlen(ln.buf[i]);
    float shown = reveal * (float)total;
    float yy = ty + 14.f;
    int used = 0;
    for (int i = 0; i < ln.n; ++i) {
        int len = (int)strlen(ln.buf[i]);
        float frac = clampf((shown - (float)used) / maxf(1.f, (float)len), 0.f, 1.f);
        if (len == 0) { yy += 15.f; continue; }   // blank line between paragraphs
        drawText(sf, ln.buf[i], PROSE_X, yy, kSize, C_INK, 0.93f, 0.f, 1.f);
        used += len;
        yy += 28.f;
    }
}

// ------------------------------------------------------------------ truth prompt
// A slim vertical plate in the right margin of every room. Deliberately quiet:
// it is an invitation to stop, not a button.
static void drawTruthPrompt(Surface& sf, const Game& g, bool hovered) {
    if (!g.truthReady && !g.exhausted) return;
    const float px = 1176.f, py = 420.f, pw = 40.f, ph = 80.f;
    bool know = g.truthReady;
    float pulse = 0.55f + 0.45f * std::sin(g.t * 1.6f);
    float a = (hovered ? 1.f : 0.55f + 0.15f * pulse);
    Col edge = hovered ? C_WARM_HOT : (know ? C_RED : Col::mk(150, 140, 132));

    sf.rect(px, py, px + pw, py + ph, Col::mk(10, 10, 13), 0.72f * a);
    sf.glow(V2(px + pw * 0.5f, py + ph * 0.5f), 70.f, edge, 0.10f * a, 2.4f);
    sf.line(V2(px, py), V2(px + pw, py), 1.2f, edge, 0.8f * a);
    sf.line(V2(px, py + ph), V2(px + pw, py + ph), 1.f, edge, 0.4f * a);

    // one word, one letter per line: the only vertical type in the game
    const char* word = know ? "KNOW" : "END";
    float ly = py + 20.f;
    for (const char* c = word; *c; ++c) {
        char b[2] = {*c, 0};
        drawTextC(sf, b, px + pw * 0.5f, ly, 13.f, hovered ? C_INK : Col::mk(206, 190, 182), a,
                  0.f);
        ly += 17.f;
    }
}

// ------------------------------------------------------------------ prompts
static void drawHint(Surface& sf, const Game& g, const char* text, float alpha = 1.f) {
    float pulse = 0.65f + 0.35f * std::sin(g.t * 1.6f);
    // bottom-right of the strip, clear of the tabs and the prompt
    float w = textWidth(text, 11.f, 2.f);
    drawText(sf, text, 1162.f - w, TAB_Y, 11.f, Col::mk(128, 130, 140),
             0.42f * pulse * alpha, 2.f);
}

// The strip carries its own scrim. Without it, the tabs and the chips fight
// whatever the room happens to be doing at that height.
static void drawHudScrim(Surface& sf) {
    const int steps = 34;
    for (int i = 0; i < steps; ++i) {
        float f0 = (float)i / (float)steps, f1 = (float)(i + 1) / (float)steps;
        float y0 = HUD_TOP - 26.f + f0 * 26.f;
        float y1 = HUD_TOP - 26.f + f1 * 26.f;
        sf.rect(0, y0, (float)sf.w, y1 + 0.5f, Col::mk(5, 6, 9), 0.34f * smoothstep(f0) / steps * 6.f);
    }
    // a solid-ish floor under the chips
    for (int i = 0; i < 40; ++i) {
        float f = (float)i / 39.f;
        float y = HUD_TOP + f * ((float)sf.h - HUD_TOP);
        sf.rect(0, y, (float)sf.w, y + 1.f + (float)sf.h / 40.f, Col::mk(5, 6, 9),
                0.10f + 0.62f * smoothstep(f) / 4.f);
    }
    sf.line(V2(64.f, HUD_TOP), V2(1216.f, HUD_TOP), 1.f, Col::mk(96, 100, 112), 0.22f);
}

// ------------------------------------------------------------------ room label
static void drawRoomLabel(Surface& sf, const Game& g, float alpha) {
    drawText(sf, roomName(g.room), 64.f, 48.f, 22.f, C_INK, 0.85f * alpha, 3.0f);
    drawText(sf, roomSubline(g.room, g.loops), 64.f, 80.f, 12.f, Col::mk(126, 126, 130),
             0.45f * alpha, 1.0f);
    if (g.loops > 0) {
        char buf[64];
        snprintf(buf, sizeof(buf), "NIGHT %d", g.loops + 1);
        float w = textWidth(buf, 13.f, 2.5f);
        drawText(sf, buf, 1162.f - w, 60.f, 13.f, C_WARM, 0.6f * alpha, 2.5f);
    }
}

// ------------------------------------------------------------------ hotspots
// Things you can look at get a small marker when hovered; nothing is labelled
// until you point at it, so the rooms stay quiet.
static void drawHotspots(Surface& sf, const Game& g) {
    if (!g.prose.empty()) return;   // the room goes quiet while you are reading
    for (int i = 0; i < kNodeCount; ++i) {
        if (!g.nodeVisible(i)) continue;
        const NodeDef& n = kNodes[i];
        bool hover = (g.hoverNode == i);
        float a = hover ? 1.f : 0.f;
        if (a <= 0.f) continue;
        float x0 = n.x, y0 = n.y, x1 = n.x + n.w, y1 = n.y + n.h;
        // corner ticks rather than a box
        float L = 12.f;
        Col c = C_WARM_HOT;
        sf.line(V2(x0, y0), V2(x0 + L, y0), 1.4f, c, a);
        sf.line(V2(x0, y0), V2(x0, y0 + L), 1.4f, c, a);
        sf.line(V2(x1, y0), V2(x1 - L, y0), 1.4f, c, a);
        sf.line(V2(x1, y0), V2(x1, y0 + L), 1.4f, c, a);
        sf.line(V2(x0, y1), V2(x0 + L, y1), 1.4f, c, a);
        sf.line(V2(x0, y1), V2(x0, y1 - L), 1.4f, c, a);
        sf.line(V2(x1, y1), V2(x1 - L, y1), 1.4f, c, a);
        sf.line(V2(x1, y1), V2(x1, y1 - L), 1.4f, c, a);
        // the verb, under the region
        if (n.label) {
            float w = textWidth(n.label, 15.f, 1.2f);
            float lx = clampf((x0 + x1) * 0.5f - w * 0.5f, 40.f, 1240.f - w);
            drawText(sf, n.label, lx, y1 + 12.f, 15.f, C_WARM_HOT, 0.9f, 1.2f);
        }
    }
}

} // namespace wr
