// WHAT REMAINS - interface: the five memory slots, prose, prompts, menus.
#pragma once
#include "../game/game.h"
#include "../game/script.h"
#include "scene.h"

namespace wr {

// ------------------------------------------------------------------ layout
static const float SLOT_Y = 626.f;
static const float SLOT_H = 54.f;
static const float SLOT_X0 = 118.f;
static const float SLOT_X1 = 1162.f;

static const float PROSE_X = 64.f;
static const float PROSE_Y = 214.f;
static const float PROSE_W = 430.f;

// measure a wrapped line
static float wrapWidth(const char* s, float size, float tracking) {
    float maxW = 0.f, w = 0.f;
    int i = 0;
    while (s[i]) {
        int cp = decodeUtf8(s, i);
        if (cp == '\n') { maxW = maxf(maxW, w); w = 0.f; continue; }
        if (cp == ' ') { w += 0.30f * size + tracking; continue; }
        const Entry* e = findGlyph(cp);
        w += (e ? e->adv : 0.5f) * size + tracking;
        maxW = maxf(maxW, w);
    }
    return maxf(maxW, w);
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
            cx += 0.30f * size + tracking;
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
    sf.line(V2(SLOT_X0, SLOT_Y - 20.f), V2(SLOT_X1, SLOT_Y - 20.f), 1.f,
            Col::mk(60, 62, 70), 0.35f);
    drawTextC(sf, "WHAT YOU ARE HOLDING", (SLOT_X0 + SLOT_X1) * 0.5f, 676.f, 11.f,
              Col::mk(112, 114, 124), 0.5f, 3.0f);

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

        // a small numeral, so the player can talk about "the third one"
        char idx[4];
        idx[0] = (char)('1' + i);
        idx[1] = 0;
        drawText(sf, idx, x + 12.f, y + 16.f, 15.f, Col::mk(150, 152, 160), 0.5f * alpha);

        // the memory text, wrapped to two lines if needed
        float tx = x + 30.f, ty = y + 14.f;
        float maxW = w - 42.f;
        float tw = textWidth(m->text, 17.f, 0.f);
        if (tw <= maxW) {
            drawText(sf, m->text, tx, ty + 6.f, 17.f, C_INK, 0.92f * alpha, 0.f);
        } else {
            // split at the middle space
            const char* s = m->text;
            int n = (int)strlen(s);
            int best = -1, bestD = 9999;
            for (int k = 1; k < n; ++k)
                if (s[k] == ' ') {
                    int d = std::abs(k - n / 2);
                    if (d < bestD) { bestD = d; best = k; }
                }
            if (best > 0) {
                char l1[128], l2[128];
                int len1 = best > 127 ? 127 : best;
                memcpy(l1, s, len1);
                l1[len1] = 0;
                snprintf(l2, sizeof(l2), "%s", s + best + 1);
                drawText(sf, l1, tx, ty, 16.f, C_INK, 0.92f * alpha);
                drawText(sf, l2, tx, ty + 19.f, 16.f, C_INK, 0.92f * alpha);
            } else {
                drawText(sf, m->text, tx, ty + 6.f, 15.f, C_INK, 0.9f * alpha);
            }
        }
        // warm glow if just acquired
        if (g.slots[i].shake > 0.02f) {
            sf.glow(V2(x + w * 0.5f, y + hh * 0.5f), w * 0.7f, C_WARM, 0.10f * g.slots[i].shake, 2.f);
        }
    }

    // -------- "memory full" warning, the central anxiety of the game
    if (fullWarning) {
        float pulse = 0.6f + 0.4f * std::sin(g.t * 5.f);
        drawTextC(sf, "MEMORY FULL", (SLOT_X0 + SLOT_X1) * 0.5f, SLOT_Y - 46.f, 22.f, C_RED,
                  0.85f * pulse, 6.f);
        // a line of light under the rail
        sf.line(V2(SLOT_X0, SLOT_Y - 20.f), V2(SLOT_X1, SLOT_Y - 20.f), 1.6f,
                C_RED, 0.5f * pulse);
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
        for (int x = 0; x < 560; ++x) {
            fall = x < 380 ? 1.f : 1.f - (float)(x - 380) / 180.f;
            sf.blend(x, y, Col::mk(6, 7, 10), a * fall * 0.85f);
        }
    }

    // the label, small and spaced, like a museum plaque
    float ty = PROSE_Y;
    // a short rule above the label
    sf.line(V2(PROSE_X, ty - 16.f), V2(PROSE_X + 34.f, ty - 16.f), 1.2f, C_WARM, 0.55f);
    drawText(sf, g.proseTitle.c_str(), PROSE_X + 46.f, ty - 27.f, 15.f, C_WARM, 0.75f, 2.0f);

    // the body, revealed rather than dumped: ~48 characters per second
    float reveal = clampf(g.proseT * 62.f / maxf(1.f, (float)g.prose.size()), 0.f, 1.f);
    drawWrapped(sf, g.prose.c_str(), PROSE_X, ty + 14.f, PROSE_W, 21.f, C_INK, 0.93f,
                33.f, 0.f, reveal);
}

// ------------------------------------------------------------------ truth prompt
// When all three realisations have been seen, a quiet door appears in every room.
static void drawTruthPrompt(Surface& sf, const Game& g, bool hovered) {
    if (!g.truthReady && !g.exhausted) return;
    float bx = 640.f - 130.f, by = 512.f, bw = 260.f, bh = 46.f;
    float pulse = 0.55f + 0.45f * std::sin(g.t * 1.8f);
    sf.rect(bx, by, bx + bw, by + bh, Col::mk(14, 12, 12), 0.92f);
    Col edge = hovered ? C_WARM_HOT : C_RED;
    sf.line(V2(bx, by), V2(bx + bw, by), 1.4f, edge, (hovered ? 1.f : 0.65f) * (0.6f + pulse * 0.4f));
    sf.line(V2(bx, by + bh), V2(bx + bw, by + bh), 1.f, edge, 0.35f);
    sf.line(V2(bx, by), V2(bx, by + bh), 1.f, edge, 0.35f);
    sf.line(V2(bx + bw, by), V2(bx + bw, by + bh), 1.f, edge, 0.35f);
    bool know = g.truthReady;
    drawTextC(sf, know ? "YOU KNOW NOW" : "THERE IS NO MORE HERE", 640.f, by + 16.f, 13.f,
              hovered ? C_INK : Col::mk(200, 178, 172), 0.92f, 2.5f);
}

// ------------------------------------------------------------------ prompts
static void drawHint(Surface& sf, const Game& g, const char* text, float alpha = 1.f) {
    float pulse = 0.65f + 0.35f * std::sin(g.t * 1.6f);
    drawTextC(sf, text, 640.f, 592.f, 12.f, Col::mk(140, 142, 152), 0.5f * pulse * alpha, 2.2f);
}

// ------------------------------------------------------------------ room label
static void drawRoomLabel(Surface& sf, const Game& g, float alpha) {
    drawText(sf, roomName(g.room), 64.f, 48.f, 22.f, C_INK, 0.85f * alpha, 3.0f);
    drawText(sf, roomSubline(g.room, g.loops), 64.f, 78.f, 13.f, C_INK_DIM, 0.55f * alpha);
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
