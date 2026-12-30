S=/mnt/nvme0n1p1/instinct-coop/tst; T=/mnt/nvme0n1p1/instinct-coop; export DISPLAY=$(cat $S/disp-host); rm -f $S/s-*.png
for n in 1 2 3 4 5 6 7; do p=$(pgrep -f '^./instinct.exe -startmap' | head -1); echo "t=$n pid=$p cpu=$(ps -o cputimes=,stat= -p $p) log=$(tail -1 $T/host/coop.log | cut -c1-60)"; xdotool mousemove_relative -- $((n%2*8-4)) 0; timeout 6 import -window "DS2 | Instinct" -resize 50% $S/s-host$n.png; sleep 2.5; done
magick montage $S/s-host?.png -tile 7x1 -geometry 228x171+2+2 $S/mont.png
