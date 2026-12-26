/* Ghost Beat's sound: a sequencer whose 64 lanes each have their own grid, sixteen voices made on the spot, no samples; echo,
 * space, filter, pump, limiter. A block is up to eight steps of 32 frames; two cores share the voices (as in OM-2, whose saws,
 * echo, space and limiter these are). */
#define GB_SOUND
#include "state.h"
#define FS 44100.0f
#define CS 32
#define MAXC 8
#define NV 20
#define VMAX 14                                      /* sounding at once; the other places are for those on their way out */
#define TSTEP ((f32)CS / FS)
#define NLINE 8
#define LINE 1024

typedef struct {
    uint8_t on, l, stage, start, core, live, wide, line;   /* stage 0 attack, 1 decay and sustain, 2 release, 3 faded out within some ms */
    int16_t note;
    int32_t gate;                                    /* frames until it is let go; -1 held by a key */
    uint32_t age, ph[5], ns, ct, w;
    f32 pitch, vel, amp, fenv, t, g1, sw, nl, sz, hold, fb, wk, wt, k[4], pa[5], s1[2], s2[2], s3[2], s4[2], fm[6], last[2], tail[2];
    int32_t hc, n, rp;
} Voice;
static Voice vo[NV] GB_POOL;
static int16_t lines[NLINE][LINE] GB_POOL;            /* the strings */
static int8_t line_of[NLINE];

/* ---- from the panel to the sound, and back ---- */
#define QN 64
static volatile uint32_t q_in[QN], qi_w, qi_r;
static volatile int want_play = -1, want_off, playing, want_i = -1;
static Pt *volatile want_p;
volatile f32 eng_bend, eng_wheel;
volatile uint8_t eng_at[NL], eng_hit[NL];
volatile int eng_fill;
volatile uint32_t eng_beat;
static volatile uint32_t tick;                       /* since the start, TPB a beat */
static f32 tick_f;
static volatile uint8_t skipl[NL];
static uint32_t ages, dice = 4711, seed = 0x1D872B41u;
static f32 bendn, whl;
void eng_note(int l, int n, int v, int on)
{
    if (qi_w - qi_r >= QN) return;
    q_in[qi_w % QN] = (uint32_t)(n & 127) | (uint32_t)(v & 127) << 7 | (uint32_t)(l & 63) << 14 | (uint32_t)(on != 0) << 20;
    qi_w = qi_w + 1;
}
void eng_all_off(void) { want_off = 1; }
void gb_panic(void) { want_off = 2; want_play = 0; playing = 0; }
void eng_seed(uint32_t x) { seed ^= hash32(x) & 0x7FFFFFFFu; if (!seed) seed = 1; dice += x; }
void eng_play(int on) { want_play = on; playing = on; }
int eng_playing(void) { return playing; }
void eng_next(Pt *p, int i) { want_i = -1; want_p = p; want_i = p ? i : -1; }
int eng_next_i(void) { return want_i; }
void eng_skip(int l, int s) { skipl[l & 63] = (uint8_t)(s + 1); }
int eng_place(int l, f32 *f)
{
    uint32_t tl = TPB / P->l[l].div, t = tick;
    if (f) *f = (f32)(int32_t)(t % tl) / (f32)(int32_t)tl;
    return (int)(t / tl % P->l[l].len);
}
f32 echo_beats(int i) { static const f32 B[10] = {0.25f, 0.33333f, 0.4f, 0.5f, 0.6f, 0.66667f, 0.75f, 0.8f, 1.0f, 1.25f}; return B[iclamp(i, 0, 9)]; }

/* a processor with too much to do: fewer voices for a while, never a stutter */
static volatile int vmax = VMAX;
static int vrest, lavg;
void gb_load(int pct)
{
    lavg += imin(pct, 200) - lavg / 8;
    if (lavg > 84 * 8) { if (vmax > 5 && ++vrest > 6) { vmax = vmax - 1; vrest = 0; } }
    else if (lavg < 66 * 8 && vmax < VMAX) { if (++vrest > 170) { vmax = vmax + 1; vrest = 0; } }
    else vrest = 0;
}
FN f32 sclip(f32 x) { return x > 1.5f ? 1.0f : x < -1.5f ? -1.0f : x - x * x * x * (4.0f / 27.0f); }     /* clip()'s shape without its division */
FN f32 sin32(uint32_t p)                 /* a sine near enough: 0.1 % */
{
    f32 x = (f32)(int32_t)p * (1.0f / 2147483648.0f), y = 4.0f * x * (1.0f - absf(x));
    return 0.225f * (y * absf(y) - y) + y;
}

/* a step of a saw into a whole number sum (2^28 is 1): the ramp costs two additions a sample; the corner is rounded where
 * it falls (the same rounding as saw32's), once or twice a step instead of asked for at every sample */
GB_HOT static uint32_t saws(int32_t *o, uint32_t ph, uint32_t in, f32 iin, int neg)
{
    uint32_t u = ph + 0x80000000u, p = ph;
    int32_t i, k;
    if (neg) for (i = 0; i < CS; i += 4) { p += in; o[i] -= (int32_t)p >> 3; p += in; o[i + 1] -= (int32_t)p >> 3; p += in; o[i + 2] -= (int32_t)p >> 3; p += in; o[i + 3] -= (int32_t)p >> 3; }
    else for (i = 0; i < CS; i += 4) { p += in; o[i] += (int32_t)p >> 3; p += in; o[i + 1] += (int32_t)p >> 3; p += in; o[i + 2] += (int32_t)p >> 3; p += in; o[i + 3] += (int32_t)p >> 3; }
    for (k = 0; ; ) {                                /* the samples just before and just after each fall */
        uint32_t left = ~u, n = left < in ? 0u : left / in;      /* whole steps until it falls */
        f32 t, q;
        k += (int32_t)n;
        if (k > CS) break;
        u += (n + 1u) * in;                          /* just after it: 0..in */
        t = (f32)(int32_t)(u >> 1) * 2.0f * iin;
        if (k < CS) { q = 1 - t; q = q * q * 268435456.0f; o[k] += neg ? -(int32_t)q : (int32_t)q; }
        if (k > 0) { q = t * t * 268435456.0f; o[k - 1] -= neg ? -(int32_t)q : (int32_t)q; }
        k++;
    }
    return p;
}

/* ---- what changes slowly, worked out once a block ---- */
static f32 bl[2][256], br[2][256], be[2][256], bs[2][256];
static f32 ta[2][CS], tb[2][CS];
static int32_t sa_[2][CS], sb_[2][CS];
static f32 lph[NG], lval[NL];                         /* where each group is in its field of noise, and what its layers read there */
static volatile int32_t lcell[NG];
void eng_field(int g, int32_t *xi, f32 *xf) { *xi = lcell[g & 7]; *xf = lph[g & 7]; }
static f32 pumpg[MAXC + 1], pump_e, pump_s, vib_ph, vibr;
static int nc;
FN f32 env_t(int v, f32 lo, f32 oct) { return lo * exp2x((f32)v * 0.01f * oct); }
static const f32 VOW[5][6] = {{730, 1090, 2440, 1.0f, 0.55f, 0.18f}, {530, 1840, 2480, 1.0f, 0.42f, 0.24f}, {290, 2290, 3010, 1.0f, 0.30f, 0.26f}, {500, 880, 2410, 1.0f, 0.40f, 0.08f}, {320, 800, 2240, 1.0f, 0.24f, 0.06f}};
static const f32 PART[5][5] = {{1, 2.32f, 4.25f, 6.63f, 9.38f}, {1, 2.57f, 4.95f, 7.61f, 10.2f}, {1, 2.0f, 3.01f, 5.02f, 6.9f}, {1, 1.51f, 2.27f, 3.41f, 4.83f}, {1, 1.483f, 2.117f, 2.891f, 3.637f}};
static const int8_t CHORDS[7][4] = {{0, 7, 12, 19}, {0, 3, 7, 12}, {0, 3, 7, 10}, {0, 5, 10, 15}, {0, 3, 10, 14}, {0, 4, 7, 11}, {0, 1, 7, 13}};
static const f32 UN[5][4] = {{0}, {0}, {-1, 1}, {-1, 0.06f, 1}, {-1, -0.36f, 0.42f, 1}};
static f32 GAIN[NL];

