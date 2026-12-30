cd /mnt/nvme0n1p1/instinct-coop; I=$1; shift; for m in "$@"; do echo "### $m"; LIM=90 FPS=30 bash src/inst.sh $I $m tst/n3.lua tst/n3.sh 2>&1; done > tst/n3-$I.txt
