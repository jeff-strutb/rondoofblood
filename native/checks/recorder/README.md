# The recorder (stage 2, decision 3)

Records the original game on Beetle PCE through libretro, headless, from input alone, to be compared with the native
game. A check: outside the engine and the game, never linked into either. Written by a writer session; **only
`n-verify` builds and runs it** (PLAN.md section 4). Nothing here has been compiled or run yet.

| File | Is |
|---|---|
| `recorder.c` | the recorder (from `nativepce/tests/oracle/oracle.c`) |
| `core-hook.patch` | the small patch to the core for PSG writes, video writes and card calls; why, in `CORE.md` |
| `CORE.md` | what libretro gives and what it does not, with file:line from the core's source |
| `rec_read.py` | reads a recording: for the state comparison (stage 3) |
| `rec_diff.py` | first difference of two recordings; plants a change; shows the instrument sees one |
| `inputs/idle.in`, `inputs/boot_probe.in` | input files |

All paths below are from the repository root, in the checkout n-verify works in (where `references/` and `build/` are).

## Build

The core must be the one at `974fe085` (`git -C references/beetle-pce rev-parse HEAD`), with the patch. The unpatched
core in `build/beetle-pce/` is left as it is.

```bash
rm -rf build/beetle-pce-hook && mkdir -p build/beetle-pce-hook && rsync -a --exclude .git references/beetle-pce/ build/beetle-pce-hook/src/ && patch -d build/beetle-pce-hook/src -p1 < native/checks/recorder/core-hook.patch
```

```bash
~/.claude/bin/cpu-run -j 8 -m 4G -- sh -c 'make -C build/beetle-pce-hook/src -j"$CPU_RUN_JOBS" platform=unix NEED_BPP=32'
```

```bash
mkdir -p build/rondo/recorder && ~/.claude/bin/cpu-run -j 1 -m 1G -- gcc -std=gnu11 -O2 -Wall -Wextra -o build/rondo/recorder/recorder native/checks/recorder/recorder.c -ldl
```

The same make line as `BUILD.md`'s core (which gave exit 0 with CHD on). The recorder needs no library but `libdl`.

## Run

```bash
~/.claude/bin/cpu-run -j 2 -m 1G -- build/rondo/recorder/recorder --core build/beetle-pce-hook/src/mednafen_pce_libretro.so --cue "references/Akumajou Dracula X - Chi no Rondo (Japan)/Akumajou Dracula X - Chi no Rondo (Japan).cue" --card "references/[BIOS] Super CD-ROM System (Japan) (En) (v3.0).pce" --frames 600 --input native/checks/recorder/inputs/idle.in --out build/rondo/rec/idle600 --shots every:60
```

Options: `--input FILE` (below; no file is no button), `--shots F,F,..|all|every:N` (pictures as PPM, 24 bits, the
core's size), `--sound FILE` (raw 16-bit stereo, 44,100 Hz), `--psg-hz H[,H..]` (default `60`: the extra quantised
PSG files), `--no-hook` (an unpatched core: no PSG writes, video writes or card calls), `--no-video-writes`, `--list`
(prints every entry the savestate holds after frame 1, with its size and whether it is recorded, and stops).
Without the hook functions in the core it stops and says so, unless `--no-hook`. Disk use is not measured: `deltas.bin`
is the file that grows; run 2 reports its size per frame.

## Input

