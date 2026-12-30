S=/mnt/nvme0n1p1/instinct-coop/tst
x(){ i=$1; shift; DISPLAY=$(cat $S/disp-$i) timeout 5 xdotool "$@"; }
now(){ tail -1 /mnt/nvme0n1p1/instinct-coop/host/coop.log | cut -d" " -f1; }
echo "$(now) klient drzi W"; x client keydown w; sleep 2; x client keyup w
echo "$(now) klient mys"; x client mousemove_relative 200 0; sleep 1
echo "$(now) hostitel drzi S"; x host keydown s; sleep 2; x host keyup s; sleep 1
