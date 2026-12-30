#!/bin/bash
# duo.sh [mapa] [sekund po pripojeni]
T=/mnt/nvme0n1p1/instinct-coop; S=/mnt/nvme0n1p1/instinct-coop/tst; ALL="host client $EXTRA"; M=${1:-urban_full}; X=${2:-14}
W="/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Proton 11.0/files/bin"
stop(){ for i in $ALL; do WINEPREFIX=$T/pfx-$i/pfx timeout 10 "$W/wineserver" -k 2>/dev/null; done; }
stop; rm -f $S/host-*.png $S/client*-*.png $S/both.png $S/win-*.png $T/*/coop.log; cd $T; t0=$SECONDS
# volitelny testovaci Lua kod jen pro hostitele; cisty stav obnovuje kazdy beh
AP=gameres/scripts/engine/prototypes/actors/actor_player.lua
cp --remove-destination $T/src/lua/engine/prototypes/actors/actor_player.lua $T/host/$AP
for i in $ALL; do cp -r --remove-destination $T/src/lua/instinct/. $T/$i/gameres/scripts/instinct/; cp -r --remove-destination $T/src/lua/engine/. $T/$i/gameres/scripts/engine/
  printf "jmeno=Hráč $i\njmenovky=1\nsprint=${ON:-1}\nskluz=${ON:-1}\ndual=${ON:-1}\nmireni=${ON:-1}\nai=${ON:-1}\ndodelana=${ON:-1}\nnezranit=${ON:-1}\nozivit=${ON:-1}\nobtiznost=${ON:-1}\nzpomal=${ON:-1}\nstrelba=${ON:-1}\nskok=${ON:-1}\nobraz=${OBR:-1}\nhud=1\nuder=1\nznacky=1\nvyklon=1\nzasahy=1\nstatistiky=1\ncesta=1\nukladat=1\nsmer=1\nmys=1\ntitulky=2\nfov=106\nmireni_citl=100\nstupen=${STUPEN:-1}\n" > $T/$i/coop.cfg
  [ -n "$LUA_TEST" ] && sed 's/\r*$/\r/' $LUA_TEST >> $T/$i/gameres/scripts/instinct/coop_dodelana.lua; done
export PULSE_SERVER=unix:/nonexistent PIPEWIRE_REMOTE=nonexistent ALSA_CONFIG_PATH=/dev/null
# kazda instance ve vlastnim neviditelnem gamescope, nizka priorita
gs(){ i=$1; shift; nohup setsid nice -n 19 ionice -c3 taskset -c 9-11 gamescope --backend headless -W 800 -H 600 -w 800 -h 600 -r ${FPS:-15} -- bash -c 'echo $DISPLAY > '$S'/disp-'$i'; exec ./run.sh '$i' "$@"' x "$@" > $S/$i.log 2>&1 & }
rm -f $S/disp-*
COOP_CAS=$CAS_H FPS=${FPS_H:-15} gs host -startmap $M
sleep ${GAP:-9}
COOP_CAS=$CAS_C FPS=${FPS_C:-15} gs client -exec_cmd "connect 127.0.0.1"
for i in $EXTRA; do gs $i -exec_cmd "connect 127.0.0.1"; done
until grep -aq "Game Started" $T/host/coop.log 2>/dev/null; do sleep .3; e=$((SECONDS-t0)); [ $e -gt 40 ] && echo "HOST timeout" && break; [ $e -gt 6 ] && ! pgrep -f "^./instinct.exe" >/dev/null && echo "HOST umrel" && { tail -30 $T/host/coop.log; stop; exit 1; }; done
echo "host ve hre po $((SECONDS-t0)) s"

for n in $(seq 1 25); do sleep 1; grep -aqE 'CL: (Connected|disc|Can|Conn.*rej)|!! ' $T/client/coop.log 2>/dev/null && break; grep -aq '!! ' $T/host/coop.log && break; done; for n in $(seq 1 $X); do sleep 1; grep -aqs "!! " $T/*/coop.log && { echo "PAD v logu"; break; }; done
[ -n "$ACT" ] && bash $ACT
for i in $ALL; do echo "$i: pred ukoncenim padu $(grep -ac "!! " $T/$i/coop.log)"; done
P=; for i in $ALL; do DISPLAY=$(cat $S/disp-$i) timeout 8 import -window "DS2 | Instinct" $S/win-$i.png & P="$P $!"; done; wait $P 2>/dev/null
magick $S/win-host.png $S/win-client.png +append $S/both.png 2>/dev/null
pgrep -af '^./instinct.exe'; [ -n "$KEEP" ] || stop; cp --remove-destination $T/src/lua/engine/prototypes/actors/actor_player.lua $T/host/$AP; echo "$((SECONDS-t0)) s"
