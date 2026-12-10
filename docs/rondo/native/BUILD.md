# Rondo of Blood on NativePCE: building and running

Verifier's record (`n-verify`). Engine: `/home/strutb/projects/strutb/nativepce` (API 1.2, `bac5b66`), never changed from
here. Each entry below gives the command and its result; nothing is listed as built until it was.

## Configure and build (prepared 2026-11-30, from `docs/nativepce.md`, `cmake/NpceGame.cmake`, `tools/npce-build`)

`native/rondo/CMakeLists.txt` adds the engine from `NPCE_ROOT` and calls `npce_game()`. Out of tree, from the repository
root, every command through the shared CPU queue (4 cores and 2G for a build, 2 cores and 1G for a run):

```bash
~/.claude/bin/cpu-run -j 4 -m 2G -- sh -c 'cmake -S native/rondo -B build/rondo/native/headless -G Ninja -DCMAKE_BUILD_TYPE=Release -DNPCE_ROOT=/home/strutb/projects/strutb/nativepce -DNPCE_HOST=null -DNPCE_RENDER=none && cmake --build build/rondo/native/headless -j "$CPU_RUN_JOBS"'
```

```bash
~/.claude/bin/cpu-run -j 4 -m 2G -- sh -c 'cmake -S native/rondo -B build/rondo/native/linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DNPCE_ROOT=/home/strutb/projects/strutb/nativepce -DNPCE_HOST=linux -DNPCE_RENDER=vulkan && cmake --build build/rondo/native/linux -j "$CPU_RUN_JOBS"'
```

These are the lines `tools/npce-build headless|linux native/rondo` runs, except that it builds into
`native/rondo/build/PLATFORM`; the lines above keep the build under `build/rondo/native/`. Headless run, and a window run
ended by `timeout` (exit 124):

```bash
mkdir -p build/rondo/native/shots-headless && (cd build/rondo/native/headless && ~/.claude/bin/cpu-run -j 2 -m 1G -- timeout 120 ./rondo --headless --updates 120 --shots ../shots-headless)
```

```bash
(cd build/rondo/native/linux && ~/.claude/bin/cpu-run -j 2 -m 1G -- timeout 8 ./rondo)
```

(The headless flags are those of nativeshvc's Aladdin build; they are confirmed against nativepce's `docs/api.md` when the
first build runs, and corrected here.)

## The game and the development aids

The game is plain C11 on the engine alone (PLAN.md section 8, rule 4): it reads no environment, opens no file but through the
engine's saves and assets, and includes no header outside the C standard's. The development aids are apart from it, each a
`dev_*.c` file under `src/`, and are built only with the CMake option `RONDO_DEV`: on by default in a Debug build, off in
any other. Without it CMake leaves the `dev_*.c` files out, their headers make every hook an empty inline function,
`STATE_KEEP` names no linker section, and the target is compiled as ISO C11 (`C_EXTENSIONS` off). With it the aids may use
the system's own calls (POSIX, the linker's sections), and the target takes the compiler's extensions.

| Aid | File | Asked for by |
|---|---|---|
| The run's log, and the watchdog's stack sample when updates stop | `system/dev_log.c` | always, in a build with the aids (`~/Library/Logs/Rondo/`, or `RONDO_LOG_FILE`) |
| Save states (key 1) and invincibility (key 9) | `system/dev_state.c` | `RONDO_STATE`, `RONDO_STATE_DIR` (STATES.md) |
| The recorded runs' test mode (docs/rondo/VERIFY.md section 5): the run's own save file, in memory, empty at the start | `system/dev_trace.c` | `RONDO_TRACE_INPUT`, `RONDO_TRACE_OUT`, `RONDO_TRACE_ENGINE_INPUT`, `RONDO_TRACE_END`, `RONDO_TRACE_FAST` (`N`: N times as fast, to watch in a window; `max`: as fast as it runs) |
| A live run's keyframe start (VERIFY.md section 5, "Segments") | `system/dev_keyframe.c` | `RONDO_TRACE_KEYS`, `RONDO_TRACE_START` |
| The recorded runs' terrain check (DEPARTURES.md, "The terrain ring") | `system/dev_terrain.c` | `RONDO_TRACE_TERRAIN`, `RONDO_TRACE_TERRAIN_LOG` |
| The lockstep record and pad | `system/dev_record.c`, `system/dev_padmap.c` | `RONDO_DEV_RECORD`, `RONDO_DEV_PADMAP` |
| The development start | `system/dev_start.c` | `RONDO_START_STAGE` and the rest (BOOT.md) |
| The PSG record and replay | `audio/dev_psg.c` | `RONDO_DEV_PSG`, `RONDO_DEV_PSG_REPLAY` |
| The VRAM check | `video/video.c`, under `#ifdef RONDO_DEV` | `RONDO_DEV_VRAMCHECK`, `RONDO_DEV_DUMP` |

A build that traces the runs, or that Jeff plays with a log, is configured with `-DRONDO_DEV=ON` (`build/rondo/native/macos`
is). `RONDO_TRACE_ENGINE_INPUT=FILE` has the test mode also write the pads it fed by update, in the engine's `--input`
form, so that a build without the aids can be given the same run and compared with the one that traced it.

`native/checks/portable.sh [CC]` checks the rule: every game file (src/ less `dev_*.c`, and gen/) compiled alone with
`-std=c11 -pedantic -Wall -Wextra -Wvla` and `RONDO_DEV` unset, and no game file including a header outside the C
standard's. With a MinGW compiler (`x86_64-w64-mingw32-gcc`) it compiles against Windows's headers and the Microsoft
bit-field layout.

## Dependencies on this machine (checked 2026-11-30)

| Needed | State |
|---|---|
| cmake 4.2.3 (3.16+), ninja 1.13.2, gcc 15.2.0, python3 | present |
| Vulkan headers (`/usr/include/vulkan`, `vk_video`) | present, so `NPCE_VULKAN_INCLUDE` is not needed |
| Vulkan loader and driver | present: `libvulkan.so.1`; Mesa Dozen ICD (`/etc/vulkan/icd.d/dzn_icd.x86_64.json`, `/opt/mesa-dzn`), lavapipe, RADV |
| Linux host's libraries (`libX11.so.6`, `libasound.so.2`, `libvulkan.so.1`) | present; the host loads them with `dlopen`, so no development packages are needed (ALSA's `asoundlib.h` is absent and not required) |
| The engine's own shaders | precompiled in the engine (`src/render/vulkan/rr_spv.h`); no shader toolchain is needed unless the game passes `SHADERS` |
| `glslangValidator`, `spirv-cross`, `spirv-val` (for `tools/npce-shaders`, only if the game has `SHADERS`) | present |
| `glslc` | missing; not used by the engine's tools |
| `dxc` | missing; only a Direct3D 12 build needs it (Windows), not Linux or headless |
| Python for `tools/npce-icons` (the icon, `ICON icon/icon.png`) | present (`python3`); whether it needs Pillow is confirmed at the first build |

## Disc and card (2026-11-30)

`python3 -I tools/rondo/disc.py --check` (through `cpu-run -j 1 -m 1G`), set at `references/Akumajou Dracula X - Chi no Rondo (Japan)/`:
22 tracks, 221,262 sectors, 0 problems; both System Card images match their pinned SHA-1s. The J card (the target),
`[BIOS] Super CD-ROM System (Japan) (En) (v3.0).pce`: SHA-1 `79f5ff55dd10187c7fd7b8daab0b3ffbd1f56a2c`. `references/` is
gitignored.

## Beetle PCE core (2026-11-30, Jeff approved the download)

Cloned `https://github.com/libretro/beetle-pce-libretro.git` into `references/beetle-pce` (gitignored), checked out
`974fe085a9842be2069afc95beaf469a90e9ae44`, `rsync -a --delete --exclude .git` into `build/beetle-pce/src/`, then
`~/.claude/bin/cpu-run -j 8 -m 4G -- sh -c 'make -C build/beetle-pce/src -j"$CPU_RUN_JOBS" platform=unix NEED_BPP=32'`
(CHD support kept, `HAVE_CHD` on: it built clean with zlib 1.2.11 on Linux). Exit 0, output
`build/beetle-pce/src/mednafen_pce_libretro.so`, 5,636,600 B, SHA-256
`3053e525b9518f2b0213fb4ebc4d7b9a17a94e8c2226379bd02fb6165d3df759`. Not yet run on the disc.

## Not on this machine (2026-11-30)

Blocked until Jeff supplies them; any run that needs one is recorded here as blocked and reported:

(The disc set and the J card arrived and check clean, above.)


## Builds and runs

### Stage 0: `bd3ba6d7` (merged as `eef573fe`), engine `bac5b66`, 2026-11-30

| What | Command | Result |
|---|---|---|
| Headless build | the headless configure line above, `cpu-run -j 4 -m 2G` | exit 0, 26 steps, 0 warnings |
| Linux (Vulkan) build | the Linux configure line above, `cpu-run -j 4 -m 2G` | exit 0, 28 steps, 0 warnings |
| Headless run | `cd build/rondo/native/headless && cpu-run -j 2 -m 1G -- timeout 120 ./rondo --headless --updates 120 --shots ../shots-headless` | exit 0; the null renderer writes no pictures (0 files), as in Aladdin's record |
| Pixel check (Linux build, headless) | same with `linux`, `--shots ../shots-linux` | exit 0 on Vulkan through Mesa dzn; 120 pictures, each 256 x 240, every pixel byte 0 (120 of 120 black) |
| Window | `cd build/rondo/native/linux && cpu-run -j 2 -m 1G -- timeout 8 ./rondo` | opened, ended by `timeout` (exit 124); no process left |

Not run: the extractor (needs `flac`, which is not on this machine, per `n-setup`). The `flac` encoder is a new blocker for
the extractor's CD audio. The run printed no `updates N pictures N` line.

### Extractor, `--no-audio` (2026-11-30, `bd3ba6d7`)

`~/.claude/bin/cpu-run -j 2 -m 2G -- python3 -I native/rondo/tools/extract_assets.py "references/Akumajou Dracula X - Chi no Rondo (Japan)" "references/[BIOS] Super CD-ROM System (Japan) (En) (v3.0).pce" --no-audio`
Exit 0; every input passed its SHA-1 check and track 02's first sector check (0xF32) did not refuse. Written to
`native/rondo/assets` (ignored by `native/rondo/.gitignore`; `git status` clean):

| Output | Count | Bytes |
|---|---:|---:|
| `data/*.bin` | 382 files | 7,677,952 |
| `adpcm/*.adpcm` | 61 files | 6,557,696 |
| `cdda/tracks.csv` | 1 (no FLAC: `--no-audio`) | 717 |
| `font/16.bin`, `font/12.bin` | 2 files, empty | 4 |
| `manifest.csv` | 832 rows | |

Said by the extractor, not refused: `adpcm: 54 of 54 records name sectors on track 02 (0 skipped)`; `adpcm_stream: 7 of 13
records name sectors on track 02 (6 skipped)`; both fonts empty because `tools/glyphs.csv` is empty (`n-setup`'s open
item, INVENTORY.md section 6). The manifest's 832 rows are 446 file rows (382 + 61 + 1 + 2) and 386 further rows whose
first column reads `scene 0xNN read N` (op-list reads, 2 to 12 bytes each, with no file of their own); that column
mixes the two kinds, which is for `n-setup` to tidy. The audio half (20 FLAC tracks) waits for `flac`.

### Stage 1 merge and extractor rerun (2026-11-30)

