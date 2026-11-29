# Palette and sprite census of the original, for the SNES port

What each scene of *Rondo of Blood* puts on the screen at once, measured against what the SNES can show:
8 background and 8 sprite palettes of 15 colours, two object sizes a frame, 128 objects, 32 objects and
34 8-pixel slivers a line. The PC Engine has 16 + 16 palettes, six sprite shapes (16 or 32 wide, 16, 32
or 64 tall), 64 SAT entries, and shows 16 16-pixel cells (32 slivers) a line.

Every number below is marked **static** (read from the decompiled code and the disc, nothing run) or
**measured** (counted per frame on Beetle PCE by `pcesnap`; counts only, never timing).

## How it was counted

**Static** (`tools/snes/spritedefs.py`, through `tools/rondo/codemap.py`'s memories, one per stage):

- Sprites. `WriteObjectSprites` (00D1:000) fills the SAT each frame from the section's 88 object
  slots; `EmitObjectSprites` (00D1:066) writes an object's frame, a count and five bytes a part. The
  part's first byte is the SAT attribute high byte (bit 0 CGX, bits 4-5 CGY), its last byte holds the
  palette, which the object's palette byte replaces or adds to. The frame interrupt maps MPR3 = base+0,
  MPR4 = base+$0A, MPR5 = base+7 before the draw (interrupt.s), and the tool reads every sprite set's
  frames through those banks. An object whose palette byte has bit 4 set is drawn only every other
  frame (the game's own flicker), so per-frame counts already include it.
- Palettes. Palettes reach the VCE in four ways: `LoadPackedPalette` (and its B and C copies) for the
  kind-1 palette effect lists (a VCE address and nine-byte blocks of colours); the kind-2 to 4 effects
  (fade, shade, colour), which rewrite palettes already loaded; `stage_programs_census.s`, which copies
  a whole colour table (512 + 256 bytes) with TIA; and the raster interrupt. All of these but the last
  run between frames, so the colour table at the end of a frame is what that frame showed. The raster
  interrupt is the one mid-frame writer: effects 8, 14, 23, 25 and 29 (raster.s, `RasterEffect8_at1` /
  `_at5`) save sprite palette 0's colours 1-15, set all fifteen to $007 below a line, and put them back
  at the screen's end. Nothing else writes the VCE during the display.
- Not done statically: which palettes each stage's lists load. The list pointers sit at $9400 of the
  stage overlay, but in every stage memory the code map gives, $9400 under MPR4 = base+4 holds the
  character scene's sector $01C3 (the same in all stages). Which bank holds the stage's lists while the
  effects run is not established by the code read so far, so the lists were not walked rather than
  walked through a bank that may be wrong.

**Measured** (`tools/snes/pcesnap`, `tools/snes/census.py`, `tools/snes/palmerge.py`):

- `pcesnap` runs the disc on the pinned Beetle PCE core with the scripts in `build/snes/census/*/s.txt`
  and writes a line per frame from the core's video snapshot after the frame: SAT entries on the screen
  by shape, the sprite palettes they use, the most sprites, slivers, PC Engine cells and SNES objects on
  one line, the distinct 16x16 pattern cells, the BG palettes of the BAT cells under the screen (at the
  frame's last scroll) and in the whole BAT, and zStage, zStageRequested, zGameMode and zRasterEffect.
- Sprite heights follow the core's own decode (CGY 0 = 16, 1 = 32, 2 and 3 = 64; vdc.cpp
  `sprite_height_tab`). The earlier pcesnap made CGY 3 128 lines tall; that doubled every 64-line
  sprite's line coverage and inflated the per-line columns (the prologue's jump11 run: 21 / 52 sprites / slivers a
  line before, 15 / 38 after). Fixed in this commit.
- SNES objects use the sizes 16x16 and 32x32: 16x16 and 32x32 are one object, 16x32, 32x16 and 32x64
  two, 16x64 four. Per line, a 32x16 is two objects across and every other shape one.
- Runs: `stage00` is the new-game run (game1), census on from the title: the menus, the opening (game
  mode $0A) and the prologue's stage. `jumpNN` are the jump runs (zStage poked to NN through the
  continue screen), each counted over its last 3,000 frames: the stage's first 1,500 frames standing,
  then 1,500 of seeded random play. A row is one run's frames of one game mode and stage with the
  display on.
