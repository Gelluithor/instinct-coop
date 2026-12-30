foto(){ rm -f $T/$I/foto.ppm; touch $T/$I/foto.txt; for n in 1 2 3 4 5 6 7 8 9 10 11 12; do sleep .15; [ -s $T/$I/foto.ppm ] && break; done; rm -f $T/$I/foto.txt; sleep .1; magick $T/$I/foto.ppm -flip $S/$I-$1.png; }
kd(){ xdotool keydown $1; }; ku(){ xdotool keyup $1; }