`62205a15` (inventory, 6 CSVs, the extractor's `stages` kind) merged onto `native` as `9f44ad84`; it changes no game C, so
the stage 0 builds stand. The extractor rerun with `--no-audio` (same command, `--out` in the scratchpad, removed
after): exit 0, no refusal; same per-kind file counts (382 data, 61 adpcm, 1 cdda table, 2 empty fonts) and 833 manifest
rows (one more than before, the `stages` row). The 0xF32 check and the kernel-table rule passed on the disc. Audio still
waits for `flac`.

### Full extractor run, audio included (2026-11-30, `9f44ad84`)

`~/.claude/bin/cpu-run -j 4 -m 2G -- python3 -I native/rondo/tools/extract_assets.py "references/Akumajou Dracula X - Chi no Rondo (Japan)" "references/[BIOS] Super CD-ROM System (Japan) (En) (v3.0).pce"`
with `flac 1.5.0` (`/usr/bin/flac`): exit 0, 833 manifest rows, fonts still empty (glyph list open). All 20 files pass
`flac -t`. Samples are per channel (stereo, 44,100 Hz), read with `metaflac --show-total-samples`:

| File | Bytes | Samples | Seconds |
|---|---:|---:|---:|
| `track01.flac` | 3,499,651 | 2,155,020 | 48.9 |
| `track03.flac` | 7,153,594 | 4,694,592 | 106.5 |
| `track04.flac` | 7,142,482 | 2,789,472 | 63.3 |
| `track05.flac` | 7,047,509 | 4,243,596 | 96.2 |
| `track06.flac` | 9,560,108 | 3,690,876 | 83.7 |
| `track07.flac` | 6,403,990 | 2,851,212 | 64.7 |
| `track08.flac` | 18,411,650 | 7,864,500 | 178.3 |
| `track09.flac` | 10,910,106 | 4,567,584 | 103.6 |
| `track10.flac` | 16,019,663 | 7,086,576 | 160.7 |
| `track11.flac` | 11,563,146 | 4,485,264 | 101.7 |
| `track12.flac` | 14,287,027 | 6,635,580 | 150.5 |
| `track13.flac` | 16,968,335 | 6,512,688 | 147.7 |
| `track14.flac` | 24,264,882 | 9,691,416 | 219.8 |
| `track15.flac` | 15,965,798 | 6,414,492 | 145.5 |
| `track16.flac` | 21,789,418 | 8,626,548 | 195.6 |
| `track17.flac` | 7,966,519 | 3,953,124 | 89.6 |
| `track18.flac` | 9,812,242 | 4,509,960 | 102.3 |
| `track19.flac` | 8,967,628 | 5,292,588 | 120.0 |
| `track20.flac` | 21,023,033 | 10,649,856 | 241.5 |
| `track21.flac` | 21,702,588 | 11,186,700 | 253.7 |
| total | 260,459,369 | 117,901,644 | 2673.5 |

### Extractor fixes `dff23f80`: refused, merge reverted (2026-11-30)

Merged as `5ae82b15`, extractor run with `--no-audio` (scratchpad `--out`): exit 1 after the ADPCM lines, which were as
expected (`adpcm: all 54 records name sectors on track 02`, `adpcm_stream: all 7 records name sectors on track 02`).
Then `strings glyph_reveal: 302 glyph codes, 123 distinct (12 dots)` and `strings stage_select: 138 glyph codes, 14
distinct (12 dots)`, and the refusal `extract_assets: strings mark_texts: pointer 13 is 0x287, outside the overlay's
sector` (`native/rondo/tools/extract_assets.py:394`). The merge was reverted as `56eef024`, leaving `native` at the last
good tree (to take the fix again, revert that revert or merge a new commit that descends from `dff23f80`). Sent to
`n-setup` with the evidence.

### Extractor, second attempt (`bde25138`): refused, reverted (2026-11-30)

The earlier revert was reverted and `n-setup`'s branch merged (`9621d28f`). Extractor `--no-audio`: exit 1. `mark_texts` now
passes (`182 glyph codes, 48 distinct (12 dots)`) and so do the other nine tables read (`glyph_reveal` 302/123,
`stage_select` 138/14, `menu_messages` 59/43, `map_names` 104/16, `map_texts_a` 154/63, `map_texts_b` 154/66,
`scene58_lines` and `scene5a_lines` 189/109 at 16 dots, `banner_093a` 28/18, `banner_0ecc` 64/21). The refusal:
`extract_assets: 12-dot glyph 0909 (first seen banner_093a[1]): the card's font has no such code`. ADPCM lines as
expected (54 and 7, all on track 02). `native` was returned to the tree of `4cc46587` by two reverts.
(correction: the first of the two reverts left the earlier refused `dff23f80` tree; a third revert of `6a35c940` returned the extractor and `native/` to the tree of `4cc46587`, confirmed by an empty diff of `native/`.)

### Extractor third attempt (`d1bd1a33` and its inventory line), accepted (2026-11-30)

To take the fix the two earlier reverts were themselves reverted and the branch merged (tree identical to
`claude/n-setup-1d1642`). Extractor `--no-audio`: exit 0, 834 manifest rows. ADPCM: all 54 and all 7 stream records on
track 02. Strings: the eleven tables as before (`banner_093a` 28/18, `banner_0ecc` 64/21). Refused by the card's font:
12 dots 0909 and 0920 (first seen `banner_093a[1]`), 16 dots none. `font/16.bin`: 109 glyphs, 0 refused;
`font/12.bin`: 270 glyphs, 2 refused. (The writer expected four refused, 0909, 0920, 131F and 77BE; the run refused only
the first two, so 131F and 77BE were found in the card's font.)

## Stage 2: the recorder (2026-11-30)

`n-recorder`'s branch `claude/brave-elgamal-79788e` (head `2ef72da9`, on `native`) merged as `8fa0ce40`. Commands are
those of `native/checks/recorder/README.md`; all through `cpu-run`; `references/beetle-pce` untouched (`git status` clean).

| Run | Result |
|---|---|
| 0 Build | `patch` applied to `pce.cpp` and `huc6280.cpp`, no reject; the patched core built into `build/beetle-pce-hook/src/` (`-j 8 -m 4G`, exit 0), `nm -D` lists `retro_recorder_enable`, `_drain`, `_dropped`. The recorder compiled (exit 0) with three `-Wformat-truncation` warnings in `recorder.c` (lines 265, 679, 686: `snprintf` of entry names into 96-byte fields) |
| 1 `--frames 1 --list` | exit 0; the disc and card load; the listing has `HuC/CDRAM 65536`, `HuC/SysCardRAM 196608`, `VDC/VRAM 65536`, `VDC/SAT 512`, `VCE/color_table 1024`, `APCM/ADPCM.RAM 65536`, and last `WRAM 8192` |
| 2 idle, 600 frames, twice | both exit 0, 1.35 s and 1.38 s wall; `frames.csv` 601 lines, `meta.txt` `hook=yes`, `records_lost=0`, 14 regions, 189 scalars, picture 280x243, 10 shots; `rec_diff` `the same: 600 frames, 197 scalars, 14 regions`, exit 0; the two digests equal (`6dc1a4c0...`). `deltas.bin` 75,470 B; `psg.csv` 3 lines (2 writes); `calls.csv` 1 line (header only, no card entry in 600 frames); `video_writes.csv` 3,456,430 lines (107 MB) |
| 3 boot probe, 4,000 frames | exit 0 in 8.67 s, `records_lost=0`; run twice: `the same: 4000 frames`. **The title is not reached.** Every picture (`--shots every:60`) is the System Card's own screen, which shows "PUSH RUN BUTTON!" from about frame 1,800 and is still there at 3,960. `psg.csv` 3 lines, `calls.csv` header only; `video_writes.csv` 23,041,486 lines (752 MB), `deltas.bin` 377,521 B. The probe's Run presses were received (`pad1` is 8 at frames 1201-1204, 1321-1324, and so on) but changed nothing: a 4,000-frame recording with no input at all (`inputs/idle.in`) compared with `--ignore-pad` against the probe's is `the same: 4000 frames, 197 scalars, 14 regions`. So Run never reaches the game in the recorder: the recorder's pad path is the first suspect, not the probe's timing. `inputs/boot_to_title.in` therefore not written |
| 4 planted difference | `--plant 300:WRAM:16:0xFF`: `first region difference: frame 300, WRAM, offset 0x10: 0x00 against 0xff`, exit 1; `--plant 1:WRAM:0:1`: frame 1, offset 0x0, exit 1. Run pressed at frame 300 (`299 00`, `1 08`, `100000 00`): `first scalar difference: frame 300, pad1: 0 against 8`, exit 1; with `--ignore-pad` `the same: 600 frames`, exit 0 (no state difference, as the above) |
| 5 patch changes no emulation | the unpatched core (`build/beetle-pce/src/`, `--no-hook`) against the patched one on `boot_probe.in`, 4,000 frames: `the same: 4000 frames, 197 scalars, 14 regions`, exit 0 (0 differing frames) |

Finish line for stage 2 (a recording from power-on to the title from an input file alone) **not met**: the pad does not
reach the game.

## Stage 3: data, math, state (2026-11-30)

`n-data`'s `5e33fef5` (branch `claude/laughing-raman-3b963c`) merged as `65046a4d`, then reverted (below).

- Headless build (`cpu-run -j 4 -m 2G`): exit 0, 0 warnings, `src/data`, `src/math`, `src/system/state.c` picked up by the glob.
- Full extractor rerun with the current extractor (`cpu-run -j 4 -m 2G`): exit 0, 834 manifest rows, fonts 109 and 270 glyphs, 2 refused.
- `NPCE_ROOT=... cpu-run -j 2 -m 1G -- python3 -I native/rondo/tools/data_check.py DISC_DIR native/rondo/assets`: exit 1.
  `ranges: 443 files, 14235648 B; differing from the disc: 0; missing: 0`; `readers: 14 data readers and 10 maths
  routines` (stage 32/32, scene 95/95, adpcm 54/54, stream 13/13, and one each for the rest), 0 differing lines;
  `state: 356 rows, 351 named fields and 7 records in state.h; problems: 0`; **`places and names: 9 files in
  native/rondo/src, 1 found`**: `native/rondo/src/math/math.c:5: asset path: #include "data/data.h"`. `data check: FAIL (1)`.
- `PLANT=1`: exit 1, `differs (stage): stage 0 0 239 10 7 | want stage 0 0 16 10 7`, `data check: FAIL (3)`.

The clean-check failure is the one line above (math/ including data/'s header, which the check's "asset path" rule
refuses). The merge was reverted (`git revert -m 1`), `native/rondo/src` back to the earlier tree; sent to `n-data`.

### Stage 3 fix `01744c79` accepted (2026-11-30)

The revert was reverted and the branch merged (tree of `native/rondo` equals the branch's). Headless and Linux builds:
exit 0, 0 warnings. `data_check.py` (same command): exit 0; ranges 443 files, 14,235,648 B, 0 differing, 0 missing;
readers 14 data + 10 maths, all matching, 0 differing lines; state 356 rows, 351 named fields and 7 records, 0 problems;
`places and names: 9 files in native/rondo/src, 0 found`; `data check: PASS`. `PLANT=1`: exit 1, `FAIL (2)`. The Linux
build's 120 headless updates: exit 0, 120 pictures, 0 non-black (the game's main still sets a blank screen).

## Emulator dropped (2026-11-30)

The Beetle PCE core builds in `build/beetle-pce` and `build/beetle-pce-hook`, and the recorder in `build/rondo/recorder`, are no longer used, by Jeff's ruling; nothing from `claude/brave-elgamal-79788e` is merged, built or run from here on (the files stay in place, gitignored). Stage 2's first runs above are kept as the record of what was done. Stage 2 becomes a routine-by-routine comparison against the decompiled C. Note: `native` already holds the recorder's first head (merge `8fa0ce40`, `native/checks/recorder/`), merged before the ruling; removing it is for the master to say.

### Font and ADPCM, after `25821332` (2026-11-30)

`25821332` (inventory: the refused codes) merged as `2289008c`; `d1bd1a33` and `b5afe40a` were already on `native`. Full
extractor (`cpu-run -j 4 -m 2G`, audio included): exit 0, 834 manifest rows. `font/16.bin`: 109 glyphs, 0 codes refused;
`font/12.bin`: 270 glyphs; refused (12 dots): `0909` and `0920` only, both first seen in `banner_093a[1]` (`font/codes.csv`,
status `refused`). `adpcm: all 54 records name sectors on track 02`; `adpcm_stream: all 7 records name sectors on track
02`, 0 skipped (the six earlier skips were the stage tables' ADPCM bytes read as stream records, per `n-setup`, no longer
read as such; the extractor now exits 1 on a record naming no sector).

## Stage 2: unit harness (2026-11-30)

`n-harness`'s `39553789` (branch `claude/n-harness-d58148`, a fast-forward of `native`) taken, then reverted on its first
build. `python3 -I tools/rondo/disc.py` (`cpu-run -j 1 -m 1G`): exit 0, `build/rondo/disc/track02.bin` 20,785,152 B.
`NPCE_ROOT=... cpu-run -j 8 -m 4G -- python3 native/checks/unit/build.py`: exit 1 before any compile:
`build: gen_residency failed: ... native/checks/unit/gen_residency.py", line 24, in main: banks = [int(b, 16) for b in
r["run_banks"].split("|")]  KeyError: 'run_banks'`. The cause, from the files: `docs/rondo/native/overlay_sectors.csv`
(`62205a15`) has no header row (its first line is `0000,1,F8,2B26,2B26,system/ipl.c`), so `csv.DictReader` takes that line as
the header. Runs 2 and 3 not reached. Reverted; sent to `n-harness`.

### Unit harness second build (2026-11-30): gen_residency fixed, compile fails, reverted

The fix (`gen_residency` by column) merged as `8bf38774`; `build.py` (`cpu-run -j 8 -m 4G`, `cc` is gcc 15.2.0, no clang on this
machine) now passes gen_residency and starts `compiling 300 record files, 4 native files, 8 harness files`, then fails 4
compiles, 0 `UNDEFINED` lines: (1) three record files, `src/rondo/object/stage0c_objects_c.c`,
`src/rondo/system/stage_c_census.c`, `src/rondo/system/stage_programs_census.c`: `src/rondo/include/access.h:33:25: error:
initializer element is not constant` (`ADDR_OF8`, a comma expression, used in a static initializer, e.g.
`stage0c_objects_c.c:44:49`); (2) `native/checks/unit/unit_math.c`: `native/rondo/src/system/state.h:232:3: error:
conflicting types for 'SoundState'; have 'struct SoundState'` against `src/rondo/include/ramtypes.h:735:3` (and a second
conflict, `HitboxPos`, `ramtypes.h:990`). Reverted both merges; sent to `n-harness`.

### Unit harness third build (2026-11-30): the record does not compile on gcc, reverted

`n-harness`'s fix (record compiled with `-std=c11 -O2 -w`, native adapters in `unit_math_native.c`; merge `26a88c49`):
`build.py` (`cpu-run -j 8 -m 4G`) starts `compiling 300 record files, 4 native files, 9 harness files` and fails the same three
record files (`stage0c_objects_c.c`, `stage_c_census.c`, `stage_programs_census.c`) with `access.h:33:25: error: initializer
element is not constant`, with those flags and also with `-Wall -Wextra`, run by hand on `cc` (gcc 15.2.0). The cause is
the compiler, not the flags: `tools/rondo/ccheck.py` on this machine fails on 341 files with `-Werror=sometimes-uninitialized:
no option -Wsometimes-uninitialized` (a clang option), so the record is certified with clang, whose constant folding
accepts `ADDR_OF8`'s `sizeof` comma expression in a static initializer; gcc rejects it. No clang is installed here
(`command -v clang`: none). Reverted. Needs: clang (or a gcc that accepts it) on this machine, which needs Jeff (sudo).

### Recorder removed from `native` (2026-11-30)

`native/checks/recorder/` (in `native` since merge `8fa0ce40`) removed with `git rm -r` in one commit, citing Jeff's
ruling of 2026-11-30 that the emulator is dropped. It stays in history and on `claude/brave-elgamal-79788e`; the core builds are unused (above).

## Stage 4: sound (2026-11-30)

`n-sound`'s `c4ba25e8` (`claude/n-sound-589514`, not on `native`, so a plain merge, `cad840bc`) then reverted. Headless build
(`cpu-run -j 4 -m 2G`): exit 0, 0 warnings, the 8 audio files and `audio_tables.c` compiled. `nativepce/tools/npce-find-hardware`
over `native/rondo/src/audio` and `src/data/audio_tables.{c,h}`: 3 hits, all `card call`, for the name `psg_off`:
`native/rondo/src/audio/driver.h:167` (`void psg_off(unsigned voice);`, with a comment `card psg 1 psg_off:`) and
`native/rondo/src/audio/psg.c:51` (`void psg_off(unsigned voice)`); the finder's table names `psg_off` as a card entry
(`docs/system-card.md:233`), so the driver's own function of that name matches. PLAN section 8 requires 0, so the merge was reverted
and the line sent to `n-sound`. The grep of section 8's list over the same files found no `cpu.`, `abi_`, `rd8`/`wr8`,
`jsr_push`, `CALL(`, `call_orig` or `goto`; its only 4-digit hex hits are 16-bit field masks (`0xFF00`, `0x8000`, `0x0FFF`).

### Stage 4 sound, second attempt (`psg_off` renamed `voice_silence`), 2026-11-30

Merged (`9ec5973f`; the earlier revert reverted first). Headless build `cpu-run -j 4 -m 2G`: exit 0, 0 warnings.
`npce-find-hardware` over `audio/` and `data/audio_tables.*`: `0 nothing found`; the section 8 grep: nothing. But
`data_check.py` (same command as stage 3, 443 ranges and the readers and state rows still matching) ends `places and
names: 19 files in native/rondo/src, 6 found` and `data check: FAIL (6)`: its rule `a disc table's address 0x8000` flags
bit tests of a 16-bit sign: `audio/channel.c:278` (`glide_step & 0x8000`), `:305` (`dividend & 0x8000`), `:339`
(`distance & 0x8000`), and `math/math.c:101`, `:102`, `:107` (`y & 0x8000u`, `x & 0x8000u`, which passed at stage 3 with 9
files). Reverted; sent to `n-data` (the check) and `n-sound`.

(Correction: the revert above left the first attempt's merge in place; a further revert, `a59229e9`, returned `native/`, `tools/` and `src/` to the tree of `4971ccd6`, confirmed by an empty diff.)

### Stage 3 check fix `2e992fc4` and stage 4 sound accepted (2026-11-30)

`2e992fc4` (`data_check.py` ignores a hex literal used as a bit mask) merged (`647e456d`), then the sound branch
(`native/rondo/src/audio`, `src/data/audio_tables.*` equal to `claude/n-sound-589514`). Headless and Linux builds: 0 warnings.
`data_check.py`: `ranges: 443 files ... 0 differing, 0 missing`; readers 14 + 10, 0 differing lines; state 356 rows, 0
problems; `places and names: 19 files in native/rondo/src, 0 found`; `data check: PASS`; `PLANT=1` `FAIL (2)`.
`npce-find-hardware native/rondo/src`: `0 nothing found`. Linux headless 120 updates: exit 0, 120 pictures (main.c does not
yet start the sound, per the hand-over). The stage 4 voice-event check (recorded driver commands against voice events)
is not run: there is no recording (emulator dropped).

## Stage 2 unit harness with clang (2026-11-30)

clang 21.1.8 installed. `n-harness`'s branch (`32320273`) merged as `12eeeedf` (the earlier reverts left its base commits
as ancestors, so `native/checks/unit` was taken from the branch whole in the merge commit; it equals the branch).
`RECORD_CC=clang NPCE_ROOT=... cpu-run -j 8 -m 4G -- python3 native/checks/unit/build.py`: gen_traps wrote 52 traps; all
300 record files, 5 native files and 9 harness files compiled (0 `UNDEFINED`); **the link failed**: `multiple definition of
'push_hit_exit_shim'` (`src/rondo/object/richter_state.c:847` `void push_hit_exit_shim(PushHit hit)` and
`src/rondo/object/calls_b37.c:46` `void push_hit_exit_shim(bool pushed)`, both external, different signatures); it is the only
global defined twice among the 300 record objects (`nm -g`). The proof and math runs were not reached. Reverted
(`native/` back to the tree of `9d5f1841`); sent to `n-harness`.

`CC=clang cpu-run -j 4 -m 2G -- python3 -I tools/rondo/ccheck.py`: exit 0, `ccheck: 341 files, 0 failed; 116 other warnings:
-Wmissing-field-initializers 82, -Wunused-function 11, -Wmissing-braces 10, -Wunused-variable 6, -Wunused-parameter 3,
-Wunused-but-set-variable 2, -Wswitch 1, -Wunused-but-set-parameter 1`; `ccheck link: 0 used and never defined`. (Its link
check lists undefined symbols only; it does not see the duplicate.)

### Unit harness with the stage 4 voice-event check (`9fa450ba`), 2026-11-30

Merged (the unit directory taken from the branch, as before; sound already on `native`) and built
(`RECORD_CC=clang`, `cpu-run -j 8 -m 4G`): `the native driver is here (5 audio files): the sound check is built`,
`compiling 300 record files, 10 native files, 12 harness files`, then the same link failure as the commit before:
`multiple definition of 'push_hit_exit_shim'` (`richter_state.c:847` and `calls_b37.c:46`). The commit does not touch it.
`unit_check`, `--sound` and the proof and math runs were not reached. Reverted; sent to `n-harness`.

### Unit harness accepted for proof and math; sound check does not pass (2026-11-30)

`n-harness` `5e5dac5c` (the `push_hit_exit_shim` link fix: `calls_b37.c` compiled with
`-Dpush_hit_exit_shim=push_hit_exit_shim_calls_b37`, record untouched; a duplicate-globals check before the link) and then
`7a38b38f` (the tip, the sound check also writing `npce-check`'s forms) merged (`native/checks/unit` equals `7a38b38f`).
`RECORD_CC=clang NPCE_ROOT=... cpu-run -j 8 -m 4G -- python3 native/checks/unit/build.py`: exit 0; `the native driver is
here (5 audio files): the sound check is built`; 300 record files unedited, 10 native, 12 harness, 48 traps; linked.

| Run | Result |
|---|---|
| Proof, `cases/proof.cases` | exit 0, `unit_check: 6 cases in 3 units: 2 pass, 2 differ, 2 reach outside; 0 unexpected`; the wrong native multiply caught (`product: record 123400, native 0`; `record FEFE01, native FEFF01`); `CardIsVersionOne ... reaches outside: vec_ex_getver`; `KernelAdpcmStat ... hardware port FF:180C read (the CD unit)` |
| Math, `cases/math.cases` | exit 0, `unit_check: 128214 cases in 11 units: 128214 pass, 0 differ, 0 reach outside; 0 unexpected`, 1.94 s |
| Sound, `unit_check --sound --max-reports 40` | exit 1, `sound_check: 495 cases: 0 identical, 0 differ, 495 reach outside` (expected 495 identical): every scenario reaches outside at tick 1: `SoundDriverTick (0053:521) reaches outside: ad_stat_exit_shim (declared in syscard.h): a call into the System Card or hardware routine the harness does not run` (the trap list holds `ad_stat_exit_shim`); sent to `n-harness` |

Kept: proof and math match their expected numbers; the sound check is the harness's to fix (it did not hold the others).

### Sound check after the card exit shims (`65a30cb5`), 2026-11-30

Merged (`native/checks/unit` equals `65a30cb5`), `build.py` exit 0, proof (`6 cases in 3 units: 2 pass, 2 differ, 2 reach outside; 0 unexpected`)
and math (`128214 cases in 11 units: 128214 pass, 0 differ`) unchanged. `unit_check --sound --max-reports 400` now runs the
scenarios: `sound_check: 495 cases: 142 identical, 353 differ, 0 reach outside`. Differences by kind (all reports,
`build/unit-sound-all.log`): 211 `voice N wave step N: record 31, native 15 (and later ticks)` (the first listed are
`[4 effect 01]` tick 78, `[4 effect 02]` tick 10, `[4 effect 03]` tick 27, all voice 5 wave step 0) and 142 `ADPCM events:
record N, native N` (114 at one tick, 28 with later ticks). Findings for `n-sound` (record against native), not worked around.

### Sound check with declared ADPCM answers (`833180a3`), 2026-11-30

Merged (`native/checks/unit` equals `833180a3`), build exit 0, proof (6 cases, 2 pass, 2 differ, 2 reach outside, 0
unexpected) and math (128214 pass) unchanged. `unit_check --sound --max-reports 2000`: `sound_check: 1494 cases: 841
identical, 653 differ, 0 reach outside` (498 scenarios x 3 ADPCM answers). No reach remains. The differences (653 lines in `build/unit-sound-all.log`): 633 are `voice N wave step N: record N, native N (and later ticks)` (369 on voice 4, 264 on voice 5, always step 0, record 31, native 15)
(first: `[4 effect 01 [tracked]]` tick 78, voice 5 wave step 0: record 31, native 15; the same under `[idle]` and `[busy]`) and 20 are `ADPCM events: record N, native 0`, all in the voice-65-class
scenarios (e.g. `[8 voice 65 while the unit says busy until 30 [tracked]]` tick 2: record 1, native 0, and `[8 voice 62 then 65 after it ended [tracked]]`: record 2, native 0).
For `n-sound`. (Corrected: the first note of this entry said all were wave step.)

### Sound check with the native driver reset (`36bc6c23` + n-sound `f2a05ef6`), 2026-11-30

Merged both (`native/rondo/src/audio` equals the sound tip, `native/checks/unit` the harness tip; merges `a40f4c59` and the
harness merge). `build.py` exit 0 (45 traps), headless build 0 warnings, `npce-find-hardware native/rondo/src`: `0
nothing found`, `data_check.py`: PASS (19 files, 0 found). Proof 6 cases (2 pass, 2 differ, 2 reach, 0 unexpected) and
math 128214 (all pass) unchanged. `unit_check --sound --max-reports 40`: `sound_check: 1494 cases: 1490 identical, 4
differ, 0 reach outside`: the wave step differences (633) and 16 of the ADPCM ones are gone (state carried between
cases, as `n-sound` read it). The four left are listed below.

The four: `[8 voice 62 then 65 after it ended [tracked]]`, `[8 voice 62 then 6A after it ended [tracked]]`,
`[8 voice 70 then 65 after it ended [tracked]]`, `[8 voice 70 then 6A after it ended [tracked]]`, each at tick 30:
`ADPCM events: record 2, native 0` (only the `[tracked]` answer; a first ADPCM voice, then another once the first has ended).
For `n-sound`.

### Sound check passes (`2ae3a297`), 2026-11-30

`n-harness`'s `2ae3a297` (each side its own tracked ADPCM playing flag; the four remaining differences were the shared flag
showing the native driver the record's play, as `n-sound` read it from the code) merged with `native/checks/unit` equal to the branch tip.
`build.py` exit 0; proof 6 cases (2 pass, 2 differ, 2 reach outside, 0 unexpected); math 128214 (all pass);
`unit_check --sound --max-reports 40`: exit 0, `sound_check: 1494 cases: 1494 identical, 0 differ, 0 reach outside`.
Stage 4's check (the record's driver against the native music code, per tick) is met.

## Stage 5: kernel, loop and video, first piece (2026-11-30)

`n-kernel`'s `4b1e3adb` (`claude/fervent-golick-acf71f`, descends from `native`, a fast-forward) taken, then reverted.
Headless and Linux builds (`cpu-run -j 4 -m 2G`): exit 0, 0 warnings, 0 errors. Headless run, 300 updates (both builds): exit 0; stderr
`rondo: scene_overlay_entries is not converted yet (menu/, n-front): a stand-in answers` and the same for `scene_overlay_call`,
once each, as expected; the Linux build's 300 pictures: 0 non-black (blank, as expected for 4+ updates). Checks:
- `npce-find-hardware native/rondo/src`: **`10 raster`** hits (PLAN section 8 requires 0): `src/video/raster.c:111`
  `void raster_plan_send(void)`, `raster.h:13` `raster_plan_begin(...)`, `raster.h:15` `raster_plan_send`, `raster_bands.c:47`
  `void raster_start(uint8_t effect)`, `video.h:71` `raster_start`, `video.c:180` `raster_plan_begin(0, 0)`, `video.c:211`
  `raster_start(g.raster_effect_now)`, `video.c:225` `raster_plan_begin(...)`, `video.c:304` `raster_plan_send()` (the finder's
  message: use `npce_line`, `npce_lines`, `npce_line_from`), the functions' names matching its raster entry.
- `data_check.py`: ranges, readers and state match as before; `places and names: 49 files in native/rondo/src, 1 found`:
  `src/video/video.h:21: a disc table's address 0x8000u: #define VRAM_WORDS 0x8000u` (`data check: FAIL (1)`).
- The harness (`cases/system`, `cases/video`) is not wired (n-harness's), so not run.
Reverted; sent to `n-kernel`.

### Stage 5 unit groups run (2026-11-30)

`n-harness`'s wiring commit (`e5be1e53`: the `system` and `video` groups, `native/checks/unit` equal to the branch) merged; the
kernel's `4b1e3adb` was brought back (its revert reverted) only to run the groups, then reverted again, because
its two check failures above stand. `build.py` (`RECORD_CC=clang`, `cpu-run -j 8 -m 4G`): exit 0, 300 record files, 15 native, 16
harness, 45 traps. Runs (all `cpu-run`): proof 6 cases (2 pass, 2 differ, 2 reach outside, 0 unexpected); math 128214 (all pass);
`unit_check --sound --max-reports 40`: `1494 cases: 1494 identical`; `unit_check cases/system/system.cases cases/video/video.cases`
(13.1 s): exit 0, `unit_check: 137411 cases in 23 units: 137411 pass, 0 differ, 0 reach outside; 0 unexpected` (the system
units, e.g. `StartSoleScriptSlot` 6,298 cases, and `RasterStart` 20,072, all pass). Harness wiring stays on `native`; the
kernel's code is out again until its fix lands.

### Stage 5 core, second piece (`51417f35`), 2026-11-30

`n-kernel`'s branch (carrying `4b1e3adb`, whose revert on `native` was reverted first, then `cfbc681d` and `51417f35` merged,
`src` equal to the branch): headless and Linux builds exit 0, 0 warnings. Checks unchanged from `4b1e3adb`:
`npce-find-hardware`: `10 raster` (the `raster_start`, `raster_plan_begin`, `raster_plan_send` names, e.g.
`video.c:180`, `:211`, `:225`, `:304`, `video.h:81`); `data_check.py`: `50 files in native/rondo/src, 2 found`: `src/video/video.h:21:
a disc table's address 0x8000u: #define VRAM_WORDS 0x8000u` and `src/system/scene.c:13: ... #define WINDOW_BASE 0x8000u`, `FAIL (2)`.
Reverted (tree equal to `d87e0a9e`); the harness groups not rerun.

### Stage 5 core, third piece (`19bc6a89`, split-plan renames), 2026-11-30

`n-kernel`'s branch merged (`src` equal to it): headless and Linux builds exit 0, 0 warnings; `npce-find-hardware native/rondo/src`:
`0 nothing found` (the renames cleared it); headless 300 updates on the Linux build: exit 0, the two stand-in lines once each, 300
pictures 0 non-black. Still failing: (1) `data_check.py` `FAIL (1)`: `src/system/scene.c:13: a disc table's address 0x8000u: #define
WINDOW_BASE 0x8000u` (`VRAM_WORDS` is fixed; `PLANT=1` `FAIL (3)`); (2) the harness build: `build.py` exit 1,
`native/checks/unit/cases/video/unit_video.c:42:21: error: use of undeclared identifier 'stage_raster_start'` (`0, { 0 }, 1, 0,
stage_raster_start, abi_RasterStart, 0, native_bands_copy_start`); the case files were therefore not run for this piece (a
stale `unit_check` binary ran 137,411 pass and is not counted). Reverted (tree equal to `d87e0a9e`); sent to `n-kernel`.

### Stage 5 core accepted (`5ff20b97`), 2026-11-30

`n-kernel`'s branch tip (size expressions for the 0x8000-like defines, `split_plan_*`/`bands_copy_start`, `Overlay.per_frame`,
`palette_read`, `screen_size_set`, `vram_list_run_with`) merged: `native/rondo/src` and `native/checks/unit/cases` equal the branch
(the earlier reverts of this code made a plain merge unusable, so the two directories were taken from the branch in the merge
commit). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware native/rondo/src`: `0 nothing found`.
`data_check.py`: `50 files in native/rondo/src, 0 found`, `data check: PASS` (ranges 443, readers, state 356 rows as before);
`PLANT=1` `FAIL (2)`. Harness (`RECORD_CC=clang`, `build.py` exit 0, 300 record files unedited, 45 traps; `cpu-run`): proof 6 cases
(2 pass, 2 differ, 2 reach outside, 0 unexpected); math 128214 pass; sound `1494 cases: 1494 identical`; `system.cases` and
`video.cases`: exit 0, `137411 cases in 23 units: 137411 pass, 0 differ, 0 reach outside; 0 unexpected`. Linux headless 300
updates: exit 0, stderr the two `scene_overlay_*` stand-in lines once each (`n-front`'s), 300 pictures all black (the 4-update
display delay and no scene code yet).

## Stage 5: front end, first piece (2026-11-30)

`n-front`'s `8544f130` (`claude/vigorous-franklin-ce1ada`, 8 commits, descends from `native`, a fast-forward) taken, then reverted
(`f9f1df22..8544f130`, tree equal to `f9f1df22`). Headless and Linux builds (`cpu-run -j 4 -m 2G`): exit 1, 4 compile errors in the menu code
(nothing else fails): `src/system/pad.h:13:15: error: expected identifier before numeric constant` (`#define PAD_I 0x01`,
hit through `src/menu/title_screen.c:21:5` `PAD_I = 0x01,`: the title's own enum redefines `PAD_I`, a macro of `system/pad.h`);
`src/menu/title_screen.c:55:30: error: 'BEGIN_LIST' undeclared`; `:56:29: error: 'BEGIN_SCRIPT' undeclared`; `:72:16: error:
'SOUND_FADE_ALL' undeclared`. Before the failure: `npce-find-hardware native/rondo/src`: `0 nothing found`; `data_check.py`: `64
files in native/rondo/src, 0 found`, `data check: PASS`. Harness and headless run not reached.

### Stage 5 front end re-taken (`da4cc08e`), 2026-11-30

`n-front`'s fix (the stage select uses the pad's own button names) merged (`native/rondo/src` equal to the branch; its 8 earlier
commits had been reverted, so the directories were taken from the branch in the merge commit). Headless and Linux builds: exit 0,
0 warnings. `npce-find-hardware`: `0 nothing found`; `data_check.py`: `64 files in native/rondo/src, 0 found`, PASS. Harness
(`build.py` exit 0): proof 6 cases (2 pass, 2 differ, 2 reach outside, 0 unexpected), math 128214 pass, sound 1494/1494
identical, `system.cases` + `video.cases` 137411 pass in 23 units (the front end has no case files yet). Headless runs, 1500 updates
(`cpu-run -j 2 -m 1G`): both builds exit 0; stderr once: `menu: a scene overlay call (SceneCallOverlay) of a scene past the
title's is not converted yet`; the Linux build's 1500 pictures: **0 non-black, 1 distinct picture** (all black); `--sound` on the
headless build: 1500 updates = 4,800,000 B of **all-zero** samples (no music). So the front end compiles and passes the static
checks, but in 1500 updates nothing is drawn and nothing is played, against the writer's expectation (title sub-modes 0-12 stepping,
music $55, palette blinks). Finding for `n-front` and `n-kernel` (which one is not known from the evidence).

