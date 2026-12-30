S=/mnt/nvme0n1p1/instinct-coop/tst; T=/mnt/nvme0n1p1/instinct-coop
f(){ rm -f $T/$1/foto.ppm; touch $T/$1/foto.txt; for n in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16; do sleep .15; [ -s $T/$1/foto.ppm ] && break; done; rm -f $T/$1/foto.txt; sleep .1; magick $T/$1/foto.ppm -flip $S/n5-$2.png; }
k(){ DISPLAY=$(cat $S/disp-$1) xdotool keydown $2; sleep .15; DISPLAY=$(cat $S/disp-$1) xdotool keyup $2; }
rm -f $S/n5-*.png; for n in $(seq 50); do grep -aq "ROZESTUP" $T/host/coop.log && break; grep -aq "!! " $T/*/coop.log && break; grep -aq "UI play" $T/host/coop.log && k host Return; sleep .5; done
k client h; sleep .8; f client 1c; f host 1h; for n in $(seq 30); do grep -aq "ZRANEN" $T/host/coop.log && break; sleep .25; done; f client 2c; f host 2h; k client w; for n in $(seq 45); do grep -aq "ulozeni: " $T/host/coop.log && break; sleep .4; done; f client 3c; f host 3h
montage $S/n5-?c.png $S/n5-?h.png -tile 3x -geometry 640x+2+2 $S/n5.png
for i in host client; do echo "== $i"; grep -aE 'CHYBA|ROZEST|VOJAK|ZRANEN|cesta |titul|TITUL|odkud|ulozeni|start:|MYS|COOP hrac|!! |FOV|CESTA' $T/$i/coop.log | cut -c1-140 | sort -u -k2 | sort -n | head -22; done
