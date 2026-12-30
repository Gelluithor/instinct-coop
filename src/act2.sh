S=/mnt/nvme0n1p1/instinct-coop/tst
x(){ i=$1; shift; DISPLAY=$(cat $S/disp-$i) timeout 5 xdotool "$@"; }
now(){ tail -1 /mnt/nvme0n1p1/instinct-coop/host/coop.log | cut -d" " -f1; }
echo "$(now) hostitel couva"; x host keydown s; sleep 1.5; x host keyup s; sleep 1
echo "$(now) klient couva 0.6 s"; x client keydown s; sleep 0.6; x client keyup s; sleep 1.5
