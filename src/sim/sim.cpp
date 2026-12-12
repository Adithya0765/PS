// BURN RATE - gameplay simulation implementation.
#include "sim.h"
#include <cstdio>

namespace br {

// ---------------------------------------------------------------- helpers
static inline float rnd01(World& w) { return w.s.rng.f(); }
static inline float rndR(World& w, float a, float b) { return w.s.rng.range(a, b); }

float enemyRadius(EnemyType t) {
    switch (t) {
        case EnemyType::Drone: return 13.f;
        case EnemyType::Lancer: return 12.f;
        case EnemyType::Splitter: return 20.f;
        case EnemyType::Shard: return 7.f;
        case EnemyType::Orbiter: return 11.f;
        case EnemyType::Sentinel: return 16.f;
        case EnemyType::Warden: return 30.f;
        case EnemyType::Boss: return 58.f;
    }
    return 12.f;
}
float enemyHp(EnemyType t, int wave) {
    float s = 1.f + (float)(wave - 1) * 0.11f;
    switch (t) {
        case EnemyType::Drone: return 3.f * s;
        case EnemyType::Lancer: return 4.f * s;
        case EnemyType::Splitter: return 9.f * s;
        case EnemyType::Shard: return 1.2f;
        case EnemyType::Orbiter: return 6.f * s;
        case EnemyType::Sentinel: return 10.f * s;
        case EnemyType::Warden: return 42.f * s;
        case EnemyType::Boss: return 110.f + (float)wave * 20.f;
    }
    return 3.f;
}
float enemyRefund(EnemyType t) {
    switch (t) {
        case EnemyType::Drone: return 0.75f;
        case EnemyType::Lancer: return 1.0f;
        case EnemyType::Splitter: return 1.1f;
        case EnemyType::Shard: return 0.22f;
        case EnemyType::Orbiter: return 1.35f;
        case EnemyType::Sentinel: return 1.8f;
        case EnemyType::Warden: return 3.4f;
        case EnemyType::Boss: return 14.f;
    }
    return 0.5f;
}
const char* enemyName(EnemyType t) {
    switch (t) {
        case EnemyType::Drone: return "DRONE";
        case EnemyType::Lancer: return "LANCER";
        case EnemyType::Splitter: return "SPLITTER";
        case EnemyType::Shard: return "SHARD";
        case EnemyType::Orbiter: return "ORBITER";
        case EnemyType::Sentinel: return "SENTINEL";
        case EnemyType::Warden: return "WARDEN";
        case EnemyType::Boss: return "THE HOURGLASS";
    }
    return "?";
}

// ---------------------------------------------------------------- fx
void pushParticle(World& w, Particle p) {
    if (w.nParts >= tune::MAX_PARTICLES) {
        w.parts[w.nParts % tune::MAX_PARTICLES] = p;
        ++w.nParts;
        return;
    }
    w.parts[w.nParts++] = p;
}
static void cullParticles(World& w) {
    int out = 0;
    int n = std::min(w.nParts, (int)tune::MAX_PARTICLES);
    for (int i = 0; i < n; ++i) {
        if (w.parts[i].life > 0.f) w.parts[out++] = w.parts[i];
    }
    w.nParts = out;
}
void pushShockwave(World& w, Vec2 pos, Color c, float size, float life) {
    Particle p;
    p.pos = pos; p.vel = Vec2(0, 0); p.life = life; p.maxLife = life;
    p.size = 4.f; p.grow = size; p.color = c; p.kind = 1; p.drag = 0.f;
    pushParticle(w, p);
}
void floatText(World& w, Vec2 pos, Color c, const char* fmt, float v) {
    if (w.nTexts >= 48) return;
    FloatText& t = w.texts[w.nTexts++];
    t.pos = pos; t.life = 0.9f; t.maxLife = 0.9f; t.color = c; t.scale = 2.f;
    std::snprintf(t.text, sizeof(t.text), fmt, v);
}

static void burst(World& w, Vec2 pos, Color c, int n, float spd, float life, float size) {
    for (int i = 0; i < n; ++i) {
        Particle p;
        p.pos = pos;
        float a = w.s.rng.range(0.f, TAU);
        p.vel = fromAngle(a) * w.s.rng.range(spd * 0.25f, spd);
        p.life = p.maxLife = life * w.s.rng.range(0.6f, 1.4f);
        p.size = size * w.s.rng.range(0.6f, 1.3f);
        p.color = c;
        p.drag = 3.2f;
        p.kind = 0;
        pushParticle(w, p);
    }
}

// ---------------------------------------------------------------- setup
void worldReset(World& w, uint32_t seed) {
    w = World{};
    w.snaps.assign(tune::SNAP_MAX, Snapshot{});
    w.s.rng.seed(seed);
    w.s.p.pos = Vec2((tune::ARENA_X0 + tune::ARENA_X1) * 0.5f,
                     (tune::ARENA_Y0 + tune::ARENA_Y1) * 0.5f);
    w.s.p.clock = tune::START_CLOCK;
    w.s.clock = tune::START_CLOCK;
    w.s.wave = 0;
    w.s.waveDone = true;
    w.s.waveClearT = 0.f;
    w.st = Stats{};
    w.snaps[0].valid = 0;
    std::snprintf(w.banner, sizeof(w.banner), "BURN RATE");
    w.bannerT = 2.2f;
}

// ---------------------------------------------------------------- upgrades
static const char* kUpgradeName[(int)Upgrade::Count] = {
    "OVERCLOCK", "HEAVY ROUNDS", "TWIN SHOT", "PIERCE", "AFTERBURNER", "HARVEST",
    "RICOCHET", "ORBITAL DRONE", "SLOW FIELD", "GLASS CANNON", "CHRONO SINK", "OVERCHARGE"
};
static const char* kUpgradeDesc[(int)Upgrade::Count] = {
    "+18% fire rate",
    "+35% damage, -6% fire rate",
    "one extra bullet per shot",
    "bullets punch through +1 enemy",
    "dash leaves a burning trail",
    "+30% time refunded from kills",
    "bullets ricochet off arena walls",
    "a drone orbits you and shoots",
    "enemies inside the field slow down",
    "hits cost 40% less time",
    "rewind costs 25% less time",
    "shots cost 30% less time"
};
const char* upgradeName(Upgrade u) { return kUpgradeName[(int)u]; }
const char* upgradeDesc(Upgrade u) { return kUpgradeDesc[(int)u]; }
int upgradeMax(Upgrade u) {
    switch (u) {
        case Upgrade::Pierce: return 3;
        case Upgrade::TwinShot: return 6;
        case Upgrade::OrbitalDrone: return 4;
        default: return 5;
    }
}

void applyUpgrade(World& w, Upgrade u) {
    Stats& s = w.st;
    s.stacks[(int)u]++;
    switch (u) {
        case Upgrade::Overclock: s.fireRate *= 1.18f; break;
        case Upgrade::HeavyRounds: s.bulletDmg *= 1.35f; s.fireRate *= 0.94f; break;
        case Upgrade::TwinShot: s.extraShots += 1; break;
        case Upgrade::Pierce: s.pierce += 1; break;
        case Upgrade::Afterburner: s.burnDash = true; break;
        case Upgrade::Harvest: s.refundMul *= 1.30f; break;
        case Upgrade::Ricochet: s.ricochet = true; break;
        case Upgrade::OrbitalDrone: s.drones += 1; break;
        case Upgrade::SlowField: s.slowRadius = s.slowRadius > 0 ? s.slowRadius + 55.f : 150.f; break;
        case Upgrade::GlassCannon: s.hitCostMul *= 0.60f; break;
        case Upgrade::ChronoSink: s.rewindMul *= 0.75f; break;
        case Upgrade::Overcharge: s.shotCostMul *= 0.70f; break;
        default: break;
    }
}

void rollUpgrades(World& w) {
    int pool[(int)Upgrade::Count];
    int n = 0;
    for (int i = 0; i < (int)Upgrade::Count; ++i) {
        Upgrade u = (Upgrade)i;
        if (w.st.stacks[i] >= upgradeMax(u)) continue;
        // gate some upgrades behind waves
        if (u == Upgrade::Ricochet && w.s.wave < 3) continue;
        if (u == Upgrade::OrbitalDrone && w.s.wave < 4) continue;
        pool[n++] = i;
    }
    for (int i = 0; i < 3; ++i) {
        if (n <= 0) { w.pendingUpgrades[i] = -1; continue; }
        int k = (int)(w.s.rng.next() % (uint32_t)n);
        w.pendingUpgrades[i] = pool[k];
        pool[k] = pool[n - 1];
        --n;
    }
}

// ---------------------------------------------------------------- waves
void startNextWave(World& w) {
    w.s.wave++;
    w.s.waveDone = false;
    w.s.waveT = 0.f;
    w.s.waveClearT = 0.f;
    w.s.spawnTimer = 0.6f;
    w.paused = 0;
    w.s.spawnBudget = 5 + (int)(w.s.wave * 3.4f);
    if (w.s.wave % 5 == 0) w.s.spawnBudget = 6 + w.s.wave / 5 * 2;
    std::snprintf(w.banner, sizeof(w.banner), w.s.wave % 5 == 0 ? "WAVE %d - BOSS" : "WAVE %d",
                  w.s.wave);
    w.bannerT = 1.8f;
}

// ---------------------------------------------------------------- spawning
static Enemy* allocEnemy(World& w) {
    if (w.s.nEnemies >= tune::MAX_ENEMIES) return nullptr;
    Enemy* e = &w.s.enemies[w.s.nEnemies++];
    *e = Enemy{};
    e->alive = true;
    e->telegraph = 0.55f;
    return e;
}

static Vec2 spawnPoint(World& w) {
    float x0 = tune::ARENA_X0, y0 = tune::ARENA_Y0;
    float x1 = tune::ARENA_X1, y1 = tune::ARENA_Y1;
    int edge = (int)(w.s.rng.next() % 4);
    Vec2 p;
    float m = 26.f;
    switch (edge) {
        case 0: p = Vec2(w.s.rng.range(x0 + 40, x1 - 40), y0 + m); break;
        case 1: p = Vec2(x1 - m, w.s.rng.range(y0 + 40, y1 - 40)); break;
        case 2: p = Vec2(w.s.rng.range(x0 + 40, x1 - 40), y1 - m); break;
        default: p = Vec2(x0 + m, w.s.rng.range(y0 + 40, y1 - 40)); break;
    }
    return p;
}

static void spawnEnemy(World& w, EnemyType t) {
    Enemy* e = allocEnemy(w);
    if (!e) return;
    e->type = t;
    e->pos = spawnPoint(w);
    e->hp = e->maxHp = enemyHp(t, w.s.wave);
    e->radius = enemyRadius(t);
    e->angle = std::atan2(w.s.p.pos.y - e->pos.y, w.s.p.pos.x - e->pos.x);
    e->fireT = w.s.rng.range(1.0f, 2.2f);
    e->phase = w.s.rng.range(0.f, TAU);
    e->wobble = w.s.rng.range(0.6f, 1.5f);
    if (t == EnemyType::Splitter) e->children = 3;
    burst(w, e->pos, Color::rgba(90, 160, 255), 6, 90.f, 0.35f, 2.f);
}

// ---------------------------------------------------------------- firing
void fireShot(World& w, Vec2 dir) {
    Player& p = w.s.p;
    Stats& st = w.st;
    int shots = 1 + st.extraShots;
    float spread = 0.055f + (shots - 1) * 0.02f;
    for (int i = 0; i < shots; ++i) {
        if (w.s.nBullets >= tune::MAX_BULLETS) break;
        Bullet& b = w.s.bullets[w.s.nBullets++];
        b = Bullet{};
        float off = (shots == 1) ? 0.f : (i - (shots - 1) * 0.5f) * spread;
        b.pos = p.pos + rotate(dir, off) * (p.radius + 4.f);
        b.vel = rotate(dir, off) * st.bulletSpeed + p.vel * 0.15f;
        b.r = 3.4f;
        b.dmg = st.bulletDmg;
        b.life = b.maxLife = 1.05f;
        b.owner = BulletOwner::Player;
        b.pierce = st.pierce;
    }
    p.clock -= tune::SHOT_COST * w.st.shotCostMul;
    w.s.timeSpent += tune::SHOT_COST * w.st.shotCostMul;
    p.recoil = 1.f;
    // muzzle flash
    Particle mp;
    mp.pos = p.pos + dir * (p.radius + 6.f);
    mp.vel = dir * 60.f;
    mp.life = mp.maxLife = 0.10f;
    mp.size = 5.f;
    mp.color = Color::rgba(255, 240, 200);
    mp.kind = 0;
    pushParticle(w, mp);
}

static void enemyShoot(World& w, Enemy& e, Vec2 dir, float speed, float spreadN, float spread) {
    int n = (int)spreadN;
    for (int i = 0; i < n; ++i) {
        if (w.s.nBullets >= tune::MAX_BULLETS) return;
        Bullet& b = w.s.bullets[w.s.nBullets++];
        b = Bullet{};
        float off = (n == 1) ? 0.f : (i - (n - 1) * 0.5f) * spread;
        b.pos = e.pos + rotate(dir, off) * (e.radius + 3.f);
        b.vel = rotate(dir, off) * speed;
        b.r = 4.2f;
        b.life = b.maxLife = 4.0f;
        b.owner = BulletOwner::Enemy;
        b.spin = w.s.rng.range(0.f, TAU);
    }
}

static void enemyRadial(World& w, Enemy& e, int n, float speed, float phase) {
    for (int i = 0; i < n; ++i) {
        if (w.s.nBullets >= tune::MAX_BULLETS) return;
        Bullet& b = w.s.bullets[w.s.nBullets++];
        b = Bullet{};
        float a = phase + TAU * (float)i / (float)n;
        b.pos = e.pos + fromAngle(a) * (e.radius + 3.f);
        b.vel = fromAngle(a) * speed;
        b.r = 4.6f;
        b.life = b.maxLife = 5.0f;
        b.owner = BulletOwner::Enemy;
        b.spin = a;
    }
}

// ---------------------------------------------------------------- damage
static void killEnemy(World& w, Enemy& e) {
    Vec2 pos = e.pos;
    EnemyType t = e.type;
    e.alive = false;
    w.s.kills++;
    w.s.combo++;
    w.s.comboT = tune::COMBO_WINDOW;
    float mult = 1.f + (float)w.s.combo * 0.1f;
    w.s.score += 10.f * mult * (t == EnemyType::Boss ? 40.f : 1.f);

    float refund = enemyRefund(t) * w.st.refundMul * 0.82f;
    w.s.p.clock += refund;
    w.s.timeEarned += refund;
    if (refund > 0.3f)
        floatText(w, pos + Vec2(0, -14.f), Color::rgba(120, 255, 190), "+%.2f", refund);

    Color c = Color::rgba(255, 120, 60);
    switch (t) {
        case EnemyType::Drone: c = Color::rgba(255, 90, 120); break;
        case EnemyType::Lancer: c = Color::rgba(255, 70, 70); break;
        case EnemyType::Splitter: c = Color::rgba(190, 110, 255); break;
        case EnemyType::Orbiter: c = Color::rgba(90, 220, 255); break;
        case EnemyType::Sentinel: c = Color::rgba(255, 200, 80); break;
        case EnemyType::Warden: c = Color::rgba(255, 140, 40); break;
        case EnemyType::Boss: c = Color::rgba(255, 60, 160); break;
        default: break;
    }
    burst(w, pos, c, t == EnemyType::Boss ? 90 : 14, t == EnemyType::Boss ? 500.f : 240.f, 0.5f,
          t == EnemyType::Boss ? 4.f : 2.4f);
    pushShockwave(w, pos, c, e.radius * 3.2f + 30.f, 0.32f);
    w.shake = maxf(w.shake, t == EnemyType::Boss ? 22.f : (t == EnemyType::Warden ? 9.f : 3.f));
    w.hitStop = maxf(w.hitStop, t == EnemyType::Boss ? 0.12f : 0.02f);

    if (t == EnemyType::Splitter) {
        for (int i = 0; i < e.children; ++i) {
            Enemy* s = allocEnemy(w);
            if (!s) break;
            s->type = EnemyType::Shard;
            s->pos = pos + fromAngle(TAU * i / 3.f + w.s.rng.range(0, 1)) * 16.f;
            s->vel = fromAngle(TAU * i / 3.f) * 230.f;
            s->hp = s->maxHp = enemyHp(EnemyType::Shard, w.s.wave);
            s->radius = enemyRadius(EnemyType::Shard);
            s->telegraph = 0.f;
            s->fireT = 99.f;
        }
    }
}

static void damageEnemy(World& w, Enemy& e, float dmg, Vec2 from) {
    if (!e.alive) return;
    e.hp -= dmg;
    e.flash = 1.f;
    e.vel += norm(e.pos - from) * (e.type == EnemyType::Warden ? 6.f : 40.f);
    if (e.hp <= 0.f) killEnemy(w, e);
}

// ---------------------------------------------------------------- rewind
static Snapshot& snapAt(World& w, int back) {
    int n = (int)w.snaps.size();
    int idx = (w.snapHead - back) % n;
    if (idx < 0) idx += n;
    return w.snaps[(size_t)idx];
}

static void pushSnapshot(World& w) {
    int cap = (int)w.snaps.size();
    Snapshot& s = w.snaps[(size_t)w.snapHead];
    s.s = w.s;
    s.valid = 1;
    w.snapHead = (w.snapHead + 1) % cap;
    if (w.snapCount < cap) w.snapCount++;
}

// ---------------------------------------------------------------- player damage
static void hurtPlayer(World& w, float cost, Color color) {
    Player& p = w.s.p;
    if (p.invuln > 0.f || w.s.dead) return;
    float c = cost * w.st.hitCostMul;
    p.clock -= c;
    w.s.timeSpent += c;
    p.invuln = 0.85f;
    p.hitFlash = 1.f;
    w.s.combo = 0;
    w.flashRed = 1.f;
    w.shake = 16.f;
    w.hitStop = 0.05f;
    burst(w, p.pos, color, 26, 320.f, 0.55f, 3.f);
    pushShockwave(w, p.pos, color, 160.f, 0.4f);
    floatText(w, p.pos + Vec2(0, -26.f), Color::rgba(255, 90, 90), "-%.1f", c);
    if (p.clock <= 0.f) {
        p.clock = 0.f;
        w.s.dead = true;
        w.s.deadT = 0.f;
        w.shake = 40.f;
        burst(w, p.pos, Color::rgba(255, 236, 180), 120, 520.f, 1.1f, 3.5f);
        pushShockwave(w, p.pos, Color::rgba(255, 255, 255), 600.f, 0.8f);
    }
}

// ---------------------------------------------------------------- dash
static void doDash(World& w, Vec2 dir) {
    Player& p = w.s.p;
    if (p.dashCd > 0.f) return;
    if (lenSq(dir) < 0.01f) dir = fromAngle(p.aim);
    dir = norm(dir);
    p.dashDir = dir;
    p.dashT = tune::DASH_TIME;
    p.dashCd = tune::DASH_CD * w.st.dashCdMul;
    p.invuln = maxf(p.invuln, tune::DASH_IFRAME);
    w.shake = maxf(w.shake, 4.f);
    pushShockwave(w, p.pos, Color::rgba(150, 220, 255), 90.f, 0.25f);
    for (int i = 0; i < 14; ++i) {
        Particle pp;
        pp.pos = p.pos + dir * -6.f;
        pp.vel = -dir * rndR(w, 60, 260) + perp(dir) * rndR(w, -120, 120);
        pp.life = pp.maxLife = rndR(w, 0.25f, 0.5f);
        pp.size = rndR(w, 2.f, 4.5f);
        pp.color = Color::rgba(120, 200, 255);
        pp.drag = 3.f;
        pushParticle(w, pp);
    }
}

// ---------------------------------------------------------------- rewind trigger
void triggerRewind(World& w) {
    if (w.s.dead || w.s.rewinding) return;
    float cost = tune::REWIND_COST * w.st.rewindMul;
    if (w.s.p.clock <= cost + 0.5f) return;
    if (w.snapCount < 8) return;
    if (w.s.rewindCharges <= 0) return;
    // rewind to the state REWIND_DEPTH seconds ago
    int back = (int)(tune::REWIND_DEPTH * tune::TICK_HZ / 2);  // snapshots every 2 ticks
    if (back > w.snapCount - 1) back = w.snapCount - 1;
    if (snapAt(w, back).valid == 0) {
        while (back > 1 && snapAt(w, back).valid == 0) --back;
    }
    w.s.rewinding = true;
    w.rewindT = (float)back / (float)tune::TICK_HZ;  // playback takes `back` ticks
    w.replayIndex = back;
    w.rewindClockDelta = cost;
    pushShockwave(w, w.s.p.pos, Color::rgba(140, 220, 255), 380.f, 0.5f);
    w.shake = maxf(w.shake, 12.f);
    w.flashWhite = 0.6f;
}

static void stepRewind(World& w) {
    // advance one snapshot per tick (reverse playback runs ~2x speed)
    if (w.replayIndex <= 0) {
        // finish: restore the snapshot we landed on, apply the cost
        Snapshot& target = snapAt(w, 0);
        if (target.valid) {
            SimState keep = w.s;
            w.s = target.s;
            w.s.rewinding = false;
            w.s.p.invuln = 0.6f;
            w.s.p.clock -= w.rewindClockDelta;
            w.s.timeSpent += w.rewindClockDelta;
            w.s.p.aim = keep.p.aim;   // keep the mouse aim, rewind everything else
            w.s.rewinds++;
            w.s.rewindCharges--;
            w.paused = 0;
            w.flashWhite = 0.85f;
            w.shake = 18.f;
            w.hitStop = 0.07f;
            w.timeScale = 0.25f;
        } else {
            w.s.rewinding = false;
        }
        w.snapHead = 0;
        w.snapCount = 0;
        return;
    }
    --w.replayIndex;
    Snapshot& s = snapAt(w, w.replayIndex < 0 ? 0 : w.replayIndex);
    if (s.valid) w.s = s.s;
    w.s.rewinding = true;
}

// ---------------------------------------------------------------- main step
static void stepPlayer(World& w, const Input& in, float dt) {
    Player& p = w.s.p;
    Stats& st = w.st;

    p.fireCd -= dt;
    p.dashCd = maxf(0.f, p.dashCd - dt);
    p.dashT = maxf(0.f, p.dashT - dt);
    p.invuln = maxf(0.f, p.invuln - dt);
    p.hitFlash = maxf(0.f, p.hitFlash - dt * 2.2f);
    p.recoil = maxf(0.f, p.recoil - dt * 8.f);

    Vec2 aim = norm(in.aimPoint - p.pos);
    if (in.aimValid) p.aim = std::atan2(aim.y, aim.x);

    Vec2 mv = in.move;
    float ml = len(mv);
    if (ml > 1.f) mv = mv / ml;

    if (in.dash) doDash(w, mv);

    float accel = 3400.f;
    float maxSpeed = 340.f;
    if (p.dashT > 0.f) {
        p.vel = p.dashDir * tune::DASH_SPEED;
        if (st.burnDash && w.s.nBullets < tune::MAX_BULLETS) {
            Bullet& b = w.s.bullets[w.s.nBullets++];
            b = Bullet{};
            b.pos = p.pos;
            b.vel = Vec2(0, 0);
            b.r = 10.f;
            b.dmg = 0.55f * st.bulletDmg;
            b.life = b.maxLife = 0.22f;
            b.owner = BulletOwner::Player;
            b.pierce = 2;
        }
    } else {
        Vec2 target = mv * maxSpeed;
        Vec2 d = target - p.vel;
        float dl = len(d);
        if (dl > 0.001f) p.vel += d * minf(1.f, accel * dt / dl);
    }

    // gentle separation from enemies to avoid getting stuck inside
    for (int i = 0; i < w.s.nEnemies; ++i) {
        Enemy& e = w.s.enemies[i];
        if (!e.alive || e.telegraph > 0.f) continue;
        Vec2 d = p.pos - e.pos;
        float dist = len(d);
        float minD = p.radius + e.radius;
        if (dist < minD && dist > 0.001f) {
            Vec2 push = d / dist * (minD - dist) * 0.5f;
            p.vel += push * dt * 22.f;
        }
    }

    p.pos += p.vel * dt;

    // trail history (rendered as a motion streak)
    p.trailT -= dt;
    if (p.trailT <= 0.f) {
        p.trailT = 0.012f;
        for (int i = 17; i > 0; --i) p.trail[i] = p.trail[i - 1];
        p.trail[0] = p.pos;
        if (p.trailN < 18) p.trailN++;
    }

    // arena bounds
    p.pos.x = clampf(p.pos.x, tune::ARENA_X0 + p.radius, tune::ARENA_X1 - p.radius);
    p.pos.y = clampf(p.pos.y, tune::ARENA_Y0 + p.radius, tune::ARENA_Y1 - p.radius);

    // shooting
    if (in.fire && p.fireCd <= 0.f && !w.s.dead) {
        int shots = 1 + st.extraShots;
        if (w.s.nBullets + shots < tune::MAX_BULLETS) {
            fireShot(w, fromAngle(p.aim));
            p.fireCd = 1.f / st.fireRate;
        } else {
            p.fireCd = 0.05f;
        }
    }

    // rewind input
    if (in.rewind) triggerRewind(w);
}

static void stepPlayerDrones(World& w, bool firing) {
    Player& p = w.s.p;
    Stats& st = w.st;
    if (st.drones <= 0) return;
    for (int i = 0; i < st.drones; ++i) {
        float a = w.s.ticks * 0.045f + PI * 0.5f * (float)i;
        Vec2 dp = p.pos + fromAngle(a) * 46.f;
        // find nearest enemy
        int best = -1;
        float bd = 1e9f;
        for (int k = 0; k < w.s.nEnemies; ++k) {
            Enemy& e = w.s.enemies[k];
            if (!e.alive || e.telegraph > 0.f) continue;
            float d = lenSq(e.pos - dp);
            if (d < bd) { bd = d; best = k; }
        }
        if (best < 0 || !firing) continue;
        if (((w.s.ticks + i * 23) % 18) != 0) continue;
        if (w.s.nBullets >= tune::MAX_BULLETS) return;
        Vec2 dir = norm(w.s.enemies[best].pos - dp);
        Bullet& b = w.s.bullets[w.s.nBullets++];
        b = Bullet{};
        b.pos = dp;
        b.vel = dir * 700.f;
        b.r = 2.8f;
        b.dmg = 0.6f * st.bulletDmg;
        b.life = b.maxLife = 1.0f;
        b.owner = BulletOwner::Player;
    }
}

static void stepEnemies(World& w, float dt) {
    Player& p = w.s.p;
    float slowR = w.st.slowRadius;
    for (int i = 0; i < w.s.nEnemies; ++i) {
        Enemy& e = w.s.enemies[i];
        if (!e.alive) continue;
        float edt = dt;
        if (slowR > 0.f && lenSq(e.pos - p.pos) < slowR * slowR) edt *= 0.55f;
        e.t += edt;
        e.flash = maxf(0.f, e.flash - edt * 4.f);

        Vec2 toP = p.pos - e.pos;
        float dist = len(toP);
        Vec2 dir = dist > 0.001f ? toP / dist : Vec2(1, 0);

        if (e.telegraph > 0.f) {
            e.telegraph -= edt;
            if (e.telegraph < 0.f) e.telegraph = 0.f;
            continue;
        }

        switch (e.type) {
            case EnemyType::Drone: {
                Vec2 desired = dir * 92.f;
                e.vel += (desired - e.vel) * minf(1.f, 2.2f * edt);
                e.angle = std::atan2(dir.y, dir.x);
                break;
            }
            case EnemyType::Lancer: {
                e.fireT -= edt;
                if (e.fireT <= 0.f) {
                    // lock and charge
                    e.phase = std::atan2(dir.y, dir.x);
                    e.fireT = 1.9f;
                    e.wobble = 0.55f;
                }
                if (e.wobble > 0.f) {
                    e.wobble -= edt;
                    e.angle = lerpf(e.angle, e.phase, minf(1.f, 10.f * edt));
                    e.vel += (fromAngle(e.phase) * 620.f - e.vel) * minf(1.f, 6.f * edt);
                } else {
                    e.vel *= (1.f - 2.5f * edt);
                }
                break;
            }
            case EnemyType::Splitter: {
                Vec2 desired = dir * 68.f;
                e.vel += (desired - e.vel) * minf(1.f, 1.6f * edt);
                e.angle += edt * 1.4f;
                break;
            }
            case EnemyType::Shard: {
                if (e.t < 0.9f) {
                    // initial burst, then chase
                    e.vel *= (1.f - 1.2f * edt);
                } else {
                    Vec2 desired = dir * 210.f;
                    e.vel += (desired - e.vel) * minf(1.f, 3.f * edt);
                }
                e.angle = std::atan2(e.vel.y, e.vel.x);
                break;
            }
            case EnemyType::Orbiter: {
                float want = 190.f;
                float radial = (dist - want) * 2.0f;
                Vec2 tang = perp(dir) * 200.f;
                Vec2 desired = dir * clampf(radial, -200.f, 200.f) + tang;
                e.vel += (desired - e.vel) * minf(1.f, 3.f * edt);
                e.angle += edt * 3.f;
                e.fireT -= edt;
                if (e.fireT <= 0.f && dist < 620.f) {
                    e.fireT = 1.55f;
                    enemyShoot(w, e, dir, 300.f, 1, 0.f);
                }
                break;
            }
            case EnemyType::Sentinel: {
                Vec2 wantPos = Vec2(clampf(e.pos.x, tune::ARENA_X0 + 60, tune::ARENA_X1 - 60),
                                    clampf(e.pos.y, tune::ARENA_Y0 + 60, tune::ARENA_Y1 - 60));
                (void)wantPos;
                e.vel *= (1.f - 3.f * edt);
                e.angle += edt * 0.8f;
                e.fireT -= edt;
                if (e.fireT <= 0.f) {
                    e.fireT = 2.6f;
                    if (dist < 700.f) enemyShoot(w, e, dir, 380.f, 3, 0.16f);
                }
                break;
            }
            case EnemyType::Warden: {
                Vec2 desired = dir * 55.f;
                e.vel += (desired - e.vel) * minf(1.f, 1.1f * edt);
                e.angle += edt * 0.9f;
                e.fireT -= edt;
                if (e.fireT <= 0.f) {
                    e.fireT = 3.4f;
                    enemyRadial(w, e, 14, 165.f, e.angle);
                    pushShockwave(w, e.pos, Color::rgba(255, 140, 40), 120.f, 0.4f);
                }
                break;
            }
            case EnemyType::Boss: {
                Vec2 desired = dir * 40.f;
                e.vel += (desired - e.vel) * minf(1.f, 0.9f * edt);
                e.angle += edt * 0.55f;
                e.fireT -= edt;
                if (e.fireT <= 0.f) {
                    e.phase += 1.f;
                    int mode = (int)e.phase % 3;
                    if (mode == 0) {
                        e.fireT = 2.1f;
                        enemyRadial(w, e, 26, 175.f, e.angle);
                        pushShockwave(w, e.pos, Color::rgba(255, 60, 160), 220.f, 0.5f);
                    } else if (mode == 1) {
                        e.fireT = 1.4f;
                        enemyShoot(w, e, dir, 340.f, 7, 0.19f);
                    } else {
                        e.fireT = 1.0f;
                        for (int k = 0; k < 3; ++k)
                            enemyShoot(w, e, fromAngle(e.angle + TAU * k / 3.f), 230.f, 5, 0.12f);
                    }
                }
                break;
            }
        }
        e.pos += e.vel * edt;
        // keep enemies inside arena
        float m = e.radius;
        if (e.pos.x < tune::ARENA_X0 + m) { e.pos.x = tune::ARENA_X0 + m; e.vel.x = std::fabs(e.vel.x) * 0.5f; }
        if (e.pos.x > tune::ARENA_X1 - m) { e.pos.x = tune::ARENA_X1 - m; e.vel.x = -std::fabs(e.vel.x) * 0.5f; }
        if (e.pos.y < tune::ARENA_Y0 + m) { e.pos.y = tune::ARENA_Y0 + m; e.vel.y = std::fabs(e.vel.y) * 0.5f; }
        if (e.pos.y > tune::ARENA_Y1 - m) { e.pos.y = tune::ARENA_Y1 - m; e.vel.y = -std::fabs(e.vel.y) * 0.5f; }

        // contact damage
        if (dist < e.radius + p.radius) {
            hurtPlayer(w, p.hitFlash > 0.85f ? tune::HIT_COST * 0.4f : tune::CONTACT_COST,
                       Color::rgba(255, 90, 90));
            // bounce apart
            e.vel += dir * -160.f;
            p.vel += dir * 220.f;
        }
    }
}

static void stepBullets(World& w, float dt) {
    Player& p = w.s.p;
    for (int i = 0; i < w.s.nBullets; ++i) {
        Bullet& b = w.s.bullets[i];
        if (b.life <= 0.f) continue;
        b.life -= dt;
        b.pos += b.vel * dt;

        if (b.owner == BulletOwner::Player) {
            // walls
            bool hitWall = false;
            if (b.pos.x < tune::ARENA_X0 + b.r) { b.pos.x = tune::ARENA_X0 + b.r; b.vel.x = std::fabs(b.vel.x); hitWall = true; }
            if (b.pos.x > tune::ARENA_X1 - b.r) { b.pos.x = tune::ARENA_X1 - b.r; b.vel.x = -std::fabs(b.vel.x); hitWall = true; }
            if (b.pos.y < tune::ARENA_Y0 + b.r) { b.pos.y = tune::ARENA_Y0 + b.r; b.vel.y = std::fabs(b.vel.y); hitWall = true; }
            if (b.pos.y > tune::ARENA_Y1 - b.r) { b.pos.y = tune::ARENA_Y1 - b.r; b.vel.y = -std::fabs(b.vel.y); hitWall = true; }
            if (hitWall) {
                if (w.st.ricochet && b.bounces < 2) {
                    ++b.bounces;
                } else {
                    b.life = 0.f;
                }
            }
            for (int k = 0; k < w.s.nEnemies; ++k) {
                Enemy& e = w.s.enemies[k];
                if (!e.alive || e.telegraph > 0.f) continue;
                float rr = b.r + e.radius;
                if (lenSq(e.pos - b.pos) < rr * rr) {
                    damageEnemy(w, e, b.dmg, b.pos);
                    burst(w, b.pos, Color::rgba(255, 240, 200), 3, 120.f, 0.18f, 1.8f);
                    if (b.pierce > 0) {
                        --b.pierce;
                    } else {
                        b.life = 0.f;
                        break;
                    }
                }
            }
        } else {
            // enemy bullet vs player
            if (b.life > 0.f) {
                float rr = b.r + p.radius;
                float d2 = lenSq(p.pos - b.pos);
                if (d2 < rr * rr) {
                    hurtPlayer(w, tune::HIT_COST, Color::rgba(255, 80, 80));
                    b.life = 0.f;
                    continue;
                }
                // graze
                if (!b.grazed && d2 < (rr + tune::GRAZE_RADIUS * 0.75f) * (rr + tune::GRAZE_RADIUS * 0.75f)) {
                    b.grazed = true;
                    p.clock += tune::GRAZE_REWARD;
                    w.s.grazes += 1.f;
                    Particle gp;
                    gp.pos = b.pos;
                    gp.vel = Vec2(0, 0);
                    gp.life = gp.maxLife = 0.2f;
                    gp.size = 3.f;
                    gp.color = Color::rgba(120, 240, 255);
                    pushParticle(w, gp);
                }
            }
            // enemy bullets expire at walls
            if (b.pos.x < tune::ARENA_X0 || b.pos.x > tune::ARENA_X1 ||
                b.pos.y < tune::ARENA_Y0 || b.pos.y > tune::ARENA_Y1)
                b.life = 0.f;
        }
    }
    // compact
    int out = 0;
    for (int i = 0; i < w.s.nBullets; ++i)
        if (w.s.bullets[i].life > 0.f) w.s.bullets[out++] = w.s.bullets[i];
    w.s.nBullets = out;
}

static void stepSpawner(World& w, float dt) {
    if (w.s.waveDone) return;
    w.s.waveT += dt;
    int alive = 0;
    for (int i = 0; i < w.s.nEnemies; ++i)
        if (w.s.enemies[i].alive) ++alive;

    bool bossWave = (w.s.wave % 5 == 0);
    if (bossWave) {
        bool bossAlive = false;
        for (int i = 0; i < w.s.nEnemies; ++i)
            if (w.s.enemies[i].alive && w.s.enemies[i].type == EnemyType::Boss) bossAlive = true;
        bool bossSpawned = w.s.spawnBudget <= 0;
        if (bossSpawned && !bossAlive && w.s.waveClearT <= 0.f) {
            if (alive == 0) {
                w.s.waveClearT = 1.6f;
            }
        }
        w.s.spawnTimer -= dt;
        if (!bossSpawned && w.s.spawnTimer <= 0.f) {
            spawnEnemy(w, EnemyType::Boss);
            w.s.spawnBudget = 0;
            w.bannerT = 2.5f;
            std::snprintf(w.banner, sizeof(w.banner), "THE HOURGLASS");
            w.shake = 24.f;
        }
        if (bossSpawned && !bossAlive && alive == 0 && w.s.waveClearT > 0.f) {
            w.s.waveClearT -= dt;
            if (w.s.waveClearT <= 0.f) {
                w.s.waveDone = true;
                w.s.rewindCharges = w.s.rewindMax;
                float bbonus = 7.f + 10.f / (1.f + (float)w.s.wave * 0.30f);
                w.s.p.clock += bbonus;
                w.s.timeEarned += bbonus;
                floatText(w, w.s.p.pos + Vec2(0, -40), Color::rgba(120, 255, 190), "WAVE CLEAR +%.0f", bbonus);
                rollUpgrades(w);
                w.paused = 1;
            }
        }
        return;
    }

    if (w.s.spawnBudget > 0) {
        w.s.spawnTimer -= dt;
        if (w.s.spawnTimer <= 0.f && alive < 22 + w.s.wave) {
            int list[8];
            int n = 0;
            auto add = [&](EnemyType t) { if (n < 8) list[n++] = (int)t; };
            add(EnemyType::Drone);
            if (w.s.wave >= 2) add(EnemyType::Lancer);
            if (w.s.wave >= 3) add(EnemyType::Splitter);
            if (w.s.wave >= 5) add(EnemyType::Orbiter);
            if (w.s.wave >= 6) add(EnemyType::Sentinel);
            if (w.s.wave >= 8) add(EnemyType::Warden);
            // weight toward heavier types as waves go up
            int idx = (int)(w.s.rng.next() % (uint32_t)n);
            if (w.s.wave > 6) {
                int extra = (int)(w.s.rng.next() % (uint32_t)n);
                if (extra > idx) idx = extra;
            }
            spawnEnemy(w, (EnemyType)list[idx]);
            --w.s.spawnBudget;
            float pressure = 0.42f + 0.045f * (float)w.s.spawnBudget;
            w.s.spawnTimer = clampf(pressure, 0.30f, 1.0f);
        }
    } else if (alive == 0 && w.s.waveClearT <= 0.f) {
        w.s.waveClearT = 1.6f;
    }

    if (w.s.waveClearT > 0.f) {
        w.s.waveClearT -= dt;
        if (w.s.waveClearT <= 0.f) {
            w.s.waveDone = true;
            w.s.rewindCharges = w.s.rewindMax;
            float bonus = 5.f + 9.f / (1.f + (float)w.s.wave * 0.30f);
            w.s.p.clock += bonus;
            w.s.timeEarned += bonus;
            floatText(w, w.s.p.pos + Vec2(0, -40), Color::rgba(120, 255, 190), "WAVE CLEAR +%.0f", bonus);
            burst(w, w.s.p.pos, Color::rgba(120, 255, 190), 30, 260.f, 0.7f, 2.5f);
            rollUpgrades(w);
            w.paused = 1;
        }
    }
}

static void stepParticles(World& w, float dt) {
    int n = std::min(w.nParts, (int)tune::MAX_PARTICLES);
    for (int i = 0; i < n; ++i) {
        Particle& p = w.parts[i];
        if (p.life <= 0.f) continue;
        p.life -= dt;
        p.pos += p.vel * dt;
        p.vel *= (1.f - clampf(p.drag * dt, 0.f, 1.f));
    }
    cullParticles(w);
    for (int i = 0; i < w.nTexts; ++i) {
        FloatText& t = w.texts[i];
        t.life -= dt;
        t.pos.y -= 34.f * dt;
    }
    int out = 0;
    for (int i = 0; i < w.nTexts; ++i)
        if (w.texts[i].life > 0.f) w.texts[out++] = w.texts[i];
    w.nTexts = out;
    w.shake *= (1.f - clampf(7.f * dt, 0.f, 1.f));
    if (w.shake < 0.1f) w.shake = 0.f;
}

void worldStep(World& w, const Input& in, float dt) {
    if (dt <= 0.f) return;
    w.colorCycle += dt;

    if (w.hitStop > 0.f) {
        w.hitStop -= dt;
        stepParticles(w, dt * 0.25f);
        return;
    }

    if (w.s.wave == 0) startNextWave(w);

    if (w.s.rewinding) {
        stepRewind(w);
        stepParticles(w, dt * 0.4f);
        return;
    }

    if (w.paused) {
        stepParticles(w, dt * 0.15f);
        return;
    }

    w.s.ticks++;

    // slow-mo easing
    float ts = w.timeScale;
    w.timeScale = approach(w.timeScale, 1.f, dt * 2.5f);
    if (w.timeScale < 0.99f) dt *= ts;

    if (!w.s.dead) {
        stepPlayer(w, in, dt);
        stepPlayerDrones(w, in.fire);
    } else {
        w.s.deadT += dt;
    }

    stepEnemies(w, dt);
    stepBullets(w, dt);
    stepSpawner(w, dt);

    if (!w.s.dead) {
        w.s.clock = w.s.p.clock;
        // clock bleeds slowly - the arena is hungry
        float bleed = 0.035f + 0.020f * (float)w.s.wave;
        w.s.p.clock -= bleed * dt;
        w.s.timeSpent += bleed * dt;
        if (w.s.p.clock <= 0.f) {
            w.s.p.clock = 0.f;
            w.s.dead = true;
            w.s.deadT = 0.f;
            w.shake = 40.f;
            burst(w, w.s.p.pos, Color::rgba(255, 236, 180), 120, 520.f, 1.1f, 3.5f);
        }
    }

    w.s.comboT = maxf(0.f, w.s.comboT - dt);
    if (w.s.comboT <= 0.f) w.s.combo = 0;
    w.flashWhite = maxf(0.f, w.flashWhite - dt * 3.f);
    w.flashRed = maxf(0.f, w.flashRed - dt * 2.f);
    w.bannerT = maxf(0.f, w.bannerT - dt);
    w.shakeOff = Vec2((w.s.rng.f() - 0.5f) * w.shake, (w.s.rng.f() - 0.5f) * w.shake * 0.7f);

    stepParticles(w, dt);

    // cleanup dead enemies
    int out = 0;
    for (int i = 0; i < w.s.nEnemies; ++i)
        if (w.s.enemies[i].alive) w.s.enemies[out++] = w.s.enemies[i];
    w.s.nEnemies = out;

    // snapshots for rewind (every 2 ticks)
    if ((w.s.ticks & 1) == 0) pushSnapshot(w);
}

} // namespace br
