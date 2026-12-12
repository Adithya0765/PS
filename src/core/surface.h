// WHAT REMAINS - rendering surface: alpha-blended Col buffer + drawing primitives.
// Everything is drawn as anti-aliased strokes so type stays crisp at any size.
#pragma once
#include "math.h"
#include <vector>
#include <cstring>

namespace wr {

struct Surface {
    int w = 0, h = 0;
    std::vector<uint32_t> px;

    void resize(int nw, int nh) {
        w = nw;
        h = nh;
        px.assign((size_t)w * h, 0xFF000000u);
    }

    inline void blend(int x, int y, Col c, float a) {
        if ((unsigned)x >= (unsigned)w || (unsigned)y >= (unsigned)h || a <= 0.f) return;
        if (a > 1.f) a = 1.f;
        uint32_t& d = px[(size_t)y * w + x];
        int dr = (int)(d & 255), dg = (int)((d >> 8) & 255), db = (int)((d >> 16) & 255);
        d = 0xFF000000u | ((uint32_t)(db + (int)((c.b() - db) * a)) << 16) |
            ((uint32_t)(dg + (int)((c.g() - dg) * a)) << 8) | (uint32_t)(dr + (int)((c.r() - dr) * a));
    }
    inline void addPx(int x, int y, Col c, float a) {
        if ((unsigned)x >= (unsigned)w || (unsigned)y >= (unsigned)h || a <= 0.f) return;
        if (a > 1.f) a = 1.f;
        uint32_t& d = px[(size_t)y * w + x];
        int dr = (int)(d & 255) + (int)(c.r() * a);
        int dg = (int)((d >> 8) & 255) + (int)(c.g() * a);
        int db = (int)((d >> 16) & 255) + (int)(c.b() * a);
        d = 0xFF000000u | ((uint32_t)(db > 255 ? 255 : db) << 16) |
            ((uint32_t)(dg > 255 ? 255 : dg) << 8) | (uint32_t)(dr > 255 ? 255 : dr);
    }

    void clear(Col c) {
        uint32_t v = 0xFF000000u | ((uint32_t)c.b() << 16) | ((uint32_t)c.g() << 8) | (uint32_t)c.r();
        std::fill(px.begin(), px.end(), v);
    }

    // vertical gradient fill, top -> bottom
    void clearGradient(Col top, Col bottom) {
        for (int y = 0; y < h; ++y) {
            float t = (float)y / (float)(h > 1 ? h - 1 : 1);
            Col c = mixc(top, bottom, smoothstep(t));
            uint32_t v = 0xFF000000u | ((uint32_t)c.b() << 16) | ((uint32_t)c.g() << 8) |
                         (uint32_t)c.r();
            uint32_t* row = &px[(size_t)y * w];
            for (int x = 0; x < w; ++x) row[x] = v;
        }
    }

    // ---------------- primitives ----------------

    void rect(float x0, float y0, float x1, float y1, Col c, float a = 1.f) {
        int ix0 = (int)std::floor(x0), ix1 = (int)std::ceil(x1);
        int iy0 = (int)std::floor(y0), iy1 = (int)std::ceil(y1);
        for (int y = iy0; y < iy1; ++y) {
            float cy = clampf(minf(y + 1.f, y1) - maxf((float)y, y0), 0.f, 1.f);
            for (int x = ix0; x < ix1; ++x) {
                float cx = clampf(minf(x + 1.f, x1) - maxf((float)x, x0), 0.f, 1.f);
                blend(x, y, c, cx * cy * a);
            }
        }
    }

