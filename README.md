# Ghost Beat

Firmware für den M-VAVE FM-1 von Owi Mahn: ein Step-Sequencer für minimale und experimentelle Musik, in dem jeder Schritt seine eigene Wahrscheinlichkeit hat (neu gesetzt 90 %).

- 64 Instrumente in 8 Gruppen: BODY, SNAP, TICK, GLITCH, LOW, TONE, DRIFT, FIELD. Alles wird auf dem FM-1 gerechnet, ohne Samples
- Jedes Instrument hat sein eigenes Raster (1/4 bis 1/32, Triolen, Quintolen, Septolen) und seine eigene Länge (1 bis 32 Schritte)
- Der LFO ist ein Feld aus Perlin-Noise: Zeit in der einen, die 8 Instrumente einer Gruppe in der anderen Richtung
- Keine Animationen, alle Werte bewegen sich mit Ease

Status: v0.03, im Simulator geprüft, noch nicht auf einem echten FM-1.

## Bauen

`base/` ist fm1-base (Stand 548a2b0, mit `--recursive`). `./build.sh` baut die Firmware (JIELI_TOOLCHAIN, AC79_SDK), `sh port/web/build.sh` die Browser-Fassung,
`python3 web/build.py app/build/ghostbeat.fwsc installer.html` den Installer.

    cc -std=gnu99 -O2 core/*.c tests/ui.c -lm -o ui && ./ui
    cc -std=gnu99 -O2 core/*.c tests/cores.c -lm -o cores && ./cores
    cc -std=gnu99 -O2 -DGB_TRACE core/*.c tests/seq.c -lm -o seq && ./seq

## Dank

MIT-Lizenz. Darunter arbeiten [fm1-base](https://github.com/charlesvestal/fm1-base) von Charles Vestal und [felucca-bsp](https://github.com/hugelton/felucca-bsp)
von Leo Kuroshita, Hügelton Instruments (beide MPL-2.0). Echo, Raum, Limiter, Sägezähne und die Strichschrift stammen aus [OM-2](https://github.com/ascorbin/om-2).
Die Startwerte des Bildschirms sind aus [h1](https://github.com/jakehandy/h1) von Jake Handy (MIT).
