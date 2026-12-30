T=/mnt/nvme0n1p1/instinct-coop; cd $T/lt; K=$1
setsid nice -n 19 taskset -c 5-7 gamescope --backend headless -W 820 -H 700 -w 820 -h 700 -r 15 -- bash -c 'echo $DISPLAY > '$T'/lt/disp-gui'$K'; unset WAYLAND_DISPLAY; exec env INSTINCT_KARTA='$K' XDG_DATA_HOME='$T'/lt/gui-data '$T'/launcher/target-zig/x86_64-unknown-linux-gnu/release/instinct-coop' > $T/lt/gui$K.log 2>&1 & P=$!
sleep 5; export DISPLAY=$(cat disp-gui$K); w=$(timeout 5 xdotool search --name "Instinct Co-op" | tail -1)
[ "$K" = 2 ] && { timeout 5 xdotool mousemove 250 340 click 1; sleep 1; timeout 5 xdotool key n; sleep 1; timeout 5 xdotool mousemove 250 215 click 1; sleep 1; }
timeout 8 import -window $w $T/tst/gui$K.png; kill -- -$P; wait $P 2>/dev/null
