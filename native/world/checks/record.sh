#!/bin/sh
# an unattended run without a window: ./record.sh OUT UPDATES PRESSES [VAR=VALUE...]
D=$(cd "$(dirname "$0")/../../.." && pwd)/build/rondo/world; O=$1; U=$2; K=$3; shift 3; rm -rf "$O"; mkdir -p "$O"
exec env PORT_SAVEDIR="$O/save" RONDO_WORLD_AUTO=$K RONDO_WORLD_SHOTS="$O" RONDO_WORLD_TIMES=1 "$@" "$D/app/rondo.app/Contents/MacOS/rondo" --headless --updates $U ${INPUT:+--input "$INPUT"}
