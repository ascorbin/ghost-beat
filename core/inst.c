/* Ghost Beat's 64 instruments, for minimal and experimental music; the patterns: new ones, the demos, packed and unpacked */
#include "state.h"

const char *const GN[NG] = {"BODY", "SNAP", "TICK", "GLITCH", "LOW", "TONE", "DRIFT", "FIELD"};
const uint8_t GATES[8] = {1, 2, 4, 8, 12, 16, 32, 64};
const uint8_t SCALE_N[8] = {12, 7, 7, 5, 7, 6, 8, 4};
const uint8_t SCALES[8][12] = {{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 3, 5, 7, 9, 10}, {0, 3, 5, 7, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 6, 8, 10}, {0, 1, 3, 4, 6, 7, 9, 10}, {0, 1, 5, 7}};

/*  name      osc       filter poly shot note  a      b      c      noise  fenv   res    gain    tune color shape dirt   envelope          lfo               echo space pan level */
#define T_ {0, 1}
const Inst INST[NL] = {
/* BODY: what is struck low */
    {"KICK",   O_KICK,  F_LP,  1, 1, 36, 0.022f,5.0f,  0.60f, 0.00f, 0.0f,  0.00f, 1.0f, {50, 72, 46, 12}, {0, 52, 0, 30}, T_, {0, 0, 50, 86}},
    {"SUB",    O_KICK,  F_LP,  1, 1, 33, 0.026f,3.4f,  0.30f, 0.00f, 0.0f,  0.00f, 1.0f, {50, 66, 40, 6},  {0, 68, 0, 40}, T_, {0, 0, 50, 84}},
    {"THUD",   O_KICK,  F_LP,  1, 1, 38, 0.012f,3.4f,  0.35f, 0.10f, 0.0f,  0.00f, 1.0f, {50, 60, 44, 20}, {0, 36, 0, 24}, T_, {0, 10, 50, 82}},
    {"KNOCK",  O_KICK,  F_LP,  1, 1, 50, 0.006f,2.8f,  0.70f, 0.00f, 0.0f,  0.00f, 1.0f, {50, 74, 52, 10}, {0, 26, 0, 20}, T_, {8, 14, 50, 78}},
    {"TOM",    O_TOM,   F_LP,  1, 1, 45, 1.50f, 0.5f,  0.05f, 0.00f, 0.0f,  0.00f, 1.0f, {50, 62, 24, 8},  {0, 46, 0, 30}, T_, {12, 22, 42, 76}},
    {"HEART",  O_KICK,  F_LP,  1, 1, 31, 0.040f,1.9f,  0.10f, 0.05f, 0.0f,  0.00f, 1.0f, {50, 54, 50, 24}, {8, 44, 0, 34}, T_, {0, 18, 50, 84}},
    {"DROP",   O_KICK,  F_LP,  1, 1, 40, 0.110f,5.5f,  0.00f, 0.00f, 0.0f,  0.00f, 1.0f, {50, 70, 50, 0},  {0, 58, 0, 40}, T_, {22, 26, 50, 70}},
    {"STONE",  O_MODAL, F_LP,  1, 1, 43, 3.0f,  2.6f,  0.0f,  0.10f, 0.0f,  0.00f, 1.0f, {50, 60, 50, 16}, {0, 40, 0, 30}, T_, {0, 24, 58, 76}},
/* SNAP: what cracks */
    {"RIM",    O_TOM,   F_BP,  1, 1, 76, 1.78f, 0.2f,  0.25f, 0.00f, 0.0f,  0.10f, 1.0f, {50, 74, 40, 18}, {0, 16, 0, 16}, T_, {10, 16, 56, 74}},
    {"CLAP",   O_NOISE, F_BP,  1, 1, 60, 0.0f,  1.0f,  0.0f,  1.00f, 0.0f,  0.42f, 1.0f, {50, 60, 0, 16},  {0, 42, 0, 30}, T_, {8, 26, 46, 74}},
    {"SNARE",  O_TOM,   F_LP,  1, 1, 55, 1.62f, 0.5f,  0.80f, 0.00f, 0.0f,  0.00f, 1.0f, {50, 84, 56, 14}, {0, 40, 0, 28}, T_, {6, 18, 50, 76}},
    {"STICK",  O_MODAL, F_HP,  1, 1, 84, 1.0f,  3.2f,  0.0f,  0.20f, 0.0f,  0.00f, 1.0f, {50, 46, 46, 8},  {0, 20, 0, 18}, T_, {14, 20, 38, 72}},
    {"SNIP",   O_NOISE, F_BP,  1, 1, 72, 0.3f,  0.0f,  0.0f,  1.00f, 2.6f,  0.60f, 1.0f, {50, 62, 10, 10}, {0, 18, 0, 16}, T_, {16, 12, 62, 72}},
    {"BRUSH",  O_NOISE, F_BP,  1, 1, 60, 0.0f,  2.0f,  0.0f,  1.00f, 0.0f,  0.15f, 1.0f, {50, 70, 0, 0},   {26, 46, 0, 34}, T_, {0, 24, 44, 68}},
    {"SLAP",   O_STRING,F_BP,  1, 1, 57, 0.0f,  0.0f,  0.0f,  0.35f, 1.4f,  0.20f, 1.0f, {50, 62, 78, 36}, {0, 26, 0, 20}, T_, {12, 22, 54, 74}},
    {"TEAR",   O_NOISE, F_BP,  1, 1, 60, 0.0f,  3.0f,  0.0f,  1.00f, -2.4f, 0.50f, 1.0f, {50, 82, 0, 62},  {0, 48, 0, 26}, T_, {24, 20, 60, 66}},
/* TICK: what keeps the time */
    {"HAT",    O_NOISE, F_HP,  1, 1, 60, 0.55f, 0.0f,  0.0f,  1.00f, 0.0f,  0.10f, 1.0f, {50, 88, 20, 0},  {0, 22, 0, 16}, T_, {0, 4, 58, 68}},
    {"OPEN",   O_NOISE, F_HP,  1, 1, 60, 0.55f, 0.0f,  0.0f,  1.00f, 0.0f,  0.10f, 1.0f, {50, 86, 20, 0},  {0, 50, 0, 28}, T_, {0, 10, 58, 64}},
    {"SHAKE",  O_NOISE, F_BP,  1, 1, 60, 0.0f,  2.0f,  0.0f,  1.00f, 0.0f,  0.35f, 1.0f, {50, 86, 0, 0},   {18, 26, 0, 20}, T_, {0, 8, 34, 66}},
    {"TICK",   O_KICK,  F_HP,  1, 1, 96, 0.002f,1.5f,  0.80f, 0.00f, 0.0f,  0.00f, 1.0f, {50, 60, 50, 0},  {0, 8, 0, 10},  T_, {18, 10, 66, 70}},
    {"PIN",    O_FM,    F_HP,  1, 1, 98, 1.41f, 1.6f,  0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 50, 40, 0},  {0, 14, 0, 14}, T_, {26, 22, 30, 64}},
    {"RIDE",   O_NOISE, F_BP,  1, 1, 60, 0.95f, 0.0f,  0.0f,  1.00f, 0.0f,  0.20f, 1.0f, {50, 84, 40, 0},  {0, 66, 0, 40}, T_, {0, 14, 42, 62}},
    {"WIRE",   O_STRING,F_HP,  1, 1, 91, 0.0f,  0.0f,  0.0f,  0.10f, 0.0f,  0.00f, 1.0f, {50, 72, 30, 0},  {0, 34, 0, 24}, T_, {20, 26, 70, 66}},
    {"DUST",   O_DUST,  F_HP,  1, 1, 60, 1.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.10f, 1.0f, {50, 62, 62, 0},  {0, 44, 0, 24}, T_, {10, 18, 40, 72}},
