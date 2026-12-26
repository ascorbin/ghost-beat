#include "gfx.h"
uint16_t gb_fb[2][W * H] __attribute__((aligned(4))) GB_POOL;
static uint16_t *fb = gb_fb[0];
void (*g_idle)(void);                    /* asked often while a picture is drawn: the last one is on its way out */
static const uint32_t COL[NCOL] = {0x000307, 0x1A5270, 0x4BA3CC, 0x82DCFF, 0xE4F9FF};
static uint32_t nat[NCOL];               /* RGB565 */
static uint16_t raw[NCOL];               /* and with its bytes turned */
static inline uint16_t sw(uint32_t c) { return (uint16_t)(c >> 8 | c << 8); }
void g_target(int which) { fb = gb_fb[which & 1]; }
void g_bright(int pct)
{
    uint32_t b = (uint32_t)(64 + iclamp(pct, 0, 100) * 192 / 100);
    int i;
    for (i = 0; i < NCOL; i++) {
        uint32_t r = (COL[i] >> 16 & 255u) * b >> 8, g = (COL[i] >> 8 & 255u) * b >> 8, l = (COL[i] & 255u) * b >> 8;
        nat[i] = (r >> 3) << 11 | (g >> 2) << 5 | l >> 3; raw[i] = sw(nat[i]);
    }
}
void g_clear(void)
{
    uint32_t v = raw[BG], i, *d = (uint32_t *)(void *)fb;
    v |= v << 16;
    for (i = 0; i < W * H / 2; i += 4) { d[i] = v; d[i + 1] = v; d[i + 2] = v; d[i + 3] = v; }
}
void g_fill(int x, int y, int w, int h, int c)
{
    int x1 = imin(W, x + w), y1 = imin(H, y + h), i, j;
    uint16_t v = raw[c];
    x = imax(0, x);
    if (g_idle) g_idle();
    for (j = imax(0, y); j < y1; j++) { uint16_t *d = fb + j * W; for (i = x; i < x1; i++) d[i] = v; }
}
void g_h(int x, int y, int w, int c) { g_fill(x, y, w, 1, c); }
void g_v(int x, int y, int h, int c) { g_fill(x, y, 1, h, c); }
void g_box(int x, int y, int w, int h, int c)
{
    if (w < 1 || h < 1) return;
    g_h(x, y, w, c); g_h(x, y + h - 1, w, c); g_v(x, y, h, c); g_v(x + w - 1, y, h, c);
}
void g_dots(int x, int y, int w, int step, int c)
{
    int i;
    if (y < 0 || y >= H) return;
    for (i = imax(0, x); i < x + w && i < W; i += step) fb[y * W + i] = raw[c];
}
static void mix(int x, int y, uint32_t c, uint32_t a)            /* a 0..32 */
{
    uint32_t d, s;
    uint16_t *p;
    if (x < 0 || y < 0 || x >= W || y >= H || !a) return;
    p = fb + y * W + x;
    d = sw(*p); d = (d | d << 16) & 0x07E0F81Fu; s = (c | c << 16) & 0x07E0F81Fu;
    d = (d + ((s - d) * a >> 5)) & 0x07E0F81Fu;
    *p = sw((d | d >> 16) & 0xFFFFu);
}
/* one pixel thin and soft at its edges; straight ones are exact. Coordinates are pixel middles */
void g_line(f32 x0, f32 y0, f32 x1, f32 y1, int c)
{
    f32 dx = x1 - x0, dy = y1 - y0, g, t;
    int steep = absf(dy) > absf(dx), a, b, i;
    if (!(absf(x0) + absf(y0) + absf(x1) + absf(y1) < 4000.0f)) return;
    if (g_idle) g_idle();
    if (steep) { t = x0; x0 = y0; y0 = t; t = x1; x1 = y1; y1 = t; }
    if (x0 > x1) { t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; }
    dx = x1 - x0; g = dx > 0.01f ? (y1 - y0) / dx : 0;
    a = ifloor(x0 + 0.5f); b = ifloor(x1 + 0.5f);
    for (i = imax(a, 0); i <= b && i < 240; i++) {
        f32 y = y0 + g * ((f32)i - x0), f;
        int q;
        y = clampf(y, minf(y0, y1), maxf(y0, y1));
        q = ifloor(y); f = y - (f32)q;
        if (steep) { mix(q, i, nat[c], (uint32_t)((1 - f) * 32.5f)); mix(q + 1, i, nat[c], (uint32_t)(f * 32.5f)); }
        else { mix(i, q, nat[c], (uint32_t)((1 - f) * 32.5f)); mix(i, q + 1, nat[c], (uint32_t)(f * 32.5f)); }
    }
}
void g_poly(const V2 *p, int n, int closed, int c)
{
    int i;
    for (i = 0; i + 1 < n; i++) g_line(p[i].x, p[i].y, p[i + 1].x, p[i + 1].y, c);
    if (closed && n > 2) g_line(p[n - 1].x, p[n - 1].y, p[0].x, p[0].y, c);
}
void g_ring(f32 x, f32 y, f32 r, int c)
{
    int n = iclamp((int)(r * 1.1f), 8, 72), i;
    f32 px = x + r, py = y;
    for (i = 1; i <= n; i++) { f32 a = (f32)i / (f32)n, qx = x + r * sint(a + 0.25f), qy = y + r * sint(a); g_line(px, py, qx, qy, c); px = qx; py = qy; }
}
/* letters: OM-2's strokes on a grid of 5 x 7, here drawn exactly on it and one pixel thin */
static const char *glyph(char c)
{
    static const char *const AZ[26] = {"060110304146 0343", "06003041423303 3344453606", "4130100105163645", "00063645413000", "40000646 0333", "400006 0333", "41301001051636454323", "0006 4046 0343", "1030 2026 1636", "4045361605", "0006 400346", "000646", "0600234046", "06004640", "100105163645413010", "06003041423303", "100105163645413010 2446", "06003041423303 2346", "413010010213334445361605", "0040 2026", "000516364540", "002640", "0006234640", "0046 4006", "002340 2326", "00400646"};
    static const char *const N[10] = {"100105163645413010", "0120 2026 0646", "01103041420646", "0110304142334445361605 1333", "36300444", "400002324345361605", "4130100105163645443303", "004016", "13020110304142331304051636454433", "4313020110304145361605"};
    if (c >= 'A' && c <= 'Z') return AZ[c - 'A'];
    if (c >= '0' && c <= '9') return N[c - '0'];
    switch (c) {
    case '-': return "0343";
    case '+': return "0343 2125";
    case '/': return "0640";
    case '#': return "1016 3036 0242 0444";
    case '%': return "0640 0001 4546";
    case '>': return "104316";
    case '<': return "300336";
    case '=': return "0242 0444";
    case '.': return "2626";
    case ':': return "2222 2525";
    default: return "";
    }
}
static f32 adv(char c) { return c == ' ' || c == '.' || c == ':' ? 4.0f : 6.0f; }
int g_tw(const char *s, f32 u) { f32 w = 0; for (; *s; s++) w += adv(*s); return (int)(w * u + 0.5f) - 1; }
void g_text(const char *s, int x, int y, f32 u, int c, int al)
{
    f32 X = 0;
    if (al) x -= al == 1 ? g_tw(s, u) / 2 : g_tw(s, u);
    for (; *s; s++) {
        const char *z = glyph(*s);
        int first = 1, lx = 0, ly = 0, off = *s == '.' || *s == ':' ? -1 : 0;
        for (; *z; ) {
            int gx, gy;
            if (*z == ' ') { z++; first = 1; continue; }
            gx = x + ifloor((X + (f32)(z[0] - '0' + off)) * u + 0.5f); gy = y + ifloor((f32)(z[1] - '0') * u + 0.5f);
            if (!first) {
                if (gx == lx) g_v(gx, imin(gy, ly), imax(gy, ly) - imin(gy, ly) + 1, c);
                else if (gy == ly) g_h(imin(gx, lx), gy, imax(gx, lx) - imin(gx, lx) + 1, c);
                else g_line((f32)lx, (f32)ly, (f32)gx, (f32)gy, c);
            }
            lx = gx; ly = gy; first = 0; z += 2;
        }
        X += adv(*s);
    }
}
int g_inv(const char *s, int x, int y, f32 u, int c, int al)
{
    int pad = u < 1.4f ? 2 : 3, w = g_tw(s, u) + 2 * pad, h = (int)(6 * u + 0.5f) + 1 + 2 * pad;
    if (al) x -= al == 1 ? w / 2 : w;
    g_fill(x, y - pad, w, h, c);
    g_text(s, x + pad, y, u, BG, 0);
    return w;
}
char *g_num(char *d, int v)
{
    char b[12];
    int n = 0;
    if (v < 0) { *d++ = '-'; v = -v; }
    do b[n++] = (char)('0' + v % 10); while ((v /= 10) != 0);
    while (n) *d++ = b[--n];
    *d = 0;
    return d;
}
char *g_str(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
