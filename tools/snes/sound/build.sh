#!/bin/sh
# build.sh -- the native sound: the SPC700 driver (asar), its RAM image from the disc (sounddata.py), the
# reference trace tool (psgref, the decompilation's own driver on the host), the test cart and its host.
# Everything goes into build/snes/sound/. Needs build/rondo/disc/track02.bin (tools/rondo/disc.py).
#   ASAR   asar 1.91 (default: the Stunt Race FX decomp's toolchain)
#   CORE   the patched bsnes libretro core, for soundbox
set -e
TOP=$(cd "$(dirname "$0")/../../.." && pwd)
HERE="$TOP/tools/snes/sound"
OUT="$TOP/build/snes/sound"
ASAR=${ASAR:-/Users/jeffreywilbur/projects/strutb/stuntracefx/tools/toolchains/asar/asar}
mkdir -p "$OUT"
rm -f "$OUT/driver.bin"
"$ASAR" --symbols=wla "$HERE/spc/driver.asm" "$OUT/driver.bin"
rm -f "$OUT/loader.bin"
"$ASAR" "$HERE/spc/loader.asm" "$OUT/loader.bin"          # the SPC700's loader (sound.s SpcUpload)
python3 "$HERE/sounddata.py"
cc -std=c11 -O2 -Wall "$HERE/brrenc.c" -o "$OUT/brrenc"
python3 "$HERE/voices.py"
python3 "$HERE/voices.py" --only 0A:0:0 --out "$OUT/voices-test.bin"
python3 "$HERE/sndgame.py"                                   # the native calls' tables (MSU-1 tracks, ported routines')
python3 -c "import sys; p=sys.argv[1]; b=open(p,'rb').read(); assert len(b) <= 0x20000; open(p,'wb').write(b + bytes(0x20000 - len(b)))" "$OUT/voices-test.bin"   # the test cart's four banks
cc -std=c11 -O1 -w -I "$TOP/src/rondo/include" -I "$TOP/syscard/include" "$HERE/ref/psgref.c" \
    "$TOP/src/rondo/audio/sound_driver.c" "$TOP/src/rondo/audio/sound_calls.c" -o "$OUT/psgref"
python3 "$HERE/flagmodel.py" tables
ca65 --cpu 65816 -I "$HERE/scpu" -D SND_MBOX='$0300' -o "$OUT/sound.o" "$HERE/scpu/sound.s"
ca65 --cpu 65816 -I "$HERE/scpu" -I "$OUT" --bin-include-dir "$OUT" -D SND_MBOX='$0300' -o "$OUT/main.o" "$HERE/test/main.s"
ld65 -C "$HERE/test/test.cfg" -o "$OUT/soundtest.sfc" "$OUT/main.o" "$OUT/sound.o"
LIBRETRO=${LIBRETRO:-/Users/jeffreywilbur/projects/strutb/stuntracefx/tools/toolchains/src/bsnes/bsnes/target-libretro}
cc -std=c11 -O2 -Wall -I "$LIBRETRO" "$HERE/test/soundbox.c" -o "$OUT/soundbox"
echo "built $OUT/soundtest.sfc"
