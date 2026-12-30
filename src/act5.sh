S=/mnt/nvme0n1p1/instinct-coop/tst
x(){ i=$1; shift; DISPLAY=$(cat $S/disp-$i) timeout 9 xdotool "$@"; }
shot(){ DISPLAY=$(cat $S/disp-$1) timeout 6 import -window "DS2 | Instinct" -resize 50% $S/s-$2.png; }
rm -f $S/s-*.png
turn(){ for n in 1 2 3 4 5 6; do for m in 1 2 3 4 5 6; do x $1 mousemove_relative -- $2 0; sleep .04; done; sleep .5; shot $1 $1$n; done; }
turn host -60 & turn client 60 & wait
magick montage $S/s-host?.png $S/s-client?.png -tile 4x3 -geometry +2+2 $S/mont.png; magick $S/mont.png -gamma 1.6 $S/mont.png
