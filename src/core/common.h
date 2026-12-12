// BURN RATE - common math / helpers
// Everything here is header-only and dependency free.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>

namespace br {

constexpr float PI = 3.14159265358979f;
constexpr float TAU = 6.28318530717958f;

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float signf(float v) { return v < 0.f ? -1.f : (v > 0.f ? 1.f : 0.f); }
inline float maxf(float a, float b) { return a > b ? a : b; }
inline float minf(float a, float b) { return a < b ? a : b; }
inline float approach(float cur, float tgt, float rate) {
    if (cur < tgt) return minf(cur + rate, tgt);
    return maxf(cur - rate, tgt);
}
inline float smooth(float t) { t = clampf(t, 0.f, 1.f); return t * t * (3.f - 2.f * t); }
inline float wrapAngle(float a) {
    while (a > PI) a -= TAU;
    while (a < -PI) a += TAU;
    return a;
}

struct Vec2 {
    float x = 0.f, y = 0.f;
    Vec2() = default;
    Vec2(float x_, float y_) : x(x_), y(y_) {}
    Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
    Vec2 operator/(float s) const { return {x / s, y / s}; }
    Vec2 operator-() const { return {-x, -y}; }
    Vec2& operator+=(Vec2 o) { x += o.x; y += o.y; return *this; }
    Vec2& operator-=(Vec2 o) { x -= o.x; y -= o.y; return *this; }
    Vec2& operator*=(float s) { x *= s; y *= s; return *this; }
};
inline float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
inline float len(Vec2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline float lenSq(Vec2 a) { return a.x * a.x + a.y * a.y; }
inline Vec2 norm(Vec2 a) {
    float l = len(a);
    return l > 1e-6f ? a / l : Vec2{1.f, 0.f};
}
inline Vec2 perp(Vec2 a) { return {-a.y, a.x}; }
inline Vec2 rotate(Vec2 v, float a) {
    float c = std::cos(a), s = std::sin(a);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}
inline Vec2 fromAngle(float a) { return {std::cos(a), std::sin(a)}; }
inline Vec2 lerpV(Vec2 a, Vec2 b, float t) { return a + (b - a) * t; }
inline Vec2 clampLen(Vec2 v, float m) {
    float l = len(v);
    return (l > m && l > 1e-6f) ? v * (m / l) : v;
}

// Packed RGBA, little endian in memory -> 0xAABBGGRR on x86/windows DIB.
struct Color {
    uint32_t v = 0;
    Color() = default;
    constexpr Color(uint32_t raw) : v(raw) {}
    static constexpr Color rgba(int r, int g, int b, int a = 255) {
        return Color((uint32_t)(a & 255) << 24 | (uint32_t)(b & 255) << 16 |
                     (uint32_t)(g & 255) << 8 | (uint32_t)(r & 255));
    }
    int r() const { return (int)(v & 255); }
    int g() const { return (int)((v >> 8) & 255); }
    int b() const { return (int)((v >> 16) & 255); }
    int a() const { return (int)((v >> 24) & 255); }
};

inline Color mix(Color a, Color b, float t) {
    t = clampf(t, 0.f, 1.f);
    return Color::rgba((int)lerpf((float)a.r(), (float)b.r(), t),
                       (int)lerpf((float)a.g(), (float)b.g(), t),
                       (int)lerpf((float)a.b(), (float)b.b(), t),
                       (int)lerpf((float)a.a(), (float)b.a(), t));
}
inline Color withAlpha(Color c, float a) {
    return Color::rgba(c.r(), c.g(), c.b(), (int)clampf(a * 255.f, 0.f, 255.f));
}
inline Color scale(Color c, float s) {
    return Color::rgba((int)clampf(c.r() * s, 0, 255), (int)clampf(c.g() * s, 0, 255),
                       (int)clampf(c.b() * s, 0, 255), c.a());
}

// Deterministic RNG (xorshift32) - allows exact rewind/replay of the sim.
struct Rng {
    uint32_t s = 0x9E3779B9u;
    void seed(uint32_t v) { s = v ? v : 1u; }
    uint32_t next() {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return s;
    }
    float f() { return (next() >> 8) * (1.f / 16777216.f); }        // [0,1)
    float range(float a, float b) { return a + (b - a) * f(); }
    int irange(int a, int b) { return a + (int)(next() % (uint32_t)(b - a + 1)); }
    float sign() { return (next() & 1) ? 1.f : -1.f; }
};

} // namespace br
