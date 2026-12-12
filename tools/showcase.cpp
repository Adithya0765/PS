// Controlled showcase: one of each enemy + FX, for art review. Not shipped in the game.
#include "../src/sim/sim.h"
#include "../src/render/render.h"
#include <cstdio>
#include <vector>

using namespace br;

static void writeTGA(const char* path, const Canvas& c) {
    FILE* f = fopen(path, "wb");
    if (!f) return;
    uint8_t hdr[18] = {0};
    hdr[2] = 2;
    hdr[12] = (uint8_t)(c.w & 255); hdr[13] = (uint8_t)(c.w >> 8);
    hdr[14] = (uint8_t)(c.h & 255); hdr[15] = (uint8_t)(c.h >> 8);
    hdr[16] = 32; hdr[17] = 0x28;
    fwrite(hdr, 1, 18, f);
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

int main(int argc, char** argv) {
    const char* out = argc > 1 ? argv[1] : "showcase.tga";
    int mode = argc > 2 ? atoi(argv[2]) : 0;

    World w;
    worldReset(w, 777);
    w.s.wave = 4;
    w.s.p.pos = Vec2(300, 360);
    w.s.p.aim = -0.5f;
    w.s.p.trailN = 12;
    for (int i = 0; i < 12; ++i) w.s.p.trail[i] = w.s.p.pos - Vec2(9.f * i, 3.f * i);
    w.st.drones = 2;
    w.st.slowRadius = 150.f;
    worldStep(w, Input{}, 1.f / 120.f);

    // enemies in a row
    struct Spec { EnemyType t; float x, y; };
    Spec specs[] = {
        {EnemyType::Drone, 520, 200},   {EnemyType::Lancer, 700, 200},
        {EnemyType::Splitter, 880, 210}, {EnemyType::Shard, 1010, 250},
        {EnemyType::Orbiter, 560, 380},  {EnemyType::Sentinel, 730, 420},
        {EnemyType::Warden, 930, 400},   {EnemyType::Boss, 700, 580},
    };
    w.s.nEnemies = 0;
    for (auto& sp : specs) {
        Enemy& e = w.s.enemies[w.s.nEnemies++];
        e = Enemy{};
        e.alive = true;
        e.type = sp.t;
        e.pos = Vec2(sp.x, sp.y);
        e.hp = e.maxHp = enemyHp(sp.t, 4);
        e.radius = enemyRadius(sp.t);
        e.angle = 0.6f;
        e.fireT = 1.2f;
    }
    // a telegraphing spawn
    Enemy& tg = w.s.enemies[w.s.nEnemies++];
    tg = Enemy{};
    tg.alive = true; tg.type = EnemyType::Drone; tg.pos = Vec2(330, 200);
    tg.radius = 13; tg.telegraph = 0.3f;

    // bullets
    w.s.nBullets = 0;
    for (int i = 0; i < 8; ++i) {
        Bullet& b = w.s.bullets[w.s.nBullets++];
        b = Bullet{};
        b.pos = Vec2(330.f + i * 26.f, 440.f);
        b.vel = Vec2(700, -120);
        b.r = 3.4f;
        b.owner = BulletOwner::Player;
    }
    for (int i = 0; i < 9; ++i) {
        Bullet& b = w.s.bullets[w.s.nBullets++];
        b = Bullet{};
        b.pos = Vec2(420.f + i * 34.f, 300.f);
        float a = -0.9f + i * 0.22f;
        b.vel = fromAngle(a) * 300.f;
        b.r = 4.2f;
        b.owner = BulletOwner::Enemy;
    }

    // particles
    w.nParts = 0;
    for (int i = 0; i < 26; ++i) {
        Particle p;
        p.pos = Vec2(1150, 540) + fromAngle(i * 0.7f) * (10.f + i * 3.f);
        p.vel = fromAngle(i * 0.7f) * 120.f;
        p.life = p.maxLife = 0.5f;
        p.size = 2.6f;
        p.color = i % 3 ? Color::rgba(255, 120, 60) : Color::rgba(255, 230, 150);
        pushParticle(w, p);
    }
    pushShockwave(w, Vec2(1150, 540), Color::rgba(255, 120, 60), 150.f, 0.4f);
    w.texts[0] = FloatText{};
    w.nTexts = 1;
    w.texts[0].pos = Vec2(1120, 470);
    w.texts[0].life = w.texts[0].maxLife = 0.9f;
    w.texts[0].color = Color::rgba(120, 255, 190);
    w.texts[0].scale = 2.f;
    std::snprintf(w.texts[0].text, sizeof(w.texts[0].text), "+1.35");

    w.s.combo = 7;
    w.s.comboT = 2.f;
    w.s.score = 12450;
    w.s.kills = 87;
    w.bannerT = 0.f;
    w.colorCycle = 1.7f;

    Renderer r;
    r.init(1280, 720);
    if (mode == 1) {
        w.paused = 1;
        w.pendingUpgrades[0] = 0;
        w.pendingUpgrades[1] = 7;
        w.pendingUpgrades[2] = 3;
    } else if (mode == 2) {
        w.s.dead = true;
        w.s.deadT = 2.f;
    }
    if (mode == 3) {
        // dense combat scene for the store shot
        w.s.nEnemies = 0;
        w.s.nBullets = 0;
        EnemyType types[] = {EnemyType::Drone, EnemyType::Lancer, EnemyType::Splitter,
                             EnemyType::Orbiter, EnemyType::Sentinel, EnemyType::Warden,
                             EnemyType::Shard, EnemyType::Drone, EnemyType::Lancer};
        float px[] = {420, 640, 860, 1020, 760, 300, 560, 950, 200};
        float py[] = {180, 240, 170, 320, 460, 520, 620, 600, 380};
        float angs[] = {0.4f, 2.1f, 5.0f, 1.2f, 3.3f, 0.9f, 4.4f, 2.7f, 5.6f};
        for (int i = 0; i < 9; ++i) {
            Enemy& e = w.s.enemies[w.s.nEnemies++];
            e = Enemy{};
            e.alive = true;
            e.type = types[i];
            e.pos = Vec2(px[i], py[i]);
            e.hp = e.maxHp = enemyHp(types[i], 6);
            e.radius = enemyRadius(types[i]);
            e.angle = angs[i];
            e.fireT = 1.1f;
        }
        w.s.p.pos = Vec2(600, 380);
        w.s.p.aim = -0.45f;
        w.st.drones = 2;
        w.st.slowRadius = 165.f;
        for (int i = 0; i < 26; ++i) {
            Bullet& b = w.s.bullets[w.s.nBullets++];
            b = Bullet{};
            b.pos = w.s.p.pos + fromAngle(-0.45f + (i % 5 - 2) * 0.10f) * (40.f + i * 12.f);
            b.vel = fromAngle(-0.45f + (i % 5 - 2) * 0.10f) * 700.f;
            b.r = 3.4f;
            b.owner = BulletOwner::Player;
        }
        for (int i = 0; i < 40; ++i) {
            Bullet& b = w.s.bullets[w.s.nBullets++];
            b = Bullet{};
            float a = (float)i * 0.62f;
            b.pos = Vec2(760, 460) + fromAngle(a) * (60.f + i * 9.f);
            b.vel = fromAngle(a) * 190.f;
            b.r = 4.2f;
            b.owner = BulletOwner::Enemy;
        }
        w.s.combo = 23;
        w.s.comboT = 1.8f;
        w.s.score = 48210;
        w.s.kills = 214;
        w.s.p.clock = 41.6f;
        w.s.rewindCharges = 1;
        w.paused = 0;
        w.colorCycle = 2.4f;
        renderWorld(r, w, -1);
    }
    else if (mode == 1) drawUpgradeMenu(r, w);
    else if (mode == 2) {
        renderWorld(r, w, -1);
        renderDeath(r, w, 21400.f);
    } else renderWorld(r, w, -1);
    if (mode != 1) r.composite(0.32f, 0.03f, 0.035f, 3u);
    else { r.composite(0.32f, 0.03f, 0.035f, 3u); }
    writeTGA(out, r.main);
    printf("wrote %s\n", out);
    return 0;
}
