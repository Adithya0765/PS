// Headless harness: runs the real simulation + renderer on Linux and dumps frames
// as TGA so we can eyeball the visuals and validate balance without a GPU.
#include "../src/sim/sim.h"
#include "../src/render/render.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace br;

static void writeTGA(const char* path, const Canvas& c) {
    FILE* f = fopen(path, "wb");
    if (!f) return;
    uint8_t hdr[18] = {0};
    hdr[2] = 2;
    hdr[12] = (uint8_t)(c.w & 255);
    hdr[13] = (uint8_t)(c.w >> 8);
    hdr[14] = (uint8_t)(c.h & 255);
    hdr[15] = (uint8_t)(c.h >> 8);
    hdr[16] = 32;
    hdr[17] = 0x28;  // top-left origin
    fwrite(hdr, 1, 18, f);
    // TGA is BGRA; our buffer is RGBA in memory
    std::vector<uint8_t> out(c.px.size() * 4);
    for (size_t i = 0; i < c.px.size(); ++i) {
        uint32_t v = c.px[i];
        out[i * 4 + 0] = (uint8_t)((v >> 16) & 255);
        out[i * 4 + 1] = (uint8_t)((v >> 8) & 255);
        out[i * 4 + 2] = (uint8_t)(v & 255);
        out[i * 4 + 3] = 255;
    }
    fwrite(out.data(), 1, out.size(), f);
    fclose(f);
}

// simple bot: aims at nearest enemy, strafes away from threats
static Input botInput(World& w, float t) {
    Input in;
    Player& p = w.s.p;
    int best = -1;
    float bd = 1e9f;
    for (int i = 0; i < w.s.nEnemies; ++i) {
        Enemy& e = w.s.enemies[i];
        if (!e.alive) continue;
        float d = lenSq(e.pos - p.pos);
        if (d < bd) { bd = d; best = i; }
    }
    if (best >= 0) {
        Enemy& e = w.s.enemies[best];
        Vec2 dir = norm(e.pos - p.pos);
        // lead the target
        in.aimPoint = e.pos + e.vel * (len(e.pos - p.pos) / w.st.bulletSpeed);
        in.fire = true;
    } else {
        in.aimPoint = p.pos + Vec2(1, 0) * 100.f;
        in.fire = false;
    }
    // dodge nearest enemy bullet
    Vec2 threat(0, 0);
    float tBest = 1e9f;
    for (int i = 0; i < w.s.nBullets; ++i) {
        Bullet& b = w.s.bullets[i];
        if (b.owner != BulletOwner::Enemy) continue;
        Vec2 rel = p.pos - b.pos;
        float d = len(rel);
        if (d > 220.f) continue;
        if (dot(norm(b.vel), norm(rel)) > 0.75f && d < tBest) {
            tBest = d;
            threat = norm(rel) + perp(norm(b.vel)) * 0.8f;
        }
    }
    Vec2 mv(0, 0);
    if (best >= 0) {
        Vec2 away = norm(p.pos - w.s.enemies[best].pos);
        mv = away * 0.4f;
    }
    mv += threat * 1.2f;
    mv += Vec2(std::sin(t * 1.7f) * 0.9f, std::cos(t * 1.3f) * 0.9f);
    if (len(mv) > 0.01f) mv = norm(mv);
    in.move = mv;
    in.dash = (t > 2.f && std::fmod(t, 3.1f) < 0.02f);
    in.rewind = (getenv("BR_REWIND") != nullptr) && (t > 8.f && std::fmod(t, 6.f) < 0.02f);
    return in;
}

int main(int argc, char** argv) {
    int frames = argc > 1 ? atoi(argv[1]) : 0;
    const char* outdir = argc > 2 ? argv[2] : "frames";
    bool render = frames > 0;

    Renderer r;
    if (render) r.init(1280, 720);

    World w;
    uint32_t seed = 12345u;
    if (const char* e = getenv("BR_SEED")) seed = (uint32_t)atoi(e);
    worldReset(w, seed);
    const float dt = 1.f / (float)tune::TICK_HZ;
    float t = 0.f;
    int frameNo = 0;
    int shotEvery = argc > 3 ? atoi(argv[3]) : 120;
    int shotIdx = 0;

    float maxWave = 0;
    int snapshots = 0;
    float lastReport = 0.f;

    int limitS = 240;
    if (const char* e = getenv("BR_LIMIT")) limitS = atoi(e);
    for (int step = 0; step < tune::TICK_HZ * limitS && !w.s.dead; ++step) {
        Input in = botInput(w, t);
        if (w.paused) {
            // take the first upgrade automatically
            for (int i = 0; i < 3; ++i) {
                if (w.pendingUpgrades[i] >= 0) {
                    applyUpgrade(w, (Upgrade)w.pendingUpgrades[i]);
                    break;
                }
            }
            w.paused = 0;
            startNextWave(w);
        }
        worldStep(w, in, dt);
        t += dt;
        if (w.s.wave > maxWave) maxWave = (float)w.s.wave;

        if (t - lastReport > 10.f) {
            printf("      player=(%.0f,%.0f) dead=%d inv=%.2f\n", w.s.p.pos.x, w.s.p.pos.y,
                   (int)w.s.dead, w.s.p.invuln);
            lastReport = t;
            printf("t=%5.1f wave=%2d clock=%6.2f kills=%3d combo=%2d en=%2d bul=%3d rew=%d score=%6.0f\n",
                   t, w.s.wave, w.s.p.clock, w.s.kills, w.s.combo, w.s.nEnemies, w.s.nBullets,
                   w.s.rewinds, w.s.score);
        }

        if (render && ((step % shotEvery) == 0) && shotIdx < frames) {
            renderWorld(r, w, -1);
            r.composite(0.55f, 0.05f, 0.06f, (uint32_t)step);
            char path[512];
            std::snprintf(path, sizeof(path), "%s/frame_%03d.tga", outdir, shotIdx++);
            writeTGA(path, r.main);
            ++snapshots;
        }
        frameNo++;
    }
    printf("\n=== RUN RESULT ===\n");
    printf("survived %.1fs sim / %.1f real-ish, wave %d, kills %d, score %.0f\n", t, t, w.s.wave,
           w.s.kills, w.s.score);
    printf("dead=%d  peak wave=%d  frames=%d snaps=%d\n", (int)w.s.dead, (int)maxWave, frameNo,
           snapshots);
    return 0;
}
