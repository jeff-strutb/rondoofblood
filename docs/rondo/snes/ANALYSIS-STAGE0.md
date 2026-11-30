# Stage 0 on the SNES: the full analysis (demand, capacity, costs, candidates)

Jeff, 2026-11-29: "Take a step back and do that PROPER full analysis first to see exactly where we are standing and
if there's a superior way." This page follows the playbook's first section: the complete demand from the
decompilation (C first, runs only confirming), the complete capacity from the hardware's documentation, the costs
measured once on bsnes, every candidate design computed against all of it, and one recommendation. No cart changes
were made for it. The tools that compute every number are in `tools/snes/analysis/` (each has its command in its
header); their outputs are in `build/snes/analysis/`.

**Headline.** The SNES has the room for stage 0 in the right layout. The measured need on any line is 21 distinct
cells of the 128 a line can name, 21 objects of 32, and the original shows at most 32 slivers of the 34. A whole
frame needs at most 105 cells (67 above the band line, 75 below), of which the objects that follow input are at most
63 (52 above, 44 below). The design built so far puts every input-driven object in one 64-cell table every band
shares, which is the constraint that made five layouts fail. **Recommended: two bands with a common table each**
(OBSEL's base switched with its name select at the band line: T2 + T3 above, T4 + T5/T6/T7 below), the input-driven
pieces placed dynamically in each band's own common table (T2 for the top band, T4 for the lower; a piece across the
line at one index in both), the deterministic sets as built (T3 above, T5-T7 below, the gallop's loop static again: no
reload). Measured margins: top 52 of 64, lower 44 of 64; the gallop's loop 0 loads a period; uploads 0.95 cells a
frame on average, over 21 (about one vertical blank's room) in 0.24% of frames. The code's loosest bound (every kind's
worst frame at once, all in one band) is 132 input-driven cells in the $2D half, which no layout of 64 KB meets; the
runs, including the $2D phase, stay within the margins above.

## 1. Demand

### 1.1 The object kinds, from the decompilation

Stage 0's objects come from no spawn table (its StageSpawn A and B tables are empty): the object bank $70 (sector
0259; RunObjects from slot $10; DispatchByKind's table at $AB3A, kinds $01-$30) runs the level stream's set-up
records and what they spawn; Richter's slots 0-15 are the player code's. The kinds, their sprite sets, the frames their
code can set, how many at once and for how long, and each one's largest frame (`kinds.py`, from the stage's sprite
data, both facings):