static void start(int l, int n, int v, int32_t gate, int live, int at)
{
    const Inst *q = &INST[l];
    const Lane *L = &P->l[l];
    Voice *x;
    int i, b = -1, cnt = 0, old = -1;
    for (i = 0; i < NV; i++) if (vo[i].on && vo[i].stage != 3) {
        x = &vo[i];
        if (l == 16 && x->l == 17) x->stage = 3;     /* a closed hat shuts the open one */
        if (x->l != l) continue;
        if (q->poly == 1 || x->note == n) { x->stage = 3; continue; }      /* a new one never cuts the old one off: that one fades under it */
        if (x->stage < 2) { cnt++; if (old < 0 || x->age < vo[old].age) old = i; }
    }
    if (cnt >= q->poly && old >= 0) vo[old].stage = 3;
    for (i = 0; b < 0 && i < NV; i++) if (!vo[i].on) b = i;
    if (b < 0) {                                     /* the quietest one let go, or else the oldest */
        f32 m = 1e9f;
        for (i = 0; i < NV; i++) { f32 z = (vo[i].stage >= 2 ? vo[i].stage == 3 ? -20.0f : 0.0f : 10.0f) + vo[i].amp + (f32)(int32_t)(ages - vo[i].age) * -0.01f; if (z < m) { m = z; b = i; } }
    }
    x = &vo[b];
    if (x->on) { x->tail[0] += x->last[0]; x->tail[1] += x->last[1]; }
    x->last[0] = x->last[1] = 0;
    x->l = (uint8_t)l; x->note = (int16_t)n; x->vel = (f32)v * (1.0f / 127.0f); x->gate = q->shot ? 1 << 30 : gate; x->live = (uint8_t)live; x->start = (uint8_t)at;
    x->stage = 0; x->age = ++ages; x->pitch = (f32)n; x->amp = 0; x->fenv = 1; x->t = 0; x->g1 = 0; x->sw = q->b; x->nl = 1; x->sz = 0; x->hold = 0; x->hc = 0; x->fb = 0; x->n = 0; x->wk = 0; x->wt = 0; x->rp = 0;
    x->ns = rng(&seed) | 1u; x->ct = q->osc == O_BIT && q->a == 1.0f ? 700u : 0; x->w = rng(&seed);
    for (i = 0; i < 4; i++) x->k[i] = (f32)L->p[i] * 0.01f;
    for (i = 0; i < 5; i++) { x->ph[i] = q->osc == O_SAW || q->osc == O_PULSE || q->osc == O_GRAIN || q->osc == O_VOWEL || (q->osc == O_CHORD) ? rng(&seed) : 0; x->pa[i] = 1; }
    for (i = 0; i < 2; i++) x->s1[i] = x->s2[i] = x->s3[i] = x->s4[i] = 0;
    for (i = 0; i < 6; i++) x->fm[i] = 0;
    x->wide = q->osc == O_CHORD || (q->osc == O_SAW && q->a > 1) || (q->osc == O_PULSE && q->a > 1) || q->osc == O_GRAIN;
    if (q->osc == O_STRING) {                        /* a line of its own: a free one, or the oldest string's */
        int k = -1;
        uint32_t m = 0;
        for (i = 0; i < NLINE; i++) {
            int o = line_of[i];
            uint32_t a = o < 0 || o == b || !vo[o].on || INST[vo[o].l].osc != O_STRING || vo[o].line != i ? 0xFFFFFFFFu : ages - vo[o].age;
            if (k < 0 || a > m) { k = i; m = a; }
        }
        i = line_of[k];
        if (i >= 0 && i != b && vo[i].on && INST[vo[i].l].osc == O_STRING && vo[i].line == k) { vo[i].tail[0] += vo[i].last[0]; vo[i].tail[1] += vo[i].last[1]; vo[i].on = 0; }
        line_of[k] = (int8_t)b; x->line = (uint8_t)k;
        for (i = 0; i < LINE; i++) lines[k][i] = 0;
    }
    x->on = 1;
}
static void release(int l, int n)
{
    int i;
    for (i = 0; i < NV; i++) if (vo[i].on && vo[i].live && vo[i].l == l && vo[i].gate < 0 && vo[i].note == n) vo[i].gate = vo[i].amp > 0 ? 0 : 600;      /* (a tap shorter than a block is still a note) */
}

