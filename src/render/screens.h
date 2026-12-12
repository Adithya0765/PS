// WHAT REMAINS - full-screen states: title, opening, release, ending.
#pragma once
#include "../game/game.h"
#include "../game/script.h"
#include "scene.h"
#include "ui.h"

namespace wr {

// ------------------------------------------------------------------ vignette
static void drawVignette(Surface& sf, float strength) {
    float cx = sf.w * 0.5f, cy = sf.h * 0.5f;
    float maxd = std::sqrt(cx * cx + cy * cy);
    for (int y = 0; y < sf.h; y += 1) {
        for (int x = 0; x < sf.w; x += 1) {
            float dx = (float)x - cx, dy = (float)y - cy;
            float d = std::sqrt(dx * dx + dy * dy) / maxd;
            float v = smoothstep((d - 0.42f) / 0.62f);
            if (v > 0.001f) sf.blend(x, y, Col::mk(4, 5, 7), v * strength);
        }
    }
}

// letterbox bars, for the cinematic states
static void drawLetterbox(Surface& sf, float amount) {
    float h = 46.f * amount;
    sf.rect(0, 0, (float)sf.w, h, Col::mk(3, 4, 6), 1.f);
    sf.rect(0, (float)sf.h - h, (float)sf.w, (float)sf.h, Col::mk(3, 4, 6), 1.f);
}

// ------------------------------------------------------------------ title
static void drawTitleScreen(Surface& sf, const Game& g, float appear) {
    // the hall, very dark, out of focus
    drawRoomScene(sf, R_HALL, g.t * 0.6f, 1);
    sf.rect(0, 0, (float)sf.w, (float)sf.h, Col::mk(5, 6, 9), 0.72f);
    drawVignette(sf, 0.85f);

    // rain, over everything, slow
    for (int i = 0; i < 160; ++i) {
        const RainDrop& d = rainRef().d[i];
        sf.line(V2(d.x, d.y * 1.1f), V2(d.x - d.len * 0.16f, d.y * 1.1f + d.len), 0.9f, C_RAIN,
                d.alpha * 0.55f);
    }

    // ---- title, revealed stroke by stroke
    float titleSize = 104.f;
    float tw = textWidth(kTitle, titleSize, 8.f);
    float tx = 640.f - tw * 0.5f;
    float ty = 236.f;
    PenStyle pen;
    pen.weight = 0.075f;
    pen.contrast = 0.40f;
    float reveal = clampf((appear - 0.15f) / 0.85f, 0.f, 1.f);
    drawTextCStyled(sf, kTitle, 640.f, ty, titleSize, C_INK, 0.97f, 8.f, pen, reveal);
    // a thin rule under it, growing outward
    float rw = easeOutCubic(clampf((appear - 0.9f) / 0.7f, 0.f, 1.f)) * 300.f;
    if (rw > 0.5f) {
        sf.line(V2(640 - rw, ty + 132.f), V2(640 + rw, ty + 132.f), 1.3f, C_WARM, 0.55f);
    }
    // subtitle
    float sa = clampf((appear - 1.2f) / 0.6f, 0.f, 1.f);
    if (sa > 0.f)
        drawTextC(sf, kSubtitle, 640.f, ty + 158.f, 20.f, C_INK_DIM, 0.75f * sa, 1.5f);

    // prompt
    float pa = clampf((appear - 1.9f) / 0.9f, 0.f, 1.f);
    if (pa > 0.f) {
        float pulse = 0.75f + 0.25f * std::sin(g.t * 1.5f);
        // letterbox bars are 0..56 and 664..720; the prompt lives inside the frame
        drawTextC(sf, "CLICK TO BEGIN", 640.f, 628.f, 14.f, Col::mk(206, 204, 202),
                  0.9f * pa * pulse, 4.5f);
        drawTextC(sf, "headphones recommended", 640.f, 654.f, 10.5f, Col::mk(124, 126, 136),
                  0.5f * pa, 2.f);
    }
    drawLetterbox(sf, 1.f);
}

// ------------------------------------------------------------------ opening prose
static void drawOpening(Surface& sf, const Game& g) {
    sf.clear(Col::mk(4, 5, 7));
    drawVignette(sf, 0.5f);
    // the three opening lines, each fading in on its own beat
    float times[3] = {0.2f, 2.0f, 4.4f};
    float ys[3] = {276.f, 340.f, 412.f};
    const char** lines = openingLines(g.cycles);
    // the night number, so returning is legible without a menu
    if (g.cycles > 1) {
        char buf[32];
        snprintf(buf, sizeof buf, "NIGHT %s", nightName(g.cycles));
        drawTextC(sf, buf, 640.f, 210.f, 12.f, C_RED, 0.7f * clampf(g.phaseT / 1.2f, 0.f, 1.f), 5.f);
    }
    for (int i = 0; i < kOpeningCount; ++i) {
        float a = clampf((g.phaseT - times[i]) / 1.1f, 0.f, 1.f);
        if (a <= 0.f) continue;
        float sz = (i == 2) ? 26.f : 24.f;
        float w = textWidth(lines[i], sz, 1.0f);
        Col col = (i == 2) ? C_INK : Col::mk(196, 194, 188);
        drawText(sf, lines[i], 640.f - w * 0.5f, ys[i] - (1.f - easeOutCubic(a)) * 8.f, sz,
                 col, 0.9f * a, 1.0f);
    }
    float pa = clampf((g.phaseT - 6.6f) / 0.8f, 0.f, 1.f);
    if (pa > 0.f) {
        float pulse = 0.5f + 0.5f * std::sin(g.t * 1.4f);
        drawTextC(sf, "CLICK TO CONTINUE", 640.f, 620.f, 12.5f, Col::mk(150, 152, 162),
                  0.5f * pa * pulse, 3.5f);
    }
    drawLetterbox(sf, 1.f);
}

// ------------------------------------------------------------------ release
// The most important screen in the game: which of five things do you let go of.
static void drawReleaseScreen(Surface& sf, const Game& g) {
    // dim whatever was underneath, hard
    sf.rect(0, 0, (float)sf.w, (float)sf.h, Col::mk(4, 5, 8), 0.90f);

    float t = g.releaseT;
    float in = clampf(t / 0.7f, 0.f, 1.f);

    // heading
    const char* head = g.sawFirstRelease ? "THE MEMORY HAS TO GO SOMEWHERE"
                                         : "SOMETHING HAS TO GO";
    float ha = clampf(t / 0.6f, 0.f, 1.f);
    drawTextC(sf, head, 640.f, 172.f, 26.f, C_INK, 0.95f * ha, 3.5f);

    // the instruction
    float ia = clampf((t - 0.5f) / 0.6f, 0.f, 1.f);
    if (ia > 0.f)
        drawTextC(sf, "choose what to let go of", 640.f, 214.f, 16.f, C_INK_DIM, 0.7f * ia, 1.5f);

    // the incoming memory, waiting above the slots
    if (g.pendingMem) {
        const MemoryDef* m = findMemory(g.pendingMem);
        if (m) {
            float a = clampf((t - 0.8f) / 0.7f, 0.f, 1.f);
            float y = 262.f;
            float tw0 = textWidth(m->text, 17.f, 0.5f);
            float w = minf(tw0 + 64.f, 640.f);
            float x = 640.f - w * 0.5f;
            float pulse = 0.6f + 0.4f * std::sin(g.t * 2.6f);
            sf.rect(x, y, x + w, y + 42.f, Col::mk(26, 25, 28), 0.92f * a);
            sf.line(V2(x, y), V2(x + w, y), 1.2f, C_WARM, pulse * a);
            sf.line(V2(x, y + 42.f), V2(x + w, y + 42.f), 1.f, C_WARM, 0.35f * a);
            drawTextC(sf, m->text, 640.f, y + 13.f, 17.f, C_WARM_HOT, 0.95f * a, 0.5f);
            drawTextC(sf, "this is the one you found - it needs somewhere to go", 640.f, y + 52.f,
                      11.5f, Col::mk(140, 140, 146), 0.6f * a, 1.6f);
            // a small downward arrow toward the slots
            float ay = y + 74.f;
            float flow = std::fmod(g.t * 1.6f, 1.f);
            for (int k = 0; k < 3; ++k) {
                float aa = clampf(1.f - std::fabs(flow - (float)k * 0.22f) * 3.f, 0.f, 1.f);
                sf.line(V2(640 - 6, ay + (float)k * 9.f), V2(640, ay + 6.f + (float)k * 9.f), 1.3f,
                        C_WARM, aa * 0.5f * a);
                sf.line(V2(640 + 6, ay + (float)k * 9.f), V2(640, ay + 6.f + (float)k * 9.f), 1.3f,
                        C_WARM, aa * 0.5f * a);
            }
        }
    }

    // the five cards
    float baseY = 420.f;
    float cardW = 196.f, cardH = 128.f, gap = 18.f;
    float totalW = (float)g.nSlots * cardW + (float)(g.nSlots - 1) * gap;
    float x0 = 640.f - totalW * 0.5f;

    for (int i = 0; i < g.nSlots; ++i) {
        const MemoryDef* m = findMemory(g.slots[i].id);
        if (!m) continue;
        float a = clampf((t - 0.9f - (float)i * 0.07f) / 0.55f, 0.f, 1.f);
        if (a <= 0.f) continue;
        float x = x0 + (float)i * (cardW + gap);
        float y = baseY + (1.f - easeOutCubic(a)) * 22.f;
        bool hover = (g.releaseHover == i);

        // card
        Col bg = hover ? Col::mk(34, 30, 34) : Col::mk(18, 19, 24);
        sf.rect(x, y, x + cardW, y + cardH, bg, 0.96f * a);
        // border: warm when hovered, hairline otherwise
        if (hover) {
            sf.line(V2(x, y), V2(x + cardW, y), 1.6f, C_WARM_HOT, a);
            sf.line(V2(x, y + cardH), V2(x + cardW, y + cardH), 1.2f, C_WARM, 0.5f * a);
            sf.line(V2(x, y), V2(x, y + cardH), 1.2f, C_WARM, 0.5f * a);
            sf.line(V2(x + cardW, y), V2(x + cardW, y + cardH), 1.2f, C_WARM, 0.5f * a);
            sf.glow(V2(x + cardW * 0.5f, y + cardH * 0.5f), cardW * 0.6f, C_WARM, 0.06f, 2.f);
        } else {
            sf.line(V2(x, y), V2(x + cardW, y), 1.f, Col::mk(70, 72, 82), 0.45f * a);
            sf.line(V2(x, y + cardH), V2(x + cardW, y + cardH), 1.f, Col::mk(52, 54, 62), 0.4f * a);
            sf.line(V2(x, y), V2(x, y + cardH), 1.f, Col::mk(60, 62, 72), 0.4f * a);
            sf.line(V2(x + cardW, y), V2(x + cardW, y + cardH), 1.f, Col::mk(60, 62, 72), 0.4f * a);
        }

        // numeral
        char num[4];
        num[0] = (char)('1' + i);
        num[1] = 0;
        drawText(sf, num, x + 14.f, y + 12.f, 12.f, hover ? C_WARM : Col::mk(120, 122, 132),
                 (hover ? 0.95f : 0.5f) * a);

        // the memory text, wrapped by the one shared wrapper
        float tx = x + 18.f, ty = y + 42.f;
        Col col = hover ? C_INK : Col::mk(188, 187, 182);
        Lines ln = wrapLines(m->text, 13.5f, 0.f, cardW - 36.f, 3);
        for (int k = 0; k < ln.n; ++k)
            drawText(sf, ln.buf[k], tx, ty + (float)k * 19.f, 13.5f, col, 0.95f * a);

        // the consequence hint: what this memory unlocks
        const char* use = nullptr;
        const char* id = m->id;
        if (!strcmp(id, "coat")) use = "the garden opens";
        else if (!strcmp(id, "gate")) use = "you can find the stone";
        else if (!strcmp(id, "tide")) use = "the study opens";
        else if (!strcmp(id, "photo")) use = "the study opens";
        else if (!strcmp(id, "sleep")) use = "you can see the bench";
        else if (!strcmp(id, "letter")) use = "the study opens";
        else if (!strcmp(id, "sister")) use = "the study opens";
        if (use) {
            // shown for every card, not only the hovered one: the choice must be
            // made on consequences, not on vibes
            float ca = hover ? (0.95f * a) : (0.5f * a);
            drawText(sf, use, x + 18.f, y + cardH - 30.f, 11.f, C_WARM_HOT, ca, 0.4f);
        }
    }

    // footer
    float fa = clampf((t - 1.4f) / 0.7f, 0.f, 1.f);
    if (fa > 0.f) {
        float pulse = 0.55f + 0.45f * std::sin(g.t * 1.5f);
        drawTextC(sf, "CLICK TO RELEASE  -  THIS CANNOT BE UNDONE", 640.f, 616.f, 12.5f,
                  Col::mk(196, 150, 138), 0.85f * fa * pulse, 2.5f);
    }
    (void)in;
}

// ------------------------------------------------------------------ ending
static void drawEndingScreen(Surface& sf, const Game& g) {
    sf.clear(Col::mk(4, 5, 7));
    drawVignette(sf, 0.7f);
    // The ending follows the choice the player made. Knowing the truth changes
    // what the choice *means*, never which one they picked.
    int pick = (g.endingChoice == 0) ? 0 : 1;
    const EndingDef* e = &kEndings[pick];
    const char* title = e->title;
    if (pick == 0 && !g.endedWithTruth) title = "KEEP IT ANYWAY";

    // title
    float ta = clampf(g.phaseT / 1.6f, 0.f, 1.f);
    PenStyle pen;
    pen.weight = 0.070f;
    pen.contrast = 0.40f;
    drawTextCStyled(sf, title, 640.f, 150.f, 46.f, C_INK, 0.95f * ta, 6.f, pen,
                    clampf((g.phaseT - 0.2f) / 1.4f, 0.f, 1.f));
    // rule
    float rw = easeOutCubic(clampf((g.phaseT - 1.2f) / 1.2f, 0.f, 1.f)) * 260.f;
    if (rw > 0.5f) sf.line(V2(640 - rw, 218.f), V2(640 + rw, 218.f), 1.2f, C_WARM, 0.5f);

    // lines, one by one
    float y = 262.f;
    for (int i = 0; i < e->count; ++i) {
        float a = clampf((g.phaseT - 1.8f - (float)i * 1.25f) / 1.1f, 0.f, 1.f);
        const char* line = e->lines[i];
        if (line && line[0] && a > 0.f) {
            float w = textWidth(line, 18.f, 0.6f);
            drawText(sf, line, 640.f - w * 0.5f, y - (1.f - easeOutCubic(a)) * 6.f, 18.f, C_INK,
                     0.88f * a, 0.6f);
        }
        y += 29.f;
        if (line && line[0] == 0) y -= 10.f;
    }

    // final prompt
    float pa = clampf((g.phaseT - 1.8f - (float)e->count * 1.25f - 1.2f) / 0.9f, 0.f, 1.f);
    if (pa > 0.f) {
        float pulse = 0.5f + 0.5f * std::sin(g.t * 1.3f);
        drawTextC(sf, "CLICK TO LET THE NIGHT END", 640.f, 636.f, 13.f, Col::mk(196, 192, 184),
                  (0.55f + 0.45f * pulse) * pa, 3.0f);
    }
    drawLetterbox(sf, 1.f);
}

// ------------------------------------------------------------------ final choice
static void drawFinalChoice(Surface& sf, const Game& g) {
    sf.rect(0, 0, (float)sf.w, (float)sf.h, Col::mk(4, 5, 8), 0.93f);

    float a = clampf(g.phaseT / 1.2f, 0.f, 1.f);
    drawTextC(sf, g.truthReady ? "YOU KNOW NOW" : "THE NIGHT HAS RUN OUT", 640.f, 190.f, 22.f,
              C_INK, 0.9f * a, 5.f);
    drawTextC(sf,
              g.truthReady ? "she has been gone for eleven months"
                           : "you did not find it, and the cupboard door will open anyway",
              640.f, 236.f, 16.f, C_INK_DIM, 0.7f * a, 1.f);

    drawTextC(sf, "WHAT DO YOU DO WITH IT?", 640.f, 306.f, 13.f, Col::mk(140, 142, 152),
              0.65f * a, 3.f);

    const char* opts[2] = {"KEEP IT", "LET IT GO"};
    const char* subs[2] = {"and carry it, every day, on purpose",
                           "and close the cupboard, and sleep"};
    for (int i = 0; i < 2; ++i) {
        float oa = clampf((g.phaseT - 0.9f - (float)i * 0.25f) / 0.8f, 0.f, 1.f);
        if (oa <= 0.f) continue;
        bool hov = (g.releaseHover == i);
        float y = 372.f + (float)i * 108.f;
        float w = 460.f, x = 640.f - w * 0.5f;
        sf.rect(x, y, x + w, y + 76.f, hov ? Col::mk(28, 30, 38) : Col::mk(14, 15, 20),
                0.9f * oa);
        Col bc = hov ? C_WARM_HOT : Col::mk(70, 72, 82);
        sf.line(V2(x, y), V2(x + w, y), 1.3f, bc, (hov ? 1.f : 0.5f) * oa);
        sf.line(V2(x, y + 76.f), V2(x + w, y + 76.f), 1.f, bc, (hov ? 0.7f : 0.35f) * oa);
        sf.line(V2(x, y), V2(x, y + 76.f), 1.f, bc, (hov ? 0.7f : 0.35f) * oa);
        sf.line(V2(x + w, y), V2(x + w, y + 76.f), 1.f, bc, (hov ? 0.7f : 0.35f) * oa);
        drawText(sf, opts[i], x + 40.f, y + 18.f, 24.f, hov ? C_INK : Col::mk(170, 170, 172),
                 0.95f * oa, 3.f);
        drawText(sf, subs[i], x + 40.f, y + 52.f, 14.f, C_INK_DIM, (hov ? 0.8f : 0.5f) * oa, 0.5f);
    }
    drawLetterbox(sf, 1.f);
}

} // namespace wr