/* GLITCH: what went wrong */
    {"CLICK",  O_BIT,   F_OFF, 1, 1, 84, 3.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 90, 20, 0},  {0, 6, 0, 8},   T_, {16, 10, 36, 72}},
    {"DATA",   O_BIT,   F_LP,  1, 0, 72, 0.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.10f, 1.0f, {50, 82, 50, 0},  {0, 60, 80, 14}, T_, {12, 12, 64, 62}},
    {"BYTE",   O_BIT,   F_LP,  1, 0, 48, 1.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.10f, 1.0f, {50, 76, 40, 0},  {0, 60, 70, 16}, T_, {10, 14, 40, 64}},
    {"MODEM",  O_BIT,   F_BP,  1, 0, 81, 2.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.10f, 1.0f, {50, 74, 50, 0},  {0, 60, 80, 12}, T_, {18, 16, 70, 60}},
    {"SKIP",   O_BIT,   F_BP,  1, 0, 60, 3.0f,  1.0f,  0.0f,  0.00f, 0.0f,  0.30f, 1.0f, {50, 70, 60, 20}, {0, 50, 60, 10}, T_, {14, 12, 30, 68}},
    {"ZAP",    O_KICK,  F_HP,  1, 1, 60, 0.030f,26.0f, 0.00f, 0.00f, 0.0f,  0.00f, 1.0f, {50, 40, 50, 30}, {0, 30, 0, 18}, T_, {26, 20, 60, 62}},
    {"FOLD",   O_FM,    F_LP,  1, 1, 45, 3.73f, 9.0f,  0.9f,  0.00f, 2.0f,  0.10f, 1.0f, {50, 66, 60, 44}, {0, 32, 0, 18}, T_, {16, 14, 42, 62}},
    {"ERROR",  O_RADIO, F_BP,  1, 0, 57, 1.0f,  0.0f,  0.0f,  0.10f, 0.0f,  0.40f, 1.0f, {50, 72, 80, 70}, {0, 56, 60, 10}, T_, {10, 10, 50, 60}},
