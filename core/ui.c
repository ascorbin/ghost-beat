/* Ghost Beat's pages and its panel. Nothing moves by itself but the place in the music; every value goes to its new place with ease */
#include "gfx.h"
#include "state.h"

enum { HOME, NOTES, SOUND, ENV, LFO, FX, TIME, GHOSTP, GLO, ROOM, SCALE, SYS, MIXP, TOOLS, PATS, SPLASH };
Pt gb_buf[2] GB_POOL;
Pt *volatile P = gb_buf;
int gb_cur, gb_bright = 100;
volatile int gb_solo = -1;
static uint8_t pk[8][GB_PAT_MAX] GB_POOL;            /* the eight patterns, packed; the one in hand is written there when it is left or saved */
#define U_AT 14                                      /* where a packed one says that it is used */
static uint32_t pkn[8], gen[8], saved[8];
static uint8_t urgent;
static Pt *seen = gb_buf;
static int seen_i;
static int page = SPLASH, sel, act = -1, cur, oct, rec, pick = -1, pat_at;
static f32 splash_t, toast_t;
static char toast[24];
static uint32_t now, last_ms, down, bdown;
static int mst = -1, st_fps, st_pct, st_cores, fbi;
static uint8_t opt[5] = {4, 0, 0, 0, 0};             /* KEY VEL, MAX VOL, CHAN, BEND, WHEEL: the FM-1's, not a pattern's */
#define GR (sel >> 3)
#define L (&P->l[sel])
#define S (&P->s[sel][cur])

/* ---- ease: a value on a spring that never swings over: it starts softly and arrives softly, in a quarter of a second ---- */
typedef struct { f32 x, v; } Ez;
static f32 ez_e, ez_dt;
#define EW 21.0f
static f32 ez(Ez *e, f32 to)
{
    f32 d = e->x - to, q = (e->v + EW * d) * ez_dt;
    e->v = (e->v - EW * q) * ez_e; e->x = to + (d + q) * ez_e;
    if (absf(e->x - to) < 0.002f && absf(e->v) < 0.02f) { e->x = to; e->v = 0; }
    return e->x;
}
static Ez kz[4], gz[NI][MS], nz[MS][5], mz[NL], cz_len;
static int kz_key = -1, gz_key = -1, nz_key = -1, mz_on;
static f32 ezs(Ez *e, f32 to, int snap_) { if (snap_) { e->x = to; e->v = 0; } return ez(e, to); }

void gb_toast(const char *s) { int i; for (i = 0; i < 23 && s[i]; i++) toast[i] = s[i]; toast[i] = 0; toast_t = 1.1f; }
static void tnum(const char *a, int v, const char *b) { char s[24]; g_str(g_num(g_str(s, a), v), b); gb_toast(s); }
static void t2(const char *a, const char *b) { char s[24]; g_str(g_str(s, a), b); gb_toast(s); }
void gb_stats(int fps, int pct, int cores) { st_fps = fps; st_pct = pct; st_cores = cores; }

/* ---- the pattern: this side writes it, the sequencer reads ---- */
static void touched(void) { gen[gb_cur]++; P->g.used = 1; }
static void sync(void)                             /* the sound has gone on to the next pattern: the last one is packed away */
{
    uint32_t n;
    if (P == seen) return;
    n = pat_pack(pk[seen_i], seen);
    if (n) pkn[seen_i] = n;
    seen = P; seen_i = gb_cur; pat_at = gb_cur;
    if (cur >= L->len) cur = 0;
}
#define UNDOS 3
static uint8_t un[UNDOS][GB_PAT_MAX] GB_POOL;
static uint32_t un_len[UNDOS];
static int un_n, un_at, un_pat;
static void keep(void)
{
    if (un_pat != gb_cur) { un_n = 0; un_pat = gb_cur; }
    un_at = (un_at + 1) % UNDOS;
    un_len[un_at] = pat_pack(un[un_at], P);
    if (un_n < UNDOS) un_n++;
}
static void undo(void)
{
    if (!un_n || un_pat != gb_cur || !un_len[un_at] || !pat_unpack(P, un[un_at], un_len[un_at])) { gb_toast("NOTHING TO UNDO"); return; }
    un_at = (un_at + UNDOS - 1) % UNDOS; un_n--;
    touched(); gb_toast("UNDO");
}
static int room(uint32_t n) { if (pat_size(P) + n > GB_PAT_MAX) { gb_toast("PATTERN FULL"); return 0; } return 1; }
static int nsteps(int l) { int k, n = 0; for (k = 0; k < P->l[l].len; k++) n += P->s[l][k].vel != 0; return n; }
static int put(int l, int k, int note, int vel)
{
    St *q = &P->s[l][k];
    if (!q->vel && !room(5)) return 0;
    q->note = (uint8_t)iclamp(note, 0, 127); q->prob = PROB_NEW; q->rep = 1; q->gate = 2; q->ndg = 8;
    q->vel = (uint8_t)iclamp(vel, 1, 127);          /* (last: now it is there) */
    touched();
    return 1;
}
static int near_note(int l, int k)                 /* a new step takes the pitch of the one before it */
{
    int i;
    for (i = 1; i <= k; i++) if (P->s[l][k - i].vel) return P->s[l][k - i].note;
    return INST[l].note;
}
static void pattern(int i)
{
    pat_at = i; sync();
    eng_next(0, 0);
    if (i == gb_cur) return;
    { Pt *o = P == gb_buf ? gb_buf + 1 : gb_buf; if (!pkn[i] || !pat_unpack(o, pk[i], pkn[i])) pat_new(o, 0); eng_next(o, i); }
}
static void choose(int l)
{
    sel = l & 63; cur = imin(cur, L->len - 1);
}

