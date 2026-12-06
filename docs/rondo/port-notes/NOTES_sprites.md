# NOTES_sprites.md  (sprites agent; resume file)

Area: OBJ/OAM pass, sprite cell residency, effects (native/sprites.s), HUD digits, per-profile sprite data.
Direction (Jeff, accepted): snes/native_plan/sprites_native.md. Build-time dense logical cells, flat piece frame records,
native list data (logical cell, content id), effects address cells by logical index. No PCE pattern number / VRAM address at run time.

## Tools I made
- tools/snes/engine/obj_prof.py : SA-1 cycles by routine from a snesbox sa1trace + rondo.sym (idle loop excluded; per-frame means, calls/frame).
- work/ (scratch, my worktree): work/ppm2png.py, work/montage.py, work/r*/ snesbox runs.
- Run recipe (power-on to Stage 0, ~25k frames, ~2.5 min): script = first 130 lines of runs/ng15/run.txt without the savestate lines, then waits.
  Stage 0 card appears ~4000 frames after the menu navigation; shots every 300 frames in work/r1; traces in work/r2, work/r3.
  snesbox: build/snes/tools/snesbox --core tools/toolchains/bsnes/bsnes_libretro.dylib --rom build/snes/rondo.sfc --script S --out DIR
  Savestates are ROM-specific: every new ROM needs a fresh power-on run.

## Evidence (baseline build of this worktree, RONDO_DATA=skip, 2026-12-05)
- Units: trace clocks are SA-1 cycles, 179k per video frame. Game frames in Stage 0 take 2 video frames (30 fps), work 183k-350k per game frame.
- p1 (80 video frames, Stage 0 gallop, 39 game frames): work 182.7k/frame, of which sprite pass group "Obj*" 140k:
  ObjBuildOam 22.4k (477 loop iters), ObjPartLoop 20.9k (45 parts), ObjPalAssign 16.6k, ObjAppend 14.8k (62 cells), ObjPinChoose 11.4k,
  ObjPalWrite 8.2k, ObjPass 7.3k, ObjAheadList 7.0k, Obj2Reloads 5.7k, ObjLineRule 5.5k, ObjResolve 4.6k, ObjAheadParts 3.9k, Obj2Ahead 3.7k.
  Non-sprite game work about 42k.
- w09/w12 (other gallop windows): ObjQueueLoads 68k-87k per frame (2 calls), ObjAheadParts+ObjTouch 37k, ObjCellAlloc 8.8k:
  cell loads every frame (ring churn), pass 270k-300k per frame.
- Pinned tables are active in Stage 0 (profile 0, NPIN 128, 4 tables, ring 64).
- SPR fade (ISSUES 12, 31k/frame): the caller is StepStageEndingFade (game/stage_ending.s), run from StepStageEnding every stage frame (RunStageFrame);
  it is the stage-start card/ending effect (slots 84/85 timers) and legitimately runs ~6 frames of the first seconds (w06: 25 calls in 6 frames,
  37k cycles per SprFadeCell call = ~150 cycles per byte operation: SprFadeIdx16 call + 7 long-address vars per byte, 240 byte ops a call).
  After the effect (w07..w16) SprFade = 0. Root cause = per-byte generic indexing in SprFadeCell, not a logic fault. Fix: row-vector form.

