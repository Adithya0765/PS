// BURN RATE - draws the simulation. All geometry procedural.
#pragma once
#include "../sim/sim.h"
#include "../core/canvas.h"
#include <cstdio>

namespace br {

// palette
static const Color C_BG      = Color::rgba(7, 9, 15);
static const Color C_GRID    = Color::rgba(34, 52, 84);
static const Color C_PLAYER  = Color::rgba(120, 250, 255);
static const Color C_PLAYER2 = Color::rgba(60, 140, 255);
static const Color C_PBULLET = Color::rgba(255, 250, 170);
static const Color C_EBULLET = Color::rgba(255, 70, 110);
static const Color C_EARN    = Color::rgba(120, 255, 190);
static const Color C_LOSS    = Color::rgba(255, 80, 80);
static const Color C_REWIND  = Color::rgba(150, 225, 255);
static const Color C_GOLD    = Color::rgba(255, 205, 90);

const char* upgradeName(Upgrade u);
const char* upgradeDesc(Upgrade u);

struct DrawOut {
    int upgradeHover = -1;
};

// ---------------------------------------------------------------- background
static void drawBackground(Renderer& r, const World& w) {
    r.clearFrame(C_BG);
    r.emissive = false;
    float x0 = tune::ARENA_X0, x1 = tune::ARENA_X1;
    float y0 = tune::ARENA_Y0, y1 = tune::ARENA_Y1;
    float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f;
    float t = w.colorCycle;

    // faint concentric radar rings from arena centre
    for (int i = 1; i <= 5; ++i) {
        float rr = 90.f * (float)i + std::fmod(t * 14.f, 90.f);
        r.ringV(Vec2(cx, cy), rr, 1.f, Color::rgba(26, 42, 66), 0.55f * (1.f - (float)i / 6.f));
    }
    // cross-hair axes
    r.line(Vec2(cx, y0), Vec2(cx, y1), 1.f, Color::rgba(24, 38, 60), 0.8f);
    r.line(Vec2(x0, cy), Vec2(x1, cy), 1.f, Color::rgba(24, 38, 60), 0.8f);

    // dot grid
    float cell = 44.f;
    for (float y = y0 + cell; y < y1; y += cell) {
        for (float x = x0 + cell; x < x1; x += cell) {
            float d = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy));
            float pul = 0.5f + 0.5f * std::sin(t * 1.1f - d * 0.012f);
            r.disc(x, y, 1.1f, C_GRID, 0.28f + pul * 0.28f, false, false);
        }
    }
    // arena frame + inner hairline
    Color frame = Color::rgba(46, 82, 128);
    r.line(Vec2(x0, y0), Vec2(x1, y0), 2.f, frame, 0.9f);
    r.line(Vec2(x1, y0), Vec2(x1, y1), 2.f, frame, 0.9f);
    r.line(Vec2(x1, y1), Vec2(x0, y1), 2.f, frame, 0.9f);
    r.line(Vec2(x0, y1), Vec2(x0, y0), 2.f, frame, 0.9f);
    Color hair = Color::rgba(30, 50, 76);
    r.line(Vec2(x0 + 7, y0 + 7), Vec2(x1 - 7, y0 + 7), 1.f, hair, 0.9f);
    r.line(Vec2(x1 - 7, y0 + 7), Vec2(x1 - 7, y1 - 7), 1.f, hair, 0.9f);
    r.line(Vec2(x1 - 7, y1 - 7), Vec2(x0 + 7, y1 - 7), 1.f, hair, 0.9f);
    r.line(Vec2(x0 + 7, y1 - 7), Vec2(x0 + 7, y0 + 7), 1.f, hair, 0.9f);
    // corner brackets
    float L = 54.f;
    Color br = Color::rgba(110, 200, 255);
    r.line(Vec2(x0, y0), Vec2(x0 + L, y0), 3.f, br, 0.55f);
    r.line(Vec2(x0, y0), Vec2(x0, y0 + L), 3.f, br, 0.95f);
    r.line(Vec2(x1, y0), Vec2(x1 - L, y0), 3.f, br, 0.95f);
    r.line(Vec2(x1, y0), Vec2(x1, y0 + L), 3.f, br, 0.95f);
    r.line(Vec2(x0, y1), Vec2(x0 + L, y1), 3.f, br, 0.95f);
    r.line(Vec2(x0, y1), Vec2(x0, y1 - L), 3.f, br, 0.95f);
    r.line(Vec2(x1, y1), Vec2(x1 - L, y1), 3.f, br, 0.95f);
    r.line(Vec2(x1, y1), Vec2(x1, y1 - L), 3.f, br, 0.95f);
    r.emissive = true;
}