- `palmerge.py` decodes the tiles of a frame's snapshot (`vdump`), finds the colours each shown palette
  really uses, and tries to merge palettes. Every snapshot's palette masks were checked against the
  census line of the same frame and match.

## The census (worst frame per scene)

Stage names are what the jump runs show; zStage is the game's stage value. Frame numbers are pcesnap's.

| scene | zStage | sprites, most | SNES objects, most | sizes | sprite palettes, most in a frame | per line: sprites / slivers / PCE cells / SNES objects | 16x16 pattern cells | BG palettes on screen / in BAT, most | raster effects |
|---|---|---|---|---|---|---|---|---|---|
| menus (new game) | 00, 40 | 46 | 68 | 16x16 16x32 32x16 32x32 32x64 | 4 | 10 / 36 / 18 / 14 | 40 | 5 / 6 | |
| opening (mode $0A) | 40 | 42 | 56 | all six | 3 | 10 / 30 / 15 / 13 | 104 | **14 / 14** (frame 10554) | 19, 20 |
| prologue, carriage ride | 00 (and 11) | 64 | **135-137** (frames 12813, 18642) | all six | **9** (15766) | 18 / 46 / 23 / 19 | 107 | 3 / 3 | 12 |
| burning town | 02 (03 lands here) | 35 | 50 | 16x16 16x32 16x64 32x16 32x32 | 7 | 17 / 34 / 17 / 17 | 49 | **13 / 13** (18670, 20685) | 21 |
| forest gate, horse | 04 | 58 | 81 | as 02 | 8 | 14 / 32 / 16 / 16 | 45 | 7 / 7 | 3 |
| stone bridge | 05 | 45 | 63 | as 02 | **9** (21179) | 19 / 48 / 24 / 22 | 55 | 3 / 3 | 6 |
| palace columns | 06 | 25 | 36 | as 02 | 6 | 9 / 26 / 13 / 13 | 39 | 4 / 4 | |
| graveyard | 07 | 35 | 43 | as 02 | 8 | 22 / 46 / 23 / 23 | 40 | 6 / 6 | |
| prison | 08 | 27 | 42 | as 02 | 8 | 12 / 28 / 14 / 14 | 45 | 3 / 3 | |
| cave lake | 09 | 20 | 31 | as 02 | 6, + palette 0 split | 8 / 26 / 13 / 13 | 35 | 3 / 3 | 23 |
| pier | 0A | 42 | 55 | all six | 8, + palette 0 split | 12 / 36 / 18 / 18 | 67 | 5 / 6 | 14 |
| pier, second | 0B | 42 | 57 | as 02 | **10** (20831), + palette 0 split | 19 / 44 / 22 / 22 | 49 | 6 / 6 | 14 |
| green halls | 0C | 22 | 31 | as 02 | 5 | 14 / 32 / 16 / 15 | 35 | 6 / 6 | |
| moonlit ruins | 0E | 34 | 51 | all six | 6 | 10 / 34 / 17 / 14 | 55 | 3 / 3 | 16 |
| tower stairs | 10 | 31 | 48 | as 02 | 5 | 8 / 28 / 14 / 14 | 47 | 2 / 2 | 24 |

All measured, except the column of sizes, which the static walk agrees with (below). "+ palette 0 split"
means the frame ran a raster effect that turns sprite palette 0 into one colour below a line while
sprite palette 0 was on the screen. The full table, with each worst frame's number and the colour-table
use, is printed by `python3 tools/snes/census.py`.

