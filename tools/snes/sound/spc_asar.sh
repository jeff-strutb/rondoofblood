#!/bin/sh
# spc_asar.sh -- stage the SPC700 assembler: asar, at a pinned commit, built inside the repo like the other
# toolchains (setup.sh). ca65 has no SPC700 mode; asar does (arch spc700). Nothing is installed on the host.
#
#   sh tools/snes/sound/spc_asar.sh        source in tools/toolchains/src/asar, binary tools/toolchains/asar/asar
#
# ASAR_URL overrides where the pinned commit is fetched from (a local clone of asar works).
set -eu
top="$(cd "$(dirname "$0")/../../.." && pwd)"
tc="$top/tools/toolchains"
ASAR_URL="${ASAR_URL:-https://github.com/RPGHacker/asar}"
ASAR_PIN=6a6dbdaed8cb773e583052ce4f66375bd896c3a1      # master, 2024-03-13 (reports "Asar 1.91")
d="$tc/src/asar"
mkdir -p "$tc/src" "$tc/asar"
if [ ! -d "$d/.git" ]; then
    git init -q "$d"
    git -C "$d" remote add origin "$ASAR_URL"
fi
if [ "$(git -C "$d" rev-parse -q --verify HEAD 2>/dev/null || true)" != "$ASAR_PIN" ]; then
    git -C "$d" fetch -q --depth 1 origin "$ASAR_PIN"
    git -C "$d" checkout -q --force "$ASAR_PIN"
fi
b="$tc/src/asar-build"
cmake -S "$d/src/asar" -B "$b" -DCMAKE_BUILD_TYPE=Release -DASAR_GEN_DLL=OFF -DASAR_GEN_LIB=OFF -DASAR_GEN_EXE=ON >/dev/null
cmake --build "$b" --target asar-standalone -j "$(sysctl -n hw.ncpu 2>/dev/null || nproc)" >/dev/null
f="$(find "$b" -name asar -type f -perm -u+x | head -1)"
cp "$f" "$tc/asar/.asar.new"
mv "$tc/asar/.asar.new" "$tc/asar/asar"
"$tc/asar/asar" --version | head -1
