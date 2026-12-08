#!/bin/sh
# run.sh: the whole static terrain check as one command. Builds terraincheck in a private temporary folder and runs it; the exit status
# is 0 only if every map tile and terrain value of every stage, route and section equals the port's generated tables and the dump validation
# agrees. It touches nothing in the build folders and runs no game.
#
#   sh native/rondo/tools/terraincheck/run.sh                 (from the rondo-native checkout; any folder works)
#   NPCE_ROOT=/path/to/nativepce sh .../run.sh                (the nativepce checkout, default ../nativepce next to rondo-native)
#   sh .../run.sh -c cells.txt                                (also write every unequal cell, one per line)
#
# The sources it builds: terraincheck.c (+ validate.inc, refconst.h) with the port's own src/object/terrain_grid.c, src/data/terrain_tables.c and
# gen/{terrain,camera,system_lists,tile_script}_data.c, so the terrain values it compares are the port's real run-time answers.
set -e
here=$(cd "$(dirname "$0")" && pwd)
rondo=$(cd "$here/../.." && pwd)
npce=${NPCE_ROOT:-$rondo/../../../nativepce}
work=$(mktemp -d "${TMPDIR:-/tmp}/terraincheck.XXXXXX")
trap 'rm -rf "$work"' EXIT INT TERM
cd "$rondo"
cc -O2 -std=gnu11 -Wall -Wextra -I src -I tools/terraincheck -I "$npce/include" \
    tools/terraincheck/terraincheck.c src/object/terrain_grid.c src/data/terrain_tables.c \
    gen/terrain_data.c gen/camera_data.c gen/system_lists_data.c gen/tile_script_data.c -o "$work/terraincheck"
"$work/terraincheck" assets tools/terraincheck/dumps "$@"