// ---------------------------------------------------------------- player
static void drawPlayer(Renderer& r, const World& w) {
    const Player& p = w.s.p;
    if (w.s.dead) return;
    float alpha = 1.f;
    if (p.invuln > 0.f) alpha = 0.55f + 0.45f * std::sin(p.invuln * 70.f);

    // motion trail
    for (int i = p.trailN - 1; i >= 1; --i) {
        float k = 1.f - (float)i / (float)p.trailN;
        float sz = p.radius * 1.5f * k;
        r.disc(p.trail[i], sz * 0.55f, Color::rgba(70, 170, 255), k * 0.35f, false);
    }

    // dash streak
    if (p.dashT > 0.f) {
        for (int i = 1; i <= 5; ++i) {
            Vec2 q = p.pos - p.dashDir * (float)i * 22.f;
            r.disc(q, 12.f - i * 1.6f, Color::rgba(150, 230, 255), 0.35f - i * 0.05f, true);
        }
    }
    if (w.st.burnDash) {
        float a = 0.18f + 0.10f * std::sin(w.colorCycle * 9.f);
        r.ringV(p.pos, p.radius * 2.2f, 1.6f, Color::rgba(255, 140, 60), a);
    }

    // shield / pulse ring
    float pulse = 1.f + 0.05f * std::sin(w.colorCycle * 5.f);
    r.ringV(p.pos, p.radius * 2.15f * pulse, 1.3f, C_PLAYER2, 0.34f * alpha);
    if (p.invuln > 0.f)
        r.ringV(p.pos, p.radius * 2.6f, 1.6f, C_PLAYER, 0.25f + 0.2f * std::sin(p.invuln * 40.f));

    r.glowMul = 0.22f;
    // hull: arrowhead with swept wings
    Vec2 fwd = fromAngle(p.aim);
    Vec2 side = perp(fwd);
    Vec2 nose = p.pos + fwd * (p.radius + 11.f - p.recoil * 5.f);
    Vec2 lw = p.pos - fwd * 4.f + side * (p.radius + 7.f);
    Vec2 rw = p.pos - fwd * 4.f - side * (p.radius + 7.f);
    Vec2 tail = p.pos - fwd * (p.radius * 0.9f);
    Vec2 hull[5] = {nose, lw, p.pos + side * 3.5f - fwd * 2.f, rw, tail};
    // note: keep simple asymmetric ordering
    Vec2 quad[4] = {nose, lw, tail, rw};
    Color pc = mix(C_PLAYER, C_PLAYER2, 0.30f + 0.20f * std::sin(w.colorCycle * 3.f));
    for (int i = 0; i < 3; ++i)
        r.disc(p.pos, p.radius * (1.6f - i * 0.32f), pc, 0.045f, true);
    r.polyFill(quad, 4, scale(pc, 0.22f), 0.95f);
    r.polyStroke(quad, 4, 2.2f, pc, alpha);
    // cockpit
    r.polyStroke(hull, 5, 1.2f, mix(pc, WHITE_C, 0.6f), alpha * 0.8f, false);
    r.disc(p.pos + fwd * 1.5f, 3.4f, Color::rgba(240, 255, 255), alpha);

    r.glowMul = 1.f;
    // aim line
    if (p.fireCd < 0.03f) {
        Vec2 tip = p.pos + fwd * (p.radius + 15.f);
        Vec2 e1 = tip + side * 4.f + fwd * 3.f;
        Vec2 e2 = tip - side * 4.f + fwd * 3.f;
        r.line(e1, e2, 1.6f, C_PLAYER, 0.55f);
    }
}

// ---------------------------------------------------------------- enemies
static Color enemyColor(EnemyType t) {
    switch (t) {
        case EnemyType::Drone: return Color::rgba(255, 95, 130);
        case EnemyType::Lancer: return Color::rgba(255, 70, 70);
        case EnemyType::Splitter: return Color::rgba(195, 115, 255);
        case EnemyType::Shard: return Color::rgba(235, 160, 255);
        case EnemyType::Orbiter: return Color::rgba(95, 225, 255);
        case EnemyType::Sentinel: return Color::rgba(255, 205, 85);
        case EnemyType::Warden: return Color::rgba(255, 145, 45);
        case EnemyType::Boss: return Color::rgba(255, 65, 165);
    }
    return WHITE_C;
}