    // anti-aliased line segment with a soft radial falloff (feels like ink on paper)
    void line(V2 a, V2 b, float w, Col c, float al = 1.f) {
        float hw = w * 0.5f + 0.5f;
        int x0 = (int)std::floor(minf(a.x, b.x) - hw);
        int x1 = (int)std::ceil(maxf(a.x, b.x) + hw);
        int y0 = (int)std::floor(minf(a.y, b.y) - hw);
        int y1 = (int)std::ceil(maxf(a.y, b.y) + hw);
        float hw2 = w * 0.5f;
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                V2 p((float)x + 0.5f, (float)y + 0.5f);
                float d = distPointSeg(p, a, b);
                float cov = clampf(hw2 - d + 0.5f, 0.f, 1.f);
                if (cov > 0.f) blend(x, y, c, cov * al);
            }
        }
    }

    // slightly tapered stroke: thicker at `a`, thinner at `b`. Used for calligraphic type.
    void taper(V2 a, V2 b, float wa, float wb, Col c, float al = 1.f) {
        float maxw = maxf(wa, wb) * 0.5f + 0.5f;
        int x0 = (int)std::floor(minf(a.x, b.x) - maxw);
        int x1 = (int)std::ceil(maxf(a.x, b.x) + maxw);
        int y0 = (int)std::floor(minf(a.y, b.y) - maxw);
        int y1 = (int)std::ceil(maxf(a.y, b.y) + maxw);
        float l = maxf(len(b - a), 1e-4f);
        V2 dir = (b - a) / l;
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                V2 p((float)x + 0.5f, (float)y + 0.5f);
                float t;
                float d = distPointSegT(p, a, b, &t);
                float halfw = lerpf(wa, wb, t) * 0.5f;
                float cov = clampf(halfw - d + 0.5f, 0.f, 1.f);
                if (cov > 0.f) blend(x, y, c, cov * al);
            }
        }
        (void)dir;
    }

    void disc(V2 c, float r, Col col, float al = 1.f) {
        if (r <= 0.f) return;
        int x0 = (int)std::floor(c.x - r - 1), x1 = (int)std::ceil(c.x + r + 1);
        int y0 = (int)std::floor(c.y - r - 1), y1 = (int)std::ceil(c.y + r + 1);
        for (int y = y0; y <= y1; ++y) {
            float dy = (float)y + 0.5f - c.y;
            for (int x = x0; x <= x1; ++x) {
                float dx = (float)x + 0.5f - c.x;
                float d = std::sqrt(dx * dx + dy * dy);
                float cov = clampf(r - d + 0.5f, 0.f, 1.f);
                if (cov > 0.f) blend(x, y, col, cov * al);
            }
        }
    }

    // soft radial glow - the main atmosphere tool
    void glow(V2 c, float r, Col col, float al = 1.f, float power = 2.2f) {
        if (r <= 0.f || al <= 0.f) return;
        int x0 = (int)std::floor(c.x - r), x1 = (int)std::ceil(c.x + r);
        int y0 = (int)std::floor(c.y - r), y1 = (int)std::ceil(c.y + r);
        float inv = 1.f / maxf(r, 1e-3f);
        for (int y = y0; y <= y1; ++y) {
            float dy = (float)y + 0.5f - c.y;
            for (int x = x0; x <= x1; ++x) {
                float dx = (float)x + 0.5f - c.x;
                float d = std::sqrt(dx * dx + dy * dy) * inv;
                if (d >= 1.f) continue;
                float f = 1.f - d;
                addPx(x, y, col, std::pow(f, power) * al);
            }
        }
    }

    void ring(V2 c, float r, float w, Col col, float al = 1.f) {
        float hw = w * 0.5f;
        int x0 = (int)std::floor(c.x - r - hw - 1), x1 = (int)std::ceil(c.x + r + hw + 1);
        int y0 = (int)std::floor(c.y - r - hw - 1), y1 = (int)std::ceil(c.y + r + hw + 1);
        for (int y = y0; y <= y1; ++y) {
            float dy = (float)y + 0.5f - c.y;
            for (int x = x0; x <= x1; ++x) {
                float dx = (float)x + 0.5f - c.x;
                float d = std::sqrt(dx * dx + dy * dy);
                float cov = clampf(hw - std::fabs(d - r) + 0.5f, 0.f, 1.f);
                if (cov > 0.f) blend(x, y, col, cov * al);
            }
        }
    }

    // vertical volumetric shaft of light (used for rain-lit windows, door gaps)
    void lightShaft(float x, float top, float bottom, float width, Col col, float al) {
        for (float y = top; y < bottom; y += 1.f) {
            float t = (y - top) / maxf(bottom - top, 1.f);
            float w = width * (0.35f + 0.65f * (1.f - t));
            float a = al * (1.f - t * 0.85f);
            for (float x2 = x - w * 0.5f; x2 < x + w * 0.5f; x2 += 1.f) {
                float k = 1.f - std::fabs((x2 - x) / (w * 0.5f));
                addPx((int)x2, (int)y, col, a * k * k * 0.5f);
            }
        }
    }

    void blitTo(uint32_t* dst, int dstW, int dstH, int ox, int oy, float scale) {
        for (int y = 0; y < dstH; ++y) {
            int sy = (int)((y - oy) / scale);
            if ((unsigned)sy >= (unsigned)h) continue;
            uint32_t* drow = dst + (size_t)y * dstW;
            const uint32_t* srow = &px[(size_t)sy * w];
            for (int x = 0; x < dstW; ++x) {
                int sx = (int)((x - ox) / scale);
                if ((unsigned)sx >= (unsigned)w) continue;
                drow[x] = srow[sx];
            }
        }
    }
};

