// WHAT REMAINS - core math types.
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace wr {

constexpr float PI = 3.14159265358979f;
constexpr float TAU = 6.28318530717958f;

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float minf(float a, float b) { return a < b ? a : b; }
inline float maxf(float a, float b) { return a > b ? a : b; }
inline float smoothstep(float t) {
    t = clampf(t, 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}
inline float easeInOut(float t) {
    t = clampf(t, 0.f, 1.f);
    return t < 0.5f ? 2.f * t * t : 1.f - std::pow(-2.f * t + 2.f, 2.f) * 0.5f;
}
// exponential ease-out: fast start, long tail. Feels "physical".
inline float easeOutExpo(float t) {
    t = clampf(t, 0.f, 1.f);
    return t >= 1.f ? 1.f : 1.f - std::pow(2.f, -10.f * t);
}
inline float easeOutCubic(float t) {
    t = clampf(t, 0.f, 1.f);
    return 1.f - std::pow(1.f - t, 3.f);
}
inline float easeInCubic(float t) {
    t = clampf(t, 0.f, 1.f);
    return t * t * t;
}
// springy overshoot, for things that should feel alive
inline float easeOutBack(float t) {
    t = clampf(t, 0.f, 1.f);
    const float c1 = 1.70158f, c3 = c1 + 1.f;
    return 1.f + c3 * std::pow(t - 1.f, 3.f) + c1 * std::pow(t - 1.f, 2.f);
}

struct V2 {
    float x = 0, y = 0;
    V2() = default;
    V2(float x_, float y_) : x(x_), y(y_) {}
    V2 operator+(V2 o) const { return {x + o.x, y + o.y}; }
    V2 operator-(V2 o) const { return {x - o.x, y - o.y}; }
    V2 operator*(float s) const { return {x * s, y * s}; }
    V2 operator/(float s) const { return {x / s, y / s}; }
    V2& operator+=(V2 o) { x += o.x; y += o.y; return *this; }
    V2& operator-=(V2 o) { x -= o.x; y -= o.y; return *this; }
    V2& operator*=(float s) { x *= s; y *= s; return *this; }
};
inline float dot(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
inline float len(V2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline V2 norm(V2 a) {
    float l = len(a);
    return l > 1e-6f ? a / l : V2{1, 0};
}
inline V2 perp(V2 a) { return {-a.y, a.x}; }
inline V2 lerpV(V2 a, V2 b, float t) { return a + (b - a) * t; }
inline float distPointSeg(V2 p, V2 a, V2 b) {
    V2 ab = b - a, ap = p - a;
    float l2 = dot(ab, ab);
    float t = l2 > 1e-9f ? clampf(dot(ap, ab) / l2, 0.f, 1.f) : 0.f;
    return len(p - (a + ab * t));
}
inline float distPointSegT(V2 p, V2 a, V2 b, float* outT) {
    V2 ab = b - a, ap = p - a;
    float l2 = dot(ab, ab);
    float t = l2 > 1e-9f ? clampf(dot(ap, ab) / l2, 0.f, 1.f) : 0.f;
    if (outT) *outT = t;
    return len(p - (a + ab * t));
}

// sRGB-ish 0..255 packed as 0xAABBGGRR
struct Col {
    uint32_t v = 0;
    Col() = default;
    constexpr Col(uint32_t raw) : v(raw) {}
    static constexpr Col mk(int r, int g, int b, int a = 255) {
        return Col(((uint32_t)a << 24) | ((uint32_t)(b & 255) << 16) | ((uint32_t)(g & 255) << 8) |
                   (uint32_t)(r & 255));
    }
    int r() const { return (int)(v & 255); }
    int g() const { return (int)((v >> 8) & 255); }
    int b() const { return (int)((v >> 16) & 255); }
    int a() const { return (int)(v >> 24); }
};

inline Col mixc(Col a, Col b, float t) {
    t = clampf(t, 0.f, 1.f);
    return Col::mk((int)lerpf((float)a.r(), (float)b.r(), t),
                     (int)lerpf((float)a.g(), (float)b.g(), t),
                     (int)lerpf((float)a.b(), (float)b.b(), t),
                     (int)lerpf((float)a.a(), (float)b.a(), t));
}
inline Col mulc(Col c, float s) {
    return Col::mk((int)clampf(c.r() * s, 0, 255), (int)clampf(c.g() * s, 0, 255),
                     (int)clampf(c.b() * s, 0, 255), c.a());
}
inline Col alpha(Col c, float a) {
    return Col::mk(c.r(), c.g(), c.b(), (int)clampf(a * 255.f, 0.f, 255.f));
}

} // namespace wr
