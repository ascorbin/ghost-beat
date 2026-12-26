/* Ghost Beat on the FM-1 (fm1-base): the panel in, the sound, the lights and the pictures out, the patterns into flash. */
#include "app.h"
#include "../core/gb.h"
#ifndef PLAT_HOST
#include "hw/panel.h"
#endif

/* ---- the screen: a finished picture goes out in strips while the next one is drawn ---- */
#define STRIP 40u
extern void (*g_idle)(void);             /* (core/gfx.c calls it all through its drawing) */
static const uint16_t *out;
static uint32_t out_y = 240u;
static int panel_idle(void)
{
#ifdef PLAT_HOST
    return 1;
#else
    return !lcd_busy || hw_panel_done();
#endif
}
static void send_some(void)
{
    if (out_y >= 240u || !panel_idle())
        return;
    lcd_blit(0, out_y, 240, STRIP, out + out_y * 240u);
    out_y += STRIP;
}
static void send_rest(void)              /* all of it, and the panel done with it: its picture is drawn into next */
{
    while (out_y < 240u) {
        if (panel_idle())
            send_some();
        else
            plat_yield();
    }
    lcd_sync();
}

/* ---- the panel ---- */
static uint32_t keys_was, btn_was, remote_was;
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k, pkt;
    touch_ev_t e;
    int port;
    static int curve = -99;
    if (!touch_is_on())
        touch_on(1);
    if (curve != gb_key_curve())
        touch_curve(curve = gb_key_curve());     /* (PLAY: KEY VEL) */
    gb_input(plat_ms());
    keys = plat_keys();
    for (k = 0; k < NKEYS; k++)
        if ((keys ^ keys_was) >> k & 1u) {
            int down = (int)(keys >> k & 1u);
            uint32_t v;
            if (touch_sensed(k) && !((remote_was | plat_remote_keys()) >> k & 1u))
                continue;                /* its press comes with its reading, a few ms on */
            v = down ? touch_vel_contact(k) : 0;
            gb_key((int)k, down, v ? (int)v : 100);
        }
    remote_was = plat_remote_keys();
    while (touch_take(&e)) {
        static uint32_t at[NKEYS], held;         /* a contact that bounces is pressed again within some ms: not a new note */
        uint32_t ms = plat_ms(), bit = 1u << e.key;
        if (e.type == TOUCH_PRESS && (held & bit) && ms - at[e.key] < 35u)
            continue;
        gb_key(e.key, 0, 0);
        held &= ~bit;
        if (e.type == TOUCH_PRESS) {
            gb_key(e.key, 1, e.vel);
            held |= bit; at[e.key] = ms;
        }
    }
    for (k = 0; k < NB; k++)
        if ((btn ^ btn_was) >> k & 1u)
            gb_button((int)k, (int)(btn >> k & 1u));
    for (k = 0; k < NE; k++) {
        int32_t d = plat_enc((int)k);
        if (d)
            gb_encoder((int)k, (int)d);
    }
    keys_was = keys;
    btn_was = btn;
    while (plat_midi_in(&pkt, &port))
        gb_midi((uint8_t)(pkt >> 8), (uint8_t)(pkt >> 16), (uint8_t)(pkt >> 24));
}

/* ---- the patterns in flash ---------------------------------------------------------------------
 * Nine records (eight patterns, then which one is in hand) in ten sectors that neither h1, OM-1 nor OM-2 keep anything in: one is
 * always free. A save goes into the free one, its header last, and what it replaces becomes the free one: a power-off at any moment
 * leaves the save before, and the sectors wear alike. (Bytes 0xF00.. of a sector stay erased: the update loader looks at them.) An
 * erase stops the sound for a moment, so it waits for silence, or for SAVE. */
#define RECS 9
#define SECS 10
#define REC_MAGIC 0x31424847u            /* "GHB1" */
#define REC_BODY 32u
typedef char rec_fits[GB_PAT_MAX + REC_BODY <= 0xF00u ? 1 : -1];
static const uint32_t SEC[SECS] = {0xF7000u, 0xF8000u, 0xF9000u, 0xFA000u, 0xFB000u, 0x93000u, 0x94000u, 0x95000u, 0x96000u, 0xC7000u};
static uint32_t rec_seq[RECS], seq_top;
static int8_t rec_at[RECS];              /* the sector that holds it, -1 none */
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static void wr32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t crc_run(uint32_t c, const uint8_t *p, uint32_t n)
{
    uint32_t k;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8u; k++)
            c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return c;
}
static const uint8_t *rec_get(int s, int *r, uint32_t *n, uint32_t *seq)
{
    const uint8_t *h = plat_data(SEC[s]);
    if (!h || rd32(h) != REC_MAGIC || rd32(h + 8) > 0xF00u - REC_BODY || rd32(h + 16) >= RECS)
        return 0;
    *seq = rd32(h + 4);
    *n = rd32(h + 8);
    *r = (int)rd32(h + 16);
    return ~crc_run(0xFFFFFFFFu, h + REC_BODY, *n) == rd32(h + 12) ? h + REC_BODY : 0;
}
static void rec_scan(void)               /* the newest whole one of each counts */
{
    uint32_t n, q;
    int s, r;
    for (r = 0; r < RECS; r++) rec_at[r] = -1;
    seq_top = 0;
    for (s = 0; s < SECS; s++)
        if (rec_get(s, &r, &n, &q)) {
            if (q > seq_top) seq_top = q;
            if (rec_at[r] < 0 || q > rec_seq[r]) { rec_at[r] = (int8_t)s; rec_seq[r] = q; }
        }
}
static int rec_free(void)                /* a sector no record is in, the next one round */
{
    static int last;
    int k, r, s;
    for (k = 1; k <= SECS; k++) {
        s = (last + k) % SECS;
        for (r = 0; r < RECS && rec_at[r] != s; r++) ;
        if (r == RECS) return last = s;
    }
    return 0;
}
static int sv_to;
static struct { int r; uint32_t at, n, gen, crc; const uint8_t *p; } sv = {-1, 0, 0, 0, 0, 0};
#define HAND 8                           /* the tape in hand and the light, a version, then the PLAY page */
static uint8_t hand[HAND], hand_was[HAND];
static int hand_new(void) { int k, d = 0; for (k = 0; k < HAND; k++) d |= hand[k] != hand_was[k]; return d; }
static uint32_t quiet_ms;
static int sv_now;                       /* SAVE asked for it: it does not wait for silence */

