S=/mnt/nvme0n1p1/instinct-coop/tst
x(){ i=$1; shift; DISPLAY=$(cat $S/disp-$i) timeout 5 xdotool "$@"; }
now(){ tail -1 /mnt/nvme0n1p1/instinct-coop/host/coop.log | cut -d" " -f1; }
echo "$(now) hostitel couva"; x host keydown s; sleep 1.5; x host keyup s
for n in $(seq 1 14); do sleep 1; grep -qa "oziven" /mnt/nvme0n1p1/instinct-coop/host/coop.log && break; done; sleep 2
