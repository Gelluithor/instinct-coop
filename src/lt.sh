#!/bin/bash
# lt.sh host|client <parametry launcheru> - launcher v neviditelnem gamescope s vlastnimi daty
T=/mnt/nvme0n1p1/instinct-coop; w=$1; shift; export XDG_DATA_HOME=$T/lt/$w-data INSTINCT_COOP_DIR=$T/lt/$w PULSE_SERVER=unix:/nonexistent PIPEWIRE_REMOTE=nonexistent ALSA_CONFIG_PATH=/dev/null
RES=${RES:-800x600}; [ $w = host ] && export INSTINCT_PORT=6501

export INSTINCT_RES=${RES:-800x600}; exec setsid nice -n 19 ionice -c3 taskset -c 8-11 gamescope --backend headless -W ${RES%x*} -H ${RES#*x} -w ${RES%x*} -h ${RES#*x} -r ${FPS:-15} -- bash -c 'echo $DISPLAY > '$T/lt/disp-$w'; unset WAYLAND_DISPLAY; exec "$@" > '$T/lt/$w.out' 2>&1' x $T/launcher/target-zig/x86_64-unknown-linux-gnu/release/instinct-coop "$@"