### Stage 5: overlay kept when a scene has none (`79f67ae8`), 2026-11-30

`n-kernel`'s `79f67ae8` merged (`503f9bbb`; `scene.c` only), on top of the front end already on `native`. Headless and Linux builds
exit 0, 0 warnings; `npce-find-hardware` `0 nothing found`; `data_check.py` PASS. Headless 1500 updates (exit 0; stderr once: `menu: a
scene overlay call (SceneCallOverlay) of a scene past the title's is not converted yet`). Linux shots, 1500 pictures: black to update
206; a fade up in 4-update steps from update 207 (`242424`, `494949`, `6d6d6d`, `929292`, `b6b6b6`, `dbdbdb`) to plain white
(`ffffff`) at 231, white held to about 487, then a fade back to black from 488 (`dbdbdb`, `b6b6b6`, ... `000000` at 506), black to
1500: 8 distinct pictures, each a single flat colour; no title picture. `--sound` (headless, 1500 updates): first non-zero sample at
2.77 s (about update 166), 1,688,113 non-zero samples, peak 13115. So the music and the palette effects now run, and nothing but
the flat fade is drawn (no tiles or sprites yet); the title sub-modes are not reached in 1500 updates.

### Stage 5: dev trace (`98a99721`) and an inspection, 2026-11-30

