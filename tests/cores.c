/* two cores must sound as one: every instrument, once on one core and once with half the voices handed to a second one */
#include <stdio.h>
#include <math.h>
#include "../core/state.h"
static int32_t lr[512];
static float a[2][120 * 512];
static int jobs;
static int run(void (*f)(uint32_t), uint32_t x) { f(x); jobs++; return 1; }
static int done(void) { return 0; }
int main(void)
{
    int l, c, k, i, bad = 0;
    double worst = -200;
    for (l = 0; l < NL; l++) {
        double d = 0, q = 0, r;
        for (c = 0; c < 2; c++) {
            gb_two_cores(c ? run : 0, c ? done : 0);
            gb_init(); eng_all_off();
            for (k = 0; k < 120; k++) {
                if (k % 30 == 10) eng_note(l, INST[l].note + k / 30 * 3, 100, 1);
                gb_render(lr, 256);
                for (i = 0; i < 512; i++) a[c][k * 512 + i] = (float)lr[i] / 8300000.0f;
            }
        }
        for (i = 0; i < 120 * 512; i++) { double e = a[0][i] - a[1][i]; d += e * e; q += a[0][i] * a[0][i]; }
        r = 10 * log10((d + 1e-20) / (q + 1e-12));
        if (r > worst) worst = r;
        if (r > -50) { bad++; printf("FAIL %s: %.1f dB\n", INST[l].name, r); }
    }
    printf("64 instruments, %d jobs, worst %.1f dB, %d failed\n", jobs, worst, bad);
    return bad != 0;
}
