# Rondo of Blood on the SNES: assessment and plan

Written 2026-12-01. Sections 1 to 10 take nothing from the earlier SNES attempt
(branch `snes-port`; `snes-4c-alloc` and `snes-sprcolour` are parts of its
history), which was not read while they were written. Section 11 is the
analysis of that branch the maintainer then asked for.

## 1. Direction (the maintainer's, typed in chat)

- A **true native port**, not the PC Engine's code run on an SNES. The two
  machines handle palettes, sprites and drawing differently, so each of those
  is done the SNES's way.
- **Any SNES hardware or special chip is available.** This plan uses the SA-1
  and MSU-1.
- **Logic is converted, not transliterated and not rewritten** (decided
  2026-12-01):
  1. Pure logic (enemy behaviour, physics, hit tests, state machines) is
     converted routine by routine into native 65816 on a native memory
     layout, keeping its behaviour, and checked frame by frame against the
     original.
  2. Everything that touches video, sound, loading or data formats is written
     fresh for the SNES.
  3. Routines that mix the two are split: the decisions are kept, the
     hardware half is replaced.
- Nothing PC Engine-shaped is left in the result: no bank switching, no
  one-byte columns for multi-byte values, no model of the PC Engine's video
  chip.
- No trial and error. Each step states its expected result before it is
  built, and is judged against the original.

## 2. What was measured

About 158,000 gameplay frames of the original on the pinned PC Engine core:
Stage 0, eleven stages by seeded random play, ten attract demos (which show
boss fights) and three cutscenes. Per frame: CPU time by routine, VRAM and
palette traffic, and the sprites, tiles and colours of the picture. Four
read-only surveys of the assembly and C on main (video, sound, memory and
loading, CPU features). SA-1 bus timing, SA-1 with MSU-1, and MSU-1
pause, resume and loop were read from the bsnes source.

### 2.1 CPU

All of the game's work runs inside the vblank interrupt; the main program is
a jump to itself (`KernelIdle`, bank $69 offset $0174).

| | PC Engine | stock SNES CPU | SA-1 |
|---|---|---|---|
| typical stage frame | 33-45% busy | 58-79% | 19-26% |
| heaviest scenes (wyvern, bridge) | 66% median, 97-99% peak | 112-116% median, 160-171% peak | 37-38% median, 58% max |

The SNES columns are the same instruction stream priced at 65816 timings (a
cost model, not a run). The stock CPU is about 1.7 times slower than the
HuC6280 on this code. Logic alone, with the sprite builder, sound driver,
BIOS and video copying taken out, is 30% of a stock frame at the median, 77%
at the 99th percentile and 80-100% in the heaviest scenes. On the SA-1 no
measured frame passes 58%, and the 252 frames where the PC Engine itself
overran price at 63% or less. **The SA-1 runs the game; the stock CPU does
the frame's video and sound housekeeping.**

Of the PC Engine's busy time, about 36% in Stage 0 is the sprite table
builder and up to 27% in heavy scenes is a CPU loop copying tiles to VRAM.
Both are replaced (native OAM building, DMA).

### 2.2 Picture: demand against the SNES's limits

| demand (maximum over all frames) | measured | SNES | result |
|---|---|---|---|
| resolution | 256 x 225 | 256 x 224 | one line lost, or the 239-line mode |
| tilemap | 64 x 64 in play; title 128 x 32 | 64 x 64 | fits in play; the title streams columns |
| background tiles on screen / in the map | 772 / 880 | 1,024 a layer | fits |
| background palettes on screen | 8 | 8 | fits, no margin |
| sprite pixels on a line | the PC Engine shows 256 | 272 | SNES is ahead |
| OBJ count, 16 and 32 sizes mixed | 135 (99th percentile 107) | 128 | one frame over with a naive split |
| distinct 16 x 16 sprite cells in a frame | 104 in play; 156 in a cutscene | 128 | play fits; cutscene art goes on a background layer |
| new sprite cells in a frame | 99th percentile 29 or fewer (3.7 KB) | about 5.5 KB a vblank | fits |
| tile and map upload in a frame | 99th percentile about 1,000 words, max 2,105 | the same budget | fits; the worst frames are scheduled |
| colours on screen | 123 | 256 | fits |
| **sprite palettes at once** | **12 in use, 11 after free merging** | **8** | **over** |

Sprite palettes are the one limit the hardware does not simply cover: 1.6% of
all frames need more than 8, up to 40% of the frames of one scene. With the
sprite art re-indexed at build time so palettes share colours, all but 134 of
158,000 frames fit in 8.

### 2.3 What the original does that the SNES does differently

- **Video access.** The game writes VRAM at any time and reads it back at 134
  sites, terrain collision among them. The SNES allows neither outside
  blanking.
- **Raster effects.** 31 handlers, the densest splitting every 2 lines; some
  switch sprites off mid-frame or change sprite colours.
- **Graphics data.** Background tiles are byte for byte the SNES's 4bpp
  format. Sprite patterns, tile numbers and the VRAM layout are not.
- **Music and speech.** 20 whole CD tracks with repeat, once, fade and pause;
  the game never reads the play position. Cutscene speech is 7 streams (about
  3 MB) that never overlap the music.
- **PSG.** The game's own driver, ticked once a frame: 6 channels, noise, 90
  waveforms, no sampled playback, no LFO.
- **Voices.** Each stage keeps a full 64 KB ADPCM bank resident: about 72 KB
  as BRR, which does not fit the SPC700's 64 KB.
- **Memory.** True mutable state is about 10 KB; the rest of the 256 KB holds
  disc data. The save file is 144 bytes.
- **Code.** 7,553 routines, 147,573 instructions. 415 routines (5.5%) touch
  hardware, 243 of them the video chip. 2.7% of instructions have no 65816
  form (bit tests and sets, register clears and swaps, mapper writes, block
  moves, the VDC stores).

## 3. Architecture

| part | on the SNES |
|---|---|
| game logic | converted 65816 on the SA-1; state in the SA-1's RAM, laid out natively |
| frame housekeeping | the stock CPU in NMI: OAM, VRAM and palette DMA, HDMA tables, pads, sound and MSU-1 commands |
| background | the tilemap and the collision map kept in RAM; changes queued and sent by DMA in vblank |
| sprites | frames converted at build time to OBJ lists; a native builder fills OAM; cells streamed into the 16 KB OBJ area |
| palettes | built at build time for 8 background and 8 sprite palettes; a RAM copy carries fades and flashes; sent in vblank |
| raster effects | HDMA tables built each frame (scroll bands, layer switches, colour changes) |
| HUD | the second 16-colour background layer (BG2), in front of the sprites (ruled, section 8.1) |
| large bosses, cutscene art | background layers where that frees sprites and sprite palettes (decided per case from measurement, section 5) |
| music, cutscene speech | MSU-1 tracks |
| PSG effects and jingles | a native SPC700 driver playing the same sequences |
| in-game voices | BRR on the SPC700, streamed or held per section (section 5) |
| disc data | converted at build time into cartridge ROM; MSU-1 data for anything past 8 MB |
| saves | the SA-1's battery RAM |

Every build starts from the user's own disc, as the decompilation does; no
game data is added to the repository.

## 4. How each step is proved

The original on the pinned PC Engine core is the oracle, as it was for the
decompilation; bsnes runs the port.

- **State.** Each named piece of game state (object fields, player, camera,
  random numbers, stage progress) is compared frame by frame between the
  port and the original through a table of name to address on each side.
- **Picture.** The port's frame and the original's are compared pixel by
  pixel, colours mapped 9-bit to 15-bit exactly. A difference is a defect
  unless it is one this plan names (the 225th line; a scene ruled on in
  section 5).
- **Sound.** The sequence of notes, volumes and waveforms the driver plays
  is compared event by event; the audio itself is compared by ear and by
  spectrum, since the two sound chips cannot match sample for sample.
- **Limits.** A build-time check proves, for every stage section, that its
  sprite palettes, background palettes, tiles and sprite cells fit the SNES,
  from the game's own placement data, not from sampled play.
- **Speed.** The port's frame time on bsnes is measured against section 2.1's
  prices; no frame may overrun that the original did not.

## 5. Open items, settled by measurement before the part they affect is built

1. **Sprite palettes over 8.** Find which sprites hold which palettes in the
   134 frames that do not fit after re-indexing, and whether the HUD is
   sprites (one screenshot suggests so; not confirmed). Then choose per
   scene: HUD on a background layer, a boss on a background layer, or
   re-indexing alone.
2. **Coverage.** Random play and the attract demos do not reach every room
   and boss, and background palettes sit exactly at 8. Replace sampling with
   the build-time limit check of section 4, driven from each section's
   object lists and palette loads.
