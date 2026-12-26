/* how loud each of the 64 instruments is on its own: core/gains.h is made from this ("gains"), and a table */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../../core/state.h"
#ifdef GB_SOLO_WAV
#endif
static int32_t lr[512];
int main(int c, char **v)
{
    int l, k, i, gains = c > 1 && !strcmp(v[1], "gains");
    FILE *f = c > 1 && !gains ? fopen(v[1], "wb") : 0;
    for (l = 0; l < NL; l++) {
        double pk = 0, win = 0, best = 0, dc = 0, len = 0; int n = 0; float hist[9] = {0};
        gb_init(); gb_render(lr, 256); gb_panic(); for (k = 0; k < 500; k++) gb_render(lr, 256);
        P->g.pump = 0; for (k = 0; k < NL; k++) P->l[k].fx[0] = P->l[k].fx[1] = 0;
        P->l[l].fx[3] = 100; P->l[l].fx[2] = 50;
        for (k = 0; k < 40; k++) gb_render(lr, 256);
        eng_note(l, INST[l].note, 127, 1);
        for (k = 0; k < 420; k++) {
            double e = 0;
            if (k == 170) eng_note(l, INST[l].note, 0, 0);
            gb_render(lr, 256);
            for (i = 0; i < 256; i++) { double x = (lr[2 * i] + (double)lr[2 * i + 1]) / 2 / 8388608.0; e += x * x; dc += x; if (fabs(x) > pk) pk = fabs(x); n++; if (f) { int16_t o = (int16_t)(x * 32767); fwrite(&o, 2, 1, f); } }
            hist[k % 9] = (float)e; for (win = 0, i = 0; i < 9; i++) win += hist[i]; if (win > best) best = win; if (e / 256 > 1e-7) len = k * 256 / 44100.0;
        }
        best = sqrt(best / (9 * 256));               /* the loudest 52 ms */
        if (gains) { double want = l < 8 ? 0.30 : l < 16 ? 0.17 : l < 24 ? 0.12 : l < 32 ? 0.12 : l < 40 ? 0.24 : l < 48 ? 0.17 : 0.13, g = want / (best + 1e-6), h = (l < 8 ? 0.72 : 0.62) / (pk + 1e-6); fprintf(stdout, "%.3ff,%s", g < h ? g : h, l % 8 == 7 ? "\n" : " "); }
        else printf("%-6s %-7s rms %6.1f peak %6.1f dc %+.4f length %.2f s\n", GN[l >> 3], INST[l].name, 20 * log10(best + 1e-9), 20 * log10(pk + 1e-9), dc / n, len);
    }
    return 0;
}