static void drawEnemy(Renderer& r, const Enemy& e, float t) {
    r.glowMul = 0.30f;
    Color c = enemyColor(e.type);
    if (e.flash > 0.f) c = mix(c, WHITE_C, e.flash);

    if (e.telegraph > 0.f) {
        float k = 1.f - e.telegraph / 0.55f;
        r.ringV(e.pos, e.radius * (2.4f - k * 1.2f), 1.4f, c, 0.5f);
        r.ringV(e.pos, e.radius * 1.1f, 2.f, c, 0.25f + 0.2f * std::sin(t * 28.f));
        // spawn marker
        float a = t * 4.f;
        r.line(e.pos + fromAngle(a) * e.radius * 1.6f, e.pos + fromAngle(a + 0.7f) * e.radius * 1.6f,
               1.5f, c, 0.6f);
        return;
    }

    switch (e.type) {
        case EnemyType::Drone: {
            Vec2 pts[3] = {
                e.pos + fromAngle(e.angle) * (e.radius + 3.f),
                e.pos + fromAngle(e.angle + 2.2f) * e.radius,
                e.pos + fromAngle(e.angle - 2.2f) * e.radius};
            r.polyFill(pts, 3, scale(c, 0.16f), 0.95f);
            r.polyStroke(pts, 3, 1.8f, c, 1.f);
            r.disc(e.pos, 2.f, WHITE_C, 0.9f);
            break;
        }
        case EnemyType::Lancer: {
            float charge = (e.wobble > 0.f) ? (1.f - clampf(e.wobble / 0.55f, 0.f, 1.f)) : 0.f;
            Vec2 d = fromAngle(e.angle);
            Vec2 n = perp(d);
            Vec2 pts[4] = {e.pos + d * (e.radius + 10.f), e.pos + n * e.radius * 0.85f,
                           e.pos - d * e.radius, e.pos - n * e.radius * 0.85f};
            r.polyFill(pts, 4, scale(c, 0.16f), 0.95f);
            r.polyStroke(pts, 4, 1.8f, c, 1.f);
            if (charge > 0.f) {
                r.line(e.pos, e.pos + d * (120.f + charge * 260.f), 2.f, mix(c, WHITE_C, charge), 0.5f + 0.4f * charge);
            }
            break;
        }
        case EnemyType::Splitter: {
            Vec2 pts[5];
            for (int i = 0; i < 5; ++i)
                pts[i] = e.pos + fromAngle(e.angle + TAU * i / 5.f) * e.radius;
            r.polyFill(pts, 5, scale(c, 0.16f), 0.95f);
            r.polyStroke(pts, 5, 2.f, c, 1.f);
            r.ringV(e.pos, e.radius * 0.45f, 1.2f, mix(c, WHITE_C, 0.2f), 0.8f, e.angle, e.angle + TAU);
            break;
        }
        case EnemyType::Shard: {
            Vec2 pts[3];
            for (int i = 0; i < 3; ++i)
                pts[i] = e.pos + fromAngle(e.angle + TAU * i / 3.f) * e.radius;
            r.polyFill(pts, 3, scale(c, 0.2f), 0.95f);
            r.polyStroke(pts, 3, 1.4f, c, 1.f);
            break;
        }
        case EnemyType::Orbiter: {
            r.ringV(e.pos, e.radius, 2.f, c, 1.f);
            for (int i = 0; i < 3; ++i) {
                float a = e.angle + TAU * i / 3.f;
                r.disc(e.pos + fromAngle(a) * e.radius, 2.6f, c, 1.f);
            }
            r.ringV(e.pos, e.radius + 6.f, 1.f, c, 0.3f, e.angle, e.angle + 2.f);
            break;
        }
        case EnemyType::Sentinel: {
            Vec2 pts[6];
            for (int i = 0; i < 6; ++i)
                pts[i] = e.pos + fromAngle(e.angle + TAU * i / 6.f) * e.radius;
            r.polyFill(pts, 6, scale(c, 0.14f), 0.95f);
            r.polyStroke(pts, 6, 2.f, c, 1.f);
            r.ringV(e.pos, e.radius * 0.55f, 1.5f, c, 0.9f, -e.angle, -e.angle + 3.6f);
            float ready = 1.f - clampf(e.fireT / 2.6f, 0.f, 1.f);
            r.ringV(e.pos, e.radius * 1.5f, 1.2f, c, 0.15f + ready * 0.5f, 0.f, TAU * ready);
            break;
        }
        case EnemyType::Warden: {
            Vec2 pts[8];
            for (int i = 0; i < 8; ++i)
                pts[i] = e.pos + fromAngle(e.angle + TAU * i / 8.f) * e.radius * (i % 2 ? 0.75f : 1.f);
            r.polyFill(pts, 8, scale(c, 0.14f), 0.95f);
            r.polyStroke(pts, 8, 2.4f, c, 1.f);
            r.ringV(e.pos, e.radius * 1.35f, 3.f, c, 0.35f);
            float ready = 1.f - clampf(e.fireT / 3.4f, 0.f, 1.f);
            r.ringV(e.pos, e.radius * 1.55f, 2.f, mix(c, WHITE_C, ready), 0.2f + ready * 0.6f);
            break;
        }
        case EnemyType::Boss: {
            // the hourglass: two counter-rotating triangles + clock ring
            float a = e.angle;
            Vec2 p1[3], p2[3];
            for (int i = 0; i < 3; ++i) {
                p1[i] = e.pos + fromAngle(a + TAU * i / 3.f) * (e.radius + 8.f);
                p2[i] = e.pos + fromAngle(-a * 1.3f + TAU * i / 3.f) * (e.radius * 0.62f);
            }
            r.polyFill(p1, 3, scale(c, 0.12f), 0.8f);
            r.polyStroke(p1, 3, 3.f, c, 1.f);
            r.polyStroke(p2, 3, 2.f, mix(c, WHITE_C, 0.5f), 1.f);
            r.ringV(e.pos, e.radius * 1.35f, 1.5f, c, 0.4f);
            for (int i = 0; i < 12; ++i) {
                float aa = a * 0.3f + TAU * i / 12.f;
                r.disc(e.pos + fromAngle(aa) * e.radius * 1.35f, 2.5f, c, 0.9f);
            }
            r.disc(e.pos, 9.f, WHITE_C, 0.9f);
            break;
        }
    }
    r.glowMul = 1.f;
    // health arc for tanky units
    if (e.maxHp >= 9.f) {
        float f = clampf(e.hp / e.maxHp, 0.f, 1.f);
        r.glowMul = 0.3f;
        r.ringV(e.pos, e.radius + 9.f, 1.4f, c, 0.13f);
        r.ringV(e.pos, e.radius + 9.f, 2.2f, c, 0.9f, -PI * 0.5f, -PI * 0.5f + TAU * f);
    }
}

// ---------------------------------------------------------------- bullets
static void drawBullets(Renderer& r, const World& w) {
    for (int i = 0; i < w.s.nBullets; ++i) {
        const Bullet& b = w.s.bullets[i];
        if (b.owner == BulletOwner::Player) {
            if (b.r > 8.f) {  // burn-dash flame patch
                r.disc(b.pos, b.r * 1.15f, Color::rgba(255, 120, 30), 0.35f, true);
                r.disc(b.pos, b.r * 0.6f, Color::rgba(255, 230, 150), 0.75f, true);
                continue;
            }
            Vec2 d = norm(b.vel);
            Vec2 head = b.pos;
            Vec2 tail = b.pos - d * 22.f;
            // tapered tracer: 3 segments, thin at tail
            r.line(tail, head - d * 9.f, b.r * 0.55f, Color::rgba(255, 150, 40), 0.35f,
                   false, false);
            r.line(head - d * 10.f, head, b.r * 1.15f, Color::rgba(255, 205, 90), 0.9f);
            r.disc(head, b.r * 0.7f, Color::rgba(255, 252, 230), 1.f);
        } else {
            Color c = C_EBULLET;
            // ringed energy bolt: bright core, coloured ring, soft halo
            r.disc(b.pos, b.r * 2.1f, c, 0.30f, true);
            r.ringV(b.pos, b.r * 1.75f, 2.2f, c, 1.f);
            r.disc(b.pos, b.r * 0.72f, Color::rgba(255, 235, 240), 1.f);
        }
    }
}

