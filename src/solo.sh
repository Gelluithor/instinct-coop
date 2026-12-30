#!/bin/bash
# solo.sh mapa [sekund ve hre]: jen hostitel, neviditelne; ACT jako u duo.sh
T=/mnt/nvme0n1p1/instinct-coop; S=/mnt/nvme0n1p1/instinct-coop/tst
W="/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Proton 11.0/files/bin"; stop(){ WINEPREFIX=$T/pfx-host/pfx timeout 10 "$W/wineserver" -k 2>/dev/null; }
stop; rm -f $T/host/coop.log $S/disp-host; cd $T; export PULSE_SERVER=unix:/nonexistent PIPEWIRE_REMOTE=nonexistent ALSA_CONFIG_PATH=/dev/null
AP=gameres/scripts/engine/prototypes/actors/actor_player.lua; cp --remove-destination src/lua/engine/prototypes/actors/actor_player.lua host/$AP; [ -n "$LUA_TEST" ] && { printf '\r\n'; cat $LUA_TEST; } >> host/$AP
nohup setsid nice -n 19 ionice -c3 taskset -c 9-11 gamescope --backend headless -W 800 -H 600 -w 800 -h 600 -r 15 -- bash -c 'echo $DISPLAY > '$S'/disp-host; exec ./run.sh host "$@"' x -startmap $1 > $S/host.log 2>&1 &
for n in $(seq 1 80); do sleep .4; grep -aq 'Game Started' $T/host/coop.log 2>/dev/null && break; done; sleep ${2:-3}; [ -n "$ACT" ] && bash $ACT; stop; cp --remove-destination src/lua/engine/prototypes/actors/actor_player.lua host/$AP
