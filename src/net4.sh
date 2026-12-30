#!/bin/bash
# net4.sh [mapa] [sekund] [act] - 4 launchery (hostitel + 3 hraci) na jednom pocitaci
T=/mnt/nvme0n1p1/instinct-coop; cd $T/lt; A="host client p3 p4"
clean(){ for w in $A; do WINEPREFIX=$T/lt/$w-data/instinct-coop/proton/pfx "/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Proton 11.0/files/bin/wineserver" -k 2>/dev/null; done; sleep 1; pkill -f "^$T/launcher/target-zig/.*/instinct-coop "; sleep 1; }
clean; for w in p3 p4; do [ -d $w ] || { cp -al client $w; rm -rf $w/user_data $w/gameres/rpl; cp -r client/user_data $w/; cp -r client/gameres/rpl $w/gameres/; cp -a client-data $w-data; }; done
rm -f *.out s-*.png mont.png */coop.log; L=${LIMIT:-114}
(timeout $L $T/src/lt.sh host hostuj ${1:-urban_full} > gs-h.log 2>&1 &); for i in $(seq 60); do C=$(grep -oE '[0-9a-f]{64}' host.out 2>/dev/null| tail -1); [ -n "$C" ] && break; sleep .5; done
n=6502; for w in client p3 p4; do (INSTINCT_PORT=$n timeout $((L-SECONDS)) $T/src/lt.sh $w pripoj $C Hrac-$w > gs-$w.log 2>&1 &); n=$((n+1)); done
for i in $(seq 70); do [ "$(grep -al 'vlastni=true' client/coop.log p3/coop.log p4/coop.log 2>/dev/null | wc -l)" = 3 ] && break; sleep 1; done; echo "vsichni po $SECONDS s"; sleep ${2:-10}; [ -n "$3" ] && bash $3
for w in $A; do DISPLAY=$(cat disp-$w) timeout 6 import -window "DS2 | Instinct" -resize 50% s-$w.png & done; wait; magick montage s-host.png s-client.png s-p3.png s-p4.png -tile 2x2 -geometry +2+2 mont.png
sed 's/[0-9a-f]\{60\}/…/' host.out; for w in $A; do echo "-- $w"; grep -aE "${RE:-!!|onnected|Started|new_client|gone|umrel|oziven}" $w/coop.log | tail -n ${N:-9} | cut -c1-140; done; clean