## Done (2026-12-05)
- SprFadeCell rewritten (snes/native/sprites.s) on 16-bit lane words; table SprFadeRowOps (bytes) replaced by SprFadeWordOps (tools/snes/native/sprites.py,
  proof 120 cells x rows 1-15 against the original's buffer algorithm passes in the build). Measured work/r7 f03-f05 (this ROM, stage-start effect):
  240 calls, 1.44M clocks = 6.0k a call (before: 37k a call by the baseline w06: 25 calls). Peak frames still run 36k of fade (5 calls a frame) -- the
  effect is paced by StepStageEndingFade, not the sprite pass.
- Lesson (evidence): the SA-1 here runs everything out of ROM and BW-RAM (the engine variables ENG_OBJ are BW-RAM $41:6000+, `f:` 4-byte operands);
  cost is about 8 clocks an instruction. Hot sprite-pass variables belong in I-RAM/direct page ($3000 DP) and loops must have few instructions.
  This applies to the whole redesign (ObjBuildOam 22k, ObjPartLoop 21k, ObjPalAssign 17k, ObjAppend 15k ...).
- ca65 gotcha hit once: after SPR_LEAVE (`.i8`) in source order, a following label's `ldx #0` assembles 2 bytes unless `.i16` is restated (crashed the SA-1 into data).
- Runs: delete work/rN/rondo.srm before re-running a script (a leftover save changes the menu path).

## NOT DONE (state at hand-off)
The sprites_native.md rewrite (logical cells, flat piece records, native lists, effect addressing by logical index, deleting the pattern-keyed directory and
part cutting) and the sprite pass budget redesign are NOT started in code. Design inputs gathered: baseline profile above; ring simulation work/sim_ring*.py.

## Coordinator correction (2026-12-05) and evidence gathered after it
- BUDGET IS 159k SA-1 clocks per game frame, one game frame per video frame (ISSUES 12). My earlier "30 fps / 358k" was wrong. Evidence the original
  runs Stage 0 at 60: demand.bin records (one per game frame) of build/snes/measure/stage_00: 15,113 records, core-frame gap between records = 1 in 15,043
  (99.5%), 2 in 35, rarer 3-8 (loads). film_00: 16,239 records, same. So the SNES port's current 2-video-frame game frames in Stage 0 are slowdown.
- I-RAM IS FULL (step 1 of the coordinator's order cannot be done as written): state.map puts the game's direct page, 88-slot OBJ_* arrays and zTemps in
  $3000-$36D7 (OBJ_SPRITE_ATTR $3680 byte[88] is last), stack $3700-$37FF. Free I-RAM = $36D8-$36FF = 40 bytes only. The SA-1 maps I-RAM also at
  $00:0000-$07FF (same memory), so no relocation gains. ENG_OBJ variables are BW-RAM $41:6000+ (4-byte `f:` operands, ~2 clocks a byte fetched or moved).
  Consequence: the pass must be made cheaper by FEWER INSTRUCTIONS AND BYTES EXECUTED (ROM fetch is the cost), not by moving variables. At most 20 hot
  words in $36D8-$36FF (loop counters / pointers of ObjBuildOam, the emit loop). Needs Jeff/coordinator knowledge: whether the stack ($3700-$37FF, 256 B)
  or other state may give I-RAM back; I did not take it.
- docs/INTERFACE_sprites.md written (roles, SprSlotOf, SprPatch/SprPatchWord/SprGetWord/SprCopyCell/SprClearRun contracts; LIVE vs NEW marked).

## RESUME PLAN (precise)
A. Step 2, obj_build.py (736 lines): per profile (101), assign dense logical cell index = first-use order of the profile's cells (ObjGCells id list, <=2047 ids);
   flat piece records 8 bytes: (flags, dy, dx, logical cell lo/hi, palette group, size/flip) with the PCE pattern layout resolved at build (part_cells in
   tools/snes/assets/sprites.py: pattern = ((pat|(pattr&0x70)>>4<<8)>>1)&0x1FF + alignment); init/list pairs become (logical, content id); drop part-level
   window tests only after checking X_MIN/ObjConsts. Emit stays obj_prof_NN.s/obj_data_NN.s/obj_cell_NN.s names.
B. Step 3, the pass (obj_sprites.s 2115, obj_cells.s 721, obj2_dyn.s 1244, obj_pal.s 474, obj2_ahead.inc 272): single emit pass writing the draw list; palettes
   accumulated at emit from OD_SMASK; band-counter line rule; per-object pin mask; merge ObjAhead into emit; Obj2Reloads walks only a dirty list; ObjQueueLoads
   by a load queue not a rescan. Budget per routine (from p1): ObjBuildOam 22k->4k (unroll per OAM entry from the draw list), ObjPartLoop 21k->0 (flat records),
   ObjPalAssign 17k->2k, ObjAppend 15k->5k, ObjPinChoose 11k->2k. Target pass <=60k of the 159k (non-sprite game work ~42k+).
C. Step 4: delete OD_DIR by pattern and ObjVram*; SprBind16/Obj2DynBind key by logical index; callers listed in INTERFACE_sprites.md section 5.
D. Step 5: per-stage demand (tools/snes/measure/demand.py on build/snes/measure/stage_NN) vs capacity, then data; verify with tools/snes/scripts/pce harness.
Build: `RONDO_DATA=skip python3 tools/snes/build.py --game` is NOT enough after generator edits: run without RONDO_DATA (stale tools only; ~10 min).
Run: work/r5/s.txt (menus to Stage 0 + trace windows), delete work/r5/rondo.srm first, then obj_prof.py on work/r5/wNN.sa1.

## STATE AT THE LAST HAND-OFF (2026-12-05, after the coordinator's "execute A-D")
Read in full: tools/snes/engine/obj_build.py (736 lines) and obj_sprites.s 1-790 (ObjPass, ObjEmitObject, ObjPartLoop, ObjAppend). No code for A-D written yet.
Decision from coordinator: the stack stays; make the pass cheaper by design.

### Design for step A/B1 (settled from the code read; implement exactly this)
Key insight: step A cannot build without B1 (the part loop), because the record layout is read only by ObjPartLoop (obj_sprites.s 443-702) and ObjAheadParts
(1601-1680). Do A and B1 in ONE increment, then C, then the rest of B.
1. Logical cell = per-profile dense index of the PLACES (PCE pattern cells) the profile's frames name, plus those its lists write to (profile.named;
   <= 512, in practice 60-250). `pat2log[profile][p]`. OD_DIR keeps its role but is keyed by logical index (size = nlogical words), written from PH_INIT and the
   list pairs as (logical, content id). PH_PSETS by logical. The PCE pattern number then appears only inside obj_build.py/sprites.py (build time).
2. Flat piece records (replace set_data's 7-byte parts). Frame = nparts, then per part a 10-byte header and its pieces:
   part header: flags (bit0 wide -> X_MIN pick; bits 7/3 flips), dy (signed), dxR, dxL, attr, npieces, flipR/flipL attribute bits (facing turns bit 3: both
   precomputed), part window tests stay per PART (the original tests the part's origin, so cells of one part pass or fail together: exactness).
   piece (4 bytes): oy (0-48 after v-flip order), oxR, oxL (0/16 each, h-flip and facing resolved at build), logical cell (word, 0-511).
   Run time per piece: lda OD_DIR[logical] (0 = blank: skip), X = SX + ox, Y = SY + oy, the -16<X<256 / -16<Y<224 tests, ObjAppend. No ObjRowsTab, no
   part_cells, no cx/cy loops, no 'one-cell' special case.
3. ObjAheadParts then walks the same pieces (logical cells to touch), no pattern arithmetic.
4. tools/snes/native/sprites.py slot tables (SprProfBase: pattern cell -> slot) must be emitted per PROFILE in logical numbers; read build/snes/engine/obj/profiles.json
   plus a new build/snes/engine/obj/pat2log.json that obj_build.py writes.
5. Then C: obj2_dyn.s Obj2DynBind/Obj2DynP keyed by logical; delete ObjVram*, ObjCopyVram (kind 3 copy lists become (dst logical, src logical) pairs made by obj_build
   from obj2_data.copy_cells), ObjPendBit by logical; callers per docs/INTERFACE_sprites.md.
6. Verification of A/B1 on Stage 0 before anything else: the draw list (OD_DRAW) of a frame vs the original's emit (tools/snes/assets/sprites.py Frames.table() on the
   same OBJ_* state) -- compare per piece (X, Y, flips, palette, cell content hash).

## INCREMENT A + B1: ATTEMPTED AND REVERTED (2026-12-05, second sprites agent) -- tree is back at the previous state
Lead asked for a clean stop. The implementation was written and built, but the ROM did not fit, so it was reverted by hand (all edited files restored to the pre-increment text).
EVIDENCE (build --game with the new format):
- Per-profile logical numbering makes set data profile-specific: unique SetData blobs 98 -> 367 (sharing by identical bytes is lost). Frames 28,157, parts 79,841, pieces 141,744.
- Heap bytes: baseline 711,603 -> 2,443,710 (8-byte pieces) -> 1,876,733 (4-byte) -> 1,273,882 (packed: 4-byte part header + 2-byte piece word; sets 688,791 of it, plus
  101 KB for the PH_P2L bridge tables). With the packed format the build's fixed class needed 3,345,461 of 3,145,728 bytes: over by about 200 KB (placement error; the
  SPCDATA-past-$300000 error appeared in every build and is not mine to judge).
- So A+B1 as designed cannot be taken as is: ROM capacity of the fixed class must be solved with it. Options with numbers: (1) frame-level dedupe inside a heap file
  (18,102 unique of 28,157 frames: about 29% of set bytes, ~175 KB; frame offsets relative to the set, wrapping 16-bit add, frames in the same file); (2) drop the P2L bridge
  (101 KB) by doing step C first (ObjVram*/Obj2DynBind/ObjCopyVram by logical cell); (3) share logical numbering across profiles of one stage (needs Jeff's ok: it departs from
  "dense per profile"). (1)+(2) together are about 275 KB, enough for the 200 KB.
- Format that was built and worked out (reusable): part header 4 bytes (byte0 = npieces | 16 wide | flip bits $40 h / $80 v facing right; dy; dx right; attr), piece = word
  (logical*2 bits 1-9, oy/16 bits 10-11, ox/16 bit 12); facing left: dx = mirror[width] - dx (ObjConsts), h-flip bit xor $40, two-column pieces' ox xor 16 (checked against the
  old per-facing formulas on paper only: NOT run). Run-time code was assembled (the build got to link) but NEVER RUN: nothing of A+B1 is verified.
- Also needed (designed, reverted): slot tables per OBJ profile in logical numbers (sprites.py SprObjOfs, spare logical = nlog for slots a profile does not name; one `OD_DIR`
  is 512 words so nlog <= 511), PH_P2L bridge in obj2_dyn.s (ObjP2L) for ObjVram*/ObjCopyVram/ObjVramPatternPlace/Obj2DynBind, which still take PCE word addresses.
Resume: do (2) as part of the increment (step C with A+B1) and (1), then the Stage 0 per-piece draw-list comparison.
After the revert: `python3 tools/snes/build.py --game` passes (EXIT 0, FREE fixed 366,163 of 3,145,728). snesbox power-on run (work/r9/s.txt: menus to Stage 0, 21,854 frames, delete rondo.srm first):
Stage 0 reached, HUD and forest drawn, no halt screen (work/r9/z1.ppm/.png). No processes left running.