static void save_step(void)              /* a page a frame */
{
    static uint8_t page[256];
    uint32_t k, n;
    int urgent = 0, i;
    if (sv.r < 0) {
        int cur = gb_current();
        hand[0] = (uint8_t)cur; hand[1] = (uint8_t)(cur >> 8); hand[2] = 2; hand[3] = 0;
        wr32(hand + 4, gb_opts());
        i = gb_pat_dirty(&urgent);
        if (i < 0 && hand_new())
            i = 8;
        if (i < 0)
            return;
        if (!gb_silent())
            quiet_ms = plat_ms();
        if (!urgent && plat_ms() - quiet_ms < 700u)
            return;
        sv.r = i; sv_now = urgent;
        if (i == 8) { sv.p = hand; sv.n = HAND; } else sv.p = (const uint8_t *)gb_pat(i, &sv.n, &sv.gen);
        sv.at = 0;
        sv.crc = 0xFFFFFFFFu;
        sv_to = rec_free();
        if (plat_data_erase(SEC[sv_to]) != 0) {
            if (i < 8) gb_pat_saved(i, sv.gen, 0);
            else for (k = 0; k < HAND; k++) hand_was[k] = hand[k];
            sv.r = -1;
        }
        return;
    }
    i = sv.r;
    if (!sv_now && !gb_silent())
        return;                          /* someone plays: writing would crackle, it goes on in the next silence */
    if (sv.at < sv.n) {
        n = sv.n - sv.at < sizeof page ? sv.n - sv.at : (uint32_t)sizeof page;
        for (k = 0; k < n; k++)
            page[k] = sv.p[sv.at + k];
        sv.crc = crc_run(sv.crc, page, n);
        if (plat_data_write(SEC[sv_to] + REC_BODY + sv.at, page, n) != 0)
            sv.crc = 0;                  /* (seen below: the read-back will not match) */
        sv.at += n;
        return;
    }
    {
        uint32_t len, seq;
        int ok, r;
        wr32(page, REC_MAGIC);
        wr32(page + 4, seq_top + 1u);
        wr32(page + 8, sv.n);
        wr32(page + 12, ~sv.crc);
        wr32(page + 16, (uint32_t)i);
        ok = plat_data_write(SEC[sv_to], page, 20) == 0 && rec_get(sv_to, &r, &len, &seq) != 0;
        if (ok) { rec_at[i] = (int8_t)sv_to; rec_seq[i] = ++seq_top; }
        if (i < 8)
            gb_pat_saved(i, sv.gen, ok);
        else
            for (k = 0; k < HAND; k++) hand_was[k] = hand[k];
        sv.r = -1;
    }
}
static int last_start_failed(void)
{
#ifdef PLAT_HOST
    return 0;
#else
    return bootguard.failed != 0;
#endif
}

