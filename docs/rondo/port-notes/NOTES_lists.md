# NOTES_lists (lists + background map; this worktree, 2026-12-05)

## What is done (assembled and linked: `python3 tools/snes/build.py --game` OK; build/snes/unresolved.txt = baseline 17 names + `AndVramData__L` - minus `StageOpeningCopyRow152D__L`)
- bg_map_core.s / vlist_run.s rewritten native-only (no BgmXlat, no PCE list pointers, no run-time address classing, no PCE-form TerrainMap copy; TerrainMap holds the
  game's own collision words beside the SNES display map). Deleted: vlist_i000.s, vlist_top.s, bg_map_blk_00..23.s, bg_map_dir.s, tools/snes/engine/bg_map_data.py
  (+ the vlist_build / bg_map_data steps in tools/snes/logic/gamebuild.py).
- Site images (bg_map_site.s + lists.py): every map write the game's objects made with PCE words is now a build-time table in the room's list record (format_lists.md 6).
- Callers rerouted: calls_b45.s (4 column routines: A = SITE_COL*_P), calls_b41.s (DrawColumnWhenReady161E), front_end_copies.s + bg_load_alias.s (VramListFromIndex ->
  VlRunList), tile_script.s (interpreter removed; DrawTileScript -> RoomRunScript), stage_tick.s / stage_gauge.s / map_draw.s (dead address setters removed),
  stage_census.s, stage_b_census.s, stage_c_census.s, stage_programs_census_b/c.s: health bar / gauge pairs -> SprHealth* / SprGauge*, the opening/ending fades ->
  SprFadeCell (as stage_ending.s), ClearStageBitRowsFour* -> SprDeathRows4; deleted list_channels_census.s, vram_vectors.s, SceneVec8006_0111 and window rows W2_2/3/37/39.
- Fixes found by the build: LDX/LDY/STX/STY have no long form (bg_map_site.s uses macros LDXF etc. that keep A); stage_tick.s lost its StepStageFrameLongLimits @disc with the removed
  routine (restored).

## Evidence (bsnes via tools/snes/snesbox; ROM build/snes/rondo.sfc of this tree; scripts and outputs in build/snes/lists/)
- Power-on to Stage 0: `ng/s.txt` (the 31,354-frame newgame script, the shots u01..u50): the game reaches Stage 0 and plays it (carriage, Death), health bar drawn (red, full then
  taking hits), "STAGE 0 PROLOGUE" text. Contact sheets build/snes/lists/ng/sheet1.png, sheet2.png.
- PCE side: build/snes/lists/pce0 (harness run, h01..h30). Side by side build/snes/lists/cmp2.png (top PCE h25 h26 h27, bottom SNES u20 u22 u23): the stage 0 background (sky,
  trees, grass), carriage, health bar and HUD box look the same. Differences seen, all listed: the two runs are not frame-aligned (PROLOGUE text and Death's scythe at other
  places); the HUD counter reads "1U" on the PCE and "1O/10" on the SNES; the PCE frame has black rows below the grass and so does the SNES. No pixel comparison was made.
- Build-time check: `site_spec` per stage: 8 {BLOCK}, 9 {column tables}, 0E {COLTILE, HIT}, 4 {SWING}, 17 and 86 {SOUND}; no word without a tile slot.

## State at the stop (2026-12-05, lead asked for a clean stop)
- `python3 tools/snes/build.py --game` passes (log build/logs/build_t3.log); unresolved.txt is the baseline minus StageOpeningCopyRow152D__L and TallyCell152D__L, nothing new.
- ROM boots power-on to Stage 0 in snesbox with no halt (build/snes/lists/b3/s.txt, shots u01 intro, u10, u20 "STAGE 0 PROLOGUE" + carriage, health bar). Only this was run.
- Done since the first report (assembled, boot-checked only; the tally board, banner, stage-clear bar flash and 152D tally copies were NOT exercised at run time):
  native tally board cells (tally_draw.s), banner (tally_banner.s + TallyBannerKeys), ClearVramBlocks12CF by board cell, StageBarErase3CD by slot, 152D bar flash, TallyHealth/Hearts152D
  written, TallyCell3CD/031F and the reveal tails -> tally_draw.s, SetVramAddresses / SetVramWriteAddress12CF / MariaCopyVramWord / VDC Select* stubs / StageDigitAddress* deleted,
  ListStageProf and lists.stage_items dropped (rooms.py edit, flag to lead), two dead StageEndingFadeRows tables removed.
- Tried and reverted: deleting ListChannelVramCopy (broke the name-entry screen; see INTERFACE_lists.md section 4).
## NOT verified
Stages 4, 8, 9, 0E, 86, 7 (water), doors, gates, bosses, continue, file-screen waves, stage clear tally/banner: not run. Stage 8 reached by poking zStage ($3081) from a mid-Stage-0
state showed an EMPTY BG1 map (root cause not found: harness artefact vs defect undecided). The continue screen was not reached in the SNES (after the last life the game goes to the
name-entry/file screen). The HUD "1U" vs "10": zoomed crops show "10" on both (the "1U" was a downscale artefact).
## Resume
Regenerate states with ng/s.txt (about 5 min, states die on every rebuild); find the SNES route to stage load (PCE: poke 2081, press I on the continue screen, poke 2082=01 after 40 frames);
check the stage-8 empty map first (d1 dumps in build/snes/lists/t8); then each stage vs a fresh PCE run with a pixel diff. Analyse why ListChannelVramCopy is needed before deleting it.
