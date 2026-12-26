/* Ghost Beat in a browser: the same core as the firmware, as WebAssembly with a handful of calls */
#include "../../core/gb.h"
#define E(n) __attribute__((used, visibility("default"), export_name(#n)))
void *memset(void *d, int c, unsigned long n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
static int32_t lr[512];
static uint8_t blob[4096];
E(init) void init(void) { gb_init(); }
E(audio) int32_t *audio(void) { gb_render(lr, 256); return lr; }
E(frame) const uint16_t *frame(uint32_t ms) { return gb_frame(ms); }
E(btn) void btn(int b, int d) { gb_button(b, d); }
E(enc) void enc(int e, int n) { gb_encoder(e, n); }
E(key) void key(int k, int d, int v) { gb_key(k, d, v); }
E(ledb) uint32_t ledb(void) { return gb_button_leds(); }
E(ledk) uint32_t ledk(void) { return gb_key_leds(); }
E(buf) uint8_t *buf(void) { return blob; }
E(tdirty) int tdirty(void) { int u; return gb_pat_dirty(&u); }
E(tget) uint32_t tget(int i) { uint32_t n, g, k; const uint8_t *p = gb_pat(i, &n, &g); for (k = 0; k < n; k++) blob[k] = p[k]; gb_pat_saved(i, g, 1); return n; }
E(tput) int tput(int i, uint32_t n) { return gb_pat_load(i, blob, n); }
E(restart) void restart(void) { gb_restart(); }
E(opts) uint32_t opts(void) { return gb_opts(); }
E(setopts) void setopts(uint32_t v) { gb_set_opts(v); }
