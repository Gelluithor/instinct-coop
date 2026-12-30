S=/mnt/nvme0n1p1/instinct-coop/tst
rm -f $S/s-*.png
for n in 1 2 3 4 5 6; do for i in host client; do (DISPLAY=$(cat $S/disp-$i) xdotool mousemove_relative -- $((n%2*8-4)) 0; DISPLAY=$(cat $S/disp-$i) timeout 6 import -window "DS2 | Instinct" -resize 50% $S/s-$i$n.png) & done; sleep ${STEP:-2.5}; done; wait
magick montage $S/s-host?.png $S/s-client?.png -tile 6x2 -geometry 266x200+2+2 $S/mont.png
