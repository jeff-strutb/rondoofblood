#!/bin/zsh
# sidebyside.sh KEY: the original's picture (left, rows 3-226) and the port's (right) of one room run by roomverify.py -> build/rooms_run/verify/KEY/side.png
T=$(cd $(dirname $0)/../../..; pwd); K=$1; D=$T/build/rooms_run/verify/$K; M=$T/build/snes/measure/room_$K
L=room; [ -f $M/room.ppm ] || L=entered
sips -s format png $M/$L.ppm --out $D/pce.png >/dev/null
ffmpeg -y -loglevel error -i $D/pce.png -i $D/room.png -filter_complex "[0:v]crop=256:224:0:3[a];[a][1:v]hstack" $D/side.png