A text file, one line per run of frames: `COUNT PAD1 [PAD2 .. PAD5]`, `COUNT` decimal, pads two hex digits, `#` to
the end of a line a comment. Frames after the last line are all 0. The pad byte is the core's own order: bit 0 button I,
1 button II, 2 Select, 3 Run, 4 Up, 5 Right, 6 Down, 7 Left; `08` is Run, `02` button II. The core's soft reset option is
off and up and down together are not allowed (the oracle's options; `env()` in `recorder.c`).

## What it records, by frame

Frame N is the Nth `retro_run`, 1-based; a frame's state is the state at its end. Everything is in `OUT/`, little-endian.

| File | Holds |
|---|---|
| `meta.txt` | `key=value`: frames, core, cue and card paths, input, whether the hook was used, region and scalar counts, picture size, `records_lost` |
| `frames.csv` | a row a frame: `frame,pad1..pad5,pic_w,pic_h,pic_fnv64`, then **every scalar** of the savestate chunks `MAIN CPU VCE VPC VDC PSG SCH0-SCH5 HuC APCM`, named `CHUNK/entry` (`CPU/PC`, `CPU/MPR` (8 bytes in one number, MPR0 lowest), `VDC/MAWR`, `VDC/CR`, `VDC/RCR`, `VDC/BXR`, `VDC/BYR`, `VDC/SATB`, `VCE/VCECR`, `MAIN/PCE_TimestampBase`, `SCH3/frequency`, ...). `pic_fnv64`: FNV-1a over width, height and each pixel's 24 bits. A value of an odd size is `0x` and hex |
| `regions.csv` | `index,name,size` of each region below; index 0 is `WRAM` |
| `deltas.bin` | the regions, as changes since the frame before (frame 1: since zeros): `RRD1`, `u32` regions; then each frame: `u32` frame number, and for each region in index order runs of `u32` offset, `u16` length, bytes, closed by offset `0xFFFFFFFF`. Changes less than 8 bytes apart are one run. `rec_read.py` replays it |
| `shots/frame_N.ppm` | the picture, for the frames `--shots` named |
| `psg.csv` | each PSG write: `frame,time,rel,reg,value,addr` |
| `psg.txt`, `psg_60.txt`, ... | the same writes in `npce-check writes` format (`TICK REG VALUE`, `music HZ` first). `psg.txt`: TICK is the PSG cycle (master clock / 3), `music 7159091`. `psg_H.txt`: TICK = floor(time x H / master clock). Writes to a register above 9 are not in these (counted in `meta.txt`) |
| `calls.csv` | each System Card entry executed (an address in `$E000`-`$E0F0`, step 3, with the card's bank mapped): `frame,time,rel,pc,name,a,x,y,p,s,mpr0..mpr7,al,ah,bl,bh,cl,ch,dl,dh,ret`. `al`..`dh` are the card's eight argument bytes (`$20F8`-`$20FF`, system-card.md section 2), `ret` the return address of a `JSR`. `name`: from the table in nativepce's `system-card.md`; `psg_bios` and `grp_bios` take their command in `dh` |
| `video_writes.csv` | each video controller (`vdc`, register port 0, 2 or 3) and colour encoder (`vce`, port 0-7) write: `frame,time,rel,kind,reg,value` |
| `sound.raw` | with `--sound`, as asked |

`time` is the core's master clock (21,477,272.7 Hz) from power-on, `rel` is `time` less the clock at the end of the frame
before: a scanline is about `rel / 1365` (unverified, `CORE.md` section 6). The regions: `WRAM` (work RAM `$F8`, 8,192
bytes, from libretro, checked against the savestate every frame), `HuC/CDRAM` (64 KB, `$80`-`$87`), `HuC/SysCardRAM`
(192 KB, `$68`-`$7F`), `VDC/VRAM` (64 KB), `VDC/SAT` (512), `VCE/color_table` (1,024: 512 colours), `APCM/ADPCM.RAM`
(64 KB), each channel's `SCHn/waveform` (32). The sprite table the game writes is in `VDC/VRAM` at `VDC/SATB`; `VDC/SAT`
is the core's copy after the DMA.

The state comparison (stage 3) reads `frames.csv` and `rec_read.py`; `state_fields.csv` gives it addresses into `WRAM`,
`HuC/CDRAM` and `HuC/SysCardRAM` (offset = address less bank x 8,192). `npce-check` reads `psg_H.txt` / `psg.txt`.

The recorder stops on: a core without the hook (no `--no-hook`), no work RAM or one that differs from the savestate's,
a savestate it cannot parse, a layout that changes between frames, one frame not giving one picture, and any record the
hook lost.

## The patch's conditions (master, 2026-11-30)

1. **Pristine references.** `references/beetle-pce` is never changed: the patch is applied to the rsync'd copy
   `build/beetle-pce-hook/src/` only. The unpatched core stays in `build/beetle-pce/src/`, because run 5 needs both.
2. **The patch changes no emulation**: run 5 below proves it, same input on the unpatched and the patched core.
3. **A lost record refuses the run.** The log holds 262,144 records of 40 bytes and is emptied after every frame
   (`recorder.c`, the drain loop; the log: `pce.cpp` `rec_new`). A frame that fills it makes `retro_recorder_dropped()`
   non-zero and the recorder stops with "a record was lost; the recording is not complete" (exit 1); nothing is written
   as complete (`meta.txt` is written only at the end).
4. **What a card entry record is.** The hook runs where the CPU is about to fetch an opcode: `huc6280.cpp`, in `RunSub`
   just before `lastop = RdOp(PC)` (line 627 in the pristine file, 631-633 in the patched one). It logs when the PC is
   `$E000`-`$E0F0` in steps of 3 and MPR7 is 0 (`pce.cpp`, `rec_card_entry`): the card's 81-entry jump table in bank 0
   (nativepce `system-card.md` section 3), every entry a 3-byte `JMP` stub that never falls through to the next. So
   the record means "execution began at this stub", whatever got there. **The hook does not tell a `JSR` from a `JMP`**
   (both only set the PC). It records the two stack bytes above S as `ret`; they are a return address only for a `JSR`.
   A call from the card's own code is told by `ret`: a `ret` of `$E000` or above (the card's bank 0 at MPR7 = 0) was
   called from the card; a `ret` below it from the game, or from a code the game loaded. A `JMP` into a stub shows a stale
   `ret` and is told from a `JSR` only by the code at the previous record or the caller's address, which is not recorded. Whether any
   caller `JMP`s into the table is not known; the first runs' `calls.csv` shows `ret` values and is what decides it.

## First runs for n-verify

What each should give, said before it is run. Where this says "not known" it is, and is what the run is for.

**0. Build.** The patch applies with `patch` printing `patching file mednafen/pce/pce.cpp` and `.../huc6280.cpp`, no
reject. The core builds, exit 0, `mednafen_pce_libretro.so` present, and `nm -D` on it lists `retro_recorder_enable`,
`retro_recorder_drain`, `retro_recorder_dropped`. The recorder compiles; neither compile has been tried, so a syntax
error or a warning is possible: send it back to the writer with the message.

**1. The core runs the disc.** The same run line with `--frames 1 --list --out build/rondo/rec/list`, no input. Expected:
exit 0; no "Firmware not found" or load failure; the listing includes these lines (tab-separated; sizes from the core's
source) `HuC/CDRAM 65536 region`, `HuC/SysCardRAM 196608 region`, `VDC/VRAM 65536 region`, `VDC/SAT 512 region`,
`VCE/color_table 1024 region`, `APCM/ADPCM.RAM 65536 region`, `MAIN/PCE_TimestampBase 8 scalar`, `CPU/PC 2 scalar` (or
4: the core's type decides), `CPU/MPR 8 scalar`, and last `WRAM 8192 region (libretro system RAM)`. If the card or disc
is refused the message says which; that is the stage's first fact failing, and goes to the master.

**2. The same twice.** Two runs of 600 frames, `inputs/idle.in`, `--shots every:60`, to `build/rondo/rec/idle600a` and
`...b`. Expected: both exit 0 in the same seconds order of magnitude; each `frames.csv` has 601 lines (header and 600);
`meta.txt` says `frames=600`, `hook=yes`, `records_lost=0`, `regions` of at least 14 and `picture` a size near 280x243;
`shots/` has 10 pictures; `deltas.bin` starts `RRD1`; `calls.csv` has its first record in the first frames (the card's
own boot calls the card's entries; which, is not known); `python3 -I native/checks/recorder/rec_diff.py A B` prints
`the same: 600 frames ...` and exits 0, and `python3 -I native/checks/recorder/rec_read.py A digest` equals B's digest.
Report: the run's wall time, `deltas.bin`'s size, and the line counts of `psg.csv`, `calls.csv`, `video_writes.csv`. A
difference between the two runs would be a finding about the core (non-determinism), not to be worked around.

**3. Boot to the title by input alone.** `inputs/boot_probe.in`: nothing for 1,200 frames, then Run four frames in every 120,
seven times (ends at frame 2,640). Run it for 4,000 frames with `--shots every:60` to `build/rondo/rec/boot`. About how
many frames the way takes is **not known**: from the source nothing says; the shots do. Look at the pictures (the
frames' PPMs; `pic_fnv64` repeating shows a still screen). Expected, as a hope and not a result: the logos and the
opening play, and a title screen shows by about frame 4,000 or sooner. Then write the first frame at which the title is
shown and the pad bytes that got there as `native/checks/recorder/inputs/boot_to_title.in` (a writer's job to tune if the
probe misses the title: report the pictures' frame numbers), and rerun twice as in run 2: the two must be the same.
Finish line for stage 2: a recording of the original from power-on to the title, from an input file alone, with its
WRAM, regions, PSG file and calls, run twice the same.

**4. A planted difference.** Both parts, on the recordings of runs 2 and 3:

- *In the instrument:* `rec_diff.py idle600a idle600b --plant 300:WRAM:16:0xFF` must print `first region difference:
  frame 300, WRAM, offset 0x10: 0x.. against 0x..` and exit 1 (the pair of bytes shown differ by `0xFF` in every bit).
  With `--plant 1:WRAM:0:1`: frame 1, offset 0x0. Without `--plant`: exit 0. A plant at a frame past 600 or a region
  name that does not exist is a usage error and is not a result.
- *In the input:* a copy of `idle.in` with Run pressed one frame at frame 300 (`299 00`, `1 08`, `100000 00`), 600
  frames, to `build/rondo/rec/idle600p`. `rec_diff.py idle600a idle600p` must exit 1 and say the first scalar difference
  is in `pad1` at frame 300 (that column differs by construction); with `--ignore-pad` the first state difference is at
  frame 300 or later: **which frame is not known** (the game reads the pad at its next vertical blank; the title may
  not respond to Run at all, in which case `--ignore-pad` finds no difference and exits 0, and run 3's later input
  point is the one to plant at: press Run on the title). Report what it says.

When stage 3's comparison exists the same plan applies to it: a change planted in a native-side value (a field's
address, one value in a copy of the recording) must be reported at its frame and field, and an unplanted pair must not.

**5. The patch changes nothing.** The same input on the unpatched core and the patched one with the log on, same frame
count, 4,000 frames of `inputs/boot_probe.in` (and once 600 of `idle.in`). Unpatched: `--core build/beetle-pce/src/mednafen_pce_libretro.so --no-hook`
to `build/rondo/rec/probe-plain`; patched: as run 3 to `build/rondo/rec/probe-hook`. Expected: both exit 0, and
`python3 -I native/checks/recorder/rec_diff.py probe-plain probe-hook` prints `the same: 4000 frames ...` and exits 0, which
is **0 differing frames** in every scalar (CPU, VDC, VCE, PSG, the timestamp base), every region (work RAM, CD RAM,
card RAM, VRAM, sprite table, colours, ADPCM RAM) and every picture hash (`pic_fnv64`); `rec_read.py ... digest` equals
for the two. Any difference stops the patch's use and goes to the master with the first frame and field.

## Not done

- Nothing has been compiled or run. The first compile may find errors in `recorder.c` and in the patch's added code.
- The title-reaching input file (`boot_to_title.in`) does not exist yet: it needs run 3.
- The 2-player pads' bytes are passed but only pad 1 has been thought through; `pce_default_joypad_type_p1` is a
  2-button pad, the game's own.
- Mid-frame state beyond the writes (a raster interrupt's effect on a line) is the written records' business, not
  recorded as an image per line.