// ---------------------------------------------------------------- fx
static void drawParticles(Renderer& r, const World& w) {
    for (int i = 0; i < w.nParts; ++i) {
        const Particle& p = w.parts[i];
        if (p.life <= 0.f) continue;
        float k = clampf(p.life / p.maxLife, 0.f, 1.f);
        if (p.kind == 1) {
            float rad = p.size + p.grow * (1.f - k * k);
            r.ringV(p.pos, rad, 3.f * k + 0.8f, p.color, k * 0.9f);
        } else if (p.kind == 2) {
            r.line(p.pos, p.pos - norm(p.vel) * minf(20.f, len(p.vel) * 0.05f), p.size, p.color, k);
        } else {
            r.disc(p.pos, p.size * (0.4f + k * 0.6f), p.color, k);
        }
    }
    for (int i = 0; i < w.nTexts; ++i) {
        const FloatText& t = w.texts[i];
        float k = clampf(t.life / t.maxLife, 0.f, 1.f);
        r.textCentered(t.text, t.pos.x, t.pos.y, t.scale, t.color, k);
    }
}

// ---------------------------------------------------------------- hud
static void drawClock(Renderer& r, const World& w) {
    float clock = w.s.p.clock;
    float frac = clampf(clock / 30.f, 0.f, 1.f);
    Vec2 c(1116.f, 116.f);
    float R = 74.f;

    // arc background
    r.ring(c, R, 7.f, Color::rgba(40, 52, 72), 0.9f);
    Color col = mix(C_LOSS, C_GOLD, clampf(clock / 25.f, 0.f, 1.f));
    if (clock > 25.f) col = mix(C_GOLD, C_EARN, clampf((clock - 25.f) / 25.f, 0.f, 1.f));
    float a0 = -PI * 0.5f;
    float sweep = TAU * frac;
    r.ring(c, R, 7.f, col, 1.f, a0, a0 + sweep);

    // pulsing when low
    if (clock < 10.f) {
        float p = 0.5f + 0.5f * std::sin(w.colorCycle * 14.f);
        r.ring(c, R + 8.f, 2.f, C_LOSS, p * 0.7f);
    }
    // inner ticks
    for (int i = 0; i < 12; ++i) {
        float a = a0 + TAU * i / 12.f;
        Vec2 p1 = c + fromAngle(a) * (R - 12.f);
        Vec2 p2 = c + fromAngle(a) * (R - 6.f);
        r.line(p1, p2, 1.5f, Color::rgba(90, 110, 140), 0.8f);
    }
    r.ring(c, R - 22.f, 1.f, col, 0.25f);

    char buf[16];
    std::snprintf(buf, sizeof(buf), "%.2f", clock);
    float sc = clock >= 100.f ? 4.5f : 5.5f;
    r.textCentered(buf, c.x, c.y - 6.f * sc, sc, mix(WHITE_C, col, 0.45f));
    r.textCentered("TIME", c.x, c.y + 42.f, 2.f, Color::rgba(140, 160, 190));
}

static void drawBars(Renderer& r, const World& w) {
    const Player& p = w.s.p;
    // dash cooldown
    float d = 1.f - clampf(p.dashCd / (tune::DASH_CD * w.st.dashCdMul), 0.f, 1.f);
    Vec2 c(82.f, 604.f);
    r.ring(c, 26.f, 5.f, Color::rgba(40, 52, 72), 0.9f);
    r.ring(c, 26.f, 5.f, d >= 1.f ? Color::rgba(130, 230, 255) : Color::rgba(70, 120, 170), 1.f,
           -PI * 0.5f, -PI * 0.5f + TAU * d);
    r.textCentered("DASH", c.x, c.y + 6.f, 1.6f, d >= 1.f ? WHITE_C : Color::rgba(120, 140, 160));

    // rewind charges
    float cost = tune::REWIND_COST * w.st.rewindMul;
    bool can = p.clock > cost + 0.5f && w.s.rewindCharges > 0;
    Vec2 c2(164.f, 604.f);
    r.ringV(c2, 26.f, 5.f, Color::rgba(40, 52, 72), 0.9f);
    if (can) r.ringV(c2, 26.f, 5.f, C_REWIND, 1.f, -PI * 0.5f,
                     -PI * 0.5f + TAU * clampf((float)w.s.rewindCharges / (float)w.s.rewindMax, 0.f, 1.f));
    r.textCentered("REW", c2.x, c2.y + 6.f, 1.6f, can ? C_REWIND : Color::rgba(70, 85, 105));
    // charge pips
    for (int i = 0; i < w.s.rewindMax; ++i) {
        float px = c2.x - (float)(w.s.rewindMax - 1) * 7.f + (float)i * 14.f;
        bool on = i < w.s.rewindCharges;
        r.disc(Vec2(px, c2.y + 38.f), 4.2f, on ? C_REWIND : Color::rgba(46, 58, 76), 1.f, false, false);
    }
    char cb[12];
    std::snprintf(cb, sizeof(cb), "-%.1fs", cost);
    r.textCentered(cb, c2.x, c2.y + 54.f, 1.5f, can ? C_REWIND : Color::rgba(70, 85, 105));

    // combo
    if (w.s.combo > 1) {
        float k = clampf(w.s.comboT / tune::COMBO_WINDOW, 0.f, 1.f);
        char buf[32];
        std::snprintf(buf, sizeof(buf), "x%d COMBO", w.s.combo);
        r.textCentered(buf, 640.f, 96.f, 2.8f, mix(C_GOLD, WHITE_C, k * 0.3f), 0.35f + k * 0.65f);
    }
}

static void drawTopInfo(Renderer& r, const World& w) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "SCORE %07.0f", w.s.score);
    r.text(buf, 40.f, 36.f, 2.6f, Color::rgba(220, 235, 255));
    std::snprintf(buf, sizeof(buf), "WAVE %d", w.s.wave);
    r.text(buf, 40.f, 72.f, 2.0f, Color::rgba(140, 170, 210));
    std::snprintf(buf, sizeof(buf), "KILLS %d", w.s.kills);
    r.textRight(buf, 960.f, 36.f, 2.0f, Color::rgba(140, 170, 210));
}

