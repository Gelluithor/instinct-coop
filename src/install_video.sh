#!/bin/bash
# vlozi prevedena videa do host/ a client/ (jako nove soubory, puvodni pevne odkazy se nemeni)
T=$(cd "$(dirname "$0")/.." && pwd); cd $T/video
find . -name '*.avi' -printf '%P\n' | while read -r f; do for i in host client; do d="$T/$i/gameres/$f"; [ "$f" -ef "$d" ] || { ln -f "$f" "$d.new" && mv -f "$d.new" "$d"; }; done; done
