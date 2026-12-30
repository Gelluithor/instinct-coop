S=/mnt/nvme0n1p1/instinct-coop/tst; rm -f $S/s-*.png
for n in 1 2 3 4 5 6; do DISPLAY=$(cat $S/disp-host) timeout 6 import -window "DS2 | Instinct" -resize 50% $S/s-host$n.png; sleep ${STEP:-3}; done; magick montage $S/s-host?.png -tile 6x1 -geometry 266x200+2+2 $S/mont.png
