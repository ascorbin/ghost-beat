# Ghost Beat

A firmware for the M-VAVE FM-1 synthesizer by Owi Mahn: a step sequencer for minimal and experimental music in which every step has its own chance (90 % when it is new).

![All sixteen screens](docs/screens.png)

- 64 instruments in 8 groups: BODY, SNAP, TICK, GLITCH, LOW, TONE, DRIFT, FIELD. Everything is worked out on the FM-1, there are no samples
- Every instrument has its own grid (quarters to 32nds, triplets, quintuplets, septuplets) and its own length (1 to 32 steps)
- The LFO is a field of Perlin noise: time in one direction, the eight instruments of a group in the other
- One light blue, thin lines, text. No animations, but every value moves with ease

**Install it from the browser, with a manual:** [owimahn.de/ghost-beat](https://owimahn.de/ghost-beat/)

Status: v0.03, an early test version. Use it at your own risk.

## Build

`base/` is [fm1-base](https://github.com/charlesvestal/fm1-base) (commit 548a2b0), so clone with `--recursive`.

- `./build.sh` makes the firmware (needs `JIELI_TOOLCHAIN` and `AC79_SDK`; fm1-base has scripts that fetch them)
- `sh port/web/build.sh` makes a version that plays in a browser
- `sh tools/build_rfm1.sh` makes the `.rfm1` for RemoteFM1 on iPhone and iPad
- `web/site/build.py` makes the page on owimahn.de, `web/build.py` a German installer in one file

Tests need only a C compiler:

    cc -std=gnu99 -O2 core/*.c tests/ui.c -lm -o ui && ./ui
    cc -std=gnu99 -O2 core/*.c tests/cores.c -lm -o cores && ./cores
    cc -std=gnu99 -O2 -DGB_TRACE core/*.c tests/seq.c -lm -o seq && ./seq

## Thanks

MIT licence, the installers MPL-2.0. Underneath work [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal and [felucca-bsp](https://github.com/hugelton/felucca-bsp)
by Leo Kuroshita, Hügelton Instruments (both MPL-2.0). Echo, space, limiter, saws and the line lettering come from [OM-2](https://github.com/ascorbin/om-2).
The screen's start-up values are from [h1](https://github.com/jakehandy/h1) by Jake Handy (MIT). M-VAVE and FM-1 are trademarks of their owners.
