S=/mnt/nvme0n1p1/instinct-coop/tst; rm -f $S/s-*.png; export DISPLAY=$(cat $S/disp-host)
xdotool search --name . 2>/dev/null | while read w; do echo "$w $(xdotool getwindowname $w) $(xdotool getwindowgeometry $w | tr '\n' ' ')"; done
for n in 1 2 3; do timeout 6 import -window "DS2 | Instinct" -resize 50% $S/s-hosta$n.png & timeout 6 import -window root -resize 50% $S/s-hostb$n.png & wait; sleep 2; done
xdotool mousemove_relative -- 60 40; sleep 1; timeout 6 import -window "DS2 | Instinct" -resize 50% $S/s-hosta4.png;  timeout 6 import -window root -resize 50% $S/s-hostb4.png
magick montage $S/s-hosta?.png $S/s-hostb?.png -tile 4x2 -geometry 300x225+2+2 $S/mont.png