3. **Voices.** Which clips each section can play, from the driver's tables
   and the stage data; then streaming to the SPC700 or a per-section set.
4. **ROM size.** A census of distinct graphics, map and sound data on the
   disc (code is 309 KB distinct).
5. **OBJ count.** The one frame over 128 came from a fixed-grid split; the
   build-time converter's own split is measured on every frame of every
   object.
6. **The 225th line.** 224 lines, or the 239-line mode at the cost of
   vblank time.
7. **The cost model.** Section 2.1 is priced, not run. The first converted
   routines are timed on bsnes to confirm it.
8. **Survey facts.** The idle loop, the sprite builder and the tile copy
   loop were checked directly; the other survey findings are cited to file
   and line and are re-read when their part is designed.
9. **The sound processor's assembler.** The pinned ca65 assembles the 65816
   but not the SPC700. One is chosen and pinned before step 5.
10. **The S-CPU's ROM speed.** The header says slow ROM (map mode $23), as
    the SA-1's own games do. Whether the S-CPU's housekeeping needs fast
    ROM is measured in step 4.

## 6. Order of work

Each step is done when its proof in section 4 passes.

1. **Tools.** The measuring harness kept in `tools/`; a bsnes harness with
   the same script format; the state, picture and sound comparisons; an
   empty SA-1 and MSU-1 cartridge that boots on bsnes. Built, except the
   state comparison (section 7).
2. **Open items 1 to 6** measured and ruled on.
3. **Asset build.** From the disc: tiles, maps and collision; sprite frames
   to OBJ lists; palettes; the limit check. Proved by rendering each stage's
   screens and each object's frames against the original with no game code.
4. **Native video.** Tilemap and collision in RAM, the DMA queue, the OAM
   builder, palette copy with fades and flashes, HDMA raster effects.
   Proved on scripted scenes against the original's picture.
5. **Native sound.** MSU-1 music and speech, the SPC700 driver, voices.
6. **Kernel and frame loop.** The frame's order of work, input, random
   numbers, mode dispatch, loading from ROM, saves.
7. **Stage 0.** The player, the common objects and Stage 0's own, converted
   and proved in lockstep from the first frame to the stage's end.
8. **The other stages,** one at a time, in the same way.
9. **Menus, the title, cutscenes, the ending.**

## 7. Step 1 as built

    ./setup.sh snes                     both cores (pinned, patched only to be inspected) and the tools
    python3 tools/snes/build.py         build/snes/rondo.sfc, rondo.msu, rondo-1.pcm
    python3 tools/snes/bootcheck.py     the cartridge boots: 19 checks, exit 1 if any fails
    python3 tools/snes/measure/run.py   the original measured (every script, or the ones named)
    python3 tools/snes/measure/reduce.py    section 2's tables from those runs
    python3 tools/snes/piccmp.py PCE.ppm SNES.ppm   the two pictures, pixel by pixel

| | |
|---|---|
| `snes/` | the port's source: `boot/` (header, the S-CPU's start, the SA-1's start), `include/` |
| `tools/snes/measure/` | the harness that measured section 2, on the PC Engine core; it also logs every sound command and every PSG write |
| `tools/snes/snesbox/` | the port run headless on bsnes, with the same script format; dumps work RAM, BW-RAM, internal RAM, VRAM, OAM, CGRAM and the PPU's own frame |
| `tools/snes/scripts/pce/`, `snes/` | input scripts for each side |
| `tools/toolchains/patches/` | the cores' inspection patches (PC Engine: the four the measuring core was built from; bsnes: memory and frame exports) |

What step 1 proved or found:

- **The cartridge.** bsnes takes it as an SA-1 board with 256 KB of BW-RAM;
  the SA-1 runs and both processors count the same frames; the MSU-1 answers,
  its data file reads back and its track plays. Without the MSU-1's files the
  MSU-1 checks fail, as they should.
- **The measurement repeats.** The harness in the repository, on a core
  rebuilt by `setup.sh`, gives a Stage 0 `frames.csv` byte for byte the
  assessment's.
- **Where a frame ends on bsnes.** At the first clock of the vblank line,
  before that vblank's NMI is taken (`sfc/cpu/timing.cpp`). After N frames
  a dump shows the work of N - 1 NMIs.
- **The picture's rows.** The game's 225 lines are rows 3 to 227 of the PC
  Engine core's 243-row frame (measured over four runs).
- **Colours need no table.** The PC Engine core draws level L of a 3-bit
  channel as the 5-bit values 0, 4, 9, 13, 18, 22, 27, 31; the port's rule
  `L << 2 | L >> 1` gives the same eight. `piccmp.py` compares in levels.
- **The MSU-1 is silent until the sound processor runs.** bsnes mutes it
  while the DSP's mute flag is set, which nothing clears before step 5.
- **bsnes's libretro core exports no memory,** hence its patch.

Not built: the **state comparison**. Both sides' dumps exist (`dump` in each
harness); the table of names to addresses on the SNES side follows from the
memory layout, which is designed with the kernel (step 6). The **sound
comparison** has its oracle (the original's command and PSG logs) and gets
its SNES side with the driver (step 5).

## 8. Step 2: the open items, as measured

`python3 tools/snes/measure/owners.py` gives every number in 8.1, from the
runs of `tools/snes/measure/run.py` (16,163 frames examined: every frame over
8 sprite palettes, every frame with more than 6 background palettes, and
every 30th frame).

### 8.1 Item 1: sprite palettes over 8 (measured and ruled)

- **Every sprite comes from one of 88 object slots,** drawn by one routine.
  The harness records which object drew which sprites at the moment the game
  finishes its sprite table. (Sampling at the emulator's frame end mixes two
  of the game's passes in heavy frames; the first run of this measurement did,
  and its numbers were discarded.)
- **The HUD is sprites:** slots 87 (score, hearts, life gauge), 86 (item box)
  and 85 (boss gauge), 4 to 8 sprites in all, at fixed places, drawn first
  (in front). It holds up to 3 palettes of about 12 colours each, 10 to 27
  colours in a frame, and up to 11 colours in one 8 x 8 tile.
- **With the HUD among the sprites, 121 frames cannot fit 8 palettes** even by
  an exact search over every packing (120 in attract demo 83, 1 in stage $0B).
- **Without the HUD, the sprites fit 8 palettes in every frame** once their
  art is re-indexed at build time (the most needed is 8, once). Rearranging
  palettes without touching pixels is not enough: 12 frames stay over.
- **The HUD cannot go on the 4-colour layer** (BG3): its tiles have up to 11
  colours.
- **The background with the HUD on a 16-colour layer fits 8 palettes in every
  frame** when both are packed by each tile's own colours (the most needed is
  8, in 417 frames). Packed palette by palette instead, 217 frames of attract
  demo 84 do not fit.

Ruled (the maintainer, 2026-12-01): **the HUD is drawn on the second 16-colour
background layer (BG2), in front of the sprites; sprite art and background
tiles are re-indexed at build time, tile by tile.** Layer order in Mode 1 gives it: HUD tiles at
high priority on BG2, front sprites at OBJ priority 2, the playfield at low
priority on BG1, sprites behind the playfield at OBJ priority 1.

What this leaves for step 3 to prove: these are packings frame by frame. The
build-time check must show one assignment for each stage section that holds
for every frame of it, and that no palette write in the section (fades,
flashes, cycling) changes one of two colours that were merged.

### 8.2 Item 6: the 225th line (measured and ruled)

