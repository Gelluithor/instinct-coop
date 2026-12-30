S=/mnt/nvme0n1p1/instinct-coop/tst; rm -f $S/s-*.png
d(){ DISPLAY=$(cat $S/disp-$1) timeout 6 "${@:2}"; }
sh(){ for i in host client; do (d $i xdotool mousemove_relative -- $(($1%2*4-2)) 0; d $i import -window "DS2 | Instinct" -resize 50% $S/s-$i$1.png) & done; wait; }
skip(){ d $1 xdotool keydown Return; sleep .4; d $1 xdotool keyup Return; }
sh 1; skip host; sleep 2; sh 2; skip client; skip host; sleep 2; sh 3; skip client; skip host; sleep 3; sh 4; d client xdotool keydown w; sleep 1.2; d client xdotool keyup w; sh 5; sleep 2; sh 6
magick montage $S/s-host?.png $S/s-client?.png -tile 6x2 -geometry 266x200+2+2 $S/mont.png
