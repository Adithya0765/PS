// WHAT REMAINS - platform-independent game loop: input handling + frame composition.
#pragma once
#include <cstdio>
#include "game.h"
#include "script.h"
#include "../render/screens.h"

namespace wr {

struct Ctrl {
    V2 mouse;
    bool down = false;      // left button held
    bool pressed = false;   // left button went down this tick
    bool tab = false;       // tab pressed this tick
    int number = -1;        // 1..5 pressed this tick, else -1
    bool escape = false;
    bool space = false;
};

// rooms reachable by keys, for quick navigation
static const int kRoomOrder[4] = {R_HALL, R_KITCHEN, R_STUDY, R_GARDEN};

struct App {
    Game g;
    Surface sf;
    float appear = 0.f;         // title reveal timer
    int hoverSlot = -1;
    int inspectSlot = -1;       // a memory being read from the slot bar
    float inspectT = 0.f;
    int creditsFrom = 0;       // which ending was just read
    float endingFade = 0.f;
    bool waitingEnd = false;

    void init(int w, int h) {
        sf.resize(w, h);
        g.init();
        rainRef().reset();
    }

    void startGame() {
        g.init();
        g.phase = Phase::Awake;
        g.phaseT = 0.f;
        inspectSlot = -1;
        renderTitleSafe = true;
    }
    bool renderTitleSafe = false;

    // ------------------------------------------------------------------ input
    void handle(const Ctrl& c) {
        g.mouse = c.mouse;
        g.mouseDown = c.down;
        hoverSlot = -1;
        g.releaseHover = -1;

        switch (g.phase) {
            case Phase::Title: {
                if (c.pressed || c.space) {
                    // skip the reveal if it is still running
                    if (appear < 2.2f) { appear = 2.2f; }
                    else startGame();
                }
                break;
            }
            case Phase::Awake: {
                if ((c.pressed || c.space) && g.phaseT > 6.4f) {
                    g.phase = Phase::Room;
                    g.phaseT = 0.f;
                    g.room = R_HALL;
                }
                break;
            }
            case Phase::Room: {
                // reading a memory from the slot bar
                if (inspectSlot >= 0) {
                    inspectT += 1.f;
                    if (c.pressed || c.escape) { inspectSlot = -1; inspectT = 0.f; }
                    break;
                }
                // The prompt sits directly above the memory rail, in the one band no
                // hotspot occupies, so it can never eat a click meant for the room.
                if (g.prose.empty() && (g.truthReady || g.exhausted) && c.pressed) {
                    // a slim vertical plate in the right margin, clear of every hotspot
                    if (c.mouse.x >= 1176.f && c.mouse.x <= 1216.f && c.mouse.y >= 420.f &&
                        c.mouse.y <= 500.f) {
                        g.beginEnding(-1);
                        g.endingChoice = -1;
                        break;
                    }
                }
                if (c.tab) {
                    // cycle to the next open room
                    int start = 0;
                    for (int i = 0; i < 4; ++i)
                        if (kRoomOrder[i] == g.room) start = i;
                    for (int k = 1; k <= 4; ++k) {
                        int nr = kRoomOrder[(start + k) % 4];
                        if (g.canRoom(nr)) { g.goToRoom(nr); break; }
                    }
                    break;
                }
                if (c.number >= 1 && c.number <= g.nSlots) {
                    inspectSlot = c.number - 1;
                    inspectT = 0.f;
                    break;
                }
                // hovering the slot bar
                int s = slotAt(g, c.mouse);
                if (s >= 0) { hoverSlot = s; break; }
                // clicking the room closes prose, or examines a hotspot
                if (c.pressed) {
                    if (!g.prose.empty()) {
                        g.prose.clear();
                        g.proseTitle.clear();
                        g.focusedNode = -1;
                    } else {
                        for (int i = 0; i < kNodeCount; ++i) {
                            if (!g.nodeVisible(i)) continue;
                            const NodeDef& n = kNodes[i];
                            if (c.mouse.x >= n.x && c.mouse.x <= n.x + n.w &&
                                c.mouse.y >= n.y && c.mouse.y <= n.y + n.h) {
                                g.examine(i);
                                break;
                            }
                        }
                    }
                }
                // hovering hotspots
                if (g.prose.empty()) {
                    g.hoverNode = -1;
                    for (int i = 0; i < kNodeCount; ++i) {
                        if (!g.nodeVisible(i)) continue;
                        const NodeDef& n = kNodes[i];
                        if (c.mouse.x >= n.x && c.mouse.x <= n.x + n.w && c.mouse.y >= n.y &&
                            c.mouse.y <= n.y + n.h) {
                            g.hoverNode = i;
                            break;
                        }
                    }
                } else {
                    g.hoverNode = -1;
                }
                break;
            }
            case Phase::Release: {
                // card layout must match the renderer exactly
                float baseY = 424.f, cardW = 208.f, cardH = 150.f, gap = 20.f;
                float totalW = (float)g.nSlots * cardW + (float)(g.nSlots - 1) * gap;
                float x0 = 640.f - totalW * 0.5f;

                int hit = -1;
                for (int i = 0; i < g.nSlots; ++i) {
                    float x = x0 + (float)i * (cardW + gap);
                    if (c.mouse.x >= x && c.mouse.x <= x + cardW && c.mouse.y >= baseY &&
                        c.mouse.y <= baseY + cardH)
                        hit = i;
                }
                if (c.number >= 1 && c.number <= g.nSlots) hit = c.number - 1;
                g.releaseHover = hit;

                if (hit >= 0 && (c.pressed || c.number >= 1) && g.releaseT > 0.8f) {
                    g.finishRelease(hit);
                    inspectSlot = -1;
                }
                break;
            }
            case Phase::Ending: {
                // if this is the final choice, handle the two options
                if (g.endingChoice < 0) {
                    for (int i = 0; i < 2; ++i) {
                        float y = 372.f + (float)i * 108.f;
                        float x = 640.f - 230.f;
                        if (c.mouse.x >= x && c.mouse.x <= x + 460.f && c.mouse.y >= y &&
                            c.mouse.y <= y + 76.f)
                            g.releaseHover = i;
                    }
                    if ((c.number == 1 || c.number == 2)) g.releaseHover = c.number - 1;
                    if (g.releaseHover >= 0 && (c.pressed || c.number >= 1)) {
                        g.beginEnding(g.releaseHover);
                    }
                } else {
                    // the ending is read, then the night is simply over.
                    // "let it go" does not secretly restart you: both choices end the game.
                    float readTime = 1.8f + 10.f * 1.25f + 2.4f;
                    if ((c.pressed || c.space) && g.phaseT > readTime) {
                        g.phase = Phase::Credits;
                        g.phaseT = 0.f;
                        creditsFrom = (g.endingChoice == 0) ? 0 : 1;
                    }
                }
                break;
            }
            case Phase::Credits: {
                if (c.pressed && g.phaseT > 3.f) {
                    g.init();
                    appear = 0.f;
                    renderTitleSafe = false;
                }
                break;
            }
        }
    }