| kind | slot(s) | set | frames | at once | life | phases | largest frame: cells / SNES objects / height | most on a line: objects / slivers | all its frames: cells | source |
|---|---|---|---|---|---|---|---|---|---|---|
| HUD lamp, hearts, score | 0 ($54-$57) | 5 | 5 | 4 | - | SDE | 12 / 10 / 96 | 10 / 20 | 36 | stage set-up records; set 5 frames |
| HUD frame piece | 0 ($56) | 3 | (frame 0: not drawn) | 1 | | SDE | | | | set 3 frame 0: not drawn |
| Richter | slot 0 | 0 | 121 | 1 | - | SDEC | 8 / 6 / 64 | 4 / 8 | 10 | richter_state.c: set 0, frame by state |
| whip | 1 (slot 3) | 1 | 30 | 1 | - | SDE | 3 / 4 / 32 | 4 / 8 | 13 | richter_*: whip animations by state; 142-145 charged |
| whip spark | $16 (slot 4) | 1 | 2 | 1 | 4 | SDE | 1 / 1 / 16 | 1 / 2 | 2 | set 1 125-126 |
| landing dust | 4 (slots 1-2) | 3 | 6 | 2 | 12 | SDE | 1 / 1 / 16 | 1 / 2 | 3 | animation $1B |
| Richter's death pieces | 1 (slots 1-15) | 1 | 11 | 15 | - | SDEC | 1 / 1 / 16 | 1 / 2 | 6 | his death: set 1 98-108 |
| debris | $9A (slots $30-$3F) | 3 | 1 | 6 | - | SDE | 1 / 1 / 16 | 1 / 2 | 1 | richter_fall.c/debris_burst.c: marked floor only |
| carriage pieces | $21 (x10, more from $20) | 6 | 2 | 18 | - | S | 13 / 16 / 256 | 2 / 8 | 21 | LoadRecordPlaceByKind st12.c:183 |
| horses | $22 ($51-$52) | 6 | 10 | 2 | - | SDE | 22 / 19 / 64 | 7 / 16 | 115 | LoadRecordThenStepListByKind |
| wheels | $23 ($4B-$4E) | 6 | 8 | 4 | - | SDE | 2 / 2 / 16 | 2 / 4 | 8 | LoadRecordSinkThenStepListByKind |
| carriage rail | $24 ($3B) | 6 | 1 | 1 | - | SDE | 2 / 2 / 16 | 2 / 4 | 2 | LoadRecordThenSinkByF3520 |
| driver | $25 ($53) | 6 | 7 | 1 | - | SD | 8 / 5 / 48 | 4 / 12 | 42 | StateMachineWithSoundAndList |
| rain/streaks | $26 ($4F) | 6 | 1 | 1 | - | SDE | 1 / 16 / 264 | 3 / 6 | 1 | DriftRecordThenMoveWithJitter |
| Death | $27 ($19) | 4 | 38 | 1 | - | D | 23 / 17 / 100 | 8 / 18 | 153 | BossFrameRoutines st27.c |
| scythe | $28 ($18) | 8 | 39 | 1 | - | D | 6 / 10 / 101 | 8 / 16 | 52 | FollowObject19ThenStepListByMode st13.c |
| $29 (Death's first form) | $29 ($50) | 8 | 22 | 1 | - | D | 3 / 3 / 32 | 3 / 6 | 25 | SoundWhenHurtThenByStateBADE; then set 3 |
| $29 set 3 | $29 ($50) | 3 | 24 | 1 | - | D | 12 / 8 / 60 | 5 / 12 | 27 | its second state's set |
| $2A ring of seven (set 8) | $2A ($20-$26) | 8 | 7 | 7 | - | D | 1 / 1 / 16 | 1 / 2 | 4 | SpawnRingOfSeven; st13.c 025C:461 |
| $2A (set 3) | $2A ($20-$26) | 3 | 22 | 7 | - | D | 4 / 4 / 48 | 4 / 8 | 4 | FallAlongListUntilGround/FallThenTurnAtTimerEnd |
| $2D | $2D ($50) | 8 | 40 | 1 | - | D | 28 / 7 / 96 | 3 / 12 | 57 | ScriptByWaveThenByStateBECE, states 0-3 |
| $2E | $2E ($30) | 8 | 1 | 1 | - | D | 6 / 5 / 48 | 4 / 8 | 6 | StartAtX120OrApplyVelocity st11.c |
| $2F | $2F ($20-$3F) | 3 | 24 | 8 | 49 | D | 12 / 8 / 60 | 5 / 12 | 27 | SpawnType2FAtWaveMarks 025C:7ED; list $C076 |
| $30 | $30 ($20-$3F) | 8 | 17 | 16 | 62 | D | 5 / 4 / 32 | 2 / 6 | 21 | SpawnType30EveryFourthFrame 025C:797; list $C0FC |
| ending's Richter copy | $53 then $31 | 0 | 121 | 1 | - | E | 8 / 6 / 64 | 4 / 8 | 10 | the controller copies Richter's set 0 frame |
| continue screen | slots 0-7 | 5 | 8 | 8 | - | C | 1 / 1 / 16 | 1 / 2 | 8 | after a game over |
| continue screen | slot 8 | 3 | 1 | 1 | - | C | 1 / 1 / 16 | 1 / 2 | 1 |  |

From the code: no drops or pickups in stage 0 (every record's death number and drop are 0), so no item in hand, no
sub-weapon and no item crash (hearts stay $10, the crash costs $21; every stress run ends with item 0). $2D starts $30
every fourth frame until it is hit (SpawnType30EveryFourthFrame 025C:797, state 2), then $2F at eight marks a 64-frame
wave (SpawnType2FAtWaveMarks 025C:7ED, state 3): the two overlap only across the hit, $30's copies dying out over 62
frames while $2F's build up (together at most 48 cells, 26 frames after the hit; `tools/snes/port/sprshare.py`). The
"ending" the stress runs reached earlier is Richter's death, not the stage's end: his death pieces (set 1 98-108)
stay while the gallop runs on, and his death's rows call ClearStageBitRows (the trap $8001). The stage's own ending
($31, the controller copying Richter's set-0 frame into slot $53) was reached by no run; its demand here is the code's.

Deterministic (a pure function of the game frame; the code reads no pad, player state or random for them): the HUD
(set 5) and the carriage and gallop (set 6: kinds $21-$26), the same in every measured run by game frame (PLAN 4c;
the measured timeline `stage00-sprtime.pkl`). Input-driven: Richter (set 0) and everything in sets 1, 3, 4, 8.

### 1.2 The code's bound per phase

Every kind that can be on the picture in the phase at its worst at once (`bounds.py`; cells: the smaller of all its
frames' cells and copies x its largest frame; $30 and $2F together their 48 across the hit). Positions are not bounded
by the code (they follow input and the boss's patterns), so these are loose upper bounds, mostly far above anything
the game shows (the C's own budget is 64 PC Engine sprites a frame, and the PC Engine shows 16 cells a line):

| phase | input-driven cells | all cells | SNES objects | slivers on a line (asked) |
|---|---|---|---|---|
| S (before Death) | 21 | 141 | 431 | 358 |
| D1 (Death's fight, $29/$2A half) | 73 | 172 | 216 | 336 |
| D2 (Death's fight, $2D half) | 132 | 231 | 310 | 460 |
| R (Richter's death) | 155 | 275 | 644 | 692 |
| E (the ending) | 29 | 120 | 144 | 210 |
| C (the continue screen) | 15 | 23 | 30 | 56 |

### 1.3 Measured per phase (six runs, ~58,000 game frames)

`demand.py` over traces of the object table (no input 10,000 frames; random seeds 1-4, 10,000 frames each; the earlier
cart's seed 2, which reached $2D), every piece the C's writer draws (the 64-sprite budget, the list order) cut into
SNES objects; the worst per phase, with its run and game frame. Phases from the objects drawn: S before Death, D1 his
fight's $29/$2A half, D2 the $2D half, R Richter's death, C outside the stage's mode (only frames the writer model could
read):

| measure | S (6727 frames) | D1 (40090 frames) | D2 (3269 frames) | R (8072 frames) | C (59 frames) |
|---|---|---|---|---|---|
| cells a line | 14 (pos0 g 681) | 17 (pos0 g 2214) | 21 (sp2 g 6668) | 14 (pos0 g 5817) | 0 |
| SNES objects a line | 15 (pos0 g 791) | 18 (pos1 g 2361) | 21 (sp2 g 6692) | 15 (pos0 g 6400) | 0 |
| slivers a line | 30 (pos0 g 1) | 36 (pos1 g 2361) | 48 (sp2 g 6659) | 30 (pos0 g 6400) | 0 |
| cells a frame, top band | 31 (pos0 g 748) | 47 (pos3 g 5646) | 67 (sp2 g 6631) | 43 (pos0 g 5666) | 0 |
| cells a frame, lower band | 42 (pos0 g 701) | 58 (pos2 g 6683) | 75 (sp2 g 6669) | 46 (pos1 g 6620) | 0 |
| cells a frame | 70 (pos0 g 753) | 78 (pos3 g 5646) | 105 (sp2 g 6667) | 74 (pos1 g 6412) | 0 |
| input-driven cells a frame | 0 | 32 (pos3 g 5646) | 63 (sp2 g 6676) | 28 (pos0 g 5666) | 0 |
| OAM entries | 135 (pos0 g 1) | 81 (sp2 g 5827) | 85 (sp2 g 6667) | 77 (pos1 g 6421) | 0 |
| cells new from the frame before | 38 (pos0 g 478) | 54 (pos2 g 9151) | 32 (sp2 g 6786) | 45 (pos0 g 7196) | 0 |
| input-driven cells new | 0 | 23 (pos0 g 2111) | 28 (sp2 g 6600) | 23 (pos0 g 7196) | 0 |
| input-driven cells, top band | 0 | 32 (pos3 g 5646) | 52 (sp2 g 6631) | 28 (pos0 g 5666) | 0 |
| input-driven cells, lower band | 0 | 26 (pos3 g 2553) | 44 (sp2 g 6680) | 12 (pos0 g 5849) | 0 |
| input-driven new, both bands' copies | 0 | 32 (pos3 g 3726) | 28 (sp2 g 6600) | 27 (pos0 g 7196) | 0 |
| deterministic cells, top band | 31 (pos0 g 748) | 15 (pos0 g 1121) | 15 (sp2 g 6472) | 15 (pos0 g 5622) | 0 |
| deterministic cells, lower band | 42 (pos0 g 701) | 42 (pos0 g 1121) | 34 (sp2 g 6474) | 34 (pos0 g 5696) | 0 |

The input-driven cells new each game frame, both bands' copies (`newcells.py`): mean 0.95; 0 in 71% of frames; over 8
in 1.1%, over 16 in 0.57%, over 21 in 0.24%, over 28 in 0.04% (most 32).

Not confirmed by a run: the $2F/$30 overlap after $2D is hit (no run hit $2D; the code's 48 is used), the stage's
ending, and the continue screen (59 frames only).

### 1.4 The background (`bgdemand.py`, 10,000 frames, no input)

- BG1: one 64 x 64 map (8 KB, T0) and the PC Engine's tiles $100-$1FF as the SNES's (8 KB, T1); the map names 210
  distinct tiles in palettes 0-2. The map changed in 14 frames (0.1%, at most 321 entries, the stage's set-up); the BG
  tiles never changed after the stage loaded.
- Colours: BG colours changed in 3.6% of frames (the fades and flashes, at most 127 colours); the sprite colours go
  with each sprite table (SprCg).
- Raster: effect 12 (the ground band's scroll by line) in every frame: one HDMA table of BG1 scroll (256 bytes), plus
  OBSEL's HDMA at the band line.
- In-place graphics edits (vram.s): the hearts' blend (five words, when the hearts change), the health bar (a word a
  step), the mask stretch at Death's arrival (MaskVramRowsRandom: $40 words a call), Richter's death rows
  (ClearStageBitRows: four words a call, four calls); all into sprite cells, re-uploaded to their places.

### 1.5 The continue screen (game over: mode 7, ModeDead; overlay 004D, `src/rondo/menu/continue_screen.c`)

From the C (no run reached it but for 59 frames):
- **Objects:** the eight letters of the message (sprite set 5, frames $0D-$14 = 13-20, one 16 x 16 cell each, at X $48
  on, Y $59; ContinueStartRichter / ContinueStartMaria) and the cursor (slot 8, set 3 frame 4, blinking every fourth
  frame by script, ContinueCursorBlink): 9 objects, 9 cells. Nothing of the stage is drawn (ContinueClear empties the
  enemy slots and the raster effect).
- **Generated letter graphics:** the letters' cells are the PC Engine's VRAM $6E00 on ($40 words a letter: cells
  $1B8-$1BF; LetterPlace). ContinueBegin clears them (ClearVramRows: 8 rows of $40 zero words, 1 KB). Richter's: each
  letter waits twice its number in frames, then for 16 steps writes four words a frame (WriteLetterColumn: columns $0F,
  $1F, $2F, $3F less the step, from its pattern at $B754), a pixel lower each step: at most 8 letters x 4 words a frame.
  Maria's: each step copies the letter's 128-byte pattern ($BB54) into StageMaskBuffer's two planes, stretches it from
  the middle (StretchLetterPlanes) and turns it (TurnLetterPlanes: transpose, stretch, transpose back) by eight times
  its step, and writes the whole cell (MariaLetterReveal): at most 8 cells (1 KB) a frame, and all 8 at once on RUN.
  Each letter's image is a pure function of (letter, step): no input or random reaches it, only when it is shown.
- **Background:** the menu by script (ContinueShowMenu: script $0E) and, without a third choice, one line blanked
  ($20 words of tile $0110 at $0540).
- **The stage's end:** by Jeff's ruling it restarts stage 0 (the sound session is building it), so the stage's ending
  hands over to stage 0's own start, not to another stage's demand.

### 1.6 The parts no random run reached, run by script

- **$2D hit, $2F and $30 together** (`build/snes/analysis/hit7`): seed 7 (`sprstress.py script 7 12000`) reaches $2D
  (g 6,126) and its $30 phase (g 6,274) but never hits it; the same input with $2D's hit flag set at raw frame 6,579
  (g 6,300; `poke 40:31F0 80 2`: OBJ_HIT_STATUS bit 7 of slot $50, which StepListThenSpawnUntilHurt 025C:757 tests to
  go to state 3) gives $2F from g 6,306 while $30's copies live on to g 6,362. Measured (`demand.py`):

{hit}

  The $2D half with the overlap: input-driven at most 56 cells a frame (52 above the line, 26 below), 21 a line,
  100 in all; inside the margins of 1.3.
- **The continue screen**: with no input Richter loses his first life at raw frame 6,903 and the game reaches game
  over (mode 7) at raw 33,021 (the sound session's `tools/snes/play/game_over.txt`), where the continue screen traps on
  ClearVramRows (not written). The 30,000 frames run earlier stopped just short of it (corrected). Its demand here is
  the code's (1.5).
- **The stage-clear sequence**: to be run with the sound session's input (raw frame ~3,889 with the whip, sub-mode 3
  before mode 6); pending its script.

## 2. Capacity (the SNES and the SA-1)

Sources: Martin Korth, *fullsnes* (problemkaputt.de/fullsnes.htm: "SNES PPU Sprites (OBJs)", "SNES PPU Video Memory
(VRAM)", "SNES DMA and HDMA", "SNES Timings", "SNES Cart SA-1"); the SNESdev wiki (snes.nesdev.org: "PPU registers",
"OAM", "DMA registers"); and the bsnes source on this machine (`stuntracefx/tools/toolchains/src/bsnes/bsnes/sfc`:
`ppu/object.cpp`, `ppu/io.cpp`, `cpu/dma.cpp`), which the cart is run on.

- **OAM**: 128 objects, 544 bytes (512 + a 32-byte high table: X bit 8 and the size bit). Per line the PPU takes the
  first 32 objects in range and their first 34 8 x 8 slivers; more sets the range-over / time-over flags and drops the
  rest (bsnes `object.cpp`: itemCount > 32, tileCount > 34).
- **Sizes**: OBSEL bits 5-7 pick one pair for the whole frame: 8/16, 8/32, 8/64, 16/32, 16/64, 32/64, 16x32/32x64,
  16x32/32x32. The PC Engine's six shapes (16 or 32 wide, 16, 32 or 64 tall) are built exactly from 16 x 16 and
  32 x 32 (16x32 and 32x64 as two, 16x64 as four).
- **Object tiles**: OBSEL bits 0-2 the name base (word $0000, $2000, $4000, $6000: T0, T2, T4, T6), bits 3-4 the gap:
  the second 256 tiles at base + (1 + N) x $1000 words, N 0-3, wrapping in VRAM (bsnes `object.cpp`: tiledataAddress +=
  1 + nameselect << 12). So a line names 512 tiles: 128 16 x 16 cells in two 8 KB tables; with base T2 the second is
  T3-T6, with base T4 it is T5-T7 or T0, with base T6 T7 or T0-T2. OBSEL can be written by HDMA at any line, base and
  gap together; the PPU fetches a line's object tiles on the line before (bsnes `object.cpp`), so a piece within a line
  of the switch is read with either value.
- **VRAM**: 64 KB (eight 8 KB tables T0-T7) shared by the backgrounds and the objects; written only in the vertical
  blank or forced blank, by DMA or the CPU through $2116-$2119.
- **CGRAM**: 256 colours (512 bytes); the objects use 128-255 (eight palettes of 15 colours and transparent).
- **BG modes**: mode 1 (BG1 and BG2 16 colours, BG3 4) as the stage uses; mode 3 (BG1 256 colours) for scenes
  needing more BG palettes. Colour math ($2130-$2132) and windows ($2123-$212F) add, subtract, clip; not needed by
  stage 0's measured effects.
- **DMA**: eight channels, 8 master clocks a byte from the A bus (2.68 MB/s), a start's overhead in the hardware
  (bsnes `cpu/dma.cpp`: 8 clocks to begin, 8 a channel) plus the CPU's register writes. **HDMA**: per line, each active
  channel transfers its unit (1-4 bytes) in the horizontal blank, its overhead per line and channel taken from the CPU.
- **Vertical blank**: lines 225-261 on NTSC (37 lines of 1,364 master clocks), auto-joypad reading in its first
  lines.
- **SA-1**: a 10.74 MHz 65C816; I-RAM 2 KB at the SA-1's full speed and the S-CPU's 3.58 MHz; BW-RAM up to 256 KB at
  half the SA-1's speed (5.37 MHz) and the S-CPU's 2.68 MHz; SA-1 DMA between ROM, BW-RAM and I-RAM; **character
  conversion DMA**: type 1 turns a bitmap in BW-RAM into SNES tiles while the S-CPU's DMA reads it (2, 4 or 8 bpp),
  type 2 converts through registers; the arithmetic unit (multiply, divide, sum); the bit-stream reader; H/V timers.

## 3. Costs measured on bsnes (`costs.py`, test cart `costtest.s`)

Master clocks (a scanline is 1,364):

| cost | measured |
|---|---|
| a large DMA (8 KB ROM -> VRAM) | 8.25 clocks a byte: **165 bytes a line** |
| a DMA start, full set-up (mode, source, bank, size, VRAM address, start) | **420** beyond its bytes |
| a DMA start, only the size and the start written again | **189** beyond its bytes |
| a 64-byte half cell, full set-up / minimal | 932 / 701 clocks (0.68 / 0.51 line) |
| the vertical blank, from the NMI handler's first instruction (line 225 dot 54) to the flag clearing (line 0) | **50,404** (37.0 lines) |
| HDMA, per line, while the display is on | 1 channel 35, 2 channels 49, 4 channels 86, 8 channels 150 |

The cart's own vertical blank (`tools/snes/port/sprvblank.py`, the `--diag` cart, net of its marks): entry 0.5 lines;
OAM (544 bytes) 3.8; sprite colours 0.1 (1.9 when changed); BG colours 0.1 (1.9 when changed); the map step 3.8
**every frame although the map changes in 0.1% of frames** (with its marks empty MoveMap still counts the bits of its
ten mark bytes before returning; that this is all of the 3.8 lines is to be confirmed when it is changed); raster's
tables 1.0; registers 0.2; the rest for the ring. The ring moves a 64-byte half in ~0.85 line where the hardware needs
0.51-0.68: its loop's own instructions (BW-RAM reads, the line check, mode switches) cost about as much as the DMA.

### 3.1 Correction: the vertical blank's room for the ring (2026-11-29, after building B's first part)

The first version of this page put B's room at ~21 cells a vertical blank. Measured on the B cart that was wrong:
the line-limited vertical blanks moved 18-22 **halves** (9-11 cells). From the evidence:
- **The usable end.** The vertical blank runs from line 225 (the NMI handler's first instruction at dot 52) to line 0
  (262), where the PPU begins the next frame (the flag clears at line 0 dot 40; costs.py). A load may start whenever it
  ends before line 0; the cart instead stops starting them at line 257 (250 while background uploads wait).
- **The ring's start.** The diagnosis cart (B, 3,000 frames): the ring begins a median 12.3 lines after line 225, 90th
  percentile 15.9, both including the nine marks before it (0.77 line each, ~6.9 lines): **line ~230.4 median, ~234.0 at
  the 90th percentile** without them.
- **The cost of a half (64 bytes).** The cart's ring loop as built: **1.30 lines a half** (median of 1,253 vertical
  blanks moving 4 or more; 10th-90th percentile 1.18-1.39; the ring's time between its marks over the halves moved),
  not the ~0.85 the first version assumed. Reconciled with the counter: from line 230.4 to 257, 26.6 lines / 1.30 =
  20.5 halves, as moved (18-22). The tightened loop (costtest.s RingLoop: the head a byte offset, no line read per load,
  one 16-bit store starting the DMA and keeping HDMAEN, the entry read with four long loads), at the cart's FastROM
  speed on bsnes: **1,012 master clocks a half (0.74 line)**; its floor is those four long reads (8 clocks a byte). The
  0.56 line between the cart's loop and it is the line reads, the mode switches, the hold test and, possibly, the S-CPU
  waiting on BW-RAM while the SA-1 uses it; the last is measurable only in the cart.
- **The room, corrected** (to line 262, the last load ending by then, 0.74 line a half): **42 halves at the median
  start, 37 at the 90th percentile; ~34 with a background upload waiting** (6.3 lines left for its 1 KB; those wait in
  0.1% of frames). At the cart's present 1.30 line a half and line 257: ~20.

### 3.2 The late halves expected from that room

`latemodel.py` over each frame's posts into the two rings on the B cart (no input 3,000 frames; seeds 1-4, 10,000
each): each vertical blank moves the room, the dynamic ring first (due in the vertical blank after its table), the
build's ring counted due at once (a bound: its loads are posted up to 60 frames ahead). Calibrated at the cart's
present room (20): the model gives 343 dynamic late halves against 444 measured (the room in the cart varies around
20), so the model reads ~23% low.

| run | room 20 (now) | room 34 | room 37 | room 42 |
|---|---|---|---|---|
| no input, 3,000 frames: dynamic / build's (bound) | 343 / 503 | 71 / 86 | 46 / 72 | 19 / 52 |
| seed 1, 10,000 | 1,763 / 1,260 | 451 / 88 | 326 / 72 | 199 / 52 |
| seed 2 | 2,277 / 814 | 575 / 86 | 415 / 72 | 249 / 52 |
| seed 3 | 1,511 / 1,596 | 394 / 96 | 287 / 75 | 172 / 52 |
| seed 4 | 2,065 / 1,386 | 525 / 88 | 380 / 72 | 233 / 52 |

Expected with the tightened ring to line 262 (37-42 halves): **no input ~20-50 dynamic late halves in 3,000 frames; a
stress seed ~170-420 in 10,000** (with the model's 23% added: ~25-60 and ~210-510), against 444 and ~1,500-2,300 now.
These are the numbers the built ring is to be measured against.

### 3.3 The ring's load accounted to the master clock (`ringaccount.py`, `build/snes/analysis/snesbox-trace`)

A per-instruction trace of the cart (bsnes's own S-CPU clock and PC at every instruction, through the core's
instruction hook: snesbox-trace `cputrace`; an instruction's cost is the clock to the next, a DMA's falling on the
instruction after the STA $420B that starts it), 146 loads in 30 vertical blanks of the built cart (48f21354): **1,575
master clocks a load (1.154 lines)**, against 1.195 from the diagnosis marks (3.5% apart; the marks' own timing). By kind:

| part of a load | clocks |
|---|---|
| the DMA (64 bytes) with its start: 512 for the bytes, 28 the DMA's own begin and channel set-up, the STA $420B and the mode switch around it | 567 |
| the loop's other instructions: the entry's three long reads (40 each) and their stores (24-30), the size rewritten (42: the DMA counts $4305 down to 0), the head compared with the tail in I-RAM (72), the parity test (64), the head (48) and the counter (56) incremented, the index advanced (72), the per-call set-up spread over its loads (~100) | 818 |
| the line check, every second load (SprLineOk: four PPU counter reads and the compares) | 189 |
| of the above, DRAM refresh (40 clocks once a line, falling on whichever instruction is running) and other stalls | 52 |

The test cart's loop (1,012) does none of the per-load head, tail, parity, counter or line work: those ~460 clocks and
the per-call set-up are the 0.45 line between them, named. **The fully tight form, computed from this account**: the
number of loads computed once from the line and the time left (one latch, one hardware divide: ~400 clocks a vertical
blank), the head kept in X and written back once, no per-load compare, counter or line read: a load = the three reads
and stores (198) + the size (42) + the start with its mode switches (66) + the DMA (540) + the index (72) + the count
(30) = **~950 clocks**, ~985 with refresh (**0.72 line**); the held ring's hold test adds ~52 (**~1,040** at worst).

### 3.4 The ring's end line, settled (`ringend.py`, 1,500 frames traced from the stage's start)

The diagnosis cart's 99th percentile of 268 mixed two things. Per vertical blank from the trace (the NMI handler's first
instruction is line 225 dot 52): **with the display on (904 vertical blanks) the ring's last DMA ends at line 260.7 at
the latest** (99th percentile 257.2): never into the next frame (262). SprRing itself returns as late as 264.8 because,
on the line-limit path, SprLate then walks the queue (CPU only, no VRAM write). **In forced blank (10 vertical blanks,
the stage's loading) the ring runs on to line 365**, as the code allows: SprLineOk lets every load start while
INIDISP's bit 7 is set (nothing is drawn), and the queue then bounds it. The ring starts at line 230.9 (median), 232.7
(90th percentile) without the diagnosis marks.

### 3.5 The prediction for the tight form

Room: from the ring's start to line 262, at ~1,040 a load after ~400 of set-up: **40 halves at the median start, 38 at
the 90th percentile**. `latemodel.py` over the current cart's posts (both rings; the fixed places' uploads now held in
the dynamic ring), calibrated at the present loop's room (24 halves: the model 412 late in the held ring for the no-input
run, measured 426, 3% apart):

| run | room 24 (now) | room 38 | room 40 |
|---|---|---|---|
| no input, 3,000 frames: held ring / build's ring | 412 / 36 | 100 / 4 | 80 / 2 |
| seed 1, 10,000 | | 353 / 4 | 295 / 2 |
| seed 2 | | 310 / 4 | 248 / 2 |
| seed 3 | | 310 / 4 | 260 / 2 |
| seed 4 | | 319 / 4 | 266 / 2 |

**Expected with the tight form: no input ~80-100 late halves in 3,000 frames; a stress seed ~250-350 in 10,000.**

### 3.6 The tight form built and measured: 3.3's account corrected

Built as 3.3 describes. The first build missed 3.5: **492 late halves** with no input. There were two causes, both
found in a per-instruction trace (1,461 vertical blanks, 5,754 loads):
- **A defect.** The end-line choice loaded 262 before branching, and the load cleared Z, so the ring stopped at line
  250 in every vertical blank (2,853 of 2,853). Fixed: branch first, then load.
- **3.3's per-call and per-load costs were short.** Measured, display on, in master clocks:

| part | measured mean | measured most | 3.3 |
|---|---|---|---|
| latch to the first load's start (latch, H and V reads, multiply, divide, the rings' set-up) | 2,369 | 2,772 | ~400 |
| one load's start to the next, the held ring (its exit test, the hold test, the head compare) | 1,243 | 1,276 | ~1,040 |
| the same, the build's ring (the two exit tests 3.3 left out) | 1,055 | 1,136 | ~985 |
| the switch from the held ring to the build's, beyond a load | 311 | 378 | 0 |
| the DMA of one load | 571 | 652 | 540 |

The constants are now set from the most measured, so that no load can end past line 262:
- RING_COST = 1,280, a load's start to the next at most; it also covers the DMA (652).
- RING_SETUP = 3,200, the latch to the first start (2,772) plus the switch (378).

The room from the median start (230.9) is (31.1 lines x 1,364 - 3,200) / 1,280 = **30 halves**; from the 90th
percentile (232.7) it is 28. latemodel.py at rooms 28-30 predicted, before the build, 218-260 late in the held ring for
no input.

**Measured on the build** (cputrace of every run; posts traced on the same runs for the model):

| run | the last DMA ends by (line) | room fewest / most | late halves | the model at room 30 / 28 / 26 |
|---|---|---|---|---|
| no input, 3,000 | 260.1 | 26 / 30 | 222 | 217 / 257 / - |
| seed 1, 10,000 | 260.1 | 26 / 30 | 1,126 | 799 / 974 / 1,228 |
| seed 2 | 260.1 | 26 / 30 | 1,054 | 736 / 926 / 1,181 |
| seed 3 | 260.1 | 26 / 30 | 1,220 | 844 / 1,032 / 1,296 |
| seed 4 | 260.1 | 26 / 30 | 954 | 736 / 900 / 1,128 |

**No DMA crosses line 262 with the display on, in any run (0 of 42,265 vertical blanks).** SprRing returns as late as
line 275 because SprLate's queue walk (CPU only, no VRAM write) follows the last load. The no-input count is inside
its prediction. The stress seeds fall between the model's rooms 26 and 28: under random input the ring starts later
(the room's fewest is 26), and the model's single room is the bound.

### 3.7 Option (b): the cheaper set-up, accounted (not built)

The set-up's 2,369 clocks are 1.7 lines of the vertical blank's 31. Most of them are:
- the H counter's two reads and the dots arithmetic (~500);
- the multiply and divide with their waits and stores (~450);
- the two rings' 16-bit head and tail loads, shifts and stores (~600 a ring set, twice).

The cheaper form:
1. Read V only (one latch, two reads), and take the loads allowed from a 37-entry table indexed by the line (built at
   build time from the same constants), with no multiply or divide.
2. Keep the hold test only while ring 2's head entry is held: stop at the first held entry, so a vertical blank pays
   at most one failed test.
3. Run one loop over a merged index: ring 2's entries, then ring 1's, with the head compares done once.

Accounted from this trace's instruction costs:
- set-up ~900 clocks (the latch 140, V 210, the table 60, the rings' heads and tails once 450);
- a load ~1,100 in either ring (the exit test 70 and the head compare dropped from the held ring's loop);
- the switch ~150.

The room from the median start is then (42,420 - 1,050) / 1,100 = **37 halves**, and 35 at the 90th percentile.
latemodel on the same posts predicts 110 late halves for no input (room 37) and 421-490 for a stress seed at room 35. Build it only
after the rest of B and the full test set, and only if the late counts still show on the picture.

### 3.8 Jeff's play cases, checked on the B build (`build/snes/analysis/kill`)

Seed 7 no longer reaches $2D on this cart: random input diverges as the timing changes, and only $29 cycles through
9,000 frames. Seeds 5-13 were traced for slot $50's kind and state. Seed 6 reaches $2D at frame 2,895 and its $30
phase (state 2) from 3,043. The scripted kill is `sprstress.py script 6` with `poke 40:31F0 80 2` (OBJ_HIT_STATUS bit
7 of slot $50) at frame 3,100: state 3 from 3,100 to 3,277, then $2D ends.

Dumps every 20 frames from 2,900, and every 4 from 3,100 to 3,596, 135 in all. sprcheck finds 133 identical.
- **k3272: a lag vertical blank.** The SA-1 is still mid-frame, so its table equals the one shown (seq = shown), and
  sprcheck's model (the table finished last) does not hold. Every such dump in both kill runs differs, and every other
  dump is identical. The game state at 6,636, 6,640 and 6,644 matches the table shown one frame later (0 differ),
  which shows sprcheck's timing is the cause, not the picture.
- **k3060: a real fault.** 410 pixels of slots 33-34 ($30's copies, 32 x 32 pieces) are not drawn. The no-place
  counter rises from 7 at 3,040 to 66 by 3,196. T2 has 12 free places at k3060, but no free aligned 2 x 2. Richter's 10
  fixed places (24-33) take row 3 and two of row 4, which breaks four of the sixteen quads' row pairs, and the 16 x 16
  pieces hold places 2-3. 1.3's room counts cells and does not model the quads' alignment; this is its omission.

Jeff's cases:
- **The skull's colours:** fixed. $2D and $2F use PC Engine palettes 7 and 8 (greens 00F800-004800) and $30 uses 6
  and 8. Before B these fell back to SNES palette 0, which gave the tan aura. They now get SNES slots per table, and
  every skull frame is identical to the C's drawing.
- **The kill sequence:** identical except the pieces k3060's fault drops.
- **Richter drawn twice:** this was the uploads moved before their table (48f21354); heldcheck finds 0 early moves.

### 3.9 The bar of no late upload: the chained form accounted (`vbmodel.py`, `costtest.s` R+$80-$D0)

**The bar (Jeff):** 0 late uploads in every run, and no DMA past line 262 with the display on.

**The model.** `vbmodel.py` runs the rings again on the queue the cart left at each vertical blank. The tracer's
`pctrace` samples, at SprRing's first instruction, the I-RAM, the held ring and both OAM and colour buffers; at the
NMI it samples the background colours and their flags. At the built cart's constants it reproduces the cart exactly:

| run | held-ring late, model / cart | vertical blanks out of room, model / cart |
|---|---|---|
| no input | 214 / 214 | 20 / 20 |
| seed 1 | 1,118 / 1,118 | 96 / 96 |
| seed 2 | 1,046 / 1,046 | 95 / 95 |
| seed 3 | 1,212 / 1,212 | 107 / 107 |
| seed 4 | 946 / 946 | 86 / 86 |

**The demand.** With the display on, the most halves due at one vertical blank is 52 with no input and 62-66 on the
stress seeds; the forced blank's 76 (the stage's load) is free. 66 is Death's frame change ($27, frame 21): 23 new
cells, 10 of which straddle the band line and so go into both T2 and T4, making 33 cells or 66 halves.

**Measured costs (test cart, bsnes):**

| form | a half | a vertical blank |
|---|---|---|
| per-load loop (built, 3.6) | 1,243 held / 1,055 | 2,369 |
| chained, sources stepping by themselves, four a start (channels 0-7) | 628 | - |
| chained, each source and bank from a list, four a start | 770 | - |
| the routine with set-up, budget and end check, four a start | 655 | 4,874 |
| **the cart's form: three a start on channels 0-5, modes, targets and banks set once at boot; each vertical blank the latch, the budget from a table by line, six sources; an end check each start** | **698** | **1,020** |

Four a start needs channel 7, which carries the band line's HDMA, so the cart's form is three a start. The data
channels' sources step on by themselves only if each channel's halves are consecutive in memory. So the SA-1 copies
each table's halves into a staging buffer, channel by channel, and builds the VRAM-word list the same way. A source
read from a list per half costs 770 or more.

**The work before the ring**, sent as only what changed (accounted in the model per vertical blank):
- OAM's used entries: the most of this table's and the one before, then the 32-byte high table.
- The changed sprite colour slots.
- The changed background palettes.

Together these move the ring's start from 230.9-234.6 to 229.5-232.2.

**Predicted with the cart's form (698 / 1,020) and those lists:**
- no input: 0 late;
- seed 1: 12; seed 2: 3; seed 3: 12; seed 4: 12.

**The account does not reach 0.** It falls short only at Death's frame changes: 4 vertical blanks a stress seed need
62-66 halves against a room of 61, starting at lines 229.6-229.8. Every other vertical blank has room to spare (the
no-input run at least 13 halves). Under these figures no DMA can pass line 262, since each start's end is checked
against the budget.

**What closes the last 1-5 halves** (each needs a decision; none is built):
1. **Place a frame's new cells side by side** (the allocator). Each row run then goes as one start: k cells' top
   halves in one channel of 64k bytes. Death's 66 halves become ~12 runs: 34,850 clocks of bytes plus ~3,000, against
   44,200 of room from 229.6. This needs contiguous free places when the frame changes, which the pool does not
   guarantee while the old frame's cells are still shown. It belongs with 3.8's quad-alignment fix, as one allocator
   design.
2. **Load the next frame a vertical blank early.** Death's frame changes come from its animation list, whose timer
   names the next frame a frame ahead. Its new cells could go into free places then, so the 66 halves are split
   across two vertical blanks. The picture is unchanged. A state change by a hit can make a preload unused; that
   wastes places but does no harm.
3. **Choose the band line per table** where the fewest pieces straddle it. This removes the 10 doubled cells. It is
   a change to B's fixed band line (Jeff's design).

### 3.10 The allocator, accounted with alignment and row runs (`poolsim.py`, `cunits.py`)

**The tools, each checked against the cart before use:**
- **The tables as the cart drew them.** `poolsim.py` rebuilds each table's new units from the held ring's uploads
  (the cell by its source, a 32 x 32 by its aligned 2 x 2, the band by its copies), and its residents from the place
  table sampled each vertical blank. In all six runs every new unit is found in the place table after its table, and
  every table's residents are explained by the table before plus its new units.
- **The allocator.** The cart's first fit, replayed per table from the cart's own occupancy, puts 25,777 of 25,783
  units where the cart put them. The 6 others are at sample-timing edges.
- **The demand from the game's state.** `cunits.py` gives each table's units from the C writer: its pieces cut into
  SNES objects, on the picture, within OAM's 128, sets 1, 3, 4 and 8, keyed and banded as DynPut does. They equal the
  cart's drawn units in 2,675 of 2,676 tables (no input) and 9,521 of 9,523 (seed 1). The kill run's 36 differences
  are the units the cart failed to place, so this is the full demand, the cart's failures included.
- **The run cost**, measured on the test cart: a run of k halves costs 218 + 528k. That is the chained channel pair
  with its size read from the list: a lone half's 698 plus 48.

**The peak demand per band, in places.** Runs 0-4 are no input and seeds 1-4; run 5 is the skull kill (seed 6 with
the scripted hit).

| | runs 0-4 | run 5 (skull kill) |
|---|---|---|
| the old frame's units kept while the new table allocates (the cart as built) | T2 39-41, T4 26 | **T2 61 (13 quads, 9 singles)**, T4 51 |
| only this table's units | T2 23, T4 20-23 | T2 51 (11 quads, 7 singles), T4 40 |
| only this table's units, Richter's cells as units too (no fixed block) | T2 28, T4 26-29 | T2 53, T4 46 |

Keeping the old frame resident needs 61 places in T2 against the 54 left by Richter's block. **No layout fits that**,
which is the kill fault of 3.8. The old frame need not be kept. A table's uploads are held until that table is
shown, and they are made in the same vertical blank as its OAM. So a place that only the old frame uses can take the
new table's cells: the new cell reaches VRAM in the vertical blank the new table first shows, and the old table is
never shown after it.

**The design accounted:**
- the old frame's places free for the new table;
- Richter's cells dynamic units like the rest, uploaded into the bands his pieces are in;
- quads aligned from the top (QuadCand's order);
- singles from the bottom, a table's new singles beside each other in a row run;
- each row run of new places one chained start per tile row;
- the edits (T3, T5-T7) as the cart posts them.

| run | no place | places at most T2 / T4 (of 64) | vertical blanks over | the tightest: clocks under the room (start line, halves) |
|---|---|---|---|---|
| no input | 0 | 24 / 20 | 0 | 10,300 (229.6, 54) |
| seed 1 | 0 | 28 / 26 | 0 | 4,367 (229.6, 66) |
| seed 2 | 0 | 28 / 26 | 0 | 5,421 (229.8, 62) |
| seed 3 | 0 | 28 / 26 | 0 | 2,617 (229.6, 66) |
| seed 4 | 0 | 28 / 29 | 0 | 4,367 (229.6, 66) |
| skull kill | 0 | 53 / 46 | 0 | 2,300 (230.0, 64) |

**Predicted: 0 late and 0 unplaced pieces in every run.** The least margin is 2,300 clocks, 1.7 lines or three
lone halves. The places' least margin is 11 in T2 in the skull kill.

**The code's own bound is not met by any 64 KB layout.** It is 132 input-driven cells in the $2D half (1.3); the
runs, the scripted kill included, stay within the margins above.

**The cart as built** (first fit, Richter's block at 24-33, the old frame kept) fails 56 pieces in the skull kill on
the same demand.

### 3.11 The forms of the uploads, and what the design needs from outside the sprites

The design of 3.10 with Richter's re-uploads counted. His cells are given new graphics by the game's cell ops in 169
of seed 1's 9,524 tables; in the design these go to his units' places in their bands. They change no tightest
vertical blank: those are Death's frame changes.

**How each form fares:**
- **Each half its own source, no staging** (290 + 528 a half: the source and size from the list): 2-9 vertical blanks
  over in every run, ~3-56 late halves. Fails.
- **Build-time half-split ROM layout** (each 16-cell group's top halves, then its bottom halves, so consecutive cells
  at consecutive places make one source), singles placed in cell order: seeds 1, 3 and 4 have 3 vertical blanks over
  (~6-7 late), the skull kill 1. Fails.
- **SA-1-staged halves** (3.10): 0 over in every run, least margin 2,300 clocks. **Chosen.**

**The staging's cost to the SA-1** (bsnes's SA-1 DMA, ROM to BW-RAM: 2 SA-1 cycles a byte, 4 while the S-CPU uses
BW-RAM): 64 bytes and the DMA's set-up come to about 340 master clocks a half. The worst table's 66 halves are about
22,000 clocks, 16 lines (6% of a frame), on the frames of Death's frame changes. This goes into the sprite writer's
speed account (ANALYSIS-NATIVE.md 3), where the bar for game frames is counted.

**The background colours are needed too.** The design's margins count only the changed background palettes being
sent (3.9). With the 256 bytes sent whenever any colour changes, as now, the skull kill goes 162 clocks over in one
vertical blank, and seed 3's margin falls to 1,674. Sending only the changed palettes belongs to the background
colours' native port.

### 3.12 The channels the cart can chain: two halves a start

The vertical blank's other DMAs use channel 0. The raster's HDMA uses channels 5 and 6 (raster.s: $4350, $4360) and
the band line's OBSEL uses channel 7. Three halves a start needs six channels, 0-5, which the cart does not have. The
cart can chain channels 0-3, **two halves a start**, with channel 0's mode and target set again each vertical blank.

Measured on the test cart (costtest.s R+$F0-$124):

| form | a half | set-up a vertical blank |
|---|---|---|
| two a start, sizes from the list | 808 | 1,096 |
| the same with the list read through the data bank (absolute) | 839 | 1,106 |

The second is slower: its long reads and writes of the counter cost more than they save, so it is not used. With the
data bank off bank $00 the start must be `sta f:$00420B`; a plain `sta $420B` writes the list's bank instead (found
by a trace of the test).

The design of 3.10 at two a start (a run 280 + 528 a half):

| run | vertical blanks over | the least margin (clocks) |
|---|---|---|
| no input | 0 | 8,984 |
| seeds 1, 2, 4 | 0 | 3,175, 3,981, 3,175 |
| seed 3 | 0 | 929 |
| skull kill | 0 | **364** |

**0 late, but 364 clocks is not margin.** What would give it:
1. **Load Death's next frame a vertical blank early** (option 2). The kill run's and the seeds' tightest vertical
   blanks are Death's frame changes.
2. **Free channels for three a start.** The raster's two HDMA channels and the band line's one leave five; one HDMA
   channel fewer gives six. That is a change to the raster (its native port).
3. **Run the sprite lists before the background's vertical-blank work**, the map's moves going after them in what is
   left. The sprites' room then grows by the background's share in those vertical blanks; the map's moves would need
   their own budget.

### 3.13 The background colours' interface (built)

One owner holds the vertical blank's budget. The background colours reach CGRAM through this interface, and any
writer of them (today video.s NativeColour; its native port at build time) keeps to it:

| | |
|---|---|
| the colours | **CgBuf**, $40:0000-$40:00FF: the eight background palettes as CGRAM words (BGR555), palette p at 32p |
| the marks | **VCgDirty**, I-RAM $00:3226, one byte: **bit p set = palette p changed** since the last upload |
| the writer | stores a colour into CgBuf, and sets its palette's bit **only when the word differs** from what is there |
| the upload | scpu.s MoveBgPalettes, in the NMI of a finished frame (FrameReady): each run of consecutive marked palettes one DMA (CGRAM 16p, CgBuf + 32p, 32 bytes a palette), then VCgDirty 0 |

The sprite colours are not part of it: they go with their table (objsprites.s Finish, HandOver).

Checked: the cart with the interface against the one before it (the same tree, the three files swapped), no input,
3,000 frames. Background CGRAM, sprite CGRAM, VRAM and OAM are identical at every one of 30 dumps.

### 3.14 Margin: options 1 and 3 accounted (`poolsim.py` --preload, --early)

The tightest vertical blanks (3.12):
- in seeds 1-4, Death ($27, set 4) changing to frame 21: 17 new units, 66 halves;
- in the skull kill, Death's frame 13 changing together with four of $30's copies and three of $2F's.

**Option 3**, the sprite lists before the background's work, gains only what the background does in those vertical
blanks. The map is clean there, and its move costs 238-278 clocks to find nothing (seed 1, 9,900 vertical blanks:
median 238, 99th percentile 278; over 1,000 in 11).

**Option 1**, preloading the next frame. Loading it all one table early only moves the peak: the table before then
carries the same 66 halves, and the margins fall (seed 3: 462; the kill: -535). **Spread** over the three tables
before the change while the frame holds (the frame's timer names the change ahead), each table loading a third, the
peak halves. A preload is **best effort**: it takes only places left free after the table's own pieces, and else
waits for the change as today.

Least margin in clocks at two halves a start:

| | no input | seed 1 | seed 2 | seed 3 | seed 4 | skull kill | unplaced |
|---|---|---|---|---|---|---|---|
| neither (3.12) | 8,984 | 3,175 | 3,981 | 929 | 3,175 | 364 | 0 |
| 3 | 9,262 | 3,453 | 4,259 | 1,207 | 3,453 | 642 | 0 |
| 1, Death, one table early | 3,049 | 474 | 1,795 | 462 | 811 | -535 | 0 |
| 1 and 3, the same | 3,327 | 752 | 2,073 | 740 | 1,089 | -257 | 0 |
| 1, Death, spread over 3 | 16,335 | 16,335 | 16,335 | 16,335 | 16,335 | 364 | 0 |
| 1 and 3, the same | 16,613 | 16,613 | 16,613 | 16,613 | 16,613 | 642 | 0 |
| **1, Death, $2F and $30, spread over 3, best effort** | **16,335** | **16,335** | **16,335** | **16,335** | **16,335** | **3,196** | **0** |
| 1, Death, $2D, $2F and $30, the same | 16,335 | 16,335 | 16,335 | 16,335 | 16,335 | 5,739 | 0 |

**Chosen: option 1 for Death, $2F and $30, spread over the three tables before a frame change, best effort.** It is
the fewest moving parts that clears 2,000 clocks in every run; option 3 is not needed. The places used at most rise
to T2 56 and T4 52 in the skull kill (preloads only take free ones).

**What the model assumes.** It preloads the frame the object actually shows next. In the cart the next frame comes
from the object's animation list and timer, which name it exactly unless the game changes the object's state (a hit,
a new state). Then the preload is wasted, its places are freed as any unit not drawn, and the new frame loads at its
change as today.

### 3.15 Correction: 3.14's margins do not hold

**3.14 was wrong.** Its preload knew each object's next frame and its place in the next table exactly. Its runs
were the older cart's, where no stress seed reached the skull. On the allocator's own cart (step A, ccfc5337 on
snes-4c-alloc), three seeds reach the skull (1, 3 and 12, by the tracer's watch).

The accounting used here:
- **Step A's runs** were traced again; the trace reproduces byte for byte.
- **The demand** is the units each table draws (cunits.py, the tables now matched to the game's states in order
  across a restart) and the units the cart re-uploads.
- **The realistic preload** (cunits.py per_table_ahead) reads each listed object's upcoming frames from its list,
  step and timer. The lists are: Death's by state ($B612, $B6A4, $B6DA, $B79A; state 11 left out, it changes list),
  $2F's $C076, $30's $C0FC. Checked against the traces, Death's next frame is predicted in all 4,181 of seed 1's
  changes. The preload takes the units at the object's place in this table.

| form | no input | seeds 1-4 | skull kills (seeds 1, 3) |
|---|---|---|---|
| two a start, no preload | margin 4,066 | 1-2 vertical blanks over each, to -11,011 | -4,399, -5,475 |
| two a start, preload over 3 tables | -7,118 (3 over) | 6-15 over | 16 over each |
| three a start (an HDMA channel freed) | 5,258 | 1 over each, to -9,323 | -2,711, -4,035 |

**The preload makes it worse:** a place one table ahead misses the band, and the preloads add uploads. **No form
reaches 0 late on these runs.** The largest vertical blanks hold 74-88 halves (5,600 bytes, about 34 lines of DMA
alone). The largest on seed 3 is 78 halves, of which:
- 40 are pieces across the band line, each cell sent to T2 and T4;
- 16 are Richter's cells, re-uploaded as his frame changes in the same table as Death's.

**Keeping units resident until their places are wanted** (least recently drawn evicted first; not Jeff's "freed at
count 0") is worse too: the pool fills, row runs break, and every seed goes over (to -7,767).

What remains is a decision on the demand or on the room (reported; not built):
- a per-table band line where the fewest pieces cross it;
- a shorter picture, more vertical blank (about 2 halves a line);
- the atomic show's skip as the fallback: a table shown a vertical blank later, never torn.

### 3.16 Step B on four buffers, the cart's own costs, and the free band line

**Built on snes-4c-alloc:**
- four buffers (OAM at $40:E000, colours at $40:E900, hand-overs at $42:1400, lists at $42:A000), by the table's
  sequence AND 3;
- the SA-1 waits only with three tables unshown;
- the newest table that fits is shown, with the older tables' lists run first;
- the palettes' changed mask is made during the colour copy;
- the SA-1's frame interrupt is sent before the sprites' vertical-blank work;
- the valve splits a list across vertical blanks and is counted (+38); forced blank is not used.

No input, 3,000 frames: 0 unplaced, 0 not shown, valve 0. Every non-lag dump is identical.

**Frames finished, no input, frames 150-3,000** (frametime.py):

| build | frames finished | median | 90th percentile | maximum |
|---|---|---|---|---|
| step A | 2,776 | 182 | 225 | 523 |
| step B, two buffers | 2,654 | 183 | 241 | 782 |
| four buffers, the SA-1's interrupt before the sprites | 2,734 | 187 | 243 | 1,039 |

The profiles of step A and of four buffers differ little in the SA-1's work: BuildList +0.9%, the staging +0.4%; the
idle time is higher. The frames lost were the SA-1 waiting for its frame interrupt, which came at the end of a
longer vertical blank. 42 frames are still lost against step A.

**The cart's own cost of showing a table** (cputrace, 900 vertical blanks, after the lean loop): beyond the DMAs,
**4,499 clocks + 853 a DMA start**. That is about 470 a run, against 280 from the test cart and 1,096 a vertical
blank assumed in 3.10-3.15. The routine's set-up (the cost walk, the latch, the buffers) and the long reads per
start are the difference.

**The free band line with these costs** (the line anywhere in 40-200, each table where it uploads least):

| run | over | least margin | places at most T2 / T4 |
|---|---|---|---|
| no input, seeds 1, 2, 4, skull kill 1 | 0 | 2,234-6,841 | 59 / 21 |
| seed 3, skull kill 3 | 2 | -6,792 | 62 / 25 |

**It does not reach 0 late, and its T2 margin is 2 places.** No form accounted here reaches the bar with the cart's
own costs. The vertical blank's room (about 32 lines after its fixed work) is below the largest tables' 74-88
halves, and the S-CPU's own work for a table is 6,000 clocks and more.

### 3.17 All levers together, on the cart's measured costs

**1. The tight form, measured on the cart** (snes-4c-alloc). The SA-1 prepares each table's OAM transfer, palette
DMAs and costs (Prepare); the S-CPU only compares, stores and starts. A cputrace of 900 vertical blanks: the chain's
loop **~231 clocks a start of two runs beyond the DMA (about 200 a run with the channels' own)**, below the test
cart's 280. SprShow's fixed work **3,051 clocks a vertical blank** (the latch, the choice, the OAM and palette
set-ups). No input: every non-lag dump identical, 0 unplaced, 0 not shown, valve 0; frames finished 2,750 (step A
2,776).

**2. The free band line** (anywhere in 40-200, each table where it uploads least), on these costs (200 a run, 3,050 a
vertical blank), step A's runs. The skull kills are seeds 1 and 3 by the tracer's watch.

| run | the band places cap | vertical blanks over | least clock margin | places at most T2 / T4 |
|---|---|---|---|---|
| no input, seeds 2, 4 | none | 0 | 12,611 | 32 / 5 |
| seed 1, skull kill 1 | none | 0 | 6,924 | 59 / 21 |
| seed 3, skull kill 3 | none | 0 | 2,218 | **62** / 25 |
| seed 1, skull kill 1 | 56 | 1 | -11,400 (86 halves) | 56 / 36 |
| seed 3, skull kill 3 | 56 | 1 | -5,430 (78 halves) | 56 / 26 |
| seed 1, skull kill 1 | 52 | 1 | -3,256 (76 halves) | 52 / 28 |
| seed 3 | 52 | 2 | -5,812 (80 halves) | 52 / 52 |
| skull kill 3 | 52 | 1 | -1,045 (72 halves) | 52 / 32 |

**The clock margin comes from crowding one band.** The free line puts the skull fight's pieces in T2, where they
need no second copy. Holding a place margin in T2 sends pieces back across the line, and the doubled copies put the
fight over again. **With both margins, the shortfall is 1,045-11,400 clocks in 1-2 vertical blanks of the skull
fights; every other run clears.**

The free line's VRAM cost for the gallop (its line-near cells in both second tables) is not yet computed. It only
adds to T3 and T5-T7, not to the places above.

**3. Death's next frames staged in both bands** (the frames up to 4 steps ahead from his list, as both-band units,
only in vertical blanks with 2,000 clocks' slack), as modelled here: worse in every run (2-16 vertical blanks over,
to -14,834). The staged units hold places and the drawn pieces then miss them, and the model's both-band copies
double each staged cell. It is not counted as a lever until a correct model shows it helping.

### 3.18 The free band line with the gallop on two tables: the gallop's loads do not fit

The free line asks for two OBSEL switches a frame (120 for the gallop's second table, the dynamic line for the base).
OBSEL's base is an even table and its second table 1-4 above it, so with bases T2 and T4 only T5 and T6 are
reachable from both, and the gallop's lower band runs on two tables (Jeff: "Allow it").

**The two tables' plan** (gallop2.py: tables.plan with NT 2, posted as sprgen.py posts it):
- **187 cells a 130-frame loop period** (0 with three).
- Bursts of **up to 33 cells due at one game frame**.
- 3,030 of its 4,853 cells posted **0-1 frames before their due frame**: a place can take its next cell only after
  its last display, and with two tables the places turn over fast.

**In the vertical-blank model** (poolsim.py --gallop 2): the build's ring moves the loads with the time each vertical
blank's list leaves. Late halves of the build's ring, summed over the vertical blanks (as the cart's counter):

| | no input | seeds 1-4 | skull kills 1, 3 |
|---|---|---|---|
| three tables, the plain ring (1,058 a half) | 109 | 109-159 | 159, 154 |
| two tables, the plain ring | 1,037 | 1,731-2,347 | 2,910, 2,638 |
| two tables, chained (728 a half), earliest due first | 543 | 879-1,092 | 1,432, 1,267 |

The three-table row is the model's bound; the cart counted 13-22 with no input, so the model over-counts. The
two-table rows are ten times it. Their late halves come from bursts of 50 and more halves due at once, which no
vertical blank moves beside its list. **The free line is not buildable:** with three gallop tables OBSEL cannot
express it, and with two the gallop's own loads go late.

**What is left: the band line within the gallop's range** (3.15), on the tight form's costs:

| run | vertical blanks over | least margin | places at most T2 / T4 |
|---|---|---|---|
| no input | 0 | 1,552 | 24 / 25 |
| seed 1, skull kill 1 | 2, 4 | -1,800 | 56 / 41 |
| seed 2 | 2 | -2,664 | 28 / 29 |
| seed 3 | 1 | -10,885 (88 halves) | 57 / 47 |
| seed 4 | 3 | -1,695 | 28 / 26 |
| skull kill 3 | 1 | -2,887 | 57 / 44 |

### 3.19 Blank-tile skipping (Jeff: "Analyse blank-tile skipping")

**1. The blank tiles** (blank.py: each cell's four 8 x 8 tiles from its graphics in ROM through CellSrc, a tile blank
when its 32 bytes are 0). Of the 512 cells, 114 have a blank tile, 176 tiles of 2,048 (8.6%), with the skull fight's
graphics (a dump from it); 133-137 cells and 208-222 tiles at other points of the no-input run. **In the vertical
blanks that go over, the tables' drawn tiles are 6-10% blank**: 13 of 128 on seed 3's (88 halves), 7-9 of 112-124
on seed 1's. A blank 64-byte half (both tiles) is rarer still.

**2(a). Skip a tile when the cell's and the place's current tile are both blank** (the 16 x 16 / 32 x 32 pair
kept). Runs at tile granularity, 264 clocks a tile, each split adding a run (poolsim.py --blank; the band line
within the gallop's range, the tight form's costs):

| run | without | with the skip | tiles skipped |
|---|---|---|---|
| no input | 0 over, 1,552 | 0 over, 1,552 | |
| seed 1, skull kill 1 | 2 / 4 over, -1,800 | 2 / 4 over, -1,800 | 2,023 (kill 1) |
| seed 2 | 2 over, -2,664 | 2 over, -2,664 | |
| seed 3 | 1 over, -10,885 | 1 over, -9,037 | 1,904 |
| seed 4 | 3 over, -1,695 | 2 over, -1,695 | |
| skull kill 3 | 1 over, -2,887 | 1 over, -2,823 | |

Even skipping every blank tile in the worst vertical blanks would save at most 13 tiles (about 3,400 clocks), against
shortfalls to 10,885.

**2(b). Smaller objects for partly blank pieces.** 8 x 8 needs the 8/16 or 8/32 size pair. The C writer's pieces over
step A's runs:

| | OAM entries at most (of 128) | objects on a line at most (of 32) |
|---|---|---|
| now (16 / 32) | 135 | 21 |
| 8 / 16 (each 32 x 32 as four 16 x 16) | 138 | 26 |
| 8 / 32 (each 16 x 16 as its non-blank 8 x 8s) | 537 | 38 |

**Neither works.** The 8/16 pair loses the 32 x 32 pieces and exceeds OAM at the 135-object frames, and it skips no
bytes unless partly blank cells are cut into 8 x 8s, which only raises both counts. The 8/32 pair exceeds both
OAM's 128 and the line's 32.

**3. Blank-tile skipping does not reach 0 late.** The shortfall stands as in 3.18: 1-4 vertical blanks over per
stress run, -1,695 to -9,037 clocks.

## 4. Candidate designs, computed against the demand

All keep BG1 in T0 (map) and T1 (tiles): the measured background never needs more, and stage 0's map changes
almost never. Mode 1, the 16 x 16 / 32 x 32 pair. "Room" is cells a band can name and hold for the input-driven
pieces; the measured demand is 1.3's.

| design | input-driven room | deterministic | measured fit | uploads | verdict |
|---|---|---|---|---|---|
| **A0** fixed slots in T2 (the first build) | slots sized to each kind's largest frame: 143 needed in the $2D half | T3-T6 resident | short 50-69 cells (PLAN 4c) | slot DMAs | fails |
| **A1** dynamic pool in T2 + shared places, one base (built, 4c150387) | T2's 54 + 8 shared = 62, for both bands | T3 + T4-T6 rotating; 8 places reserved make the loop reload 80 cells a period (24: 404) | 63 needed: short by 1 at the worst frame | per cell through the ring; late 516 halves in 3,000 frames no input, 1,500-2,274 a 10,000-frame stress run | marginal, and the common table is the bottleneck |
| **B** two bands, a common table each (base switched at the band line) | top band T2: 54 (+ Richter's 10); lower band T4: 54 (+ Richter's 10); a piece across the line at one index in both | T3 above; T5-T7 rotating below (three tables, no reservation: the loop static, 0 loads a period, as measured before any reservation) | top 52 of 64 (margin 12), lower 44 of 64 (margin 20), Richter included | 0.95 cells a frame mean; over 21 in 0.24% of frames | **fits, with margins** |
| **C** fully dynamic, everything per band (no residency) | 128 a band: 67 above, 75 below needed | none | fits (top 61 spare, lower 53) | every new cell, the gallop's too: up to 54 a frame (45 in Richter's death), against ~21-28 a vertical blank | fits in space, not in uploads |
| **D** more bands on one base T2 | still one 64-cell common table | | as A1 | | no gain |
| **E** Death or $2D drawn on BG2 | | | measured before (PLAN 4c): not pixel-exact (two sprite palettes in a tile) and 44-74 KB of tiles | | rejected |
| **F** software composition by the SA-1 (a bitmap per object, character conversion DMA) | a bounding box of tiles per object: Death's ~13 x 13 tiles (42 cells) against his 23 | | worse in VRAM and in uploads | whole boxes each frame | no gain here |
| **G** another size pair (16x32/32x64) | fewer objects for the 16x64 trunk (the 135 OAM entries at g 1-2) | | breaks 16 x 16 pieces | | only as a per-frame switch at the stage's first two frames |

**The continue screen's letters** (1.5): three ways, all within one vertical blank (nothing else is uploaded on that
screen; 8 cells = 16 halves at 932 clocks = ~15,000 clocks, 11 lines of the 37):
- **L1, the edits as built for the stage's** (vram.s: each PC Engine word written into the cell's SNES-form copy in
  BW-RAM, the cell re-uploaded): exact by construction, the hand-ported letter code unchanged; per frame at most 8
  cells. Maria's stretch and turn run on the SA-1 as the original's (bit transposes of 16 tiles a step).
- **L2, the images built at build time**: each (letter, step) image computed once from the patterns by the C's own
  steps (Richter's 8 x 16, Maria's 8 x 32 and the whole letters: ~400 cells, ~50 KB of ROM); the hand-ported code keeps
  every counter and position and posts the image of the step it reaches, eight side by side in one cell row (one DMA of
  the top halves and one of the bottom). No SA-1 work for the transforms; StageMaskBuffer, which the original uses as
  scratch for Maria's, is then not written (to check against the RAM rule: nothing reads it after).
- **L3, the SA-1's character conversion DMA** (type 1): the letters drawn as a linear bitmap in BW-RAM (a stretch and a
  turn are then byte moves, not bit transposes) and converted to 4bpp tiles as the S-CPU's DMA reads them. Same VRAM
  traffic as L1; its timing on bsnes not measured here (a test like costtest.s with the SA-1 would be the next
  measurement).
Recommended for the letters: **L2** (exact, no run-time transform, 2 DMAs a frame), L1 as the fallback the cart can
run today.

B over A1, computed: the input-driven room per band doubles (64 each instead of 62 shared by both), the gallop's loop
needs no reservation (0 reloads instead of 80-404 a period), and T7 becomes useful (the lower band's base T4 reaches
T5-T7). Its cost: OBSEL's HDMA writes base and gap together at the band line (already one HDMA write a frame); a piece
whose lines cross the band line takes the same index in T2 and T4 and is uploaded twice (counted in the 0.95); a piece
moving across the line is placed again (counted).

The vertical blank for B: see 3.1 (corrected): the ring from line ~230 to 262 at 0.74 line a half, 37-42 halves (18-21
cells); ~20 halves with the ring as built.

### 4.1 The recommended design against the code's worst case

The code bounds the kinds and their frames, not where they are: positions follow input and the boss's patterns. The
$2D half at its tightest code bound (every input-driven kind there at its largest frame at once; $30 and $2F at their
48 together after the hit, the least the code allows since every live copy is at a different frame of its list):
Richter 10 (fixed), whip 3, spark 1, dust 3, debris 1, Death 23, scythe 6, $2D 28, $2E 6, $30 + $2F 48 = **129**
(119 beyond Richter's fixed cells). Split by the band line using where each kind is drawn in the runs ($2E only on lines
32-79, the dust only on 138-155; measured, not from the code): above the line at most 126 (116 dynamic), below 123
(113 dynamic). Against B's pools: the top band's T2 54 (with T3's spare 49 from the deterministic sets' 15 a frame in the
fight: 103) is **short by 13**; the lower band's T4 54 (the gallop's tables keep no common spare) is **short by 59**.
No layout of 64 KB meets this bound: a band names 128 cells on a line, and the bound per band with the deterministic
sets' (top 116 + 10 + 15 = 141, lower 113 + 10 + 42 = 165) is over 128 in either band. What bounds a real frame is
the game's own: the C draws at most 64 PC Engine sprites and the PC Engine shows 16 cells a line; the runs (1.3, 1.6, the $2D hit included) peak at 52 above and 44 below, inside B's 64 and 64.
A piece with no place is not drawn and counted (the cart's counter +4), so the stress test measures the margin left.

## 5. Recommendation

**B: two bands, each with its own common table, input-driven pieces dynamic per band, deterministic sets resident.**

| table | use |
|---|---|
| T0, T1 | BG1's map and tiles (unchanged) |
| T2 | the top band's common table: Richter's fixed cells (10) and the top band's dynamic pieces (54 places) |
| T3 | the top band's second table: the HUD, the streamed and edited cells, sets 5/6 above the line by part (as built) |
| T4 | the lower band's common table: Richter's fixed cells (10) again and the lower band's dynamic pieces (54) |
| T5, T6, T7 | the lower band's second table, chosen per frame: the gallop's three tables (the planner with three tables, no reservation) |

OBSEL by HDMA: $61 (base T2, second T3) from the top; at the band line $62/$6A/$72 (base T4, second T5/T6/T7) as the
frame's table. Margins (measured): top 12 cells, lower 20; uploads 0.95 cells a frame, ~21 a vertical blank available;
0.24% of frames over (one frame late for the new pieces of a large frame change, mostly Death's).

**Kept from the current implementation:** the hand-ported writer (objsprites.s), the build's records naming cells for
sets 1, 3, 4, 8 (sprgen.py), the per-piece dynamic placement with its per-table marks (DynPlace, DynFree), the uploads
held until their table is shown and moved through their own ring first (CellRing2), the re-upload of a cell the lists
or the edits change (DynReup), the gallop's planner (`plan4c/tables.py`) with three tables and RESERVE 0, the
counters, `sprcheck.py`, `sprstress.py`.
**Replaced:** the single pool across all bands (T2 + shared places) by two pools (T2, T4) with straddling pieces at one
index in both; OBSEL's lower values (base T4); the reservation (back to 0); Richter's fixed cells duplicated in T4.
**Also, from the costs:** MoveMap returning at once when its marks are empty (3.7 lines a frame back), OAM sent only
when the table changed (as now), the ring's loop tightened toward the hardware's 0.51-0.68 line a half.

**Open items for the build:** the stage-clear sequence's run (pending its script); the continue screen (the cart
never reaches game over: a playability finding); the two hardware limits (section 6).

## 6. The two hardware limits the port reproduces exactly (`limits.py`, the six runs and the forced hit)

**OAM: 135 objects in the set-up frames.** In every run game frames 1 and 4 (the frames whose flickering objects all
show: $2B18 bit 4 draws an object every other frame by its slot's parity) put 49 PC Engine sprites on the picture: the
HUD (9 SNES objects) and kind $21's nine columns, each three 16 x 64 strips and a 16 x 32 (14 16 x 16 objects a column,
126). With the 16 x 16 / 32 x 32 pair that is **135 SNES objects, 7 over 128**; the columns are 32 pixels apart, so no
two strips pair into 32-wide objects. No other frame of the runs is over 128. Native and exact: OBSEL's size pair
is chosen per frame (the table's OBSEL value, written in the vertical blank) and the frames over 128 use **16 x 32 /
32 x 32** (size 7): a 16 x 64 strip is two small objects, a 16 x 32 one, a 32 x 32 one large: **68 objects**. It needs
the strips' cells stacked in VRAM as their sprites stack (each 16 x 32 small object reads a cell and the cell below
it; kind $21 frame 9 and the HUD are deterministic, placed at build time) and blank tiles under a 16 x 16 or 32 x 16
piece shown in such a frame (the HUD's two 32 x 16 pieces: two blank cell pairs). The writer counts the frame's
objects as it goes and sets the pair; the build checks that every frame where that can happen is one it laid out
(here only g 1 and 4 of the stage's start).

**The PC Engine's line limit: 16 cells a line, in SAT order.** The original shows the first 16 cells (32 slivers) of
each line in SAT order and drops the rest of that line; the SNES would show up to 32 objects and 34 slivers, so
without help it shows what the PC Engine dropped, and where the game asks more than 34 slivers (up to 52 measured in
the $2D half) it drops others. Measured: something dropped in **129 frames of 58,217 (0.22%)**, 1,555 lines; SNES objects
shown on some of their lines but not all **at most 12 a frame** (404 in all). Native and exact: the SA-1's writer counts
PC Engine cells per line in SAT order as it writes the table (a 224-entry count, each sprite adding its width in
cells over its lines; a coarse 16-line pass first, the per-line pass only where a row can reach 16, so the 99.8% of
frames that drop nothing cost a few hundred cycles), omits the SNES objects wholly on dropped lines, and for an object
shown on some of its lines gives it a row-clipped copy of its cells (the dropped rows transparent) from the dynamic
pool, as the flatten's clip copies did before. After it no line holds more than 16 cells: at most 16 SNES objects
and 32 slivers, inside the SNES's 32 and 34. Its cost in the pool: up to 12 cells (48 if all were 32 x 32) in 0.22% of
frames.
