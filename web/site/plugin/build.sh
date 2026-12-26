#!/bin/bash
# Packs the WordPress plugin: web/site/plugin/build.sh UP_FOLDER OUT.zip
set -e; here=$(cd "$(dirname "$0")" && pwd); up=$(realpath "$1"); out=$(realpath -m "$2"); t=$(mktemp -d); mkdir -p "$t/ghost-beat/files"
python3 "$here/../build.py" "$here/../../../app/build/ghostbeat.fwsc" "{{FILES}}" "$t/ghost-beat/page.html" https://github.com/ascorbin/ghost-beat
cp "$here/ghost-beat.php" "$t/ghost-beat/"; cp "$up"/ghost-beat-screens-003.webp "$up"/ghost-beat-preview.png "$up"/ghost-beat-v0-03-{firmware,source}.zip "$t/ghost-beat/files/"
rm -f "$out"; (cd "$t" && zip -qr "$out" ghost-beat); rm -r "$t"
