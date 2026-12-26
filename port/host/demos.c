/* the four demos into WAVs, and how much of the time the sound takes here */
#include <stdio.h>
#include <math.h>
#include "../../core/state.h"
static int32_t lr[512];
int main(int c, char **v)
{
    int d, k, i;
    for (d = 0; d < 4; d++) {
        char nm[200]; FILE *f; uint32_t N = 44100 * 24 / 256, n = N * 1024, h[11] = {0x46464952, 36 + n, 0x45564157, 0x20746D66, 16, 0x20001, 44100, 176400, 0x100004, 0x61746164, n};
        double q = 0, pk = 0;
        gb_init(); gb_render(lr, 256); gb_panic(); gb_set_current(d | 100 << 8); for (k = 0; k < 400; k++) gb_render(lr, 256);
        sprintf(nm, "%s/demo%d.wav", c > 1 ? v[1] : "/tmp", d + 1); f = fopen(nm, "wb"); fwrite(h, 4, 11, f);
        eng_play(1);
        for (k = 0; k < (int)N; k++) { gb_render(lr, 256); for (i = 0; i < 512; i++) { double x = lr[i] / 8388608.0; int16_t o = (int16_t)(x * 32767); fwrite(&o, 2, 1, f); q += x * x; if (fabs(x) > pk) pk = fabs(x); } }
        fclose(f); printf("demo %d: rms %.1f peak %.1f, %u bytes packed\n", d + 1, 10 * log10(q / N / 512), 20 * log10(pk), (unsigned)pat_size(P));
    }
    return 0;
}
