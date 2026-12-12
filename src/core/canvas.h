// Software canvas: all visuals in BURN RATE are drawn with these primitives.
// No image files, no textures, no external renderer.
#pragma once
#include "common.h"
#include "font.h"
#include <vector>

namespace br {

struct Canvas {
    int w = 0, h = 0;
    std::vector<uint32_t> px;

    void resize(int nw, int nh) {
        w = nw; h = nh;
        px.assign((size_t)w * h, 0);
    }
    inline void blend(int x, int y, Color c, float a) {
        if ((unsigned)x >= (unsigned)w || (unsigned)y >= (unsigned)h || a <= 0.f) return;
        if (a > 1.f) a = 1.f;
        uint32_t& d = px[(size_t)y * w + x];
        int dr = (int)(d & 255), dg = (int)((d >> 8) & 255), db = (int)((d >> 16) & 255);
        int sr = c.r(), sg = c.g(), sb = c.b();
        dr = (int)(dr + (sr - dr) * a);
        dg = (int)(dg + (sg - dg) * a);
        db = (int)(db + (sb - db) * a);
        dr = dr > 255 ? 255 : dr;
        dg = dg > 255 ? 255 : dg;
        db = db > 255 ? 255 : db;
        d = 0xFF000000u | ((uint32_t)db << 16) | ((uint32_t)dg << 8) | (uint32_t)dr;
    }
    // Additive - used for light / glow.
    inline void add(int x, int y, Color c, float a) {
        if ((unsigned)x >= (unsigned)w || (unsigned)y >= (unsigned)h || a <= 0.f) return;
        if (a > 1.f) a = 1.f;
        uint32_t& d = px[(size_t)y * w + x];
        int dr = (int)(d & 255), dg = (int)((d >> 8) & 255), db = (int)((d >> 16) & 255);
        dr += (int)(c.r() * a); dg += (int)(c.g() * a); db += (int)(c.b() * a);
        dr = dr > 255 ? 255 : dr;
        dg = dg > 255 ? 255 : dg;
        db = db > 255 ? 255 : db;
        d = 0xFF000000u | ((uint32_t)db << 16) | ((uint32_t)dg << 8) | (uint32_t)dr;
    }
    void clear(Color c) {
        uint32_t v = 0xFF000000u | ((uint32_t)c.b() << 16) | ((uint32_t)c.g() << 8) | (uint32_t)c.r();
        std::fill(px.begin(), px.end(), v);
    }
};

// ---------------------------------------------------------------------------

struct Renderer {
    Canvas main, glow;
    int gw = 0, gh = 0;
    std::vector<uint32_t> tmp;
    bool emissive = true;   // when false, primitives skip the glow buffer
    float glowMul = 1.f;    // scales this primitive's bloom contribution

    void init(int w, int h) {
        main.resize(w, h);
        gw = w / 4; gh = h / 4;
        glow.resize(gw, gh);
        tmp.resize((size_t)gw * gh);
    }
    inline float sx() const { return (float)gw / (float)main.w; }
    inline float sy() const { return (float)gh / (float)main.h; }

    void clearFrame(Color bg) {
        main.clear(bg);
        glow.clear({0xFF000000u});
    }