    // ------------------------------------------------------------------ update
    void update(float dt) {
        appear += dt;
        g.update(dt);
        rainRef().update(dt);
        if (g.phase == Phase::Release) g.releaseT += dt;
        if (inspectSlot >= 0) inspectT += dt;
    }

    // The truth unlocks from what you have *seen*, not what you still hold.
    // That is the point of the design: you can forget a thing, but you cannot un-see it.
    void checkTruth() {
        if (g.hasTruth) return;
        if (g.sawCoatReal && g.sawPhotoReal && g.sawBedReal) {
            g.hasTruth = true;
        }
    }

    // ------------------------------------------------------------------ draw
    void draw() {
        // reveal timer on the title screen
        switch (g.phase) {
            case Phase::Title:
                drawTitleScreen(sf, g, appear);
                break;

            case Phase::Awake:
                drawOpening(sf, g);
                break;

            case Phase::Room: {
                drawRoomScene(sf, g.room, g.t, g.loops);
                drawHotspots(sf, g);
                drawRoomLabel(sf, g, 1.f);
                drawHudScrim(sf);
                drawSlotBar(sf, g, g.nSlots >= g.maxSlots && !g.prose.empty());
                if (g.prose.empty()) {
                    drawHint(sf, g, "TAB   NEXT ROOM        1 - 3   READ");
                } else {
                    drawProse(sf, g);
                }
                // the prompt goes in the margin, not the hud strip, so it never
                // competes with the tabs or the rail
                if (g.prose.empty()) {
                    bool hov = g.mouse.x >= 1176.f && g.mouse.x <= 1216.f &&
                               g.mouse.y >= 420.f && g.mouse.y <= 500.f;
                    drawTruthPrompt(sf, g, hov);
                }
                // room tabs along the bottom-left
                float tx = 64.f, ty = TAB_Y;
                for (int i = 0; i < 4; ++i) {
                    int rm = kRoomOrder[i];
                    bool open = g.canRoom(rm);
                    bool here = (rm == g.room);
                    Col col = here ? C_WARM_HOT : (open ? Col::mk(150, 152, 160)
                                                        : Col::mk(70, 72, 80));
                    float rw = textWidth(roomName(rm), 11.f, 2.f);
                    drawText(sf, roomName(rm), tx, ty, 11.f, col,
                             here ? 0.98f : (open ? 0.62f : 0.26f), 2.f);
                    if (here)
                        sf.line(V2(tx, ty + 15.f), V2(tx + rw, ty + 15.f), 1.2f, C_WARM_HOT, 0.55f);
                    tx += rw + 24.f;
                }
                // inspect overlay
                if (inspectSlot >= 0 && inspectSlot < g.nSlots) {
                    const MemoryDef* m = findMemory(g.slots[inspectSlot].id);
                    if (m) {
                        float a = clampf(inspectT / 0.35f, 0.f, 1.f);
                        drawInspect(sf, g, m, a);
                    }
                }
                drawVignette(sf, 0.45f);
                break;
            }

            case Phase::Release:
                drawRoomScene(sf, g.room, g.t, g.loops);
                drawReleaseScreen(sf, g);
                drawVignette(sf, 0.5f);
                break;

            case Phase::Ending: {
                // drawEndingScreen must not be composited over the choice: clear first
                if (g.endingChoice < 0) {
                    sf.clear(Col::mk(4, 5, 8));
                    drawFinalChoice(sf, g);
                } else {
                    drawEndingScreen(sf, g);
                }
                break;
            }
            case Phase::Credits: {
                sf.clear(Col::mk(4, 5, 7));
                drawVignette(sf, 0.6f);
                float a = clampf(g.phaseT / 2.f, 0.f, 1.f);
                drawTextC(sf, "WHAT REMAINS", 640.f, 220.f, 40.f, C_INK, 0.9f * a, 6.f);
                float rw = easeOutCubic(clampf((g.phaseT - 0.6f) / 1.2f, 0.f, 1.f)) * 220.f;
                if (rw > 0.5f) sf.line(V2(640 - rw, 268.f), V2(640 + rw, 268.f), 1.f, C_WARM, 0.4f);

                if (creditsFrom == 0) {
                    drawTextC(sf, "you kept it", 640.f, 322.f, 17.f, C_WARM_HOT, 0.85f * a, 2.f);
                    drawTextC(sf, "eleven months, and then a morning.", 640.f, 356.f, 15.f,
                              C_INK_DIM, 0.7f * a, 0.5f);
                } else {
                    drawTextC(sf, "you let it go", 640.f, 322.f, 17.f, C_COLD, 0.85f * a, 2.f);
                    drawTextC(sf, "the cupboard is closed. the kettle is on.", 640.f, 356.f, 15.f,
                              C_INK_DIM, 0.7f * a, 0.5f);
                }

                // the receipt: what this particular night actually was
                char buf[160];
                std::snprintf(buf, sizeof buf, "%d of %d things found     %d released     %d kept",
                              g.discovered, kNodeCount, (int)g.released.size(), g.nSlots);
                drawTextC(sf, buf, 640.f, 424.f, 13.f, Col::mk(150, 152, 160), 0.6f * a, 1.5f);

                if (g.phaseT > 4.f) {
                    float pa = clampf((g.phaseT - 4.f) / 1.5f, 0.f, 1.f);
                    float pulse = 0.5f + 0.5f * std::sin(g.t * 1.2f);
                    drawTextC(sf, "CLICK TO BEGIN AGAIN", 640.f, 604.f, 13.f,
                              Col::mk(196, 192, 184), (0.5f + 0.5f * pulse) * pa, 3.f);
                }
                drawLetterbox(sf, 1.f);
                break;
            }
        }

        // the inspect overlay needs script access, so it lives here
    }