// wave banner
static void drawBanner(Renderer& r, const World& w) {
    if (w.bannerT <= 0.f) return;
    float k = clampf(w.bannerT / 0.6f, 0.f, 1.f);
    float a = clampf(w.bannerT, 0.f, 1.f);
    float y = 300.f - (1.f - k) * 20.f;
    r.textCentered(w.banner, 640.f, y, 5.f, Color::rgba(230, 245, 255), a * 0.95f);
    float wl = Renderer::textWidth(w.banner, 5.f);
    r.line(Vec2(640.f - wl * 0.5f - 20.f, y + 48.f), Vec2(640.f + wl * 0.5f + 20.f, y + 48.f), 2.f,
           C_REWIND, a * 0.8f);
}


// ---------------------------------------------------------------- upgrade icons
// Each upgrade gets a procedural glyph so the menu reads at a glance.
static void drawUpgradeIcon(Renderer& r, Vec2 c, int kind, Color accent, float t) {
    Color c1 = accent;
    Color c2 = mix(accent, WHITE_C, 0.6f);
    switch (kind) {
        case 0: { // Overclock - lightning bolt
            Vec2 p[4] = {c + Vec2(6, -30), c + Vec2(-14, 4), c + Vec2(0, 4), c + Vec2(-6, 30),
                         };
            (void)p;
            Vec2 bolt[6] = {c + Vec2(5, -30), c + Vec2(-16, 2), c + Vec2(-2, 2),
                            c + Vec2(-6, 30), c + Vec2(16, -2), c + Vec2(2, -2)};
            r.polyFill(bolt, 6, scale(c1, 0.5f), 0.75f);
            r.polyStroke(bolt, 6, 1.6f, c1, 1.f);
            break;
        }
        case 1: { // Heavy Rounds - fat shell
            r.rect(c.x - 12, c.y - 22, 24, 34, scale(c1, 0.35f), 0.8f);
            Vec2 p[3] = {c + Vec2(-12, -22), c + Vec2(12, -22), c + Vec2(0, -34)};
            r.polyStroke(p, 3, 1.6f, c1, 1.f);
            r.line(c + Vec2(-12, -22), c + Vec2(-12, 12), 1.6f, c1);
            r.line(c + Vec2(12, -22), c + Vec2(12, 12), 1.6f, c1);
            r.line(c + Vec2(-12, 12), c + Vec2(12, 12), 1.6f, c1);
            r.line(c + Vec2(0, -40), c + Vec2(0, 22), 2.f, c2, 0.6f);
            break;
        }
        case 2: { // Twin Shot - two arrows
            for (int i = -1; i <= 1; i += 2) {
                Vec2 a = c + Vec2(0, i * 12);
                r.line(a + Vec2(-26, 0), a + Vec2(16, 0), 2.4f, c1);
                r.line(a + Vec2(16, 0), a + Vec2(6, -7), 2.4f, c1);
                r.line(a + Vec2(16, 0), a + Vec2(6, 7), 2.4f, c1);
            }
            break;
        }
        case 3: { // Pierce - arrow through plate
            r.rect(c.x - 4, c.y - 26, 8, 52, scale(c1, 0.4f), 0.8f);
            r.line(c + Vec2(-30, 0), c + Vec2(30, 0), 2.6f, c2);
            r.line(c + Vec2(30, 0), c + Vec2(18, -9), 2.6f, c2);
            r.line(c + Vec2(30, 0), c + Vec2(18, 9), 2.6f, c2);
            break;
        }
        case 4: { // Afterburner - flame
            Vec2 f[7] = {c + Vec2(0, -34), c + Vec2(14, -6), c + Vec2(8, 6), c + Vec2(16, 6),
                         c + Vec2(0, 32), c + Vec2(-16, 6), c + Vec2(-8, -2)};
            r.polyFill(f, 7, scale(c1, 0.4f), 0.7f);
            r.polyStroke(f, 7, 1.6f, c1, 1.f);
            break;
        }
        case 5: { // Harvest - plus in circle
            r.ring(c, 28.f, 2.f, c1, 0.9f);
            r.line(c + Vec2(0, -16), c + Vec2(0, 16), 3.4f, c2);
            r.line(c + Vec2(-16, 0), c + Vec2(16, 0), 3.4f, c2);
            break;
        }
        case 6: { // Ricochet - zigzag
            Vec2 z[5] = {c + Vec2(-28, -12), c + Vec2(-10, 14), c + Vec2(6, -14),
                         c + Vec2(22, 10), c + Vec2(32, -6)};
            r.polyStroke(z, 5, 2.6f, c1, 1.f, false);
            r.disc(z[4], 4.f, c2);
            break;
        }
        case 7: { // Orbital Drone - planet + moon
            r.ring(c, 22.f, 2.2f, c1, 1.f);
            r.ring(c, 8.f, 2.f, c2, 1.f);
            r.ring(c, 34.f, 1.2f, c1, 0.45f);
            float a = t * 2.f;
            r.disc(c + fromAngle(a) * 34.f, 4.f, c2, 1.f);
            break;
        }
        case 8: { // Slow Field - concentric
            r.ring(c, 30.f, 1.6f, c1, 0.35f);
            r.ring(c, 20.f, 1.6f, c1, 0.6f);
            r.ring(c, 10.f, 1.6f, c1, 0.9f);
            r.disc(c, 4.f, c2);
            break;
        }
        case 9: { // Glass Cannon - shard
            Vec2 g[4] = {c + Vec2(-20, 26), c + Vec2(-6, -26), c + Vec2(22, -10), c + Vec2(10, 24)};
            r.polyFill(g, 4, scale(c1, 0.3f), 0.8f);
            r.polyStroke(g, 4, 1.6f, c1, 1.f);
            r.line(c + Vec2(-20, 26), c + Vec2(22, -10), 1.f, c2, 0.7f);
            break;
        }
        case 10: { // Chrono Sink - clock with reverse arrow
            r.ring(c, 26.f, 2.2f, c1, 1.f);
            r.line(c, c + Vec2(0, -14), 2.f, c2);
            r.line(c, c + Vec2(-10, 6), 2.f, c2);
            r.ring(c, 32.f, 1.6f, c1, 0.6f, PI * 0.7f, PI * 1.7f);
            Vec2 ah = c + Vec2(std::cos(PI * 1.7f) * 32.f, std::sin(PI * 1.7f) * 32.f);
            r.line(ah, ah + Vec2(-8, 6), 2.f, c1);
            break;
        }
        default: { // 11 Overcharge - battery
            r.rect(c.x - 16, c.y - 24, 32, 48, scale(c1, 0.3f), 0.8f);
            r.line(c + Vec2(-16, -24), c + Vec2(16, -24), 2.f, c1);
            r.line(c + Vec2(-16, 24), c + Vec2(16, 24), 2.f, c1);
            r.line(c + Vec2(-16, -24), c + Vec2(-16, 24), 2.f, c1);
            r.line(c + Vec2(16, -24), c + Vec2(16, 24), 2.f, c1);
            r.rect(c.x - 6, c.y - 36, 12, 10, c1, 1.f);
            Vec2 bolt[4] = {c + Vec2(4, -16), c + Vec2(-8, 4), c + Vec2(0, 4), c + Vec2(-4, 16)};
            r.polyStroke(bolt, 4, 2.f, c2, 1.f, false);
            break;
        }
    }
}


