#!/bin/sh
# Stage the toolchain inside the repo. Nothing is installed on the host.
#
#   ./setup.sh            the assembler, then check and split the disc
#   ./setup.sh cc65       one component (cc65, disc, pce, bsnes, snestools, asar)
#   ./setup.sh snes       everything the SNES port's tools need (pce, bsnes, snestools, asar)
#
# Sources land in tools/toolchains/src/<name> at a pinned commit; build
# products in tools/toolchains/<name>/. Bumping a pin means rebuilding the
# image byte exact, so pins change deliberately and nowhere else.
set -eu
top="$(cd "$(dirname "$0")" && pwd)"
tc="$top/tools/toolchains"
mkdir -p "$tc/src"
jobs="$(sysctl -n hw.ncpu 2>/dev/null || nproc)"

CC65_URL=https://github.com/cc65/cc65
CC65_PIN=77b6484615427746e55fda2755c9cbc320a1fb51      # master, 2026-11-03
# The two emulator cores the SNES port is measured and proved on: the original on Mednafen's accurate
# PC Engine, the port on bsnes. Each is patched only to be inspected (tools/toolchains/patches/).
PCE_URL=https://github.com/libretro/beetle-pce-libretro
PCE_PIN=b96c11e095b6a40a412d2da02766ae1c3f4fd539       # master, 2026-11-03
BSNES_URL=https://github.com/bsnes-emu/bsnes
BSNES_PIN=78474e5d39f58872dc21aca18cf9eb583b147fe7     # master after v115

fetch() { # name url pin
    d="$tc/src/$1"
    if [ ! -d "$d/.git" ]; then
        git init -q "$d"
        git -C "$d" remote add origin "$2"
    fi
    if [ "$(git -C "$d" rev-parse -q --verify HEAD 2>/dev/null || true)" != "$3" ]; then
        git -C "$d" fetch -q --depth 1 origin "$3"
        git -C "$d" checkout -q --force "$3"
    fi
    # Local patches live in the repo and are applied on a clean checkout,
    # again whenever the patch set changes.
    pd="$tc/patches/$1"
    if [ -d "$pd" ] && ls "$pd"/*.patch >/dev/null 2>&1; then
        stamp="$(cat "$pd"/*.patch | shasum | cut -c1-40)"
        if [ "$(cat "$d/.patch-stamp" 2>/dev/null || true)" != "$stamp" ]; then
            git -C "$d" reset -q --hard "$3"
            git -C "$d" clean -qfd
            for p in "$pd"/*.patch; do git -C "$d" apply "$p"; done
            echo "$stamp" > "$d/.patch-stamp"
            touch "$d/.rebuild"
        fi
    fi
    return 0
}

build_cc65() {
    fetch cc65 "$CC65_URL" "$CC65_PIN"
    make -C "$tc/src/cc65/src" -j "$jobs" ca65 ld65 >/dev/null
    mkdir -p "$tc/cc65"
    for t in ca65 ld65; do
        cp "$tc/src/cc65/bin/$t" "$tc/cc65/.$t.new"
        mv "$tc/cc65/.$t.new" "$tc/cc65/$t"
    done
    "$tc/cc65/ca65" --version 2>&1 | head -1
}

build_pce() {
    fetch pce "$PCE_URL" "$PCE_PIN"
    mkdir -p "$top/build"
    # New patches: build from clean, so no object predates them.
    if [ -e "$tc/src/pce/.rebuild" ]; then
        make -C "$tc/src/pce" clean >/dev/null 2>&1
        rm "$tc/src/pce/.rebuild"
    fi
    # The SDK's libc++ warns on every file; the log keeps it, a failure shows it.
    make -C "$tc/src/pce" -j "$jobs" >"$top/build/pce-make.log" 2>&1 ||
        { tail -20 "$top/build/pce-make.log"; exit 1; }
    mkdir -p "$tc/pce"
    # Built into a new file and moved in: never overwrite a core a run is using.
    cp "$tc/src/pce/mednafen_pce_libretro.dylib" "$tc/pce/.core.new" 2>/dev/null ||
        cp "$tc/src/pce/mednafen_pce_libretro.so" "$tc/pce/.core.new"
    mv "$tc/pce/.core.new" "$tc/pce/mednafen_pce_libretro.dylib"
    echo "pce core: $(shasum "$tc/pce/mednafen_pce_libretro.dylib" | cut -c1-12)"
}

build_bsnes() {
    fetch bsnes "$BSNES_URL" "$BSNES_PIN"
    mkdir -p "$top/build"
    if [ -e "$tc/src/bsnes/.rebuild" ]; then
        make -C "$tc/src/bsnes/bsnes" target=libretro binary=library clean >/dev/null 2>&1 || true
        rm "$tc/src/bsnes/.rebuild"
    fi
    make -C "$tc/src/bsnes/bsnes" target=libretro binary=library -j "$jobs" >"$top/build/bsnes-make.log" 2>&1 ||
        { tail -20 "$top/build/bsnes-make.log"; exit 1; }
    mkdir -p "$tc/bsnes"
    cp "$tc/src/bsnes/bsnes/out/bsnes_libretro.dylib" "$tc/bsnes/.core.new" 2>/dev/null ||
        cp "$tc/src/bsnes/bsnes/out/bsnes_libretro.so" "$tc/bsnes/.core.new"
    mv "$tc/bsnes/.core.new" "$tc/bsnes/bsnes_libretro.dylib"
    echo "bsnes core: $(shasum "$tc/bsnes/bsnes_libretro.dylib" | cut -c1-12)"
}

# The port's own tools: the measure of the original (tools/snes/measure) and the harness that
# runs the port (tools/snes/snesbox). Both need a core's libretro.h, so the cores come first.
build_snestools() {
    out="$top/build/snes/tools"
    mkdir -p "$out"
    python3 -I "$top/tools/snes/measure/gencost.py" "$out/snescost.h"
    cc -O2 -Wall -Wextra -I "$tc/src/pce/libretro-common/include" -I "$out" \
        -o "$out/measure" "$top/tools/snes/measure/measure.c"
    cc -O2 -Wall -Wextra -I "$tc/src/bsnes/bsnes/target-libretro" \
        -o "$out/snesbox" "$top/tools/snes/snesbox/snesbox.c"
    echo "snes tools: built"
}

# The SPC700 assembler (asar) the sound driver is built with (tools/snes/sound/spc_asar.sh stages it at a pinned commit; ca65 has no SPC700 mode).
build_asar() {
    sh "$top/tools/snes/sound/spc_asar.sh"
}

disc() {
    python3 -I "$top/tools/rondo/disc.py"
    python3 -I "$top/tools/rondo/image.py"
}

if [ $# -eq 0 ]; then
    build_cc65
    disc
else
    for c in "$@"; do
        case "$c" in
            cc65) build_cc65 ;;
            disc) disc ;;
            pce) build_pce ;;
            bsnes) build_bsnes ;;
            snestools) build_snestools ;;
            asar) build_asar ;;
            snes) build_pce; build_bsnes; build_snestools; build_asar ;;
            *) echo "unknown component: $c" >&2; exit 2 ;;
        esac
    done
fi