    // soft filled disc with 1px feathered edge
    void disc(float cx, float cy, float r, Color c, float alpha = 1.f, bool additive = false,
              bool toGlow = true) {
        if (r <= 0.05f) return;
        int x0 = (int)std::floor(cx - r - 1), x1 = (int)std::ceil(cx + r + 1);
        int y0 = (int)std::floor(cy - r - 1), y1 = (int)std::ceil(cy + r + 1);
        for (int y = y0; y <= y1; ++y) {
            float dy = (float)y + 0.5f - cy;
            for (int x = x0; x <= x1; ++x) {
                float dx = (float)x + 0.5f - cx;
                float d = std::sqrt(dx * dx + dy * dy);
                float cov = clampf(r - d + 0.5f, 0.f, 1.f);
                if (cov <= 0.f) continue;
                float a = cov * alpha;
                if (additive) main.add(x, y, c, a);
                else main.blend(x, y, c, a);
            }
        }
        if (emissive && toGlow) glowDisc(cx * sx(), cy * sy(), r * sx() + 0.9f, c, alpha * glowMul);
    }
    // Vec2 conveniences
    void disc(Vec2 c, float r, Color col, float alpha = 1.f, bool additive = false,
              bool toGlow = true) {
        disc(c.x, c.y, r, col, alpha, additive, toGlow);
    }
    void ringV(Vec2 c, float r, float thick, Color col, float alpha = 1.f,
               float a0 = 0.f, float a1 = TAU) {
        float span = a1 - a0;
        int n = (int)(std::fabs(span) * r * 0.5f) + 6;
        if (n > 900) n = 900;
        Vec2 prev = c + fromAngle(a0) * r;
        for (int i = 1; i <= n; ++i) {
            float a = a0 + span * (float)i / (float)n;
            Vec2 p = c + fromAngle(a) * r;
            line(prev, p, thick, col, alpha);
            prev = p;
        }
    }
    void glowDisc(float cx, float cy, float r, Color c, float alpha) {
        int x0 = (int)std::floor(cx - r - 0.5f), x1 = (int)std::ceil(cx + r + 0.5f);
        int y0 = (int)std::floor(cy - r - 0.5f), y1 = (int)std::ceil(cy + r + 0.5f);
        for (int y = y0; y <= y1; ++y) {
            float dy = (float)y + 0.5f - cy;
            for (int x = x0; x <= x1; ++x) {
                float dx = (float)x + 0.5f - cx;
                float d = std::sqrt(dx * dx + dy * dy);
                float cov = clampf(r - d + 0.5f, 0.f, 1.f);
                if (cov > 0.f) glow.add(x, y, c, cov * alpha * 0.55f);
            }
        }
    }

    void line(Vec2 a, Vec2 b, float thick, Color c, float alpha = 1.f, bool additive = false,
              bool toGlow = true) {
        Vec2 d = b - a;
        float l = len(d);
        if (l < 0.0001f) { disc(a.x, a.y, thick * 0.5f, c, alpha, additive, toGlow); return; }
        float rr = thick * 0.5f;
        float step = maxf(0.35f, rr * 0.45f);
        int n = (int)(l / step) + 1;
        for (int i = 0; i <= n; ++i) {
            float t = minf(1.f, (float)i / (float)n);
            disc(a.x + d.x * t, a.y + d.y * t, rr, c, alpha, additive, toGlow);
        }
    }

    // ring outline with optional arc range
    void ring(Vec2 c, float r, float thick, Color col, float alpha = 1.f,
              float a0 = 0.f, float a1 = TAU) {
        float span = a1 - a0;
        int n = (int)(std::fabs(span) * r * 0.5f) + 6;
        if (n > 900) n = 900;
        Vec2 prev = c + fromAngle(a0) * r;
        for (int i = 1; i <= n; ++i) {
            float a = a0 + span * (float)i / (float)n;
            Vec2 p = c + fromAngle(a) * r;
            line(prev, p, thick, col, alpha);
            prev = p;
        }
    }

    void polyFill(const Vec2* pts, int n, Color c, float alpha = 1.f) {
        if (n < 3) return;
        float minx = pts[0].x, maxx = pts[0].x, miny = pts[0].y, maxy = pts[0].y;
        for (int i = 1; i < n; ++i) {
            minx = minf(minx, pts[i].x); maxx = maxf(maxx, pts[i].x);
            miny = minf(miny, pts[i].y); maxy = maxf(maxy, pts[i].y);
        }
        int y0 = (int)std::floor(miny), y1 = (int)std::ceil(maxy);
        for (int y = y0; y <= y1; ++y) {
            float fy = (float)y + 0.5f;
            float xs[16];
            int cnt = 0;
            for (int i = 0; i < n && cnt < 16; ++i) {
                Vec2 p = pts[i], q = pts[(i + 1) % n];
                if ((p.y <= fy && q.y > fy) || (q.y <= fy && p.y > fy)) {
                    float t = (fy - p.y) / (q.y - p.y);
                    xs[cnt++] = p.x + (q.x - p.x) * t;
                }
            }
            std::sort(xs, xs + cnt);
            for (int i = 0; i + 1 < cnt; i += 2) {
                int xa = (int)std::ceil(xs[i] - 0.5f), xb = (int)std::floor(xs[i + 1] - 0.5f);
                for (int x = xa; x <= xb; ++x) main.blend(x, y, c, alpha);
                if (emissive) {
                    int gxa = (int)(xa * sx()), gxb = (int)(xb * sx());
                    int gy = (int)(y * sy());
                    for (int gx = gxa; gx <= gxb; ++gx) glow.blend(gx, gy, c, alpha * 0.35f * glowMul);
                }
            }
        }
    }

