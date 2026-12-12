// WHAT REMAINS - a hand-designed skeletal typeface.
//
// No font files. Each glyph is strokes on a 0..1 skeleton with real letterform
// proportions derived from a modular grid (x-height 0.5, cap 0.72, asc 0.78, desc -0.22).
// Strokes are drawn with tapered weight so text reads as calligraphic rather than
// plotted, and the whole thing stays crisp at any size because it is vector.
#pragma once
#include "math.h"
#include "surface.h"
#include <cstring>
#include <initializer_list>

namespace wr {

enum Cmd : uint8_t { MOVE, LINE, CURVE, CLOSE };

struct GlyphData {
    const uint8_t* d;
    int n;
    float width;    // advance width in em
    float lsb;      // left side bearing offset
};

// path builders -------------------------------------------------------------
// Coordinates: x right, y down. Baseline = 1.0. x-height top = 0.5.
// Cap top = 0.28. Ascender = 0.22. Descender = 1.22.
#define G_BASE 1.00f
#define G_XH 0.50f
#define G_CAP 0.28f
#define G_ASC 0.22f

struct PathBuf {
    uint8_t b[256];
    int n = 0;
    void mv(float, float) { b[n++] = MOVE; b[n++] = 0; b[n++] = 0; b[n++] = 0; b[n++] = 0; }
    void ln(float, float) { b[n++] = LINE; b[n++] = 0; b[n++] = 0; b[n++] = 0; b[n++] = 0; }
    void cv(float, float, float, float, float, float) {
        b[n++] = CURVE;
        b[n++] = 0; b[n++] = 0; b[n++] = 0; b[n++] = 0;
        b[n++] = 0;
    }
};

// The table below stores, per code point, a flat byte stream:
//   [cmd][x0][y0]  for MOVE/LINE   (x,y in 0..1 quantised to 1/255 of em)
//   [cmd][x0][y0][x1][y1][x2][y2]  for CURVE
// Coordinates are quantised to uint8 of the em box; 1 == 1/100 em.
// A compact but readable format: each point on the grid is stored as two bytes.

struct Glyph {
    const uint8_t* s = nullptr;
    int n = 0;
    float adv = 0.55f;
    float lsb = 0.f;
    float rsw = 0.f;   // right side bearing
};

// ---------------------------------------------------------------- stroke table
// Each glyph is a fixed array of [cmd,x,y,...] with coords in hundredths of em.

// A
static const uint8_t g_A[] = {MOVE,15,100, LINE,50,28, LINE,85,100,
                              MOVE,28,72, LINE,72,72};
// B
static const uint8_t g_B[] = {MOVE,18,28, MOVE,18,100, LINE,55,100,
                              MOVE,18,64, LINE,52,64,
                              MOVE,18,28, LINE,52,28};
// C
static const uint8_t g_C[] = {MOVE,88,34, LINE,70,25, LINE,45,25, LINE,22,38,
                              LINE,14,64, LINE,22,90, LINE,45,103, LINE,70,103, LINE,88,94};
// D
static const uint8_t g_D[] = {MOVE,16,28, LINE,16,100, LINE,48,100,
                              MOVE,16,28, LINE,48,28};
// E
static const uint8_t g_E[] = {MOVE,84,28, LINE,18,28, LINE,18,100, LINE,84,100,
                              MOVE,18,64, LINE,68,64};
// F
static const uint8_t g_F[] = {MOVE,84,28, LINE,18,28, LINE,18,100,
                              MOVE,18,64, LINE,66,64};
// G
static const uint8_t g_G[] = {MOVE,88,34, LINE,70,25, LINE,45,25, LINE,22,38,
                              LINE,14,64, LINE,22,90, LINE,45,103, LINE,74,103,
                              LINE,88,94, LINE,88,66, LINE,56,66};
// H
static const uint8_t g_H[] = {MOVE,18,28, LINE,18,100, MOVE,84,28, LINE,84,100,
                              MOVE,18,64, LINE,84,64};
// I
static const uint8_t g_I[] = {MOVE,50,28, LINE,50,100};
// J
static const uint8_t g_J[] = {MOVE,78,28, LINE,78,86, LINE,68,102, LINE,45,102,
                              LINE,28,90};
// K
static const uint8_t g_K[] = {MOVE,18,28, LINE,18,100, MOVE,84,28, LINE,18,72,
                              MOVE,38,58, LINE,88,100};
// L
static const uint8_t g_L[] = {MOVE,18,28, LINE,18,100, LINE,84,100};
// M
static const uint8_t g_M[] = {MOVE,14,100, LINE,14,28, LINE,50,74, LINE,86,28,
                              LINE,86,100};
// N
static const uint8_t g_N[] = {MOVE,16,100, LINE,16,28, LINE,84,100, LINE,84,28};
// O
static const uint8_t g_O[] = {MOVE,50,25, LINE,26,33, LINE,14,64, LINE,26,95,
                              LINE,50,103, LINE,74,95, LINE,86,64, LINE,74,33,
                              LINE,50,25};
// P
static const uint8_t g_P[] = {MOVE,18,28, LINE,18,100, MOVE,18,28, LINE,58,28,
                              LINE,74,40, LINE,74,56, LINE,58,66, LINE,18,66};
// Q
static const uint8_t g_Q[] = {MOVE,50,25, LINE,26,33, LINE,14,64, LINE,26,95,
                              LINE,50,103, LINE,74,95, LINE,86,64, LINE,74,33,
                              LINE,50,25, MOVE,60,80, LINE,90,108};
// R
static const uint8_t g_R[] = {MOVE,18,28, LINE,18,100, MOVE,18,28, LINE,58,28,
                              LINE,74,40, LINE,74,56, LINE,58,66, LINE,18,66,
                              MOVE,46,66, LINE,84,100};
// S
static const uint8_t g_S[] = {MOVE,82,36, LINE,66,26, LINE,42,26, LINE,24,36,
                              LINE,24,52, LINE,44,62, LINE,66,72, LINE,82,84,
                              LINE,82,94, LINE,64,103, LINE,40,103, LINE,22,94};
// T
static const uint8_t g_T[] = {MOVE,12,28, LINE,88,28, MOVE,50,28, LINE,50,100};
// U
static const uint8_t g_U[] = {MOVE,16,28, LINE,16,82, LINE,30,99, LINE,50,103,
                              LINE,70,99, LINE,84,82, LINE,84,28};
// V
static const uint8_t g_V[] = {MOVE,14,28, LINE,50,100, LINE,86,28};
// W
static const uint8_t g_W[] = {MOVE,8,28, LINE,26,100, LINE,50,54, LINE,74,100,
                              LINE,92,28};
// X
static const uint8_t g_X[] = {MOVE,16,28, LINE,84,100, MOVE,84,28, LINE,16,100};
// Y
static const uint8_t g_Y[] = {MOVE,14,28, LINE,50,66, LINE,86,28, MOVE,50,66,
                              LINE,50,100};
// Z
static const uint8_t g_Z[] = {MOVE,18,28, LINE,84,28, LINE,18,100, LINE,84,100};

// lowercase ---------------------------------------------------------------
// a
static const uint8_t g_a[] = {MOVE,36,54, LINE,64,54, LINE,70,66, LINE,70,100,
                              MOVE,70,70, LINE,52,56, LINE,32,56, LINE,22,70,
                              LINE,22,88, LINE,34,100, LINE,54,100, LINE,70,88};
// b
static const uint8_t g_b[] = {MOVE,20,22, LINE,20,100, MOVE,20,66, LINE,38,54,
                              LINE,56,54, LINE,70,66, LINE,70,88, LINE,56,100,
                              LINE,38,100, LINE,20,86};
// c
static const uint8_t g_c[] = {MOVE,70,60, LINE,56,54, LINE,38,56, LINE,24,70,
                              LINE,24,86, LINE,38,100, LINE,58,100, LINE,70,94};
// d
static const uint8_t g_d[] = {MOVE,70,22, LINE,70,100, MOVE,70,66, LINE,54,54,
                              LINE,36,54, LINE,22,66, LINE,22,88, LINE,36,100,
                              LINE,54,100, LINE,70,86};
// e
static const uint8_t g_e[] = {MOVE,22,78, LINE,70,78, LINE,68,60, LINE,54,54,
                              LINE,36,56, LINE,22,70, LINE,22,86, LINE,36,100,
                              LINE,58,100, LINE,70,94};
// f
static const uint8_t g_f[] = {MOVE,66,26, LINE,54,20, LINE,40,26, LINE,38,40,
                              LINE,38,100, MOVE,20,54, LINE,62,54};
// g
static const uint8_t g_g[] = {MOVE,70,54, LINE,70,112, LINE,58,126, LINE,36,126,
                              LINE,24,118, MOVE,70,68, LINE,54,54, LINE,36,54,
                              LINE,22,66, LINE,22,86, LINE,36,98, LINE,54,98,
                              LINE,70,84};
// h
static const uint8_t g_h[] = {MOVE,20,22, LINE,20,100, MOVE,20,66, LINE,38,54,
                              LINE,58,54, LINE,70,66, LINE,70,100};
// i
static const uint8_t g_i[] = {MOVE,46,54, LINE,46,100, MOVE,46,38, LINE,46,34};
// j
static const uint8_t g_j[] = {MOVE,54,54, LINE,54,112, LINE,44,126, LINE,28,124,
                              MOVE,54,38, LINE,54,34};
// k
static const uint8_t g_k[] = {MOVE,22,22, LINE,22,100, MOVE,68,54, LINE,22,84,
                              MOVE,40,72, LINE,70,100};
// l
static const uint8_t g_l[] = {MOVE,46,22, LINE,46,100};
// m
static const uint8_t g_m[] = {MOVE,14,54, LINE,14,100, MOVE,14,64, LINE,26,54,
                              LINE,40,56, LINE,48,68, LINE,48,100, MOVE,48,66,
                              LINE,60,54, LINE,74,56, LINE,82,68, LINE,82,100};
// n
static const uint8_t g_n[] = {MOVE,20,54, LINE,20,100, MOVE,20,64, LINE,36,54,
                              LINE,58,54, LINE,70,66, LINE,70,100};
// o
static const uint8_t g_o[] = {MOVE,46,54, LINE,30,58, LINE,22,72, LINE,24,88,
                              LINE,38,100, LINE,56,100, LINE,70,88, LINE,72,72,
                              LINE,62,58, LINE,46,54};
// p
static const uint8_t g_p[] = {MOVE,20,54, LINE,20,128, MOVE,20,66, LINE,36,54,
                              LINE,54,54, LINE,70,66, LINE,70,88, LINE,54,100,
                              LINE,36,100, LINE,20,86};
// q
static const uint8_t g_q[] = {MOVE,70,54, LINE,70,128, MOVE,70,66, LINE,54,54,
                              LINE,36,54, LINE,22,66, LINE,22,88, LINE,36,100,
                              LINE,54,100, LINE,70,86};
// r
static const uint8_t g_r[] = {MOVE,24,54, LINE,24,100, MOVE,24,66, LINE,40,54,
                              LINE,62,54};
// s
static const uint8_t g_s[] = {MOVE,66,60, LINE,52,54, LINE,34,56, LINE,26,64,
                              LINE,34,74, LINE,54,80, LINE,66,88, LINE,58,100,
                              LINE,38,100, LINE,24,94};
// t
static const uint8_t g_t[] = {MOVE,44,26, LINE,44,88, LINE,54,100, LINE,66,98,
                              MOVE,24,54, LINE,64,54};
// u
static const uint8_t g_u[] = {MOVE,20,54, LINE,20,88, LINE,32,100, LINE,52,100,
                              LINE,68,88, MOVE,68,54, LINE,68,100};
// v
static const uint8_t g_v[] = {MOVE,20,54, LINE,46,100, LINE,72,54};
// w
static const uint8_t g_w[] = {MOVE,12,54, LINE,28,100, LINE,46,66, LINE,64,100,
                              LINE,80,54};
// x
static const uint8_t g_x[] = {MOVE,22,54, LINE,70,100, MOVE,70,54, LINE,22,100};
// y
static const uint8_t g_y[] = {MOVE,20,54, LINE,46,98, MOVE,72,54, LINE,44,110,
                              LINE,34,126};
// z
static const uint8_t g_z[] = {MOVE,24,54, LINE,68,54, LINE,24,100, LINE,68,100};

// digits ------------------------------------------------------------------
static const uint8_t g_0[] = {MOVE,46,25, LINE,26,33, LINE,16,64, LINE,26,95,
                              LINE,46,103, LINE,66,95, LINE,76,64, LINE,66,33,
                              LINE,46,25};
static const uint8_t g_1[] = {MOVE,28,40, LINE,48,28, LINE,48,100, MOVE,28,100,
                              LINE,68,100};
static const uint8_t g_2[] = {MOVE,20,40, LINE,30,28, LINE,56,26, LINE,72,38,
                              LINE,70,54, LINE,20,100, LINE,78,100};
static const uint8_t g_3[] = {MOVE,22,32, LINE,44,26, LINE,64,30, LINE,68,44,
                              LINE,50,58, LINE,68,70, LINE,68,88, LINE,54,100,
                              LINE,32,100, LINE,18,92};
static const uint8_t g_4[] = {MOVE,62,100, LINE,62,28, LINE,18,76, LINE,82,76};
static const uint8_t g_5[] = {MOVE,72,28, LINE,30,28, LINE,26,60, LINE,48,54,
                              LINE,68,62, LINE,72,80, LINE,62,96, LINE,40,100,
                              LINE,20,94};
static const uint8_t g_6[] = {MOVE,66,34, LINE,50,26, LINE,32,32, LINE,20,52,
                              LINE,18,78, LINE,26,96, LINE,44,102, LINE,62,96,
                              LINE,70,80, LINE,64,64, LINE,46,58, LINE,28,64,
                              LINE,20,76};
static const uint8_t g_7[] = {MOVE,18,28, LINE,78,28, LINE,40,100};
static const uint8_t g_8[] = {MOVE,46,54, LINE,26,46, LINE,24,32, LINE,42,25,
                              LINE,62,30, LINE,66,44, LINE,46,56, LINE,26,68,
                              LINE,26,88, LINE,44,102, LINE,66,94, LINE,68,74,
                              LINE,46,54};
static const uint8_t g_9[] = {MOVE,26,94, LINE,42,102, LINE,60,96, LINE,72,76,
                              LINE,74,50, LINE,66,32, LINE,48,26, LINE,30,32,
                              LINE,22,48, LINE,28,64, LINE,46,70, LINE,64,64,
                              LINE,72,52};

// punctuation -------------------------------------------------------------
static const uint8_t g_period[] = {MOVE,46,94, LINE,46,99};
static const uint8_t g_comma[] = {MOVE,48,92, LINE,42,110};
static const uint8_t g_apos[] = {MOVE,46,22, LINE,42,42};
static const uint8_t g_quote[] = {MOVE,38,22, LINE,34,42, MOVE,58,22, LINE,54,42};
static const uint8_t g_colon[] = {MOVE,46,58, LINE,46,63, MOVE,46,92, LINE,46,97};
static const uint8_t g_semi[] = {MOVE,48,56, LINE,48,61, MOVE,50,90, LINE,44,110};
static const uint8_t g_qmark[] = {MOVE,26,38, LINE,36,28, LINE,56,30, LINE,64,44,
                                 LINE,48,64, LINE,46,76, MOVE,46,94, LINE,46,99};
static const uint8_t g_excl[] = {MOVE,46,28, LINE,46,76, MOVE,46,94, LINE,46,99};
static const uint8_t g_dash[] = {MOVE,26,66, LINE,66,66};
static const uint8_t g_hyph[] = {MOVE,28,70, LINE,64,70};
static const uint8_t g_ellip[] = {MOVE,30,94, LINE,30,99, MOVE,46,94, LINE,46,99,
                                 MOVE,62,94, LINE,62,99};
static const uint8_t g_lparen[] = {MOVE,58,22, LINE,42,40, LINE,38,66, LINE,44,90,
                                  LINE,58,106};
static const uint8_t g_rparen[] = {MOVE,34,22, LINE,50,40, LINE,54,66, LINE,48,90,
                                  LINE,34,106};
static const uint8_t g_slash[] = {MOVE,68,22, LINE,28,106};
static const uint8_t g_amp[] = {MOVE,72,100, LINE,28,54, LINE,30,36, LINE,44,28,
                                LINE,58,34, LINE,54,50, LINE,30,66, LINE,24,86,
                                LINE,34,100, LINE,54,98, LINE,74,74};
static const uint8_t g_star[] = {MOVE,46,30, LINE,46,70, MOVE,26,40, LINE,66,60,
                                 MOVE,66,40, LINE,26,60};
static const uint8_t g_plus[] = {MOVE,46,40, LINE,46,84, MOVE,24,62, LINE,68,62};
static const uint8_t g_eq[] = {MOVE,26,54, LINE,66,54, MOVE,26,72, LINE,66,72};
static const uint8_t g_lt[] = {MOVE,62,42, LINE,30,64, LINE,62,86};
static const uint8_t g_gt[] = {MOVE,30,42, LINE,62,64, LINE,30,86};
static const uint8_t g_und[] = {MOVE,14,116, LINE,78,116};
static const uint8_t g_pipe[] = {MOVE,46,20, LINE,46,108};
static const uint8_t g_lbrack[] = {MOVE,60,22, LINE,40,22, LINE,40,106, LINE,60,106};
static const uint8_t g_rbrack[] = {MOVE,32,22, LINE,52,22, LINE,52,106, LINE,32,106};
static const uint8_t g_percent[] = {MOVE,70,26, LINE,24,102, MOVE,30,30, LINE,40,30,
                                    LINE,40,40, LINE,30,40, LINE,30,30, MOVE,58,88,
                                    LINE,68,88, LINE,68,98, LINE,58,98, LINE,58,88};
static const uint8_t g_at[] = {MOVE,72,44, LINE,72,74, LINE,42,104, LINE,20,90,
                               LINE,14,62, LINE,26,38, LINE,54,30, LINE,78,40};

struct Entry {
    int cp;
    const uint8_t* s;
    int n;
    float adv, lsb;
};

// advance widths tuned per letterform so spacing reads optically balanced
static const Entry kTable[] = {
    {'A', g_A, sizeof(g_A), 0.98f, 0.03f},
    {'B', g_B, sizeof(g_B), 0.84f, 0.05f},
    {'C', g_C, sizeof(g_C), 0.94f, 0.03f},
    {'D', g_D, sizeof(g_D), 0.86f, 0.05f},
    {'E', g_E, sizeof(g_E), 0.80f, 0.05f},
    {'F', g_F, sizeof(g_F), 0.76f, 0.05f},
    {'G', g_G, sizeof(g_G), 0.96f, 0.03f},
    {'H', g_H, sizeof(g_H), 0.90f, 0.05f},
    {'I', g_I, sizeof(g_I), 0.44f, 0.03f},
    {'J', g_J, sizeof(g_J), 0.76f, 0.05f},
    {'K', g_K, sizeof(g_K), 0.86f, 0.05f},
    {'L', g_L, sizeof(g_L), 0.76f, 0.05f},
    {'M', g_M, sizeof(g_M), 1.02f, 0.03f},
    {'N', g_N, sizeof(g_N), 0.90f, 0.05f},
    {'O', g_O, sizeof(g_O), 0.96f, 0.03f},
    {'P', g_P, sizeof(g_P), 0.80f, 0.05f},
    {'Q', g_Q, sizeof(g_Q), 0.96f, 0.03f},
    {'R', g_R, sizeof(g_R), 0.86f, 0.05f},
    {'S', g_S, sizeof(g_S), 0.88f, 0.01f},
    {'T', g_T, sizeof(g_T), 0.84f, 0.03f},
    {'U', g_U, sizeof(g_U), 0.88f, 0.05f},
    {'V', g_V, sizeof(g_V), 0.88f, 0.04f},
    {'W', g_W, sizeof(g_W), 1.06f, 0.02f},
    {'X', g_X, sizeof(g_X), 0.88f, 0.03f},
    {'Y', g_Y, sizeof(g_Y), 0.88f, 0.03f},
    {'Z', g_Z, sizeof(g_Z), 0.86f, 0.03f},
    {'a', g_a, sizeof(g_a), 0.73f, 0.03f},
    {'b', g_b, sizeof(g_b), 0.71f, 0.04f},
    {'c', g_c, sizeof(g_c), 0.73f, 0.03f},
    {'d', g_d, sizeof(g_d), 0.73f, 0.04f},
    {'e', g_e, sizeof(g_e), 0.73f, 0.03f},
    {'f', g_f, sizeof(g_f), 0.58f, 0.02f},
    {'g', g_g, sizeof(g_g), 0.73f, 0.04f},
    {'h', g_h, sizeof(g_h), 0.71f, 0.04f},
    {'i', g_i, sizeof(g_i), 0.37f, 0.01f},
    {'j', g_j, sizeof(g_j), 0.43f, 0.00f},
    {'k', g_k, sizeof(g_k), 0.67f, 0.04f},
    {'l', g_l, sizeof(g_l), 0.37f, 0.01f},
    {'m', g_m, sizeof(g_m), 0.93f, 0.03f},
    {'n', g_n, sizeof(g_n), 0.73f, 0.04f},
    {'o', g_o, sizeof(g_o), 0.76f, 0.03f},
    {'p', g_p, sizeof(g_p), 0.71f, 0.04f},
    {'q', g_q, sizeof(g_q), 0.73f, 0.04f},
    {'r', g_r, sizeof(g_r), 0.6f, 0.04f},
    {'s', g_s, sizeof(g_s), 0.69f, 0.01f},
    {'t', g_t, sizeof(g_t), 0.56f, 0.02f},
    {'u', g_u, sizeof(g_u), 0.73f, 0.04f},
    {'v', g_v, sizeof(g_v), 0.73f, 0.02f},
    {'w', g_w, sizeof(g_w), 0.93f, 0.01f},
    {'x', g_x, sizeof(g_x), 0.73f, 0.03f},
    {'y', g_y, sizeof(g_y), 0.73f, 0.02f},
    {'z', g_z, sizeof(g_z), 0.73f, 0.03f},
    {'0', g_0, sizeof(g_0), 0.86f, 0.03f},
    {'1', g_1, sizeof(g_1), 0.82f, 0.02f},
    {'2', g_2, sizeof(g_2), 0.86f, 0.03f},
    {'3', g_3, sizeof(g_3), 0.84f, 0.03f},
    {'4', g_4, sizeof(g_4), 0.88f, 0.02f},
    {'5', g_5, sizeof(g_5), 0.86f, 0.03f},
    {'6', g_6, sizeof(g_6), 0.86f, 0.03f},
    {'7', g_7, sizeof(g_7), 0.84f, 0.03f},
    {'8', g_8, sizeof(g_8), 0.86f, 0.03f},
    {'9', g_9, sizeof(g_9), 0.86f, 0.03f},
    {'.', g_period, sizeof(g_period), 0.40f, 0.02f},
    {',', g_comma, sizeof(g_comma), 0.40f, 0.02f},
    {'\'', g_apos, sizeof(g_apos), 0.36f, 0.02f},
    {'"', g_quote, sizeof(g_quote), 0.58f, 0.02f},
    {':', g_colon, sizeof(g_colon), 0.42f, 0.02f},
    {';', g_semi, sizeof(g_semi), 0.44f, 0.02f},
    {'?', g_qmark, sizeof(g_qmark), 0.80f, 0.03f},
    {'!', g_excl, sizeof(g_excl), 0.42f, 0.02f},
    {'-', g_hyph, sizeof(g_hyph), 0.56f, 0.02f},
    {0x2014, g_dash, sizeof(g_dash), 0.88f, 0.02f},   // em dash
    {0x2026, g_ellip, sizeof(g_ellip), 0.92f, 0.02f}, // ellipsis
    {'(', g_lparen, sizeof(g_lparen), 0.48f, 0.02f},
    {')', g_rparen, sizeof(g_rparen), 0.48f, 0.02f},
    {'/', g_slash, sizeof(g_slash), 0.62f, 0.02f},
    {'&', g_amp, sizeof(g_amp), 0.90f, 0.03f},
    {'*', g_star, sizeof(g_star), 0.62f, 0.02f},
    {'+', g_plus, sizeof(g_plus), 0.72f, 0.02f},
    {'=', g_eq, sizeof(g_eq), 0.72f, 0.02f},
    {'<', g_lt, sizeof(g_lt), 0.68f, 0.02f},
    {'>', g_gt, sizeof(g_gt), 0.68f, 0.02f},
    {'_', g_und, sizeof(g_und), 0.84f, 0.02f},
    {'|', g_pipe, sizeof(g_pipe), 0.44f, 0.02f},
    {'[', g_lbrack, sizeof(g_lbrack), 0.52f, 0.02f},
    {']', g_rbrack, sizeof(g_rbrack), 0.52f, 0.02f},
    {'%', g_percent, sizeof(g_percent), 0.94f, 0.03f},
    {'@', g_at, sizeof(g_at), 0.98f, 0.03f},
};

inline const Entry* findGlyph(int cp) {
    for (const Entry& e : kTable)
        if (e.cp == cp) return &e;
    return nullptr;
}

// ---------------------------------------------------------------- decoding
// utf-8 decode -> code point, advances i
inline int decodeUtf8(const char* s, int& i) {
    unsigned char c = (unsigned char)s[i];
    if (c < 0x80) { i++; return c; }
    int extra = 0, cp = 0;
    if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
    else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
    else { i++; return '?'; }
    i++;
    for (int k = 0; k < extra; ++k) {
        unsigned char cc = (unsigned char)s[i];
        if (!cc) break;
        cp = (cp << 6) | (cc & 0x3F);
        i++;
    }
    return cp;
}

// ---------------------------------------------------------------- drawing
struct TextStyle {
    float size = 40.f;      // em size in px
    float tracking = 0.f;   // extra px between glyphs
    float wordSpacing = 0.f;
    Col color = Col::mk(255, 255, 255);
    float alpha = 1.f;
    float weight = 1.f;     // stroke multiplier
    bool glow = false;
    float glowAmt = 0.0f;
    Col glowColor = Col::mk(255, 255, 255);
};

// measure a utf-8 string
inline float textWidth(const char* s, float size, float tracking = 0.f) {
    float w = 0.f;
    int i = 0;
    while (s[i]) {
        int cp = decodeUtf8(s, i);
        if (cp == ' ') { w += 0.34f * size + tracking; continue; }
        const Entry* e = findGlyph(cp);
        if (!e) { w += 0.5f * size + tracking; continue; }
        w += e->adv * size + tracking;
    }
    return w;
}

inline int textGlyphCount(const char* s) {
    int n = 0, i = 0;
    while (s[i]) { decodeUtf8(s, i); n++; }
    return n;
}

// Draw a stroke list with calligraphic weight.
//  - `t` in [0,1] retracts the whole glyph so text can be "written" on
//  - `o` overruns stroke ends slightly, killing the plotted look at joins
//  - pen width varies with stroke direction (diagonals thin, verticals thick),
//    which is what separates calligraphy from a stick figure
struct PenStyle {
    float t = 1.f;          // reveal amount
    float weight = 0.060f;  // base width as fraction of em
    float contrast = 0.48f; // how much diagonals thin out
    float roundCap = 1.f;
};

inline void strokeGlyph(Surface& sf, const Entry& e, float ox, float baseline, float size,
                        Col color, float alpha, const PenStyle& pen) {
    // decode into a compact point buffer first
    struct Seg { V2 a, b; float w; };
    static const int MAXSEG = 64;
    Seg segs[MAXSEG];
    int ns = 0;
    float perUnit = 0.02f;   // curve tessellation resolution per 100th of em

    V2 cur, start;
    bool have = false;
    int k = 0;
    auto emit = [&](V2 p) {
        if (!have) { cur = p; start = p; have = true; return; }
        if (ns < MAXSEG && len(p - cur) > 0.01f) {
            V2 d = p - cur;
            float l = len(d);
            V2 u = d / l;
            // pen angle: vertical strokes full width, horizontal medium, diagonal thin
            float vert = std::fabs(u.y);
            float diag = std::fabs(u.x * u.y) * 2.f;   // 1 at 45 degrees
            float w = pen.weight * (1.0f - pen.contrast * diag) * (0.80f + 0.42f * vert);
            // tiny overrun so joins close up
            float over = size * 0.004f;
            segs[ns++] = {cur - u * over, p + u * over, w * size};
        }
        cur = p;
    };

    while (k < e.n) {
        uint8_t cmd = e.s[k++];
        if (cmd == MOVE) {
            float x = (float)e.s[k++] * size * 0.01f;
            float y = (float)e.s[k++] * size * 0.01f;
            cur = V2(ox + x, baseline + y);
            start = cur;
            have = true;
        } else if (cmd == LINE) {
            float x = (float)e.s[k++] * size * 0.01f;
            float y = (float)e.s[k++] * size * 0.01f;
            emit(V2(ox + x, baseline + y));
        } else if (cmd == CURVE) {
            // quadratic: current point -> ctrl -> end
            float c1x = (float)e.s[k++] * size * 0.01f, c1y = (float)e.s[k++] * size * 0.01f;
            float p1x = (float)e.s[k++] * size * 0.01f, p1y = (float)e.s[k++] * size * 0.01f;
            V2 p0 = cur;
            V2 c1(ox + c1x, baseline + c1y);
            V2 p1(ox + p1x, baseline + p1y);
            int steps = 7;
            for (int s2 = 1; s2 <= steps; ++s2) {
                float t = (float)s2 / (float)steps;
                float mt = 1.f - t;
                V2 p = p0 * (mt * mt) + c1 * (2.f * mt * t) + p1 * (t * t);
                emit(p);
            }
        } else if (cmd == CLOSE) {
            emit(start);
        }
    }

    // apply reveal by trimming total arc length from the end
    float total = 0.f;
    for (int i = 0; i < ns; ++i) total += len(segs[i].b - segs[i].a);
    float want = total * clampf(pen.t, 0.f, 1.f);
    float acc = 0.f;
    for (int i = 0; i < ns; ++i) {
        float l = len(segs[i].b - segs[i].a);
        if (acc >= want) break;
        float remain = want - acc;
        V2 a2 = segs[i].a, b2 = segs[i].b;
        if (l > remain && l > 1e-5f) {
            b2 = a2 + (b2 - a2) * (remain / l);
            l = remain;
        }
        sf.taper(a2, b2, segs[i].w, segs[i].w * 0.94f, color, alpha);
        acc += l;
    }
    (void)perUnit;
}

// Draw with a per-glyph reveal fraction in [0,1].
// `reveal` lets us animate text appearing letter by letter - essential to this game's feel.
inline void drawTextStyled(Surface& sf, const char* s, float x, float y, float size,
                           Col color, float alpha, float tracking, const PenStyle& pen,
                           float reveal) {
    int i = 0;
    float cx = x;
    int gi = 0;
    int total = 0;
    for (int j = 0; s[j];) { decodeUtf8(s, j); total++; }
    float per = total > 0 ? 1.f / (float)total : 1.f;

    for (; s[i];) {
        int cp = decodeUtf8(s, i);
        if (cp == ' ') { cx += 0.34f * size + tracking; gi++; continue; }
        const Entry* e = findGlyph(cp);
        if (!e) { cx += 0.5f * size + tracking; gi++; continue; }

        // staggered reveal: each glyph starts writing at its own time
        float gStart = (float)gi * per * 0.55f;
        float gT = reveal >= 1.f ? 1.f : clampf((reveal - gStart) / maxf(per * 0.9f, 1e-4f), 0.f, 1.f);
        if (gT > 0.f) {
            PenStyle p2 = pen;
            p2.t = gT;
            float a = alpha * clampf(gT * 2.2f, 0.f, 1.f);
            strokeGlyph(sf, *e, cx + e->lsb * size, y, size, color, a, p2);
        }
        cx += e->adv * size + tracking;
        gi++;
    }
}

inline void drawText(Surface& sf, const char* s, float x, float y, float size,
                     Col color, float alpha = 1.f, float tracking = 0.f, float weight = 1.f) {
    PenStyle pen;
    pen.weight = 0.060f * weight;
    drawTextStyled(sf, s, x, y, size, color, alpha, tracking, pen, 1.f);
}

// centred helper
inline void drawTextC(Surface& sf, const char* s, float cx, float y, float size, Col color,
                      float alpha = 1.f, float tracking = 0.f, float weight = 1.f) {
    float w = textWidth(s, size, tracking);
    drawText(sf, s, cx - w * 0.5f, y, size, color, alpha, tracking, weight);
}

// Draw text with a soft dark halo underneath, which lifts it off the background
// and gives the page a printed, lit quality rather than a raw plotted look.
inline void drawTextGhost(Surface& sf, const char* s, float x, float y, float size, Col color,
                          float alpha, Col halo, float haloAmt, float tracking = 0.f) {
    if (haloAmt > 0.001f) {
        Col h = halo;
        for (int i = 0; i < 3; ++i) {
            float off = 1.6f + (float)i * 1.4f;
            float a = haloAmt * (0.55f - (float)i * 0.15f);
            drawText(sf, s, x - off * 0.35f, y, size, h, a, tracking);
            drawText(sf, s, x + off * 0.35f, y, size, h, a, tracking);
            drawText(sf, s, x, y - off * 0.3f, size, h, a, tracking);
            drawText(sf, s, x, y + off * 0.3f, size, h, a, tracking);
        }
    }
    drawText(sf, s, x, y, size, color, alpha, tracking);
}

inline void drawTextCStyled(Surface& sf, const char* s, float cx, float y, float size, Col color,
                            float alpha, float tracking, const PenStyle& pen, float reveal) {
    float w = textWidth(s, size, tracking);
    drawTextStyled(sf, s, cx - w * 0.5f, y, size, color, alpha, tracking, pen, reveal);
}

} // namespace wr