GB_HOT static void voice_run(Voice *x, int core)
{
    const Inst *q = &INST[x->l];
    const Lane *L = &P->l[x->l];
    const uint8_t *E = L->env;
    int c, i, j, st, ch = x->wide ? 2 : 1, hot = x->l >= 8, osc = q->osc;
    f32 wm = x->l < 8 ? 0.60f : x->l >= 32 && x->l < 40 ? 0.42f : x->l == 55 || x->l == 62 ? 0.45f : 0.0f;
    f32 *A = ta[core], *B = tb[core], kA, kD, kR, sus = (f32)E[2] * 0.01f, lv = lval[x->l], ldep = (f32)L->lfo[0] * 0.01f, lev = 1, pan = (f32)L->fx[2] * 0.02f - 1, lp = 0, lc = 0, ls = 0, ech = (f32)L->fx[0] * 0.01f, rev = (f32)L->fx[1] * 0.01f, vol = (f32)L->fx[3] * 0.01f, pl, pr, dtime;
    int32_t *SA = sa_[core], *SB = sb_[core];
    if (x->tail[0] != 0 || x->tail[1] != 0) {
        f32 a = x->tail[0], b = x->tail[1];
        for (i = 0; i < nc * CS; i++) { bl[core][i] += a; br[core][i] += b; a *= 0.985f; b *= 0.985f; }
        if (absf(a) + absf(b) < 1e-4f) a = b = 0;
        x->tail[0] = a; x->tail[1] = b;
    }
    if (!x->on) return;
    dtime = env_t(E[1], 0.02f, 8.6f);
    kA = TSTEP / env_t(E[0], 0.0006f, 12.6f); if (E[0] < 3) kA = 1;
    kD = 1 - exp2x(-TSTEP * 1.44f * 2.2f / dtime);
    kR = 1 - exp2x(-TSTEP * 1.44f * 3 / env_t(E[3], 0.006f, 10.0f));
    sus *= sus;
    lv *= ldep;
    switch (L->lfo[1]) { case 0: lp = lv * lv * (lv < 0 ? -12.0f : 12.0f); break; case 1: lc = lv * 0.5f; break; case 2: ls = lv * 0.5f; break; case 3: lev = 1 - ldep * 0.5f + lv * 0.5f; break; case 4: pan = clampf(pan + lv, -1, 1); break; default: break; }
    if (x->live) lp += bendn + whl * whl * 0.6f * vibr;
    pan *= 0.92f; pl = sqrtfx(0.5f * (1 - pan)) * 1.414f; pr = sqrtfx(0.5f * (1 + pan)) * 1.414f;
    ech *= ech; rev *= rev * 1.2f; vol *= vol * GAIN[x->l];
    st = x->start; x->start = 0;
    for (c = st; c < nc; c++) {
        f32 kt, kc, ks, kd, hz, cut, base, g0, g1, d, dn, tr;
        uint32_t in;
        int sums = 0;
        for (i = 0; i < 4; i++) x->k[i] += ((f32)L->p[i] * 0.01f - x->k[i]) * 0.035f;      /* a knob turned goes to its new place with ease, 20 ms */
        kt = (x->k[0] - 0.5f) * 48.0f; if (!q->shot || osc == O_MODAL || osc == O_STRING) { kt = (f32)ifloor(kt + 0.5f); }
        kc = sat(x->k[1] + lc); ks = sat(x->k[2] + ls); kd = x->k[3];
        base = x->pitch + kt + lp + ((f32)P->g.tune - 50) * 0.02f;
        /* the envelopes */
        x->t += TSTEP;
        x->fenv -= x->fenv * kD * 1.3f;
        if (x->gate > 0 && x->gate < 1 << 29) { x->gate -= CS; if (x->gate < 0) x->gate = 0; }
        if (x->gate == 0 && x->stage < 2) x->stage = 2;
        if (x->stage == 0) { x->amp += kA; if (x->amp >= 1) { x->amp = 1; x->stage = 1; } }
        else if (x->stage == 1) x->amp += (sus - x->amp) * kD;
        else x->amp -= x->amp * (x->stage == 3 ? 0.2f : kR);
        g0 = x->g1; g1 = x->amp * lev * (0.12f + 0.88f * x->vel * x->vel) * vol; x->g1 = g1;
        if (x->stage && x->amp < 0.0012f && (x->stage > 1 || sus < 0.0012f)) { x->on = 0; g1 = 0; }
        for (i = 0; i < CS; i++) A[i] = 0;
        if (ch == 2) for (i = 0; i < CS; i++) B[i] = 0;
        if (osc == O_GHOST) base += (x->t < 1.2f ? (1.2f - x->t) * (1.2f - x->t) * (q->a > 0 ? -5.0f : -1.6f) : 0) + sint(x->t * (q->a > 0 ? 0.7f : 5.1f)) * minf(1, x->t * 1.4f) * ks * (q->a > 0 ? 4.0f : 0.9f);
        hz = clampf(440 * exp2x((base - 69) * (1.0f / 12.0f)), 8, 11000);
        in = (uint32_t)(int32_t)(hz * (4294967296.0f / FS));
        tr = (x->pitch + kt + lp - (f32)q->note) * (osc == O_NOISE || osc == O_DUST ? 1.0f / 12.0f : 0.5f / 12.0f);
        cut = clampf(40 * exp2x(kc * 8.6f + tr + q->fe * x->fenv * x->fenv), 25, 15500);
        switch (osc) {
        case O_KICK: {                               /* a sine that falls to its pitch, and a click */
            f32 sw = x->sw, sd = q->b * 0.0f + (0.25f + 1.5f * ks), kk = exp2x(-1.443f / (q->a * (1.3f - 0.6f * ks) * FS)), f0 = hz * (4294967296.0f / FS), ck = q->c * (0.35f + 0.9f * kc);
            uint32_t ph = x->ph[0], s = x->ns;
            for (i = 0; i < CS; i++) { ph += (uint32_t)(int32_t)minf(f0 * (1 + sw * sd), 1.6e9f); sw *= kk; A[i] = sin32(ph); }
            if (ck > 0 && x->n < 96) for (i = 0; i < CS; i++) { f32 z = 1 - (f32)(x->n + i) * (1.0f / 96.0f); A[i] += (f32)(int32_t)rng(&s) * (0.6f / 2147483648.0f) * z * z * ck; }
            if (q->nz > 0) for (i = 0; i < CS; i++) { x->sz += ((f32)(int32_t)rng(&s) * (1.0f / 2147483648.0f) - x->sz) * 0.12f; A[i] += x->sz * q->nz * 3; }
            x->ph[0] = ph; x->ns = s; x->sw = sw;
            break; }
        case O_TOM: {                                /* two sines and noise: SHAPE is how much of which */
            f32 sw = x->sw, kk = exp2x(-1.443f / (0.012f * FS)), f0 = hz * (4294967296.0f / FS), nz = (q->c + 0.05f) * ks * 2.2f, to = 1.15f - 0.85f * ks;
            uint32_t ph = x->ph[0], p2 = x->ph[1], s = x->ns;
            for (i = 0; i < CS; i++) { f32 f = f0 * (1 + sw); ph += (uint32_t)(int32_t)f; p2 += (uint32_t)(int32_t)(f * q->a); sw *= kk; A[i] = (sin32(ph) + 0.55f * sin32(p2)) * to + (f32)(int32_t)rng(&s) * (1.0f / 2147483648.0f) * nz; }
            x->ph[0] = ph; x->ph[1] = p2; x->ns = s; x->sw = sw;
            break; }
        case O_NOISE: {                              /* noise, six squares of metal in it; claps, shakes, tears */
            static const uint32_t ST[5] = {32392262u, 48028189u, 58315023u, 82471209u, 126223410u};
            f32 mt = sat(q->a * 0.6f + ks * 0.8f), z = (1 - mt * 0.8f) * (1.0f / 2147483648.0f), up = exp2x(kt * (1.0f / 12.0f));
            uint32_t s = x->ns;
            for (i = 0; i < CS; i++) A[i] = (f32)(int32_t)rng(&s) * z;
            if (mt > 0.02f) { mt *= 0.42f; for (j = 0; j < 5; j++) { uint32_t ph = x->ph[j], ii = (uint32_t)(int32_t)((f32)(int32_t)ST[j] * up); for (i = 0; i < CS; i++) { ph += ii; A[i] += (int32_t)ph < 0 ? -mt : mt; } x->ph[j] = ph; } }
            if (q->b == 1.0f && x->n < 1600) for (i = 0; i < CS; i++) { int n = x->n + i; if (n < 1500) A[i] *= 0.2f + 1.1f * (1 - (f32)(n % 500) * 0.002f); }
            if (q->b == 3.0f) { f32 r = 22 + 60 * x->fenv; for (i = 0; i < CS; i++) { x->wt += r * (1.0f / FS); if (x->wt > 1) { x->wt -= 1; x->wk = (f32)(rng(&s) >> 24) * (1.0f / 255.0f); } A[i] *= x->wk; } }
            if (q->b == 4.0f) for (i = 0; i < CS; i++) { x->wt += 0.0011f; if (x->wt > 1) { x->wt -= 1; x->wk = rng(&s) >> 30 ? 0.25f : 1.0f; } A[i] *= x->wk; }
            x->ns = s;
            break; }
        case O_FM: {
            f32 id = q->b * (0.15f + 1.9f * ks) * (0.18f + x->fenv) * (65536.0f / TAU), i0 = x->fb, di, fbk = q->c * 9000.0f;
            uint32_t ph = x->ph[0], m = x->ph[1], mi = (uint32_t)(int32_t)minf(hz * q->a * (4294967296.0f / FS), 1.9e9f);
            if (x->n == 0) i0 = id;
            di = (id - i0) * (1.0f / CS); x->fb = id;
            for (i = 0; i < CS; i++) { f32 y; ph += in; m += mi; i0 += di; y = sin32(m + (uint32_t)(int32_t)(x->sz * fbk) * 65536u); x->sz = (x->sz + y) * 0.5f; A[i] = sin32(ph + (uint32_t)(int32_t)(y * i0) * 65536u); }
            x->ph[0] = ph; x->ph[1] = m;
            break; }
        case O_SAW: case O_PULSE: {
            int n = (int)q->a;
            f32 det = q->b * (osc == O_SAW ? ks * 2 : 0.25f), wd = clampf(0.5f + 0.42f * (ks - 0.5f) * 2 * 0.9f + 0.03f * sint(x->t * 0.6f), 0.06f, 0.94f), sc = (n == 1 ? 1.0f : n == 2 ? 0.8f : 0.56f) * (1.0f / 268435456.0f);
            for (i = 0; i < CS; i++) SA[i] = SB[i] = 0;
            for (j = 0; j < n; j++) {
                f32 h = hz * (1 + UN[n][j] * det * 0.0578f);
                uint32_t ii = (uint32_t)(int32_t)(h * (4294967296.0f / FS));
                f32 iv = 1.0f / (f32)(int32_t)(ii | 1u);
                int32_t *O = j & 1 ? SB : SA;
                if (osc == O_PULSE) saws(O, x->ph[j] + ((uint32_t)(wd * 65535.0f) << 16), ii, iv, 1);
                x->ph[j] = saws(O, x->ph[j], ii, iv, 0);
            }
            for (i = 0; i < CS; i++) A[i] = (f32)SA[i] * sc;
            if (ch == 2) for (i = 0; i < CS; i++) B[i] = (f32)SB[i] * sc;
            sums = q->nz > 0;
            break; }
        case O_CHORD: {                              /* four notes: SHAPE is which */
            const int8_t *C = CHORDS[iclamp((int)(ks * 6.99f), 0, 6)];
            if (q->a > 0) {
                for (i = 0; i < CS; i++) SA[i] = SB[i] = 0;
                for (j = 0; j < 4; j++) { f32 h = hz * exp2x((f32)C[j] * (1.0f / 12.0f)) * (1 + UN[4][j] * 0.0022f); uint32_t ii = (uint32_t)(int32_t)(h * (4294967296.0f / FS)); x->ph[j] = saws(j & 1 ? SB : SA, x->ph[j], ii, 1.0f / (f32)(int32_t)(ii | 1u), 0); }
                for (i = 0; i < CS; i++) { A[i] = (f32)SA[i] * (0.55f / 268435456.0f); B[i] = (f32)SB[i] * (0.55f / 268435456.0f); }
            } else for (j = 0; j < 4; j++) {
                uint32_t ii = (uint32_t)(int32_t)(hz * exp2x((f32)C[j] * (1.0f / 12.0f)) * (4294967296.0f / FS)), ph = x->ph[j];
                f32 *O = j & 1 ? B : A;
                for (i = 0; i < CS; i++) { ph += ii; O[i] += (sin32(ph) + 0.5f * sin32(ph * 2u) + 0.3f * sin32(ph * 3u) + 0.16f * sin32(ph * 6u)) * 0.36f; }
                x->ph[j] = ph;
            }
            sums = q->nz > 0;
            break; }
        case O_MODAL: {                              /* what a struck body rings with: five tones, the high ones die first; SHAPE bends their places */
            const f32 *R = PART[(int)q->a];
            uint32_t s = x->ns;
            for (j = 0; j < 5; j++) {
                f32 r = 1 + (R[j] - 1) * (0.55f + 0.9f * ks), a0 = x->pa[j] * (j ? 0.62f * (0.25f + 1.5f * kc) / (1 + 0.45f * (f32)j) : 0.8f), a1;
                uint32_t ph = x->ph[j], ii;
                f32 h = hz * r;
                if (h > 13000) continue;
                ii = (uint32_t)(int32_t)(h * (4294967296.0f / FS));
                x->pa[j] *= exp2x(-TSTEP * 1.44f * (f32)j * q->b * 0.9f / dtime);
                a1 = a0 * exp2x(-TSTEP * 1.44f * (f32)j * q->b * 0.9f / dtime); a1 = (a1 - a0) * (1.0f / CS);
                for (i = 0; i < CS; i++) { ph += ii; A[i] += sin32(ph) * a0; a0 += a1; }
                x->ph[j] = ph;
            }
            if (q->nz > 0 && x->n < 256) for (i = 0; i < CS; i++) A[i] += (f32)(int32_t)rng(&s) * (4.0f / 2147483648.0f) * q->nz * (1 - (f32)(x->n + i) * (1.0f / 288.0f));
            x->ns = s;
            break; }
        case O_STRING: {                             /* noise in a line that goes round: SHAPE is how fast it dulls; bowed: more noise all the time */
            int16_t *D = lines[x->line];
            f32 len = clampf(FS / maxf(hz, 44.0f) - 0.5f, 4, LINE - 4), damp = 1 - (0.04f + 0.72f * ks) * minf(1, 260.0f / hz), y = x->sz, fbk = exp2x(-3.0f / (hz * dtime * (q->a > 0 ? 3.0f : 1.6f))), lpz = x->hold, br_ = 0.12f + 0.85f * kc * kc;
            int li = (int)len;
            f32 lf = len - (f32)li;
            uint32_t s = x->ns;
            if (fbk > 0.9995f) fbk = 0.9995f;
            for (i = 0; i < CS; i++) {
                int32_t w = x->rp;
                f32 a = (f32)D[(w - li) & (LINE - 1)], b = (f32)D[(w - li - 1) & (LINE - 1)], e = 0;
                a = (a + (b - a) * lf) * (1.0f / 16000.0f);
                y += (a - y) * damp;
                if (x->n + i <= li || q->a > 0) { lpz += ((f32)(int32_t)rng(&s) * (1.0f / 2147483648.0f) - lpz) * br_; e = q->a > 0 ? lpz * 0.05f : lpz * 1.2f; }
                a = clampf(y * fbk + e, -1.9f, 1.9f);
                D[w & (LINE - 1)] = (int16_t)(a * 16000.0f);
                x->rp = w + 1;
                A[i] = a;
            }
            x->sz = y + 1e-20f; x->hold = lpz; x->ns = s;
            if (q->nz > 0 && x->n < 300) for (i = 0; i < CS; i++) A[i] += (f32)(int32_t)rng(&x->ns) * (1.0f / 2147483648.0f) * q->nz;
            break; }
        case O_GRAIN: {                              /* little clouds of sines, each at an octave or fifth of its own */
            static const f32 MU[8] = {1, 2, 1.5f, 3, 4, 0.5f, 2.99f, 1.003f};
            f32 rate = q->a * (0.25f + 2.2f * ks) * (1.0f / FS);
            for (j = 0; j < 4; j++) {
                f32 *O = j & 1 ? B : A, gp = x->pa[j] - (f32)ifloor(x->pa[j]), rj = rate * (1 + (f32)j * 0.17f);
                uint32_t ph = x->ph[j], ii = (uint32_t)(int32_t)(hz * MU[x->w >> (j * 3) & 7u] * (4294967296.0f / FS));
                if (x->n == 0) gp = (f32)j * 0.25f;
                for (i = 0; i < CS; i++) { f32 z = gp * (1 - gp) * 4; ph += ii; O[i] += sin32(ph) * z * z * 0.7f; gp += rj; if (gp >= 1) { gp -= 1; x->w = (x->w & ~(7u << (j * 3))) | (rng(&x->ns) & 7u) << (j * 3); ii = (uint32_t)(int32_t)(hz * MU[x->w >> (j * 3) & 7u] * (4294967296.0f / FS)); } }
                x->ph[j] = ph; x->pa[j] = gp;
            }
            break; }
        case O_BIT: {                                /* broken machines: a is which one */
            int m = (int)q->a;
            uint32_t ph = x->ph[0], w = x->w, ct = x->ct, sh = 1u + (uint32_t)(int32_t)(ks * 7.0f), i2 = in * (m == 1 ? 32u : m == 0 ? 8u : 1u);
            f32 h = x->hold;
            if (m < 2 && hz > (m ? 650.0f : 2700.0f)) i2 = in;
            for (i = 0; i < CS; i++) {
                uint32_t p0 = ph;
                ph += i2;
                if (m == 0) { if (ph < p0) { ct++; if ((ct & 31u) == 0) w = hash32(ct * sh + x->age * 77u); h = w >> (ct & 31u) & 1u ? 0.8f : -0.8f; } A[i] = h; }
                else if (m == 1) { if (ph < p0) { uint32_t t = ++ct; h = (f32)(int32_t)((t * (t >> (4u + (sh & 3u)) | t >> 8) & 255u)) * (1.0f / 128.0f) - 1; } A[i] = h; }
                else if (m == 2) { if (((uint32_t)(x->n + i) & 255u) == 0) w = hash32((uint32_t)x->n * sh + x->age); ph += w & 1u ? in / 2u : 0u; A[i] = sin32(ph); }
                else if (m == 3) { uint32_t g = 700u + sh * 500u; ct++; if (ct >= g) { ct = 0; ph = 0; } A[i] = ct < (q->b > 0 ? g / 3u : 44u) ? (ph >> 31 ? -0.9f : 0.9f) : 0; }
                else { if (((uint32_t)(x->n + i) % 2646u) == 0) { ct++; w = hash32((ct >> 1) * 13u + x->age * 7u) >> 8; } h += (((ct & 1u) || (w & 3u) == 0 ? 0.0f : 1.0f) - h) * 0.02f; A[i] = sin32(ph) * h; }
            }
            x->ph[0] = ph; x->w = w; x->ct = ct; x->hold = h;
            break; }
        case O_DUST: {                               /* single grains, few or many */
            uint32_t s = x->ns, th = (uint32_t)(int32_t)minf(exp2x(1.5f + ks * 9.0f) * q->a * (2147483648.0f / FS), 2.0e9f);
            for (i = 0; i < CS; i++) { uint32_t r = rng(&s); if (r >> 1 < th) { x->hold = ((f32)(int32_t)rng(&s) * (1.0f / 2147483648.0f)); x->hold *= absf(x->hold) * 4.0f; } A[i] = x->hold; x->hold *= 0.55f; }
            if (q->nz > 0) for (i = 0; i < CS; i++) A[i] += (f32)(int32_t)rng(&s) * (1.0f / 2147483648.0f) * q->nz;
            x->ns = s;
            break; }
        case O_RADIO: {                              /* two tones through each other, one of them lost */
            uint32_t p0 = x->ph[0], p1 = x->ph[1], i1, s = x->ns;
            x->wt -= TSTEP * (q->a > 0.7f ? 14.0f : q->a > 0 ? 2.2f : 0.35f);
            if (x->wt <= 0) { x->wt += 1; x->fb = (f32)(rng(&s) >> 8) * (1.0f / 16777216.0f); }
            x->wk += (x->fb - x->wk) * (q->a > 0.7f ? 0.5f : q->a > 0 ? 0.01f : 0.002f);
            i1 = (uint32_t)(int32_t)(clampf(hz * (0.5f + x->wk * ks * 5), 5, 9000) * (4294967296.0f / FS));
            for (i = 0; i < CS; i++) { f32 y; p0 += in; p1 += i1; y = sin32(p1); A[i] = sin32(p0) * y * 0.9f + sin32(p0 / 2u + (uint32_t)(int32_t)(y * 6000.0f) * 65536u) * 0.4f + (f32)(int32_t)rng(&s) * (1.0f / 2147483648.0f) * q->nz; }
            x->ph[0] = p0; x->ph[1] = p1; x->ns = s;
            break; }
        case O_GHOST: {                              /* a voice without a body: a sine that slides in and trembles, and its breath */
            uint32_t p0 = x->ph[0], p1 = x->ph[1], s = x->ns, i1 = (uint32_t)(int32_t)(hz * 1.0035f * 2 * (4294967296.0f / FS));
            f32 z = x->sz, y = x->hold, br_ = 0.10f + 0.25f * kc, f = clampf(TAU * hz * 2 / FS, 0.01f, 0.9f);
            for (i = 0; i < CS; i++) { f32 n = (f32)(int32_t)rng(&s) * (1.0f / 2147483648.0f); z += f * (n - y * 0.25f - z) * 0.5f; y += f * z * 0.5f - y * 0.02f; p0 += in; p1 += i1; A[i] = sin32(p0) * 0.8f + sin32(p1) * 0.16f * kc + clampf(z, -1, 1) * br_; }
            x->ph[0] = p0; x->ph[1] = p1; x->sz = z; x->hold = y; x->ns = s;
            break; }
        default: {                                   /* O_VOWEL: three saws through a mouth; SHAPE is A E I O U */
            f32 w = clampf(ks, 0, 0.999f) * 4, z, *S = x->fm, a1[3], a2[3], a3[3], gg[3];
            int a = (int)w, m = imin(4, a + 1), k;
            z = w - (f32)a;
            for (i = 0; i < CS; i++) SA[i] = 0;
            for (j = 0; j < 3; j++) { uint32_t ii = (uint32_t)(int32_t)(hz * (1 + UN[3][j] * q->b * 0.0578f) * (4294967296.0f / FS)); x->ph[j] = saws(SA, x->ph[j], ii, 1.0f / (f32)(int32_t)(ii | 1u), 0); }
            for (j = 0; j < 3; j++) { f32 f = mixf(VOW[a][j], VOW[m][j], z) * (0.75f + 0.5f * kc), t = tanx(PI * minf(f, 9000) / FS), kk = j ? 0.09f : 0.13f; a1[j] = 1 / (1 + t * (t + kk)); a2[j] = t * a1[j]; a3[j] = t * a2[j]; gg[j] = mixf(VOW[a][3 + j], VOW[m][3 + j], z) * kk; }
            for (i = 0; i < CS; i++) {
                f32 v = (f32)SA[i] * (0.6f / 268435456.0f) + (f32)(int32_t)rng(&x->ns) * (1.0f / 2147483648.0f) * q->nz, o = v * 0.03f, v1, v2, v3;
                for (k = 0; k < 3; k++) { v3 = v - S[k * 2 + 1]; v1 = a1[k] * S[k * 2] + a2[k] * v3; v2 = S[k * 2 + 1] + a2[k] * S[k * 2] + a3[k] * v3; S[k * 2] = 2 * v1 - S[k * 2]; S[k * 2 + 1] = 2 * v2 - S[k * 2 + 1]; o += v1 * gg[k] * 1.5f; }
                A[i] = o * 1.8f;
            }
            break; }
        }
        if (sums) { uint32_t s = x->ns; for (i = 0; i < CS; i++) { f32 n = (f32)(int32_t)rng(&s) * (1.0f / 2147483648.0f) * q->nz; A[i] += n; if (ch == 2) B[i] -= n; } x->ns = s; }
        x->n += CS;
        /* the filter */
        if (q->flt != F_OFF) {
            f32 k = 2 - 1.96f * clampf(q->res, 0, 0.98f), fg = tanx(PI * cut / FS), r1 = fg + k, a1 = fg / (1 + fg * r1), r2 = fg + 1.7f, b1 = fg / (1 + fg * r2), up = q->flt == F_BP ? 0.5f + k * 0.5f : 1;
            for (j = 0; j < ch; j++) {
                f32 *O = j ? B : A, s1 = x->s1[j], s2 = x->s2[j], s3 = x->s3[j], s4 = x->s4[j], v, w, z;
                if (q->flt == F_LP4) for (i = 0; i < CS; i++) { z = (O[i] - s4 - s3 * r2) * b1; v = s3 + z; s3 = v + z; z = v * fg; w = s4 + z; s4 = w + z; z = (w - s2 - s1 * r1) * a1; v = s1 + z; s1 = clampf(v + z, -2.4f, 2.4f); z = v * fg; w = s2 + z; s2 = w + z; O[i] = w; }
                else if (q->flt == F_LP) for (i = 0; i < CS; i++) { z = (O[i] - s2 - s1 * r1) * a1; v = s1 + z; s1 = v + z; z = v * fg; w = s2 + z; s2 = w + z; O[i] = w; }
                else if (q->flt == F_BP) for (i = 0; i < CS; i++) { z = (O[i] - s2 - s1 * r1) * a1; v = s1 + z; s1 = v + z; z = v * fg; s2 = s2 + z + z; O[i] = v * up; }
                else for (i = 0; i < CS; i++) { f32 u = O[i]; z = (u - s2 - s1 * r1) * a1; v = s1 + z; s1 = v + z; z = v * fg; w = s2 + z; s2 = w + z; O[i] = u - k * v - w; }
                if (!(absf(s1) + absf(s2) + absf(s3) + absf(s4) < 1e6f)) s1 = s2 = s3 = s4 = 0;
                x->s1[j] = s1; x->s2[j] = s2; x->s3[j] = s3; x->s4[j] = s4;
            }
        }
        if (kd > 0.55f) {                            /* DIRT: first louder into a curve, then in coarser and coarser steps */
            int hn = 1 + (int)((kd - 0.55f) * (kd - 0.55f) * 110.0f);
            f32 st_ = exp2x(8.0f - (kd - 0.55f) * 11.0f), is = 1 / st_;
            for (i = 0; i < CS; i++) { if (--x->hc <= 0) { x->hc = hn; x->hold = (f32)ifloor(A[i] * st_ + 0.5f) * is; } A[i] = x->hold; if (ch == 2) B[i] = (f32)ifloor(B[i] * st_ + 0.5f) * is; }
        }
        d = 1 + kd * kd * 9; dn = 1.1f / (0.45f + 0.55f * d);
        if (wm > 0) {                                /* overtones for what is low: a small speaker plays them, and the ear hears the bass in them */
            f32 wg = 1 + 5 * wm, bi = 0.45f * wm, b0 = sclip(bi), dw = 1 / (0.55f + 0.45f * minf(wg, 2.2f));
            for (j = 0; j < ch; j++) { f32 *O = j ? B : A; for (i = 0; i < CS; i++) O[i] = (sclip(O[i] * wg + bi) - b0) * dw; }
        }
        {
            f32 pg = hot ? pumpg[c] : 1, pe = hot ? pumpg[c + 1] : 1, a = g0 * pg * dn, dg = (g1 * pe * dn - a) * (1.0f / CS), l = 0, r = 0;
            f32 *Lo = bl[core] + c * CS, *R = br[core] + c * CS, *EE = be[core] + c * CS, *S = bs[core] + c * CS;
            if (ch == 1) {
                for (i = 0; i < CS; i++) { f32 o; a += dg; o = sclip(A[i] * d) * a; A[i] = o; Lo[i] += o * pl; R[i] += o * pr; }
                l = A[CS - 1] * pl; r = A[CS - 1] * pr;
                if (ech > 0) for (i = 0; i < CS; i++) EE[i] += A[i] * ech;
                if (rev > 0) for (i = 0; i < CS; i++) S[i] += A[i] * rev;
            } else {
                for (i = 0; i < CS; i++) { f32 o, p; a += dg; o = sclip(A[i] * d) * a; p = sclip(B[i] * d) * a; A[i] = o; B[i] = p; Lo[i] += (o + p * 0.3f) * pl; R[i] += (p + o * 0.3f) * pr; }
                l = (A[CS - 1] + B[CS - 1] * 0.3f) * pl; r = (B[CS - 1] + A[CS - 1] * 0.3f) * pr;
                if (ech > 0) for (i = 0; i < CS; i++) EE[i] += (A[i] + B[i]) * ech * 0.6f;
                if (rev > 0) for (i = 0; i < CS; i++) S[i] += (A[i] + B[i]) * rev * 0.6f;
            }
            x->last[0] = l; x->last[1] = r;
        }
        if (!x->on) { x->last[0] = x->last[1] = 0; break; }
    }
}

