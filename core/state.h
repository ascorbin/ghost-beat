/* Ghost Beat's insides, shared by its files.
 * 64 instruments in 8 groups. Every instrument is a lane of the sequencer with its own grid (from quarters over triplets
 * and quintuplets to 32nds) and its own length, 1 to 32 steps. Every step has its own probability; a new one has 90 %. */
#pragma once
#include "m.h"
#include "gb.h"
enum { NG = 8, NI = 8, NL = 64, MS = 32 };
#define PROB_NEW 18                      /* in 5 % */
#define LEVEL_NEW 90
#define TPB 53760u                       /* ticks a beat: 840 * 64, so that 1 to 8 steps a beat all fall on whole ticks */
typedef struct { uint8_t vel, note, prob, rep, gate, ndg; } St;     /* vel 0: empty. prob 0..20 (x 5 %), rep 1..8, gate GATES[], ndg 1..15 (8: on time) */
enum { L_TO = 9, L_DIV = 14, LSZ = 21 };
typedef struct {
    uint8_t p[4];                        /* TUNE COLOR SHAPE DIRT */
    uint8_t env[4];                      /* ATTACK DECAY SUSTAIN RELEASE */
    uint8_t lfo[2];                      /* DEPTH TO */
    uint8_t fx[4];                       /* ECHO SPACE PAN LEVEL */
    uint8_t div, len;                    /* steps a beat, how many steps */
    uint8_t gh[4];                       /* CHANCE GHOSTS DRIFT LOOSE */
    uint8_t mute;
} Lane;
typedef char lane_size[sizeof(Lane) == LSZ ? 1 : -1];
typedef struct { uint8_t tempo, swing, filter, pump, etime, efb, size, tune, root, scale, used, r, nr[NG], ns[NG]; } Glob;    /* nr, ns: a group's LFO, RATE and SPREAD */
#define GSZ 28
typedef struct { Glob g; Lane l[NL]; St s[NL][MS]; } Pt;
extern Pt gb_buf[2];
extern Pt *volatile P;                   /* the pattern in hand */
extern int gb_cur, gb_bright;
extern volatile int gb_solo;             /* a lane, or -1 */

/* instruments (inst.c) */
enum { O_KICK, O_TOM, O_NOISE, O_FM, O_SAW, O_PULSE, O_CHORD, O_MODAL, O_STRING, O_GRAIN, O_BIT, O_DUST, O_RADIO, O_GHOST, O_VOWEL };
enum { F_OFF, F_LP, F_LP4, F_BP, F_HP };
typedef struct {
    const char *name;
    uint8_t osc, flt, poly, shot, note;  /* shot: a hit that rings out, whatever the step's length */
    f32 a, b, c, nz;                     /* what they mean is the oscillator's */
    f32 fe, res, gain;                   /* the filter's envelope in octaves */
    uint8_t p[4], env[4], lfo[2], fx[4];
} Inst;
extern const Inst INST[NL];
extern const char *const GN[NG];
extern const uint8_t GATES[8];           /* in quarter steps */
extern const uint8_t SCALE_N[8], SCALES[8][12];
int snap(int n);
void lane_new(Lane *l, int i);
void pat_new(Pt *p, int demo);
uint32_t pat_pack(uint8_t *d, const Pt *p);          /* 0: too much */
uint32_t pat_size(const Pt *p);
int pat_unpack(Pt *p, const uint8_t *d, uint32_t n);

/* the sound's side (synth.c) */
void eng_init(void);
void eng_note(int l, int n, int v, int on);
void eng_all_off(void);
void eng_play(int on);
int eng_playing(void);
void eng_seed(uint32_t x);               /* chance from the moment a button goes down */
void eng_next(Pt *p, int i);             /* this pattern from the next bar on (at once if nothing plays); 0 none */
int eng_next_i(void);
int eng_place(int l, f32 *frac);         /* the step a lane is at */
void eng_skip(int l, int s);             /* just recorded: not again at once */
void eng_cap(f32 v);
extern volatile f32 eng_bend, eng_wheel;
extern volatile uint8_t eng_at[NL], eng_hit[NL];     /* each lane's step, and what came of it: 0 nothing there, 1 played, 2 left out */
extern volatile int eng_fill;            /* all that is there comes for certain */
extern volatile uint32_t eng_beat;
f32 echo_beats(int i);
/* the LFO: one field of Perlin noise in two dimensions a group. Along it runs the time, across it lie the group's eight layers
 * (its instruments); SPREAD is how far apart. 0: all eight move as one */
f32 field(int32_t xi, f32 xf, f32 y);              /* -1..1 */
f32 field_y(int g, int layer, f32 spread);
void eng_field(int g, int32_t *xi, f32 *xf);         /* where in it a group is now */
