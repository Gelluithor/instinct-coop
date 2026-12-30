#!/bin/bash
# net2.sh [mapa] [sekund] [act] - dva launchery spojene kodem
T=/mnt/nvme0n1p1/instinct-coop; cd $T/lt; clean(){ for w in host client; do WINEPREFIX=$T/lt/$w-data/instinct-coop/proton/pfx "/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Proton 11.0/files/bin/wineserver" -k 2>/dev/null; done; [ -n "$1" ] && { sleep 1.5; tail -n 3 host.out client.out | sed 's/[0-9a-f]\{60\}/…/'; }; pkill -f "^$T/launcher/target-zig/.*/instinct-coop "; sleep 1; }
clean; rm -f *.out s-*.png mont.png */coop.log
(timeout 112 $T/src/lt.sh host hostuj ${1:-urban_full} > gs-h.log 2>&1 &); for i in $(seq 60); do C=$(grep -oE '[0-9a-f]{64}' host.out 2>/dev/null| tail -1); [ -n "$C" ] && break; sleep .5; done
if [ -n "$WIN" ]; then D=$T/lt/client-data/instinct-coop; A=$D/proton/pfx/drive_c/users/steamuser/AppData/Local/instinct-coop; mkdir -p $A; echo ok > $A/directplay.ok; (cd $T/lt; STEAM_COMPAT_DATA_PATH=$D/proton STEAM_COMPAT_CLIENT_INSTALL_PATH=$HOME/.local/share/Steam SteamAppId=3061920 SteamGameId=3061920 PULSE_SERVER=unix:/nonexistent INSTINCT_RES=800x600 INSTINCT_DIR=/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Instinct INSTINCT_COOP_DIR=$T/lt/client setsid nice -n 19 taskset -c 8-11 timeout $((108-SECONDS)) gamescope --backend headless -W 800 -H 600 -w 800 -h 600 -r 15 -- bash -c 'echo $DISPLAY > disp-client; unset WAYLAND_DISPLAY; exec "$@" > client.out 2>&1' x "/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Proton 11.0/proton" run $T/launcher/target-win/x86_64-pc-windows-gnullvm/release/instinct-coop.exe pripoj $C Kamarad > gs-c.log 2>&1 &); else
(timeout $((108-SECONDS)) $T/src/lt.sh client pripoj $C Kamarad > gs-c.log 2>&1 &)
fi
for i in $(seq 70); do grep -aq 'vlastni=true' client/coop.log 2>/dev/null && break; [ -n "$(grep -a CHYBA *.out)" ] && break; sleep 1; done; echo "spoluhra po $SECONDS s"; sleep ${2:-12}; [ -n "$3" ] && bash $3
for w in host client; do DISPLAY=$(cat disp-$w) timeout 6 import -window "DS2 | Instinct" -resize 50% s-$w.png; done; magick s-host.png s-client.png +append mont.png
echo == HOST; sed 's/[0-9a-f]\{60\}/…/' host.out; echo == CLIENT; cat client.out; for w in host client; do echo "-- $w"; grep -aE '!!|onnected|Started|oruc|new_client|gone|sit: zprav|FIX1[56]' $w/coop.log | tail -14 | cut -c1-140; done
clean 1
