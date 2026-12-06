# NOTES_colours (agent: colours; worktree rondo-wt/colours)

Resume point for a restart. Newest at the bottom.

## Decisions (2026-12-05)
- One slot model: CGRAM 0-255 = EngCgram; BG pixel = entry; OBJ palette p pixel j = entry 128+16p+j. docs/INTERFACE_colours.md is the contract (written first hour).
- Layout unit = whole stage (`S`) when the stage's union of background entries leaves its sprite reserve (Rneed: 4, 5 for 04 05 0B 88 89 8A, 6 for 83), else one unit per
  distinct room set (stages 02 04 07 0E). tools/snes/native/colours_alloc.py (plan/allocate/room_entry_sets); colours.py makes the data per unit.
- Measured inputs: tools/snes/native/colours_measure.py -> build/snes/native/colours/room_entries.json (room sets per stage); colours_sprmeasure.py (sprite palettes per stage
  from the recorded runs: P seen 10-16, stage-fixed bins 7-13, per frame merged up to 11, distinct colours in one frame 50-76).
- Engine: bg_pal_core.s StSelect reads ColStageTab (ptr3 `_Units`, ptr3 `_UnitOf`); StRoomSync (in StEnter) follows the game's room (zField82/83) -> ColourRoomEnter -> StUnitTake.
  rooms.s was NOT edited (the permission system refused the edit): no call is needed from it.

## Done
- INTERFACE doc, allocator, per-unit data (colours.py), unit selection in bg_pal_core.s.

## Not done / open (see the final report)
- Sprite part of the allocator (needs per-unit sprite demand from the sprites builder), scenes' palettes (still original-number maps), removal of PalPut/BgMapPut/ColourGet
  layer (still used by the scene/menu/ending paths), master brightness fades, ISSUES item 9 verification.

## 2026-12-05 evening
- Build (checksum FA3B) passes with units. bsnes checks (colours_probe.py / colours_check.py, ROM from power-on to the file menu, state written by snesbox exchange):
  stage 0 list $84 colour 0 ramp = original's loads at 4-frame steps, matches PCE samples (002 005 097 15F 1FF, phase t=11/12); lists $84 $85 $82 all CGRAM entries equal to the disc's loads.
  stage 02 (15 room units) room 0,0 (unit u0) lists $80 $81 $82: 136/136, 136/136, 110/110 entries equal.
- Not reached: stage play from power on (menu route unreliable), so the lightning is not seen in a real play; no picture side-by-side made (no picture claim).

## Run-to-run mismatch: root cause (2026-12-05)
Evidence: (a) 3 sequential runs of stage 02 room 0,8 list $80, 40 frames, fresh output directories: CGRAM identical in all 256 entries on every frame (the emulator and ROM are deterministic).
(b) Two colours_check.py runs started at the same time (rooms 0,8 and 0,1) both wrote to build/snes/crun/check: one died with FileNotFoundError on f000.video, the other read the
other run's dumps and reported 10 of 103 entries equal. The earlier "30/132 at 9 frames" came from checks that I had started in overlapping background jobs. (c) After giving each
run its own directory (check_<pid>) the same concurrent pair gives 132/132 and 103/103. Cause: a harness race on a shared output directory, not the ROM. Fixed in colours_check.py.

## Option (b) work, 2026-12-05
Done: docs/INTERFACE_colours.md section 6 (scene/menu/title/ending/old-card colours named by CGRAM entry, no P->q table at run time).
Not done (size, measured): the call sites to convert are assembled into the ROM today: snes/game/effect_slots_census.s (4800 lines), effect_slots_census_b.s (1625), effect_slots_b.s (1610),
ending.s (2257), plus scenes.s ScInstall/ScSetPal, story.s, menu_defs.inc mvPalMap, and the definitions in bg_pal_core.s (2863 lines). ColourSet/LoadPackedPalette operands are original colour
numbers computed at run time inside the original's loops, so each routine needs its own per-stage entry table; this has not been started. Kinds 3/6/7, master-brightness fades, PCE frame traces
and side-by-side pictures: not started.

## Family 1: effect_slots_b.s (2026-12-05) -- removed, build passes
Evidence it was dead: no symbol of it is referenced outside it (every EffectFade/EffectColour<sector> name; scan of snes/game, snes/engine, snes/native), the stage script table
(stage_script_slots.s) dispatches kind 2/4 to StageEffectFade/StageEffectColour, and the ROM links without it: `python3 tools/snes/build.py --game` -> 750 files (was 751), the same 17 halt
names, checksum 7999. File moved to snes/attic/effect_slots_b.s. The 29 ColourSet calls in it are gone from the ROM.
## What remains of the layer, by live entry point (measured by the same scan)
- effect_slots_census.s: live names EffectStep{0441,0651,1231,1845,1A31,1AA0,1B91,1C2F,1CF1,1DDA,25F7} (the table in bg_pal_core.s FrameEffectStep: one overlay program per scene overlay, contexts 2-16),
  EffectShade25F7 / EffectVceSave25F7 / EffectVceRestore25F7 (stage kinds 3, 6, 7), SetOverlayEffectCells. The other ~85 exports are copies reached only through these.
- effect_slots_census_b.s: EffectStep00C5/14E1/1531 via the same table, EffectFlash0111 (ending), RunListChannels*.
- ending.s: EndingEffectEntry/Fade/List.
These read colour numbers from the overlay cells (tools/snes/logic/overlaycells.py copies the disc's lists) and map them at run time. Converting them needs, per overlay context, the colour
number -> CGRAM entry map of the scene set live while that overlay's program runs (BG: ScSetPal's P->q, entry 16q+i; sprites: the OBJ palette of the sprites builder) baked into the cells.