    void polyStroke(const Vec2* pts, int n, float thick, Color c, float alpha = 1.f, bool close = true) {
        for (int i = 0; i < n - (close ? 0 : 1); ++i)
            line(pts[i], pts[(i + 1) % n], thick, c, alpha);
    }

    void rect(float x, float y, float w, float h, Color c, float alpha = 1.f) {
        int x0 = (int)x, y0 = (int)y, x1 = (int)(x + w), y1 = (int)(y + h);
        for (int yy = y0; yy < y1; ++yy)
            for (int xx = x0; xx < x1; ++xx) main.blend(xx, yy, c, alpha);
    }

    // ---- text ----
    static float textWidth(const char* s, float scale) { return (float)std::strlen(s) * 6.f * scale; }

    void text(const char* s, float x, float y, float scale, Color c, float alpha = 1.f,
              bool glowText = true) {
        float cx = x;
        for (const char* p = s; *p; ++p) {
            unsigned ch = (unsigned char)*p;
            if (ch < 32 || ch > 126) ch = '?';
            const uint8_t* g = kFont5x7[ch - 32];
            for (int row = 0; row < 7; ++row) {
                uint8_t bits = g[row];
                if (!bits) continue;
                for (int col = 0; col < 5; ++col) {
                    if (!(bits & (1 << (4 - col)))) continue;
                    float px0 = cx + col * scale, py0 = y + row * scale;
                    int ix0 = (int)px0, iy0 = (int)py0;
                    int ix1 = (int)(px0 + scale + 0.5f), iy1 = (int)(py0 + scale + 0.5f);
                    for (int yy = iy0; yy < iy1; ++yy)
                        for (int xx = ix0; xx < ix1; ++xx) main.blend(xx, yy, c, alpha);
                    if (glowText && emissive) {
                        for (int yy = iy0; yy < iy1; ++yy)
                            for (int xx = ix0; xx < ix1; ++xx)
                                glow.blend((int)(xx * sx()), (int)(yy * sy()), c, alpha * 0.45f * glowMul);
                    }
                }
            }
            cx += 6.f * scale;
        }
    }
    void textCentered(const char* s, float cx, float y, float scale, Color c, float alpha = 1.f) {
        text(s, cx - textWidth(s, scale) * 0.5f, y, scale, c, alpha);
    }
    void textRight(const char* s, float rx, float y, float scale, Color c, float alpha = 1.f) {
        text(s, rx - textWidth(s, scale), y, scale, c, alpha);
    }

