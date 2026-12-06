# Native sprites: removing the run-time pattern directory and part cutting (NATIVE_PLAN step 3)

Jeff, 2026-12-05: SNES native, no PC Engine imitation, and no imitation piece kept "for now". Today's sprite pass keys everything on the
PC Engine pattern cell number (the PCE VRAM word address / 64): frame parts store it, the directory is indexed by it, lists rewrite it. That is
the imitation to delete. The earlier draft of this file kept the list-written cells as "ObjLoadList's converted data" (a pattern-keyed table);
that is dropped here.

## Every run-time PC Engine form in the sprite path (what this design deletes)
1. **`OD_DIR` keyed by the PCE pattern cell number** (0-511 = PCE VRAM word / 64). `ObjPartLoop` and `ObjAheadParts` index `OD_DIR[pattern*2]`
   for every part of every object, every frame (obj_sprites.s:570,648,668,1622,1646,1658).
2. **The PCE pattern LAYOUT arithmetic** in `ObjPartLoop @cells`: a part's cells are read as pattern P, P+1, P+2*row+col (the PCE's VRAM cell
   layout). The SNES does not lay cells out that way.
3. **`part_cells` alignment** (32-wide -> even pattern, 32/64-tall -> cleared low bits): a PCE pattern-address rule, applied to re-derive cells.
4. **`ObjLoadList` rewriting `OD_DIR`** from a list's (PCE pattern, id) pairs (obj_cells.s:536) -- the "this upload changes what pattern N shows"
   imitation. `PH_INIT` initial pairs are the same form (obj_cells.s:336).
5. **obj2 dynamic-cell binding through `OD_DIR[pattern]`** for the pixel effects (obj2_dyn.s:390,537,543; the SPR_* effects find their cell by
   pattern number via `SprEnsure16`).

After this change no PCE pattern number or VRAM address is read anywhere in the sprite pass. (ENGINE.md section 1's claim becomes literally true
for sprites.)

## Measured demand (Stage 0, character 0, from disc.py/sprites.py/video.py; whole-game figures in build/snes/engine/obj/bounds.txt)
- 591 frames; a frame draws at most 26 parts; a part is at most 8 cells (32x64). Pieces/frame: 237 frames are 1 part, tail at 11/13/16/20/26.
- 118 lists. The in-play pose lists write 5-16 cells; the section-start lists write up to 128 cells (loaded with the display off).
- Distinct cell CONTENT a profile ever shows (U): 692-1154 across stages; live at once 285-399. The OBJ area holds 128 cells of 16x16 (two 8 KB
  tables), so graphics stream in every design (bounds.txt). Stage 0's 127 horse cells are fixed content -> resident (3 tables by OBSEL), 64-cell ring
  for the rest; worst new-cell frame 27, once (SNES_PLAN 12.3, 12.7).

## The native form
1. **Frame record (build time, obj_build.py).** Each (set, frame) is expanded into its 16x16 OBJ pieces: piece count, then per piece: dy,
   dx-right, dx-left, a **logical cell index** (dense, profile-local, 0..N-1; NO PCE meaning), and the OAM attribute bits for each facing (the
   flips). The part-layout arithmetic and `part_cells` alignment are done once here, not per frame. `ObjPartLoop` becomes a flat piece loop.
2. **The cell directory, keyed by the dense logical cell index.** `OD_DIR[logical]` = the local content id in VRAM (0 = blank); `OD_SLOT`/the ring
   are unchanged (residency: logical content id -> ring/pinned slot). This is the residency map every streaming SNES game keeps; its key is a
   build-time index, not a PCE VRAM address.
3. **Lists, native.** `ObjLoadList(n)` reads the profile's list n: an array of (logical cell, content id) pairs made at build time from the PCE
   list's pattern writes (the build already knows pattern -> logical cell and the content gid). Running the list rebinds those logical cells and
   queues the DMA of the new content. `n` is a plain index; no pattern number, no VRAM address.
4. **Pixel effects (SPR_*).** They edit a cell by its logical index (the build gives each effect its logical cell), not by binding a PCE pattern
   through `OD_DIR`.
5. **Palettes.** Assigned when the set of palettes in use changes, not every frame (already in obj_pal.s; kept).

Target: the sprite pass loses the per-part pattern lookup and per-cell pattern arithmetic (ObjPartLoop + ObjAheadParts ~23k clocks/frame today).

## What does NOT change (so the change is bounded)
- The ring, pinned tables, OBSEL table choice, `ObjCellAlloc`, `ObjQueueLoads`, the vblank DMA budget, `ObjBuildOam`, `ObjLineRule`: the residency
  and OAM machinery is already native; only its KEY (pattern -> logical) and the frame-record format change.
- The build-time demand/capacity (SNES_PLAN section 12): resident/pinned/streamed split, per-frame new-cell counts. Same cells, native key.

## Order of work
1. obj_build.py: renumber to dense logical cells; emit expanded piece frame records; emit lists and PH_INIT as (logical, content id).
2. obj_sprites.s ObjPartLoop/ObjAheadParts: flat piece loop over the record; `OD_DIR` indexed by logical cell.
3. obj_cells.s ObjSelectProfile/ObjLoadList: logical-cell directory and lists.
4. obj2_dyn.s + native/sprites.s: effects address cells by logical index.
Each step built and proved by a Stage 0 run compared to the original (object tables by game frame, then the picture side-by-side).

## Open (decide from documents, not by trying)
- The SNES per-line limits (32 OBJ range-over, 34 tiles time-over) against ObjLineRule: whether the PPU's own drop order (rearmost first) equals the
  original's, so ObjLineRule can go (fullsnes / SNES dev manual).

## Observation, not chased yet (Jeff's order: write to spec first)
- The SPR_* fade family (SprFadeCell + SprFadeIdx16): investigated (NOTES_sprites.md). It is not a fault: StepStageEndingFade runs it from the stage-start card
  effect (about 6 seconds of game frames, up to 8 SprFadeCell calls per frame). The cost was per-byte generic indexing (about 37k SA-1 clocks a call,
  150-300 clocks a byte operation: every instruction fetch and variable access is BW-RAM/ROM). Done: SprFadeCell works on the cell's 16-bit lane words
  (SprFadeWordOps), SprFadeIdx16 is gone: about 6k a call (measured r7 f03-f05: 240 calls, 1.44M clocks).
