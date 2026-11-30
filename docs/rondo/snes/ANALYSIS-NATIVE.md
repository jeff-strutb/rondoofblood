# Stage 0: what is still translated or PC Engine-shaped, and what porting it buys

The analysis before the last two items of stage 0 (CLAUDE.md met in full, then cleanup), per the playbook's first
section: the demand from the decompilation, the capacity from the hardware, the costs measured on bsnes, then the
designs. No cart change was made for it. Built at ec800e13 (HEAD's committed native sources); runs on snesbox at the
console's settings (3bd15b36: no blur, VRAM blocking on, entropy None).

## Tools (tools/snes/analysis)

| Tool | What it gives |
|---|---|
| `translated.py` | every routine the cart still runs as translated code, from native.py's own model (codemap's stage00-R, less FORCE_NATIVE and the hardware routines, less the SPLICES): sector, entry, bytes, copies by MPR state, windows and banks, game RAM read and written (named from ram.inc), hardware (none left), overlay data read by bank, indirect accesses, calls, native calls, callers, asm and C files, profile share; the porting sets |
| `profile.py` | the profile build (`ncart.py --prof`) dumped every 50 frames: every sample of a whole run by routine (the 14,336-sample ring read by its index, so nothing is counted twice or lost) |
| `overhead.py` | of the translated code's samples, the share that is the translation's own expansion (code longer than the original instruction: compare chains for pointer jumps, data-bank switches for overlay tables, NativeTst, flag guards), per set and routine |
| `hotram.py` | which game RAM the translated code's time touches (BW-RAM work RAM, I-RAM zero page), by region |
| `frametime.py` | the cart's own frame log (sa1.s TimeLog/TimeK/SaFrames) over a run: frames finished against vertical blanks, frame-time median, 90th percentile, maximum |
| `speedmodel.py` | the frame times and frames finished to expect after each step, from the two above |

