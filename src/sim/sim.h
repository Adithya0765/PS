// BURN RATE - simulation state.
// Pure gameplay logic: no platform code, no rendering, deterministic & rewindable.
#pragma once
#include "../core/common.h"
#include <vector>

namespace br {

static const Color WHITE_C = Color::rgba(255, 255, 255);

// ---------------------------------------------------------------- tuning
namespace tune {
constexpr float ARENA_X0 = 26.f, ARENA_Y0 = 26.f;
constexpr float ARENA_X1 = 1254.f, ARENA_Y1 = 694.f;
constexpr float START_CLOCK = 60.f;
constexpr float SHOT_COST = 0.045f;
constexpr float HIT_COST = 4.5f;
constexpr float CONTACT_COST = 6.0f;
constexpr float DASH_CD = 1.5f;
constexpr float DASH_TIME = 0.16f;
constexpr float DASH_SPEED = 1050.f;
constexpr float DASH_IFRAME = 0.26f;
constexpr float REWIND_COST = 4.0f;
constexpr float REWIND_DEPTH = 1.5f;   // seconds of fight restored
constexpr float REWIND_ANIM = 0.28f;   // real seconds of reverse playback
constexpr float COMBO_WINDOW = 2.4f;
constexpr float GRAZE_RADIUS = 30.f;
constexpr float GRAZE_REWARD = 0.012f;
constexpr int TICK_HZ = 120;
constexpr int SNAP_MAX = 220;          // ring buffer length in ticks (> REWIND_DEPTH*hz)
constexpr int MAX_BULLETS = 800;
constexpr int MAX_ENEMIES = 140;
constexpr int MAX_PARTICLES = 2200;
} // namespace tune

enum class EnemyType : uint8_t {
    Drone = 0, Lancer, Splitter, Shard, Orbiter, Sentinel, Warden, Boss
};

enum class BulletOwner : uint8_t { Player = 0, Enemy };

struct Player {
    Vec2 pos{640.f, 400.f};
    Vec2 vel;
    float aim = 0.f;
    float radius = 13.f;
    float hp = 1.f;          // player is fragile; the clock is the health bar
    float fireCd = 0.f;
    float dashCd = 0.f;
    float dashT = 0.f;
    float invuln = 0.f;
    float hitFlash = 0.f;
    float recoil = 0.f;
    float clock = tune::START_CLOCK;
    Vec2 dashDir{1.f, 0.f};
    float trailT = 0.f;
    Vec2 trail[18]{};
    int trailN = 0;
};

struct Bullet {
    Vec2 pos;
    Vec2 vel;
    float r = 3.f;
    float dmg = 1.f;
    float life = 1.1f;
    float maxLife = 1.1f;
    float homing = 0.f;     // unused hook
    BulletOwner owner = BulletOwner::Player;
    int pierce = 0;
    int bounces = 0;
    bool grazed = false;
    float spin = 0.f;
};

struct Enemy {
    EnemyType type = EnemyType::Drone;
    Vec2 pos, vel;
    float angle = 0.f;
    float hp = 3.f, maxHp = 3.f;
    float radius = 14.f;
    float flash = 0.f;
    float telegraph = 0.f;   // spawn-in warning time
    float fireT = 0.f;
    float t = 0.f;           // lifetime
    float phase = 0.f;
    float wobble = 0.f;
    int children = 0;        // splitter payload
    bool alive = true;
};

// Everything here is POD and gets snapshotted for rewind.
struct SimState {
    Player p;
    Rng rng;
    Bullet bullets[tune::MAX_BULLETS];
    int nBullets = 0;
    Enemy enemies[tune::MAX_ENEMIES];
    int nEnemies = 0;

    float clock = tune::START_CLOCK;
    int wave = 1;
    float waveT = 0.f;
    int spawnBudget = 0;
    float spawnTimer = 0.f;
    float waveClearT = 0.f;      // >0 while between waves
    bool waveDone = false;

    int combo = 0;
    float comboT = 0.f;
    float score = 0.f;
    int kills = 0;
    float timeEarned = 0.f;
    float timeSpent = 0.f;
    float grazes = 0.f;
    int rewinds = 0;
    int ticks = 0;

    int rewindCharges = 2;
    int rewindMax = 2;
    bool dead = false;
    float deadT = 0.f;
    bool rewinding = false;
};

// ------------------------------------------------------------------ upgrades
enum class Upgrade : uint8_t {
    Overclock, HeavyRounds, TwinShot, Pierce, Afterburner, Harvest,
    Ricochet, OrbitalDrone, SlowField, GlassCannon, ChronoSink, Overcharge,
    Count
};

struct Stats {
    float fireRate = 8.0f;
    float bulletDmg = 1.f;
    int extraShots = 0;
    int pierce = 0;
    bool ricochet = false;
    float dashCdMul = 1.f;
    bool burnDash = false;
    float refundMul = 1.f;
    int drones = 0;
    float slowRadius = 0.f;
    float hitCostMul = 1.f;
    float rewindMul = 1.f;
    float bulletSpeed = 780.f;
    float shotCostMul = 1.f;
    int stacks[(int)Upgrade::Count] = {};
};

// ------------------------------------------------------------------ FX state
struct Particle {
    Vec2 pos, vel;
    float life = 0.f, maxLife = 1.f;
    float size = 2.f;
    float drag = 2.5f;
    float grow = 0.f;
    Color color = WHITE_C;
    uint8_t kind = 0;   // 0 = spark disc, 1 = ring, 2 = streak
    float rot = 0.f;
};

struct FloatText {
    Vec2 pos;
    float life = 1.f, maxLife = 1.f;
    Color color = WHITE_C;
    char text[16] = {0};
    float scale = 2.f;
};

struct Snapshot {
    SimState s;
    int valid = 0;
};

struct World {
    SimState s;
    Stats st;
    Particle parts[tune::MAX_PARTICLES];
    int nParts = 0;
    FloatText texts[48];
    int nTexts = 0;

    float shake = 0.f;
    Vec2 shakeOff;
    float hitStop = 0.f;
    float flashWhite = 0.f;
    float flashRed = 0.f;
    float rewindT = 0.f;       // remaining reverse-playback time
    int rewindFrom = 0, rewindTo = 0;
    float rewindClockDelta = 0.f;
    int pendingUpgrades[3] = {0, 0, 0};
    int paused = 0;
    float timeScale = 1.f;
    float bannerT = 0.f;
    char banner[48] = {0};
    float colorCycle = 0.f;

    std::vector<Snapshot> snaps;   // heap: ~13 MB of rewind history
    int snapHead = 0;
    int snapCount = 0;
    int replayIndex = 0;
};

// API
void worldReset(World& w, uint32_t seed);
void worldStep(World& w, const struct Input& in, float dt);
void fireShot(World& w, Vec2 dir);
void applyUpgrade(World& w, Upgrade u);
void rollUpgrades(World& w);
void startNextWave(World& w);
void pushParticle(World& w, Particle p);
void floatText(World& w, Vec2 pos, Color c, const char* fmt, float v);
void pushShockwave(World& w, Vec2 pos, Color c, float size, float life);

struct Input {
    Vec2 move;
    Vec2 aimPoint;
    bool fire = false;
    bool dash = false;
    bool rewind = false;
    bool aimValid = true;
};

float enemyRadius(EnemyType t);
float enemyHp(EnemyType t, int wave);
float enemyRefund(EnemyType t);
const char* enemyName(EnemyType t);

} // namespace br