    // draw a memory being read from the slot bar
    void drawInspect(Surface& sf2, const Game& gg, const MemoryDef* m, float a) {
        sf2.rect(0, 0, (float)sf2.w, (float)sf2.h, Col::mk(4, 5, 8), 0.86f * a);
        float w = 720.f, x = 640.f - w * 0.5f, y = 210.f;
        sf2.rect(x, y, x + w, y + 300.f, Col::mk(11, 13, 18), 0.96f * a);
        sf2.line(V2(x, y), V2(x + w, y), 1.4f, C_WARM, 0.7f * a);
        sf2.line(V2(x, y + 300.f), V2(x + w, y + 300.f), 1.f, Col::mk(60, 62, 72), 0.6f * a);
        sf2.line(V2(x, y), V2(x, y + 300.f), 1.f, Col::mk(52, 54, 64), 0.5f * a);
        sf2.line(V2(x + w, y), V2(x + w, y + 300.f), 1.f, Col::mk(52, 54, 64), 0.5f * a);
        drawText(sf2, m->text, x + 44.f, y + 44.f, 26.f, C_INK, 0.95f * a, 1.f);
        sf2.line(V2(x + 44.f, y + 92.f), V2(x + 120.f, y + 92.f), 1.2f, C_WARM, 0.5f * a);
        drawWrapped(sf2, m->full, x + 44.f, y + 116.f, w - 88.f, 18.f, Col::mk(200, 198, 192),
                    0.9f * a, 29.f, 0.f, 1.f);
        drawTextC(sf2, "CLICK TO PUT IT BACK", 640.f, y + 336.f, 11.5f,
                  Col::mk(130, 132, 142), 0.5f * a, 2.5f);
    }
};

} // namespace wr
