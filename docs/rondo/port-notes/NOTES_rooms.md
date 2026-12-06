# NOTES_rooms (rooms agent)

## State found at start (2026-12-05)
- The worktree was cut from the main working tree: native rooms are already the stage path. `tools/snes/native/rooms.py` + `snes/native/rooms.s` +
  `snes/engine/native_{rod,rom,ri}NNN.s` stubs exist; bg_load_room.s's BgLoadRoom calls RoomFind under `.if MODE3`.
- room_m3.s, vram_mirror.s, vlist_m3.s, scene_banks.s, scene_pool.s and bg_map_blk_24..108 are already in snes/attic (not linked).
- `python3 tools/snes/build.py --game` builds clean here (checksum 080E, native_rooms 187 s).
- Remaining old pieces: `.if MODE3 / .if !MODE3` branches in bg_load_room.s, bgfx_core.s (MODE3 stubs; the old variants), others' files (bg_map_core, bg_pal_core,
  vlist_run, obj_*), engine.inc `MODE3 = 1` switch.

## Harness
- snesbox: build/snes/tools/snesbox --core tools/toolchains/bsnes/bsnes_libretro.dylib --rom R --script S --out D (script language in its header).
- Runs live in build/rooms_run/<name>/ (ROM + msu copied beside the script; pcm symlinked).
- `exchange` with a flag byte that already reads 0 = a poke between frames (writes blocks, runs no frame, reads back).

## Log
- 2026-12-05 harness findings: (1) gamegen.py target() fix (shared file): VramRuns pointers were resolved into another stage's region; stages 04 06 07 08 0B 10 had blank/hung level maps. (2) roomverify: stage-0 base state tools/snes/native/mkbase.py; ModeDead poke; step poked at frame 37 (mode 4 = frames 34-37, StageStart builds StageVramBuffer at frame ~42). Bug found: SETTLE (62) replaced the 37 wait before the step poke, so every step>=1 run built the step-0 level map (evidence: StageVramBuffer 0102.. vs PCE 08090a0b); fixed (first_wait), summary4 invalid for step>=1 rooms, rerun in build/rooms_run/verify_all.txt.
- Stage 0A stays in mode 7/5 after the ModeDead poke (not analysed). Other agent's snesbox (cwd rondo-wt/sprites) is not mine.

## Status at hand-off (2026-12-05, build checksum 0CF0)
Harness: tools/snes/native/{mkbase,roomverify,roomsummary,cellcheck,cgcheck,ramvars,hangwhere,terraincmp,sidebyside}. mkbase.py -> build/rooms_run/boot/play0.state (rerun after every build);
roomverify.py [--out ABS_DIR] (ROOMS_SETTLE=N frames after a door change, default 62); roomsummary.py (ROOMS_VERIFY=dir).
Results (107 original room dumps, character 0): summaries build/rooms_run/summary6.txt (62 frames after door), summary_late.txt (300 frames).
- Picture identical to the original (0 differing pixels outside sprite boxes / HUD rows): 0C_0_00, 04_1_0B, 04_2_01, 08_1_04, 08_1_05, 08_2_02, 0B_3_06, 0B_5_07, 08_1_01; within 0.5%: 04_0_00 (11 px), 08_3_12 (3 px), 08_1_03, 08_1_07, ...
  (20 rooms within 0.5% in summary6). Collision table (TerrainMap) equals the original's tile map in all those.
- Not matching, causes found by evidence:
  * Stages 0A and 07: the port halts (BRK) in stage logic, not rooms: 0A "StepVerticalScrollTableWork caller 8C:0002", 07 "StageModeStepS026D caller 91:36D1". Stages/logic agent.
  * Stage 04 rooms entered by door (04_2_0C..): the room's CGRAM image equals the original's; at +362 frames 28 background entries in the sprite groups (CGRAM 160, 241-249 ..) hold other
    colours: the sprite palette code writes OBJ palettes the room's colours occupy (BgrObjRes / colours Layout.obj_palettes not honoured in this tree). Sprites/colours agents.
  * Rooms where camera/player differ at the capture (VARS lines, 06_*, 08_1_*, 0E_*, 02_*): the capture compares different scroll positions; not a room-data verdict. Needs a scroll-matched comparison
    (poke the camera, or compare the whole 64x64 map ring after both reach the same scroll) before any claim.
  * 62-frame captures after a door change are taken in the load transient (CGRAM mid-copy): cells 0/1408 at 62 frames, 96/1408 at 300 for 04_2_0C only because of the OBJ clobber above.
- Fixes made: gamegen.py target() (shared): VramRuns pointers resolved by region of the table's own image, exact-start before containing (stage 10 hung in ExpandStageVramRuns, stages 04 06 07 08 0B blank level maps).
  bg_load_room.s: all `.if MODE3/.else` and `.if !MODE3` removed (ROM byte-identical before/after, checksum 0CF0).
- NOT DONE: load stall (display off about 45 frames; MsuFetch 16 KB = 5.5 frames each for BGM_BLK and BGM_SET; plan: one sparse blob cgram+dir+used blocks, collision words fetched only on stage change with an invalidate when scenes reuse $40:8000);
  rooms.py still uses the stage-wide CGRAM union (stage_cgram), not colours_alloc per-room units (colours INTERFACE section 3: MUST use plan/allocate; needs colours' tree merged first);
  remaining old-path leftovers: bgfx_core.s variants, engine.inc MODE3 switch, RR_*/Bgr* fields, obsolete bg_load_* build data, MODE3_NOTES.txt/rooms.md/format_rooms.md not updated;
  effect rooms (water 02, wave 05, rows 07) and the region split (09 step1 entry3) not compared; character 1 not run; PCE dumps hold 107 rooms (not every room of the game).

## Resume state (lead's stop order, 2026-12-05)
Nothing in flight. Last build: `python3 tools/snes/build.py --game` EXIT 0, checksum 0CF0 (build/rooms_build5.log); ROM byte-identical to the one mkbase.py booted to Stage 0 (play0.state) and that ran stages 02-0E, 10 rooms with no halt except 07/0A (stage-logic BRKs, see above).
No background processes of mine remain. Resume with the NOT DONE list above, in order: scroll-matched room comparison, stall blob, colours_alloc per-room units, leftovers, docs.
