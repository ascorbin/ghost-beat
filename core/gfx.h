/* Ghost Beat's picture: one light blue on black, lines one pixel thin, text, inverted text. RGB565, high byte first. */
#pragma once
#include "m.h"
#define W 240
#define H 240
typedef struct { f32 x, y; } V2;
enum { BG, DIM, MID, BLUE, LIT, NCOL };  /* black, three light blues from faint to full, and the brightest */
extern uint16_t gb_fb[2][W * H];
void g_target(int which);
void g_bright(int pct);
void g_clear(void);
void g_fill(int x, int y, int w, int h, int c);
void g_box(int x, int y, int w, int h, int c);
void g_h(int x, int y, int w, int c);
void g_v(int x, int y, int h, int c);
void g_dots(int x, int y, int w, int step, int c);
void g_line(f32 x0, f32 y0, f32 x1, f32 y1, int c);
void g_poly(const V2 *p, int n, int closed, int c);
void g_ring(f32 x, f32 y, f32 r, int c);
int g_tw(const char *s, f32 u);
void g_text(const char *s, int x, int y, f32 u, int c, int al);     /* al 0 left, 1 middle, 2 right; 7 u high */
int g_inv(const char *s, int x, int y, f32 u, int c, int al);       /* inverted: black in a filled field; its width */
char *g_num(char *d, int v);
char *g_str(char *d, const char *s);