/* ---- the settings pages ---- */
static const char *const NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const DIVN[9] = {"", "1/4", "1/8", "1/8T", "1/16", "1/16Q", "1/16T", "1/16S", "1/32"};
static const char *const TON[6] = {"PITCH", "COLOR", "SHAPE", "LEVEL", "PAN", "CHANCE"};
static const char *const SCN[8] = {"CHROM", "MINOR", "DORIAN", "PENTA", "PHRYG", "WHOLE", "DIMIN", "FOURTH"};
static const char *const ETN[10] = {"1/16", "1/8T", "2/5", "1/8", "3/5", "1/4T", "3/16", "4/5", "1/4", "5/16"};
static const char *const KVN[6] = {"SOFT", "TOUCH", "HARD", "127", "100", "70"}, *const MXV[9] = {"100", "90", "80", "70", "60", "50", "40", "30", "20"};
static const char *const MCH[17] = {"ALL", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"}, *const MBD[3] = {"OFF", "2", "12"}, *const ONF[2] = {"OFF", "ON"};
static const char *const GTN[8] = {"1/4", "1/2", "1", "2", "3", "4", "8", "16"};
static const uint8_t KEYVEL[6] = {0, 0, 0, 127, 100, 70};
typedef struct { const char *n; const char *const *list; int16_t lo, hi, off; } Par;
#define V100(n) {n, 0, 0, 100, 0}
#define PMID(n) {n, 0, 0, 100, -50}
static const Par PG[10][4] = {
    {PMID("TUNE"), V100("COLOR"), V100("SHAPE"), V100("DIRT")},
    {V100("ATTACK"), V100("DECAY"), V100("SUSTAIN"), V100("RELEASE")},
    {V100("RATE"), V100("SPREAD"), V100("DEPTH"), {"TO", TON, 0, 5, 0}},
    {V100("ECHO"), V100("SPACE"), PMID("PAN"), V100("LEVEL")},
    {{"GRID", DIVN, 1, 8, 0}, {"STEPS", 0, 1, MS, 0}, {"HITS", 0, 0, MS, 0}, {"SHIFT", 0, 0, MS, 0}},
    {V100("CHANCE"), V100("GHOSTS"), V100("DRIFT"), V100("LOOSE")},
    {{"TEMPO", 0, 40, 220, 0}, V100("SWING"), PMID("FILTER"), V100("PUMP")},
    {{"ECHO", ETN, 0, 9, 0}, V100("FEEDBK"), V100("SIZE"), PMID("TUNE")},
    {{"ROOT", NOTE, 0, 11, 0}, {"SCALE", SCN, 0, 7, 0}, {"KEY VEL", KVN, 0, 5, 0}, {"MAX VOL", MXV, 0, 8, 0}},
    {{"CHAN", MCH, 0, 16, 0}, {"BEND", MBD, 0, 2, 0}, {"WHEEL", ONF, 0, 1, 0}, V100("BRIGHT")}};
static const char *const PT_[10] = {"SOUND", "ENVELOPE", "LFO", "FX", "TIME", "GHOST", "GLOBAL", "ROOM", "SCALE", "SYSTEM"};
static uint8_t shift_v;                             /* SHIFT turns the steps round; this is how far, for the eye */
static uint8_t *pref(int p, int i)
{
    static uint8_t dummy;
    switch (p) {
    case SOUND: return &L->p[i];
    case ENV: return &L->env[i];
    case LFO: return i == 0 ? &P->g.nr[GR] : i == 1 ? &P->g.ns[GR] : &L->lfo[i - 2];
    case FX: return &L->fx[i];
    case GHOSTP: return &L->gh[i];
    case GLO: return i == 0 ? &P->g.tempo : i == 1 ? &P->g.swing : i == 2 ? &P->g.filter : &P->g.pump;
    case ROOM: return i == 0 ? &P->g.etime : i == 1 ? &P->g.efb : i == 2 ? &P->g.size : &P->g.tune;
    case SCALE: return i == 0 ? &P->g.root : i == 1 ? &P->g.scale : i == 2 ? &opt[0] : &opt[1];
    case SYS: return i < 3 ? &opt[2 + i] : &dummy;
    default: return i == 0 ? &L->div : i == 1 ? &L->len : &shift_v;
    }
}
static int pget(int p, int i) { return p == SYS && i == 3 ? gb_bright : p == TIME && i == 2 ? nsteps(sel) : *pref(p, i); }
static void euclid(int h)                           /* so many hits, as even as they go; the steps that are there keep what they are where they can */
{
    int n = L->len, k, first = 0, off = 0;
    keep();
    for (k = 0; k < n; k++) if (S[0].vel || P->s[sel][k].vel) { first = near_note(sel, k + 1 > n - 1 ? n - 1 : k + 1); break; }
    if (!first) first = INST[sel].note;
    for (k = 0; k < n; k++) if (P->s[sel][k].vel) { off = k; break; }
    for (k = 0; k < n; k++) {
        int j = (k + off) % n, on = h && k * h % n < h;
        if (on && !P->s[sel][j].vel) { if (!put(sel, j, first, 100)) break; }
        if (!on) P->s[sel][j].vel = 0;
    }
    touched();
}
static void rotate(int d)
{
    int n = L->len, k, m = d > 0 ? 1 : n - 1;
    St t[MS];
    for (k = 0; k < n; k++) t[(k + m) % n] = P->s[sel][k];
    for (k = 0; k < n; k++) P->s[sel][k] = t[k];
}
static void pset(int p, int i, int st)
{
    const Par *a = &PG[p - SOUND][i];
    int v = pget(p, i), w = iclamp(v + st * (a->list || a->hi < 40 || a->lo == 40 ? 1 : 2), a->lo, a->hi);
    if (p == TIME && i == 2) { w = iclamp(v + st, 0, L->len); if (w != v) euclid(w); return; }
    if (p == TIME && i == 3) { int n = st > 0 ? st : -st; keep(); while (n--) rotate(st); shift_v = (uint8_t)imod(shift_v + st, L->len); touched(); return; }
    if (p == SYS && i == 3) { gb_bright = w; g_bright(w); return; }
    if (w == v) return;
    if (p == SYS || (p == SCALE && i > 1)) { *pref(p, i) = (uint8_t)w; if (p == SCALE && i == 3) eng_cap((f32)(100 - 10 * w) * 0.01f); if (p == SYS) { eng_bend = eng_wheel = 0; eng_all_off(); } return; }
    if (p < GLO && !room(LSZ)) return;
    *pref(p, i) = (uint8_t)w;
    if (p == TIME) { cur = imin(cur, L->len - 1); shift_v = 0; }
    touched();
}

/* ---- furniture ---- */
static void text(const char *s, int x, int y, int c) { g_text(s, x, y, 1, c, 0); }
static char *nname(char *d, int n) { return g_num(g_str(d, NOTE[imod(n, 12)]), n / 12 - 1); }
static void header(const char *title)
{
    char s[24], *e;
    int x = 3 + g_inv(GN[GR], 3, 5, 1, BLUE, 0) + 5;
    text(INST[sel].name, x, 5, LIT);
    if (title) g_inv(title, 237, 5, 1, MID, 2);
    else {
        e = g_str(g_num(g_str(s, "P"), gb_cur + 1), " "); g_num(e, P->g.tempo);
        g_text(s, 236, 5, 1, BLUE, 2);
        x = 236 - g_tw(s, 1) - 8;
        if (rec) g_inv("REC", x, 5, 1, LIT, 2); else if (eng_fill) g_inv("FILL", x, 5, 1, LIT, 2);
    }
    g_h(0, 16, 240, MID);
}
/* the four knobs. The numbers run with the bars */
static void knob(int i, const char *n, const char *v, f32 u, f32 mid)      /* u 0..1; mid: where the bar begins */
{
    int x = 4 + 59 * i, a = (int)(sat(minf(u, mid)) * 51 + 0.5f), b = (int)(sat(maxf(u, mid)) * 51 + 0.5f), w;
    f32 z = 2;
    if (act == i) g_inv(n, x, 194, 1, BLUE, 0); else text(n, x, 194, MID);
    w = g_tw(v, 2); if (w > 54) z = 1.5f;
    g_text(v, x, z < 2 ? 208 : 206, z, LIT, 0);
    g_h(x, 230, 52, DIM);
    if (u >= 0) { g_fill(x + a, 229, imax(1, b - a), 3, BLUE); g_v(x + (mid > 0 && u < mid ? a : b), 226, 9, LIT); }
}
static void knobs4(const Par *a, int key, int (*get)(int))
{
    int i, snap_ = key != kz_key;
    kz_key = key;
    for (i = 0; i < 4; i++) {
        char s[14], *e = s;
        const char *q = s;
        int v = get(i);
        f32 x = ezs(&kz[i], (f32)v, snap_), r = (f32)(a[i].hi - a[i].lo);
        if (a[i].list) q = a[i].list[iclamp(v, a[i].lo, a[i].hi)];
        else { int w = ifloor(x + 0.5f) + a[i].off; if (w > 0 && a[i].off) *e++ = '+'; g_num(e, w); }
        knob(i, a[i].n, q, (x - (f32)a[i].lo) / r, a[i].off ? 0.5f : 0);
    }
}
static int get_set(int i) { return pget(page, i); }
/* a list of words, the one that counts inverted */
static void words(const char *const *l, int n, int on, int x, int y, int dy) { int i; for (i = 0; i < n; i++) if (i == on) g_inv(l[i], x, y + i * dy, 1, BLUE, 0); else text(l[i], x + 2, y + i * dy, MID); }
static void frame(int x, int y, int w, int h, int nx, int ny)        /* a field with a grid of points and marks at its corners */
{
    int i;
    for (i = 1; i < ny; i++) g_dots(x, y + h * i / ny, w, 4, DIM);
    for (i = 1; i < nx; i++) { int j, X = x + w * i / nx; for (j = y; j < y + h; j += 4) g_fill(X, j, 1, 1, DIM); }
    g_h(x, y, 7, MID); g_v(x, y, 7, MID); g_h(x + w - 6, y, 7, MID); g_v(x + w, y, 7, MID);
    g_h(x, y + h, 7, MID); g_v(x, y + h - 6, 7, MID); g_h(x + w - 6, y + h, 7, MID); g_v(x + w, y + h - 6, 7, MID);
}

/* ---- HOME: a group's eight lanes, a bar each, every one on its own grid ---- */
static int first_of(int l) { int per = 4 * P->l[l].div, b = cur / (4 * L->div) * per; return b < P->l[l].len ? b : 0; }
static int get_step(int i) { const St *q = S; return i == 0 ? q->note : i == 1 ? q->vel : i == 2 ? q->prob * 5 : q->rep; }
static void step_knobs(int home)
{
    static const Par A[4] = {{"NOTE", 0, 0, 127, 0}, {"VELO", 0, 1, 127, 0}, {"PROB", 0, 0, 100, 0}, {"REPEAT", 0, 1, 8, 0}}, B[4] = {{"NOTE", 0, 0, 127, 0}, {"GATE", GTN, 0, 7, 0}, {"PROB", 0, 0, 100, 0}, {"NUDGE", 0, 1, 15, -8}};
    const Par *a = home ? A : B;
    int i, key = 100 + home, snap_ = kz_key != key, on = S->vel != 0;
    kz_key = key;
    for (i = 0; i < 4; i++) {
        int v = home ? get_step(i) : i == 0 ? S->note : i == 1 ? S->gate : i == 2 ? S->prob * 5 : S->ndg, w;
        f32 x = ezs(&kz[i], (f32)v, snap_);
        char s[14], *e = s;
        if (!on) { knob(i, a[i].n, "ALL", -1, 0); continue; }
        w = ifloor(x + 0.5f);
        if (i == 0) nname(s, w);
        else if (a[i].list) g_str(s, a[i].list[v]);
        else { w += a[i].off; if (w > 0 && a[i].off) *e++ = '+'; if (home && i == 3) *e++ = 'X'; e = g_num(e, w); if (i == 2) g_str(e, "%"); }
        knob(i, a[i].n, s, (x - (f32)a[i].lo) / (f32)(a[i].hi - a[i].lo), a[i].off ? 0.5f : 0);
    }
}
#define GX 53
#define GW 185
static void home(void)
{
    int r, k, snap_ = gz_key != (GR | gb_cur << 4);
    gz_key = GR | gb_cur << 4;
    header(0);
    for (k = 0; k < 4; k++) g_v(GX + GW * k / 4 - 1, 17, 4, MID);
    for (r = 0; r < NI; r++) {
        int l = GR * 8 + r, y = 22 + r * 20, me = l == sel, d = P->l[l].div, per = 4 * d, f0 = first_of(l), n = P->l[l].len, q = P->l[l].mute || (gb_solo >= 0 && gb_solo != l);
        char s[12];
        if (me) g_inv(INST[l].name, 3, y + 1, 1, LIT, 0); else text(INST[l].name, 5, y + 1, q ? DIM : BLUE);
        if (q) g_h(3, y + 4, 42, me ? BG : MID);
        g_num(g_str(g_str(s, DIVN[d]), " "), n); text(s, 5, y + 11, MID);
        for (k = 0; k < MS; k++) {                 /* (also the ones not shown: they arrive all the same) */
            const St *t = &P->s[l][k];
            f32 pr = ezs(&gz[r][k], t->vel ? (f32)t->prob * 0.05f : 0, snap_);
            int i = k - f0, x, w, h, on = t->vel && k < n, at = eng_playing() && eng_at[l] == k, j;
            if (i < 0 || i >= per || k >= n) continue;
            x = GX + GW * i / per; w = GX + GW * (i + 1) / per - x - 1;
            if (!on) {
                if (at) g_fill(x, y + 1, w, 15, DIM);
                else if (i % d) g_fill(x + w / 2, y + 7, 1, 3, DIM);
                else g_fill(x + w / 2, y + 5, 1, 7, MID);
            } else if (at && eng_hit[l] == 1 && !q) g_fill(x, y + 1, w, 15, LIT);
            else {
                h = (int)(pr * 13 + 0.5f);
                g_box(x, y + 1, w, 15, at ? LIT : q ? DIM : t->vel > 88 ? BLUE : MID);
                if (!at) g_fill(x + 1, y + 15 - h, w - 2, h, q ? DIM : t->vel > 88 ? BLUE : MID);
                for (j = 1; j < t->rep; j++) if (w > t->rep + 1) g_v(x + w * j / t->rep, y + 1, 15, BG); else g_h(x, y + 1 + 15 * j / t->rep, w, BG);
            }
            if (me && k == cur) g_box(x - 2, y - 1, w + 4, 19, LIT);
        }
        if (n - f0 < per) { int x = GX + GW * (n - f0) / per; g_v(x, y + 1, 15, MID); }
    }
    step_knobs(1);
}

/* ---- SEQ: one lane, all its steps ---- */
static int span(int *lo)
{
    int k, mn = 127, mx = 0;
    for (k = 0; k < L->len; k++) if (P->s[sel][k].vel) { mn = imin(mn, P->s[sel][k].note); mx = imax(mx, P->s[sel][k].note); }
    if (mn > mx) mn = mx = INST[sel].note;
    if (mx - mn < 12) { int c = (mx + mn) / 2; mn = c - 6; mx = c + 6; }
    *lo = mn;
    return mx - mn;
}
static void notes(void)
{
    int k, n = L->len, d = L->div, lo, sp = span(&lo), snap_ = nz_key != 1, c;
    f32 w = 208.0f / (f32)n, l0, ls;
    static Ez zl, zs;
    char s[24];
    nz_key = 1;
    l0 = ezs(&zl, (f32)lo, snap_); ls = ezs(&zs, (f32)sp, snap_);
    header("STEPS");
    text("NOTE", 2, 26, MID); text("PROB", 2, 106, MID); text("VELO", 2, 158, MID);
    nname(s, lo + sp); text(s, 2, 38, MID); nname(s, lo); text(s, 2, 90, MID);
    g_num(g_str(g_num(s, cur + 1), "/"), n); g_inv(s, 236, 22, 1, MID, 2);
    for (c = 0; c < 128; c += 12) { f32 y = 96 - ((f32)c - l0) / ls * 68; if (y > 26 && y < 98) g_dots(30, (int)y, 208, 4, DIM); }
    g_h(30, 100, 208, DIM); g_h(30, 150, 208, DIM); g_h(30, 182, 208, DIM); g_dots(30, 150 - 40, 208, 4, DIM);
    for (k = 0; k < n; k++) {
        const St *t = &P->s[sel][k];
        int on = t->vel != 0, at = eng_playing() && eng_at[sel] == k, x = 30 + (int)((f32)k * w), x1 = 30 + (int)((f32)(k + 1) * w), W_ = imax(2, x1 - x - 1), y, h, col = at ? LIT : t->vel > 88 ? BLUE : MID;
        f32 no = ezs(&nz[k][0], on || snap_ ? (f32)t->note : nz[k][0].x, snap_ || !nz[k][3].x), pr = ezs(&nz[k][1], on ? (f32)t->prob * 0.05f : 0, snap_), ve = ezs(&nz[k][2], on ? (f32)t->vel / 127 : 0, snap_), ga, nd;
        ezs(&nz[k][3], on ? 1.0f : 0.0f, 1);
        ga = ez(&nz[k][4], (f32)GATES[t->gate] * 0.25f); nd = ((f32)t->ndg - 8) / 16 * w;
        g_v(x, k % d ? 98 : 94, k % d ? 3 : 7, k % d ? DIM : MID);
        if (at) { g_fill(x, 20, W_, 5, LIT); if (!on) g_v(x + W_ / 2, 30, 66, DIM); }
        if (k == cur) { g_box(x - 1, 102, W_ + 2, 82, LIT); }
        if (!on) { g_h(x + 1, 149, W_ - 1, DIM); if (pr < 0.02f) continue; }
        h = (int)(pr * 44 + 0.5f); g_box(x + 1, 105, imax(1, W_ - 2), 45, DIM); g_fill(x + 1, 150 - h, imax(1, W_ - 2), h, at && eng_hit[sel] == 2 ? DIM : col);
        h = (int)(ve * 24); g_v(x + W_ / 2, 182 - h, h, col); g_h(x + W_ / 2 - 1, 182 - h, 3, col);
        if (!on) continue;
        y = 96 - (int)((no - l0) / ls * 68 + 0.5f);
        { int a = x + (int)nd, b = imin(237, a + imax(2, (int)(ga * w) - 1)), j; a = imax(30, a); g_fill(a, y - 1, b - a, 3, k == cur ? LIT : col); g_v(a, y - 4, 9, k == cur ? LIT : col); for (j = 1; j < t->rep; j++) g_v(a + (int)(w * (f32)j / (f32)t->rep), y - 4, 9, col); }
    }
    step_knobs(0);
}

/* ---- the drawings of the settings ---- */
static f32 kv(int i) { return kz[i].x; }
#define FX0 8
#define FY0 24
static void d_sound(void)
{
    static const char *const ON_[15] = {"FALLING SINE", "TWO SINES", "NOISE", "FM", "SAWS", "PULSE", "CHORD", "FIVE TONES", "STRING", "GRAINS", "DIGITAL", "DUST", "RADIO", "GHOST", "VOWEL"}, *const FN_[5] = {"NONE", "LOW", "LOW 24", "BAND", "HIGH"};
    static const f32 dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    const Inst *q = &INST[sel];
    V2 p[4];
    int i, x = 84, y = 103, j;
    char s[8];
    for (j = 1; j < 5; j++) { f32 r = (f32)j * 18; for (i = 0; i < 4; i++) g_line((f32)x + dx[i] * r, (f32)y + dy[i] * r, (f32)x + dx[(i + 1) & 3] * r, (f32)y + dy[(i + 1) & 3] * r, DIM); }
    g_v(x, y - 72, 145, DIM); g_h(x - 72, y, 145, DIM);
    for (i = 0; i < 4; i++) { f32 r = kv(i) * 0.72f; p[i].x = (f32)x + dx[i] * r; p[i].y = (f32)y + dy[i] * r; }
    g_poly(p, 4, 1, LIT);
    for (i = 0; i < 4; i++) g_fill((int)p[i].x - 2, (int)p[i].y - 2, 5, 5, act == i ? LIT : BLUE);
    text("SOURCE", 166, 26, MID); g_text(ON_[q->osc], 236, 38, 1, LIT, 2); text("FILTER", 166, 62, MID); g_text(FN_[q->flt], 236, 74, 1, LIT, 2);
    text("BASE", 166, 98, MID); nname(s, q->note); g_text(s, 236, 110, 1, LIT, 2);
    text("VOICES", 166, 134, MID); g_num(s, q->poly); g_text(s, 236, 146, 1, LIT, 2);
    for (i = 0; i < 4; i++) g_h(166, 54 + i * 36, 71, DIM);
    g_num(s, sel + 1); g_text(s, 166, 170, 1, BLUE, 0); text("OF 64", 184, 170, MID);
}
static void d_env(void)
{
    f32 a = kv(0) * 0.0025f, d = 0.03f + kv(1) * 0.003f, s = kv(2) * 0.01f, r = 0.03f + kv(3) * 0.003f, x;
    V2 p[40];
    int i, n = 0;
    frame(FX0, FY0, 224, 152, 8, 4);
#define PXY(X, Y) (p[n].x = FX0 + (X) * 224, p[n].y = FY0 + 152 - (Y) * 148, n++)
    PXY(0, 0); PXY(a, 1);
    for (i = 1; i < 14; i++) { x = (f32)i / 13; PXY(a + d * x, s * s + (1 - s * s) * (exp2x(-6 * x) - 0.0156f * x)); }
    x = a + d + 0.12f; PXY(x, s * s);
    for (i = 1; i < 14; i++) { f32 u = (f32)i / 13; PXY(minf(1, x + r * u), s * s * (exp2x(-6 * u) - 0.0156f * u)); }
    g_poly(p, n, 0, LIT);
    for (i = 0; i < 3; i++) { x = i == 0 ? a : i == 1 ? a + d : a + d + 0.12f; g_dots(FX0 + (int)(x * 224), FY0, 1, 1, MID); g_line(FX0 + x * 224, FY0 + 2, FX0 + x * 224, FY0 + 152, DIM); }
    if (INST[sel].shot) g_text("RINGS OUT", 230, FY0 + 6, 1, MID, 2); else g_text("HELD BY GATE", 230, FY0 + 6, 1, MID, 2);
}
static void d_lfo(void)                             /* the group's field of noise: eight layers of it, one an instrument, over eight cells of time */
{
    V2 p[50];
    int i, k, c;
    int32_t xi;
    f32 xf, sp = kv(1) * 0.01f, dp = kv(2) * 0.01f;
    eng_field(GR, &xi, &xf);
    for (k = 0; k < 8; k++) {
        int l = GR * 8 + k, me = l == sel, y = 33 + k * 20;
        f32 h = 3 + 14 * (me ? dp : (f32)P->l[l].lfo[0] * 0.01f), fy = field_y(GR, k, sp);
        g_dots(FX0, y, 150, 4, DIM);
        for (i = 0; i < 50; i++) { f32 x = (f32)i * (8.0f / 49.0f); c = imin((int)x, 7); p[i].x = FX0 + (f32)i * 3.06f; p[i].y = (f32)y - h * field((xi & ~7) + c, x - (f32)c, fy); }
        g_poly(p, 50, 0, me ? LIT : P->l[l].lfo[0] ? BLUE : MID);
        if (me || P->l[l].lfo[0]) { f32 x = (f32)(xi & 7) + xf; int X = FX0 + (int)(x * 18.74f), Y = y - (int)(h * field(xi, xf, fy)); g_fill(X - 1, Y - 2, 3, 5, LIT); }
    }
    { int X = FX0 + (int)(((f32)(xi & 7) + xf) * 18.74f); for (i = 24; i < 184; i += 3) g_fill(X, i, 1, 1, MID); }
    words(TON, 6, L->lfo[1], 176, 26, 13);
    g_h(176, 108, 61, DIM); text("PERLIN", 178, 116, BLUE); text("8 LAYERS", 178, 128, MID); text("RATE AND", 178, 146, MID); text("SPREAD:", 178, 157, MID); text(GN[GR], 178, 168, BLUE);
}
static void d_fx(void)
{
    int i, b = FY0 + 150;
    f32 e = kv(0) * 0.01f, s = kv(1) * 0.01f, pn = kv(2) * 0.01f, v = kv(3) * 0.01f, h = v * 118;
    V2 p[4];
    frame(FX0, FY0, 148, 152, 4, 4);
    g_v(FX0 + 8, b - (int)h, (int)h, LIT); g_v(FX0 + 9, b - (int)h, (int)h, LIT); g_h(FX0 + 4, b - (int)h, 10, LIT);
    for (i = 1; i < 7; i++) { int q = (int)(h * e * exp2x(-(f32)(i - 1) * (1.6f - (f32)P->g.efb * 0.013f))), x = FX0 + 8 + i * 22; if (q > 0) { g_v(x, b - q, q, BLUE); g_h(x - 2, b - q, 5, BLUE); } }
    p[0].x = FX0 + 9; p[0].y = (f32)b - h * s; p[1].x = FX0 + 9 + (30 + 108 * (f32)P->g.size * 0.01f); p[1].y = (f32)b; g_poly(p, 2, 0, MID);
    text("LEFT", 170, 26, MID); g_text("RIGHT", 236, 26, 1, MID, 2);
    g_h(170, 46, 67, DIM); g_v(203, 42, 9, DIM); g_fill(170 + (int)(pn * 64), 40, 3, 13, LIT);
    text("ECHO", 170, 70, MID); g_text(ETN[P->g.etime], 236, 70, 1, LIT, 2);
    text("SPACE", 170, 86, MID); { char q[8]; g_num(q, P->g.size); g_text(q, 236, 86, 1, LIT, 2); }
    g_h(170, 80, 67, DIM); g_h(170, 96, 67, DIM);
}
static void d_time(void)                            /* the lane as a round: the hits joined */
{
    int k, n = L->len, d = L->div, px = 0, py = 0, fx = 0, fy = 0, h = 0, snap_ = kz_key != TIME;
    f32 len = maxf(1, ezs(&cz_len, (f32)n, snap_ || cz_len.x < 1));
    char s[24], *e;
    g_ring(82, 103, 72, DIM); g_ring(82, 103, 60, DIM);
    for (k = 0; k < n; k++) if (P->s[sel][k].vel) {
        f32 a = (f32)k / len - 0.25f; int x = (int)(82 + 66 * sint(a + 0.25f) + 0.5f), y = (int)(103 + 66 * sint(a) + 0.5f);
        if (h) g_line((f32)px, (f32)py, (f32)x, (f32)y, BLUE); else { fx = x; fy = y; }
        px = x; py = y; h++;
    }
    if (h > 1) g_line((f32)px, (f32)py, (f32)fx, (f32)fy, BLUE);
    for (k = 0; k < n; k++) {
        f32 a = (f32)k / len - 0.25f; int x = (int)(82 + 66 * sint(a + 0.25f) + 0.5f), y = (int)(103 + 66 * sint(a) + 0.5f), on = P->s[sel][k].vel != 0, at = eng_playing() && eng_at[sel] == k;
        if (at) g_fill(x - 4, y - 4, 9, 9, LIT);
        else if (on) { g_fill(x - 3, y - 3, 7, 7, BG); g_box(x - 3, y - 3, 7, 7, LIT); g_fill(x - 1, y - 1, 3, 3, LIT); }
        else g_fill(x - (k % d ? 0 : 1), y - (k % d ? 0 : 1), k % d ? 2 : 3, k % d ? 2 : 3, k % d ? MID : BLUE);
        if (k == cur) g_box(x - 6, y - 6, 13, 13, LIT);
    }
    g_num(s, n); g_text(s, 83, 90, 3, LIT, 1); g_text("STEPS", 83, 118, 1, MID, 1);
    words(DIVN + 1, 8, d - 1, 182, 26, 13);
    g_h(182, 132, 55, DIM);
    k = n * 10 / d; text("LOOP", 184, 140, MID); e = g_num(s, k / 10); if (k % 10) { *e++ = '.'; e = g_num(e, k % 10); } g_text(s, 184, 151, 1.5f, LIT, 0); text(k == 10 ? "BEAT" : "BEATS", 184, 167, MID);
}
static void d_ghost(void)                           /* every step as likely as it now is, the ghosts between them, and how far it may stray */
{
    int k, n = L->len;
    f32 w = 224.0f / (f32)n, ch = kv(0) * 0.01f, gh = kv(1) * 0.005f, dr = kv(2) * 0.01f, lo = kv(3) * 0.0045f;
    frame(FX0, FY0, 224, 152, 0, 4);
    for (k = 0; k < n; k++) {
        const St *t = &P->s[sel][k];
        int x = FX0 + (int)((f32)k * w) + 1, W_ = imax(2, (int)w - 2), h = (int)((t->vel ? (f32)t->prob * 0.05f * ch : gh) * 128), at = eng_playing() && eng_at[sel] == k, b = FY0 + 151;
        if (t->vel) { g_box(x, b - 128, W_, 129, DIM); g_fill(x, b - h, W_, h, at && eng_hit[sel] == 1 ? LIT : BLUE); } else if (h > 0) g_box(x, b - h, W_, h, at && eng_hit[sel] == 1 ? LIT : MID);
        else g_h(x, b - 1, W_, at ? LIT : DIM);
        if (t->vel) { if (lo > 0.004f) g_h(x, b - h - 5, (int)(w * (0.1f + lo * 2)), LIT); if (dr > 0.01f) g_v(x + W_ / 2, b - h - 5 - (int)(dr * 11), (int)(dr * 22) + 1, LIT); }
    }
}
static void d_glo(void)
{
    V2 p[60];
    int i;
    f32 f = kv(2) * 0.02f - 1, pu = kv(3) * 0.01f, sw = kv(1) * 0.005f;
    char s[8];
    frame(FX0, FY0, 224, 70, 8, 2);
    for (i = 0; i < 57; i++) { f32 x = (f32)i / 56, y = 0.8f; if (f < -0.03f) { f32 c = 1.02f + f; y = 0.8f / (1 + exp2x((x - c) * 24)); } else if (f > 0.03f) y = 0.8f / (1 + exp2x((f - x) * 24)); p[i].x = FX0 + x * 224; p[i].y = FY0 + 70 - y * 70; }
    g_poly(p, 57, 0, LIT); text("FILTER", FX0 + 4, FY0 + 5, MID);
    frame(FX0, 104, 104, 72, 4, 2);
    for (i = 0; i < 41; i++) { f32 x = (f32)i / 40; p[i].x = FX0 + x * 104; p[i].y = 176 - 60 * (1 - pu * exp2x(-4.4f * fr(x * 2 - 0.0001f * (f32)(i == 40)))); }
    g_poly(p, 41, 0, BLUE); text("PUMP", FX0 + 4, 166, MID);
    g_num(s, ifloor(kv(0) + 0.5f)); g_text(s, 236, 106, 4, LIT, 2); text("BPM", 128, 106, MID);
    for (i = 0; i < 8; i++) { int x = 128 + (int)(((f32)i + (i & 1 ? sw : 0)) * 13.6f); g_v(x, i & 1 ? 152 : 146, i & 1 ? 18 : 24, i & 1 ? BLUE : MID); }
    g_h(128, 176, 109, DIM); text("SWING", 128, 134, MID);
}
static void d_room(void)
{
    int i, b = FY0 + 150;
    static Ez zt;
    f32 bt = ezs(&zt, echo_beats(P->g.etime), kz_key != ROOM), fb = kv(1) * 0.0088f, sz = kv(2) * 0.01f, v = 1;
    frame(FX0, FY0, 160, 152, 4, 4);
    g_fill(FX0 + 1, b - 130, 2, 130, LIT);
    for (i = 1; i < 16; i++) { f32 x = (f32)i * bt * 40; int h; v = i == 1 ? 0.8f : v * fb; h = (int)(v * 130); if (x > 158 || h < 1) break; g_v(FX0 + 1 + (int)x, b - h, h, BLUE); g_h(FX0 - 1 + (int)x, b - h, 5, BLUE); }
    g_line(FX0 + 2, (f32)b - 90, FX0 + 2 + 30 + 126 * sz, (f32)b, MID);
    text("4 BEATS", FX0 + 112, FY0 + 6, MID);
    words(ETN, 10, P->g.etime, 190, 26, 15);
}
static int is_black(int n) { return 0x54A >> imod(n, 12) & 1; }
static void d_scale(void)
{
    int n, w, pass, s = P->g.scale & 7, j;
    for (pass = 0; pass < 2; pass++) for (n = w = 0; n < 12; n++) {
        int on = 0, root = n == P->g.root, x;
        for (j = 0; j < SCALE_N[s]; j++) on |= imod(n - P->g.root, 12) == SCALES[s][j];
        if (!is_black(n)) { if (!pass) { x = FX0 + w * 22; g_box(x, 30, 21, 130, MID); if (on) g_fill(x + 2, 122, 17, 36, root ? LIT : BLUE); g_text(NOTE[n], x + 11, 166, 1, on ? LIT : DIM, 1); } w++; }
        else if (pass) { x = FX0 + w * 22 - 7; g_fill(x, 30, 13, 78, BG); g_box(x, 30, 13, 78, MID); if (on) g_fill(x + 2, 76, 9, 30, root ? LIT : BLUE); }
    }
    words(SCN, 8, s, 180, 30, 16);
}
static uint32_t m_at[16];
static int m_n = -1, m_v;
static void d_sys(void)
{
    int i;
    char s[12];
    text("MIDI IN", FX0, 28, MID);
    for (i = 0; i < 16; i++) { int x = FX0 + (i & 7) * 28, y = 42 + (i >> 3) * 28, on = m_at[i] && now - m_at[i] < 300u, me = !opt[2] || opt[2] == i + 1; g_num(s, i + 1); if (on) { g_fill(x, y, 25, 24, LIT); g_text(s, x + 13, y + 9, 1, BG, 1); } else { g_box(x, y, 25, 24, me ? BLUE : DIM); g_text(s, x + 13, y + 9, 1, me ? BLUE : DIM, 1); } }
    text("LAST NOTE", FX0, 110, MID); if (m_n >= 0) nname(s, m_n); else g_str(s, "-"); text(s, 80, 110, LIT); if (m_n >= 0) { g_num(s, m_v); text(s, 110, 110, BLUE); }
    text("SOUND", FX0, 126, MID); g_str(g_num(s, st_pct), "%"); text(s, 80, 126, LIT);
    text("PICTURE", FX0, 142, MID); g_str(g_num(s, st_fps), " A SEC"); text(s, 80, 142, LIT);
    text("CORES", FX0, 158, MID); g_num(s, st_cores); text(s, 80, 158, LIT);
    text("GHOST BEAT", 160, 126, BLUE); text(GB_SHOWN, 160, 142, MID); text("OWI MAHN", 160, 158, MID);
    for (i = 0; i < 4; i++) g_h(FX0, 120 + i * 16, 224, DIM);
}
static void settings(void)
{
    static void (*const D[10])(void) = {d_sound, d_env, d_lfo, d_fx, d_time, d_ghost, d_glo, d_room, d_scale, d_sys};
    Par t[4];
    int i;
    header(PT_[page - SOUND]);
    for (i = 0; i < 4; i++) t[i] = PG[page - SOUND][i];
    if (page == TIME) t[2].hi = t[3].hi = L->len;
    i = kz_key; knobs4(t, page, get_set);
    if (i != page) { kz_key = i; D[page - SOUND](); kz_key = page; } else D[page - SOUND]();
}

/* ---- SEQ held: all 64 ---- */
static int get_mix(int i) { return i == 0 ? sel + 1 : i == 1 ? L->mute : i == 2 ? gb_solo == sel : L->fx[3]; }
static void mixer(void)
{
    static const Par A[4] = {{"LANE", 0, 1, 64, 0}, {"MUTE", ONF, 0, 1, 0}, {"SOLO", ONF, 0, 1, 0}, V100("LEVEL")};
    int l;
    header("MIX");
    for (l = 0; l < NL; l++) {
        int x = 48 + (l & 7) * 24, y = 21 + (l >> 3) * 20, q = P->l[l].mute || (gb_solo >= 0 && gb_solo != l), n = nsteps(l), on = eng_playing() && n && eng_hit[l] == 1 && P->s[l][eng_at[l] & 31].vel && !q, w;
        f32 v = ezs(&mz[l], (f32)P->l[l].fx[3] * 0.01f, !mz_on);
        if (!(l & 7)) { if (l >> 3 == GR) g_inv(GN[l >> 3], 3, y + 5, 1, BLUE, 0); else text(GN[l >> 3], 5, y + 5, MID); }
        w = (int)(v * 19 + 0.5f);
        if (on) g_fill(x, y, 21, 17, LIT);
        else { g_box(x, y, 21, 17, n ? (q ? DIM : BLUE) : DIM); if (!q) g_fill(x + 1, y + 12, w, 4, n ? BLUE : DIM); if (q) g_line((f32)x, (f32)y + 16, (f32)x + 20, (f32)y, MID); }
        if (n && !q) { char s[4]; g_num(s, n); g_text(s, x + 11, y + 3, 1, on ? BG : BLUE, 1); }
        if (l == sel) g_box(x - 2, y - 2, 25, 21, LIT);
    }
    mz_on = 1;
    knobs4(A, MIXP, get_mix);
}
/* ---- EDIT held ---- */
static const char *const TOOL[8] = {"COPY", "PASTE", "CLEAR", "UNDO", "RANDOM", "REVERSE", "HUMAN", "DOUBLE"};
static const char *const TOOLT[8] = {"THIS LANE", "ONTO THIS LANE", "ALL ITS STEPS", "3 STEPS BACK", "NEW STEPS", "BACK TO FRONT", "LOOSER HITS", "TWICE AS LONG"};
static void tools(void)
{
    int i;
    char s[4];
    header("EDIT");
    for (i = 0; i < 8; i++) {
        int y = 24 + i * 25, c = pick == i ? BG : LIT;
        if (pick == i) g_fill(3, y, 234, 22, BLUE); else g_h(3, y + 23, 234, DIM);
        g_num(s, i + 1); g_text(s, 9, y + 8, 1, pick == i ? BG : MID, 0);
        g_text(TOOL[i], 26, y + 4, 2, c, 0); g_text(TOOLT[i], 232, y + 8, 1, pick == i ? BG : MID, 2);
    }
    g_text("WHITE KEYS 1-8", 120, 229, 1, MID, 1);
}
/* ---- HOME held: the eight patterns ---- */
static int get_pat(int i) { return pget(GLO, i); }
static void patterns(void)
{
    int i, nx = eng_next_i();
    char s[16];
    header("PATTERNS");
    for (i = 0; i < 8; i++) {
        int x = 4 + (i & 3) * 59, y = 24 + (i >> 2) * 80, me = i == gb_cur, used, tempo, steps, k, c;
        const uint8_t *d = pk[i];
        if (me) { used = P->g.used; tempo = P->g.tempo; for (steps = k = 0; k < NL; k++) steps += nsteps(k); }
        else { used = pkn[i] ? d[U_AT] : 0; tempo = d[4]; steps = d[4 + GSZ + 8] | d[4 + GSZ + 9] << 8; }
        c = me ? BG : used ? LIT : MID;
        if (me) g_fill(x, y, 55, 74, BLUE); else g_box(x, y, 55, 74, nx == i ? LIT : used ? BLUE : DIM);
        if (i == pat_at) g_box(x - 2, y - 2, 59, 78, LIT);
        g_num(s, i + 1); g_text(s, x + 6, y + 7, 4, c, 0);
        if (used) { g_num(s, tempo); g_text(s, x + 50, y + 7, 1, c, 2); g_str(g_num(s, steps), " ST"); g_text(s, x + 6, y + 46, 1, c, 0); g_text(used & 2 ? "DEMO" : "OWN", x + 6, y + 59, 1, c, 0); }
        else g_text("EMPTY", x + 6, y + 59, 1, c, 0);
        if (nx == i) g_text("NEXT", x + 50, y + 46, 1, LIT, 2);
    }
    knobs4(PG[GLO - SOUND], GLO, get_pat);
}
static void splash(void)
{
    frame(20, 40, 200, 150, 8, 6);
    g_text("GHOST", 120, 91, 2.5f, LIT, 1);
    g_fill(83, 117, 72, 24, BLUE); g_text("BEAT", 119, 121, 2.5f, BG, 1);
    g_text("FM-1", 24, 204, 1, MID, 0); g_text(GB_SHOWN, 120, 204, 1, MID, 1); g_text("OWI MAHN", 217, 204, 1, MID, 2);
}

const uint16_t *gb_frame(uint32_t ms)
{
    uint32_t dms = ms - last_ms;
    f32 dt = (f32)(dms > 100u ? 100u : dms) * 0.001f;
    static int was;
    last_ms = ms;
    ez_dt = dt; ez_e = exp2x(-1.44269504f * EW * dt);
    sync();
    gb_input(ms);
    if (was && !eng_playing()) rec = 0;
    was = eng_playing();
    toast_t -= dt;
    fbi ^= 1; g_target(fbi); g_clear();
    if (page != MIXP) mz_on = 0;
    if (page != HOME) gz_key = -1;
    if (page != NOTES) nz_key = -1;
    if (page == SPLASH) { splash_t += dt; splash(); if (splash_t > 2.0f) page = HOME; }
    else if (page == HOME) home();
    else if (page == NOTES) notes();
    else if (page <= SYS) settings();
    else if (page == MIXP) mixer();
    else if (page == TOOLS) tools();
    else patterns();
    if (toast_t > 0) { int w = imax(g_tw(toast, 2), 40); f32 u = w > 210 ? 1.5f : 2; w = g_tw(toast, u); g_fill(120 - w / 2 - 12, 88, w + 24, 33, BG); g_fill(120 - w / 2 - 9, 91, w + 18, 27, LIT); g_text(toast, 121, u < 2 ? 100 : 98, u, BG, 1); }
    return gb_fb[fbi];
}

/* ---- the panel ---- */
static struct { int8_t k, moved, made; } hold_ = {-1, 0, 0};       /* a step's key held down: the knobs are this step's */
static void open(int p) { page = p; act = -1; hold_.k = -1; }
static void leave(int p) { open(page == p ? HOME : p); }
static void skip(void) { open(HOME); }
static int all_or_one(void (*f)(St *q, int d), int d)          /* over nothing, a knob turns all of the lane's steps */
{
    int k, n = 0;
    if (S->vel) { f(S, d); n = 1; } else for (k = 0; k < L->len; k++) if (P->s[sel][k].vel) { f(&P->s[sel][k], d); n++; }
    if (n) touched(); else gb_toast("NO STEPS YET");
    return n;
}
static void f_note(St *q, int d) { int n = iclamp(q->note + d, 0, 127), i; if (sel >= 32 && !INST[sel].shot && P->g.scale) { for (i = 0; i < 12 && snap(n) == q->note; i++) n = iclamp(n + (d > 0 ? 1 : -1), 0, 127); n = snap(n); } q->note = (uint8_t)iclamp(n, 0, 127); }
static void f_vel(St *q, int d) { q->vel = (uint8_t)iclamp(q->vel + d * 3, 1, 127); }
static void f_prob(St *q, int d) { q->prob = (uint8_t)iclamp(q->prob + d, 0, 20); }
static void f_rep(St *q, int d) { q->rep = (uint8_t)iclamp(q->rep + d, 1, 8); }
static void f_gate(St *q, int d) { q->gate = (uint8_t)iclamp(q->gate + d, 0, 7); }
static void f_ndg(St *q, int d) { q->ndg = (uint8_t)iclamp(q->ndg + d, 1, 15); }
void gb_encoder(int e, int st)
{
    int d = st > 0 ? 1 : -1, c = e - E_K1;
    if (e < 0 || e >= NENC || !st) return;
    st = iclamp(st, -24, 24);
    if (page == SPLASH) skip();
    if (c >= 0) act = c;
    if (page == PATS) {
        if (e == E_ALGO || e == E_PRESET || e == E_SELECT) pattern(imod(pat_at + d, 8)); else pset(GLO, c, st);
        return;
    }
    if (e == E_PRESET) { choose((sel + d * 8) & 63); return; }
    if (e == E_ALGO) { choose((sel & 56) | ((sel + d) & 7)); return; }
    if (page == TOOLS) return;
    if (page == HOME || page == NOTES) {
        if (e == E_SELECT) { cur = imod(cur + st, L->len); return; }
        if (hold_.k >= 0) hold_.moved = 1;
        if (page == HOME) all_or_one(c == 0 ? f_note : c == 1 ? f_vel : c == 2 ? f_prob : f_rep, st);
        else all_or_one(c == 0 ? f_note : c == 1 ? f_gate : c == 2 ? f_prob : f_ndg, st);
        return;
    }
    if (page == MIXP) {
        if (e == E_SELECT || c == 0) choose((sel + d) & 63);
        else if (c == 1) { if (room(LSZ)) { L->mute = d > 0; touched(); } }
        else if (c == 2) gb_solo = d > 0 ? sel : -1;
        else pset(FX, 3, st);
        return;
    }
    if (e == E_SELECT) { page = SOUND + imod(page - SOUND + d, 10); act = -1; return; }
    pset(page, c, st);
}

/* SEQ, HOME and EDIT mean one thing pressed and another held */
#define HOLD_MS 420u
static struct { uint8_t on, done; uint32_t t; } hd[3], sb, rb;
static const uint8_t HB[3] = {B_SEQ_, B_HOME_, B_EDIT_};
static void toggle(void)
{
    if (S->vel) { keep(); S->vel = 0; touched(); }
    else { keep(); if (put(sel, cur, near_note(sel, cur), 100) && !eng_playing()) { eng_note(sel, S->note, 100, 1); eng_note(sel, S->note, 0, 0); } }
}
static void press(int k, int held)
{
    if (page == SPLASH) skip();
    if (k == 0) { if (held) leave(MIXP); else leave(NOTES); }
    else if (k == 1) { if (held) { pat_at = gb_cur; leave(PATS); } else open(HOME); }
    else if (page == TOOLS) open(HOME);
    else if (held) { open(TOOLS); pick = -1; }
    else if (page == PATS) {                       /* a copy into the next free one */
        int i;
        for (i = 0; i < 8; i++) if (i != gb_cur && !(pkn[i] && pk[i][U_AT])) break;
        if (i == 8) { gb_toast("NO FREE PATTERN"); return; }
        P->g.used |= 1; pkn[i] = pat_pack(pk[i], P);
        if (pkn[i]) { pk[i][U_AT] = 1; gen[i]++; tnum("COPIED TO ", i + 1, ""); }
    }
    else if (page == HOME || page == NOTES || page == TIME || page == GHOSTP) toggle();
    else open(HOME);
}
static void reset_lane(int l) { int d = P->l[l].div, n = P->l[l].len; Lane t; lane_new(&t, l); t.div = (uint8_t)d; t.len = (uint8_t)n; P->l[l] = t; }
static void factory(void)                           /* as it came: the four demos in 1 to 4, 5 to 8 empty, everything by the first one, stopped */
{
    Pt *o;
    int i;
    eng_play(0); rec = 0; eng_next(0, 0); sync();
    o = P == gb_buf ? gb_buf + 1 : gb_buf;
    for (i = 0; i < 8; i++) { pat_new(o, i < 4 ? i + 1 : 0); pkn[i] = pat_pack(pk[i], o); gen[i]++; }
    pat_new(P, gb_cur < 4 ? gb_cur + 1 : 0);
    urgent = 0xFF; un_n = 0;
    opt[0] = 4; opt[1] = opt[2] = opt[3] = opt[4] = 0; eng_cap(1); eng_bend = eng_wheel = 0; eng_fill = 0; gb_solo = -1; gb_bright = 100; g_bright(100);
    pattern(0); sel = cur = oct = 0; open(HOME);
}
/* SAVE: a tap saves; held it goes back to how things came, further the longer: the instrument (0.9 s), its group (2.2 s), everything:
 * the four demos come back, patterns 5 to 8 are empty (4 s). REC: down it records or stops; held it clears this lane (1.6 s), then the whole pattern (3.2 s). EDIT held, 4: undo */
static uint8_t rec_was, play_was;
static void save_hold(uint32_t h)
{
    int i;
    if (sb.done == 0 && h > 900u) { sb.done = 1; keep(); reset_lane(sel); touched(); t2(INST[sel].name, " RESET"); }
    else if (sb.done == 1 && h > 2200u) { sb.done = 2; for (i = 0; i < 8; i++) reset_lane(GR * 8 + i); touched(); t2(GN[GR], " RESET"); }
    else if (sb.done == 2 && h > 3000u && h < 4000u) gb_toast("HOLD ON: DELETES ALL");
    else if (sb.done == 2 && h >= 4000u) {
        sb.done = 3; factory(); gb_toast("ALL RESET");
    }
}
static void rec_hold(uint32_t h)
{
    int i, k;
    if (rb.done == 0 && h > 700u && h < 1600u) gb_toast("HOLD ON TO CLEAR");
    else if (rb.done == 0 && h >= 1600u) {
        rb.done = 1; rec = rec_was; if (!play_was) { eng_play(0); rec = 0; }
        for (k = 0; k < MS; k++) P->s[sel][k].vel = 0;
        touched(); t2(INST[sel].name, " CLEARED");
    } else if (rb.done == 1 && h > 2400u && h < 3200u) gb_toast("HOLD ON: ALL LANES");
    else if (rb.done == 1 && h >= 3200u) { rb.done = 2; for (i = 0; i < NL; i++) for (k = 0; k < MS; k++) P->s[i][k].vel = 0; touched(); gb_toast("PATTERN CLEARED"); }
}
void gb_input(uint32_t ms)
{
    int k;
    now = ms;
    for (k = 0; k < 3; k++) if (hd[k].on && !hd[k].done && now - hd[k].t > HOLD_MS) { hd[k].done = 1; press(k, 1); }
    if (sb.on) save_hold(now - sb.t);
    if (rb.on) rec_hold(now - rb.t);
}
void gb_button(int b, int dn)
{
    int k;
    if (b < 0 || b >= NBTN) return;
    if (dn) bdown |= 1u << b; else bdown &= ~(1u << b);
    if (dn && (b == B_OCTDN_ || b == B_OCTUP_) && (bdown >> B_OCTDN_ & 3u) == 3u) {
        char s[24];
        g_num(g_str(g_num(g_str(g_num(s, st_fps), " FPS "), st_pct), "% C"), st_cores); oct = 0; gb_toast(s); toast_t = 4; return;
    }
    for (k = 0; k < 3; k++) if (b == HB[k]) {
        if (dn) { hd[k].on = 1; hd[k].done = 0; hd[k].t = now; }
        else { if (hd[k].on && !hd[k].done) press(k, 0); hd[k].on = 0; }
        return;
    }
    if (page == SPLASH && dn) skip();
    if (b == B_SAVE_) {
        if (dn) { sb.on = 1; sb.done = 0; sb.t = now; }
        else { if (sb.on && !sb.done) { P->g.used |= 1; urgent |= (uint8_t)(1u << gb_cur); gen[gb_cur]++; tnum("PATTERN ", gb_cur + 1, " SAVED"); } sb.on = 0; }
        return;
    }
    if (b == B_REC_) {
        if (!dn) { rb.on = 0; return; }
        rec_was = (uint8_t)rec; play_was = (uint8_t)eng_playing(); rec = !rec; keep();
        if (rec && !play_was) eng_play(1);
        rb.on = 1; rb.done = 0; rb.t = now;
        return;
    }
    if (!dn) return;
    switch (b) {
    case B_SEL_: leave(SOUND); break;
    case B_ENV_: leave(ENV); break;
    case B_LFO_: leave(LFO); break;
    case B_FX_: leave(FX); break;
    case B_ARP_: open(page == TIME ? GHOSTP : TIME); break;
    case B_GLO_: leave(GLO); break;
    case B_PLAY_: if (eng_playing()) { eng_play(0); rec = 0; } else { eng_seed(now); eng_play(1); } break;
    case B_OCTDN_: case B_OCTUP_: k = b == B_OCTUP_ ? 1 : -1;
        if ((page == HOME || page == TIME || page == GHOSTP) && !rec) { int f = (cur >> 4) + k; if (f >= 0 && f * 16 < L->len) { cur = imin(f * 16 + (cur & 15), L->len - 1); tnum("STEPS ", f * 16 + 1, f ? "-32" : "-16"); } else gb_toast(k > 0 ? "NO MORE STEPS" : "STEPS 1-16"); }
        else { char s[12], *e = g_str(s, "OCT "); oct = iclamp(oct + k, -3, 3); if (oct > 0) *e++ = '+'; g_num(e, oct); gb_toast(s); }
        break;
    default: break;
    }
}
static uint32_t rr = 77;
static void tool(int i)
{
    static St cs[MS];
    static Lane cl;
    static int has;
    int k, n = L->len;
    St *s = P->s[sel];
    pick = i;
    if (i == 0) { for (k = 0; k < MS; k++) cs[k] = s[k]; cl = *L; has = 1; gb_toast("COPIED"); return; }
    if (i == 1 && !has) { gb_toast("COPY FIRST"); return; }
    if (i == 3) { undo(); return; }
    keep();
    if (i == 1) { int c = 0; for (k = 0; k < MS; k++) c += (cs[k].vel != 0) - (s[k].vel != 0); if (!room((uint32_t)imax(0, c) * 5u + LSZ)) return; L->div = cl.div; L->len = cl.len; for (k = 0; k < MS; k++) { int no = INST[sel].note; St q = cs[k]; if (sel >= 32) no = q.note; q.note = (uint8_t)no; s[k] = q; } }
    if (i == 2) for (k = 0; k < MS; k++) s[k].vel = 0;
    if (i == 4) for (k = 0; k < n; k++) { s[k].vel = 0; if ((int)(rng(&rr) >> 8) % 100 < (k % L->div ? 28 : 46)) { int no = INST[sel].note; if (sel >= 32) no = snap(no + (int)(rng(&rr) >> 8) % 15 - 5); if (!put(sel, k, no, 60 + (int)((rng(&rr) >> 8) % 60u))) break; s[k].prob = (uint8_t)(rng(&rr) >> 30 ? PROB_NEW : 10); } }
    if (i == 5) for (k = 0; k < n / 2; k++) { St q = s[k]; s[k] = s[n - 1 - k]; s[n - 1 - k] = q; }
    if (i == 6) for (k = 0; k < n; k++) if (s[k].vel) { s[k].vel = (uint8_t)iclamp(s[k].vel + (int)((rng(&rr) >> 8) % 37u) - 18, 16, 127); s[k].ndg = (uint8_t)iclamp(8 + (int)((rng(&rr) >> 8) % 5u) - 2, 1, 15); }
    if (i == 7) { if (n * 2 > MS) { gb_toast("32 IS THE MOST"); return; } if (!room((uint32_t)nsteps(sel) * 5u + LSZ)) return; for (k = 0; k < n; k++) s[n + k] = s[k]; L->len = (uint8_t)(n * 2); }
    cur = imin(cur, L->len - 1);
    touched(); gb_toast(TOOL[i]);
}

/* ---- keys: on the pages of the steps the white ones are the steps, 1 to 16, and the black ones choose the instrument;
 * everywhere else, and always while recording, they play the instrument in hand ---- */
static const uint8_t WK[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26}, BK[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
static int idx(const uint8_t *t, int n, int k) { int i; for (i = 0; i < n; i++) if (t[i] == k) return i; return -1; }
static int stepping(void) { return (page == HOME || page == TIME || page == GHOSTP) && !rec; }
static struct { int8_t on, l, n, step; uint32_t t; } kh[28];
int gb_recording(void) { return rec; }
static void play_key(int k, int l, int n, int v, int dn)     /* k: a panel key, or 27 for MIDI's last */
{
    if (kh[k].on) {
        kh[k].on = 0; eng_note(kh[k].l, kh[k].n, 0, 0);
        if (kh[k].step >= 0 && !INST[kh[k].l].shot && P->s[kh[k].l][kh[k].step].vel) {      /* how long it was held */
            int g = 0, q = (int)((now - kh[k].t) * (uint32_t)P->g.tempo * P->l[kh[k].l].div / 15000u);
            while (g < 7 && GATES[g] < q) g++;
            P->s[kh[k].l][kh[k].step].gate = (uint8_t)g;
        }
    }
    if (!dn) return;
    kh[k].on = 1; kh[k].l = (int8_t)l; kh[k].n = (int8_t)n; kh[k].step = -1; kh[k].t = now;
    if (rec && eng_playing()) {
        f32 f;
        int s = eng_place(l, &f), a = f > 0.5f;
        s = (s + a) % P->l[l].len;
        if (put(l, s, n, v)) { kh[k].step = (int8_t)s; if (a) eng_skip(l, s); cur = l == sel ? s : cur; }
    }
    eng_note(l, n, v, 1);
}
void gb_key(int k, int dn, int vel)
{
    int w, b;
    if (k < 0 || k > 26) return;
    if (page == SPLASH) skip();
    w = idx(WK, 16, k); b = idx(BK, 11, k);
    if (dn) down |= 1u << k; else down &= ~(1u << k);
    if (KEYVEL[opt[0]]) vel = KEYVEL[opt[0]];
    vel = iclamp(vel, 1, 127);
    if (!dn) {
        if (b == 10) eng_fill = 0;
        if (hold_.k == k) { if (!hold_.moved && !hold_.made && S->vel) { keep(); S->vel = 0; touched(); } hold_.k = -1; }
        play_key(k, 0, 0, 0, 0);
        return;
    }
    if (page == TOOLS && w >= 0 && w < 8) { tool(w); return; }
    if (page == PATS && w >= 0 && w < 8) { pattern(w); return; }
    if (page == MIXP && w >= 0 && w < 8) { int l = GR * 8 + w; choose(l); if (room(LSZ)) { L->mute = !L->mute; touched(); } return; }
    if (stepping()) {
        if (w >= 0) {
            int s = (cur >> 4) * 16 + w;
            if (s >= L->len) { gb_toast("PAST THE END"); return; }
            cur = s; hold_.k = (int8_t)k; hold_.moved = 0; hold_.made = 0;
            if (!S->vel) { keep(); hold_.made = (int8_t)put(sel, s, near_note(sel, s), vel); if (!eng_playing()) play_key(k, sel, S->note, vel, 1); }
        } else if (b < 8) { choose(GR * 8 + b); play_key(k, sel, INST[sel].note, vel, 1); }
        else if (b == 8) { if (room(LSZ)) { L->mute = !L->mute; touched(); t2(INST[sel].name, L->mute ? " MUTED" : " ON"); } }
        else if (b == 9) { gb_solo = gb_solo == sel ? -1 : sel; t2(INST[sel].name, gb_solo == sel ? " SOLO" : " NOT SOLO"); }
        else eng_fill = 1;
        return;
    }
    {
        int n = iclamp(INST[sel].note - 12 + k + 7 - imod(INST[sel].note + 7 - 5 + 12, 12) + oct * 12, 0, 127);      /* (F to G, the keys' own names, around the instrument's pitch) */
        if (sel >= 32) n = snap(n);
        if (page == NOTES && !rec && S->vel) { S->note = (uint8_t)n; touched(); }
        play_key(k, sel, n, vel, 1);
    }
}
/* MIDI. CHAN on ALL: channel 1 plays the instrument in hand, 2 to 9 the groups, C2 (36) and up their eight instruments */
void gb_midi(uint8_t st, uint8_t d1, uint8_t d2)
{
    int ch = st & 15, k = st & 0xF0, n = d1 & 127, v = d2 & 127;
    if (k < 0x80 || k > 0xE0) return;
    m_at[ch] = now | 1u;
    if (opt[2] && ch != opt[2] - 1) return;
    if (k == 0xE0) { if (opt[3]) eng_bend = (f32)((v << 7 | n) - 8192) * (opt[3] == 1 ? 2.0f : 12.0f) * (1.0f / 8192.0f); return; }
    if (k == 0xB0) { if (n == 120 || n == 123) eng_all_off(); if (n == 1 && opt[4]) eng_wheel = (f32)v * (1.0f / 127.0f); return; }
    if (k != 0x90 && k != 0x80) return;
    if (k == 0x90 && v) { m_n = n; m_v = v; }
    if (!opt[2] && ch >= 1 && ch <= NG) { int l = (ch - 1) * 8 + imod(n - 36, 8); eng_note(l, INST[l].note, v, k == 0x90 && v); return; }
    if (rec && k == 0x90 && v) { play_key(27, sel, n, v, 1); return; }
    if (kh[27].on && kh[27].n == n) { play_key(27, 0, 0, 0, 0); return; }
    eng_note(sel, n, v, k == 0x90 && v);
}
void gb_master(int pct)
{
    if (mst < 0) mst = pct;
    if (pct > mst + 2 || pct < mst - 2) { mst = pct; if (page != SPLASH) tnum("VOL ", pct, ""); }
}
uint32_t gb_button_leds(void)
{
    static const uint8_t PB[16] = {B_HOME_, B_SEQ_, B_SEL_, B_ENV_, B_LFO_, B_FX_, B_ARP_, B_ARP_, B_GLO_, B_GLO_, B_GLO_, B_GLO_, B_SEQ_, B_EDIT_, B_HOME_, B_HOME_};
    return 1u << PB[page] | (eng_playing() ? 1u << B_PLAY_ : 0) | (rec ? 1u << B_REC_ : 0);
}
uint32_t gb_key_leds(void)
{
    uint32_t v = down;
    int i, f = (cur >> 4) * 16;
    if (page == TOOLS) for (i = 0; i < 8; i++) v |= 1u << WK[i];
    else if (page == PATS) { for (i = 0; i < 8; i++) if (i == gb_cur || (pkn[i] && pk[i][U_AT])) v |= 1u << WK[i]; }
    else if (page == MIXP) { for (i = 0; i < 8; i++) if (!P->l[GR * 8 + i].mute) v |= 1u << WK[i]; }
    else {
        if (stepping()) { for (i = 0; i < 16 && f + i < L->len; i++) if (P->s[sel][f + i].vel) v |= 1u << WK[i]; v |= 1u << BK[sel & 7]; }
        if (eng_playing()) { i = eng_at[sel] - f; if (i >= 0 && i < 16) v ^= 1u << WK[i]; }
    }
    return v;
}

/* ---- the patterns, kept ---- */
int gb_pat_dirty(int *urg)
{
    int i;
    sync();
    for (i = 0; i < 8; i++) if (urgent >> i & 1u) { *urg = 1; return i; }
    *urg = 0;
    for (i = 0; i < 8; i++) if (gen[i] != saved[i]) return i;
    return -1;
}
const void *gb_pat(int i, uint32_t *n, uint32_t *g)
{
    if (i == gb_cur) { uint32_t k = pat_pack(pk[i], P); if (k) pkn[i] = k; }
    *n = pkn[i]; *g = gen[i];
    return pk[i];
}
void gb_pat_saved(int i, uint32_t g, int ok) { urgent &= (uint8_t)~(1u << i); if (ok) saved[i] = g; else { saved[i] = gen[i]; gb_toast("NOT SAVED"); } }
int gb_pat_load(int i, const void *p, uint32_t n)
{
    Pt *o = P == gb_buf ? gb_buf + 1 : gb_buf;
    uint32_t k;
    if (n > GB_PAT_MAX || !pat_unpack(o, (const uint8_t *)p, n)) return 0;
    k = pat_pack(pk[i], o);
    if (!k) return 0;
    pkn[i] = k;
    if (i == gb_cur) pat_unpack(P, pk[i], k);
    return 1;
}
uint32_t gb_opts(void) { return (uint32_t)opt[0] | (uint32_t)opt[1] << 4 | (uint32_t)opt[2] << 8 | (uint32_t)opt[3] << 13 | (uint32_t)opt[4] << 15 | 1u << 31; }
void gb_set_opts(uint32_t x)
{
    if (!(x >> 31)) return;
    opt[0] = (uint8_t)imin((int)(x & 15u), 5); opt[1] = (uint8_t)imin((int)(x >> 4 & 15u), 8); opt[2] = (uint8_t)imin((int)(x >> 8 & 31u), 16); opt[3] = (uint8_t)imin((int)(x >> 13 & 3u), 2); opt[4] = (uint8_t)(x >> 15 & 1u);
    eng_cap((f32)(100 - 10 * opt[1]) * 0.01f);
}
int gb_key_curve(void) { return opt[0] == 0 ? -3 : opt[0] == 2 ? 3 : 0; }
int gb_current(void) { return gb_cur | gb_bright << 8; }
void gb_set_current(int i)
{
    int k = i & 7;
    if (k != gb_cur) { uint32_t n = pat_pack(pk[gb_cur], P); if (n) pkn[gb_cur] = n; gb_cur = k; if (!pkn[k] || !pat_unpack(P, pk[k], pkn[k])) pat_new(P, 0); }
    seen = P; seen_i = pat_at = k; cur = 0;
    gb_bright = iclamp(i >> 8 & 255, 0, 100); g_bright(gb_bright);
}
void gb_restart(void) { page = SPLASH; splash_t = 0; eng_note(63, 69, 80, 1); eng_note(63, 69, 0, 0); eng_note(47, 76, 90, 1); }
void gb_init(void)
{
    int i;
    P = gb_buf; seen = gb_buf; seen_i = 0; gb_cur = 0; pat_at = 0;
    for (i = 0; i < 8; i++) { pat_new(&gb_buf[1], i < 4 ? i + 1 : 0); pkn[i] = pat_pack(pk[i], &gb_buf[1]); gen[i] = saved[i] = 0; }
    pat_new(gb_buf, 1);
    sel = cur = oct = rec = 0; act = pick = -1; un_n = 0; down = bdown = 0; urgent = 0; mst = -1; toast_t = 0; hold_.k = -1; kz_key = gz_key = nz_key = -1;
    for (i = 0; i < 28; i++) kh[i].on = 0;
    for (i = 0; i < 3; i++) hd[i].on = 0;
    sb.on = rb.on = 0;
    opt[0] = 4; opt[1] = opt[2] = opt[3] = opt[4] = 0; eng_cap(1);
    gb_solo = -1; gb_bright = 100; g_bright(100);
    eng_init();
    gb_restart();
}
void gb_show(const char *p, int l)
{
    static const char *const N[16] = {"home", "notes", "sound", "env", "lfo", "fx", "time", "ghost", "glo", "room", "scale", "sys", "mix", "tools", "pats", "splash"};
    int i, j;
    choose(l);
    for (i = 0; i < 16; i++) { for (j = 0; p[j] && p[j] == N[i][j]; j++) { } if (!p[j] && !N[i][j]) page = i; }
    splash_t = 0; act = -1; toast_t = 0;
}