The last picture line (row 227 of the PC Engine core's frame) is not one flat
colour in 20% to 40% of the frames of the attract runs measured, so it does
carry picture. The SNES's choices: 224 lines, losing that line; or the
239-line mode, keeping it and cutting vblank from 37 lines to 22, which takes
about 40% of the time for uploads (5.5 KB a frame to about 3.3 KB) against a
measured 99th percentile of 2 to 4 KB.

Ruled (the maintainer, 2026-12-01): **224 lines.** The port shows the
original's first 224 picture lines; its 225th is not shown.

### 8.3 Item 4: ROM size (measured)

`python3 tools/snes/census.py` walks the game's own load tables on the disc
(95 scenes, 54 voice banks, 7 speech streams; the streams' 1,474 sectors
agree with the count made from the code).

| what the tables load | distinct, not blank |
|---|---|
| program and data (code is 309 KB of it) | 5.16 MB |
| voice banks (ADPCM; about 2.1 MB as BRR) | 1.90 MB |
| speech streams (become MSU-1 tracks) | 3.02 MB |
| named by no table and not a copy of a named sector | 1.20 MB |

Of the disc's 20.8 MB, 2,073 sectors are copies and 599 are blank. The 1.2 MB
no table names is read some other way or not at all; it is not yet
attributed. Program and data with all of it is 6.4 MB, inside the SA-1's
8 MB; with the voice banks it is 8.5 MB, so the voice banks or part of the
data go in the MSU-1's data file. Capacity is not a risk either way.

### 8.4 Not yet measured, and where each now belongs

- **Item 2 (the build-time limit check) and item 5 (the converter's own OBJ
  split)** need the parsers of the game's frame tables, palettes and stage
  data, which are the first parts of the asset build. They are measured as
  step 3 begins, before any converted asset is used.
- **Item 3 (voices by section)** is measured before step 5.
- **The 1.2 MB no load table names** is attributed in step 3.

## 9. Step 3: the asset build, as it stands

### 9.1 Built and proved

- **The game's memory from the disc alone** (`tools/snes/assets/disc.py`).
  The boot's and every scene's load lists are replayed into the 256 KB of
  banked RAM. Proof: at the entry of each of the 11 stages measured, the
  replay is the emulator's RAM byte for byte, except the two buffers the
  game writes itself (the save and work buffer at $7D00-$7FFF of bank $6A
  in every stage; the VRAM copy at $9C00-$9FFF of bank $68 in stages $0C
  and $10).
- **The sprite frames from the game's own tables**
  (`tools/snes/assets/sprites.py`). The module reads the sprite sets and
  frames and writes the sprite table as the game's two routines do. Proof:
  in all 33 dumps of the 11 stages (691 sprites), the table made from the
  disc's tables and the dump's objects is the original's, word for word.
- **The survey** (`sprites.py survey`): 9 sprite sets; set 0 is the player
  (121 frames for Richter, 88 for Maria), 1 the player's own objects, 3 and
  5 are shared by every stage, 4, 6, 7 and 8 belong to the stage. About
  4,060 frames in all. All six sprite sizes are used. Before any blank part
  is dropped, the largest single frame needs 42 OBJ.

- **What the loads put in video memory** (`tools/snes/assets/video.py`).
  The module runs the game's VRAM lists and command streams as its
  interpreter does, into a model of VRAM that keeps each word's place on the
  disc. Proof, in two parts. At Stage 5's entry the three lists the load
  runs write 28,416 words; 20,171 are still there, and each of the other
  8,245 has the model's value in the emulator's own record of that word's
  writes (written, then written over by the stage) or has been written too
  often since to tell; none was never written. And with every list of the
  overlay's two tables decoded (111 shared by all stages, 5 to 42 the
  stage's own), 98.3% to 98.9% of the non-zero pattern words in the
  emulator's VRAM at the entry of each of the 11 stages are what some list
  writes at that address. What is left is in two places in every stage
  ($6500-$67FF and $6C00-$6DFF): pattern memory the game draws into itself.
  Its position and the survey's note of letters drawn near $6E00 suggest the
  HUD's digits and gauges; that is not yet shown.

- **The background's tile blocks** (`tools/snes/assets/blocks.py`). A block
  is 4 by 4 tiles, 512 blocks a stage. Proof: of the 8,448 block places of
  the tilemap in the 33 dumps, 8,442 hold exactly one of the stage's blocks
  as read from the disc. The other 6 (one place in stage $06's three dumps,
  three in one dump of stage $0C) are not yet explained; the game does
  rewrite single tilemap words for terrain, which would do it.

- **The level maps** (`tools/snes/assets/maps.py`). A section is 16 by 16
  screens; a screen's byte picks 8 by 8 blocks from two tables of the
  stage's overlay, whose addresses are read from the routine that uses
  them. A stage has 3 to 51 screens. Proof: of the 8,448 block places in
  the 33 dumps, 8,439 hold the block that one of the section's screens has
  at that place (the others are the places the block test also left).
- **Which graphics are background and which are sprites**
  (`tools/snes/assets/kinds.py`). With the tiles taken from the blocks the
  stage's screens really use, the 3,341 list entries of the 13 stages are:
  3,150 sprite data, 118 background data, 21 tilemap or sprite table, 51
  both, 1 neither. Six stages have no pattern word named as both; the
  others have 272 to 3,088. Marking every tile any of the 512 block slots
  names (the first attempt) put 2,000 to 3,000 words in both in every
  stage: most slots are unused and name tiles anywhere.

- **Each section's level map** (`tools/snes/assets/sections.py`). A stage has
  1 to 6 maps, each a list of runs expanded into the 16 by 16 screens.
  Proof: in all 33 stage dumps and the 24 attract-demo dumps taken inside a
  stage (the second-route stages $82 to $8E), the map made from the disc is
  the original's byte for byte, except one dump of stage $84 where 4 bytes
  differ; the game changing its map as play goes would do that, and it is
  not yet shown. Every dump is of a stage's first map. The others are
  checked only by agreement: in 11 of 13 stages the screens the maps name
  are the screens the block tables hold, to within the few the tables hold
  and no map names.
- **The same proofs on the second-route stages.** On those 24 attract-demo
  dumps the replayed memory differs from the emulator's only in buffers the
  game writes, and the sprite table made from the disc is the original's in
  every one.

- **Every later map, in the emulator.** `tools/snes/scripts/pce/section_SS_M`
  enters stage SS with its level map forced to M (zField82 poked while the
  stage loads). Of the 34 later maps of the 13 stages, 32 are the original's
  byte for byte, and their tilemaps hold the blocks the maps' screens have
  (250 to 256 of 256 places). The two that are not are stage 0's second and
  third: forced without their own load, the game builds no map at all.
- **What a section's start draws** (`sections.py`, `video.py section`). The
  start runs one VRAM list, from a table in the stage's overlay by the same
  number as the map. Proof, over 42 section starts of 12 stages: the loads
  alone give 67.3% of the pattern words the emulator holds soon after the
  start; the loads and that one list give 95.0%. The rest is what happens
  after the start: the HUD's own drawing, animation, and what objects load.
  Three starts stand out lower (one each in stages $08, $0A and $0E) and
  are not yet looked at.

- **The palettes a section's start loads** (`tools/snes/assets/palettes.py`).
  The script a section starts is a list of palette loads, 3 to 5 of them,
  which between them set most or all of the 512 colours at once (timer 0,
  played once). Proof, over the same 42 section starts: 17,941 of the 18,192
  colours the lists set (98.6%) are the emulator's. The differences are
  nearly all in sprite palettes 0, 2 and 3, in about 30 of the 42 starts:
  the player's palette and the two the HUD most often holds, which something
  else sets after the list. Five starts differ in background palettes 4 or
  5, and two starts in a few others; none of that is looked at yet.

- **Background or sprite, section by section** (`kinds.py sections`). A word
  the section's own map names is background there, whatever else names it:
  the map does draw it, so a frame that also names it belongs to an object
  the section does not have. Of what a section's loads and start list leave
  in pattern memory, the map claims 500 to 10,500 words, frames name about
  18,000 to 24,500 of the rest, and nothing names 400 to 8,800. Words named
  both ways are none in 28 of the 45 sections and up to 3,088 in the others.
  Proof of the rule: in the 95 dumps, of 2,730 sprite cells the game drew,
  2,720 are outside the section's background words, and of 14,904 tilemap
  tiles 14,894 are inside. The 10 cells are in three sections entered by
  force (stage $04's fourth map, stage $0C's second and third), where the
  objects of the first entry meet another map's graphics; whether the real
  entries do the same is not shown.

- **The first conversion: a section's background on the SNES**
  (`tools/snes/assets/background.py`, `pack.py`; the test cartridge
  `snes/test/bgshow.s`; `tools/snes/bgcheck.py`). From the disc alone the
  converter makes SNES tiles (re-indexed tile by tile into at most 8
  palettes of 15), a 64 by 64 tilemap, the palette and the scroll; the test
  cartridge shows them on background 1. Proof, on the four section starts
  the dumps have with one scroll and no raster effect (stages $06, $07,
  $08 and $0C, first section): the scroll is the original's, and the SNES
  picture differs from the original's screenshot in 0 of the 48,728 to
  50,672 pixels outside the sprites' boxes, both converted from the disc
  alone and with the patterns and colours taken from the emulator. A
  picture of another stage differs in 38,879. They use 58 to 196 tiles and
  1 to 4 palettes. Not covered: sections with a raster effect (most), a
  camera that has moved, and the HUD.

- **A whole still frame on the SNES: background and sprites**
  (`tools/snes/assets/still.py`, `tools/snes/stillcheck.py`, the test
  cartridge extended). Each sprite of the table on screen is cut into
  16 x 16 OBJ, its pixels unchanged, with the palettes in use shared among
  the SNES's 8 by section 10's rule. Proof, on the same four section
  starts: with the emulator's patterns and colours the SNES picture is the
  original's in all 57,344 pixels, HUD and all (14 to 18 sprites, 20 to 31
  OBJ, 18 to 30 cells, 3 to 5 palettes); another stage's screenshot differs
  in 36,993. From the disc alone 965 to 1,183 pixels differ, every one the
  HUD's or the player's and none the background's or an enemy's: the HUD
  shows the frame it is loaded with before the game draws the score and
  gauges into it, and the player shows a placeholder until the game writes
  his animation's cells.
