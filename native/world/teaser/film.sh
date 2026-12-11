#!/bin/sh
# film.sh OUT: the teaser's shots, 1920 x 1080 at 60 a second, from the recorded run `richter` (about 9 GB in OUT).
# Needs tests/rondo/runs/richter/input: python3 tools/rondo/runs.py check richter. PYTHON names the Python with numpy
H=$(cd "$(dirname "$0")" && pwd); R=$(cd "$H/../../.." && pwd); mkdir -p "$1"; O=$(cd "$1" && pwd)
gunzip -c "$R/tests/rondo/runs/richter/terrain.gz" > "$O/terrain"
run() { env PORT_SAVEDIR="$O/save" RONDO_WORLD_AUTO=0 RONDO_WORLD_FREE=1 RONDO_WORLD_SHOTS="$O" RONDO_WORLD_SIZE=${SIZE:-1920x1080} \
    RONDO_WORLD_EVERY=${EVERY:-1} RONDO_TRACE_INPUT="$R/tests/rondo/runs/richter/input" RONDO_TRACE_OUT=/dev/null RONDO_TRACE_TERRAIN="$O/terrain" \
    RONDO_TRACE_TERRAIN_LOG="$O/terrain.log" RONDO_START_STAGE=-1 "$@" "$R/build/rondo/world/app/rondo.app/Contents/MacOS/rondo" --headless; }
${PYTHON:-python3} "$H/camera.py" "$O/camera.txt" 92690 640 92700
run RONDO_WORLD_CAMERA="$O/camera.txt" RONDO_WORLD_RANGES=1140-1470,11225-11345,40890-40960,44810-44880,72385-72455,92695-93320
run RONDO_WORLD_RANGES=108945-109015            # Dracula, without the camera
