#!/bin/bash
# inst.sh instance mapa [lua] [act] - jedna neviditelna instance (host|client3|client4), konci hned po padu; lze pustit vic naraz
T=/mnt/nvme0n1p1/instinct-coop; S=$T/tst; I=$1; M=$2; LUA=$3; ACT=$4; cd $T
W="/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Proton 11.0/files/bin"; stop(){ WINEPREFIX=$T/pfx-$I/pfx timeout 10 "$W/wineserver" -k 2>/dev/null; }
stop; rm -f $I/coop.log $S/disp-$I $I/foto.txt; export PULSE_SERVER=unix:/nonexistent PIPEWIRE_REMOTE=nonexistent ALSA_CONFIG_PATH=/dev/null
R=engine/prototypes/actors/actor_player.lua; cp -r --remove-destination src/lua/engine/. $I/gameres/scripts/engine/
mkdir -p src/lua/instinct; cp -r --remove-destination src/lua/instinct/. $I/gameres/scripts/instinct/; [ -n "$CFG" ] && printf "$CFG" > $I/coop.cfg || printf "jmeno=Player-$I\njmenovky=1\nsprint=1\nskluz=1\ndual=1\nmireni=1\nai=1\ndodelana=1\nnezranit=1\nozivit=1\nobtiznost=1\nzpomal=1\nstrelba=1\nskok=1\nobraz=1\nhud=1\nuder=1\nznacky=1\nvyklon=1\nzasahy=1\nstatistiky=1\nsprint_klavesa=16\ncesta=1\nukladat=1\nsmer=1\nmys=1\ntitulky=2\nfov=${FOV:-0}\nmireni_citl=100\nstupen=${STUPEN:-1}\n" > $I/coop.cfg
[ -n "$LUA" ] && sed "s/\r*$/\r/" $LUA >> $I/gameres/scripts/instinct/coop_dodelana.lua
[ -n "$LUA" ] && { luac5.1 -p $I/gameres/scripts/instinct/coop_dodelana.lua || { echo "CHYBA SYNTAXE V TESTU"; exit 1; }; }
nohup setsid nice -n 19 ionice -c3 taskset -c 8-11 gamescope --backend headless -W ${GW:-800} -H ${GH:-600} -w ${GW:-800} -h ${GH:-600} -r ${FPS:-15} -- bash -c 'echo $DISPLAY > '$S'/disp-'$I'; exec ./run.sh '$I' "$@"' x -startmap $M > $S/$I.log 2>&1 &
ok=; for n in $(seq 1 ${LIM:-100}); do sleep .4; grep -aq '!! ' $I/coop.log 2>/dev/null && break; grep -aq 'Game Started' $I/coop.log 2>/dev/null && { ok=1; break; }; done
export DISPLAY=$(cat $S/disp-$I) I S T
if [ -n "$ok" ]; then for n in $(seq 1 60); do sleep .3; grep -aq 'UI play' $I/coop.log && { xdotool keydown Return; sleep .3; xdotool keyup Return; }; grep -aq 'telo hrace' $I/coop.log && break; done; sleep 1; [ -n "$ACT" ] && bash $ACT; else echo "NESPUSTILO SE"; fi
[ -n "$KEEP" ] && exit
stop; cp --remove-destination src/lua/$R $I/gameres/scripts/$R