    // ---- post ----
    void blurGlow(int passes) {
        for (int k = 0; k < passes; ++k) {
            const int R = 2;
            // horizontal
            for (int y = 0; y < gh; ++y) {
                uint32_t* row = &glow.px[(size_t)y * gw];
                for (int x = 0; x < gw; ++x) {
                    int r = 0, g = 0, b = 0, n = 0;
                    for (int i = -R; i <= R; ++i) {
                        int xx = x + i;
                        if (xx < 0 || xx >= gw) continue;
                        uint32_t v = row[xx];
                        r += (int)(v & 255); g += (int)((v >> 8) & 255); b += (int)((v >> 16) & 255);
                        ++n;
                    }
                    tmp[(size_t)y * gw + x] = 0xFF000000u | ((uint32_t)(b / n) << 16) |
                                              ((uint32_t)(g / n) << 8) | (uint32_t)(r / n);
                }
            }
            std::copy(tmp.begin(), tmp.end(), glow.px.begin());
            // vertical
            for (int y = 0; y < gh; ++y) {
                for (int x = 0; x < gw; ++x) {
                    int r = 0, g = 0, b = 0, n = 0;
                    for (int i = -R; i <= R; ++i) {
                        int yy = y + i;
                        if (yy < 0 || yy >= gh) continue;
                        uint32_t v = glow.px[(size_t)yy * gw + x];
                        r += (int)(v & 255); g += (int)((v >> 8) & 255); b += (int)((v >> 16) & 255);
                        ++n;
                    }
                    tmp[(size_t)y * gw + x] = 0xFF000000u | ((uint32_t)(b / n) << 16) |
                                              ((uint32_t)(g / n) << 8) | (uint32_t)(r / n);
                }
            }
            std::copy(tmp.begin(), tmp.end(), glow.px.begin());
        }
    }

    float bloomAmt = 0.55f;
    void composite(float vignette = 0.32f, float grain = 0.03f, float scan = 0.035f,
                   uint32_t frameSeed = 1u) {
        blurGlow(1);
        float bl = bloomAmt;
        static uint8_t hdr[256];
        static bool lutInit = false;
        if (!lutInit) {
            for (int i = 0; i < 256; ++i) {
                float v = (float)i / 255.f;
                v = clampf((v - 0.030f) * 1.20f, 0.f, 1.f);
                v = std::pow(v, 0.92f);
                hdr[i] = (uint8_t)clampf(v * 255.f + 0.5f, 0.f, 255.f);
            }
            lutInit = true;
        }
        float vw = (float)main.w, vh = (float)main.h;
        float cx = vw * 0.5f, cy = vh * 0.5f;
        float maxd = std::sqrt(cx * cx + cy * cy);
        for (int y = 0; y < main.h; ++y) {
            int gy = (int)(y * sy()); if (gy >= gh) gy = gh - 1;
            float dy = (float)y - cy;
            bool doGrain = ((y & 1) == 0);
            for (int x = 0; x < main.w; ++x) {
                int gx = (int)(x * sx()); if (gx >= gw) gx = gw - 1;
                uint32_t gv = glow.px[(size_t)gy * gw + gx];
                uint32_t& dv = main.px[(size_t)y * main.w + x];
                int r = (int)(dv & 255), g = (int)((dv >> 8) & 255), b = (int)((dv >> 16) & 255);
                r = (int)minf(255.f, r + (gv & 255) * bl);
                g = (int)minf(255.f, g + ((gv >> 8) & 255) * bl);
                b = (int)minf(255.f, b + ((gv >> 16) & 255) * bl);
                // vignette
                float dx = (float)x - cx;
                float d = std::sqrt(dx * dx + dy * dy) / maxd;
                float vig = 1.f - vignette * smooth((d - 0.45f) / 0.65f);
                // scanlines
                float sl = ((y & 3) == 0) ? (1.f - scan) : 1.f;
                // grain (cheap deterministic hash)
                float gr = 0.f;
                if (doGrain && grain > 0.f) {
                    uint32_t hsh = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + frameSeed * 2246822519u;
                    hsh = (hsh ^ (hsh >> 13)) * 1274126177u;
                    gr = ((hsh >> 8) & 255) / 255.f - 0.5f;
                }
                float m = vig * sl;
                r = (int)clampf(r * m + gr * grain * 255.f, 0.f, 255.f);
                g = (int)clampf(g * m + gr * grain * 255.f, 0.f, 255.f);
                b = (int)clampf(b * m + gr * grain * 255.f, 0.f, 255.f);
                dv = 0xFF000000u | ((uint32_t)hdr[b] << 16) | ((uint32_t)hdr[g] << 8) | (uint32_t)hdr[r];
            }
        }
    }
};

} // namespace br
