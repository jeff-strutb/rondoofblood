#!/bin/sh
# pceplay.sh: the original game in pceplay (Beetle PCE, the patched Mednafen core paltrace uses): key 1 saves a state to
# build/compare/states/pce (paltrace's "load" takes it), key 9 turns the player's invincibility on and off. The backup memory is
# build/compare/states/pce.sav (Jeff's 100% save), written back as the window closes.
#   tools/rondo/pceplay/pceplay.sh [STATE]
set -e
here=$(cd "$(dirname "$0")/../../.." && pwd)
rondo="$here/../rondoofblood"
name="Akumajou Dracula X - Chi no Rondo (Japan)"
mkdir -p "$here/build/compare/states/pce"
exec "$here/build/pceplay/pceplay" --core "$rondo/tools/toolchains/pce/mednafen_pce_libretro.dylib" \
    --cue "$rondo/references/$name/$name.cue" --system "$rondo/build/rondo/system" \
    --sav "$here/build/compare/states/pce.sav" --states "$here/build/compare/states/pce" ${1:+--state "$1"}
