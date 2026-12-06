# Stage-logic notes (agent: game logic, snes/game/*.s)

## Evidence: what is not native code (build 2026-12-05, `python3 tools/snes/build.py --game`)
- build/snes/unresolved.txt lists 17 halt placeholders: ContinueRowStep152D, ContinueStart152D, ProbeTile152D, StageOpeningCopyRow152D,
  StageOverlayFrame152D, StageOverlayWindow_{321,36C,5EB,626,74E,79D,8EC,94D,DAF}, StageUnpackList152D, TallyCell152D, TallyReveal152D.
  Their only callers are census files (stage_b_census.s, stage_census.s, stage_c_census.s, stage_programs_census_*.s), whose routines are
  `@unreachable` (ISSUES.md item 6). Not reached in play; not run in any comparison below.
- The 375 names of build/snes/game/unresolved.txt (game-only link) are "hardware halves" (snes/game/hw/*.txt) that the engine files define
  (ErodePattern*, DissolveStep*, MaskVramRowsRandom*, ClearStageBitRows*, CopyTileBlockToVram*, Tally*, Raster*, Vce*, LoadPackedPalette*, Map*Bank*).
  They are owned by the engine agents (sprites/lists/colours/rooms/scenes/sound). Colour calls (effect_slots*.s, ending.s): colours agent (lead's ruling).
- Game logic is converted from the original's asm routine by routine (headers `@original`), proved per routine by tools/snes/logic/prove.py.

## Whole-ROM comparison harness (new, mine): tools/snes/logic/stagecmp/
- stagecmp.py: PCE film (tools/snes/measure `film on`) vs the ROM on sbx.c (snesbox + `snap`/`snap0`/`poke`), per game frame, every byte of state.map.
- Game frame = EngSa1Frames; a state is read where the SA-1 is idle (EngFrameDone). Pad of a frame = tape line of the run whose blank starts it
  (measured: 1 run frame -> same run; 2 run frame -> its first run). Counters (zFrameTick, zRandom0..3, zFrameCount) poked at the sync.
- Stage entry: new game -> Stage 0 -> hold RIGHT until the lives run out -> continue screen (mode 7) -> zStage poked -> I; the SNES side starts from a
  savestate made at the continue screen (work/cont.state; valid for the ROM it was made with only).

## Results so far
- Stage 0, 1,500 game frames from the first play frame (seeded directed pad, seed 11): 6,686 bytes compared per frame; all equal except
  names listed in KNOWN (video-chip shadows, vblank count), zHitSlot / zRichterObject / zProduct0 / zMultiplierLo (scratch left by different
  last callers; constant from frame 0), OBJ_WORK_I[87] / OBJ_WORK_J[87] ($36C7 / $371F: the original's saved MPR5 / MPR6, bank mapping, not state on the SNES),
  OBJ_HURT_TIMER one frame (frame 1), StageMaskBuffer from frame 836 (647 frames; the fade mask the effect routines fill).
- The SNES runs Stage 0's start at about 1500 game frames / 2790 video frames (late frames; sprites agent's area, ISSUES.md item 12).

## Resume state (stopped at the lead's request, 2026-12-05)
- No source in snes/game or snes/engine was edited by me. build/snes/rondo.sfc (checksum 080E, built at the start of the session from this worktree) boots from power-on to
  Stage 0 in snesbox with the new-game presses (work/newgame.txt; shots s_end = Stage 0 play, no halt).
- Mine (new, untracked): tools/snes/logic/stagecmp/{stagecmp.py, sbx.c, nav_newgame.txt, cmp_*.txt/json}, NOTES_stages.md, work/ (scratch; build_game.log).
- Built tool: `cc -O2 -I tools/toolchains/src/bsnes/bsnes/target-libretro -o work/sbx tools/snes/logic/stagecmp/sbx.c` (stagecmp.py does it).
- In flight when stopped: `python3 -I tools/snes/logic/stagecmp/stagecmp.py tools/snes/logic/stagecmp/cmp_cont.json` (Stage 0 from its first frame to the
  continue screen, ~13,600 game frames, 4+ SNES passes of ~2.5 minutes each, prints only at the end). It writes work/cont.state (savestate at the continue
  screen) and work/cont.json; neither exists yet. Then run `cmp_02.json` ... `cmp_10.json` (kind "stage": PCE script = same path + stage poke + continue; SNES from
  work/cont.state, stage poked after the frame the film shows). The stage-from-continue path (pce_script_cont, snes_compare loaded mode) has NOT been run once.
  The first attempt (poking zGameMode=4 straight from Stage 0) hangs the original in mode 4 (it waits for zModeDone); that path was removed.
- The savestate is valid only for the ROM it was made with: redo cmp_cont after any rebuild.
- Remove work/ and build_game.log before integrating (scratch; work/ holds ~GBs of snapshots).