/* LOW: basses */
    {"SINE",   O_FM,    F_LP,  1, 0, 33, 1.0f,  0.60f, 0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 62, 20, 10}, {4, 60, 82, 26}, T_, {0, 0, 50, 82}},
    {"RUBBER", O_FM,    F_LP,  1, 0, 33, 1.0f,  2.6f,  0.2f,  0.00f, 1.2f,  0.20f, 1.0f, {50, 52, 46, 16}, {0, 46, 30, 22}, T_, {0, 4, 50, 80}},
    {"DUBBER", O_PULSE, F_LP4, 1, 0, 33, 1.0f,  0.42f, 0.0f,  0.00f, 1.4f,  0.25f, 1.0f, {50, 34, 50, 14}, {2, 52, 50, 24}, T_, {0, 6, 50, 80}},
    {"REESE",  O_SAW,   F_LP4, 1, 0, 33, 3.0f,  0.40f, 0.0f,  0.00f, 0.4f,  0.20f, 1.0f, {50, 44, 50, 20}, {8, 60, 90, 30}, T_, {0, 8, 50, 76}},
    {"ACID",   O_SAW,   F_LP4, 1, 0, 33, 1.0f,  0.0f,  0.0f,  0.00f, 3.2f,  0.84f, 1.0f, {50, 34, 0, 34},  {0, 42, 30, 18}, T_, {14, 8, 50, 74}},
    {"TUBE",   O_MODAL, F_LP,  1, 1, 33, 2.0f,  1.4f,  0.0f,  0.06f, 0.0f,  0.00f, 1.0f, {50, 60, 50, 12}, {0, 56, 0, 30}, T_, {6, 16, 50, 78}},
    {"CORD",   O_STRING,F_LP,  1, 1, 33, 0.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 54, 34, 18}, {0, 64, 0, 30}, T_, {0, 8, 50, 82}},
    {"HUM",    O_SAW,   F_LP4, 1, 0, 31, 2.0f,  0.06f, 0.0f,  0.02f, 0.0f,  0.30f, 1.0f, {50, 40, 40, 30}, {40, 70, 95, 50}, {14, 1}, {0, 14, 50, 74}},
/* TONE: what is struck and rings */
    {"DUB",    O_CHORD, F_LP4, 2, 0, 57, 1.0f,  0.0f,  0.0f,  0.01f, 2.4f,  0.30f, 1.0f, {50, 44, 22, 12}, {0, 44, 12, 40}, T_, {46, 34, 50, 72}},
    {"GLASS",  O_MODAL, F_OFF, 4, 1, 81, 0.0f,  1.0f,  0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 60, 50, 0},  {0, 66, 0, 50}, T_, {30, 40, 60, 66}},
    {"WOOD",   O_MODAL, F_LP,  4, 1, 69, 1.0f,  2.8f,  0.0f,  0.04f, 0.0f,  0.00f, 1.0f, {50, 76, 50, 6},  {0, 34, 0, 26}, T_, {22, 24, 40, 74}},
    {"BELL",   O_FM,    F_LP,  4, 1, 69, 3.51f, 2.8f,  0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 88, 44, 0},  {0, 70, 0, 50}, T_, {28, 42, 44, 62}},
    {"PLUCK",  O_STRING,F_LP,  4, 1, 57, 0.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 76, 24, 0},  {0, 66, 0, 40}, T_, {26, 28, 56, 76}},
    {"ORGAN",  O_CHORD, F_LP,  2, 0, 57, 0.0f,  1.0f,  0.0f,  0.00f, 1.0f,  0.05f, 1.0f, {50, 62, 44, 14}, {0, 36, 20, 24}, T_, {26, 22, 50, 70}},
    {"METAL",  O_MODAL, F_HP,  4, 1, 62, 4.0f,  0.7f,  0.0f,  0.05f, 0.0f,  0.00f, 1.0f, {50, 34, 62, 24}, {0, 62, 0, 46}, T_, {24, 38, 62, 64}},
    {"SONAR",  O_FM,    F_LP,  2, 1, 76, 1.0f,  0.2f,  0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 80, 10, 0},  {6, 72, 0, 54}, {5, 0}, {56, 56, 50, 62}},
