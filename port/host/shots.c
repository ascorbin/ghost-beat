/* every page into one file of raw pictures */
#include <stdio.h>
#include <string.h>
#include "../../core/gb.h"
#include "../../core/state.h"
static int32_t lr[512];
static uint32_t ms = 1000;
static const uint16_t *go(int n) { const uint16_t *p = 0; while (n--) { int i; for (i = 0; i < 6; i++) gb_render(lr, 256); p = gb_frame(ms += 33); } return p; }
int main(int c, char **v)
{
    static const struct { const char *p; int d, l; } S[] = {{"splash", 0, 0}, {"home", 0, 42}, {"notes", 0, 32}, {"time", 2, 11}, {"ghost", 0, 19}, {"sound", 0, 40}, {"env", 0, 48}, {"lfo", 3, 63}, {"fx", 1, 40}, {"glo", 0, 32}, {"room", 1, 40}, {"scale", 2, 38}, {"sys", 0, 0}, {"mix", 0, 42}, {"tools", 0, 42}, {"pats", 0, 0}};
    FILE *f = fopen(v[1], "wb");
    int i;
    (void)c; gb_stats(30, 40, 2);
    gb_init();
    for (i = 0; i < 16; i++) {
        if (i) { gb_init(); go(2); gb_panic(); go(2); gb_set_current(S[i].d | 100 << 8); }
        gb_show(S[i].p, S[i].l);
        if (i) { eng_play(1); go(43 + i * 3); gb_show(S[i].p, S[i].l); if (i == 1 || i == 2) gb_encoder(E_SELECT, 2); if (i == 3) { gb_encoder(E_K3, -13); } if (i == 4) { gb_encoder(E_K2, 10); gb_encoder(E_K3, 15); gb_encoder(E_K4, 20); } if (i == 5) gb_encoder(E_K3, 10); if (i == 7) gb_encoder(E_K3, 25); if (i == 8) gb_encoder(E_K3, -10); if (i == 9) { gb_encoder(E_K3, -8); } if (i == 12) gb_midi(0x92, 38, 90); if (i == 14) gb_key(0, 1, 100), gb_key(0, 0, 0); }
        fwrite(go(i == 14 ? 60 : i ? 14 : 2), 2, 57600, f);
    }
    fclose(f);
    return 0;
}