Static, per stage memory (`spritedefs.py`, the bit-7 "secret" memories included): every stage defines
all six shapes except 05, 06, 09, 0B and secret 02 and 09 (no 32x64); 458 to 750 frame
definitions a stage; the largest frame of one object has 26 parts (27 in 0A) and needs at most 34 SNES
objects (07 and secret 0A). EmitObjectSprites counts the frame's room down from $3F and stops
when the count goes below zero, after 64 SAT entries; the prologue fills all 64 (measured). Stage 08's walk ran past its tables into other data (53 parts unread), so its
static counts are not exact; the measured row stands for it.

### Not covered

- zStage 01, 03, 0D and 0F have no stage: `StageScenes` ($74B1) holds 0 for them (03's run continues
  as 02; 01, 0D and 0F never turn the display on). zStage 11 reads past the table into
  `StageScenesSecret`[0], the prologue's scene.
- The bit-7 ("secret") stage values were not reached. Poking $8N through the continue screen restarts
  at `zStageRequested & $7F` (ModeDead, game_mode.c), so all twelve runs (jump80-8E) played stage 00
  and are left out. They are reached only from the end of a stage (StageEnter), which no script does.
  Only their static sprite definitions are in.
- Each stage is measured over its first 3,000 frames. Bosses and later rooms are not reached, except
  the prologue's Death and carriage. The busiest scenes of the game may be among those not seen.

## Against the SNES's limits

| limit | worst measured | over? |
|---|---|---|
| 8 BG palettes | 14 (opening), 13 (burning town) | yes, by 6 and 5 as loaded; both fit after the steps below |
| 8 sprite palettes | 10 (stage 0B), 9 (prologue, stage 05); +1 where palette 0 is split | yes, by 1-2 (3 with the split); fits after merging |
| 128 objects | 135 and 137 (prologue start, 2 frames in each run) | yes, by 7-9, in 2 frames per run |
| 32 objects a line | 23 | no |
| 34 slivers a line | 48 asked, but the PC Engine shows 32 | no, for what the original shows |
| two sizes | 16x16 + 32x32 build all six shapes | no |
| 16 KB of object tiles (128 16x16 cells) | 107 cells in a frame (prologue) | no, but close |

**BG palettes, opening (frame 10554, 14 palettes).** Palette 0 is used only for colour 0 (the
backdrop), so 13 palettes need slots; they use 61 distinct colours (at least 5 SNES palettes; a plain
merge fits only into 12, and the one mergeable pair is 3 and C). The screen is banded, though, by
8-line rows: rows 5-9 use {1,2,3}, rows 10-15 {4,5,6,7,A}, rows 16-21 {8,9,A,B}, rows 22-24 {C,D}. Two
adjacent bands never need more than 8 slots ({1-7, A} and {4-B} are 8 each), and a band's palettes can
be written while the band before it is drawn, into the slots the band before that has finished with:
8, 9 and B into the slots of 1, 2 and 3 during rows 10-15 (96 bytes over 48 lines, 2 bytes a line);
C and D into those of 4-7 during rows 16-21. That is an HDMA palette rewrite at 2 bytes a line, no
merging needed. Other frames of the opening were not decoded; this one is its worst.

**BG palettes, burning town (frames 18670 and 20685, 12 and 13 palettes).** The colours they really
use are 31 and 35 distinct; a first-fit merge puts them into 3 and 5 SNES palettes. Palette merging
alone fits, in these frames. No 8-line row uses more than 4 palettes.

**Sprite palettes (stage 0B, frame 20831, 10 palettes).** 57 distinct colours used; first-fit merging
gives 6 SNES palettes (at least 4). The burning town's frames merge 5 into 4 and 3 into 3. Sprite
palettes change from frame to frame, so the port would reassign SNES sprite palettes per frame (a
256-byte CGRAM upload in the vertical blank) or keep a merge per stage worked out offline. Merging
re-indexes tiles: a sprite cell drawn with two PC Engine palettes that merge differently needs a copy
per merge.

**Palette 0 split (stages 09, 0A, 0B; effects 14 and 23).** Below a line, sprite palette 0's fifteen
colours become $007. On the SNES: one more sprite palette, all $007, for objects wholly below the line
(per-frame palette reassignment), and objects straddling the line split at it or recoloured by HDMA
(a 2-byte CGRAM write a line, one colour a line, takes 15 lines for the palette). It counts as one
extra sprite palette in those stages: 0B's worst becomes 7 after merging.

