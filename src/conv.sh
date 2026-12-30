#!/bin/bash
# prevod AVI (Indeo5) -> MJPEG do instinct-coop/video/, puvodni soubory nemeni
T=/mnt/nvme0n1p1/instinct-coop; cd $T/host/gameres; export T
one(){ o=$T/video/$1; [ -f "$o" ] && exit 0; mkdir -p "$(dirname "$o")"; ffmpeg -nostdin -y -v error -threads 1 -i "$1" -an -c:v mjpeg -q:v 7 -pix_fmt yuvj420p -f avi "$o.part" && mv "$o.part" "$o"; }
export -f one; find . -name '*.avi' -printf '%P\0' | xargs -0 -P 3 -I{} bash -c 'one "$1"' _ {}
echo HOTOVO