// wraps into up to 2 lines at ~20 chars
static void drawCardText(Renderer& r, const char* desc, float cx, float y, Color col) {
    char line1[48] = {0}, line2[48] = {0};
    int n = (int)std::strlen(desc);
    int split = -1;
    int bestDiff = 999;
    for (int i = 1; i < n; ++i) {
        if (desc[i] == ' ') {
            int diff = std::abs(i - n / 2);
            if (diff < bestDiff) { bestDiff = diff; split = i; }
        }
    }
    if (n <= 22 || split < 0) {
        r.textCentered(desc, cx, y, 1.85f, col);
        return;
    }
    std::memcpy(line1, desc, split);
    line1[split] = 0;
    std::snprintf(line2, sizeof(line2), "%s", desc + split + 1);
    r.textCentered(line1, cx, y, 1.85f, col);
    r.textCentered(line2, cx, y + 22.f, 1.85f, col);
}

// ---------------------------------------------------------------- overlays
static void drawUpgradeMenu(Renderer& r, const World& w, int hover = -1) {
    // dim
    r.rect(0, 0, 1280, 720, Color::rgba(4, 6, 12), 0.82f);
    r.textCentered("CHOOSE AN UPGRADE", 640.f, 150.f, 4.f, Color::rgba(235, 245, 255));
    r.textCentered("the clock does not stop for you", 640.f, 196.f, 2.f, Color::rgba(120, 145, 180));

    for (int i = 0; i < 3; ++i) {
        if (w.pendingUpgrades[i] < 0) continue;
        Upgrade u = (Upgrade)w.pendingUpgrades[i];
        float x = 140.f + (float)i * 350.f;
        float y = 260.f;
        float cw = 300.f, ch = 260.f;
        Color accent = (i == 0) ? C_PLAYER : (i == 1) ? C_GOLD : C_EARN;
        if (i == hover) accent = mix(accent, WHITE_C, 0.55f);
        // panel
        r.rect(x, y, cw, ch, i == hover ? Color::rgba(22, 34, 54) : Color::rgba(12, 18, 30), 0.97f);
        if (i == hover) {
            Vec2 glowPts[4] = {Vec2(x - 6, y - 6), Vec2(x + cw + 6, y - 6),
                               Vec2(x + cw + 6, y + ch + 6), Vec2(x - 6, y + ch + 6)};
            r.polyStroke(glowPts, 4, 1.5f, accent, 0.6f);
        }
        r.rect(x, y, cw, 6.f, accent, 0.9f);
        r.line(Vec2(x, y), Vec2(x + cw, y), 2.f, accent, 0.7f);
        r.line(Vec2(x, y + ch), Vec2(x + cw, y + ch), 2.f, accent, 0.7f);
        r.line(Vec2(x, y), Vec2(x, y + ch), 2.f, accent, 0.7f);
        r.line(Vec2(x + cw, y), Vec2(x + cw, y + ch), 2.f, accent, 0.7f);

        // icon
        Vec2 ic(x + cw * 0.5f, y + 72.f);
        int kind = (int)u;
        drawUpgradeIcon(r, ic, kind, accent, w.colorCycle);

        r.textCentered(upgradeName(u), x + cw * 0.5f, y + 126.f, 2.4f, WHITE_C);
        drawCardText(r, upgradeDesc(u), x + cw * 0.5f, y + 172.f, Color::rgba(160, 185, 215));
        char buf[32];
        std::snprintf(buf, sizeof(buf), "RANK %d -> %d", w.st.stacks[(int)u],
                      w.st.stacks[(int)u] + 1);
        r.textCentered(buf, x + cw * 0.5f, y + 212.f, 1.8f, accent);
        std::snprintf(buf, sizeof(buf), "[ %d ]", i + 1);
        r.textCentered(buf, x + cw * 0.5f, y + ch + 18.f, 2.2f, accent, 0.9f);
    }
}