/* ---- the sequencer ---- */
static struct { uint8_t n, note, vel; uint32_t at, by; int32_t gate; } roll[NL];      /* what is left of a step's repeats */
static int clk_n = -1;
static f32 clk_f, clk_e, clk_p;
FN int muted(int l) { return P->l[l].mute || (gb_solo >= 0 && gb_solo != l); }
/* where a step falls: swing, its own nudge, and LOOSE (the same for a step however often it is asked) */
static int32_t place(const Lane *L, const St *q, uint32_t s, uint32_t tl, int l)
{
    f32 o = (s & 1u) && !(L->div & 1) && L->div > 1 && L->div != 6 ? (f32)P->g.swing * 0.005f : 0;      /* (fives and threes swing by themselves) */
    o += (f32)((int)q->ndg - 8) * (1.0f / 16.0f);
    if (L->gh[3]) o += H0((int)(s * 64u + (uint32_t)l + (dice & 0xFFFFu) * 4099u)) * (f32)L->gh[3] * 0.0045f;
    return (int32_t)(o * (f32)(int32_t)tl);
}
#ifdef GB_TRACE
void gb_trace(int l, int n, int v, int c);
#else
#define gb_trace(l, n, v, c)
#endif
static void fire(int l, int n, int v, int32_t gate, int c) { gb_trace(l, n, v, c); if (l < 2) pump_e = 1; start(l, n, v, gate, 0, c); }
static void step(int l, int s, uint32_t tl, f32 fpt, int c, uint32_t at)
{
    const Lane *L = &P->l[l];
    St q = P->s[l][s];
    int32_t gate;
    int n, d, pr = q.prob * 5 * L->gh[0] / 100;
    if (skipl[l]) { int k = skipl[l] - 1; skipl[l] = 0; if (k == s) return; }
    if (L->lfo[1] == 5 && L->lfo[0]) pr = iclamp(pr + (int)(lval[l] * (f32)L->lfo[0]), 0, 100);      /* the LFO on CHANCE */
    if (eng_fill) pr = 100;
    if (!q.vel) {                                    /* nothing there: maybe a ghost of it, soft */
        if (!L->gh[1] || (int)(rng(&seed) >> 8) % 100 >= L->gh[1] / 2) { eng_hit[l] = 0; return; }
        q.vel = (uint8_t)(24 + (rng(&seed) >> 8) % 18u); q.rep = 1; q.gate = 1; pr = 100;
    }
    if ((int)((rng(&seed) >> 8) % 100u) >= pr) { eng_hit[l] = 2; return; }
    eng_hit[l] = 1;
    if (muted(l)) return;
    n = q.note;
    d = L->gh[2];
    if (d && (int)((rng(&seed) >> 8) % 100u) < d) { int r = 1 + (int)((rng(&seed) >> 8) % (uint32_t)(2 + d / 9)); n += rng(&seed) >> 31 ? r : -r; if (!INST[l].shot || l >= 32) n = snap(n); n = iclamp(n, 0, 127); }
    gate = imax(CS * 2, (int32_t)((f32)GATES[q.gate] * 0.25f * (f32)(int32_t)tl * fpt));
    roll[l].n = 0;
    if (q.rep > 1) { roll[l].n = (uint8_t)(q.rep - 1); roll[l].by = tl / q.rep; roll[l].at = at + roll[l].by; roll[l].note = (uint8_t)n; roll[l].vel = q.vel; gate = imin(gate, (int32_t)((f32)(int32_t)roll[l].by * fpt * 0.8f)); roll[l].gate = gate; }
    fire(l, n, q.vel, gate, c);
}
static void prepare(void)
{
    int c, i, k, l;
    f32 dt = (f32)P->g.tempo * ((f32)TPB / 60.0f) * TSTEP, fpt = FS * 60.0f / ((f32)P->g.tempo * (f32)TPB), kp, dep = (f32)P->g.pump * 0.01f;
    static uint8_t busy_[NL];
    int nb = 0;
    if (want_play >= 0) {
        if (want_play) { tick = 0; tick_f = 0; playing = 1; dice = hash32(dice + 1u); }
        else { playing = 0; for (i = 0; i < NV; i++) if (vo[i].on && !vo[i].live && vo[i].gate > 0 && vo[i].gate < 1 << 29) vo[i].gate = 0; }
        for (l = 0; l < NL; l++) { roll[l].n = 0; eng_hit[l] = 0; eng_at[l] = 255; skipl[l] = 0; }
        want_play = -1;
    }
    if (want_off) {
        for (i = 0; i < NV; i++) if (vo[i].on) { vo[i].stage = 2; if (want_off > 1) vo[i].on = 0; }
        want_off = 0;
    }
    if (!playing && want_i >= 0) { P = want_p; gb_cur = want_i; want_i = -1; }
    bendn += (eng_bend - bendn) * 0.5f; whl += (eng_wheel - whl) * 0.3f;
    vib_ph = fr(vib_ph + 5.6f * TSTEP * (f32)nc); vibr = sint(vib_ph);
    for (l = 0; l < NL; l++) {
        int g = l >> 3;
        if (!(l & 7)) { f32 u = lph[g] + TSTEP * (f32)nc * 0.05f * exp2x((f32)P->g.nr[g] * 0.09f); if (u >= 1) { int32_t w = (int32_t)u; u -= (f32)w; lcell[g] += w; } lph[g] = u; }
        lval[l] = P->l[l].lfo[0] ? field(lcell[g], lph[g], field_y(g, l & 7, (f32)P->g.ns[g] * 0.01f)) : 0;
        if (playing) { for (k = 0; k < P->l[l].len; k++) if (P->s[l][k].vel) { busy_[nb++] = (uint8_t)l; break; } }
    }
    while (qi_r != qi_w) {
        uint32_t x = q_in[qi_r % QN];
        int n = (int)(x & 127u), v = (int)(x >> 7 & 127u);
        l = (int)(x >> 14 & 63u);
        qi_r = qi_r + 1;
        if (x >> 20 & 1u) { start(l, n, v, -1, 1, 0); if (l < 2) pump_e = 1; } else release(l, n);
    }
    kp = exp2x(-TSTEP * (f32)P->g.tempo / 60.0f * 4.4f);
    pumpg[0] = 1 - dep * pump_s;
    for (c = 0; c < nc; c++) {
        if (playing) {
            uint32_t t0 = tick, di;
            tick_f += dt; di = (uint32_t)(int32_t)tick_f; tick_f -= (f32)(int32_t)di;
            uint32_t to = (4 * TPB - t0 % (4 * TPB)) % (4 * TPB);      /* how far to the next bar, 0: here it is */
            if (to % TPB < di) { clk_f = to < di ? 1600.0f : 1050.0f; if (gb_recording()) clk_n = c * CS; }
            if (want_i >= 0 && to < di) {      /* the next pattern, at the bar: every lane begins at its first step */
                P = want_p; gb_cur = want_i; want_i = -1;
                t0 = 0; di -= to; dice = hash32(dice + 1u);
                for (l = nb = 0; l < NL; l++) { roll[l].n = 0; for (k = 0; k < P->l[l].len; k++) if (P->s[l][k].vel) { busy_[nb++] = (uint8_t)l; break; } }
                dt = (f32)P->g.tempo * ((f32)TPB / 60.0f) * TSTEP; fpt = FS * 60.0f / ((f32)P->g.tempo * (f32)TPB);
            }
            for (k = 0; k < nb; k++) {
                const Lane *L;
                uint32_t tl, s0;
                int j;
                l = busy_[k]; L = &P->l[l]; tl = TPB / L->div; s0 = t0 / tl;
                if (roll[l].n && (int32_t)(roll[l].at - t0 - di) < 0) {
                    roll[l].n--; roll[l].at += roll[l].by; roll[l].vel = (uint8_t)imax(20, roll[l].vel * 7 / 8);
                    if (!muted(l)) fire(l, roll[l].note, roll[l].vel, roll[l].gate, c);
                }
                for (j = -1; j < 2; j++) {
                    uint32_t s = s0 + (uint32_t)j, at;
                    int n;
                    if (j < 0 && !s0) continue;
                    n = (int)(s % L->len);
                    at = s * tl + (uint32_t)place(L, &P->s[l][n], s, tl, l);
                    if (s == 0 && (int32_t)at < 0) at = 0;
                    if (at - t0 < di) step(l, n, tl, fpt, c, at);
                }
            }
            tick = t0 + di;
        }
        pump_e *= kp; pump_s += (pump_e - pump_s) * 0.22f;
        pumpg[c + 1] = 1 - dep * pump_s;
    }
    if (playing) { for (l = 0; l < NL; l++) eng_at[l] = (uint8_t)(tick / (TPB / P->l[l].div) % P->l[l].len); eng_beat = tick / TPB; }
}