`98a99721` (`RONDO_DEV_TRACE`, `scene.c` and `vram_list.c`) merged (`c1d70782`); builds 0 warnings, finder 0, `data_check` PASS. The inspection at
updates 300, 350 and 480 (`--inspect FILE --inspect-at 300,350,480`, headless): layer 0 enabled (tile set 1, map 1, scroll 0 0),
layer 1 off, screen 256x225; map 1 (64x64) holds 199 distinct words (3793 of 4096 are `110.0`); **all 2048 tiles of set 1 are zero**;
both sprite lists empty; palette entries 0-63 hold colours, 64 up zero. The trace (400 updates): 13 scene reads, all with non-zero
data (scene 4: 4 reads of 16-24 KB, 13,815-20,960 non-zero; scene 6: 9 reads, 9,363-23,184 non-zero) and exactly one VRAM list entry:
`vram list entry bank 12 flags 80 to 0000 from A000: resolved, 32 of the first 32 bytes non-zero`. Files:
`stage5-inspect-300-350-480.txt`, `stage5-trace-400.txt` in the notes folder.

### Stage 5: the title's graphics (`af6815a1`), 2026-11-30

`n-front`'s `af6815a1` (the menu scene's overlay call runs the video list at `$7331`, which copies the title's graphics; a
fast-forward, descends from `native`) kept. Headless and Linux builds exit 0, 0 warnings; `npce-find-hardware` `0 nothing found`;
`data_check.py` PASS (64 files); harness unchanged (proof 6, math 128214, sound 1494/1494, system+video 137411). Headless run,
1500 updates with `RONDO_DEV_TRACE=1`, `--sound`, `--inspect-at 300,600,1200`: exit 0; the `SceneCallOverlay` line is gone; vram lists
traced now: bank 12 `to 0000 from A000` (32/32 non-zero), `to 6000` (31/32), `to 7000 from C000` (14/32), bank 14 `to 2000 from A000`
(8/32), bank 10 `to 0000 from C858` (27/32), `to 1100 from C100` (0/32), `to 4F80 from A000` (0/32), `to 5000 from A100` (6/32). Inspection: tiles
non-zero 1,747 of 2,048 at update 300, 1,693 at 600, 1,687 at 1200; sprite lists still empty. Pictures (Linux shots, 1500):
drawn from update 3 to 505 (637 non-black pixels at the first drawn frame; 172 distinct pictures; 25 colours by the end),
black from 506 to 1330, drawn again from 1331 (420 non-black pixels). The picture at update 300 is a blue/white band across the top
and a set of orange/yellow/red slanted bars (the title logo's letters in pieces, none whole); at 1200 it is black. Sound as before (first
sample at 2.77 s, 1.69M non-zero samples). Files in the notes folder: `stage5-inspect-af6815a1.txt`, `stage5-trace-af6815a1.txt`,
`stage5-shots/{10,300,600}.png`.

### Stage 5: op $82 in the scene loader (`483ed497`), 2026-11-30

`n-kernel`'s `483ed497` (scene.c: for a scene the call table has no case for, op $82 runs the VRAM list at the table's pointer) merged
(`edd7f293`), and `n-front` removed its duplicate of the same call (their revert of `af6815a1`, merge `605e5762`). Builds 0 warnings both;
`npce-find-hardware` 0; `data_check.py` PASS (64 files); harness unchanged (proof 6, math 128214, sound 1494/1494, system+video 137411). Headless
run, 1500 updates, `RONDO_DEV_TRACE=1`: 12+ `vram list entry` lines now (banks 10, 12, 14, 16: to 0000, 1100, 4F80, 5000, 6000, 7000, 2000, 3000, 1A60,
4000, 4B00, ...); tiles non-zero 1,747 of 2,048 at updates 300 and 350, 1,693 at 600, 1,687 at 1200; sprite lists empty. Pictures
(Linux, 1500): drawn 3-505, black 506-1330, drawn from 1331: the same as with `af6815a1` alone (the title's logo in pieces at update 300, `stage5-shots`
in the notes folder); sound the same (first sample 2.77 s). So the title's tiles are copied, the title is not yet assembled on the screen.

### Stage 5: per-update state of the title run (2026-11-30)

For `n-front`: a `-g` copy of the headless build (`build/rondo/native/headless-g`, `CMAKE_C_FLAGS=-g`, same sources, nothing edited) run under
`gdb` (breakpoint on `update`, a script printing `g` fields and returning; `cpu-run -j 2 -m 2G`), 1341 updates, in the notes folder as
`stage5-trace-per-update-0-1340.txt` (one line per update: mode, sub-mode, `mode_done`, `wait_timer[0..3]`, `raster_effect`/`raster_arg`,
`scroll_x/y` of entry 1, the non-idle list channels `kind/list@place`). (mode, sub-mode) by update: 0/0 at 0, 0/1 at 1, 0/2 at 33, 0/3 at 44,
0/4 at 164, 0/5 at 165 (music), 0/6 at 166, 0/7 at 203, 0/8 at 204, 0/9 at 232, 0/10 at 487, 0/11 at 488, 0/12 at 520, mode 2 sub 0 at 522, 2/1 at
525 (stays to 1340). `raster_effect` is 1 from update 1 to 163 (`raster_arg` 16, then 18, 20, ... 254 in steps of 2 each update from 45 to 163), then
0 from 164 on. Scroll entry 1: x hi:lo 3:0 at 1, 2:248 at 2, falling to 2:0, 34 distinct values over the run, y always 0; 0:0 in mode 2. List channels: one
start (kind 2, list 0) at update 1, none after. Palette (inspection): entry 0x00/0x10/0x20 `000` at updates 100 and 200, `1ff` at 300; entry
0x32 `002` at 100, 200 and 300. Shots (Linux build): `stage5-shots/{40,80,120,160,200,520}.png` (and 10, 300, 600): at 40 and 160 the
logo's big letters as dark blue slanted outlines on black, below a blue/white band at the top; 300 orange/yellow/red; 520 black.

### Stage 5: object sprites (`105499ab`), 2026-11-30

`n-kernel`'s `105499ab` (`WriteObjectSprites`, `EmitObjectSprites`, `object_sprites.c`) merged (`7c869d87`). Builds 0 warnings both; `npce-find-hardware` 0; `data_check.py`
PASS (66 files); harness unchanged (proof 6, math 128214, sound 1494/1494, system+video 137411). Headless 1500 updates (`RONDO_DEV_TRACE=1`, inspections at
300/350/600): 12 `vram list` trace lines (as before), tiles non-zero 1,747/1,747/1,693 of 2,048; sprite lists: 0 and 0 at updates 300 and 350 (title), 11 in list 0 at
600. Pictures (Linux, 1500): drawn from 3 to 505, black 506-572, then a drawn/black alternation: draw 573-693, 712-931, 1015-1101, 1112-1197, 1216-1323, 1331-1500
(black 506-572, 694-711, 932-1014, 1102-1111, 1198-1215, 1324-1330). Shots 600 and 800: a row of small white fragments along the bottom of an otherwise black screen (the
sprite row; no recognisable shapes). Sound unchanged (first sample 2.77 s). Notes folder: `stage5-shots-105499ab/{100,200,300,350,600,800,1400}.png`,
`stage5-inspect-105499ab.txt`.

### Stage 5: map size follows `ex_scrsiz` (`9828d79b`), 2026-11-30

`n-kernel`'s `9828d79b` merged (`402fc6d7`): builds 0 warnings both; `npce-find-hardware` 0; `data_check.py` PASS (66 files); harness unchanged (proof 6, math
128214, sound 1494/1494, system+video 137411). Headless/Linux 1500 updates: the picture at update 100 is the logo's two big shapes as blue outlines (a fade-in, one blue band
below them), and at update 300 **the Konami logo, whole: the two orange/red/yellow shapes and the word KONAMI in grey-blue** on white (the opening's first screen). Drawn from update 3
(125 non-black pixels), black 506-572, then the draw/black alternation as before from 573 (`n-kernel`'s `105499ab` sprites: list 0 holds 11 sprites at update 600; none at 5, 300, 350).
Inspection (`map.1`): `width 128 height 32` at updates 5-350, absent at 600. Palette 0-63 at update 5: `00-0F 000 000 003 004 005 007 000...`, `10-1F` and `20-2F` the same,
`30-3F 000 000 000 000 000 002 003 085 086 0c6 167 1af 1ff 010 010 010`; at 300 and 350: `00-0F 1ff 000 1b6 16d 0db 092 1b7 16e 125 0dc 093 092 002 002 002 002`, `10-1F 1ff 000 178 138
0f0 0a8 1fb 1f8 1b8 178 138 0f8 0b8 0b8 038 038`, `20-2F 1ff 000 138 0b0 0a8 028 0b8 0b8 038 030 028 020 018 010 010 0f8`, `30-3F 000 000 002 003 085 086 0c6 167 1af 1ff 010 010 010 000 000 000`.
Notes folder: `stage5-shots-9828d79b/{10,100,300,600,800,1400}.png`, `stage5-inspect-9828d79b.txt`.

### Stage 5: sprite cell (`d9c5c4a4`), 2026-11-30

`n-kernel`'s `d9c5c4a4` (a sprite's cell is bits 1 to 9 of its pattern field) merged (`7e82ac4b`): builds 0 warnings both; finder 0; `data_check.py` PASS; harness unchanged (proof 6, math 128214,
sound 1494/1494, system+video 137411). Headless/Linux 1500 updates: sprite list 0 holds 0 at updates 5 and 300, 11 at 600, 15 at 800 (list 1 empty); `map.1` `width 128 height 32` at 5 and 300. The Konami logo at 300 as before.
Shots 600 and 800 now show a single line of Japanese glyph sprites near the bottom of a black screen: at 600 `暗↓剃↓改球`-like glyphs (six, two of them arrows), at 800 twelve glyphs (`翰々W庫ドP洪実Vmう n6jx騎2`: kanji mixed with Latin letters and a kana), none
reading as the story text: the glyph sprites are drawn with the wrong glyphs. Pictures: drawn 3-505, black 506-572, then draw/black alternation (draw 573-693, 712-931, 1015-1101, 1112-1197, 1216-1323, 1331-). Notes folder:
`stage5-shots-d9c5c4a4/{10,100,300,600,800,1000,1400}.png`, `stage5-inspect-d9c5c4a4.txt`.

### Font row index fix (`ab3ac3aa`), 2026-11-30

`n-setup`'s `ab3ac3aa` (`sjis_index` takes `row_starts[y]`, one word per JIS row, not `y // 2`) merged (`d2df4de8`; the branch did not descend from `native`,
so a plain merge: `extract_assets.py` only). Extractor `--no-audio` (`cpu-run -j 2 -m 2G`): exit 0, 834 manifest rows, `font/16.bin` 109 glyphs, `font/12.bin` 270 glyphs, refused 0909 and 0920 as before; the glyph bytes of both
fonts changed (`cmp`: first difference at byte 769 of `12.bin`, 352 of `16.bin`), the sizes (9,182 and 3,708 B) and the code lists did not. Check: `sjis_index(0x82AB)` (hiragana き), run with the
card's `FontRowStarts` words: **182** (not 106). After a relink (the assets copy), the Linux build's shots at 600, 700 and 800: 600 `古き良き時代` and 800 `人々は繁栄と平和のみをむさぼり続け` (white on black near the bottom), the story text read correctly. Notes
folder: `stage5-shots-font-fix/{600,700,800}.png`.

### Stage 5: the opening to update 6000 (2026-11-30)

Linux build (`cpu-run -j 2 -m 1G`, `--headless --updates 6000 --shots DIR --sound FILE`, 51 s wall) and the `-g` headless build under `gdb` (breakpoints on `update`, `music_track`, `npce_track_play`; 6,001 updates). Both exit 0.
stderr, once: `rondo: raster effect 18 (RasterEffect) is not converted: no split`; no `menu:` or `scene` lines. (mode/sub-mode) by update: 0/0 at 0, 0/1 at 1, 0/2 at 33, 0/3 at 44, 0/4 at 164, 0/5 at 165, 0/6 at 166, 0/7 at 203, 0/8 at 204, 0/9 at 232, 0/10 at
487, 0/11 at 488, 0/12 at 520, 2/0 at 522, 2/1 at 525; it stays in mode 2 sub-mode 1 (`mode_done` 0) to update 6000: the title screen (logo, "push run") does not appear in 6000 updates. `music_track(9)` is called at
update 559 (script time 32) and `npce_track_play` at 559; the sound capture (100 s): first sample at 2.77 s (the PSG music, update 166), silent seconds 5 to 8 (updates 300-539), sound in every second from 9 on (the CD track from 559, 9.3 s). Pictures: 6,000, 32 draw/black runs, the last
black 5814-5821 then drawn; the opening's story is drawn: update 1550 the church at night (full-screen picture), 3550 two armoured soldiers with the line `いずれも笑みを浮かべて`, 5800 black with `永久の生命を保っている者`, 5999 the castle silhouette with `悪魔城の城主`. Notes folder: `stage5-modes-0-6000.txt`, `stage5-shots-6000/{1300,1550,...,5800,5999}.png` (every 250 from 1300).

### Stage 5: the title, to update 9000 (2026-11-30)

Three runs of 9,001 updates on the `-g` headless build under `gdb` (modes; `cpu-run -j 2 -m 2G`) and two on the Linux build (shots, `--sound`; `--headless --updates 9000`), all exit 0; Run pressed with `--input` (`7000 key=0D` / `7002`; `8500 key=0D` / `8502`).
**No input:** (mode/sub) 2/1 at 525, **2/2 at 6841** (push RUN), 2/4 at 7609 (the hold), then the demo: 3/0 at 7677, 3/1 7678, 3/2 7710, 3/3 7721, 3/4 7841, 3/5 7842, 3/6 7843, 3/7 7880, 3/8 7881, 3/9 7909, 3/10 8164, 3/11 8165, 3/12 8197, mode 8 sub 0 at 8200. The title picture at update 7000:
`悪魔城ドラキュラX 血の輪廻` on the night castle, `PUSH RUN BUTTON!`, `©1993 KONAMI ALL RIGHTS RESERVED` (shot `base-7000.png`). Mode 3 (the attract play, stage 6 not converted) draws a mosaic of coloured blocks on black (`base-7700.png`).
**Run at 7000:** 2/5 at 7001 (the blink: at 7100 the text `PUSH RUN BUTTON!` is gone, title kept), mode 1/0 at 7257, 1/1 at 7259, mode 4/0 at 7260 and it stays (`ModeStageLoad` not converted). **Run at 8500** (mode 3/8-class states): no change from the no-input run.
stderr: no input: `menu: a scene overlay call (SceneCallOverlay) of a scene past the title's is not converted yet` (once, in mode 3), `rondo: ModeGameOverWait is not converted yet (stage 6 or 7): the mode does nothing`, `rondo: raster effect 18 (RasterEffect) is not converted: no split`; Run at 7000: `rondo: ModeStageLoad is not converted yet ...` and the raster line.
`music_track(9)` at update 559 in all three. Sound (150 s, no input): silent seconds 0, 1, 5-8 and 116-129 and 133-149 (updates 6960-7799 and 7980-); with Run at 7000: silent 0, 1, 5-8 and 122 on (update 7320 on). Files in the notes folder: `stage5-modes-9000-{base,7000,8500}.txt`, `stage5-shots-9000/` (`base-6000..8750 every 250`, `base-6900/7000/7650/7700/8199`, `7000-{7000,7002,7050,7100,7200,7256,7262,7400,8000,8999}`).

### Video of the boot to the title (2026-11-30)

