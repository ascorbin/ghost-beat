/* the panel, key by key, and then a long random mangling of every control */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/state.h"
static uint32_t ms = 1000;
static int32_t lr[512];
static int bad, good, peak;
#define OK(c, s) do { if (c) good++; else { bad++; printf("FAIL %s (line %d)\n", s, __LINE__); } } while (0)
static void go(int t) { int e = (int)ms + t; while ((int)ms < e) { int i, k; for (i = 0; i < 3; i++) { gb_render(lr, 256); for (k = 0; k < 512; k++) if (abs(lr[k]) > peak) peak = abs(lr[k]); } ms += 17; gb_frame(ms); } }
static void tap(int b) { gb_button(b, 1); go(40); gb_button(b, 0); go(20); }
static void hold(int b, int t) { gb_button(b, 1); go(t); gb_button(b, 0); go(20); }
static void keyt(int k) { gb_key(k, 1, 100); go(60); gb_key(k, 0, 0); go(30); }
static int cnt(int l) { int k, n = 0; for (k = 0; k < P->l[l].len; k++) n += P->s[l][k].vel != 0; return n; }
static const uint8_t WK[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26}, BK[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
int main(void)
{
    int i, k, u;
    static uint8_t z[8][4096]; uint32_t n[8], g;
    gb_init(); go(2300);
    OK(P->g.used & 2, "pattern 1 is a demo");
    hold(B_HOME_, 500); keyt(WK[4]); go(60); OK(gb_cur == 4 && cnt(0) == 0, "HOME held, white key 5: pattern 5, empty"); tap(B_HOME_);
    keyt(WK[0]); OK(P->s[0][0].vel == 100 && P->s[0][0].prob == 18, "a white key sets a step, 90 %");
    keyt(WK[4]); keyt(WK[4]); OK(cnt(0) == 1, "the same key takes it away");
    gb_key(WK[4], 1, 100); go(50); gb_encoder(E_K3, -8); gb_encoder(E_K4, 2); gb_key(WK[4], 0, 0); go(20);
    OK(P->s[0][4].vel && P->s[0][4].prob == 10 && P->s[0][4].rep == 3, "a step's key held: the knobs are its own");
    gb_key(WK[4], 1, 100); gb_encoder(E_K2, 1); gb_key(WK[4], 0, 0); OK(P->s[0][4].vel > 100, "turned while held: it stays");
    gb_encoder(E_SELECT, 1); gb_encoder(E_K3, 1); OK(P->s[0][0].prob == 19 && P->s[0][4].prob == 11, "over nothing the knob turns all");
    gb_encoder(E_ALGO, 1); keyt(WK[1]); OK(cnt(1) == 1, "ALGORITHM: the next instrument");
    keyt(BK[3]); keyt(WK[1]); OK(cnt(3) == 1, "black key 4: instrument 4");
    gb_encoder(E_PRESET, 4); go(20); keyt(WK[2]); OK(cnt(8 + 3) == 1, "PRESETS: the next group");
    /* time */
    tap(B_ARP_); gb_encoder(E_K1, 1); OK(P->l[11].div == 5, "ARP, KNOB 1: quintuplets"); gb_encoder(E_K1, -2); OK(P->l[11].div == 3, "triplets");
    gb_encoder(E_K2, -4); OK(P->l[11].len == 12, "KNOB 2: how many steps"); gb_encoder(E_K3, 4); OK(cnt(11) == 5, "KNOB 3: so many hits");
    { int a[5], m = 0, mx = 0, mn = 99; for (k = 0; k < 12; k++) if (P->s[11][k].vel) a[m++] = k; for (i = 0; i < 5; i++) { int d = (a[(i + 1) % 5] - a[i] + 12) % 12; if (d > mx) mx = d; if (d < mn) mn = d; } OK(mx - mn <= 1, "as even as they go"); }
    { St q = P->s[11][2]; (void)q; k = 0; for (i = 0; i < 12; i++) k = k * 2 + (P->s[11][i].vel != 0); gb_encoder(E_K4, 1); u = 0; for (i = 0; i < 12; i++) u = u * 2 + (P->s[11][i].vel != 0); OK(u == (k >> 1 | (k & 1) << 11), "KNOB 4 turns them round"); }
    tap(B_HOME_); gb_encoder(E_SELECT, 3); keyt(WK[13]); OK(cnt(11) == 5, "no step past the end");
    /* pages */
    tap(B_SEL_); i = P->l[11].p[1]; gb_encoder(E_K2, 3); OK(P->l[11].p[1] == i + 6, "SEL: the sound"); gb_encoder(E_SELECT, 1); gb_encoder(E_SELECT, 1); gb_encoder(E_K1, 5); OK(P->g.nr[1] == 58, "SELECT leads on to the LFO, its RATE is the group's");
    tap(B_ARP_); tap(B_ARP_); gb_encoder(E_K2, 5); OK(P->l[11].gh[1] == 10, "ARP twice: the ghosts");
    tap(B_GLO_); i = P->g.tempo; gb_encoder(E_K1, 3); OK(P->g.tempo == i + 3, "GLO: the tempo");
    /* notes and recording */
    gb_encoder(E_PRESET, 1); gb_encoder(E_PRESET, 1); gb_encoder(E_PRESET, 1); tap(B_SEQ_); peak = 0; keyt(WK[3]); go(60); OK(peak > 100000 && cnt(35) == 0, "SEQ: the keys play");
    tap(B_REC_); OK(eng_playing() && gb_recording(), "REC starts to play"); go(400); gb_key(WK[2], 1, 90); go(300); gb_key(WK[2], 0, 0); OK(cnt(35) == 1, "a key while recording is a step"); for (k = 0; k < 16; k++) if (P->s[35][k].vel) OK(P->s[35][k].gate >= 2 && P->s[35][k].prob == 18, "as long as it was held, 90 %");
    tap(B_PLAY_); OK(!eng_playing() && !gb_recording(), "PLAY stops both");
    /* tools */
    tap(B_HOME_); hold(B_EDIT_, 500); keyt(WK[0]); keyt(WK[7]); OK(cnt(35) == 2 && P->l[35].len == 32, "EDIT held: DOUBLE"); keyt(WK[3]); OK(cnt(35) == 1, "UNDO"); keyt(WK[4]); OK(cnt(35) > 1, "RANDOM"); keyt(WK[2]); OK(cnt(35) == 0, "CLEAR"); keyt(WK[1]); OK(cnt(35) == 1, "PASTE"); tap(B_EDIT_);
    hold(B_SEQ_, 500); keyt(WK[3]); OK(P->l[35].mute, "MIX: a white key mutes"); gb_encoder(E_K3, 1); OK(gb_solo == 35, "solo"); gb_encoder(E_K3, -1); tap(B_HOME_);
    hold(B_REC_, 1800); OK(cnt(35) == 0 && !eng_playing(), "REC held clears the lane"); hold(B_EDIT_, 500); keyt(WK[3]); OK(cnt(35) == 1, "and UNDO brings it back"); tap(B_EDIT_);
    /* saved and loaded */
    hold(B_HOME_, 500); tap(B_EDIT_); OK(gb_pat_dirty(&u) >= 0, "a copy is there to be saved"); tap(B_HOME_); tap(B_SAVE_);
    OK(gb_pat_dirty(&u) == 4 && u, "SAVE is urgent");
    { static Pt w; w = *P; memcpy(z[0], gb_pat(4, &n[0], &g), 3800); gb_pat_saved(4, g, 1); gb_init(); go(2300); OK(gb_pat_load(4, z[0], n[0]), "loads"); gb_set_current(4 | 100 << 8); OK(!memcmp(&w.l, &P->l, sizeof w.l) && !memcmp(&w.g, &P->g, sizeof w.g) && cnt(35) == 1 && cnt(11) == 5, "after a power-off all is there"); }
    { static Pt d; int l, bad_ = 0;                     /* the big reset, from the middle of everything */
      hold(B_HOME_, 500); keyt(WK[6]); go(60); keyt(WK[0]); tap(B_HOME_); keyt(WK[3]); tap(B_SAVE_); P->l[9].fx[3] = 12; P->l[20].mute = 1; gb_solo = 7; tap(B_PLAY_); go(700); tap(B_REC_); go(300);
      OK(eng_playing() && gb_recording(), "playing and recording before the reset");
      gb_button(B_SAVE_, 1); go(3500); OK(gb_cur != 0 || eng_playing(), "3.5 s: not everything yet"); go(900); gb_button(B_SAVE_, 0); go(200);
      OK(gb_cur == 0 && !eng_playing() && !gb_recording() && gb_solo == -1, "SAVE 4 s: pattern 1, stopped, no solo");
      for (k = 0; k < 8; k++) { uint32_t q; const void *p; static Pt e; pat_new(&d, k < 4 ? k + 1 : 0); p = gb_pat(k, &q, &g); OK(pat_unpack(&e, p, q), "each one is whole"); for (l = 0; l < NL; l++) { bad_ += e.l[l].fx[3] != 90 || e.l[l].mute; for (i = 0; i < MS; i++) bad_ += e.s[l][i].vel != d.s[l][i].vel; } OK((e.g.used != 0) == (k < 4), "1 to 4 are demos, 5 to 8 empty"); }
      OK(!bad_, "the demos' steps, every LEVEL 90, nothing muted");
      for (k = i = 0; k < 20; k++) { int q = gb_pat_dirty(&u); if (q < 0) break; gb_pat(q, &n[0], &g); gb_pat_saved(q, g, 1); i++; } OK(i == 8, "all eight are written at once"); }
    hold(B_HOME_, 500); for (k = 4; k < 8; k++) { keyt(WK[k]); go(60); OK(gb_cur == k, "an empty one"); for (i = 0; i < NL; i++) if (P->l[i].fx[3] != 90) break; OK(i == NL && !P->g.used, "its mix is 90 all over"); } keyt(WK[0]); go(60); tap(B_HOME_);
    hold(B_SAVE_, 1000); OK(P->l[0].fx[3] == 90, "SAVE 0.9 s: the instrument, 90 too");
    /* REC on every grid: a key a little early or late is the step it is nearest to */
    hold(B_HOME_, 500); keyt(WK[7]); go(60); tap(B_HOME_); tap(B_SEQ_);
    for (i = 1; i <= 8; i++) for (k = 0; k < 6; k++) {
        f32 f; int s, want, t = 0;
        P->l[0].div = (uint8_t)i; P->l[0].len = (uint8_t)(i * 4); for (s = 0; s < MS; s++) P->s[0][s].vel = 0;
        if (!gb_recording()) { if (eng_playing()) tap(B_PLAY_); tap(B_REC_); }
        while (t++ < 5000) { gb_render(lr, 256); ms += 6; s = eng_place(0, &f); if (s == (k * 3 + 1) % (i * 4) && (k & 1 ? f > 0.75f : f > 0.15f && f < 0.4f)) break; }
        want = (s + (k & 1)) % (i * 4); gb_key(5, 1, 100); gb_render(lr, 256); gb_key(5, 0, 0);
        OK(cnt(0) == 1 && P->s[0][want].vel && P->s[0][want].prob == 18, "REC: the nearest step");
    }
    tap(B_PLAY_); tap(B_REC_); { uint32_t e = eng_beat; go(1500); OK(eng_beat > e && gb_recording(), "REC runs on"); } tap(B_REC_); OK(eng_playing() && !gb_recording(), "REC again: only plays"); tap(B_PLAY_);
    hold(B_HOME_, 500); keyt(WK[0]); go(60); tap(B_HOME_);
    tap(B_PLAY_); go(800); hold(B_HOME_, 500); keyt(WK[1]); OK(gb_cur == 0, "while it plays it waits"); go(2500); OK(gb_cur == 1, "for the bar"); tap(B_HOME_); tap(B_PLAY_);
    /* full: never more than fits */
    hold(B_HOME_, 500); keyt(WK[5]); tap(B_HOME_); for (i = 0; i < 64; i++) { hold(B_EDIT_, 440); keyt(WK[4]); keyt(WK[7]); tap(B_EDIT_); gb_encoder(E_ALGO, 1); if (i % 8 == 7) gb_encoder(E_PRESET, 1); } OK(pat_size(P) <= GB_PAT_MAX && pat_pack(z[1], P), "a full pattern still fits");
    printf("full: %u of %u bytes\n", (unsigned)pat_size(P), GB_PAT_MAX);
    srand(1);
    for (i = 0; i < 60000; i++) {
        int r = rand() % 10;
        if (r < 3) gb_encoder(rand() % NENC, rand() % 9 - 4);
        else if (r < 6) gb_key(rand() % 27, rand() & 1, 1 + rand() % 127);
        else if (r < 8) gb_button(rand() % NBTN, rand() & 1);
        else if (r < 9) gb_midi((uint8_t)(128 + rand() % 100), (uint8_t)(rand() % 128), (uint8_t)(rand() % 128));
        if (rand() % 4 == 0) { gb_render(lr, 256); ms += (uint32_t)(rand() % 60); gb_frame(ms); }
        if (i % 50 == 0) { k = gb_pat_dirty(&u); if (k >= 0) { const void *p = gb_pat(k, &n[0], &g); static Pt t; if (!pat_unpack(&t, p, n[0])) { bad++; printf("bad pattern %d\n", i); } gb_pat_saved(k, g, 1); } }
    }
    for (i = 0; i < 27; i++) gb_key(i, 0, 0);
    printf("%d ok, %d failed, 60000 random moves\n", good, bad);
    return bad != 0;
}
