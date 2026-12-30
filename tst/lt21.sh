# lt21.sh mapa: v20 pres launcher se zpozdenim; pripojeny ma cestu na K a skok na G, velke titulky
T=/mnt/nvme0n1p1/instinct-coop; cd $T/lt; export FPS=30
W="/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Proton 11.0/files/bin/wineserver"
st(){ for w in host client; do WINEPREFIX=$T/lt/$w-data/instinct-coop/proton/pfx timeout 10 "$W" -k 2>/dev/null; done; }
st; rm -f host.out client.out */coop.log disp-host disp-client
INSTINCT_JAZYK=cs INSTINCT_NASTAVENI="stupen=3,fov=106" timeout 110 $T/src/lt.sh host hostuj $1 > gs-h.log 2>&1 & A=$!
for i in $(seq 60); do C=$(grep -oE '[0-9a-f]{64}' host.out 2>/dev/null | tail -1); [ -n "$C" ] && break; sleep .4; done
INSTINCT_JAZYK=en INSTINCT_NASTAVENI="k_cesta=75,k_skok=71,k_sprint=18,titulky=3,fov=120" INSTINCT_PORT=6502 timeout 105 $T/src/lt.sh client pripoj $C "Kamos" > gs-c.log 2>&1 & B=$!
for i in $(seq 120); do grep -aq "vsichni nacteno" host/coop.log 2>/dev/null && break; sleep .4; done
d(){ DISPLAY=$(cat disp-$1) xdotool "${@:2}"; }; k(){ d $1 keydown $2; sleep .15; d $1 keyup $2; }
sh(){ DISPLAY=$(cat disp-$1) timeout 8 import -window "DS2 | Instinct" $T/tst/lt21-$2.png; }
for i in 1 2 3 4 5; do d host key --delay 150 Return; sleep .5; done; sleep 2.5; rm -f $T/tst/lt21-*.png
k client k; sleep 1; sh client c1; k host h; sleep 1; sh host h1; d client keydown w; sleep .3; k client g; sleep .5; sh client c2; d client keyup w; sleep 1.5; d host key --delay 150 F5; sleep 1.5; d host key --delay 150 F8; for i in $(seq 40); do grep -aq "FIX21 zpatky" client/coop.log && break; sleep .5; done; sleep 3; k client k; sleep 1; d client keydown Tab; sleep .7; sh client c3; d client keyup Tab; d host keydown Tab; sleep .7; sh host h3; d host keyup Tab
montage $T/tst/lt21-c?.png $T/tst/lt21-h?.png -tile 3x -geometry 640x+2+2 $T/tst/lt21.png
for w in host client; do echo "== $w"; grep -aE 'CHYBA|!! |obtiznost hry|start:|titulky|TITUL|CESTA|MYS|FIX21|FOV|LAMPY|skok stranou' $w/coop.log | cut -c1-120 | head -14; grep -E 'klavesa|fov|stupen|titulky' $w/coop.cfg | tr '\n' ' '; echo; done; grep -E 'move_acc|move_dec' client/user_data/config_user/startup_autorun.cmd; ls -la client/gameres/coop_cesty.bin; st; sleep 1; kill $A $B 2>/dev/null
