xdotool keydown Return; sleep .3; xdotool keyup Return; sleep 2; xdotool keydown Return; sleep .3; xdotool keyup Return
for n in $(seq 1 100); do grep -aqE 'KONEC|!! ' $T/$I/coop.log && break; [ $(grep -ao 'MOD cesta [a-z0-9_]*' $T/$I/coop.log | sort -u | wc -l) -gt 1 ] && { echo "PRESEL DO DALSI KAPITOLY"; break; }; sleep .3; done
grep -aE 'KONEC|CHYBA|!! |ODEMYKAM|TRIGGER |ZASEK ' $T/$I/coop.log | cut -c1-130 | tail -9; grep -a 'MOD cesta' $T/$I/coop.log | awk 'NR%24==1' | cut -c1-110 | tail -5; tail -1 $T/$I/coop.log | cut -c1-120
