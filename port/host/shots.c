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
    static const struct { const char *p; int d, l; } S[] = {{"splash", 0, 0}, {"home", 0, 0}, {"home", 0, 40}, {"home", 2, 8}, {"home", 3, 32}, {"notes", 0, 32}, {"notes", 2, 41}, {"sound", 0, 36}, {"env", 0, 40}, {"lfo", 3, 63}, {"fx", 1, 40}, {"time", 2, 9}, {"ghost", 3, 19}, {"glo", 0, 0}, {"room", 1, 0}, {"scale", 2, 0}, {"sys", 0, 0}, {"mix", 1, 18}, {"tools", 0, 0}, {"pats", 0, 0}};
    FILE *f = fopen(v[1], "wb");
    int i;
    (void)c;
    gb_init();
    for (i = 0; i < 20; i++) {
        if (i) { gb_panic(); go(2); gb_set_current(S[i].d | 100 << 8); }
        gb_show(S[i].p, S[i].l);
        if (i) { eng_play(1); go(40 + i * 3); gb_show(S[i].p, S[i].l); if (i == 9) { gb_encoder(E_K3, 30); } if (i == 5) gb_encoder(E_SELECT, 2); if (i > 6 && i < 18) gb_encoder(E_K2, 2); if (i == 16) gb_midi(0x92, 38, 90); }
        fwrite(go(i ? 8 : 2), 2, 57600, f);
    }
    fclose(f);
    return 0;
}