// ---------------------------------------------------------------- title
void renderTitle(Renderer& r, float t, int selected) {
    const Color bg = Color::rgba(7, 9, 15);
    r.clearFrame(bg);
    // slow rotating grid + corner brackets
    for (float y = 40.f; y < 700.f; y += 46.f)
        for (float x = 40.f; x < 1260.f; x += 46.f) {
            float d = std::sqrt((x - 640) * (x - 640) + (y - 360) * (y - 360));
            float pul = 0.5f + 0.5f * std::sin(t * 0.9f - d * 0.012f);
            r.disc(x, y, 1.2f, C_GRID, 0.25f + pul * 0.3f, false, false);
        }
    // decorative hourglass in the background
    Vec2 hc(640.f, 400.f);
    float s = 1.f + 0.03f * std::sin(t * 1.4f);
    Vec2 up[3] = {hc + Vec2(-150, -230) * s, hc + Vec2(150, -230) * s, hc + Vec2(0, -10) * s};
    Vec2 dn[3] = {hc + Vec2(-150, 230) * s, hc + Vec2(150, 230) * s, hc + Vec2(0, -10) * s};
    r.polyStroke(up, 3, 2.f, Color::rgba(95, 65, 120), 0.5f);
    r.polyStroke(dn, 3, 2.f, Color::rgba(95, 65, 120), 0.5f);
    r.ringV(hc, 250.f, 1.f, Color::rgba(110, 75, 150), 0.18f);
    // falling sand grains inside the glass
    for (int i = 0; i < 26; ++i) {
        float frac = std::fmod(t * 0.35f + (float)i * 0.137f, 1.f);
        float width = 140.f * (1.f - frac * 0.55f);
        float x = hc.x + std::sin((float)i * 12.9898f) * width;
        float y = hc.y - 210.f + frac * 200.f;
        r.disc(Vec2(x, y), 1.6f, Color::rgba(200, 140, 255), 0.35f * (1.f - frac), false, false);
    }

    // title
    const char* title = "BURN RATE";
    float wob = 0.6f * std::sin(t * 2.f);
    r.textCentered(title, 640.f, 150.f, 11.f, Color::rgba(255, 250, 240));
    r.textCentered(title, 640.f + wob, 152.f, 11.f, Color::rgba(255, 60, 120), 0.35f);
    r.textCentered("TIME IS YOUR HEALTH. TIME IS YOUR AMMO.", 640.f, 262.f, 2.4f,
                   Color::rgba(150, 180, 215));

    // menu
    const char* items[3] = {"START RUN", "HOW TO PLAY", "QUIT"};
    for (int i = 0; i < 3; ++i) {
        bool sel = (i == selected);
        Color c = sel ? Color::rgba(255, 245, 200) : Color::rgba(110, 135, 165);
        r.textCentered(items[i], 640.f, 380.f + i * 56.f, 3.4f, c);
        if (sel) {
            r.textCentered(">", 560.f, 380.f + i * 56.f, 3.4f, C_LOSS);
        }
    }
    r.textCentered("WASD MOVE   MOUSE AIM   CLICK FIRE   SPACE DASH   SHIFT REWIND",
                   640.f, 620.f, 1.9f, Color::rgba(120, 145, 175));
    r.textCentered("W/S SELECT   ENTER CONFIRM", 640.f, 650.f, 1.9f, Color::rgba(90, 110, 135));
}

void renderHelp(Renderer& r, float t) {
    r.clearFrame(Color::rgba(7, 9, 15));
    r.textCentered("HOW TO PLAY", 640.f, 60.f, 5.f, Color::rgba(255, 245, 230));
    const char* lines[] = {
        "YOU START WITH 60 SECONDS. WHEN IT HITS ZERO, YOU ARE DEAD.",
        "",
        "EVERY SHOT SPENDS TIME.  HITS TAKEN COST SECONDS.  KILLS REFUND TIME.",
        "GRAZING ENEMY BULLETS EARNS A LITTLE TIME.  COMBO KILLS MULTIPLY SCORE.",
        "",
        "REWIND (SHIFT) BURNS 4 SECONDS TO UNDO THE LAST 1.5 SECONDS OF THE FIGHT.",
        "USE IT TO UN-TAKE A HIT, OR TO RE-ROLL A BAD CORNER.",
        "",
        "WASD / ARROWS    MOVE",
        "MOUSE           AIM",
        "LEFT CLICK      FIRE (HOLD)",
        "SPACE           DASH  (brief invulnerability)",
        "SHIFT           REWIND",
        "ESC             PAUSE",
        "F11             FULLSCREEN",
    };
    float y = 150.f;
    for (const char* l : lines) {
        r.text(l, 180.f, y, 2.2f, Color::rgba(200, 220, 240));
        y += 30.f;
    }
    r.textCentered("PRESS ENTER OR ESC TO GO BACK", 640.f, 640.f, 2.2f,
                   mix(C_REWIND, WHITE_C, 0.4f + 0.3f * std::sin(t * 3.f)));
}

// ---------------------------------------------------------------- pause
static void drawPauseOverlay(Renderer& r, const World& w, float t, int sel) {
    r.rect(0, 0, 1280, 720, Color::rgba(4, 6, 12), 0.80f);
    r.textCentered("PAUSED", 640.f, 210.f, 6.f, Color::rgba(235, 245, 255));
    r.textCentered("the clock is waiting for you", 640.f, 280.f, 1.9f,
                   Color::rgba(120, 145, 180));
    const char* items[2] = {"RESUME", "QUIT TO TITLE"};
    for (int i = 0; i < 2; ++i) {
        bool on = i == sel;
        Color c = on ? Color::rgba(255, 245, 200) : Color::rgba(110, 135, 165);
        r.textCentered(items[i], 640.f, 380.f + i * 58.f, 3.2f, c);
        if (on) r.textCentered(">", 540.f, 380.f + i * 58.f, 3.2f, C_LOSS);
    }
    char buf[64];
    std::snprintf(buf, sizeof(buf), "TIME LEFT %.2fs   WAVE %d   SCORE %.0f", w.s.p.clock,
                  w.s.wave, w.s.score);
    r.textCentered(buf, 640.f, 550.f, 2.f, Color::rgba(140, 170, 205));
    float pul = 0.5f + 0.5f * std::sin(t * 3.f);
    r.textCentered("ESC RESUME   W/S SELECT   ENTER CONFIRM", 640.f, 620.f, 1.8f,
                   Color::rgba(100, 125, 155), 0.5f + pul * 0.5f);
}