## Family 2: effect_slots_census.s (4800 lines) removed (2026-12-05), build passes, colours_check re-run equal
Evidence: (a) the disc's own scene table (OvlSceneTable in kernel_sa1_frame.s, the replay of every scene's op list) lists as bank-$6C video overlays only 224F 00C5 0111 23FA 20C0 1E65 0251 0511 05C1 0721 07D1 0881 0931 09E1 0A91
0B41 0BF1 0CA1 0D51 0E01 0F61 1011 10C1 1171 12D1 13F1 1611 16C1 18D1 267F 2707 25D7; the census file's sectors (0441 0651 1231 1845 1A31 1AA0 1B91 1C2F 1CF1 1DDA 25F7) are in none of them; every routine in
the file carried "Unreachable: no read the game makes loads this sector". (b) Only five of its names were referenced outside it: kinds 3/6/7 of the stage table, the kind 5 call of slot 3, ClearEffectSlot25F7
and SetOverlayEffectCells. Changes: stage_script_slots.s (kinds 3, 6, 7 -> StageEffectNone, which gives the slot back: no stage play starts them, writers.py; RunScriptSlot3Flash -> StageEffectFlash; local ClearScriptSlot),
bg_pal_core.s (contexts 6-16 removed from BgPalSteps/BgPalSectors), kernel_sa1_frame.s (OverlaySync calls SetOverlayEffectCellsB only), overlay_windows.s (the 11 dead W1_ rows removed),
file moved to snes/attic. build: 749 files, the same 17 halt names, checksum 5494. colours_check: stage 0 lists $84 $85 $82 16/16 equal; stage 02 room 0,2 lists $80 $82 152/152 and 121/121.
Kinds 3, 6, 7 are therefore DONE for stages (nothing to convert: not started in stage play). Menus/ending kinds 6/7 are in census_b (0111), see below.
## What is left, measured
- overlaycells.py: of the 5 live census_b overlays only 00C5 (title) and 0111 (ending) have effect cells (14E1, 1531, 1551 have no pointer cells: their effect steps have no data). 00C5: 16 lists, 10 fades,
  5 shades, 7 colours, addresses BG palettes 0-14 and sprite palettes; 0111: 27 lists, 1 fade, 1 shade, 1 colour. Plus ending.s's EndingEffect* (EndingEffectEntry/Fade/List).
- Their colour numbers are meaningful only through the scene's palette map (BgPalMapOn mode 2: ScSetPal row of the live set, set by ScInstall at run time; menu: BgPalMenuPal). The title and the ending's scenes
  use several sets inside one overlay, so the build-time form is one cell table per (overlay, set) with a unit chosen at run time by the live set - the same device as room units. That is a structural choice
  (who selects: ScInstall in scenes.s, owned by the scenes agent's file but a colour call) and the sprite colours (numbers >= $100) need the sprites builder's OBJ map. Not started; needs Jeff's decision (CLAUDE.md architecture rule).

## RESUME STATE (stopping point, 2026-12-05)
Wired and verified: families 1 and 2 above (effect_slots_b.s and effect_slots_census.s moved to snes/attic), kinds 3/6/7 in stage play, harness race fix.
In flight but NOT wired (nothing calls it; the build does not run it):
- tools/snes/native/colours_scene.py (new): per-scene-set colour units for overlay 00C5 (title, menus, map scenes) from ScSetPal rows of build/snes/native/scenes/sctab.inc, reusing colours.StageData
  (kinds 1, 4, 5) plus own kind 2 (fade cells 0-$7F), kind 3 (shade lists), K5C (flash colours), K1High empty. Not yet run, never tested. It needs: (a) colours.main() to call scene_data(colours, Emit, out) and write
  index.inc's ColSceneUnits/ColSceneExtra pointers; (b) stub snes/engine/native_col_scene.s + DATA_RE entry in gamebuild.py; (c) native_colours job depends on native_scenes (sctab.inc) in gamebuild.py;
  (d) engine in bg_pal_core.s: BgPalScene flag + ColourSceneSet(A=set) (copies Units[set] 16 bytes into BgPalStData, Extra[set] into a new 16-byte var, BgPalMapOn = 4), StEnter skips StSelect/StRoomSync when
  BgPalScene, StageEffectFade skips its `bcc @out` and indexes (n & $7F) in scene mode, new shade handler (K3, ColourShadeRuns, sprite runs shaded per colour), flash colours from K5C, kinds 6/7 -> ColourSaveAll/
  RestoreAll; BgPalSteps context 2 -> RunScriptSlotsByPause; ScInstall (scenes.s) calls ColourSceneSet instead of BgPalMapPalettes; 00C5 removed from census_b's `; @cells effects` line.
  Design facts measured: title lists n < $80: 16 (negative-number table at $8A84 is not lists); fades 10 lists (cell $9444), shades 5 ($9458), colours 7 (cell $9428), flash palettes at $8753, flash colours at $86D3 (64 words);
  list loads include bulk loads (0,256) and sprites (256..): sprite parts stay on ObjPalWork until the sprites interface exists.
- tools/snes/native/colours.py: StageData.fade_body (factored out of kind2, same output) and kind5 reads mem.flash_at (default $8692, same output).
Not started: ending (0111, ending.s EndingEffect*, story.s), menu BgPalMenuOn path, deleting PalPut/BgMapPut/ColourGet/ColourSet/LoadPackedPalette*/BgPalMapPalettes/ScSetPal, master-brightness fades, PCE
frame-by-frame and side-by-side checks.