/* DRIFT: what stays and wanders */
    {"HAZE",   O_SAW,   F_LP4, 4, 0, 57, 4.0f,  0.18f, 0.0f,  0.03f, 0.0f,  0.10f, 1.0f, {50, 48, 50, 0},  {66, 76, 86, 66}, {18, 1}, {24, 52, 50, 66}},
    {"CHOIR",  O_VOWEL, F_OFF, 4, 0, 57, 0.1f,  0.12f, 0.0f,  0.03f, 0.0f,  0.00f, 1.0f, {50, 40, 30, 0},  {60, 74, 88, 62}, {20, 2}, {18, 54, 50, 66}},
    {"SWARM",  O_GRAIN, F_LP,  4, 0, 69, 26.0f, 1.0f,  0.0f,  0.00f, 0.0f,  0.05f, 1.0f, {50, 82, 56, 0},  {54, 72, 86, 62}, T_, {30, 48, 50, 66}},
    {"TAPE",   O_PULSE, F_LP,  4, 0, 57, 2.0f,  0.5f,  0.0f,  0.05f, 0.0f,  0.10f, 1.0f, {50, 56, 44, 26}, {40, 70, 84, 54}, {8, 0}, {22, 36, 50, 66}},
    {"BREATH", O_NOISE, F_BP,  4, 0, 69, 0.0f,  9.0f,  0.0f,  1.00f, 0.0f,  0.93f, 1.0f, {50, 50, 0, 0},   {58, 72, 88, 60}, {14, 3}, {20, 56, 50, 66}},
    {"BOWED",  O_STRING,F_LP,  4, 0, 45, 1.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.05f, 1.0f, {50, 66, 20, 0},  {56, 72, 90, 56}, T_, {14, 46, 50, 68}},
    {"SHEEN",  O_FM,    F_LP,  4, 0, 81, 2.005f,1.1f,  0.0f,  0.01f, 0.0f,  0.00f, 1.0f, {50, 84, 40, 0},  {62, 74, 80, 68}, {40, 2}, {34, 62, 50, 58}},
    {"VOID",   O_RADIO, F_LP4, 2, 0, 45, 0.0f,  0.0f,  0.0f,  0.10f, 0.0f,  0.40f, 1.0f, {50, 48, 40, 20}, {70, 80, 92, 72}, {30, 1}, {20, 60, 50, 70}},