/* ---- fm1-base's calls ---- */
#ifndef FM1B_CPU2
#define FM1B_CPU2 0
#endif
#if FM1B_CPU2
static int core2_run(void (*fn)(uint32_t), uint32_t arg) { return plat_cpu2_on() && plat_cpu2_run(fn, arg); }
static int core2_wait(void) { return plat_cpu2_wait(); }
#endif
void app_init(void)
{
    static uint32_t buf[GB_PAT_MAX / 4u];   /* words: the flash fills it, the core reads it */
    uint32_t n, k;
    const uint8_t *p;
    int i;
    sv.r = -1;
    gb_init();
    g_idle = send_some;
#if FM1B_CPU2
    if (plat_cpu2_set(1) == 0)
        gb_two_cores(core2_run, core2_wait);
#endif
    rec_scan();
    for (i = 0; i < RECS; i++) {             /* (after a start that failed, as new: nothing saved can stop the next) */
        { int r; uint32_t q; p = rec_at[i] < 0 ? 0 : rec_get(rec_at[i], &r, &n, &q); }
        if (!p || last_start_failed())
            continue;
        if (i == 8) { gb_set_current(p[0] | p[1] << 8); for (k = 0; k < HAND && k < n; k++) hand_was[k] = p[k]; if (n >= 8u) gb_set_opts(rd32(p + 4)); continue; }
        if (n > sizeof buf)
            continue;
        for (k = 0; k < n; k++)
            ((uint8_t *)buf)[k] = p[k];
        gb_pat_load(i, buf, n);
    }
    if (!hand_was[2]) { i = gb_current(); hand_was[0] = (uint8_t)i; hand_was[1] = (uint8_t)(i >> 8); hand_was[2] = 2; wr32(hand_was + 4, gb_opts()); }
}
static volatile uint32_t busy;           /* the longest block since the last look, us */
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float now;
    uint32_t t0 = plat_ticks24(), us;
    float m = (float)master_q12 * (1.0f / 4096.0f), g = m * m;   /* MASTER's curve, as OM-1's */
    uint32_t i;
    gb_render(lr, n);
    for (i = 0; i < n; i++) {
        now += (g - now) * 0.004f;
        lr[2 * i] = (int32_t)((float)lr[2 * i] * now);
        lr[2 * i + 1] = (int32_t)((float)lr[2 * i + 1] * now);
    }
    us = (plat_ticks24() - t0) / PLAT_TICKS_PER_US;
#ifndef PLAT_HOST
    gb_load((int)(us * 100u / 5805u));
#endif
    if (us > busy)
        busy = us;
}
void app_panic(void) { gb_panic(); }

/* The panel's own set-up once more, in the order M-VAVE's firmware sends it: newer FM-1s (the logo under the screen)
 * came up washed out or blank without it. The values and the order are from h1 by Jake Handy (MIT, licences/h1.txt). */
#ifndef PLAT_HOST
static const uint8_t SCR[] = {
    0x28, 0, 0x00, 100, 0x11, 0, 0x00, 120, 0xB2, 5, 0x0C, 0x0C, 0x0C, 0x00, 0x33, 0xB7, 1, 0x56, 0xBB, 1, 0x18, 0xC0, 1, 0x2C,
    0xC2, 1, 0x01, 0xC3, 1, 0x1F, 0xC4, 1, 0x20, 0xC6, 1, 0x0F, 0xD0, 2, 0xA6, 0xA1,
    0xE0, 14, 0xD0, 0x0D, 0x14, 0x0B, 0x0B, 0x07, 0x3A, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2D, 0x32,
    0xE1, 14, 0xD0, 0x0D, 0x14, 0x0B, 0x0B, 0x07, 0x3A, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2D, 0x32,
    0x36, 1, 0x00, 0x3A, 1, 0x55, 0xE7, 1, 0x00, 0x51, 1, 0xFF, 0x21, 0, 0x13, 0,
};
static void scr_setup(void)
{
    uint32_t r, i;
    fm1_lcd_baud(4u);                        /* (the set-up at M-VAVE's own 12 MHz) */
    for (r = 0; r < sizeof SCR; r += 2u + (SCR[r] ? SCR[r + 1u] : 0u)) {
        if (!SCR[r]) { lcd_spin(SCR[r + 1u] * 25000u); continue; }
        lcd_cmd(SCR[r]);
        for (i = 0; i < SCR[r + 1u]; i++)
            lcd_small[16u + i] = SCR[r + 2u + i];
        if (SCR[r + 1u])
            lcd_data(lcd_small + 16, SCR[r + 1u]);
    }
    lcd_sync();
    fm1_lcd_baud(LCD_BAUD);
}
#endif
void app_splash(void)
{
#ifndef PLAT_HOST
    scr_setup();
#endif
    lcd_fill(0, 0, 240, 240, 0);
#ifndef PLAT_HOST
    lcd_cmd(0x29);
#endif
}
void app_ui_init(void) { lcd_fill(0, 0, 240, 240, 0); }

void app_frame(void)
{
    static uint32_t frames, since;
    const uint16_t *p;
    input();
    frames++;
    if (plat_ms() - since >= 1000u) {
#if FM1B_CPU2
        int cores = plat_cpu2_on() ? 2 : 1;
#else
        int cores = 1;
#endif
        gb_stats((int)(frames * 1000u / (plat_ms() - since)), (int)(busy * 100u / 5805u), cores);
        since = plat_ms(); frames = 0; busy = 0;
    }
    gb_master((int)(plat_master() * 100u / 4096u));
    p = gb_frame(plat_ms());                 /* (most of the picture before goes out meanwhile) */
    send_rest();
    out = p;
    out_y = 0;
    send_some();
    plat_glow(1);
    plat_play_red(gb_recording());
    plat_leds(gb_button_leds(), gb_key_leds());
    save_step();
}
void app_input_only(void) { input(); }
void app_say(const char *a, const char *b)
{
    (void)b;
    gb_toast(a);
    if (ann_on())
        ann_say(a, b, ANN_NOW | ANN_KEEP);
}