// ---------------------------------------------------------------- main
void renderWorld(Renderer& r, const World& w, int hoverUpgrade) {
    drawBackground(r, w);

    // slow field
    if (w.st.slowRadius > 0.f) {
        r.ringV(w.s.p.pos, w.st.slowRadius, 1.4f, Color::rgba(90, 190, 255), 0.20f);
        r.ringV(w.s.p.pos, w.st.slowRadius, 1.0f, Color::rgba(90, 190, 255), 0.10f, 0.f,
               TAU * 0.5f);
    }

    // arena-projected offsets for shake
    for (int i = 0; i < w.s.nEnemies; ++i) drawEnemy(r, w.s.enemies[i], w.colorCycle);
    drawBullets(r, w);
    drawPlayer(r, w);
    drawParticles(r, w);

    // vignette flash overlays
    if (w.flashRed > 0.01f) {
        for (int i = 0; i < 3; ++i) {
            float k = w.flashRed * (0.2f - i * 0.05f);
            r.rect(0, 0, 1280, 6 + i * 10, Color::rgba(255, 40, 40), k);
            r.rect(0, 720 - 6 - i * 10, 1280, 6 + i * 10, Color::rgba(255, 40, 40), k);
        }
    }

    if (!w.s.dead) {
        drawClock(r, w);
        drawBars(r, w);
        drawTopInfo(r, w);
    }

    // rewind indicator
    if (w.s.rewinding) {
        for (int i = 0; i < 10; ++i) {
            float y = std::fmod(w.colorCycle * 1200.f + i * 72.f, 720.f);
            r.rect(0, y, 1280, 3.f, C_REWIND, 0.12f);
        }
        r.textCentered("REWINDING", 640.f, 90.f, 3.2f, C_REWIND, 0.9f);
    }

    drawBanner(r, w);

    if (w.paused) {
        drawUpgradeMenu(r, w, hoverUpgrade);
    }

    // whole-screen camera shake
    if (w.shake > 0.5f) {
        int offx = (int)w.shakeOff.x, offy = (int)w.shakeOff.y;
        if (offx != 0 || offy != 0) {
            Canvas& cv = r.main;
            std::vector<uint32_t> tmp(cv.px.size());
            for (int y = 0; y < cv.h; ++y) {
                int sy = y - offy;
                for (int x = 0; x < cv.w; ++x) {
                    int sxx = x - offx;
                    if ((unsigned)sxx >= (unsigned)cv.w || (unsigned)sy >= (unsigned)cv.h) {
                        tmp[(size_t)y * cv.w + x] = 0xFF090B10u;
                    } else {
                        tmp[(size_t)y * cv.w + x] = cv.px[(size_t)sy * cv.w + sxx];
                    }
                }
            }
            cv.px.swap(tmp);
        }
    }
}

void renderPause(Renderer& r, const World& w, float t, int sel) {
    renderWorld(r, w, -1);
    drawPauseOverlay(r, w, t, sel);
}

void renderDeath(Renderer& r, const World& w, float best) {
    float k = clampf(w.s.deadT / 1.2f, 0.f, 1.f);
    r.rect(0, 0, 1280, 720, Color::rgba(5, 6, 10), 0.965f * k);
    // panel
    float pw = 720.f, ph = 470.f;
    float px = 640.f - pw * 0.5f, py = 120.f;
    r.rect(px, py, pw, ph, Color::rgba(9, 12, 19), 0.995f * k);
    r.rect(px, py, pw, 4.f, Color::rgba(255, 80, 110), k);
    r.line(Vec2(px, py), Vec2(px, py + ph), 1.5f, Color::rgba(70, 95, 130), 0.9f * k);
    r.line(Vec2(px + pw, py), Vec2(px + pw, py + ph), 1.5f, Color::rgba(70, 95, 130), 0.9f * k);
    r.line(Vec2(px, py + ph), Vec2(px + pw, py + ph), 1.5f, Color::rgba(70, 95, 130), 0.9f * k);

    r.textCentered("TIME UP", 640.f, py + 48.f, 7.f, Color::rgba(255, 240, 225), k);
    r.textCentered("the clock ran out", 640.f, py + 130.f, 1.8f, Color::rgba(130, 155, 185), k);

    float y = py + 190.f;
    char buf[64];
    auto row = [&](const char* label, const char* value, Color c, float sc) {
        r.text(label, px + 90.f, y, sc, Color::rgba(150, 175, 205), k);
        r.textRight(value, px + pw - 90.f, y, sc, c, k);
        r.line(Vec2(px + 90.f, y + sc * 9.f), Vec2(px + pw - 90.f, y + sc * 9.f), 1.f,
               Color::rgba(40, 56, 78), 0.8f * k);
        y += 54.f;
    };
    std::snprintf(buf, sizeof(buf), "%.0f", w.s.score);
    row("SCORE", buf, WHITE_C, 3.2f);
    std::snprintf(buf, sizeof(buf), "%d", w.s.wave);
    row("WAVE", buf, WHITE_C, 2.6f);
    std::snprintf(buf, sizeof(buf), "%d", w.s.kills);
    row("KILLS", buf, WHITE_C, 2.6f);
    std::snprintf(buf, sizeof(buf), "%.0f", best);
    row("BEST", buf, C_GOLD, 2.6f);

    // time economy summary - the stat that matters in this game
    r.textCentered("TIME ECONOMY", 640.f, py + ph - 96.f, 1.7f, Color::rgba(120, 145, 175), k);
    std::snprintf(buf, sizeof(buf), "SPENT %.1fs   EARNED %.1fs   REWINDS %d", w.s.timeSpent,
                  w.s.timeEarned, w.s.rewinds);
    r.textCentered(buf, 640.f, py + ph - 70.f, 1.8f, C_REWIND, k);

    if (k >= 1.f) {
        float pul = 0.5f + 0.5f * std::sin(w.colorCycle * 3.f);
        r.textCentered("PRESS R OR ENTER TO REBUILD THE CLOCK", 640.f, py + ph + 40.f, 2.4f,
                       C_REWIND, 0.45f + pul * 0.55f);
    }
}

} // namespace br