**Objects over 128 (the prologue's first frames).** Frame 12813: 40 sprites, 28 of them 16x64 (112
SNES objects alone) in the foreground tree trunk and grass the carriage passes at the stage's start.
Only 2 frames a run exceed 128. Fits: cut 16x64 strips that lie side by side into 32x32 objects (not
checked here), use the OBSEL 16x32 / 32x64 size pair for these frames, draw the trunk on a background
layer, or let 7-9 objects drop for two frames.

**Per line.** The game asks for up to 48 slivers and 24 PC Engine cells a line, but the PC Engine
shows only 16 cells (32 slivers) and drops the rest; the SNES's 34 slivers and 32 objects cover what
the original shows (at most 23 SNES objects a line). The port should cull to the PC Engine's 16 cells
in SAT order itself, so the SNES drops the same sprites the original did.

## FXPak Pro / sd2snes: SA-1 and MSU-1 together

**Yes, by the firmware's source and its changelog; not tested on hardware here.** Read at
`mrehkopf/sd2snes` commit 24ae854 (2026-11-12), and at the v1.9.0 and v1.10.0 tags:

- The SA-1 FPGA core is built with the MSU-1 module: `verilog/sd2snes_sa1/Makefile` lists `msu.v` in
  its sources, `verilog/sd2snes_sa1/main.v` line 353 instantiates `msu snes_msu`, and
  `verilog/sd2snes_sa1/address.v` line 116 decodes MSU-1 at $2000-$2007 in banks $00-$3F/$80-$BF when
  feature bit FEAT_MSU1 is set (no overlap with the SA-1's $2200-$23FF). The same instance is in the
  v1.9.0 tag.
- The MCU loads the SA-1 core for map mode $23 with cart type $32/$34/$35/$36 (`src/smc.c` lines
  250-256) and enables MSU-1 for any ROM with a matching .msu file, whatever the core
  (`src/memory.c` lines 457-460: `romprops.fpga_features |= FEAT_MSU1`); `src/main.c` runs the MSU-1
  streaming loop on `romprops.has_msu1` alone.
- CHANGELOG: v1.9.0 "add SA-1 support by RedGuy"; v1.10.2 "fixes MSU1 volume boost on Cx4, OBC1,
  SuperFX, SA-1, S-DD1", so MSU-1 on the SA-1 core is a configuration the author maintains. The SA-1
  and MSU-1 entries are marked [All], covering sd2snes Mk.II and FXPak Pro (Mk.III).

Sources: https://github.com/mrehkopf/sd2snes (verilog/sd2snes_sa1/Makefile, main.v, address.v;
src/smc.c, src/memory.c, src/main.c; CHANGELOG),
https://raw.githubusercontent.com/mrehkopf/sd2snes/v1.9.0/verilog/sd2snes_sa1/main.v.

Caveat for the port: MSU-1 is decoded from the SNES cartridge bus only (`sa1.v` has no MSU-1
reference), so only the S-CPU reaches $2000-$2007; SA-1 code cannot drive MSU-1 directly and must hand
requests to the S-CPU. This is a reading of the source; no release note says it. No statement from the
author naming a shipped SA-1 + MSU-1 title was found.

## Reproducing

```
cc -O2 -I ../rondoofblood/tools/toolchains/src/pce/libretro-common/include \
   -o build/snes/pcesnap tools/snes/pcesnap/pcesnap.c
build/snes/census.sh RUN                      # one run: build/snes/census/RUN/{census.csv,log.txt}
python3 tools/snes/census.py                  # the measured table
python3 tools/snes/spritedefs.py              # the static sprite definitions
python3 tools/snes/palmerge.py build/snes/census/vd00/v10554.vid   # a frame's palette merge and bands
```

The run scripts are the decompilation's `build/rondo/runs/game1` and `jump*` scripts with `census on`
added (and, for the snapshots, `vdump` at the worst frames); outputs stay under `build/`.