/* FIELD: what the air is full of */
    {"RAIN",   O_DUST,  F_BP,  1, 0, 60, 6.0f,  1.0f,  0.0f,  0.03f, 0.0f,  0.55f, 1.0f, {50, 74, 60, 0},  {50, 70, 90, 54}, T_, {8, 40, 50, 64}},
    {"WIND",   O_NOISE, F_BP,  1, 0, 60, 0.0f,  0.0f,  0.0f,  1.00f, 0.0f,  0.80f, 1.0f, {50, 52, 0, 0},   {70, 80, 90, 70}, {44, 1}, {0, 44, 50, 60}},
    {"STATIC", O_NOISE, F_HP,  1, 0, 60, 0.0f,  4.0f,  0.0f,  1.00f, 0.0f,  0.00f, 1.0f, {50, 60, 0, 74},  {0, 60, 80, 14}, T_, {0, 12, 66, 56}},
    {"RADIO",  O_RADIO, F_BP,  1, 0, 69, 0.4f,  0.0f,  0.0f,  0.22f, 0.0f,  0.30f, 1.0f, {50, 72, 50, 20}, {20, 60, 90, 24}, {26, 0}, {16, 24, 34, 60}},
    {"VINYL",  O_DUST,  F_LP,  1, 0, 60, 0.35f, 0.0f,  0.0f,  0.05f, 0.0f,  0.10f, 1.0f, {50, 80, 48, 20}, {10, 60, 100, 40}, T_, {0, 6, 50, 66}},
    {"MORSE",  O_BIT,   F_LP,  1, 0, 81, 4.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 82, 40, 0},  {0, 60, 100, 12}, T_, {30, 28, 68, 56}},
    {"WHALE",  O_GHOST, F_LP,  2, 0, 57, 1.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 60, 70, 10}, {56, 72, 80, 66}, T_, {40, 58, 50, 66}},
    {"GHOST",  O_GHOST, F_LP,  2, 0, 69, 0.0f,  0.0f,  0.0f,  0.00f, 0.0f,  0.00f, 1.0f, {50, 74, 46, 0},  {50, 70, 84, 62}, T_, {34, 60, 50, 66}},
};

/* ---- Perlin's noise in two dimensions, two octaves ---- */
static f32 grad(int32_t x, int32_t y, f32 dx, f32 dy)
{
    static const f32 GX[8] = {1, 0.70711f, 0, -0.70711f, -1, -0.70711f, 0, 0.70711f};
    uint32_t h = hash32((uint32_t)x * 374761393u + (uint32_t)y * 668265263u + 1013u) >> 5 & 7u;
    return GX[h] * dx + GX[(h + 6u) & 7u] * dy;
}
static f32 perlin(int32_t xi, f32 x, f32 yy)
{
    int32_t yi = ifloor(yy);
    f32 y = yy - (f32)yi, u = x * x * x * (x * (x * 6 - 15) + 10), v = y * y * y * (y * (y * 6 - 15) + 10);
    return mixf(mixf(grad(xi, yi, x, y), grad(xi + 1, yi, x - 1, y), u), mixf(grad(xi, yi + 1, x, y - 1), grad(xi + 1, yi + 1, x - 1, y - 1), u), v);
}
f32 field(int32_t xi, f32 xf, f32 y)
{
    int32_t h = xf >= 0.5f;
    return clampf(2.0f * perlin(xi, xf, y) + 0.75f * perlin(xi * 2 + h, xf * 2 - (f32)h, y * 2 + 19.3f), -1, 1);
}
f32 field_y(int g, int layer, f32 spread) { return 0.37f + (f32)(g * 40) + (f32)layer * spread * 1.4f; }

int snap(int n)
{
    int d, i, s = P->g.scale & 7, r = P->g.root % 12;
    for (d = 0; d < 7; d++)
        for (i = 0; i < SCALE_N[s]; i++) {
            if (imod(n - d - r, 12) == SCALES[s][i]) return n - d;
            if (imod(n + d - r, 12) == SCALES[s][i]) return n + d;
        }
    return n;
}

void lane_new(Lane *l, int i)
{
    const Inst *q = &INST[i];
    int k;
    for (k = 0; k < 4; k++) { l->p[k] = q->p[k]; l->env[k] = q->env[k]; l->fx[k] = q->fx[k]; l->gh[k] = k ? 0 : 100; }
    l->lfo[0] = q->lfo[0]; l->lfo[1] = q->lfo[1];
    l->fx[3] = LEVEL_NEW;                          /* the mix is even from the start: how loud each one is lies in gains.h */
    l->div = 4; l->len = 16; l->mute = 0;
}