`native` at `2685431b` (the Linux build, unchanged sources). **Run** (`cpu-run -j 2 -m 1G`, 64.7 s wall, exit 0, stderr only `rondo: raster effect 18 (RasterEffect) is not converted: no split`):
`cd build/rondo/native/linux && ./rondo --headless --updates 7600 --shots ../video/ppm --sound ../video/sound.raw` (the tool writes 24-bit PPM, 256 x 225, not PNG: 7,600 files, 1.3 GB, under the 5 GB line; sound 24,320,000 B = 126.67 s of 16-bit stereo, 48 kHz). **Frames to raw**
(`cpu-run -j 1 -m 512M`, a scratch script stripping each 15-byte header and checking 256 x 225 on every frame): 1,313,280,000 B. **Encode** (`cpu-run -j 8 -m 4G -- encode.sh`, 85 s, the script kept as `build/rondo/native/video/encode.sh`):
`gst-launch-1.0 -e filesrc location=video.raw ! rawvideoparse width=256 height=225 format=rgb framerate=60/1 ! videoconvert ! videoscale method=nearest-neighbour ! video/x-raw,width=1024,height=900 ! videoconvert ! vp9enc end-usage=cq cq-level=16 min-quantizer=4 max-quantizer=40 cpu-used=2 deadline=1000000 threads=$CPU_RUN_JOBS row-mt=true tile-columns=2 keyframe-max-dist=240 ! queue ! mux.
filesrc location=sound.raw ! rawaudioparse format=pcm pcm-format=s16le sample-rate=48000 num-channels=2 ! audioconvert ! audioresample ! opusenc bitrate=160000 ! queue ! mux. webmmux name=mux ! filesink location=rondo-native-boot-to-title.webm`.
**Result:** `build/rondo/native/video/rondo-native-boot-to-title.webm`, 7,064,027 B, 1024 x 900 (4x nearest neighbour), 60 fps, VP9 + Opus, duration 0:02:06.667 (`gst-discoverer-1.0`). **Checks:** 7,600 video frames decoded (`vp9dec`, 7600 buffers = 126.667 s at 60 fps); the Opus track decoded back is 24,320,000 B = 126.667 s, equal to the video's; in
both the original capture and the decoded track the first sample above 300 is at 2.767 s (PSG music, update 166) and the silent seconds are the same (0, 1, 5-8, 116-...); the CD track `music_track(9)` at update 559 (9.32 s, the sound from second 9 on, as recorded earlier).
Scratch (PPMs, raw video and sound, the decoded audio) deleted; the WebM, `encode.sh`, `encode.log`, `run.err` kept (`build/` is ignored).

## Stage 6: the menu unit group (2026-11-30)

Merged `n-front`'s cases (`e53c939d`, `native/checks/unit/cases/menu/`), `n-kernel`'s stage 6 routine list (`c3daec9c`, docs) and `n-harness`'s wiring (`48a97945`): merges `f58c3bf3`, `eb1a0ae1`, `16df63b6`. `build.py` (`RECORD_CC=clang`, `cpu-run -j 8 -m 4G`): exit 0, 300 record files, 19 native, 18 harness, 45 traps. proof 6 cases (2 pass, 2 differ, 2 reach outside, 0
unexpected), math 128214 pass, sound 1494/1494. `system.cases video.cases menu.cases`: `212372 cases in 30 units: 208490 pass, 3882 differ, 0 reach outside; 3882 unexpected`: the system and video groups pass (137,411); the menu group: `NudgeScrollIn`, `BlinkScrollFlag`, `FallAndClear`,
`DropAndShakeScreen` 7,038 each pass, `ApplyVelocity` 22,512 pass; **`ClearObject` 3,072 cases, 8 pass, 3,064 differ** (e.g. `[slot=0 junk=0]: objects[].saved_attr[0] (byte 0 of 1): staged 39, record 00, native 39`: the record clears `saved_attr`, the native `object_clear` leaves it) and **`StepObjectFrames` 21,225 cases, 818 differ** (e.g. `[slot=0 step=4 timer=0 list_a=0 list_b=0]: result: record 2, native 1; objects[].frame[0]: staged EE, record EE, native C1; objects[].anim_step[0]: staged 04, record 00, native 05`). The merges are kept (the harness and the cases are checks; the differences are for `n-front`).

### Stage 6 first piece from `n-kernel` (`406f37d6`), 2026-11-30

Plain merge (the branch is on `native` `2685431b`, behind the tip; merge `8635a9f9`), then reverted (tree equal to `76bf0f5c`). Headless and Linux builds exit 1: `src/system/stage_modes.c:143:35: error: implicit declaration of function 'save_slot_offset' [-Wimplicit-function-declaration]`
(`if (g.save_file.bytes[save_slot_offset(g.save_slot % SAVE_SLOTS) + SAVE_BONUS_SEEN] != 0)` in `stage_done`; `save_slot_offset` is declared in `data/data.h:96`, which the file does not include). Before it: `npce-find-hardware` `0 nothing found`;
`data_check.py` PASS (`state: 357 rows, 352 named fields and 7 records`, `70 files, 0 found`). Harness and the Run run not reached. Sent to `n-kernel`.

### Stage 6 first piece, second take (`n-kernel`, `stage_modes.c` include and stage overlay dispatch `faecccec`), 2026-11-30

The revert was reverted and the branch merged (`e915ba90`). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (`357 rows, 352 named fields`, `70 files, 0 found`). Harness (`build.py` exit 0, 19 native files): proof 6 (2 pass, 2 differ, 2 reach, 0 unexpected), math 128214,
sound 1494/1494, system+video 137411 pass; the menu group as before (`ClearObject` 3064 and `StepObjectFrames` 818 differ, awaiting `n-front`/`n-object`; the totals `212372 cases in 30 units: 208490 pass, 3882 differ`). Run with Run pressed at 7000 (`7000 key=0D`, `7002`; headless, 8000 updates, exit 0; the `-g` build under `gdb` for the modes): 2/2 at 6841, 2/5 at 7001, mode 1/0 at 7257, 1/1 at 7259, **4/0 at 7260 and it stays there to update 8000**
(`mode_done` 0); stderr only `rondo: raster effect 18 (RasterEffect) is not converted: no split` (the `ModeStageLoad` stand-in line is gone). Mode 4 waits for the front end's overlay entry 4, as expected.

### Stage 6: stage start (`8f3e0fc6`, `5b484bbc`), 2026-11-30

`n-kernel`'s branch (it carried `native`'s revert and restored its files in `5b484bbc`) merged onto the tip; conflicts in `system/standins.c` and `system/stage.h` taken from the branch (`native/rondo/src/system`, `video` and `data` then equal the branch). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (357 rows, 71 files, 0 found). Harness: proof 6, math 128214, sound 1494/1494, the totals `212372 cases in 30 units: 208490 pass, 3882 differ` (system+video pass; the menu group's `ClearObject` and `StepObjectFrames` as before). Run with Run at 7000 (8000 updates): exit 0, stderr only the raster-effect-18 line, mode 4 waiting (no stage-start stand-in lines: the stage start is not reached without `n-front`'s overlay entry 4).

### Stage 6: the object core (`n-object`, branch tip `493d1998`), 2026-11-30

Plain merge (`4c663cb8`), then reverted. Headless and Linux builds exit 0 with **1 warning**: `src/object/hit.c:11:9: warning: 'HITBOX_SLOTS' redefined` (`#define HITBOX_SLOTS 16u` against `src/system/state.h:36:9`, `#define HITBOX_SLOTS 16`). `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (79 files, 0 found).
The harness build **fails** with the merge: `build.py` exit 1, `gen_traps: UNDEFINED object_apply_velocity: no prototype in the record's headers; the machine's interface lacks it`, the same for `object_clear` and `object_step_frames`
(the menu group's native adapters call the object helpers that moved from `menu/object.c` to `object/object.c`; `build.py`'s menu group does not link `object/object.c`). Proof, math, sound and system+video unchanged on the stale `unit_check` binary (not counted). Reverted (tree equal to `8f6e229d`); sent to `n-object` (warning) and `n-harness` (wiring).

### Object core with the menu group fix (2026-11-30)

`n-harness`'s menu-group fix (`build.py` links `object/object.c` and `object/wanted.c` when the object core is in) merged and kept; `n-object`'s tip `65031156` merged on top, then reverted again. Builds exit 0 with the same 1 warning (`src/object/hit.c:11:9: warning: 'HITBOX_SLOTS' redefined`). Harness build exit 1:
`gen_traps: UNDEFINED object_frame_list: no prototype in the record's headers; the machine's interface lacks it` (`object_frame_list` is declared in `src/menu/menu_internal.h:26`; no linked native source defines it once `menu/object.c` is dropped); the three earlier `UNDEFINED` lines are gone.

### Stage 6: file menu stand-in (`n-front`) and layers/stage play (`n-kernel`), 2026-11-30

`n-front`'s branch (file menu stand-in `3dd93e92`, scene 4's entry 4 `ceb7403b`, Richter tables `f230238a`, `c4525391`) merged (`2a6b9714`), and `n-kernel`'s (layers, stage play) on top (`4c4d128a`); both reverted (tree equal to `6cf9c51a`). Headless build exit 1, the only error:
`src/menu/overlay.c:27:76: error: 'stage_load_frame' undeclared here (not in a function)` (`{ title_frame, title_screen_frame, attract_frame, scene_objects_frame, stage_load_frame }`; `stage_load_frame` is defined in `menu/file_menu_standin.c:93` and declared in no header `overlay.c` includes: `menu/menu.h`, `menu/menu_internal.h`, `system/overlay.h`). `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (77 files, 0 found) for the `n-front` merge alone. Harness and the Run run not reached. Sent to `n-front`.

### Stage 6: file menu stand-in, re-taken (`n-front`, `stage_load_frame` declared), 2026-11-30

Merged (`fa1df33e`; the earlier revert reverted first; also carries the Richter foundation files, not linked into anything). Headless and Linux builds exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (77 files, 0 found). Harness (`build.py` exit 0, 20 native files): proof 6, math 128214, sound 1494/1494; `system.cases video.cases menu.cases`:
`212372 cases in 30 units: 209308 pass, 3064 differ`: `StepObjectFrames` now passes (the 818 were the adapter's list array); `ClearObject` still `3072 cases, 8 pass, 3064 differ` (the saved_attr copy; awaits `n-object`'s core). Run with Run at 7000 (8000 updates, the `-g` build under `gdb`): 2/2 at 6841, 2/5 at 7001, 1/0 at 7257, 1/1 at 7259, **4/0 at 7260, `mode_done`=1 at 7263, mode 10 sub 0 at 7265 and it stays to 8000**. stderr:
`menu: a scene overlay call (SceneCallOverlay) of a scene past the title's is not converted yet`, `menu: the file menu (FileMenuFrame): a stand-in starts a new game with Richter on slot 0 is not converted yet`, `rondo: ModeEnding is not converted yet (stage 6 or 7): the mode does nothing`, `rondo: raster effect 18 (RasterEffect) is not converted: no split`. (Mode 10 is the ending mode, not the stage load screens `n-front` expected.)

### Stage 6: the object core (`n-object`, `5694c866`), 2026-11-30

`n-harness`'s tip (the menu group keeps `menu/object.c` and adds `object/object.c`) merged (`4b59e80b`-line, kept), the earlier object-core reverts reverted, and `n-object`'s tip merged (`d142cff4`): `object/{object,sense,hit,loop,stage_hits,stage1,stage1_kinds,wanted}.c`, `data/object_tables.{c,h}`.
Headless and Linux builds: exit 0, **0 warnings** (the `HITBOX_SLOTS` warning is fixed). `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (88 files, 0 found). Harness (`build.py` exit 0, 23 native files, 45 traps): proof 6 (2 pass, 2 differ, 2 reach, 0 unexpected), math 128214, sound 1494/1494,
`system.cases video.cases menu.cases`: **`212372 cases in 30 units: 212372 pass, 0 differ, 0 reach outside; 0 unexpected`** (`ClearObject` now passes: the helper zeroes `saved_attr`); `cases/object` is written but not wired. Linux headless 7050 updates: exit 0, stderr only the raster-18 line; the Konami logo at update 300 and the title (`PUSH RUN BUTTON!`) at 7000 as before.

### Stage 6: layers, stage play, raster effects 12 and 18 (`n-kernel`, `9ec6c817`), 2026-11-30

Merged (`3b584c33`, after reverting my earlier revert of the layers merge), then reverted (tree equal to `81b96dd0`). Headless and Linux builds exit 0, 0 warnings. **`npce-find-hardware`: `4 raster`**: `data/video_tables.c:27` and `video_tables.h:22` (`uint8_t raster_table(unsigned address)`),
`video/raster.c:122` (`work_from(raster_table(EFFECT12_BANDS + step), raster_table(EFFECT12_Y_ADDS + step))`) and `:124` (`line = raster_table(EFFECT12_LINES + step)`): the function name `raster_table` matches the finder's raster entry. **`data_check.py` FAIL (1)**: `src/system/stage_play.c:304: goto: goto handler;`
(`94 files in native/rondo/src, 1 found`). The harness and the title run were not reached. Sent to `n-kernel`.

### Stage 6: the file menu stand-in plays a slot whose intro has been seen (`n-front`, `0fef2969`), 2026-11-30

Merged (`982a49ce`). Headless and Linux builds exit 0, 0 warnings; `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (88 files); harness unchanged (proof 6, math 128214, sound 1494/1494, system+video+menu `212372 cases in 30 units: 212372 pass`). Run at 7000 (`-g` build under `gdb`, 8600 updates): 2/2 at 6841, 2/5 at 7001, 1/0 at 7257, 1/1 at 7259, 4/0 at 7260, `mode_done`=1 at 7263, **mode 5 sub 0 at 7265 and 5/1 at 7269, where it stays**. stderr (once each):
`menu: a read outside the effect overlay`, `menu: a scene overlay call (SceneCallOverlay) of a scene past the title's is not converted yet`, `menu: the file menu (FileMenuFrame): a stand-in starts a new game with Richter on slot 0 is not converted yet`, `rondo: objects_spawn_stage_row`, `objects_stream_walk_full` (n-object), `player_objects`, `player_stage_start` (n-front), `stage_setup_scroll_first`, `stage_setup_scroll_second` (core) `is not converted yet ... a stand-in answers`, and `raster effect 12` and `raster effect 18 (RasterEffect) is not converted: no split`.

### Stage 6: object stream and stage bind (`n-object`, `601d9b9b`), 2026-11-30

Merged (`ede34335`) then reverted. Headless and Linux builds exit 0, 0 warnings; `npce-find-hardware` `0 nothing found`; harness unchanged (proof 6, math 128214, sound 1494/1494, system+video+menu 212372 pass). **`data_check.py` FAIL (1)**: `src/system/stage_start.c:301: a disc table's address 0x9BD2u: #define OBJECT_RECORDS 0x9BD2u` (`89 files, 1 found`):
the new `object_tables.c` defines the same address (`0x9BD2`, the object record table), so the check's address set now includes it and flags `n-kernel`'s own define in `stage_start.c`.

### Stage 6: stage flow and layers (`n-kernel`, `a5d20111`), 2026-11-30

Merged with `native/rondo/src/system`, `video` and the kernel's data tables taken from the branch (conflicts in `stage_start.c` and `standins.c`), then reverted (tree equal to `519e2f36`). Headless and Linux builds **fail**: `src/system/stage_start.c:411:13: error: implicit declaration of function 'music_boss'`, `:413:13 'music_keep'`, `:415:9 'start_done'`, `:419:9 'music_by_stage'`; and the warning `src/system/stage_flow.c:79:20: warning: variable 'at' set but not used`.
`npce-find-hardware`: `4 raster` (`raster_table`: `raster.c:122`, `:124`, `video_tables.c:27`, `.h:22`); `data_check.py` FAIL (1): `src/system/stage_play.c:304: goto: goto handler;` (`95 files`). Harness not run.

### Stage 6: `n-kernel` `10ab2d09` with `n-object` `601d9b9b`, 2026-11-30

Both merged (`system/`, `video/` and the kernel's data tables from the kernel's branch, no conflicts left) and reverted (tree equal to `c3bee076`). Headless and Linux builds **fail**: `src/system/stage_start.c:402:13: error: implicit declaration of function 'music_boss'`, `:404:13 'music_keep'`, `:406:9 'start_done'`, `:410:9 'music_by_stage'`; warning `src/system/stage_flow.c:79:20: 'at' set but not used`.
`npce-find-hardware`: `0 nothing found` (the renames cleared it). `data_check.py` FAIL (5), `96 files`: `src/system/stage_spawn.c:9` `#define SPAWN_SLOTS 0x93D0u`, `:10` `SPAWN_FRAMES 0x93D8u`, `:11` `SPAWN_KINDS 0x93E0u`, `:12` `SPAWN_X_LO 0x93E8u`, `:13` `SPAWN_Y_LO 0x93F0u` (disc table addresses in `system/`). Harness not run.

### Stage 6: kernel fixes accepted (`5c4d8aed`), 2026-11-30