/* ---- the rack: echo and space at half the rate ---- */
#define EN 16384
static int16_t eb[EN] GB_POOL;
static uint32_t ew;
static f32 elp, ehp, eL, eR, etime = 8000;
#define RL 8
static const uint16_t RN[RL] = {571, 691, 797, 919, 1049, 1187, 1319, 1453};
#define RSUM 7986
static int16_t rb[RSUM] GB_POOL;
static uint16_t rp[RL];
static f32 rlp[RL], dcy = 0.8f, efb = 0.5f;
static int16_t ap[2][512];
static uint32_t apw;
static int16_t s16(f32 x) { return (int16_t)(x > 32000.0f ? 32000.0f : x < -32000.0f ? -32000.0f : x == x ? x : 0.0f); }
static f32 fs1[2], fs2[2], fpos = 0.5f, lim = 1;
static volatile f32 loud, cap = 1;
static f32 capn = 1;
#define LDN (3 * CS)
static f32 ldl[2][LDN], lneed[4] = {1, 1, 1, 1};
static int ldn, lheld;
void eng_cap(f32 v) { cap = v * v; }
static int (*c_run)(void (*fn)(uint32_t), uint32_t);
static int (*c_wait)(void);
void gb_two_cores(int (*run)(void (*fn)(uint32_t), uint32_t), int (*wait)(void)) { c_run = run; c_wait = wait; }
GB_HOT static void half_(uint32_t core)
{
    int i;
    for (i = 0; i < nc * CS; i++) bl[core][i] = br[core][i] = be[core][i] = bs[core][i] = 0;
    for (i = 0; i < NV; i++) if (vo[i].core == core) voice_run(&vo[i], (int)core);
}
static void (*volatile half)(uint32_t) = half_;       /* (called by its address: it is far away) */

