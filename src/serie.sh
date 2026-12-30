#!/bin/bash
# serie.sh mapa... - kazda cast ve dvou: preskocit cutsceny, chodit, strilet; vysledek do serie/
S=/mnt/nvme0n1p1/instinct-coop/tst; T=/mnt/nvme0n1p1/instinct-coop; O=$T/serie; mkdir -p $O
cat > $S/acts.sh <<'A'
S=/mnt/nvme0n1p1/instinct-coop/tst; T=/mnt/nvme0n1p1/instinct-coop
d(){ DISPLAY=$(cat $S/disp-$1) timeout 6 "${@:2}" 2>/dev/null; }
bad(){ grep -aqs '!! EXC' $T/host/coop.log $T/client/coop.log; }
# cutsceny koncit Enterem, dokud nemaji oba vlastni telo ve hre
for n in $(seq 1 14); do bad && exit; for i in host client; do d $i xdotool key --delay 120 Return; done; [ "$(grep -al 'vlastni=true' $T/host/coop.log $T/client/coop.log | wc -l)" = 2 ] && [ $n -gt 4 ] && break; sleep 1.2; done
for r in 1 2 3; do bad && break; for i in host client; do ( [ $i = host ] && k=w || k=s; d $i xdotool keydown $k; sleep 1.6; d $i xdotool keyup $k; d $i xdotool mousemove_relative -- 60 0; d $i xdotool mousedown 1; sleep .7; d $i xdotool mouseup 1; d $i xdotool key --delay 80 $((r+1)) ) & done; wait; sleep .5; done
A
for M in "$@"; do ACT=$S/acts.sh timeout 170 $S/duo.sh $M 6 > $O/$M.txt 2>&1; [ -f $S/both.png ] && magick $S/both.png -resize 50% $O/$M.png
 h=$T/host/coop.log; c=$T/client/coop.log; cp $h $O/$M.host.log; cp $c $O/$M.client.log 2>/dev/null
 echo "$M | pady: $(cat $h $c | grep -ac '!! EXC') | starty: $(grep -ac 'Game Started' $h) | tela: h$(grep -ac 'vlastni=true' $h) c$(grep -ac 'vlastni=true' $c) | postav: $(grep -ac 'nova postava' $h) | smrt/oziveni: $(grep -aciE 'oziven|smrt' $h) | $(grep -a '!! EXC' $h $c | head -2 | sed 's/.*coop.log://' | cut -c1-90 | tr '\n' ';')" | tee -a $O/vysledky.txt; done
