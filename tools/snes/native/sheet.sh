#!/bin/zsh
# sheet.sh OUT KEY... : side-by-side pictures (original left, port right) of the named rooms stacked, by roomverify.py's runs
T=$(cd $(dirname $0)/../../..; pwd); O=$1; shift
a=(); for k in $@; do $T/tools/snes/native/sidebyside.sh $k; a+=(-i $T/build/rooms_run/verify/$k/side.png); done
ffmpeg -y -loglevel error $a -filter_complex "vstack=$#" $O