// ------------------------------------------------------------------ post
// Separable box blur on a float luminance mask. Used for vignette/soft-focus passes.
struct Bloom {
    int w = 0, h = 0, div = 4;
    std::vector<float> mask, tmp;

    void init(int sw, int sh, int d) {
        div = d;
        w = sw / div;
        h = sh / div;
        mask.assign((size_t)w * h, 0.f);
        tmp.assign((size_t)w * h, 0.f);
    }
    void clear() { std::fill(mask.begin(), mask.end(), 0.f); }

    // stamp a soft blob into the glow mask
    void stamp(float x, float y, float r, float intensity) {
        float gx = x / (float)div, gy = y / (float)div, gr = maxf(r / (float)div, 0.7f);
        int x0 = (int)(gx - gr * 2.f), x1 = (int)(gx + gr * 2.f);
        int y0 = (int)(gy - gr * 2.f), y1 = (int)(gy + gr * 2.f);
        for (int yy = y0; yy <= y1; ++yy) {
            if ((unsigned)yy >= (unsigned)h) continue;
            float dy = (float)yy - gy;
            for (int xx = x0; xx <= x1; ++xx) {
                if ((unsigned)xx >= (unsigned)w) continue;
                float dx = (float)xx - gx;
                float d = std::sqrt(dx * dx + dy * dy) / gr;
                if (d >= 2.f) continue;
                float f = 1.f - d * 0.5f;
                mask[(size_t)yy * w + xx] += f * f * intensity;
            }
        }
    }
    void blur(int passes, int radius) {
        if (radius < 1) radius = 1;
        for (int p = 0; p < passes; ++p) {
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) {
                    float s = 0.f;
                    int n = 0;
                    for (int i = -radius; i <= radius; ++i) {
                        int xx = x + i;
                        if ((unsigned)xx >= (unsigned)w) continue;
                        s += mask[(size_t)y * w + xx];
                        n++;
                    }
                    tmp[(size_t)y * w + x] = s / (float)n;
                }
            }
            mask.swap(tmp);
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) {
                    float s = 0.f;
                    int n = 0;
                    for (int i = -radius; i <= radius; ++i) {
                        int yy = y + i;
                        if ((unsigned)yy >= (unsigned)h) continue;
                        s += mask[(size_t)yy * w + x];
                        n++;
                    }
                    tmp[(size_t)y * w + x] = s / (float)n;
                }
            }
            mask.swap(tmp);
        }
    }
    float at(int x, int y) const {
        int gx = x / div, gy = y / div;
        if ((unsigned)gx >= (unsigned)w || (unsigned)gy >= (unsigned)h) return 0.f;
        return mask[(size_t)gy * w + gx];
    }
};

} // namespace wr