/* a demo's line, a letter a step: X x o - from loud to soft, capitals (and X) for certain, small ones at 90 %, digits 1 to 9 at 10 to 90 % */
static void row(Pt *p, int i, int div, int len, const char *s)
{
    int k;
    p->l[i].div = (uint8_t)div; p->l[i].len = (uint8_t)len;
    for (k = 0; k < len && s[k]; k++) {
        St *q = &p->s[i][k];
        char c = s[k];
        q->vel = (uint8_t)(c == 'X' ? 118 : c == 'x' ? 100 : c == 'O' || c == 'o' ? 76 : c == '-' ? 48 : c >= '1' && c <= '9' ? 84 : 0);
        q->prob = (uint8_t)(c == 'X' || c == 'O' ? 20 : c >= '1' && c <= '9' ? (c - '0') * 2 : PROB_NEW);
        q->note = INST[i].note; q->rep = 1; q->gate = 2; q->ndg = 8;
    }
}
static void notes(Pt *p, int i, int gate, const int8_t *n)        /* pitches for the steps that are there, from the instrument's own */
{
    int k, j = 0;
    for (k = 0; k < MS; k++) if (p->s[i][k].vel) { p->s[i][k].note = (uint8_t)(p->s[i][k].note + n[j++]); p->s[i][k].gate = (uint8_t)gate; }
}
#define I(g, n) ((g) * 8 + (n))
void pat_new(Pt *p, int demo)
{
    uint8_t *z = (uint8_t *)p;
    int i, k;
    for (i = 0; i < (int)sizeof *p; i++) z[i] = 0;
    for (i = 0; i < NL; i++) { lane_new(&p->l[i], i); for (k = 0; k < MS; k++) { St *q = &p->s[i][k]; q->note = INST[i].note; q->prob = PROB_NEW; q->rep = 1; q->gate = 2; q->ndg = 8; } }
    p->g.tempo = 122; p->g.swing = 0; p->g.filter = 50; p->g.pump = 30; p->g.etime = 6; p->g.efb = 46; p->g.size = 46; p->g.tune = 50; p->g.root = 9; p->g.scale = 1;
    for (i = 0; i < NG; i++) { static const uint8_t R[NG] = {44, 48, 52, 60, 40, 44, 28, 24}; p->g.nr[i] = R[i]; p->g.ns[i] = 40; }
    if (!demo) return;
    p->g.used = 3;
    if (demo == 1) {                     /* 124: straight and dry, its dust left to chance */
        static const int8_t B[] = {0, 0, 12, 0, 3}, D[] = {0, 0}, W_[] = {0, 3, -2, 7, 0};
        p->g.tempo = 124; p->g.swing = 18; p->g.pump = 40;
        row(p, I(0, 0), 4, 16, "X...X...X...X..."); row(p, I(1, 0), 4, 16, "...o..x....5..x."); row(p, I(1, 1), 4, 16, "....X.......X...");
        row(p, I(2, 0), 4, 16, "-.x.-.x.-.x.-.xo"); row(p, I(2, 3), 4, 11, "x..3.o..4.."); row(p, I(2, 7), 4, 16, "......6........4");
        row(p, I(4, 0), 4, 16, "..x..x..5.x...4."); notes(p, I(4, 0), 2, B); row(p, I(5, 0), 4, 16, "...x......x....."); notes(p, I(5, 0), 2, D);
        row(p, I(5, 2), 6, 24, "..x....4..x....3....x..."); notes(p, I(5, 2), 1, W_); row(p, I(3, 0), 4, 13, "..x....4...x.");
        p->s[I(2, 0)][15].rep = 3; p->l[I(2, 3)].gh[1] = 20; p->l[I(5, 0)].fx[0] = 56;
    } else if (demo == 2) {              /* 116: triplets, dub */
        static const int8_t B[] = {0, 0, -2, 0, 3}, D[] = {0, 0, -2}, S[] = {0, 7, 3};
        p->g.tempo = 116; p->g.etime = 5; p->g.efb = 62; p->g.size = 64; p->g.pump = 34; p->g.root = 2;
        row(p, I(0, 1), 3, 12, "X..X..X..X.o"); row(p, I(0, 3), 3, 12, "..x..5..x..x"); row(p, I(1, 0), 3, 12, "...X.....X.."); row(p, I(1, 5), 6, 24, "..o..-..o..-..o..-..o..-");
        row(p, I(2, 0), 3, 12, "-.x-.x-.x-ox"); row(p, I(2, 6), 6, 24, ".....x.......4......x...");
        row(p, I(4, 1), 3, 12, "x.x..x.4.x.."); notes(p, I(4, 1), 2, B); row(p, I(5, 0), 3, 24, "..x...........x....x...."); notes(p, I(5, 0), 2, D);
        row(p, I(5, 7), 3, 21, "....x........7......x"); notes(p, I(5, 7), 2, S); row(p, I(7, 4), 1, 4, "x...");
        p->s[I(7, 4)][0].gate = 5; p->s[I(7, 4)][0].prob = 20; p->s[I(2, 0)][11].rep = 2;
        for (k = 0; k < NL; k++) if (k != I(0, 1)) for (i = 0; i < MS; i++) p->s[k][i].note = (uint8_t)(p->s[k][i].note + (INST[k].shot && k < 32 ? 0 : 5));
    } else if (demo == 3) {              /* 98: fives */
        static const int8_t B[] = {0, 7, 0, 1, 5, 0}, G_[] = {0, 5, 8, 12, 7}, C[] = {0, 1};
        p->g.tempo = 98; p->g.scale = 4; p->g.etime = 4; p->g.efb = 54; p->g.size = 70; p->g.pump = 20;
        row(p, I(0, 2), 5, 20, "X....X..o.X....X...5"); row(p, I(0, 7), 5, 20, "..x......x..4....x.."); row(p, I(1, 6), 5, 20, ".....X.........X...."); row(p, I(1, 3), 5, 20, "x-o-xx-o-xx-o-xx-o-x");
        row(p, I(2, 4), 5, 15, "..x.5..x..4...x"); row(p, I(3, 1), 5, 25, ".....x..........4.......x"); row(p, I(3, 4), 5, 20, ".......x.......5....");
        row(p, I(4, 6), 5, 20, "x..o..x...x..4.x...."); notes(p, I(4, 6), 2, B); row(p, I(5, 1), 5, 17, "...x..x...5..x..x"); notes(p, I(5, 1), 2, G_);
        row(p, I(6, 2), 1, 8, "x...x..."); notes(p, I(6, 2), 5, C); p->l[I(1, 3)].gh[3] = 24;
    } else {                             /* 132: lanes of 7, 11, 13 and 5 against each other, and a ghost */
        static const int8_t G_[] = {0, 3, -4}, L[] = {0, 0, 10}, M[] = {0, 5, 3};
        p->g.tempo = 132; p->g.scale = 6; p->g.etime = 7; p->g.efb = 58; p->g.size = 82; p->g.pump = 26;
        row(p, I(0, 0), 4, 16, "X.....X...X....."); row(p, I(0, 5), 4, 7, "x..o..."); row(p, I(2, 3), 4, 5, "x.o.."); row(p, I(2, 4), 6, 11, "x...o..x..."); row(p, I(1, 4), 5, 13, "....x.......5"); row(p, I(3, 5), 4, 29, "............x...............");
        row(p, I(3, 3), 4, 23, "......x............4.."); row(p, I(4, 4), 4, 9, "x..o..4.."); notes(p, I(4, 4), 2, L); row(p, I(5, 6), 3, 13, "x......4...x."); notes(p, I(5, 6), 2, M);
        row(p, I(7, 7), 1, 12, "x...x...x..."); notes(p, I(7, 7), 5, G_); p->l[I(2, 3)].gh[1] = 30; p->l[I(4, 4)].gh[2] = 24; p->s[I(3, 5)][12].rep = 5;
    }
}