void gb_render(int32_t *lr, uint32_t n)
{
    static const uint8_t WT[15] = {6, 7, 10, 8, 12, 12, 15, 15, 9, 16, 8, 7, 10, 12, 18};
    int i, j, k, N, two = 0, load[2] = {0, 0};
    f32 tgt, *L = bl[0], *R = br[0], *E = be[0], *S = bs[0], pk;
    nc = iclamp((int)n / CS, 1, MAXC);
    N = nc * CS;
    prepare();
    for (i = k = 0; i < NV; i++) k += vo[i].on && vo[i].stage != 3;
    for (; k > vmax; k--) {                                  /* the quietest one goes, softly */
        f32 m = 1e9f; int b = -1;
        for (i = 0; i < NV; i++) if (vo[i].on && vo[i].stage != 3) { f32 z = vo[i].amp + (vo[i].stage == 2 ? 0.0f : 4.0f) + (vo[i].l < 8 ? 2.0f : 0.0f) + (vo[i].t < 0.02f ? 4.0f : 0.0f); if (z < m) { m = z; b = i; } }
        if (b >= 0) vo[b].stage = 3;
    }
    for (i = 0; i < NV; i++) {                       /* shared out by weight */
        const Inst *q = &INST[vo[i].l];
        int w = vo[i].on ? WT[q->osc] + (q->flt == F_LP4 ? 4 : 0) : 0;
        k = load[1] < load[0];
        vo[i].core = (uint8_t)k; load[k] += w;
    }
    if (c_run) two = c_run(half, 1);
    half(0);
    if (!two || c_wait() != 0) half(1);
    for (i = 0; i < N; i++) { L[i] += bl[1][i]; R[i] += br[1][i]; E[i] += be[1][i]; S[i] += bs[1][i]; }
    if (clk_n >= 0 || clk_e > 0.001f) for (i = 0; i < N; i++) {
        f32 o;
        if (i == clk_n) { clk_e = 0.4f; clk_p = 0; clk_n = -1; }
        clk_e *= 0.9975f; clk_p = fr(clk_p + clk_f / FS); o = sint(clk_p) * clk_e; L[i] += o; R[i] += o;
    }
    tgt = clampf(60.0f / (f32)P->g.tempo * echo_beats(P->g.etime) * (FS / 2), 400, EN - 4);
    dcy += (0.55f + 0.40f * (f32)P->g.size * 0.01f - dcy) * 0.05f; efb += ((f32)P->g.efb * 0.0088f - efb) * 0.05f;
    for (i = 0; i < N; i += 2) {
        f32 in = (E[i] + E[i + 1]) * 0.5f, a, b, f, rv = (S[i] + S[i + 1]) * 0.5f, o[RL], sum, l, r;
        int32_t d;
        uint32_t w;
        etime += (tgt - etime) * 0.0004f;
        d = (int32_t)etime; f = etime - (f32)d;
        a = (f32)eb[(ew - (uint32_t)d) & (EN - 1)]; b = (f32)eb[(ew - (uint32_t)d - 1u) & (EN - 1)];
        a = (a + (b - a) * f) * (1.0f / 24000.0f);
        d = (int32_t)(etime * 0.6667f);
        b = (f32)eb[(ew - (uint32_t)d) & (EN - 1)] * (1.0f / 24000.0f);
        elp += (a - elp) * 0.42f + 1e-20f; ehp += (elp - ehp) * 0.03f + 1e-20f;   /* (never the tiny numbers that slow a processor down) */
        eb[ew & (EN - 1)] = s16((in + (elp - ehp) * efb) * 24000.0f);
        ew++;
        l = a * 0.9f + b * 0.15f; r = b * 0.75f + a * 0.15f;
        /* space: two all-passes and eight lines into each other */
        rv = rv * 0.7f + (a + b) * 0.06f;
        w = apw++;
        for (j = 0; j < 2; j++) { f32 z = (f32)ap[j][(w - (j ? 211u : 347u)) & 511u] * (1.0f / 16000.0f), y = rv - 0.6f * z; ap[j][w & 511u] = s16(y * 16000.0f); rv = z + 0.6f * y; }
        sum = 0;
        for (j = k = 0; j < RL; k += RN[j], j++) { o[j] = (f32)rb[k + rp[j]] * (1.0f / 16000.0f); rlp[j] += (o[j] - rlp[j]) * 0.55f + 1e-20f; sum += rlp[j]; }
        sum *= 2.0f / RL;
        for (j = k = 0; j < RL; k += RN[j], j++) { rb[k + rp[j]] = s16((rv + (rlp[(j + 1) & 7] - sum) * dcy) * 16000.0f); if (++rp[j] >= RN[j]) rp[j] = 0; }
        l += (o[0] - o[2] + o[4] - o[6]) * 0.7f; r += (o[1] - o[3] + o[5] - o[7]) * 0.7f;
        L[i] += (eL + l) * 0.5f; R[i] += (eR + r) * 0.5f; L[i + 1] += l; R[i + 1] += r;
        eL = l; eR = r;
    }
    /* FILTER: left of the middle it closes, right of it it thins out */
    fpos += ((f32)P->g.filter * 0.01f - fpos) * 0.25f;
    if (fpos < 0.485f || fpos > 0.515f) {
        int hp = fpos > 0.5f;
        f32 u = hp ? (fpos - 0.5f) * 2 : fpos * 2, fc = hp ? 24 * exp2x(u * 8.2f) : 90 * exp2x(u * 7.6f), g = tanx(PI * clampf(fc, 20, 16000) / FS), kq = 0.95f, a1 = 1 / (1 + g * (g + kq)), a2 = g * a1, a3 = g * a2;
        for (j = 0; j < 2; j++) {
            f32 *O = j ? R : L, s1 = fs1[j], s2 = fs2[j], v1, v2, v3;
            for (i = 0; i < N; i++) { v3 = O[i] - s2; v1 = a1 * s1 + a2 * v3; v2 = s2 + a2 * s1 + a3 * v3; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; O[i] = hp ? O[i] - kq * v1 - v2 : v2; }
            if (!(absf(s1) + absf(s2) < 1e6f)) s1 = s2 = 0;
            fs1[j] = s1; fs2[j] = s2;
        }
    } else fs1[0] = fs1[1] = fs2[0] = fs2[1] = 0;
    /* the limiter: what comes out is 2.2 ms old, so it sees a peak coming and is down in time by an even slope; it stays
     * down for a while and lets go slowly. A held chord gets one steady gain and no edges */
    for (k = 0; k < nc; k++) {
        f32 g, d, *l = L + k * CS, *r = R + k * CS;
        pk = 0;
        for (i = 0; i < CS; i++) { l[i] *= 0.5f; r[i] *= 0.5f; pk = maxf(pk, maxf(absf(l[i]), absf(r[i]))); }
        if (!(pk < 1e6f)) { for (i = 0; i < CS; i++) l[i] = r[i] = 0; pk = 0; for (i = 0; i < NV; i++) vo[i].on = 0; }
        lneed[0] = lneed[1]; lneed[1] = lneed[2]; lneed[2] = lneed[3]; lneed[3] = pk > 0.8f ? 0.8f / pk : 1.0f;
        g = lheld ? lim : lim + (1 - lim) * 0.0025f;
        if (lheld) lheld--;
        for (j = 1; j < 4; j++) { f32 q = lim + (lneed[j] - lim) / (f32)j; if (lneed[j] < g) { lheld = 60; g = minf(g, q); } }
        g = minf(g, lneed[0]);
        d = (g - lim) / CS;
        for (i = 0; i < CS; i++) {
            f32 a = ldl[0][ldn + i], b = ldl[1][ldn + i];
            ldl[0][ldn + i] = l[i]; ldl[1][ldn + i] = r[i];
            lim += d; a *= lim; b *= lim;
            if (absf(a) > 0.82f) a = (a > 0 ? 1.0f : -1.0f) * (0.82f + 0.17f * clip((absf(a) - 0.82f) * 4.0f));      /* (never needed, but never wrong) */
            if (absf(b) > 0.82f) b = (b > 0 ? 1.0f : -1.0f) * (0.82f + 0.17f * clip((absf(b) - 0.82f) * 4.0f));
            capn += (cap - capn) * 0.002f;
            lr[2 * (k * CS + i)] = (int32_t)(a * capn * 8300000.0f); lr[2 * (k * CS + i) + 1] = (int32_t)(b * capn * 8300000.0f);
        }
        ldn = ldn + CS < LDN ? ldn + CS : 0;
        lim = g;
        loud = maxf(pk, loud * 0.98f);
    }
}
int gb_silent(void) { return !playing && loud < 0.0008f; }