- **How the original puts sprites on the screen,** found by rendering each
  of the four frames from its dump under every alternative: a sprite row's
  top bit is its leftmost pixel; the lower table entry is in front; that is
  settled between sprites before the winner's own bit decides against the
  background; attribute bit 7 set is in front of the background. With these
  the render is the emulator's screenshot in all 57,344 pixels of each.

- **The player's graphics** (`tools/snes/assets/player.py`). The player's
  frame picks one VRAM list from a table in his own program (found from the
  routine that reads it: $BE8E for Richter, $C1A8 for Maria), started on
  list channel 7 and run at the start of the next frame; every such list
  writes the same cells, VRAM $6080 to $61FF. Richter has 94 of them, Maria
  66 to 69. Proof, over 53 dumps: in 40 the frame's list is what VRAM
  holds; in 12 that list is waiting on the channel and VRAM holds another
  of the player's lists; one (stage $07's second dump, frame $52, channel
  idle) holds none of them and is not explained. In the still frames, with
  the player's list run when the channel is idle (stages $0C and $06), the
  disc-only picture's differences fall from 1,172 and 1,183 pixels to 513
  and 513, all of them the HUD's.

- **The HUD's own drawing** (`tools/snes/assets/hud.py`). Modelled from the
  game's C routine by routine, every table and constant read from the loaded
  overlay: the frame (the lists the HUD's sequence starts each cycle), the
  score or the stock and the score to add (the same places, switched by the
  sequence), the hearts, the health bar, and the colour the wave's script
  sets. A digit is five row bytes packed into one plane of five words, read
  back, masked and written. The model is of a settled HUD and stops when
  the sequence or a blend is running. Proof: the disc-only still frames of
  stages $0C and $06 are now the original's in all 57,344 pixels (they were
  513 off), and those of $07 and $08 differ only in the player's pixels
  (675 and 620; his list was waiting in those dumps). Over all 33 stage
  dumps, taken before and after random play: in the 29 the model applies
  to, no word of the HUD's cells differs; one colour (sprite palette 2,
  index 7) differs in 3 of them; the other 4 it declines, the sequence
  running or not yet run.
- **A disc-only still frame with nothing left over.** Background, sprites,
  player and HUD from the disc and the game's state: 0 of 57,344 pixels
  differ from the original on the two test frames whose dumps name the
  player's cells.

### 9.2a Found, not yet built

- **The same video memory is background in one section and sprites in
  another** in seven stages: that is what the 51 entries and the words
  named as both show, unless some screens or frames in the tables are never
  used. Which it is needs the sections: which lists, screens and frames
  each one uses. The stage's own data and code say so, and they are not
  read yet.
- **Stage 0's memory is not one image.** Its second and third maps name
  screens 9 to 18, past the block tables loaded with the stage, and the
  game builds no map for them when they are forced: those sections bring
  their own data (the game does load scenes in the middle of a stage).
  Which scene each loads is in the stage's code and is not read yet. Stage
  $0C's screen 6 looked the same by the tables' addresses and is not: its
  maps and tilemaps prove out as loaded.
- **What the HUD model takes as given:** that a whole cycle of the HUD's
  sequence has run since the stage started, and that the sequence's and the
  wave's colour scripts ran after the section's palette list. RAM settles
  neither. The one colour that differs in 3 dumps (palette 2, index 7) is
  the wave's; when it is set and when the section's list puts it back is
  not worked out.
- **The HUD's score, stock and score-to-add share their places,** and only
  the nibbles of the score that change are drawn: the native HUD on BG2
  has to keep both behaviours to look the same while numbers roll.
- **What sets the player's and the HUD's palettes** after a section's list
  has run, and what the other script kinds do (fades, flashes, single
  colours, saves): read in the survey, not yet modelled.
- **A section's objects** come from a stream the camera walks (its place
  by the entry record), and each kind's own code picks its frames and the
  lists it loads. Reading that is reading every object kind's code. The
  classification above does not need it; the limit check does, to know
  which frames and which further graphics can be on screen together.
- **No marker in the lists** tells sprite data from background data: not
  the flags byte, the bank, nor the address (the lists at $6000 up are
  sprites and those at $1000 are background, but $2000 to $5FFF are both).

### 9.2 What the proofs found about the harness

- **The picture shows the sprite table the VDC holds,** one copy older
  than the one the game has just written to VRAM. A still frame is proved
  against the VDC's table; the table made from the frame tables
  (`sprites.py`) is the next frame's, and is proved against VRAM.

- **bsnes hands its frame out with red in the high bits,** the reverse of
  the CGRAM word: its light table swaps the two ends. `snesbox` read it as
  CGRAM order until the first real picture showed red and blue exchanged;
  the boot check's colour was pure green and could not tell. The boot
  colour now has three different channels, and section 7's note on this
  is corrected here.

- **A dump at the emulator's frame end is part way into the game's next
  frame.** The core's frame ends some 15 lines after the vblank interrupt
  that starts the game's work, so memory read there has begun to change
  (one dump of 33 had objects already moved). `dump` and the owners record
  now take the machine at the game's own frame end: the write that asks the
  VDC to copy the sprite table, the last thing its interrupt does. The
  state comparison (step 6) samples the original there.