/* ---- packed, as it is kept: the lanes that differ from new ones, then the steps that are there, 5 bytes each ---- */
#define HEAD (4u + GSZ + 8u + 2u)
static uint32_t lane_differs(const Lane *l, int i)
{
    Lane n;
    int k;
    lane_new(&n, i);
    for (k = 0; k < LSZ; k++) if (((const uint8_t *)l)[k] != ((const uint8_t *)&n)[k]) return 1;
    return 0;
}
uint32_t pat_size(const Pt *p)
{
    uint32_t n = HEAD;
    int i, k;
    for (i = 0; i < NL; i++) { n += lane_differs(&p->l[i], i) * LSZ; for (k = 0; k < MS; k++) n += p->s[i][k].vel ? 5u : 0u; }
    return n;
}
uint32_t pat_pack(uint8_t *d, const Pt *p)
{
    uint32_t n = HEAD, ns = 0;
    int i, k;
    if (pat_size(p) > GB_PAT_MAX) return 0;
    d[0] = 'G'; d[1] = 'B'; d[2] = '0'; d[3] = '1';
    for (k = 0; k < GSZ; k++) d[4 + k] = ((const uint8_t *)&p->g)[k];
    for (k = 0; k < 8; k++) d[4 + GSZ + k] = 0;
    for (i = 0; i < NL; i++) if (lane_differs(&p->l[i], i)) { d[4 + GSZ + (i >> 3)] |= (uint8_t)(1u << (i & 7)); for (k = 0; k < LSZ; k++) d[n++] = ((const uint8_t *)&p->l[i])[k]; }
    for (i = 0; i < NL; i++) for (k = 0; k < MS; k++) {
        const St *q = &p->s[i][k];
        uint32_t w;
        if (!q->vel) continue;
        w = (uint32_t)i | (uint32_t)k << 6 | (uint32_t)q->note << 11 | (uint32_t)q->vel << 18 | (uint32_t)q->prob << 25;
        d[n++] = (uint8_t)w; d[n++] = (uint8_t)(w >> 8); d[n++] = (uint8_t)(w >> 16); d[n++] = (uint8_t)(w >> 24);
        d[n++] = (uint8_t)((q->rep - 1) | (q->gate & 3) << 3 | (q->ndg & 7) << 5);
        /* (bits 30 and 31 of w, and the length's third and the place's fourth) */
        d[n - 2] = (uint8_t)(d[n - 2] | (q->gate >> 2 & 1) << 6 | (q->ndg >> 3 & 1) << 7);
        ns++;
    }
    d[HEAD - 2] = (uint8_t)ns; d[HEAD - 1] = (uint8_t)(ns >> 8);
    return n;
}
int pat_unpack(Pt *p, const uint8_t *d, uint32_t n)
{
    uint32_t a = HEAD, ns;
    int i, k;
    Glob *g = &p->g;
    if (n < HEAD || n > GB_PAT_MAX || d[0] != 'G' || d[1] != 'B' || d[2] != '0' || d[3] != '1') return 0;
    ns = (uint32_t)d[HEAD - 2] | (uint32_t)d[HEAD - 1] << 8;
    for (i = k = 0; i < NL; i++) k += d[4 + GSZ + (i >> 3)] >> (i & 7) & 1;
    if (HEAD + (uint32_t)k * LSZ + ns * 5u != n) return 0;
    pat_new(p, 0);
    for (k = 0; k < GSZ; k++) ((uint8_t *)g)[k] = d[4 + k];
    for (i = 0; i < NL; i++) if (d[4 + GSZ + (i >> 3)] >> (i & 7) & 1) {
        Lane *l = &p->l[i];
        uint8_t *z = (uint8_t *)l;
        for (k = 0; k < LSZ; k++) z[k] = d[a++];
        for (k = 0; k < L_DIV; k++) z[k] = (uint8_t)imin(z[k], 100);      /* (whatever was in there, nothing past its range) */
        l->lfo[1] = (uint8_t)imin(l->lfo[1], 5);
        l->div = (uint8_t)iclamp(l->div, 1, 8); l->len = (uint8_t)iclamp(l->len, 1, MS); l->mute = l->mute != 0;
        for (k = 0; k < 4; k++) l->gh[k] = (uint8_t)imin(l->gh[k], 100);
    }
    for (; ns; ns--, a += 5) {
        uint32_t w = (uint32_t)d[a] | (uint32_t)d[a + 1] << 8 | (uint32_t)d[a + 2] << 16 | (uint32_t)d[a + 3] << 24, v = d[a + 4];
        St *q = &p->s[w & 63u][w >> 6 & 31u];
        q->note = (uint8_t)(w >> 11 & 127u); q->vel = (uint8_t)imax(1, (int)(w >> 18 & 127u)); q->prob = (uint8_t)imin((int)(w >> 25 & 31u), 20);
        q->rep = (uint8_t)((v & 7u) + 1u); q->gate = (uint8_t)((v >> 3 & 3u) | (w >> 30 & 1u) << 2); q->ndg = (uint8_t)imax(1, (int)((v >> 5 & 7u) | (w >> 31) << 3));
    }
    g->tempo = (uint8_t)iclamp(g->tempo, 40, 220); g->swing = (uint8_t)imin(g->swing, 100); g->filter = (uint8_t)imin(g->filter, 100); g->pump = (uint8_t)imin(g->pump, 100);
    g->etime = (uint8_t)imin(g->etime, 9); g->efb = (uint8_t)imin(g->efb, 100); g->size = (uint8_t)imin(g->size, 100); g->tune = (uint8_t)imin(g->tune, 100); g->root = (uint8_t)imin(g->root, 11); g->scale &= 7; g->used &= 3;
    for (i = 0; i < NG; i++) { g->nr[i] = (uint8_t)imin(g->nr[i], 100); g->ns[i] = (uint8_t)imin(g->ns[i], 100); }
    return 1;
}
