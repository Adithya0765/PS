// BURN RATE - procedural audio.
// Every sound is synthesised at runtime: no samples, no audio files.
// The engine is platform-agnostic; the Windows layer only pumps `mix()`.
#pragma once
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace br {
namespace audio {

constexpr int SAMPLE_RATE = 44100;
constexpr int MAX_VOICES = 40;

enum class Sfx : uint8_t {
    Shot, Hit, Explode, BigExplode, Dash, Rewind, Upgrade, Death, Graze, WaveStart, UiMove, UiSelect,
    Count
};

enum Wave : uint8_t { W_SINE, W_SQUARE, W_SAW, W_TRI, W_NOISE };

struct Voice {
    bool active = false;
    Wave wave = W_SINE;
    float phase = 0.f;
    float f0 = 440.f, f1 = 440.f;
    float env = 0.f;       // current amplitude
    float attack = 0.002f;
    float decay = 0.25f;   // seconds to near-zero
    float gain = 0.3f;
    float lp = 0.f;        // one-pole lowpass state
    float lpCoef = 1.f;
    float pitchEnv = 0.f;  // extra pitch bend amount
    float pitchTau = 0.f;
    float t = 0.f;
    uint32_t noiseState = 0x1234567u;
};

struct Drone {
    float ph1 = 0.f, ph2 = 0.f, ph3 = 0.f;
    float gain = 0.f;
    float filter = 0.f;
    float targetGain = 0.12f;
    float tension = 0.f;      // 0..1 -> drives tempo + dissonance
    float beatT = 0.f;
    float kickEnv = 0.f;
    float tickEnv = 0.f;
    int beatIndex = 0;
};

// The mixer runs on the audio thread while gameplay fires SFX from the main thread, so the
// voice pool is guarded by a tiny spin lock. Critical sections are microseconds long.
static std::atomic<int> g_lock{0};
struct AudioLock {
    AudioLock() {
        int expected = 0;
        while (!g_lock.compare_exchange_weak(expected, 1, std::memory_order_acquire,
                                             std::memory_order_relaxed))
            expected = 0;
    }
    ~AudioLock() { g_lock.store(0, std::memory_order_release); }
};

static Voice g_voices[MAX_VOICES];
static Drone g_drone;
static float g_tensionWrite = 0.f;
static float g_musicWrite = 0.f;
static float g_master = 0.75f;
static bool g_muted = false;

inline float noiseOf(Voice& v) {
    v.noiseState ^= v.noiseState << 13;
    v.noiseState ^= v.noiseState >> 17;
    v.noiseState ^= v.noiseState << 5;
    return ((v.noiseState >> 8) & 0xFFFF) / 32768.f - 1.f;
}
inline float waveAt(Voice& v) {
    switch (v.wave) {
        case W_SINE: return std::sin(v.phase);
        case W_SQUARE: return std::sin(v.phase) >= 0.f ? 1.f : -1.f;
        case W_SAW: return 2.f * (v.phase / 6.283185f - std::floor(v.phase / 6.283185f + 0.5f));
        case W_TRI: {
            float x = v.phase / 6.283185f;
            x = x - std::floor(x);
            return 4.f * std::fabs(x - 0.5f) - 1.f;
        }
        case W_NOISE: return noiseOf(v);
    }
    return 0.f;
}

inline Voice* alloc() {
    for (int i = 0; i < MAX_VOICES; ++i) {
        if (!g_voices[i].active) return &g_voices[i];
    }
    // steal quietest
    int best = 0;
    float lowest = 1e9f;
    for (int i = 0; i < MAX_VOICES; ++i) {
        if (g_voices[i].gain * g_voices[i].env < lowest) {
            lowest = g_voices[i].gain * g_voices[i].env;
            best = i;
        }
    }
    return &g_voices[best];
}

inline void play(Wave w, float f0, float f1, float dur, float gain, float lp = 1.f,
                 float drive = 1.f) {
    Voice* v = alloc();
    *v = Voice{};
    v->active = true;
    v->wave = w;
    v->f0 = f0;
    v->f1 = f1;
    v->decay = dur;
    v->gain = gain;
    v->lpCoef = lp;
    v->pitchEnv = drive;
    v->noiseState = (uint32_t)(f0 * 7919.f) | 1u;
    v->phase = 0.f;
}

inline void setMaster(float m) { g_master = m; }
inline void setMuted(bool m) { g_muted = m; }
inline bool muted() { return g_muted; }

// ---------------------------------------------------------------- sound design
inline void sfx(Sfx s, float intensity = 1.f) {
    AudioLock guard;
    switch (s) {
        case Sfx::Shot:
            play(W_SQUARE, 760.f, 320.f, 0.055f, 0.10f * intensity, 0.35f);
            play(W_NOISE, 2000.f, 400.f, 0.03f, 0.05f * intensity, 0.2f);
            break;
        case Sfx::Hit:
            play(W_NOISE, 900.f, 200.f, 0.05f, 0.13f * intensity, 0.35f);
            play(W_SQUARE, 220.f, 120.f, 0.05f, 0.07f * intensity, 0.5f);
            break;
        case Sfx::Explode:
            play(W_NOISE, 700.f, 90.f, 0.28f, 0.22f * intensity, 0.16f);
            play(W_SINE, 150.f, 45.f, 0.22f, 0.16f * intensity, 1.f);
            break;
        case Sfx::BigExplode:
            play(W_NOISE, 900.f, 40.f, 0.75f, 0.30f, 0.10f);
            play(W_SINE, 110.f, 28.f, 0.7f, 0.30f, 1.f);
            play(W_SAW, 180.f, 60.f, 0.4f, 0.10f, 0.3f);
            break;
        case Sfx::Dash:
            play(W_NOISE, 3200.f, 600.f, 0.16f, 0.13f, 0.5f);
            play(W_SINE, 500.f, 900.f, 0.10f, 0.06f, 1.f);
            break;
        case Sfx::Rewind:
            // descending shepard-ish sweep = time reversing
            play(W_SAW, 1200.f, 160.f, 0.45f, 0.16f, 0.45f);
            play(W_SINE, 900.f, 200.f, 0.45f, 0.10f, 1.f);
            play(W_NOISE, 1500.f, 300.f, 0.35f, 0.06f, 0.3f);
            break;
        case Sfx::Upgrade:
            play(W_TRI, 520.f, 880.f, 0.22f, 0.14f, 1.f);
            play(W_SINE, 780.f, 1320.f, 0.30f, 0.10f, 1.f);
            play(W_TRI, 1040.f, 1760.f, 0.34f, 0.07f, 1.f);
            break;
        case Sfx::Death:
            play(W_SAW, 320.f, 30.f, 1.4f, 0.26f, 0.22f);
            play(W_SINE, 180.f, 22.f, 1.6f, 0.22f, 1.f);
            play(W_NOISE, 1400.f, 40.f, 0.9f, 0.14f, 0.15f);
            break;
        case Sfx::Graze:
            play(W_SINE, 1500.f, 2100.f, 0.06f, 0.05f, 1.f);
            break;
        case Sfx::WaveStart:
            play(W_TRI, 180.f, 260.f, 0.5f, 0.12f, 1.f);
            play(W_SINE, 90.f, 130.f, 0.8f, 0.10f, 1.f);
            break;
        case Sfx::UiMove:
            play(W_SQUARE, 620.f, 620.f, 0.04f, 0.05f, 0.4f);
            break;
        case Sfx::UiSelect:
            play(W_SQUARE, 480.f, 760.f, 0.10f, 0.07f, 0.5f);
            play(W_SINE, 960.f, 1200.f, 0.14f, 0.05f, 1.f);
            break;
        default: break;
    }
}

// ---------------------------------------------------------------- music bed
// Simple scalars read once per mix block: plain stores are fine here and avoid
// taking the spin lock on every gameplay frame.
inline void setTension(float t01) { g_tensionWrite = t01 < 0.f ? 0.f : (t01 > 1.f ? 1.f : t01); }
inline void setMusic(bool on) { g_musicWrite = on ? 0.13f : 0.f; }

// Fills `frames` of mono float audio. Caller converts to 16-bit.
inline void mix(float* out, int frames) {
    AudioLock guard;
    Drone& d = g_drone;
    d.tension = g_tensionWrite;
    d.targetGain = g_musicWrite;
    for (int i = 0; i < frames; ++i) out[i] = 0.f;

    if (!g_muted) {
        for (int vi = 0; vi < MAX_VOICES; ++vi) {
            Voice& v = g_voices[vi];
            if (!v.active) continue;
            for (int i = 0; i < frames; ++i) {
                v.t += 1.f / SAMPLE_RATE;
                float lifeK = v.t / v.decay;
                if (lifeK >= 1.f) { v.active = false; break; }
                // exponential decay envelope with 3ms attack
                float att = v.t < 0.003f ? v.t / 0.003f : 1.f;
                float env = att * std::exp(-3.2f * lifeK) * (1.f - lifeK * lifeK);
                float f = v.f0 * std::pow(v.f1 / v.f0, lifeK);
                v.phase += 6.283185f * f / SAMPLE_RATE;
                if (v.phase > 6.283185f) v.phase -= 6.283185f;
                float s = waveAt(v) * env * v.gain;
                // one-pole lowpass for warmth
                v.lp += (s - v.lp) * v.lpCoef;
                out[i] += v.lp;
            }
        }
    }

    // ---- drone: two detuned saws + fifth, filtered; tempo follows tension
    float g = d.gain;
    for (int i = 0; i < frames; ++i) {
        g += (d.targetGain - g) * (1.f / SAMPLE_RATE) * 0.8f;
        d.ph1 += 6.283185f * (55.f * (1.f + d.tension * 0.06f)) / SAMPLE_RATE;
        d.ph2 += 6.283185f * 55.4f / SAMPLE_RATE;
        d.ph3 += 6.283185f * 82.5f / SAMPLE_RATE;
        if (d.ph1 > 6.283185f) d.ph1 -= 6.283185f;
        if (d.ph2 > 6.283185f) d.ph2 -= 6.283185f;
        if (d.ph3 > 6.283185f) d.ph3 -= 6.283185f;
        float s = 0.f;
        s += std::sin(d.ph1) * 0.5f;
        s += std::sin(d.ph2) * 0.35f;
        s += std::sin(d.ph3) * (0.10f + d.tension * 0.12f);
        // slow filter movement
        float cut = 0.012f + d.tension * 0.02f;
        d.filter += (s - d.filter) * cut;
        float body = d.filter * g;

        // heartbeat: tempo rises with tension (52 -> 150 bpm)
        float bpm = 52.f + d.tension * 98.f;
        float beatDur = 60.f / bpm;
        d.beatT += 1.f / SAMPLE_RATE;
        if (d.beatT >= beatDur) {
            d.beatT -= beatDur;
            d.beatIndex++;
            d.kickEnv = 1.f;
            if ((d.beatIndex & 1) == 0) d.tickEnv = 0.55f;
        }
        // kick: pitch-dropped sine thump
        float kick = 0.f;
        if (d.kickEnv > 0.0005f) {
            float f = 46.f + 90.f * d.kickEnv * d.kickEnv;
            static float kp = 0.f;
            kp += 6.283185f * f / SAMPLE_RATE;
            if (kp > 6.283185f) kp -= 6.283185f;
            kick = std::sin(kp) * d.kickEnv * d.kickEnv * 0.55f;
            d.kickEnv *= 0.9992f;
        }
        // tick: filtered noise
        float tick = 0.f;
        if (d.tickEnv > 0.0005f) {
            static uint32_t ns = 99991u;
            ns ^= ns << 13; ns ^= ns >> 17; ns ^= ns << 5;
            tick = (((ns >> 9) & 1023) / 512.f - 1.f) * d.tickEnv * 0.10f;
            d.tickEnv *= 0.9985f;
        }
        float mus = body + kick + tick;
        if (g_muted) mus = 0.f;
        out[i] += mus * g_master;
    }

    d.gain = g;
    // soft clip
    for (int i = 0; i < frames; ++i) out[i] = std::tanh(out[i] * 1.15f);
}

} // namespace audio
} // namespace br