static const f32 GAINS[NL] = {
#include "gains.h"
};
void eng_init(void)
{
    int i, j;
    uint8_t *z = (uint8_t *)vo;
    for (i = 0; i < (int)sizeof vo; i++) z[i] = 0;
    for (i = 0; i < NLINE; i++) { line_of[i] = -1; for (j = 0; j < LINE; j++) lines[i][j] = 0; }
    for (i = 0; i < EN; i++) eb[i] = 0;
    for (i = 0; i < RSUM; i++) rb[i] = 0;
    for (i = 0; i < RL; i++) { rp[i] = 0; rlp[i] = 0; }
    for (j = 0; j < 2; j++) for (i = 0; i < 512; i++) ap[j][i] = 0;
    for (i = 0; i < NL; i++) { GAIN[i] = GAINS[i]; lph[i & 7] = 0; lcell[i & 7] = 0; lval[i] = 0; roll[i].n = 0; eng_at[i] = 255; eng_hit[i] = 0; skipl[i] = 0; }
    seed = 0x1D872B41u; dice = 4711; ew = apw = 0; elp = ehp = eL = eR = 0; etime = 8000; dcy = 0.8f; efb = 0.5f; fpos = 0.5f; vib_ph = bendn = whl = 0; capn = 1; clk_n = -1; clk_e = 0;
    tick = 0; tick_f = pump_e = pump_s = 0; playing = 0; want_play = want_i = -1; want_off = 0; qi_r = qi_w; ages = 0; lim = 1; loud = 0; ldn = lheld = 0; eng_fill = 0;
    for (i = 0; i < LDN; i++) ldl[0][i] = ldl[1][i] = 0;
    for (i = 0; i < 4; i++) lneed[i] = 1;
}
