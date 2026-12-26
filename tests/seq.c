/* the sequencer's time and chance, heard by nobody but counted: cc -DGB_TRACE */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "../core/state.h"
static int32_t lr[512];
static double at_[100000]; static int ln[100000], nt[100000], ve[100000], n;
static long blk; static int bad, good;
void gb_trace(int l, int no, int v, int c) { if (n < 100000) { at_[n] = (blk * 256 + c * 32) / 44100.0; ln[n] = l; nt[n] = no; ve[n++] = v; } }
#define OK(c, ...) do { if (c) good++; else { bad++; printf("FAIL "); printf(__VA_ARGS__); puts(""); } } while (0)
static void run(double sec) { long e = blk + (long)(sec * 44100 / 256); for (; blk < e; blk++) gb_render(lr, 256); }
static void fresh(void) { gb_init(); run(0.1); gb_panic(); run(0.1); pat_new(P, 0); P->g.tempo = 120; n = 0; blk = 0; }
static St st(int note, int prob) { St s = {100, (uint8_t)note, (uint8_t)prob, 1, 2, 8}; return s; }
int main(void)
{
    int d, k, i, r;
    for (d = 1; d <= 8; d++) {                     /* every grid: on the spot within a step of 32 frames, and still so after minutes */
        double w = 0, step = 0.5 / d;
        fresh(); P->l[20].div = (uint8_t)d; P->l[20].len = (uint8_t)(d * 4);
        for (k = 0; k < d * 4; k++) P->s[20][k] = st(60, 20);
        eng_play(1); run(120);
        OK(abs(n - 240 * d) <= 1, "grid %d: %d notes in 240 beats", d, n);
        for (i = 0; i < n; i++) w = fmax(w, fabs(at_[i] - at_[0] - i * step));
        OK(w < 0.0017, "grid %d is off by %.2f ms", d, w * 1000);
        printf("grid %d a beat: %5d notes, never more than %.2f ms off\n", d, n, w * 1000);
    }
    for (r = 1; r <= 8; r++) {                     /* repeats: 3 and 5 are a triplet and a quintuplet inside one step */
        double w = 0; int m = 0;
        fresh(); P->l[20].len = 4; P->s[20][0] = st(60, 20); P->s[20][0].rep = (uint8_t)r; eng_play(1); run(20);
        for (i = 0; i + r <= n; i += r) { m++; for (k = 0; k < r; k++) w = fmax(w, fabs(at_[i + k] - at_[i] - k * 0.125 / r)); }
        OK(m >= 39 && w < 0.0017, "repeat %d: %d groups, %.2f ms", r, m, w * 1000);
    }
    for (k = 0; k <= 20; k += 2) {                 /* the probability of a step */
        double p;
        fresh(); P->g.tempo = 220; P->l[20].len = 1; P->l[20].div = 8; P->s[20][0] = st(60, k); eng_play(1); run(200);
        p = n / (200 * 220 / 60.0 * 8); OK(fabs(p - k * 0.05) < 0.03, "%d %% came %.1f %%", k * 5, p * 100);
        if (k == 18) printf("90 %% steps came in %.1f %% of the time\n", p * 100);
    }
    fresh(); P->g.tempo = 220; P->l[20].len = 1; P->l[20].div = 8; P->s[20][0] = st(60, 0); eng_fill = 1; eng_play(1); run(10); OK(n > 280, "FILL: everything comes"); eng_fill = 0;
    { static const int len[4] = {7, 11, 13, 5}; double w = 0;    /* lanes of their own length stay in their own time */
      fresh(); for (i = 0; i < 4; i++) { P->l[16 + i].len = (uint8_t)len[i]; P->s[16 + i][0] = st(60, 20); } eng_play(1); run(100);
      for (i = 0; i < n; i++) { double t = at_[i] / (0.125 * len[ln[i] - 16]); w = fmax(w, fabs(t - floor(t + 0.5)) * 0.125 * len[ln[i] - 16]); }
      OK(w < 0.0075, "polymeter off by %.2f ms", w * 1000); }
    fresh(); P->l[20].len = 2; P->s[20][0] = st(60, 20); P->s[20][1] = st(60, 20); P->g.swing = 100; eng_play(1); run(5); OK(fabs(at_[1] - at_[0] - 0.1875) < 0.002, "swing: %.4f", at_[1] - at_[0]);
    fresh(); P->l[20].len = 4; P->s[20][0] = st(60, 20); P->s[20][2] = st(60, 20); P->s[20][2].ndg = 1; eng_play(1); run(5); OK(fabs(at_[1] - at_[0] - (0.25 - 0.125 * 7 / 16)) < 0.002, "nudged early: %.4f", at_[1] - at_[0]);
    fresh(); P->l[20].len = 16; P->s[20][0] = st(60, 20); P->l[20].gh[1] = 100; eng_play(1); run(60); for (i = k = 0; i < n; i++) k += ve[i] < 50; OK(k > 150 && k < 280, "ghosts: %d soft ones", k);
    fresh(); P->l[40].len = 1; P->s[40][0] = st(57, 20); P->l[40].gh[2] = 100; eng_play(1); run(30); for (i = k = 0; i < n; i++) { OK(snap(nt[i]) == nt[i], "drift leaves the scale"); k += nt[i] != 57; } OK(k > n * 8 / 10, "drift: %d of %d", k, n);
    /* the next pattern comes at the bar and starts at its first step */
    fresh(); P->l[20].len = 16; P->s[20][0] = st(60, 20); { Pt *o = P == gb_buf ? gb_buf + 1 : gb_buf; pat_new(o, 0); o->g.tempo = 120; o->l[21].len = 16; o->s[21][0] = st(61, 20); eng_play(1); run(0.7); eng_next(o, 3); run(6); }
    for (i = 0; i < n && ln[i] != 21; i++) ; OK(i == 1 && fabs(at_[i] - at_[0] - 2) < 0.002 && gb_cur == 3, "pattern at the bar: %.4f", at_[i] - at_[0]);
    /* packed and back again: the demos, and patterns full of anything */
    { static Pt a, b; static uint8_t z[GB_PAT_MAX]; uint32_t q; srand(3);
      for (k = 0; k < 300; k++) {
          pat_new(&a, k < 5 ? k : 0);
          if (k >= 5) for (i = 0; i < 300; i++) { St *s = &a.s[rand() % 64][rand() % 32]; s->vel = (uint8_t)(1 + rand() % 127); s->note = (uint8_t)(rand() % 128); s->prob = (uint8_t)(rand() % 21); s->rep = (uint8_t)(1 + rand() % 8); s->gate = (uint8_t)(rand() % 8); s->ndg = (uint8_t)(1 + rand() % 15); if (i < 60) { Lane *l = &a.l[rand() % 64]; l->div = (uint8_t)(1 + rand() % 8); l->len = (uint8_t)(1 + rand() % 32); l->p[rand() % 4] = (uint8_t)(rand() % 101); l->lfo[1] = (uint8_t)(rand() % 6); } }
          q = pat_pack(z, &a); OK(q && pat_unpack(&b, z, q), "pack %d", k);
          for (i = 0; i < NL; i++) for (r = 0; r < MS; r++) if (!a.s[i][r].vel) { a.s[i][r] = b.s[i][r]; if (b.s[i][r].vel) bad++; }
          OK(!memcmp(&a, &b, sizeof a), "pattern %d is not the same after packing", k);
      }
      for (k = 0; k < 20000; k++) { for (i = 0; i < 200; i++) z[i] = (uint8_t)rand(); z[0] = 'G'; z[1] = 'B'; z[2] = '0'; z[3] = '1'; pat_unpack(&b, z, (uint32_t)(rand() % 200)); } }
    /* the noise: within its range, smooth, and with SPREAD 0 the eight layers are one */
    { f32 mx = 0, jump = 0, last = field(0, 0, field_y(1, 0, 0.4f)); for (i = 1; i < 200000; i++) { f32 x = (f32)i * 0.01f, v = field(ifloor(x), fr(x), field_y(1, 0, 0.4f)); mx = maxf(mx, absf(v)); jump = maxf(jump, absf(v - last)); last = v; } OK(mx > 0.6f && mx <= 1 && jump < 0.12f, "noise %.2f %.3f", (double)mx, (double)jump); OK(field_y(2, 0, 0) == field_y(2, 7, 0), "spread 0"); }
    printf("%d ok, %d failed\n", good, bad);
    return bad != 0;
}