- **Scene 5 is loaded before every stage** (the mode's own load, not
  StageLoad's); without it two banks of the replay differ.
- **Frame 0 of a sprite set is "no frame"** and its pointer is not a
  pointer.

### 9.3 Next in step 3

1. The sections of each stage: the map, the lists, the frames and the
   palettes each one uses, from the stage's own data; proved against the
   emulator's map, palette and video memory.
2. The writer of the last 1 to 2% of pattern words.
3. With pixels: the converter's OBJ split on every frame (item 5), the
   re-indexing, and the limit check for every stage section (item 2).
4. The 1.2 MB no load table names, attributed.

## 10. Sprites on the SNES: measured and ruled (2026-12-01)

Measured on the 132,503 gameplay frames of the stage and stage-demo runs
(cutscenes apart), and on the 16,163 frames examined for palettes:

| | measured | SNES |
|---|---|---|
| OBJ in a frame, every sprite cut into 16 x 16 | over 128 in 1 frame | 128 |
| OBJ in a frame, 16 x 16 and 32 x 32 mixed | over 128 in 1 frame | 128 |
| distinct sprite cells in a frame | median 30, 99th percentile 67, most 104 | 128 cells of OBJ memory |
| sprite cells a section keeps loaded | about 290 to 380 | 128 |
| bytes to upload in a frame (new cells for a 128-cell cache, and every other VRAM write) | median 90, 99th percentile 2,830, most 13,312; over 5,500 in 10 frames | about 5,500 a vblank |
| sprite palettes without the HUD, one SNES palette each | over 8 in 167 frames (3 scenes) | 8 |
| ... sharing palettes that agree at every index both use | over 8 in 12 frames (one scene of stage $0B) | 8 |
| ... re-indexed at build time | over 8 in 0 frames | 8 |

Cutscenes and the opening are another matter (more than 128 cells in 1,771
of their 25,793 frames): their pictures go on background layers, in step 9.

What follows from the numbers, proposed:

1. **Every sprite is drawn as 16 x 16 OBJ.** Mixing in 32 x 32 saves nothing
   that matters (one frame over 128 either way, before the HUD's 4 to 8
   sprites leave for BG2) and would make the graphics memory hold aligned
   blocks of four.
2. **OBJ memory is a cache of 128 cells,** filled from ROM by DMA in vblank
   as sprites need them, the least recently used cell given up first. A
   section keeps two to three times more loaded in the original than the
   SNES holds, so a fixed sheet per section cannot be; but no gameplay frame
   needs more than 104 at once, and the uploads fit the vblank in all but 10
   frames, which wait a frame.
3. **A sprite finds its graphics through a directory of the game's own
   pattern numbers.** The game's frames name pattern numbers, and its lists
   change what a number holds as play goes. The port keeps, for each number,
   which converted cell is there now (set from a table when a list runs);
   no pixel is held, only the name. The other way, binding every frame to
   its cells at build time, needs every list every object can run to be
   known per section.

The open question is colour, and it touches a ruling already made (section
8.1: sprite art re-indexed at build time):

- **Re-indexing sprite art** fits every measured frame in 8 palettes. But a
  sprite's palette is chosen as the game runs (an object's own palette byte,
  a hit's flash), so each cell needs a converted copy for every palette it
  can be drawn with, and the build has to know those pairs and prove one
  assignment per section: that is the reading of every object kind's code
  again.
- **Keeping sprite pixels as they are,** and giving the 8 SNES sprite
  palettes each frame to the palettes in use (sharing those that agree),
  needs no knowledge of which sprite uses which palette, and follows fades
  and flashes with no special case. It fails in 12 measured frames, all in
  one scene of stage $0B, where 9 are needed; that scene's graphics would
  be re-indexed by hand once it is identified. Without the sharing rule it
  fails in 167 frames of 3 scenes.

Ruled (the maintainer, 2026-12-01): **sprite pixels are kept as they are and
the 8 SNES sprite palettes are assigned at run time to the palettes in use;
re-indexing is kept for the background and the HUD,** and used on sprites
only where a scene is shown to need it. This narrows the ruling of section
8.1, which stands for the background and the HUD. Points 1 to 3 above are
what the port is built to.

## 11. The earlier attempt (`snes-port`): what it holds and what to take (2026-12-01)

Read on the maintainer's instruction to source what meets this plan's
standard and nothing for the sake of it. From its documents, its history
(304 commits, 2026-11-28 to 11-30, and uncommitted work of 12-01 in its
worktree) and its code (about 73,000 lines under `tools/snes/` there). Its
own results are quoted as its records give them; none was re-run here.

### 11.1 What it did

- **Stage 0's game logic, hand-ported:** about 1,130 routines in some 50
  files of 65816 for the SA-1 (17,000 lines), each "the original's step for
  step: the same game RAM written in the same order, the same exit
  registers", on native addressing and the game-RAM layout the maintainer
  approved (16-bit positions, nine object arrays in internal RAM, 24-bit
  pointers). Its check loads the original's RAM into the cart at a mode's
  first frame and compares game RAM by game frame through a field map:
  25,296 game frames identical, stage 0 from its first frame to game over
  with no input; the continue screen 1,351 and 851 frames. With input the
  check is of each build against the one before, back to a translated
  cart.
- **Sound:** the game's driver hand-ported to the SPC700 (2,400 lines),
  checked tick by tick against the decompilation's driver compiled on the
  host (0 of 2,880 ticks, 0 of 21,260 S-DSP values differ); the S-CPU and
  SA-1 sides; CD audio and cutscene speech to MSU-1 tracks; voices to BRR,
  streamed. It needs asar, which the Stunt Race FX project pins.
- **Measured costs on bsnes,** with a test cartridge and a tracing harness:
  the vertical blank is 50,404 clocks (37.0 lines) from the NMI's first
  instruction; DMA is 8.25 clocks a byte (165 bytes a line) and 189 to 420
  a start; a 16 x 16 OBJ cell is two 64-byte runs 256 words apart; chained
  DMA costs 698 clocks a half and 1,020 a vertical blank; HDMA costs 35 to
  150 clocks a line for 1 to 8 channels; the SA-1 runs a loop pass in 18.0
  clocks from internal RAM against 20.0 from BW-RAM or ROM.
- **Stage 0's demands, worked out:** the carriage's horses ("the gallop")
  are the same by game frame in every run until the first death and loop
  every 130 game frames; the Death fight shows up to 59 cells a frame that
  depend on input, 105 in all, and one change of Death's frame brings 23
  new cells at once.

### 11.2 Where it stopped

It never met the bar of no late frames: 71 to 104 late of about 2,850 at
its last commit, a median frame of 192 lines of 262, the sprite writer 41.6%
of the SA-1's time. The Death fight's largest sprite tables need 74 to 88
half-cells in one vertical blank against room for about 60, 44 at worst,
and about ten sprite layouts were tried against that; the last, uncommitted,
puts the horses on a background layer that had been measured not to be
pixel-exact. The generator of game code from the C was stopped by the
maintainer at 18% of routines. Only stage 0 ran; raster effects but one,
the title, the menus and every other stage were not ported.

### 11.3 What it corrects in this plan

- **Section 10's "uploads fit the vertical blank in all but 10 frames" is
  wrong as a design basis.** It counted bytes. By the measured costs a cell
  is two DMA starts, about one line chained and two unchained: room for
  some 22 to 30 cells a vertical blank, not 43. This plan's own measure has
  stage 0 needing 28 new cells at the 99th percentile and 104 at most.
- **Section 2.1's SA-1 figure prices the original's instructions,** and is
  no measure of a sprite writer. The earlier cart's writer, with its
  placement and sharing, cost more than all the game logic.

### 11.4 The maintainer's rulings it records, against this plan

Recorded there with dates (2026-11-28 to 11-30); quoted in full in the
survey kept with this analysis. Those that bear on this plan:

| ruling there | this plan |
|---|---|
| nothing imitates the PC Engine; no instruction-by-instruction translation; no run-time layer that converts PC Engine-shaped output | the same (section 1) |
| game code hand-ported from the decompilation's assembly and C; generation from the C tried and stopped | the same in effect (section 1: converted routine by routine) |
| game RAM native: 16-bit positions, hot arrays in internal RAM, 24-bit pointers; checked through a field map | not yet designed here (step 6); theirs is approved and built |
| the bar: no late frames with the display on; loads with the display off exempt | **section 10 lets an upload wait a frame in rare frames: against the bar** (a rare delay in the Death fight was later accepted there as a known issue, to be revisited) |
| the slot table: the game's pattern number to its SNES graphics address | the same idea as section 10's directory |
| sprites that depend on input loaded as their frames change; pieces shared, a count kept for each cell | close to section 10's cache; theirs frees a cell at count zero, section 10's keeps the least recently used |
| sound: the game's driver hand-ported; noise from a recorded sample | not yet designed here (step 5) |
| controls: B jumps, Y whips, Start pauses | not yet stated here |
| everything the original does is ported | the same |
| the horses of stage 0 on BG2 (uncommitted, 12-01) | **section 8.1 puts the HUD on BG2: the two would share the layer in stage 0** |

### 11.5 Proved, not believed (the maintainer, 2026-12-01)

"Those sessions failed to deliver a final full speed working game. So don't
just believe its claims. You have to prove them. And do not get stuck
chasing rabbit holes or patching. A given piece of work either works to our
standard or it doesn't. There is no maybe on this."

Sections 11.1 and 11.2 above are that branch's own account and establish
nothing. What follows was run here, once, on an untouched copy of its last
commit (c3007969), with no line of it changed.

| piece | proof | verdict |
|---|---|---|
| stage 0's hand-ported game logic | its cartridge builds from the tip | **fails:** the build stops for want of a measured sprite timeline made from traces of an earlier cart; neither the traces nor the commands that made them are in the tree |
| | its own check against the original, no input | **cannot be run:** no cartridge; and the run of the original it needs is described only in prose |
| | the same check with input | **cannot be run:** no cartridge; and its one input script is rejected by its own harness for the original |
| the sound driver | it builds from the tip | passes |
| | its own check | passes on its test cartridge: 2,048 ticks, 1,443,840 values of driver state and 57,066 S-DSP values, none differing (its documents claim other counts; its second run, on the game cartridge, cannot be made) |
| | what that check compares | the SPC700 driver's state against the decompilation's C driver compiled on the host and fed the same test schedule; the S-DSP values against the port's own conversion of that driver's state. The original game is not run in an emulator anywhere in it, and no sound is compared |

So:

- **Stage 0's hand-ported logic is out.** It cannot be built as it stands,
  so nothing it claims can be shown. Steps 6 and 7 are done here.
- **The sound driver is in.** It does what it claims, shown here: it follows
  the decompilation's driver tick for tick on a test schedule. The
  decompilation is verified to be the original's source (the maintainer,
  2026-12-01), so agreement with its C is agreement with the original. It
  comes into this tree at step 5 with its check and the tools the check
  needs. Still to be shown there, as new work and not as part of taking it:
  the driver fed by the running game, and the sound it makes beside the
  original's.
- **The measured costs, the state-check method and stage 0's demands** are
  not work to take: this plan measures and builds its own, using that
  branch's figures only as things to test.
- **Everything else** of that branch is left, as listed below.

