S=/mnt/nvme0n1p1/instinct-coop/tst; T=/mnt/nvme0n1p1/instinct-coop; rm -f $S/s-*.png; A="host client client3 client4"
d(){ DISPLAY=$(cat $S/disp-$1) timeout 6 "${@:2}"; }
for n in $(seq 1 25); do [ $(grep -a 'telo hrace: vlastni=true' $T/client*/coop.log | cut -d: -f1 | sort -u | wc -l) = 3 ] && break; sleep 1; done; sleep 5
sh(){ for i in $A; do (d $i xdotool mousemove_relative -- $(($1%2*4-2)) 0; d $i import -window "DS2 | Instinct" -resize 50% $S/s-$1$i.png) & done; wait; }
sh 1; k=(w s a d); j=0; for i in $A; do (d $i xdotool keydown ${k[$j]}; sleep 1; d $i xdotool keyup ${k[$j]}) & j=$((j+1)); done; wait; sleep 1; sh 2
for i in $A; do (for m in 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do d $i xdotool mousemove_relative -- 60 0; done) & done; wait; sleep 1; sh 3
magick montage $S/s-?*.png -tile 4x3 -geometry 400x300+2+2 $S/mont.png