`n-kernel`'s branch (`system/`, `video/` and the kernel's data tables taken from it, merge `3c1b4d75`; without `n-object`'s `601d9b9b`, whose names it reaches through weak stand-ins). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (`0 found`). Harness: proof 6, math 128214, sound 1494/1494, system+video+menu `212372 cases in 30 units: 212372 pass`.
Run with Run at 7000 (8600 updates, `gdb`): 2/5 at 7001, 1/0 at 7257, 1/1 at 7259, 4/0 at 7260, `mode_done`=1 at 7263, **5/0 at 7265, 5/1 at 7269, stays to 8600**. stderr: `SceneCallOverlay` and the file menu stand-in lines (`n-front`), and 15 `is not converted yet ... a stand-in answers` lines: `object_clear_enemies`, `objects_hit_tests`, `objects_stage_bind`, `object_stream_full_walk`, `object_stream_scroll_step`, `object_stream_section`
(`n-object`); `player_camera_frame`, `stage_camera_step`, `stage_setup_scroll_second`, `stage_tick` (core); `player_frame`, `player_move`, `player_objects`, `player_stage_start`, `player_start` (`n-front`). The raster 12/18 lines are gone. Shot at update 7400 (notes folder `stage6-shots/`, also 7000/7100/7260/7300/7599): a garbled screen of tile fragments (rows of the character set `GHLMGHLM...` and digits over purple/blue noise, a small yellow-blue block) where the stage's map and HUD are not yet right.

### Stage 6: `n-kernel` `dcb01290` (spawn tables in `data/`) with `n-object` `601d9b9b`, 2026-11-30