Left without a proof being attempted, for the reasons its own records give:
the first prototype and its translator (an imitation of the PC Engine,
retired there); the generator of code from the C (stopped by the
maintainer); the sprite writer, its vertical-blank machinery and every
sprite planner (never met the bar; its last form uncommitted); the raster
code (one effect of 31), the menu (not built), the stage-end stand-in; its
graphics converters (this plan's are proved against the emulator).

## 12. Sprite graphics for no late frames (2026-12-01)

The bar, as the maintainer set it: no late frames, none. Section 10's
design (one 128-cell cache, loaded on first display) does not meet it and
is superseded here where the two differ. The design below starts from what
the SNES can do, not from how the original loads.

### 12.1 What the SNES costs, measured

Measured on this plan's own cost cart in bsnes (`python3
tools/snes/build.py --costs`, then `python3 tools/snes/costs.py`; re-run
by the main session, with the boot check, four still-frame checks and the
Stage 0 measurement's identity, all holding):

- vertical blank at 224 lines: 50,350 to 50,456 clocks;
- a DMA: 8 clocks a byte, plus the 40-clock refresh each line (8.24 a byte
  over a long transfer), plus 156 to 398 clocks to set it up;
- the sprite table (544 bytes): about 4,888 clocks; 512 bytes of colour:
  about 4,602;
- HDMA: 32.5, 51.1, 82.0 and 146.8 clocks a visible line for 1, 2, 4 and 8
  channels;
- the sprite layer's graphics address (OBSEL) changed on line L: no effect
  on L, mixed on L+1, wholly new on L+2 (bsnes; hardware not verified).

The whole vertical-blank routine, as the port will run it, measured on the
same cart:

- the fixed part (sprite table, 256 bytes of sprite colour, two 64-byte
  map strips, 12 register writes): 9,904 to 9,912 clocks;
- the loader's set-up, once a frame: 292;
- the table-driven loader (`LoadCells` in `snes/test/costs.s`), fitted over
  nine lists: 235 + 8.2458 a byte + 469 a run. A run is one DMA; the 469 is
  mostly the loop's own work, not the DMA's start.

So what fits depends on how the new cells lie. Each cell as two separate
64-byte runs: about 20 cells (24 overruns, 115% of the blank). New cells
laid in consecutive slots, two runs a row of 8: 32 cells (94.6%). An
earlier figure here of 26 fragmented cells was computed with the bare DMA
start and was wrong. The design therefore allocates the streamed table as
a ring, so a frame's new cells are consecutive.

### 12.2 What a frame asks for, measured

From the demand logs (`tools/snes/measure/demand.py`), stage play only
(mode 5, after each run's "entered" mark; 76,778 frames, every stage),
counting graphics by content and keeping the most recently shown:

| kept loaded | worst new in a frame | frames over 26 |
|---|---|---|
| 128 cells | 43 | 84 |
| 192 | 30 | 12 |
| 256 | 25 | 0 |
| 384 | 19 | 0 |

Every frame over 14 is in Stage 0. In the other stages (73,110 frames) 128
cells kept never needs more than 14 new in a frame.

A whole stage's sprite graphics do not fit video memory at once: 561 to 847
distinct cells a stage (70 to 106 KB), 57 to 92 KB as 8x8 tiles with flips
folded, against 64 KB less a background of 6.4 to 20.5 KB.

### 12.3 Stage 0: the horses

Stage 0's reloads are one object. The horses are 127 fixed cells (the
original's patterns $080-$0FF, each with one content throughout), shown
about 27 at a time and animated by number alone; with 128 cells kept they
cause about 12,000 of the 15,500 reloads. Over the recorded frames (3,481
of Stage 0 play) they show 142 different sets, 15 of them maximal, the
largest 35 cells, and those pack into three 64-cell tables with every
frame's set inside one table (a few cells stored twice). Everything else in
a frame is at most 44 cells.

So on the SNES the horses are loaded once with the screen off into three
8 KB tables and animated by choosing the frame's table (OBSEL's name
select, set in vertical blank): no loading at all. One further 64-cell
table holds the rest. Four tables are 32 KB; Stage 0's background is
6.6 KB.

With the horses resident and 64 cells kept for the rest, the worst frame is
27 new cells, once (frame 14518 of the stage_00 run); the next is 22. That
frame is 19 cells of one large enemy appearing at once, whose graphics the
original also holds fixed, and 6 of the player. Such an object's graphics
are loaded when it is created, before it is on screen, not when it first
shows.

### 12.4 The design

- Per scene, a layout made at build time: tables of 64 cells; one frame
  draws from two of them, chosen in vertical blank.
- Objects that animate by number over a fixed set (the horses; large
  enemies and bosses) are resident: loaded with the screen off, or when the
  object is created, and never reloaded.
- One table is streamed: the player (about 5 cells a change) and whatever
  is not resident, loaded in vertical blank within the budget of 12.1.
- No mid-frame change of the sprite graphics address is needed by anything
  measured so far, so the two-line delay of 12.1 is not relied on.

### 12.5 Not yet proved

- The recorded runs are not every frame the game can make. The bound for
  each scene comes from its objects' own frame tables at build time.
- Which objects of each scene are resident, and their layouts, are worked
  out only for Stage 0's horses.

### 12.6 Outside stage play

The same count (128 cells kept, frames needing over 14 new) over the title
screens, the opening film, the demos and three story scenes finds four
kinds of stretch:

- **A whole picture appearing in one frame** (title screens and the
  opening film: 57, 70, 76 and 104 cells at once, then still). The set is
  fixed and under 128 cells: it is loaded before it is shown, and costs
  nothing when it appears.
- **Stage 0** again, wherever a run plays through it (12.3).
- **Demo play** (mode 3): isolated frames of 15 to 30 new cells, the same
  kind as 12.3's large enemy; each needs its object found and made
  resident or loaded at creation. Not yet worked through.
- **A story scene built of sprites** (scene $58): 156 to 163 cells in one
  frame, more than two tables hold, for about 1,770 frames. It is a still
  picture of 32x64 pieces on a fixed grid, moved up and down as one, with a
  few small animated parts. On the SNES that is a background layer (BG2 is
  free in story scenes) moved by its scroll, the small parts staying
  sprites. Scene $0C has one frame of 57 new cells with 91 shown, not yet
  looked at.

So a scene's build-time layout sorts each object into one of four: a rigid
picture on a background layer; a fixed set kept resident in sprite tables;
a set loaded when its object is created; or streamed.

### 12.7 Every recorded frame priced (ring allocation, measured costs)

New cells take the next slots of the streamed table in order (128 slots;
64 in Stage 0, its horses resident), skipping a slot whose cell is on
screen; the frame's cost is 12.1's fixed part, set-up and loader for its
bytes and runs. Over stage play, the demos' play and 6,000 frames of
seeded random play in every section (`play_SS_M` scripts; Stage 0's
sections 1 and 2 excepted, which build no map without their own load):
304,951 frames, none over the vertical blank.

| frame | new cells | runs | of the blank |
|---|---|---|---|
| a demo (attract_82, 20950) | 30 | 10 | 93% (measured as a list on the cart) |
| Stage 0's large enemy (stage_00, 14518) | 27 | 10 | 87% (measured) |
| worst in section play (play_00_3) | 20 | 8 | about 70% |

The demo frame's 30 cells are one object whose graphics the original
itself replaces in that frame (its cells $140-$15F); the other heavy demo
frames are a stage enemy's fixed set appearing at once (15 to 24 cells).
The most cells shown in any of these frames is 104, under the 128 of two
tables.

Still not covered: the random play does not reach every boss; which object
the 30-cell one is; scene $0C's frame of 57 new cells.

### 12.8 The 93% frame, and the original's own slow frames

The 30-cell demo frame (attract_82, 20950) is in the demo of stage $02,
where a creature is drawn from cells $140-$15F that the original reloads
whole, 34 to 41 cells a game frame. Over the demos that area shows 126 to
190 different contents in a few thousand frames, in poses of 3 to 16 cells
mostly and 30 at most: it is streamed, not a fixed set, and stays streamed
here. The area is 32 cells, so with the player's 6 a frame could in
principle ask for 38, over the 32 that fit; the recordings' worst is 30.

At that point the original itself is slow: its game frames there take two
video frames each. Counted over demo, stage and section play (game frames
with the display on, modes 3 and 5): 86 such frames in attract_82, 236 in
attract_8A, 83 and 80 in play_0B_2 and play_0B_4, 27 in attract_83, and one
to six in most other runs; 15 of 57 runs have none.

So "late" needs the original as its measure: a port frame is late if it
takes more video frames than the original took for the same game frame.
The maintainer ruled (2026-12-01) that the port does not reproduce the
original's slow frames: it runs at full speed wherever it can.

Stage and section starts (the 960 frames before each run's "entered" mark,
left out of 12.7) have no frame with 10 or more new cells.

### 12.9 Story scenes

In the three recorded story scenes (mode 9) the original loads nothing
while the picture is on: each stretch between two screen-off gaps shows a
fixed set of sprite graphics, loaded in the gap before it, and the heavy
frames of 12.6 are one large sprite picture changing to another. Of 20
stretches, 17 use at most 128 different cells, so the whole set sits in
two tables and nothing is loaded while it shows. One (scene $0C, frames
32540-33335) uses 189, at most 95 in a frame, in five maximal sets that
pack into three two-table sets chosen per frame, as Stage 0's horses are;
whether six tables fit beside that scene's background is not yet checked.
The two of scene $58 over 128 are 12.6's still picture, for a background
layer.

## 13. Raster effects: the census (2026-12-01)

Read from the disassembly (`asm/rondo/system/raster.s`, `interrupt.s`,
`video.s`) and the table bytes on the disc; a reading, cross-checked only
against which effect the recorded sections' memory dumps hold (18 of the
effects appear there, each in the stage the reading names). Not yet proved
line by line against the emulator's picture.

The table has 32 entries. The effect and its first line are latched at
vertical blank; each raster interrupt does one step. Every effect is made
of three things only:

- **A scroll pair** (horizontal and vertical together) written at a line.
  Fixed lines in most effects (1 to 7 a frame, parallax bands); lines the
  game moves in $03, $12, $13, $14; strips in the water and wave effects:
  $0F 20 strips of 2 lines with a moving top edge, $18 16 strips of 2 to 3
  lines, $1C 11 strips, $1B 28 strips of 8 lines, $1A 112 strips of 2
  lines (the whole screen, from a table in RAM).
- **The sprite layer switched off or on at a line**: $0B, $13, $14, $1F,
  and parts of $08, $0D, $15.
- **Sprite palette 0's 15 colours set to one colour at a line and put back
  at line 225**, with the sprites off on alternate frames below it: $17,
  $19, $1D, and parts of $08, $0E.

The heaviest frame is $1A: 114 interrupts. Every effect but the five strip
effects makes 7 or fewer. Effect $00 is none, and many sections ask for
none: section 9.1's "sections with a raster effect (most)" overstated it.

On the SNES each is a table the SA-1 builds each frame and HDMA plays: the
scroll pair is one channel (both of background 1's scroll registers in one
transfer), the sprite layer one more (the main-screen register), at 32.5
to 51 clocks a line (12.1) whatever the effect's density. The colour
change is the one not settled: HDMA writes one colour a channel a line, so
15 colours at one line take several channels over two or three lines, and
the original's own interrupt takes time to write them too; what it shows
on those lines has to be measured in the emulator before the SNES form is
chosen.

Left open by the reading: who asks for effect $04; the first line of $13,
$14, $1A, $1B, $1E, $1F where the request does not set it; on which line a
write shows.

## 14. Stage 0 is one section; where a stage loads in mid-play (2026-12-01)

Section 9.2a said Stage 0's second and third maps bring their own data by
a load in the middle of the stage. That was wrong. Read from the code and
checked against the disc's bytes:

- Stage 0's section order is `00 01 02 00`, but its entry table holds one
  record and its object records for maps 1 and 2 are all $FF (bank $6B at
  $9B90, $9BC2, $9BD2 after the stage's load; read here). Nothing on the
  disc stands behind maps 1 and 2.
- Only the kernel loads scenes, and the one routine that moves a stage to
  its next section is reached in Stage 0 only by a gate object the stage
  does not have. Stage 0 ends from its controller object (kind $20, ten
  states), which sets the stage's exit; the next load is stage 2's, with
  the display off. (A reading of the code, not run.)

So the asset build treats Stage 0 as one section: map 0, entry 0, one
object stream. `kinds.OWN_LOAD`'s two entries are dead data, not sections
awaiting a load, and the two play recordings of them recorded nothing for
that reason.

Loads outside stage entry, from the same reading:

- **Stage $0C loads scene $5E in mid-play** (an object sets the event; the
  mode loads ADPCM and the scene and stays in play). Whether the screen is
  on while it does is not settled. The replay is the stage's load followed
  by scene $5E.
- **Story screens** leave play with the display off and come back through
  the stage's whole load (stages 4, 7, 9, $0E), keeping the section.
- Stage $10's clear and the bonus stage's end load their own scenes.

Stage 0's own ways, for the build and the logic: its controller writes one
background band's scroll itself (the carriage), scripts the player's pose
and position, holds back two spawn rows until its fourth state, and its
objects load graphics during play (lists $81, $83-$86). Its raster effect
is $0C, five bands.

## 15. Two open items of 13 and 14, settled as far as reading goes (2026-12-01)

**The colour change (effects $08, $0E, $17, $19, $1D).** The step
(`raster.s`, RasterEffect8's second part) first reads sprite palette 0's
15 colours, 26 CPU cycles each (390), then writes $0007 to all 15, 16
cycles each (240), then writes the control register. A PC Engine line is
455 CPU cycles: the 15 colours change one after another across about half
a scanline, most of a line after the interrupt, so the original's change
is torn within a line and no per-line mechanism reproduces it pixel for
pixel. The SNES cannot write colours safely while a line is drawn (the PPU
holds the colour address), so the port changes them in horizontal blank by
HDMA: one channel sets the colour address, each further channel writes one
colour, 7 colours a line with all eight channels and 5 beside a scroll and
a sprite-layer channel: the 15 over three blanks. Which SNES sprite
palette is written is the one the run-time assignment gave the original's
palette 0. The lines the three blanks sit on are chosen when the picture
is proved in step 4, against the emulator's rows; the screenshots held
here have no sprite of palette 0 across the line to measure from.

**Stage $0C's load in mid-play (scene $5E).** Neither the mode's code
(`game_mode.s`, ModeStage) nor the scene loader turns the display off; the
loader waits on the drive with the picture standing. Replayed from the
disc, the scene runs 5 lists and writes 20,224 words of video memory: 316
cells, all in the sprite area. At section 12's 32 cells a vertical blank
that is 10 frames on the SNES with the screen on, against the original's
disc read of some 70 sectors; loaded into tables not then shown and
switched in, nothing shows part-loaded. That the original's picture
stands for longer than 10 frames is from the read's size, not measured: no
recording reaches the event.

## 16. Sprites on one line: the original overflows its own limit (2026-12-01)

Section 2.2 put the SNES ahead here (272 sprite pixels a line against the
PC Engine's 256) and left it. Counted over 295,457 frames of stage, demo
and section play, from the sprite tables the game wrote:

- In 3,995 frames (1.4%) some line has more than the PC Engine's 16
  columns of 16 pixels, up to 32 columns; 37,993 lines in all. On those
  lines the original itself drops sprites: the ones latest in its table,
  which are the rearmost.
- Counting only cells that are not blank and are on screen, 2,291 frames
  have a line with more than the 17 cells (34 tiles) the SNES draws.

The two machines drop opposite ends. The PC Engine keeps the first 16
columns in table order, the front ones. The SNES, past 34 tiles, loses the
sprites lowest in its table, which are in front. Left to the hardware the
port would lose the player first. So the port's sprite builder must count
cells per line and leave out the rearmost itself; it can only leave out a
whole cell, not a cell on some of its lines.

The maintainer ruled (2026-12-01): the port shows everything the SNES can
draw, 17 cells a line, and its sprite builder leaves out the rearmost past
that. Whether the game anywhere relies on overflow to hide a sprite is not
checked.

## 17. Whole sections' backgrounds against the limits (2026-12-01)

Section 9.1's converter takes the view a section starts with. Counted
here over every screen of each section's level map, from the disc:

- **Tiles.** At most 655 distinct in a section (stage $10), 584 next: one
  24 KB tile area holds any section.
- **Palettes.** Sections use up to 15 of the original's 16 background
  palettes over their whole length (stages $02, $06, $0A, $0C, $0E), though
  no recorded frame shows more than 8. Packed tile by tile by colour (as
  9.1 does), most sections need 1 to 7 SNES palettes, but five need more
  than the 7 left beside the HUD: stage $02 section 1 (11), stage $06
  sections 0, 1 and 2 (12, 11, 8), stage $0A section 1 (11). Stage $0C's
  sections 1 and 2 failed in this count (an index past a table; cause not
  looked for). Counts for a section whose start script does not set every
  colour the model needs are too low (unset colours read as one), so the
  low figures of some later sections are not to be relied on.

So one palette set a section does not hold for those five. Their palettes
are assigned by region of the section instead, changed as the camera
moves, which the map words written at the scroll's edge can carry; which
screens the camera can show together is not yet read. Packing by colour
value also breaks where a script changes one palette entry later (two
entries that agreed no longer do): the packing has to be by palette entry
wherever a section's scripts change colours.

The video memory map this gives, in words, for a stage section: background
1's tiles $0000-$2FFF (768 tiles), its 64 by 64 map $3000-$3FFF, the HUD's
tiles $4000-$4FFF and map $5000-$53FF, two sprite tables $6000-$7FFF.
Stage 0 (210 tiles): tiles $0000-$0FFF, map $1000-$1FFF, HUD $2000-$33FF,
four sprite tables $4000-$7FFF (12.3).

## 18. Rooms: what the camera can show (2026-12-01)

A reading of the camera code and the disc's entry records (`stage_entry.s`,
`object/camera.s`, `stage_camera.s`, `stage_triggers.s`, `stage_flow_c.s`),
checked here only where said.

- **The unit is the room, not the section.** A section step (zField82)
  picks the level map; an entry record (zField83, 14 bytes) is a room: the
  camera's start, its mode, and its limits in whole screens (X min and max,
  Y min and max). A step has several rooms. The level map bounds nothing:
  it only says which screen's blocks to draw at a place, and 0 is a blank
  screen.
- **Changes of room.** A door stores the new entry and reloads the room
  with the display off (a count of 4 frames in the code, not measured). A
  gate scrolls one screen past the limit with the display on and then
  moves to the next step or the next entry. Walk-outs and story screens go
  through the display off.
- **Dead data.** Stage $0C's steps 1 and 2 are never reached and its
  screen 6 is in no map ever expanded: section 17's failure there was that
  screen (its words name tiles past video memory; forced in the emulator
  that half of the picture is black, seen here). With stage 0's steps 1 and
  2 (section 14) and the fourth map of stages $00, $02 and $0C, which
  repeats the first.
- **The five sections of section 17, by room.** Packed with the section's
  starting colours, every room needs 2 to 7 palettes but two: stage $06
  section 1 is one scroll of twelve screens with no display-off (8 over
  the whole of it, 5 to 6 over any four screens in order), and stage $06
  section 0's second room (screens 6 to $0B, with a band of 13 and 14)
  counts 12, 8 to 10 over any two neighbouring screens. That room is
  entered by a door and no recording is in it, so its colours here are the
  section's start's and may not be its own: not settled.

Not settled by the reading: which map cells each camera mode's bands show;
entries no door or gate names (restart points, story returns); limit
changes made by bosses. Room-by-room recordings are being made to measure
these instead of reading further.

### 18.1 The rooms recorded

107 recordings, one a room (`room_SS_M_EE` scripts): the stage entered at
its step as before, then the game's own door change made by poke (the
entry in zField83, entrance kind 0, sub-step 2: what `StageTriggerObject`
writes), a dump once the room is up, and 3,000 frames of seeded random
play. In 100 the dump shows the stage, step and entry asked for. Six
entries are rooms the player falls straight out of through a trigger into
another entry (05/1/03, 05/2/05, 06/0/01, 07/1/05, 0E/2/0E, 10/0/01), and
in one (08/3/0B) the step changes from 3 to 2 a few frames in, by code not
identified. Stage 0 is not among them (one room, recorded already).

Over these recordings:

- **Sprite loads** (12.7's pricing): 317,571 more frames, none over the
  vertical blank; the worst is 91% (28 new cells, a room of stage $04), and
  the most cells shown in a frame is 97. With 12.7 that is 622,522 frames.
- **Background palettes.** The original has up to 13 of its 16 background
  palettes in view at once (stage $02; 9 is common there and in stages
  $0C and $0E): section 8.1's "never more than 8 in view" came from runs
  without stage $02's play and does not hold. Packed tile by tile, the
  tilemap in view at each of the 293 room dumps needs at most 6 SNES
  palettes (0 to 4 in 281 of them). That is the view by the main scroll
  alone, at the dumps only, not every frame, and without the bands a
  raster effect shows.
- Stage $06 section 0's second room (06/0/01) is one the player falls out
  of: the recording spends a few frames there (9 of the original's
  palettes in view) and its dump is in the next room. Its packed count is
  still not measured.

### 18.2 The room converter, proved

`tools/snes/assets/room.py` converts a room (stage, step, entry): the
screens of the step's map inside the entry record's limits, their tiles,
palettes packed by palette entry (a tile's set is the (palette, index)
pairs of its pixels, not their colours, so a later colour write can be
carried; the entry map is written out), and a map of 32 by 32 words a
screen. `tools/snes/roomcheck.py` shows it on bsnes at a dump's camera and
compares with the original's picture as `bgcheck.py` does.

Proof, run over every room dump with no raster effect and the background
on (144; 70 more have a raster effect and are not proved by this tool):

- 114 differ in 0 pixels with the patterns and colours taken from the
  dump (6,778,011 pixels compared); 84 of those also from the disc alone.
  The four section starts of 9.1 give the same counts as before. Re-run
  here on five dumps.
- In 24 the differing pixels are all in places where the tilemap holds a
  word that is in none of the stage's blocks: the game wrote it there
  itself (objects drawn into the background). The converter is not at
  fault; the port's logic has to make those writes to the SNES map.
- The other six are not conversions that failed: a shot taken with the
  display off in mid change; a room not drawn where the camera stands
  (stage $0C entry 1, camera mode $0D, cause not found); a view needing 9
  palettes, more than the test cartridge shows; a view outside the
  record's limits after play changed them; a second-route stage the loader
  model does not load; a dump outside stage play.

Palettes by entry, over 124 rooms: never fewer than by colour. Over 7:
stage $02 step 1 entries 1, 3, 4 and 6 (8, 9, 8, 9; all 7 by colour),
stage $02 step 0 entry 0 (9; 4 by colour) and stage $06 step 1 entry 3
(10; 9 by colour), the last two with views the record alone does not
give. So packing by entry everywhere costs palettes those rooms do not
have: by entry only for the entries a room's scripts change, by colour
for the rest, is the next refinement, and needs the palette scripts read.

Corrections to section 18: entry 1 of stage $06 step 0 has X 3 to 8 and Y
limits 3 to 3 with a start on row 1 and camera mode $08, so its view is
not the record's rectangle and the "second room" counted there is not
settled either way. Stage $0A step 1 entries 1 and 4 have no screen in
their rectangle (mode $16).

## 19. Stage 0's background in motion: effect $0C as HDMA, proved (2026-12-01)

Stage 0 is one screen with the camera fixed; its motion is raster effect
$0C alone. `tools/snes/assets/bands.py` makes, from a dump's RAM and the
disc's tables, the scroll on each of the 224 lines and one HDMA channel's
table (BG1's two scroll registers, mode 3); `tools/snes/bandcheck.py`
shows it on bsnes over the dump's whole background table and compares
with the original's picture. `bands on` in the measuring harness logs
every scroll write with its line (no further core patch).

- **Proof.** 26 dumps over two passes of the stage (`bands_00`): the
  model's 224 lines equal the logged writes in all 26, and the picture
  differs in 0 pixels in all 26 (956,288 compared; 22 distinct pictures).
  Against the next frame's picture the same cartridge differs in 10,363
  pixels, so the comparison can fail. Five re-run here, with 04/3/05's
  room proof and the boot check: all hold.
- **The effect is six bands, not five** (section 14 corrected): band 0 on
  line 0 only (zRasterArg is 0), then lines 1, 64, 80, 128 and 184. The
  HDMA table is 6 entries, 31 bytes.
- **On which line a write shows** (section 13's open item, for $0C): an
  interrupt at line count n shows from line n + 1, which draws row
  BYR + 1, so VOFS = BYR - (n + 1); a write in the blank gives
  VOFS = BYR - 1. From the core's source (vdc.cpp 341-397, 655-678,
  1267-1269). That the handler's writes always land before line n + 1's
  latch is measured (125,320 scroll bytes in 6,266 frames), not proved.
- **The view goes beyond the record.** The bands' X runs over 512 pixels:
  level cell (1,0), screen 2, is shown though the record's limits are X 0
  to 0. Both quadrants equal the disc's screens word for word. Camera mode
  $0F belongs with the modes whose view the record does not give.
- **Stage 0 is 3,885 frames long** whatever the pad does.
- **Section 9.2 corrected for Stage 0:** the game's frame work ends well
  into the next picture's display (line counts 73 to 197), not some 15
  lines past the blank.

On bsnes only; HDMA is enabled from the NMI each vertical blank. Effects
other than $0C are refused until each is read and proved the same way.