Runs: `tools/snes/play/stage_clear.txt` (the whip through the stage's end and a restart) and no input, 3,000
frames each, a normal and a profile build, BW-RAM and I-RAM dumped every 50 frames.

## 0. Where the SA-1's time goes today (measured)

759,106 samples (one a line, 2,897 frames) per run; the whip run, the no-input run in brackets:

| | share of all samples |
|---|---|
| idle (KernelIdle: waiting for the next frame interrupt) | 32.5% (30.3%) |
| the sprite writer, native (objsprites.s 41.6%, vram.s 3.1%) | 44.7% (46.0%) |
| translated game code (game.s units and their R_/E_/L_ entries) | 16.6% (17.2%) |
| raster.s (bands from PC Engine scroll writes) | 2.1% |
| map.s (BAT shadow, fold, BAT reads) | 1.6% |
| frame.s apart from idle (the frame interrupt, LateFrame) | 1.0% |
| video.s (NativeColour, screen clears) | 0.8% |
| helpers.s (NativeTst, NativeBlock), palette.s, vlist.s, sa1.s, sound | 0.6% |

Frame times (frametime.py, frames 150-3,000): **2,640 frames finished in 2,850 vertical blanks (92.6%)**; no input
2,700 (94.7%). Median 182 lines (0.69 of a frame), 90th percentile 244, maximum 556 (no input: 187, 231, 521). 205
frames (148) ran past a vertical blank; they fall in two groups:
- **just over** (263-288 lines, about half of them): the stage's start (raw 150-300) and raw 1,850-2,250;
- **long** (470-556 lines, nearly two frames): 47 of them in the stage title (sub-mode 5, raw 1,000-1,150), where
  the sprite writer is 60% of the busy time (Objects 18%, Emit 8%, OamHigh 7%, Finish 5% of all samples).
In the 50-frame chunks with the most overruns the busy time is 70% sprite writer and 22% translated code; in the
chunks with none, 64% and 28%.

**Measured cost of memory to the SA-1** (a scratch build only: 4,096 `lda abs` / `dex` / `bne` at the SA-1's start,
timed on its own H/V counters): 18.0 master clocks a pass reading I-RAM, 20.0 reading BW-RAM, 20.0 reading ROM. A
BW-RAM data byte costs the SA-1 one cycle (2 master clocks) more than I-RAM.

## 1. The translated routines

**973 routines, 32,491 bytes on the disc, 16.6% of the SA-1's samples.** 942 have both an asm and a C routine in the
decompilation; 31 are unfiled stage overlay code (1,693 bytes, 1.74% of the samples, nearly all of it loose_024F_67F,
TerrainTileRead's copy in sector 024F) and need filing in the decompilation before a hand port. No translated routine
touches the hardware any more (the two that did, loose_024F_67F and RunTileScript, have their VDC parts spliced out to
NativeBatRead and NativeTileOpWord). The full per-routine inventory (RAM, banks, calls, callers, files, share) is
`translated.py --out`'s JSON; the doc keeps the sums.

Of the translated code's samples, **23% is the translation's own expansion** and 77% plain instructions that run at
the same speed hand-ported (overhead.py). The expansion is concentrated: DispatchByKind0259 (the object loop's
dispatch by kind, 22 bytes in the original) is 19,112 of its 20,876 samples, because `jmp (zTemp00)` through the kind
table becomes a compare chain over every handler the table names (99 compares) with data-bank switches around the
table's read; a hand port is `jmp (table,x)`. Next: StepObjectFrames 1,538, loose_024F_67F 989, AdvanceScrollX 641.

Of the translated instructions' samples, 21.3% access work RAM in BW-RAM, 10.8% the zero page in I-RAM (hotram.py).
65% of the BW-RAM ones are the object arrays (OBJ_*, 53 arrays of 88 slots); the ten hottest (OBJ_HITBOX_ON 20.6%,
OBJ_INVULN_TIMER 10.2%, OBJ_Y_LO/HI, OBJ_X_LO/HI, OBJ_KIND, OBJ_LOOP_FLAGS, OBJ_STATE, OBJ_HITBOX_HALF_H) are 880 bytes
and 74% of those samples.

### The porting sets

By subsystem (the asm file's place in the decompilation; unfiled code joins the subsystem most of its callers and
callees are in). Grouping by mutual calls instead puts 803 routines in one set: the subsystems call each other both
ways, through R_ names, which is what the hand ports already do.

| Set | Routines | Bytes | Share of samples | Expansion (removed by porting) | Files | Overlays (sectors), windows |
|---|---|---|---|---|---|---|
| **B** objects and enemies: the object loop, dispatch, hit tests and handling, spawns, stage 0's kinds, the ending, gauge, pickups | 205 | 8,660 | **10.3%** | 30.9% of its samples = **3.1% of all** | 29 (object/*, stage_objects, stage_spawn) | 025C, 025B, 0047, 0048, 025A, 0046, 024E, 0259; MPR5 $70, MPR3 $6A |
| **A** Richter: his states, terrain, his objects, input | 375 | 12,937 | 3.5% | 6.5% = 0.2% of all | 17 (richter_*, player_*, terrain, sensing, motion, hitbox_position) | 01B9-01C0; MPR5 $6D, MPR6 $6E |
| **C** stage frame, camera, scroll, layers, raster steps, tile scripts | 230 | 7,197 | 1.7% | 13.4% = 0.2% of all | 36 (system/stage_*, layers, raster, map_draw, channels, video) | 024D, 0255, 024E, 0043, 0045; MPR4 $6B, MPR5 $6F |
| **D** game modes, kernel, maths, menus, the continue screen's logic | 163 | 3,697 | 0.4% | 10.8% = 0.03% of all | 11 (game_mode, interrupt, vectors, trig, progress, continue_screen) | 0043, 0045, 004D; MPR2 $69 |

Calls between sets (call sites): B into D 213, A 8, C 6; A into D 102; C into A 40, D 31, B 12; D into B 24, C 28,
A 17.

**Proposed split for two sessions** (disjoint source files, balanced by bytes):
- **Session 1: B, then C** (15,857 bytes, 12.0% of the samples, 3.3% removable): the object loop and dispatch first
  (the single biggest gain), then the stage frame.
- **Session 2: A, then D** (16,634 bytes, 3.9%, 0.2% removable), with D's continue screen once its video design exists
  (ANALYSIS-STAGE0.md 1.5).

Two shared files need a rule before both start:
- native.py's FORCE_NATIVE: one list per set in its own file (e.g. tools/snes/native/sets/A.txt), read by native.py, so
  the sessions never edit the same lines.
- R_ names: a native caller calls a translated callee as R_<name>__<MPRs>; when the callee is ported that name is
  gone. Proposed: native.py exports R_<name>__<MPRs> := Native_<name> for every native routine, so callers in the
  other set need no edit.

## 2. The PC Engine-shaped layers still in the cart

| Layer (file, routines) | What it does today | Share | The native design |
|---|---|---|---|
| **BG map shadow and fold** (map.s: NativeMapWrite, MapPut, NativeFoldHV, MapFold, BatShape; video.s NativeTileWord/NativeBatEntry; map.s NativeBatRead for terrain) | the game writes BAT entries (PC Engine VRAM words, 64 x 64 in stages, other shapes folded); each goes to BatWords (8 KB, the game's VRAM as written) and, converted, to MapBuf and MapCol (8 KB each); the game's terrain reads (TerrainTileRead) read BatWords back | 1.6% (NativeBatRead 0.86%, MapPut 0.30%, NativeFoldHV 0.19%, NativeMapWrite 0.15%) | the stage's map converted at build time into SNES tilemap entries and a separate collision table (the attribute byte the terrain code wants, per tile); the map-drawing code hand-ported to emit SNES entries from that data (no BAT, no fold); terrain reads the collision table directly. Demand: the column or row the scroll brings in (64 entries) per band that moves; capacity: the S-CPU moves 4.6 lines of map a vertical blank today (STAGE-PLAYBOOK) |
| **Colours per write** (video.s NativeColour; palette.s Native_LoadPackedPalette; SprPalShadow, CgBuf) | each VCE write (GRB, 3 bits a component) converted to BGR 5 bits at run time; palettes mapped p AND 7 | 0.5% (NativeColour 0.37%, palette.s 0.15%) | palettes and their fade and flash steps converted at build time to CGRAM words, by the census's per-stage palette assignment (more than 8 on screen: HDMA bands or merging, per the playbook); the game's palette loads post a palette number; demand: stage 0 uses 3 BG and 9 sprite palettes (CENSUS.md); capacity: 8 + 8 |
| **Raster bands from PC Engine scroll writes** (raster.s: NativeRasterFrame, the Effect handlers, ScrollCloseTo, ScrollEv, FoldCur) | the original's raster-interrupt steps rerun per frame to rebuild the scroll writes it would have made at each compare line, then HDMA tables (scroll, TM) from them; LateFrame reruns them inside a late frame (58d4a0c3 fixed its step count) | 2.1% | effect $0C (stage 0's only effect in play) has fixed band lines (63, 16, 48, 56, 41): the HDMA table's line counts fixed at build time, the five scroll values copied from the game's band variables (ScrollBgx/Bgy) each frame: about 25 bytes, no step model; other effects likewise per effect from the decompilation. Capacity: 8 HDMA channels, 3 used (5 scroll, 6 TM, 7 OBSEL) |
| **The PC Engine memory map in BW-RAM** (native.py Homes: bank $40 laid out at the PC Engine's logical addresses, other window banks in $41-$43 at their window offsets; translated copies per MPR state; POINTERS and db_runs: data-bank switches for overlay tables) | every translated instruction addresses memory as the PC Engine did; a routine is translated once per set of banks it is reached under (22,123 copies of 18,350 instructions, 1.21 each); reads of an overlay's tables switch the data bank (pea/plb) around them | part of the expansion above (23% of the translated samples); the code bank is full (60,132 of 64 KB) | hand-ported routines address their data where the build places it: game state by use (below), overlay tables in ROM read with long addressing or a fixed data bank per routine, no MPR copies. Each ported set frees its copies from the code bank |
| **The PC Engine frame/vsync model** (frame.s: Native_FrameInterrupt, LateFrame, the KernelIdle loop; sa1.s) | the game's logic runs inside the SA-1's frame interrupt like the PC Engine's vertical-blank interrupt; a frame still running at the next one takes LateFrame (the logic loses that frame; the raster steps rerun); NextRandom and zFrameTick step only in a frame that runs | frame.s 1.0% busy, plus the idle loop | a native main loop: the S-CPU's vertical blank posts a frame; the SA-1 runs the frame's logic, then the raster and sprite builds, and hands the frame over. The game-visible counters keep their exact semantics (zFrameTick, NextRandom once per frame run, zFrameCount per vertical blank: nothing in the game reads the last but raster effect 8), so behaviour is unchanged; LateFrame's video work moves to the S-CPU (it already owns the vertical blank) |
| **Where game state lives** | zero page in I-RAM; work RAM $2000-$3FFF (object arrays, stage variables) in BW-RAM bank $40 at its PC Engine addresses | 21.3% of the translated instructions' samples touch BW-RAM | measured: a BW-RAM byte costs the SA-1 one cycle more than I-RAM; I-RAM free: 930 bytes ($045E-$07FF) never nonzero in 120 dumps across both runs. The ten hottest object arrays (880 bytes) fit, covering 74% of the translated code's object-array accesses; the sprite writer reads the same arrays (its share is not separated here) |

## 3. What it buys

speedmodel.py: each step's removed share of the samples shortens every frame in proportion to the busy time (67.5%;
no input 69.7%); a frame of t lines takes ceil(t / 262) vertical blanks. The profile is a whole-run average, so this
is an estimate per step; the measured numbers are the first line.

| After | Removed (cumulative) | Median | 90th | Max | Frames finished of 2,850 |
|---|---|---|---|---|---|
| measured today | | 182 | 244 | 556 | 2,640 (92.6%) |
| set B (objects) | 3.14% | 173 | 232 | 530 | ~2,708 (95.0%) |
| + set A (Richter) | 3.36% | 172 | 231 | 528 | ~2,711 (95.1%) |
| + set C (stage frame) | 3.59% | 172 | 231 | 526 | ~2,712 (95.2%) |
| + set D (modes, kernel) | 3.62% | 172 | 230 | 526 | ~2,712 (95.2%) |
| + the ten hottest object arrays in I-RAM | 3.94% | 171 | 229 | 523 | ~2,720 (95.4%) |
| + raster bands from build-time tables | 5.70% | 166 | 223 | 509 | ~2,733 (95.9%) |
| + terrain from a build-time collision map | 6.56% | 164 | 220 | 501 | ~2,736 (96.0%) |
| + colours at build time | 7.08% | 162 | 218 | 497 | ~2,738 (96.1%) |
| + BG map in SNES form | 7.62% | 161 | 216 | 493 | ~2,743 (96.2%) |

No input: 94.7% measured, ~96.7% after set B, ~97.4% after everything.

**What this says.** Completing CLAUDE.md's rule for stage 0's code and layers is worth about 7.6% of the SA-1's time
and takes frames finished from 92.6% to about 96%; set B alone gives most of it, the object dispatch most of that.
Every frame finishing needs about half the frame time gone (the model: x0.47; 99% at x0.51), which porting cannot
reach: the rest is the sprite writer (45% of all samples, 60-70% of the busy time in the frames that overrun, and
the title's 47 two-frame frames). That is the sprite session's area; this analysis gives it the frames to look at
(the title, raw 1,000-1,150; the stage's start and raw 1,850-2,250).

## Not settled here

- The sprite writer's share of BW-RAM accesses (it reads the same object arrays): it would raise the I-RAM gain.
- The model is uniform; a per-frame profile (samples split by the frame interrupt's entry) would replace it with
  measured gains on the frames that overrun.
- The continue screen's video (ANALYSIS-STAGE0.md 1.5) and the unwritten natives no run reaches (raster effects 6-8
  and 11-31, SaveVramToRam, AdpcmLoadFixed, three loose 0251 routines) are outside the 973 and the shares above.