Both merged (`02238870`, `ce836ec7`; the owned directories taken from the branches) and reverted (tree equal to `7f1d937b`). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`. **`data_check.py` crashes** in its reader build (`check_readers`, `cc -std=gnu11 -Wall -Wextra -Werror ... src/math/math.c ...` returned non-zero): `data/system_tables.c` now includes `system/scene.h`
(line 83) and calls `data_bank(STAGE_BANK)` (line 97), which the check's standalone build of `data/*.c` and `math/` does not link. **The harness build fails**: `gen_traps: UNDEFINED data_bank: no prototype in the record's headers; the machine's interface lacks it` (same cause: `data/*.c` is linked without `system/scene.c`). The data directory must build standalone (`object_tables.c` is bank-bound at run time through a bind call, with no `scene.h`).

### Stage 6: the HUD (`n-sound`, `37f0f8c6` .. `d4e44e99`), 2026-11-30

Merged (`0bded775`; branch with `native` merged in) and reverted (tree equal to `ce748549`). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` over `hud/` and `data/hud_tables.*`: `0 nothing found`; the section 8 grep over the same files: nothing. **`data_check.py` crashes** in its reader build (the standalone compile of `data/*.c` and `math/` fails): `src/data/hud_tables.c:9` includes `system/scene.h` and `:76` calls `data_bank(STAGE_SECOND_BANK)`, the same cause as the kernel's spawn tables (`data/` must build without `system/`). The harness wiring for `cases/hud` is `n-harness`'s (not done here).

### Stage 6: the HUD with its tables bound (`n-sound`, `hud_tables_bind`), 2026-11-30

Merged (the HUD revert reverted first, then the branch; `hud/` and `data/hud_tables.c` equal the branch) and reverted again (tree equal to `0cde52f8`). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`. `data_check.py` now runs (the standalone data build links) and ends **FAIL (1)**: `src/hud/stage_tick.c:13: a disc table's address 0x8000u: #define OVERLAY_WINDOW 0x8000u`
(`96 files`; state `357 rows`, 0 problems). Harness not run.

### Stage 6: stage load trace (2026-11-30)

`RONDO_DEV_TRACE=1`, headless, Run at 7000, 7600 updates, native at `0cde52f8` (kernel `5c4d8aed`): 92 trace lines (`stage6-trace-run7000.txt` in the notes folder). After the file menu stand-in line: `scene 0` reads (op 1: 16384 B, 15587 non-zero, banks 5 6 6; op 2: 4096 B, banks 10 10 10, at 4096; op 3: 4096 B, banks 4 18 18, at 5120; op 1: 24576 B, banks 26 27 28; op 1: 24576 B, banks 29 30 31), `scene 16` (op 1: 16384 B, 7508 non-zero, banks 18 19 19), `scene 18`
(op 1: 24576 B, 12999 non-zero, banks 20 21 22; op 1: 24576 B, 24576 non-zero, banks 23 24 25; then after the `SceneCallOverlay` stand-in line: 24576 B banks 18 19 20; 24576 B banks 21 22 23; 16384 B banks 24 25 25; 22528 B banks 0 3 7; 24576 B banks 7 8 9; 4096 B banks 10 10 10; 16384 B banks 11 12 12). **No `vram list entry` line is printed after the file menu stand-in line**: all 28 vram list entries are from the power-on (the opening), none for scenes 16 or 18.

### Stage 6: the HUD accepted (`n-sound`, `OVERLAY_WINDOW` and `DEMO_WINDOW` as size expressions), 2026-11-30

Merged (`e1ab7586`; `hud/`, `data/hud_tables.*`, `system/pad.*` and `cases/hud` taken from the branch). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (`0 found`). Harness (`build.py` exit 0, 24 native files): proof 6, math 128214, sound 1494/1494, system+video+menu `212372 pass`
(the `cases/hud` unit is not wired yet). Headless run with Run at 7000 (7600 updates): exit 0, 16 `not converted` stand-in lines, none naming the HUD (`stage_tick`, `stage_gauge_frame` and `pad_override` are real now).

### Stage 6: kernel `04c36906` and object stream `601d9b9b` accepted, 2026-11-30

Both merged (`2f259477` with `system/` except `pad.*`, `video/` and the kernel's data tables from the branch; `8cfb170f` with `object/` and `object_tables` from the branch). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (`0 found`). Harness (`build.py` exit 0, 24 native files): proof 6, math 128214, sound 1494/1494, system+video+menu `212372 pass`.

Headless run with Run at 7000 (7600 updates, `RONDO_DEV_TRACE=1`): exit 0; 70 `vram list entry` lines now (the stage load's lists run); stderr: the file menu stand-in line, `rondo: object kind $20`, `$27` and `$2C` `is not converted yet (stage 1's dispatch): a stand-in does nothing` (the stream is walked: stage 1's other kinds `$21` to `$26` are real), and 9 further stand-ins
(`player_camera_frame`, `player_frame`, `player_move`, `player_objects`, `player_stage_start`, `player_start`, `stage_camera_step`, `stage_setup_scroll_second`). **The picture at update 7699 is stage 1:** the HUD (`CREDIT`, `REST`, a gauge down the left) over a night sky with a storm's trees and grass along the ground, a dark foreground structure at the lower left (notes folder `stage6-shots-b/{7300,7500,7699}.png`).

### The HUD unit group wiring (`n-harness`, `18454452`), 2026-11-30

Merged and reverted. `build.py` exit 1 with the group: `gen_traps: UNDEFINED data_bank: no prototype in the record's headers; the machine's interface lacks it` (`hud/demo.c`, the one native HUD file the group links, reaches `data_bank` through `data/hud_tables`'s or its own call; 25 native files). The run of `hud.cases` not reached.

### Stage 6: `stage_setup_scroll_second` (`n-kernel`, `722fd587`) and the HUD unit group (`n-harness`), 2026-12-01

`n-kernel`'s `722fd587` merged (`bec76051`): builds 0 warnings both, `npce-find-hardware` `0 nothing found`, `data_check.py` PASS, harness unchanged; Run at 7000 (7700 updates): the `stage_setup_scroll_second` stand-in line is gone (remaining: object kinds `$20`, `$27`, `$2C`; `player_camera_frame`, `player_frame`, `player_move`, `player_objects`, `player_stage_start`, `player_start`, `stage_camera_step`).
`n-harness`'s HUD group (its revert reverted, then the branch: the harness answers `data_bank` itself in `cases/hud/hud_stubs.c`): `build.py` exit 0 (25 native files, 21 harness files). `unit_check` over `system.cases video.cases menu.cases hud.cases`, with proof 6, math 128214 and sound 1494/1494 unchanged: **`234644 cases in 31 units: 234644 pass, 0 differ, 0 reach outside; 0 unexpected`**; `unit StageDemoPadStep: 22272 cases, 22272 pass`.

### Stage 6: kinds `$2C` and `$20` (`n-object`, `e80e7641`), 2026-12-02

Merged (`f4f9d761`; `object/` and `object_tables` equal the branch). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (`0 found`). Harness (`build.py` exit 0, 25 native files): proof 6, math 128214, sound 1494/1494, system+video+menu+hud `234644 cases in 31 units: 234644 pass`. Run with Run at 7000 (7700 updates): exit 0; stand-in lines after the merge: see the list sent to `n-object`.

### Richter and camera, first drop (`n-front`, `c94ba86d`), 2026-12-02

Merged (`126878da`, 40 files, 10,416 lines) and reverted. Compile: **0 errors, 0 warnings** on the headless and Linux builds (`ninja -k 0`). **The link fails** with 11 undefined symbols: `stage_tile_read` (8 uses, `player_terrain.c`), `stage_clear_bit_rows` (3), `scroll_y_from_level_word` (2), `fade_and_stop_sound` (2), `start_debris_burst`, `stage_tile_block_page`, `stage_tile_attribute`, `stage_camera_mode_other`, `scroll_speeds_from_bands`, `scroll_speeds_clear`.
`npce-find-hardware` `0 nothing found`; `data_check.py` PASS (`0 found`); harness build exit 0 (28 native files). Run not reached (no executable).

### Stage 6: the boss kind `$27` (`n-object`, `0f16c37b`), 2026-12-02

Merged (`a93f2977`; `object/` and `object_tables` equal the branch). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (`0 found`). Harness (`build.py` exit 0): proof 6, math 128214, sound 1494/1494, system+video+menu+hud `234644 cases in 31 units: 234644 pass`. Run with Run at 7000 (7700 updates): the `object kind $27` stand-in line is gone.

### Richter and camera with weak stand-ins (`n-front`, `0646d2f4`), 2026-12-02

Merged (`72f17550`, 41 files: the Richter first drop re-applied and `player/wanted_standins.c`). Headless and Linux builds: compile and **link**, exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (`0 found`). Harness (`build.py` exit 0, 28 native files): proof 6, math 128214, sound 1494/1494, system+video+menu+hud `234644 pass`.
Run with Run at 7000 (7700 updates, Linux build): exit 0; stderr (once each): the file menu stand-in, `fade_and_stop_sound`, `player_move`, `scroll_speeds_clear`, `scroll_speeds_from_bands`, `scroll_y_from_level_word`, `stage_clear_bit_rows`, `stage_tile_read` (not converted yet), `object kind $28`, `the boss's state $0B`. The stage at 7450 (notes folder `stage6-shots-c/`): the HUD, sky, trees and grass as before; no Richter visible (his probes find no floor: `stage_tile_read` answers 0).

### Stage 6: boss death and kind `$28`, then kinds `$2F` and `$30` (`n-object`, tip `4ab929a4`), 2026-12-02

Merged (the object core's later steps `75555e8e`, `f2790a29` up to the tip; `object/` and `object_tables` equal the branch). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS (`0 found`). Harness (`build.py` exit 0): proof 6, math 128214, sound 1494/1494, system+video+menu+hud `234644 pass`.

### Richter: `player_move` (`n-front`, `dea748ab`), 2026-12-02

Merged (`c501971d`). Builds 0 warnings both, finder 0, `data_check.py` PASS, harness green (proof 6, math 128214, sound 1494/1494, system+video+menu+hud 234644 pass).

### Object kinds `$2E`, `$31`, `$2A` and gravity (`n-object`, `fb4d23c4`), 2026-12-02

Merged (`object/` and `object_tables` equal the branch). Builds 0 warnings both, finder 0, `data_check.py` PASS, harness green (proof 6, math 128214, sound 1494/1494, system+video+menu+hud 234644 pass).

### The player unit group (`n-front` cases `04434fcb`, `n-harness` wiring), 2026-12-02

Both merged (`7f4e8f48`). `build.py` exit 0 (29 native files, 23 harness files). `unit_check` over system, video, menu, hud and player cases, with proof 6, math 128214 and sound 1494/1494 unchanged: **`273332 cases in 35 units: 273332 pass, 0 differ, 0 reach outside; 0 unexpected`**; `RichterReadPad` 34,580, `RichterClearPadOverrides` 1,009, `RichterFaceByPad` 1,018, `RichterNoteItemPress` 2,081 cases, all pass.

### Stage tile read (`n-object`, `8450cb26`), 2026-12-02

Merged and reverted (tree equal to `bc3fc05a`). Headless and Linux builds fail: `src/menu/title.c:27:5: error: redeclaration of enumerator 'TILE_ROW_A'` and `:28:5 'TILE_ROW_B'` (`menu/title.c` has `TILE_ROW_A = 0x0060`, the cycling tile rows' video address; `data/object_tables.h:129` now declares the enumerators `TILE_ROW_A`, `TILE_ROW_B` through `object/object.h`, which `menu/menu_internal.h:10` includes).
`npce-find-hardware` `0 nothing found`; `data_check.py` PASS (`0 found`); harness unchanged (proof 6, math 128214, sound 1494/1494, system+video+menu+hud+player 273332 pass).

### Stage tile read landed (`n-object`, `d21ee3f3`; `n-front` title constants), 2026-12-02

Merged (`9f33d0d3`, then `ea6d27dd`; enumerators now `TILE_HANDLER_*` and the title's `TITLE_TILE_ROW_A/B`). Headless and Linux builds: exit 0, 0 warnings. `npce-find-hardware` `0 nothing found`; `data_check.py` PASS; harness (`build.py` exit 0): proof 6, math 128214, sound 1494/1494, system+video+menu+hud+player `273332 pass`.
Dump with Run at 7000 (`-g` build under `gdb`, `stage6-stagebuffer-slots.txt` in the notes folder), at updates 7300 to 7700: `stage_buffer()` first 8 bytes `FF 00 FF FF FF FF FF FF` (block 1 uses page 0, the others none); the first 16 bytes of page 0 `FF 00 FF FF FF FF FF FF 00 00 00 00 00 00 00 00`, of pages 1 and 2 all `00` (unchanged at every sample). Object slot 0 (positions in 8-bit high/low): x `0054`, y `0066`, vy `FF1C` at 7300; x `004B`, y `0059`, vy `FF94` at 7320; x `0036`, y `0060`, vy `00BA` at 7400; **x `002F`, y `006F`, vy `0120` from 7450 to 7700, unchanged** (not landing on a floor: stuck at one place with a constant fall speed); slots 1 and 2 all zero.

### Stage 1 floor dump (2026-12-02)

For `n-object`, from the `-g` headless build under `gdb`, Run at 7000, updates 7300 and 7600 (identical; `stage6-stagebuffer-full.txt` in the notes folder): `stage_buffer()` has 42 non-zero bytes, all `03`, in page 0 only (indices `$13`-`$17`, `$48`-`$4D`, `$58`-`$5F`, `$98`-`$9B`, `$A0`-`$A3`, `$A8`-`$AE`), pages 1 and 2 zero; `g.scroll_*[0]` all 0; the 8x8 map entries around (x `0x2F`, y `0x77`) all have block number 1 (page 0) and low bytes `$84`-`$D7` and `$10`-`$2F`, whose attributes read 0; `stage_tile_read(0x2F, 0x77)` = answer `00`, across 7, down 7; `g.stage_field_82` = 0 and the list record resolves (`$9AF7`, `FF 00 FF FF FF FF FF FF 00 13 7D 05 03 00 48 7D ...`): the expansion ran.

### Stage 1 map draw trace (2026-12-02)

For `n-kernel`: `-g` headless build and an `-O0 -g` build (`build/rondo/native/headless-O0`, same sources) under `gdb`, Run at 7000, native tip. The trace file is `stage6-core-gdb-trace.txt` in the notes folder. `stage_vram_runs_expand` at update 7268 (`stage_vram_buffer` first 8 bytes `01 02 00 00 00 00 00 00`, 2 of 256 non-zero); `stage_init` first returns `WAIT_ON` at 7268, `WAIT_DONE` at 7269; `stage_setup_scroll_first` and `_second` once each at 7269;
`copy_block` 336 times (all at 7269, 232 distinct destinations over the map's 16 four-row bands; block 0 141 times (`1110` words), blocks 17 to 20 and others for the rest; bit 0 throughout); `camera_mode` 15, `column_blocks[0]` `$90`, `x_hi_screen[0]` `$0E`, `scroll_x_lo[0]` `$80`; `vram[0x385]`/`[0x386]` = `01C5`/`01C6` right after `stage_init` returns and at update 7300; two `copy_block` calls write the block that holds map word `0x385` (block 19, bit 0, at 772); no `vram_write` below `$1000` after `stage_init` returned.

### Death debris and dispatch byte wrap (`n-object`, `2c45932f`), 2026-12-02

Merged (`object/` and `object_tables` equal the branch). Builds 0 warnings both, `npce-find-hardware` `0 nothing found`, `data_check.py` PASS, harness green (proof 6, math 128214, sound 1494/1494, system+video+menu+hud+player `273332 pass`).

### Richter: `player_stage_start` finds its stage program (`n-front`, `150dccc8`), 2026-12-02

Merged (`55d43234`). Builds 0 warnings both, finder 0, `data_check.py` PASS, harness green (proof 6, math 128214, sound 1494/1494, system+video+menu+hud+player `273332 pass`).

### The boss's fireball (`n-object`, `150d345a`), 2026-12-02

Merged (`object/` and `object_tables` equal the branch). Builds 0 warnings both, finder 0, `data_check.py` PASS, harness green (proof 6, math 128214, sound 1494/1494, system+video+menu+hud+player `273332 pass`).

### Stage 1 floor probes (2026-12-02)

For `n-kernel`: `-g` build, Run at 7000, updates 7269, 7300, 7600 (`stage6-floor-dump-7269-7600.txt` in the notes folder). `scroll_x/y` hi/lo[0] and `x_hi_screen[0]`, `y_hi_screen[0]` all 0 at the three updates. `objects[0]`: all zero at 7269; `kind=01 state=00 substate=02 x=0054 y=0066 vy=FF1C` at 7300; `kind=00 state=01 substate=02 x=002F y=006F vy=0120` at 7600 (an empty slot: the earlier 'frozen' values are leftovers). `stage_tile_read` rows with a non-zero answer (x `$30`, `$60`, `$90`, y `$70`-`$F8` step 8): y `$98`, `$A0`, `$A8`, `$C8`; x `$30`: map words `114D`, `115D` (y `$98`, `$A0`) and `21A2` (y `$C8`) answer `03`; x `$60`: `119B`, `11AB` (y `$A0`, `$A8`) and `21A0` (y `$C8`) answer `03`; x `$90`: `1116` (y `$A8`) and `21A2` (y `$C8`) answer `03`; rows above (`$70`-`$90`) answer 0 at all three.

### Slot 0 watch (2026-12-02)

For `n-kernel`: hardware watchpoints on `g.objects[0].x_lo` and `.y_lo` from update 7268 (`-g` build, Run at 7000; `stage6-slot0-watch.txt` in the notes folder). First writes: `x_lo` = `$60` and `y_lo` = `$8A` at update 7269 from `load_stage_entry` (`stage_start.c:228`, `:231`, called from `stage_init`); `y_lo` = 0 at 7269 from `object_clear` (`object/object.c:16`) called by `clear_keep_place` (`player_start.c:110`, in `player_start`, called from `stage_sub_start`, `stage_start.c:419`); `y_lo` = `$8A` again at 7269 (`player_start.c:113`); then from update 7271 `y_lo` falls by 2 to 4 a frame from `player_move_y` (`player_camera_move.c:454`, via `camera_mode_follow`, `player_camera.c:139`, `player_camera_frame`, `stage_sub_play`, `stage_play.c:313`): `$86` (7271), `$84` (7274), `$83`, `$81`, `$80`, ... `$66` (7300), and `x_lo` falls `$5F`, `$5E`, ... `$54`.
Per update: slot 0 at 7270 and 7271: kind 0, state 0, x `00:60`, y `00:8A`, vy 0; at 7272: state `09`, sub 2, y `$86`, vy `FC00`; from 7274: kind 01, state 00, sub 2, vy `FE80` growing by 6 a frame (`FE86`, `FE8C`, ... `FF1C` at 7300); `game_mode` 5, `game_sub_mode` 1 (7270 to 7272) then 4 (from 7273), `game_running` 0.
`PLAYER_SLOT` is 0 (`player/player.h:16`), `richter()` is `&g.objects[PLAYER_SLOT]`.

### Richter's health trace (2026-12-02)

For `n-kernel` and `n-front`: `-g` build, Run at 7000 (`stage6-health-trace.txt` in the notes folder). `stage_sub_start` entry (update 7266): `stage` `00`, `stage_requested` `40`, `stage_start` `00`, `player_health` `00`, `game_running` 0. `player_health` `$5C` at 7270 and 7271 (set by `player_start`, `player_start.c:140`, at 7269), `$18` at 7272, `0` at 7273 (first update of `game_sub_mode` 4). A hardware watchpoint on `g.player_health` from 7265: write 1 `$5C` at 7269 (`player_start`); write 2 `$18` at 7271 and write 3 `$8B` at 7272, both in `state_frame` at `player/player_state.c:386` (`player_frame`, `player_state.c:421`, `stage_sub_play`, `stage_play.c:300`); write 4 `0` at 7272 in `out_of_health` (`player_state.c:334`, called from `state_frame`, `:387`).

### What hits Richter at the stage start (2026-12-02)

`-g` build, Run at 7000, hardware watchpoints on `g.objects[0].hit_taken` and `.health` from update 7268 (`stage6-hit-watch.txt`, `stage6-slots-7270.txt` in the notes folder). `HIT_DAMAGE(o)` is `(o)->health` (`player_internal.h:23`). Writes: `hit_taken` = `$48` and `health` = `$44` (68) at update 7270 and `hit_taken` = `$4A` and `health` = `$8D` (141) at 7271, all in `hit_store_handler` (`object/hit.c:68`, `:70`) called from `hit_test_object` (`hit.c:152`) with slot 79 (7270) and slot 80 (7271), from `hit_test_all` (`hit.c:169`), `objects_hit_tests` (`object/stage_hits.c:91`); between them `hit_taken` = 0 at 7271 from `hit_effects` (`player/player_hurt.c:163`).
Object array at update 7270: slot 0 (Richter) kind `00` x `0060` y `008A`; slot 79 kind `26` x `0000` y `0060`; slot 80 kind `00` (empty at 7270); others: slot 16 kind `20`, slot 25 kind `27` (the boss), slots 46-55 kind `21` (ten, y `$70`, x `$00` to `$120`), 58 kind `2C`, 59 kind `24`, 75-78 kind `23` (y `$B8`), 81-82 kind `22` (x `$B8`, y `$90`), 83 kind `25` (x `$68`, y `$8D`).

### hit_store_handler arguments (2026-12-02)

`-O0 -g` build (`build/rondo/native/headless-O0`), breakpoint on `hit_store_handler(object, hit, spot)`, updates 7268 to 7275 (`stage6-hit-store-args.txt` in the notes folder). Calls with `hit` = 0 (Richter): update 7270: `object` 79 (kind `$26`, state 1, x `0000`, y `0060`, `work_b` `$44`, `work_c` `$48`) and `object` 51 (kind `$21`, x `0060`, y `0070`, `work_b` `$30`, `work_c` `$3E`); update 7271: `object` 80 (kind `$29`, x `001C`, y `0030`, `work_b` `$8D`, `work_c` `$4A`), then 79, then 51; the same three (80, 79, 51) at 7273, 7274, 7275. Richter (slot 0) at x `0060`, y `$8A` (7270), `$86` (7271 to 7274), `$84` (7275).
`hit_store_handler` copies `work_c` and `work_b` of `object` into slot 0's `hit_taken` and `health` when slot 0's `hit_taken` is 0, hence `$48`/`$44` (slot 79) at 7270 and `$4A`/`$8D` (slot 80) at 7271.

### `object_record` by address (`n-object`, `cba1329f`), 2026-12-02

Merged (`object/` and `object_tables` equal the branch). Builds 0 warnings both, finder 0, `data_check.py` PASS, harness green (proof 6, math 128214, sound 1494/1494, system+video+menu+hud+player `273332 pass`). Run at 7000 (`-O0 -g` build under `gdb`): `hit_store_handler` is no longer called at updates 7270 and 7271 (no hit on Richter); `player_health` stays `$5C` and `game_mode` 5, `game_sub_mode` 1 to update 7950; slot 0: kind `00`, state `02`, x `0060`, y `008A`, vy 0, scroll 0, constant from update 7272 (he stands where he was placed); at 7271 his box: `hitbox_on` 01, `half_w` `06`, `half_h` `12`, `dx` `03`, `dy` `00`, `hitbox_pos` x_lo `63` y_lo `8A`. Stand-ins left: `scroll_speeds_clear`, `scroll_speeds_from_bands`, `scroll_y_from_level_word`; the menu's file menu line. The picture at update 7699 (notes folder `stage6-shots-d/`): HUD, sky, trees, grass, a thin blue line at the left; no Richter sprite visible.

### Scroll speeds and the level word (`n-kernel`, `51675e76`), 2026-12-02

Merged (`9dce2a9e`). Builds 0 warnings both, finder 0, `data_check.py` PASS, harness green (proof 6, math 128214, sound 1494/1494, system+video+menu+hud+player `273332 pass`). Run at 7000 (7700 updates): the `scroll_speeds_clear`, `scroll_speeds_from_bands` and `scroll_y_from_level_word` stand-in lines are gone.

### Terrain lookups and probes (`n-object`, `5063f217`), 2026-12-02

Merged and reverted. Headless and Linux builds fail: `src/object/probe.c:54:27: error: invalid initializer`, `:83:15: error: incompatible types when assigning to type 'ProbeColumn' from type 'ProbeColumn'`, and `src/player/player_terrain.h:127:16: error: redefinition of 'struct ProbeColumn'`, `:131:3: error: conflicting types for 'ProbeColumn'` (`n-object`'s `object/probe.c` and `n-front`'s `player/player_terrain.h` both define `ProbeColumn`). Finder 0, `data_check.py` PASS, harness unchanged (proof 6, math 128214, sound 1494/1494, system+video+menu+hud+player 273332 pass).

### Residency from the record's tags, the object group (`n-harness`, `e0d75435`), 2026-12-02

Merged. `build.py` exit 0 (29 native files, 26 harness files). `proof.cases`: `unit ProofStageResident: 4 cases, 4 pass, 0 differ, 0 reach outside, 0 unexpected`, `unit_check: 10 cases in 4 units: 6 pass, 2 differ, 2 reach outside; 0 unexpected`, exit 0; math 128214; sound 1494/1494; system+video+menu+hud+player `273332 pass`; `cases/object/object.cases` (the `n-data` group wired): `93874 cases in 12 units: 93874 pass, 0 differ, 0 reach outside` (ClearObjectExceptPlace 5072, ApplyVelocityX/Y 11647 each, ApplyVelocity 12512, NegateVelocityX/Y 6170 each, CopyObjectPlace and StartObjectAtPlace 10184 each, FindFreeSlotFrom30/20/50 5072 each).

### Stage ending step and the second spawn pair (`n-kernel`, `c8096f67`), 2026-12-02

Merged (`system/stage_ending.c`, `stage_spawn_rows_34`). Builds 0 warnings both, finder 0, `data_check.py` PASS, harness (`build.py` exit 0, 29 native files): proof 10 cases (6 pass, 2 differ, 2 reach outside, 0 unexpected), math 128214, sound 1494/1494, system+video+menu+hud+player+object `367206 cases in 47 units: all pass`.

### `n-object` `1612aa37` (terrain probes with the 24-unit object group), 2026-12-02

Merged (`object/`, `object_tables` and `cases/object` taken from the branch) and reverted. Headless and Linux builds: exit 0, 0 warnings (the `ObjectProbeColumn` rename cleared the clash); `npce-find-hardware` `0 nothing found`; `data_check.py` PASS. The harness build fails with the new group: `gen_traps: UNDEFINED _GLOBAL_OFFSET_TABLE_: no prototype in the record's headers; the machine's interface lacks it` (the only object that names it: `build/rondo/unit/har/native_checks_unit_cases_object_unit_object_native.c.o`), and, with `n-data`'s `unit_object*.c` put back around `n-object`'s extra files, `link failed: multiple definition of data_bank` (`cases/object/object_stubs.c:18` against the HUD group's stub) and of `list_channel_start`. Reverted (the previous `cases/object`, 12 units, 93874 cases, builds and passes).

### Per-bank residency and one `data_bank` (`n-harness`, `94983017`), 2026-12-02

Merged. `build.py` exit 0 (29 native files, 26 harness files). `proof.cases`: `unit ProofTwoOverlaysResident: 4 cases, 4 pass, 0 differ, 0 reach outside, 0 unexpected`, `unit_check: 14 cases in 5 units: 10 pass, 2 differ, 2 reach outside; 0 unexpected`, exit 0; math 128214; sound 1494/1494; `StageDemoPadStep` 22272/22272; system+video+menu+hud+player+object `367206 cases in 47 units: all pass`.

### Scroll routines in `scroll_speeds.c` with their cases (`n-kernel`, `da0ee267`), 2026-12-02

Merged and reverted. Headless and Linux builds exit 0, 0 warnings; finder 0; `data_check.py` PASS. The harness build fails: `gen_traps: UNDEFINED scroll_speeds_clear`, `UNDEFINED scroll_speeds_from_bands`, `UNDEFINED scroll_y_from_level_word` (the new system units' native adapters call them and `build.py`'s native source list does not include `system/scroll_speeds.c`).

### Play runs, first moves (2026-12-02)

`-O0 -g` build under `gdb`, Run at 7000, keys from 8800 (Right `$27`, Left `$25`, Down `$28`, X `$58` = pad bit 0 / button I, Z `$5A` = pad bit 1 / button II), slot 0 sampled every 10 updates (every update for jump and whip); files in the notes folder `stage6-play/` (`right.txt`, `left.txt`, `crouch.txt`, `jump_fine.txt`, `whip_fine.txt`) with shots (`right-*.png`, `left-*.png`, `whip-*.png`). Richter is held (frame `$47`) until about update 8811; presses before that have no effect.
Right (8800-9100): x `$43` to `$BF` at `vx $0140`, walk frames `$04`-`$0B`, floor at y `$8A` then `$92` (state 4 fall at x `$7B`); hurt (state 9, frame `$46`, health `$5C` to `$50` to `$44`) at updates 9000 and 9160. Left (8800-9000): `vx $FEC0`, state 1, facing left, but x stays `$43` for 200 updates (walk frames cycle, no movement); he reaches x `$10` only when knocked back by a hurt at 9040. Crouch (Down): state 2, frame `$0E`, held while the key is down. Pad bit 0 (X): jump (state 3, frame `$10`-`$14`, vy `FB50` up, apex y `$52`, lands y `$82` after 46 updates). Pad bit 1 (Z): state 0 sub-state 1, frames `$25`-`$2B` (22 updates, the whip animation). The figure drawn at his position is a green round shape.

### Logged services (`n-harness`, `a749cd11`) and the scroll units (`n-kernel`, `da0ee267`), 2026-12-02

`n-harness`'s tip (logged services, music requests as services, `system/scroll_speeds.c` in the system group) and `n-kernel`'s `da0ee267` content (`scroll_speeds.c`, the flash object, the three scroll units) are on `native`. Builds 0 warnings both, finder 0, `data_check.py` PASS. `build.py` exit 0 (30 native files, 26 harness files; `gen_services: 8 record wrappers, 9 native stubs, 6 services`). `proof.cases`: `ProofServiceSound: 3 cases, 2 pass, 1 differ`, `unit_check: 17 cases in 6 units: 12 pass, 3 differ, 2 reach outside; 0 unexpected`; math 128214; sound 1494/1494; the groups all pass.
`n-kernel`'s newest branch tip (`4f32c63d`, the palette effects) was taken and reverted: that branch contains `native`'s earlier revert of its own merge, so it dropped `system/scroll_speeds.c` and `system/stage_flash.c`, and with only those two files still present in `native` the build failed (`stage_flash.c:32:23: error: implicit declaration of function 'stage_flash_byte'`, `FLASH_FRAMES`, `FLASH_LISTS` undeclared) and so it must restore them on its branch.

### Stage palette effects and list channels (`n-kernel`, `c9d112e9`), 2026-12-02

Merged (`stage_effects.c`, `stage_channels.c`). Headless and Linux builds 0 warnings; finder 0; `data_check.py` PASS. Linux run to update 7400 (Run at 7000): exit 0; sky pixels `000024` (blue; before: black). Shot `stage1-palette-7399.ppm` in the notes folder.

### Walk/door arms (`n-kernel`, `406ad69e`), 2026-12-02

Merged. Three builds 0 warnings; finder 0; `data_check.py` PASS. Palette at update 7399: entries 0..15 `000 000 001 002 003 004 005 006 007 000 001 001 001 040 080 082` (as expected); 256..271 and 368..383 in `stage1-palette-7399.txt`; shot `stage1-8700.ppm` (notes folder).

### Stage substeps (`n-sound`, `91eabce9`), 2026-12-02

Merged and reverted. Builds 0 warnings both; finder 0. `data_check.py`: FAIL (3): `system/stage_flow.c:17` (`SECTION_ORDER 0x9B90u`), `:38` (`START_FRAMES 0x8456u`), `system/stage_start.c:23` (`SECTION_ORDER 0x9B90u`) are disc table addresses outside `data/`; the new readers in `data/hud_tables.c:25-26` now own them (the same two tables).

### Hurt hand-over and the item family (`n-object`, `73aad7c2`), 2026-12-02

Merged (`e6a1cf26`; `object/` and `object_tables` from the branch, the branch's deletion of `cases/object` taken). Headless and Linux builds 0 warnings; finder 0; `data_check.py` PASS. Linux run to 9320 (Run at 7000, Right held from 8800, whip every 40): exit 0, no new stderr; Richter drawn in colour, whipping, at 9300 (`stage6-items/`). No candle or enemy reached yet, so no drop was seen.

### Stage substeps, second try (`n-sound`, `d3eb342d`), 2026-12-02

Merged (after reverting my revert of `91eabce9`). Headless and Linux builds 0 warnings; finder 0; `data_check.py` PASS (the duplicate readers are gone). Run at 7000 to 7600: exit 0, no new stderr.

### The death step as the record's (`n-kernel`, `3a208761`), 2026-12-02

Merged. Three builds 0 warnings; finder 0; `data_check.py` PASS. Death run (Right held from 8800, no whip, debug build): health 0 at u10343; pieces live ($0F slots) at u10500; `stage_field_89`=1 at u10574, stock 3→2 at u10575, `stage_field_80` 1→2→3→4 (u10671), then stays 4 to u12400, `game_mode` 05 throughout: the stage does not restart. Trace `death-after-fix-10300-12400.txt` (notes).

### The route byte (`n-kernel`, `b7a874e2`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS. Boss run (Right and whip, to u9700): the boss (slot 25, kind $27) keeps health 3 and `hitbox_on` 2, states 7-9, at x $BA-$F4; the player's health $5C→$44. The boss was not killed, so the stage's exit (sub-mode 3, clear kind 4) was not reached. `boss-9000-9700.txt` (notes).

### Stage 2 skeleton and slice A (`n-object`, `3b421b98`), 2026-12-02

Merged and reverted. Builds (all four): 1 warning, `object/stage2_a.c:27:13: 'load_record_only' defined but not used [-Wunused-function]`. Finder 0; `data_check.py` PASS.

### Stage 2 slices A and B and triggers (`n-object`, `04f8f6a1`), 2026-12-02

Merged and reverted. Four builds: warnings `object/stage2_a.c:27 'load_record_only' defined but not used`, `object/stage2_b_raft.c:47 variable 'carry' set but not used`; link fails: `undefined reference to 'stage2_fall_and_clear_below'` (called at `stage2_b.c:281`; defined only on `claude/n-stage2c` and `n-stage2-b`). Finder 0; `data_check.py` PASS.

### Stage 2 slice C (`n-stage2c`, branch tip `373bc1ef`), 2026-12-02

Merged. Headless and Linux builds 0 warnings, links; finder 0; `data_check.py` PASS; Run at 7000 to 7600: exit 0, no new stderr (the kinds are not dispatched yet).

### The development start (`n-kernel`, `9b929780`), 2026-12-02

Merged (with `6435166c`, the Maria wiring). Four builds 0 warnings; finder 0; `data_check.py` PASS. `RONDO_START_STAGE=0`, 300 updates: stage 1's first screen. `RONDO_START_STAGE=2`: hangs in `stage_setup_scroll_second` (`g.raster_effect` $82, `g.column_blocks[0]` 0, `layers.c` column count wraps); sent to n-kernel.

### Stage 2 skeleton, slices A and B, triggers (`n-object`, `397a8aea`), 2026-12-02

Merged (after reverting my two reverts of the earlier tips). Four builds 0 warnings and link; finder 0; `data_check.py` PASS; Run at 7000 to 9000: exit 0, stderr only the file-menu stand-in line. Stage 2 itself is not reachable (see the development start).

### Tile script, gate, stage 2 tile piece (`n-setup`, `c403d594`), 2026-12-02

Merged and reverted. Four builds 0 warnings; finder 0; `data_check.py` FAIL (1): `system/tile_script.c:12: a disc table's address 0xA000u: #define OBJECT_ADDRESS_FIRST 0xA000u` (a disc address outside `data/`).

### Stage 2 slice C wired (`n-stage2c`, `6bf55861`), 2026-12-02

Merged. Four builds 0 warnings and link; finder 0; `data_check.py` PASS. Not on screen: stage 2 does not load yet (the development start hangs in the scroll set-up).

### Maria and the camera routing (`n-front`, `626825c4`), 2026-12-02

Merged and reverted. Headless build: 1 error, 0 warnings: `player/maria_death.c:81:27: 'NULL' undeclared` (the other files compile; the link was not reached). Log `maria-build-errors.txt` (notes).

### The file menu (`n-sound`, `2b99b2a7`), 2026-12-02

Merged and reverted. Headless build (`-k 0`): every file compiles, 0 warnings; link fails: `file_notice.c: undefined reference to 'effect_saved_colours'` (it is on `n-front`'s branch, which does not compile yet: `maria_death.c:81 NULL`). Waits for that landing.

### Stage tables by stage, byte block counter, raster effect 21 (`n-kernel`, `f3912f0d`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS. `RONDO_START_STAGE=2`, no input, headless: exits 1 before update 300 (stderr: `data: object overlay address outside its two banks or not bound`; 85 x `a VRAM list's source (0000) lies outside its banks`, also `9B86`, `9C1A`, `FF9B`); no shot.

### Maria and the camera routing (`n-front`, `343774ba`), 2026-12-02

Merged (after reverting my revert). Four builds 0 warnings and link; finder 0; `data_check.py` PASS. Draws nothing until `g.character` is 1, so no shot.

### The file menu (`n-sound`, `2b99b2a7`), 2026-12-02

Landed (my revert of its merge reverted; the branch tip was already in). Four builds 0 warnings and link (`effect_saved_colours` now from `n-front`'s tip); finder 0; `data_check.py` PASS. The menu shows only after Run on the title, so no input-free shot.

### Slice B (his), gate, tile piece, tile script (`n-setup`, `7d1f6a54`), 2026-12-02

Merged and reverted. Four builds 0 warnings and link; finder 0; `data_check.py` FAIL: its own compile of `data/*.c` fails to link: `data/stage2_b_tables.c: undefined reference to 'data_bank'` (`data_bank` is `system/scene.c`'s; the data readers must not call it).

### Per-stage list channels and palette effects (`n-kernel`, `73234a24`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS. `RONDO_START_STAGE=0`, no input, u300: stage 1's first screen (`shots/stage1-u300-73234a24.png`). Also on native: `74e65e6b` (`effect_saved_colours`), via `n-front`'s merge.

### Stage 4 skeleton (`n-object`, `a9057336`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS. Draws nothing, no shot.

### Stage 4 slice 3 (`n-setup`, `93dd9f3f`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS. Stage 4 does not start yet from the development start, so no shot. `n-stage2-bt` `7d1f6a54` stays out: `data/stage2_b_tables.c:52` still calls `data_bank`, which `data_check`'s standalone link of `data/*.c` cannot resolve.

### Stage 5 objects start (`n-stage2c`, `ec95fc42`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Stage 4 slice 1 and the bank-read fix (`n-object`, `49e00afa`), 2026-12-02

Merged; one conflict in `object/stage4.c` (the two includes, `stage4_s3.h` and `stage4_a.h`), both kept as `n-object` said. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Stage select text (`n-front`, `ebf8990b`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Slice B (his), gate, tile piece, tile script (`n-setup`, branch `n-stage2-bt2`) and `n-object` `59ec918f`, 2026-12-02

Both merged (`59ec918f`: one conflict, the same two includes in `stage4.c` in the other order, kept). Four builds 0 warnings; finder 0; `data_check.py` PASS (`data_bank` no longer called from `data/stage2_b_tables.c`).

### Cutscene engine and overlays (`n-sound`, `c211546c`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Stage 4 slice 2, part 1 (`n-stage2c`, `bb68f279`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Stage 5 piece B (`n-front`, `8f1beafc`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Stage 4 slice 2, parts 2-5 (`n-stage2c`, `368f581a`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS (`stage4_bounce_off_walls_high` is slice 1's routine; no duplicate symbol).

### Mode screens and the continue screen (`n-sound`, `a6d11830`), 2026-12-02

Merged and reverted. All four builds fail to compile `menu/cutscene.c`: `system/pad.h:16:17: error: expected identifier before numeric constant` (pad.h's macro `PAD_I` is also an enumerator name in `cutscene.c`'s enum), then 42 follow-on errors in `cutscene.c` (`TIMER_LOW`, `COUNTER_START`, `TIMER_HIGH`, `SCENE_OBJECTS`, `OPERAND`, `PLACE_X_LO`, ... undeclared).

### Scenes 58-5B, mode screens, continue screen (`n-sound`, `24fb8f51`), 2026-12-02

Merged and reverted. (1) All four builds: `menu/cutscene.c` fails to compile: `system/pad.h:16:17: expected identifier before numeric constant` (enumerator `PAD_RUN = 0x08` at `cutscene.c:25` against pad.h's `#define PAD_RUN`), then 42 follow-on errors. (2) Finder: 1 hit, `menu/ending.h:43: raster: void ending_raster_bands(...)` (the engine's `npce_line`, `npce_lines`, `npce_line_from` instead). (3) `data_check.py`: its standalone link fails: `data/scene_after_tables.c: undefined reference to 'data_bank'` (twice).

### Stage 5 pieces C and D (`n-front`, `bac781d1`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Stage 4 slice 4 (`n-stage2c`, `971d464d`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Scenes 58-5B, mode screens, continue screen (`n-sound`, `cf6211b4`), 2026-12-02

Merged without `menu/ending.{c,h}` and `data/ending_tables.{c,h}` (the ending helper's unfinished files that tripped the finder, `ending.h:43`, and the link, `ending_object_step` / `ending_effects_frame`; nothing referenced them), as `n-sound` allowed. Four builds 0 warnings; finder 0; `data_check.py` PASS (`data_bank` bound at the scene's begin). The ending files return when the helper's tip is clean.

### The ending (`n-sound`, `5edd48d8`), 2026-12-02

Merged (the ending files I had left out taken from the branch). Four builds 0 warnings and link; finder 0; `data_check.py` PASS.

### Stage 5 shared routines (`n-front`, `79001335`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Stage 5 piece B's last routines (`n-front`, `22f63631`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Overlay tables, shared effects and list channels (`n-sound`, `72f1153b`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Stage 5 spark (`n-front`, `44d2a8ab`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Stage 6, 7 and 8 skeletons (`n-object`, `4dac5e4b`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Section tables for every stage (`n-kernel`, `76ff38b0`), 2026-12-02

Merged (that commit alone, not the branch tip). Four builds 0 warnings; finder 0; `data_check.py` PASS.

### The remaining raster effects (`n-kernel`, `5ce40571`), 2026-12-02

Merged and reverted. Four builds 0 warnings; `data_check.py` PASS; finder 3 hits, all the identifier `raster_more`: `video/raster.c:213`, `video/raster_more.c:649`, `video/raster_more.h:11` (`raster_more(...)`: the finder wants `npce_line`, `npce_lines`, `npce_line_from`).

### Stage 5 piece A (`n-stage2c`, `903dc30a`), 2026-12-02

Merged and reverted. Link fails on all four builds: `multiple definition of 'stage5_spark_of_row'` (`object/stage5_spark.c:25`, `n-front`'s `44d2a8ab`, already on native, against `object/stage5_a.c:667`). 0 warnings; finder 0; `data_check.py` PASS. (`971d464d` / `claude/n-stage4s4` was landed earlier, `6c9da990`.)

### The remaining raster effects (`n-kernel`, `5ce40571` + `6c2ea5bc`), 2026-12-02

Merged (the rename `raster_more` to `plan_more_effects` clears the finder). Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Stage 5 piece A (`n-stage2c`, `903dc30a`) with `n-front` `1561d2a1`, 2026-12-02

Both merged together (piece A re-applied after my revert, then `1561d2a1` removes `object/stage5_spark.c`, so `stage5_spark_of_row` is defined once, in `stage5_a.c`). Four builds 0 warnings and link; finder 0; `data_check.py` PASS.

### Secret-route object infrastructure (`n-setup`, `4bc62b66`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

### Camera modes and per-stage camera tables (`n-kernel`, `d03915c0` + `6f3e6770`), 2026-12-02

Merged. Four builds 0 warnings; finder 0; `data_check.py` PASS.

`d03915c0` (`system/stage_camera_modes.c`) was not under `6f3e6770` and was merged separately afterwards: four builds 0 warnings; finder 0; `data_check.py` PASS.

### The development aids behind `RONDO_DEV`; the game checked as portable C11 (2026-12-09)

The aids moved behind the option (section "The game and the development aids"): `system/run_log.c` became `system/dev_log.c`,
the lockstep pad left `system/pad.c` for `system/dev_padmap.c`, and the VRAM check in `video/video.c` is under
`#ifdef RONDO_DEV`. Checking the rule found, and fixed:

- Two own-state views with 24-bit bit-fields (`Stage9Chain`'s offsets, `Stage9HangingBell`'s drop). A bit-field's place and
  size are the compiler's: under the Microsoft layout both views outgrow the 13 bytes and do not compile. Each is now three
  bytes at the place it held (`object_own_24`, `object_own_24_signed`, `object_own_24_set` in `object/object_own.h`), with
  `OBJECT_OWN_PLACE` checks. The old fields and the new give the same values for every 24-bit start value with 13 speeds and
  their adjustments, 218,103,808 cases, 0 different (the recorded runs do not reach stage 9).
- `STAGE_ID` (a compound literal) in `object/loop.c`'s static table, not a constant in ISO C: `STAGE_ID_INIT`.
- Empty initializer braces in the generated `scene_bank_data.c` and `system_lists_data.c` (C23), and an empty translation unit
  (`terrain_draw_data.c`): tablegen writes `{ 0 }` and a declaration. Regenerated: those three files change, nothing else.
- `0xF8` and `0xFF` stored into `int8_t` (`object/chain.c`, `menu/title.c`): written as -8 and -1.

| What | Result |
|---|---|
| `native/checks/portable.sh x86_64-w64-mingw32-gcc` (GCC 15, Windows headers) | 505 game files, clean |
| `native/checks/portable.sh cc` (Apple clang), and with `-Wcast-qual -Wmissing-prototypes -Wshadow` | clean |
| Release build without the aids (macOS, Metal) | 0 warnings; the game's objects call nothing outside themselves but `npce_*` and the C library (`memcpy`, `memmove`, `memset`, `malloc`, `free`, `fprintf` to `stderr`, `snprintf`, `strchr`, `strcmp`, `strcspn`, `strtol`, `exit`) and the compiler's stack and bounds checks |
| Release build with the aids (`build/rondo/native/macos`), Debug build (aids on by default) | 0 warnings |
| Both runs through the test mode, `-DRONDO_DEV=ON` | traces byte for byte the same as before the change |
| The pads the test mode fed (`RONDO_TRACE_ENGINE_INPUT`) through `--headless --input` on the build without the aids and the build with them (no test mode) | the same sound (SHA-256 of 188,831 and 152,708 updates), inspections every 5,000 updates (37 and 30) and saves |

The last row shows the build without the aids is the game the traces checked: the same input gives the same sound, picture
state and saves. (Without the test mode the run's invincibility is not applied, so both builds leave the recorded run at its
first hit, the same way.)
