# Stage 0: the complete demand (one table, from the decompilation)

This page consolidates the demand parts of ANALYSIS-STAGE0.md (section 1, 3.11, 6), ANALYSIS-NATIVE.md (0-2) and
ANALYSIS-HOTLOOPS.md into one table for the architecture. Every design for stage 0 takes its demand from here and its
capacity from [SNES-FACTS.md](SNES-FACTS.md).

How to read a number:
- **C**: from the decompilation's typed C (`rondoofblood/src/rondo`) or its data: a bound the code allows.
- **measured**: from runs of the cart on bsnes. The runs are the six of ANALYSIS-STAGE0.md 1.3 (~58,000 game frames;
  no input and random seeds 1-4, 10,000 each; the earlier seed 2 that reached $2D), plus hit7, which forced $2D's
  hit; or the whip and no-input runs of ANALYSIS-NATIVE.md (3,000 frames each). The run and game frame are given where
  the source gives them.
- **today's cart**: what the current build spends. That is a cost of today's implementation (often its
  PC Engine-shaped layers), not demand. It is given only so the architecture sees what it replaces.

Stage 0's parts: S (the gallop, before Death), D1 (Death's fight, the $29/$2A half), D2 (the $2D half), R (Richter's
death), E (the stage's ending), C (the continue screen). Nothing reached E by play; C was reached for 59 frames.

## 0. Summary

| subsystem | per-frame work (typical / worst) | RAM | data | worst case and where |
|---|---|---|---|---|
| game logic (sets A-D) | mean 13.6 objects of 72 in use; ~21 lines/frame for the ten hottest routines today; translated code 16.6% of all SA-1 time | zero page and stack in I-RAM $0000-$045D; game work RAM 8 KB at $40:2000-$3FFF; 53 object arrays x 88 slots = 4,664 B | the overlays' tables (PC Engine banks $69-$71, $73-$75, $78, $79), placed whole in ROM | the stage title and start (sub-mode 5) and D2 |
| sprites | 0.95 new input-driven cells a frame on average; 105 cells a frame at most, 21 on a line | object state is game RAM; the writer's own lists | sprite sets 0, 1, 3, 4, 5, 6, 8 converted; 2 x 8 KB tables a band | D2: 105 cells, 63 input-driven, 48 slivers asked on one line |
| BG | the scrolled-in column or row; the map is unchanged in 99.9% of frames | the map 64 x 64 (8 KB), a collision table | 210 distinct tiles, 8 KB in VRAM, loaded once | the stage's set-up: 321 entries in one frame |
| colours | none in 96.4% of frames; fades and flashes up to 127 colours | 3 BG and 9 sprite palettes | the colour records ($104 B each), fade steps | the first frame after a load; fades |
| raster | effect $0C every frame: 5 BG1 scroll bands; OBSEL at the band line | ~25 bytes of band values | the band lines (63, 16, 48, 56, 41: fixed in the C) | constant |
| VRAM edits | none in most frames; $40 words a call during the mask fade | the cells being edited, held in SNES form | the effects' source cells | Death's arrival (the mask fade) and Richter's death rows |
| sound | 1 tick; 0-18 commands; 150 bytes of voice stream while a 16 kHz voice plays | the mailbox (192 B) | driver 4,482 B, image 36,714 B; MSU-1 tracks | a music's start: its first tick 19.6-25.2 ms on the SPC700 |

## 1. Game logic

### 1.1 By routine family (porting set)

| set | what it is (decompilation files) | routines / bytes | share of all SA-1 samples today (measured, whip) | per-frame work (C / measured) | its own worst case |
|---|---|---|---|---|---|
| **B** objects and enemies | the object loop and dispatch, hit tests, spawns, stage 0's kinds ($01-$30), the ending, gauge, pickups (object/*, stage_objects, stage_spawn; 29 files) | 205 / 8,660 | 10.3%; of that, 30.9% is the translation's expansion (DispatchByKind0259's compare chain) | **C:** RunObjects steps slots $10-$57 (72) every frame. **measured:** 13.6 of 72 in use (mean), 10.3 of them hit-tested; HitTestObject 72 calls a frame (59 return at once); 165 player-side slot looks, 1.1 active (at most 2); 11.5 pairs compared; ObjectHit ~13 calls; StepObjectFrames ~14; AdvanceScrollX ~9 | D2: $2D spawns $30 every fourth frame, up to 16 alive for 62 frames each; then $2F, 8 at wave marks; across the hit both together (C, 025C:797 and 7ED) |
| **A** Richter | his states, terrain, his objects, input (richter_*, player_*, terrain, sensing, motion, hitbox_position; 17 files) | 375 / 12,937 | 3.5% | **C:** one state step a frame (richter_state.c, 121 frames in set 0), 5 terrain reads a frame (RichterReadColumns), the whip in slot 3, sub-weapons none in stage 0 (no pickups: every record's drop is 0) | his death: 15 death pieces (set 1 98-108), and the four ClearStageBitRows calls |
| **C** stage frame | the frame, camera, scroll, layers, raster steps, tile scripts (system/stage_*, layers, raster, map_draw, channels, video; 36 files) | 230 / 7,197 | 1.7% | **C:** camera and scroll per frame; the level stream walked as the scroll moves (StreamWalkLines etc.); ScrollSpeedsFromBands per band | the stage's start: the whole map drawn (display off) |
| **D** modes, kernel, maths, menus | game_mode, interrupt, vectors, trig, progress, continue_screen (11 files) | 163 / 3,697 | 0.4% | **C:** the mode dispatch once a frame; NextRandom once per frame run; MultiplyBySineWord ~0.4 lines/frame (software multiply) | the continue screen (C) |

Since that profile, sets A, C and D have been largely hand-ported (commits through 5fbe952f). The shares above are
the demand the code places, measured before porting.

### 1.2 The ten hottest routines (ANALYSIS-HOTLOOPS.md; measured, whip, 2,850 vertical blanks)

| routine | lines/frame today | work a frame | native estimate |
|---|---|---|---|
| HitTestAllObjects + HitTestObject | 9.4 (active-box list built since: 4.7) | as 1.1 row B | 3.5 |
| RunObjects | 5.6 | 58 empty slots skipped, ~13.6 stepped | 2.9 |
| ObjectHit | 1.3 | ~13 calls | 0.7 |
| AdvanceScrollX | 1.1 | ~9 calls, a 24-bit add each | 0.35 |
| StepObjectFrames | 1.07 | ~14 calls | 0.9 |
| RichterReadColumns (+ terrain) | 0.9 since step 3 | 5 terrain reads | 0.5 |
| ComputeHitboxPositions | 0.46 | 16 slots, ~1.1 active | 0.1 |
| ScrollSpeedsFromBands | 0.42 | per band | 0.2 |
| MultiplyBySineWord | 0.40 | software multiply | 0.05 (the SA-1's multiply) |
| PlayerAndCameraFrame | 0.38 | velocity adds, camera | 0.25 |

### 1.3 Game RAM and the access pattern

| what | size, place | demand on it (measured) |
|---|---|---|
| zero page, stack, the runtime's I-RAM use | I-RAM $0000-$045D (on the SA-1 the zero page is I-RAM: D = 0) | 10.8% of the translated instructions' samples touch the zero page |
| game work RAM | BW-RAM $40:2000-$3FFF, at the PC Engine's addresses | 21.3% of translated instructions' samples touch it; 65% of those are the object arrays |
| object arrays | 53 arrays x 88 slots ($00-$57): Richter $00-$0F, the rest $10-$57 | ten hottest (OBJ_HITBOX_ON 20.6%, OBJ_INVULN_TIMER 10.2%, OBJ_Y_LO/HI, OBJ_X_LO/HI, OBJ_KIND, OBJ_LOOP_FLAGS, OBJ_STATE, OBJ_HITBOX_HALF_H) = 880 bytes, 74% of the object-array samples |
| addresses held in game RAM | LevelStreamLo/Hi ($26D0-$26D1), zScriptPtr ($7E-$7F), zero-page scratch pointers | no object array holds an address (ANALYSIS-NATIVE.md 2b) |
| free I-RAM | $045E-$07FF, 930 bytes | never non-zero in 120 dumps |

Access forms (ANALYSIS-HOTLOOPS.md "Correction"): 118 of 314 accesses to the ten hot arrays in native code use
instructions with no long form (SNES-FACTS.md 9.3). 226 routines touch OBJ_X/Y/VX/VY.

## 2. Sprites

### 2.1 The kinds (C: kinds.py over the stage's sprite data; ANALYSIS-STAGE0.md 1.1)

Deterministic: a pure function of the game frame. The C reads no pad, player state or random for them. They are the
HUD (set 5) and the carriage and gallop (set 6: kinds $21-$26). Input-driven: Richter (set 0) and everything in sets
1, 3, 4 and 8.

| kind | set | frames | at once | parts | largest frame: cells / SNES objects / height | all its frames: cells |
|---|---|---|---|---|---|---|
| HUD lamp, hearts, score | 5 | 5 | 4 | SDE | 12 / 10 / 96 | 36 |
| Richter | 0 | 121 | 1 | SDEC | 8 / 6 / 64 | 10 |
| whip | 1 | 30 | 1 | SDE | 3 / 4 / 32 | 13 |
| whip spark | 1 | 2 | 1 (life 4) | SDE | 1 / 1 / 16 | 2 |
| landing dust | 3 | 6 | 2 (life 12) | SDE | 1 / 1 / 16 | 3 |
| Richter's death pieces | 1 | 11 | 15 | SDEC | 1 / 1 / 16 | 6 |
| debris | 3 | 1 | 6 | SDE | 1 / 1 / 16 | 1 |
| carriage pieces $21 | 6 | 2 | 18 | S | 13 / 16 / 256 | 21 |
| horses $22 | 6 | 10 | 2 | SDE | 22 / 19 / 64 | 115 |
| wheels $23 | 6 | 8 | 4 | SDE | 2 / 2 / 16 | 8 |
| carriage rail $24 | 6 | 1 | 1 | SDE | 2 / 2 / 16 | 2 |
| driver $25 | 6 | 7 | 1 | SD | 8 / 5 / 48 | 42 |
| rain/streaks $26 | 6 | 1 | 1 | SDE | 1 / 16 / 264 | 1 |
| Death $27 | 4 | 38 | 1 | D | 23 / 17 / 100 | 153 |
| scythe $28 | 8 | 39 | 1 | D | 6 / 10 / 101 | 52 |
| $29 (set 8, then set 3) | 8 / 3 | 22 / 24 | 1 | D | 3 / 3 / 32; 12 / 8 / 60 | 25; 27 |
| $2A ring of seven (set 8, then set 3) | 8 / 3 | 7 / 22 | 7 | D | 1 / 1 / 16; 4 / 4 / 48 | 4; 4 |
| $2D | 8 | 40 | 1 | D | 28 / 7 / 96 | 57 |
| $2E | 8 | 1 | 1 | D | 6 / 5 / 48 | 6 |
| $2F | 3 | 24 | 8 (life 49) | D | 12 / 8 / 60 | 27 |
| $30 | 8 | 17 | 16 (life 62) | D | 5 / 4 / 32 | 21 |
| ending's Richter copy | 0 | 121 | 1 | E | 8 / 6 / 64 | 10 |
| continue letters, cursor | 5, 3 | 8, 1 | 8, 1 | C | 1 / 1 / 16 | 8, 1 |

### 2.2 Per part: the code's bound and the measured worst

| part | input-driven cells, C bound | measured: cells a frame (top / lower band) | input-driven cells a frame (top / lower) | cells a line | SNES objects a line | slivers a line asked | OAM entries | new cells from the frame before (input-driven) |
|---|---|---|---|---|---|---|---|---|
| S | 21 | 70 (31 / 42) | 0 | 14 | 15 | 30 | 135 (g 1, 4) | 38 (0) |
| D1 | 73 | 78 (47 / 58) | 32 (32 / 26) | 17 | 18 | 36 | 81 | 54 (23) |
| D2 | 132 | 105 (67 / 75) | 63 (52 / 44) | 21 | 21 | 48 | 85 | 32 (28) |
| D2 with the hit forced (hit7) | (48 for $2F + $30) | | 56 (52 / 26) | 21 | | | | |
| R | 155 | 74 (43 / 46) | 28 (28 / 12) | 14 | 15 | 30 | 77 | 45 (23) |
| E | 29 | not reached | | | | | | |
| C | 15 | 0 measured (59 frames); C: 9 objects, 9 cells | | | | | | |

- New input-driven cells a frame, both bands' copies: mean 0.95; 0 in 71% of frames; over 8 in 1.1%, over 16 in
  0.57%, over 21 in 0.24%, over 28 in 0.04%; most 32 (measured).
- Richter's cells get new graphics from the game's cell ops in 169 of seed 1's 9,524 tables (measured).
- **The two limits the port must reproduce exactly** (ANALYSIS-STAGE0.md 6):
  - OAM over 128: 135 SNES objects in game frames 1 and 4 only, measured in every run. The HUD and kind $21's nine
    columns are deterministic, so they can be laid out at build time.
  - The PC Engine's 16 cells a line, in SAT order: something dropped in 129 of 58,217 frames (0.22%), at most 12
    SNES objects a frame partly shown (measured).
- The C's own budget is 64 PC Engine sprites a frame (the writer stops after 64 SAT entries).

### 2.3 Sprite data

The sets' cells are converted at build time: set 0 (Richter), 1, 3, 4, 5, 6 and 8. The column "all its frames: cells"
in 2.1 gives each kind's total. A band sees two 8 KB tables (SNES-FACTS.md 3.1). Uploads must fit the vertical blank
(SNES-FACTS.md 1, 6).

## 3. Background

| item | demand | source |
|---|---|---|
| layers | BG1: one 64 x 64 map (8 KB) | measured (`bgdemand.py`, 10,000 frames) |
| tiles | the PC Engine's tiles $100-$1FF (8 KB in SNES form); the map names 210 distinct tiles in palettes 0-2; none change after the load | measured |
| map changes | 14 frames of 10,000 (0.1%), at most 321 entries, all in the stage's set-up | measured |
| per frame, from the C | the column or row the scroll brings in: DrawBlockColumn / CopyTileBlockToVram, 64 entries per band that moves | C (map_draw); ANALYSIS-NATIVE.md 2 |
| terrain | 5 reads a frame by Richter (RichterReadColumns), plus the objects' terrain reads; native now from MapCol and NC_TerrainClass0 (step 3) | C; today's cart |
| the load | the whole map drawn with the display off: 6,125 lines at the stage's start, 2,872 at a restart (today's cart; exempt from the bar) | measured |

## 4. Colours

| item | demand | source |
|---|---|---|
| palettes on screen | 3 BG (0-2), 9 sprite (CENSUS.md); the SNES has 8 + 8, so sprite palettes must be merged or banded per table | C data; CENSUS.md |
| BG colour changes | 3.6% of frames, at most 127 colours a frame (fades, flashes) | measured |
| sprite colours | change with each sprite table (the palettes its objects use) | measured |
| fades | EffectFade0251: one 3-to-5-bit level per step, per colour (BGR555 in game RAM, ruled) | C; STAGE-PLAYBOOK |
| colour records | $104 bytes each, BGR555 at build time (COLOURRECS) | build |
| worst | the first frame after a load: every palette (today's cart: NativeColour 251 lines, LoadPackedPalette 66) | measured |
| upload | only the changed palettes: with all 256 bytes sent on any change, the skull kill goes 162 clocks over one vertical blank | measured (ANALYSIS-STAGE0.md 3.11) |

## 5. Raster

| item | demand | source |
|---|---|---|
| effect in play | $0C only, every frame of stage 0 | measured; C (raster) |
| its bands | BG1 scroll at fixed lines 63, 16, 48, 56, 41: five scroll values from ScrollBgx/Bgy a frame (~25 bytes) | C |
| OBSEL | one switch at the band line (the sprite design's two bands) | design (ANALYSIS-STAGE0.md 5) |
| channels | 5 (scroll), 7 (OBSEL); 6 (TM) where used | today's cart |
| other effects | 6-8 and 11-31 are reached by no stage 0 run (unwritten natively) | ANALYSIS-NATIVE.md "Not settled" |

## 6. VRAM edits (effects that change graphics)

| effect | demand | when | source |
|---|---|---|---|
| hearts' blend | five words when the hearts change | rare | ANALYSIS-STAGE0.md 1.4 |
| health bar | a word a step | on damage | same |
| MaskVramRowsRandom (the mask fade at Death's arrival) | $40 words ($80 bytes, MASK_WORDS with step 2) a call; rows masked with zRandom2/zRandom3, so the images are **not** a function of the step; the number of calls a frame comes from the build's fade table (stage_ending.c: temp12) | Death's arrival; today 19-21% of the frames that overrun | C (`system/stage_vram_mask.c:9,102-119`, `object/stage_ending.c:70-100`) |
| ClearStageBitRows | four words a call, four calls | Richter's death | ANALYSIS-STAGE0.md 1.4 |
| continue screen letters | Richter: each letter after twice its number in frames, 16 steps of four words a frame (at most 8 letters x 4 words); Maria: a whole 128-byte cell a step, all 8 at once on RUN (1 KB); each a pure function of (letter, step) | C | ANALYSIS-STAGE0.md 1.5 |

## 7. Sound (SOUND.md)

| item | demand | source |
|---|---|---|
| ticks | one a frame to the driver | C; SOUND.md 3 |
| commands | 0 most frames; up to 18 in a frame (random checks) | measured |
| the in-game voice | 150 bytes of BRR a frame at 16 kHz, 50 handshakes; prefill of four frames' worth at its start | measured, SOUND.md 3, 11 |
| CD music and voice lines | MSU-1 tracks; requests a few per stage (play, loop, fade, stop) | C; SOUND.md 3 |
| SPC700 per tick | median 438 us, max 8,969 us; a music's first tick 19.6-25.2 ms | measured, SOUND.md 7-8 |
| S-CPU per frame (SoundService) | median 5 lines, at most 21; 57 on a music start; at most 214 on a voice's start | measured, SOUND.md 11 |
| RAM | mailbox 192 B at $40:0700 (BW-RAM), the S-CPU's sound variables at WRAM $1C00 | native/snd.s, cart.cfg |

## 8. Today's cart's time (not demand: what the architecture replaces)

Measured, whip run, 759,106 samples (ANALYSIS-NATIVE.md 0):
- idle 32.5%;
- sprite writer 41.6%;
- translated code 16.6%;
- VRAM edits 3.1%;
- raster 2.1%;
- map 1.6%;
- frame 1.0%;
- video 0.8%;
- the rest 0.6%.

In the frames that overrun:
- sprite writer 53.5%;
- VRAM edits 19.1%;
- translated code 14.8%, plus 4.4% of its expansion;
- raster 3.2%;
- colours 2.0%.

Late frames now: 89 with the whip, 62 with no input (at 99428947). The median late frame is ~188 lines over.

## 9. Gaps (demand not yet known from the C or a run)

- E (the stage's ending) and its stage-clear sequence: no run reached them. The demand above is the C's.
- The number of MaskVramRowsRandom calls a frame: it is in the build's fade table, read by stage_ending.c. The
  table's values are not resolved here.
- The continue screen: 59 frames measured. The rest is the C's.
- The sprite writer's share of the object-array accesses. It reads the same arrays, so its share would add to the
  I-RAM case.
- Raster effects other than $0C: no stage 0 run reaches them.
