# 4c sprite path: state and facts for whoever continues (2026-11-29)

Commits on snes-port: 9e2aacb1, f13bfc67, cb2d3ed5 (PLAN 4c analysis), 5065cc58 (tools/snes/port/sprlayout.py).

## Facts measured (scratch tools in rondo-snes build/snes/s4c/tools, traces in build/snes/s4c/*)
- BG uses VRAM T0 (BG1 map) and T1 (BG1 tiles) only; BG1 map has no high-priority entries; T2-T7 free.
- The C's writer is modelled in build/snes/s4c/tools/writer.py (object list $81B5 by zRasterStage, 64-sprite budget,
  culling tests). Its RAM leftovers: temp08-0F, $2014 flip, temp10/11 (frame description pointer + 1 + 5 per part
  done), $2016 parts left, $2017 sprites left, $2015 objects left, temp12/$2013 list pointer, $20DA list index,
  zRichterObject ($D9), zVdcReg = 2. temp00-07 = the SAT entry (ruled to go).
- Game frame g: zFrameTick unwrapped from the first frame in game mode $05.
- Sets 5/6 and all cell graphics (CellSrc) identical across runs by g, except: Richter's $182-$187 (input), slots
  59, 75-79 placed differently (wheels etc.), the in-place edits' pool contents (differ from g ~2178 between runs),
  and Richter's death sequence (sub-mode 4: g 5555 / 9820 in runs). Large loads at g 2, 836, 900, 1485. From 1485
  sets 5/6 repeat every 130 g while Richter lives.
- In-place edits touch cells $180-$1BE (set 5 and some set 6), all drawn in the top band (< line 128).
- Slots proven from code (call-graph walk, build/snes/s4c/tools/reach.py + frames_of.py): Death kind $27 set 4
  frames 0-38 (23 cells, 3 rows at width 8); kind $28 set 8 frames 1-17, 47-63, 106-110 (6); kind $29 states 0-3
  set 8 frames 18-23 (3), state 4 not reachable by any write found; companions kind 4 set 3 animation $1B frames
  37-42 (1); whip kind 1 set 1 animations $08 $1A $1C + frame $7D: frames 32-39, 125, 126 (3); Richter set 0: 10 cells.
  Sub-weapons need zField93 != 0: only ChangeKindFromTable (item pickups kinds $8C-$92) sets it; their creation in
  stage 0 not proven either way (none seen).
- Frames 9-12 of the stage need 135 SNES objects (> 128).
- The gallop residency does not fit: see PLAN 4c step 1 numbers. Waiting for a ruling.

## Update (08487aa7)
- sprlayout.py has three planners: residency() (fixed places by epoch, scattered cells), strip_plan() (epoch-resident,
  fails: two consecutive frames need 46-65 cells in a bottom band), row_plan() (full-row uploads, places as units
  come). Best row_plan: band line 128, rows due a vblank median 0 / p99 7 / max 10, 241 frames over 4 rows, ~1.4 MB
  ROM; not cyclic over the 130-frame loop; its prefetch made peaks worse. Waiting for a ruling. Nothing built in the
  cart yet (writer, vblank, OBSEL HDMA all still the old path).

## Update (cc1e50bd): the design that fits, to build
- OBSEL per band by HDMA: base T2 always (slots: see sprlayout.py SLOTS/RICHTER); top band (< line 128) second
  table T3 (set 5's streamed/edited cells fixed + the part's top cells); lower band picks T4/T5/T6 per game frame.
- Loop (g >= 1485, period 130): three static lower tables (50/35/52 cells, 20 duplicated), no uploads.
- Before 1485: windows (tools/snes/port/plan4c/windows.py): each window two lower tables (one kept, one filled during
  the window before); 192 windows, 1,016 row writes, <= 4 rows a vblank, 7 rows late at part starts, plus ~10 rows
  at the loop entry (g 1485) not yet planned.
- Each window/table set is a metasprite version for sets 5/6 (tile numbers fixed per version); the writer takes the
  version and the lower-band table from a build-time table by g (prefix) or phase (loop).
- Still to build: the generator (metasprite runtime records with the C's culling data and RAM leftovers, slot frame
  graphics in strip order per graphics part, window row graphics, schedules), the hand-ported writer (SA-1), the
  S-CPU vblank engine (slot DMAs, row writes, OAM/CGRAM when changed, OBSEL HDMA table, overflow counters), vlists
  kind-2 ops converted to DMAs into the fixed homes (Richter T2, set 5 T3), native.py FORCE_NATIVE loose_0261_000 +
  frame.s calling Native_WriteObjectSprites, retiring sprites.s; then the checks and the stress test.

## Update (14d00bf7): per-cell uploads against the old cart
- tools/snes/port/plan4c/percell.py: the windows with only changed cells uploaded: loop (g >= 1485) 0 uploads; before
  it 4,705 cells (3.2 a frame), at most 7 a vblank, 239 cells late. The old cart: under 2 a vblank on average, 5
  cell-wait vblanks, 7 tables never shown in 3,000 frames. Next: a window planner that minimises changes between
  windows (the current one extends each window as far as it can), then the build listed above.
- Scratch analysis tools referenced above (build/snes/s4c/tools: writer.py, census.py, deathbg2.py, reach.py,
  frames_of.py) are not in the tree; the traces are build artifacts (snesbox `trace`).
