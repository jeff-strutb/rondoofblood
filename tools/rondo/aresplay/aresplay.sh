#!/bin/sh
# aresplay: the original game in ares v148 patched for testing (rondoofblood tools/toolchains/src/ares, built to build_rondo):
# key 1 saves a state to build/compare/states/ares (a file of its own each time), key 9 turns the player's invincibility on
# and off (as the native port's keys do, system/dev_state.h). The port's keys are bound where nothing else is: X is I, Z is II,
# Shift is select, Return is run, the arrows the directions. Its own settings file and saves are under build/compare/ares, so
# the installed ares is not touched; the backup memory starts as Jeff's 100% save (build/compare/states/pce.sav).
#
#   tools/rondo/aresplay/aresplay.sh [STATE]       STATE: an ares state (.bst) to start from
#
# The patched ares is built with:
#   cmake -S ares -B ares/build_rondo -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DARES_CORES=pce -DARES_SKIP_DEPS=ON \
#     -DENABLE_CCACHE=OFF -DENABLE_IPO=OFF "-DCMAKE_CXX_FLAGS=-I$PWD/ares/thirdparty/librashader/include" \
#     "-DCMAKE_OBJCXX_FLAGS=-I$PWD/ares/thirdparty/librashader/include" && cmake --build ares/build_rondo
set -e
here=$(cd "$(dirname "$0")/../../.." && pwd)
rondo="$here/../rondoofblood"
ares="$rondo/tools/toolchains/src/ares/build_rondo/desktop-ui/ares.app/Contents/MacOS/ares"
name="Akumajou Dracula X - Chi no Rondo (Japan)"
cue="$rondo/references/$name/$name.cue"
dir="$here/build/compare/ares"

mkdir -p "$dir/saves/PC Engine" "$here/build/compare/states/ares"
if [ ! -f "$dir/saves/PC Engine/$name.bram" ]; then
    cp "$here/build/compare/states/pce.sav" "$dir/saves/PC Engine/$name.bram"
fi
export RONDO_ARES_STATES="$here/build/compare/states/ares"
if [ -n "$1" ]; then
    exec "$ares" --settings-file "$dir/settings.bml" --system "PC Engine CD" \
        --setting "PCEngineCD/Firmware/System-Card-3.0.Japan=$rondo/build/rondo/system/syscard3.pce" \
        --setting "Paths/Saves=$dir/saves/" --rondo-state "$1" "$cue"
fi
exec "$ares" --settings-file "$dir/settings.bml" --system "PC Engine CD" \
    --setting "PCEngineCD/Firmware/System-Card-3.0.Japan=$rondo/build/rondo/system/syscard3.pce" \
    --setting "Paths/Saves=$dir/saves/" "$cue"
