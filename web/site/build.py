#!/usr/bin/env python3
"""Ghost Beat's page on owimahn.de, one WordPress Custom HTML block: web/site/build.py FWSC UPLOADS_URL/ OUT [GITHUB_URL]"""
import sys, re, base64, hashlib, html, pathlib
fw, url, out = sys.argv[1:4]; gh = sys.argv[4] if len(sys.argv) > 4 else ""
here = pathlib.Path(__file__).resolve().parent; b = here.parent.parent / "base" / "web"
strip = lambda s: re.sub(r"^import .*?;\n", "", re.sub(r"^export\s+", "", s, flags=re.M), flags=re.M)
js = "".join(strip((b / f).read_text()) + "\n" for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js")) + (here / "installer.js").read_text().replace("{{SHA}}", hashlib.sha256(open(fw, "rb").read()).hexdigest())
S = [("Start", "switch it on", "The name and the version. Any key skips it."),
     ("Steps", "HOME", "The eight instruments of a group, one bar wide. How full a step is shows its chance; the frame is the step in hand."),
     ("One instrument", "SEQ", "All its steps large: note, chance, velocity. The keys play notes here, REC records them."),
     ("Time", "ARP", "Grid, number of steps, evenly spread hits, and shift. The circle is the loop."),
     ("Ghost", "ARP twice", "Chance for all steps at once, soft ghost hits in between, stray notes and loose timing."),
     ("Sound", "SEL", "Tune, color, shape and dirt of the instrument."),
     ("Envelope", "ENV", "How a sound fades in and out."),
     ("LFO", "LFO", "A field of Perlin noise. The eight instruments of a group are eight layers in it; SPREAD sets how far apart they move."),
     ("Echo and space", "FX", "Echo, space, panorama and level of the instrument."),
     ("Global", "GLO", "Tempo, swing, filter, and how much the kick pumps the rest."),
     ("Room", "GLO, then SELECT one step on", "Echo time, feedback, size of the space, fine tuning."),
     ("Scale", "GLO, then SELECT two steps on", "Root note, scale, key velocity, volume limit."),
     ("System and MIDI", "GLO, then SELECT three steps on", "MIDI channel, bend, mod wheel, brightness. The load figures in this picture are samples."),
     ("Mix", "hold SEQ", "All 64 instruments with mute, solo and level."),
     ("Edit", "hold EDIT", "Copy, paste, clear, undo, random, reverse, human, double, on the white keys 1 to 8."),
     ("Patterns", "hold HOME", "Eight patterns on the white keys 1 to 8. While it plays, the next one waits for the bar.")]
li = "".join(f'<li><span class="gb-pic" role="img" aria-label="Screen: {n}" style="background-position:{i%4*33.3333:.4f}% {i//4*33.3333:.4f}%"></span><b>{n}</b><span class="gb-key">{k}</span><br>{html.escape(d)}</li>' for i, (n, k, d) in enumerate(S))
p = (here / "page.html").read_text()
for k, v in {"SCREENS": li, "SHEET": url + "ghost-beat-screens-003.webp", "FW": url + "ghost-beat-v0-03-firmware.zip", "SRC": url + "ghost-beat-v0-03-source.zip",
             "GITHUB": f'<p>The source code is also on <a href="{gh}" target="_blank" rel="noopener">GitHub</a>.</p>' if gh else ""}.items(): p = p.replace("{{%s}}" % k, v)
p = "\n".join(l for l in p.split("\n") if l.strip())
# the script goes in as base64: WordPress rewrites & and < inside scripts
p += f'''
<script>
/* Ghost Beat's installer, MPL-2.0, from fm1-base (Charles Vestal, Leo Kuroshita). Readable source: the source ZIP, folder web/site */
(function(){{var b=atob("{base64.b64encode(js.encode()).decode()}");var u=Uint8Array.from(b,function(c){{return c.charCodeAt(0)}});import(URL.createObjectURL(new Blob([u],{{type:"text/javascript"}})));
var o=document.getElementById("gb");function fit(){{o.style.marginLeft="0px";var r=o.getBoundingClientRect();var over=r.right+16-document.documentElement.clientWidth;if(over>0)o.style.marginLeft=-Math.min(over,Math.max(0,r.left-16))+"px"}}fit();addEventListener("resize",fit)}})();
</script>
'''
open(out, "w").write(p); print(len(p), "bytes")
