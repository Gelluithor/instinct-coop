#!/bin/bash
# dis.sh soubor.asm od do
awk -v a="$2" -v b="$3" -F'\t' '{k=substr($1,1,8)} k>=a&&k<=b&&$3!=""&&$3!~/int3/{print $1,$3}' /mnt/nvme0n1p1/instinct-coop/tst/$1.asm
