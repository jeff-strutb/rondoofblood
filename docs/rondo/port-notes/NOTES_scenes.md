# NOTES_scenes.md (scenes agent; resume file)

Area: every non-stage screen (Konami logo, prologue, opening cutscene, title, file menu, name entry, save, continue, stage intros, story scenes, tally, game over,
ending/credits, attract). Owned: snes/engine/scenepic*.s, menu_*.s, tally*.s, snes/native/scenes.s, story.s, tools/snes/native/{story,scenes}.py, menu/scene generators.

## Tools I made (all under build/snes/scn/, not in git)
- run.sh SCRIPT OUTDIR      snesbox on build/snes/rondo.sfc (cwd = worktree root; paths root-relative or absolute). prun.sh = the PCE original (measure binary, pinned mednafen core).
- sheet.py OUT.png a.ppm b.ppm ...   contact sheet (4 per row; PCE frames are 256x243, picture = rows 3..227, SNES 256x224).
- crop.py, pair.py, align.py (DTW alignment of two shot sequences by coarse signature), oam.py (OAM entries of a snesbox dump), tr.py (SA-1 PC histogram by symbol).
- Baseline runs: pl/ (PCE, shot every 90 frames from the title RUN) vs sl/ (SNES, same), n_p/n_s (new-game script from tools/snes/scripts/pce/_newgame.txt), g_p/g_s.
- PCE per-frame mode/tick: parse OUT/demand.bin (record: frame u32, tick u8, mode u8 ...; fixed part 91 bytes + nsat*8 + nhash*8).

## Evidence so far (2026-12-05)
- Power-on -> Konami -> prologue -> opening cutscene -> title -> RUN -> file menu -> NAME ENTRY -> new game -> map/carriage cutscene -> Stage 0: all reached from power-on in snesbox.
- Mode timeline (zGameMode, zFrameTick via dumps): PCE mode 2 (title+opening) 901..8328 (7427 frames), mode 3 8328..11929 (3601), mode 8 274 frames.
  SNES: mode 2 760..8680 (7920), mode 3 8680..13120 (4440), mode 8 from 13120.  => SNES +493 and +839 frames (script ticks are the same; the SNES loses frames to loads).
- Root cause of the largest slip (630 frames, black screen): world 1's credit scroll starts list $18 + (tick & 3) every frame (src/rondo/menu/ending.c:1965,
  EndingCreditScrollStart). story.py had them as separate sets (each their own "untraced" screen), so every frame reloaded a set with the screen off
  (set 23/24/25 thrash: 4 video frames per game tick). Fix: story.py WORLDS[1] extra CYCLE (0x18..0x1B) over list 0E's screen => one set (716 slots, mode 1), delta units of ~316
  cells; SMALL_COST rule so a unit that costs <= 2400 queue units goes with the screen on (was: only <= 192 cells).

## Credit scroll stall: state at end of this session (2026-12-05)
- Dumps r12 (frames 12401-12412): the screen is black for the whole credit scroll (all shots black). EngBlankAck 1 and EngDisplayWant $80 in every frame, zVdcCrLo $C8 (display on wanted),
  zDisplayDelay 0. One unit (stUnit 21-24 = lists $18-$1B) is drawn per tick and a tick lasts 3 video frames. The trace (r10/tr3.sa1) shows every draw in StDrawUnit going
  StScreenOff -> StSend -> StBulkAdd (bulk queue, screen off), never StLoadSet (set is in VRAM, stSetP1 stays 20).
- Not yet established which of the three causes sends it to the bulk path: (1) EngBlankAck already 1 at entry (line 380), (2) queue 0 refusing a record (the unit is ~20 records,
  ~1,850 units, against EngBudget 2,393 minus what sprites/palettes spent before the draw in the same tick), (3) the flags byte (it is 0).
  Next step: log stMode on entry/after StSend (one-line instrumentation into a scratch BW-RAM byte) for 12 ticks, then fix once.
- If (2): the cycle cannot go through queue 0 with the screen on; the native form is four prebuilt map screens (list $18..$1B) switched by BG1SC each frame (VRAM: 4 x 8 KB maps +
  716 slots x 32 B = about 55 KB), which needs a per-frame BG1SC hook in the raster/video setup (bg_raster is another agent's file: ask the lead).
- MsuFetch in StoryPaletteLoad/StMarkRun every frame: still to find (the nearest-symbol attribution in the trace is not proof).

## Update (2026-12-05, later): bulk-path trigger FIXED, black credits/opening fixed, residual stalls explained
- Instrumentation (since removed): StDrawUnit entry saw EngBlankAck 1 and EngDisplayWant 0 on every tick. Cause: FrameVideoSetup runs at the start of the SA-1 frame and has already asked for
  the display (want bit 7 clear); the blank applied at the last NMI is the previous frame's forced blank, so Ack is still 1 until this frame's NMI. story.s/scenes.s treated Ack = 1 as
  "the screen is off already" => bulk path + WaitVblankDisplayOff every tick => the display never came on (black credits/opening, 3 frames a tick). Fix (story.s StDrawUnit, scenes.s the
  same test): the unit goes through queue 0 unless Ack = 1 AND EngDisplayWant bit 7 is set. After it: the opening cutscene pictures show (shots 10300+, 11800+ of build/snes/scn/r15).
- MsuFetch in the palette effect: not there. Effect run lists are .word data in the generated story_top.inc (code segment, ROM); the trace's "MsuFetch" was the nearest symbol of the bulk
  records. Nothing to move.
- Timeline (state run r17, every frame): mode 2 743..8662 (7920 frames, 780 with no tick advance), mode 3 8663..12495 (3833 frames, 374 without a tick advance => 3459 progressing),
  mode 8 from 12496. PCE: mode 2 7427, mode 3 3601. Before the fix mode 3 was 4440.
- The remaining stalls are loads: 5-6 frames per scene set, and one of 110 frames at 8665 (mode 3 start). The 110-frame one is the S-CPU main loop being inside SpcService (sound agent,
  snes/sound/spc/apu.s) loading a voice set from the MSU (SB_SRC = 1, SB_PTR advancing in the dumps r19) while BulkRun (4 fill records pending, EngBulkBusy 1, Ack 1) waits for the next
  main-loop pass. Fix belongs to the sound agent: SpcService must give the main loop back (time-sliced voice load). Not edited.
- File menu / name entry / new game vs PCE (n_s2 vs n_p, same script): name entry, letter grid, name accepted, file menu with statues, game start, continue, stage 0 intro: same layout.
  Differences seen: (1) n02 the PCE name field shows the typed glyph in the first slot, SNES not; (2) n06 map-room picture: hand black on SNES (palette: colours agent) and the map
  paper darker; (3) n07 SNES shows no Richter close-up/cart sprite parts (sprites agent: scene profiles/ObjLoadList, SprSlotOf not landed in their tree); (4) n08 is a different instant.
- Blocked on others (cannot be done in my files until they land): scene text/letters/banners via SprSlotOf (sprites agent says it edits menu_scene.s/menu_continue.s itself);
  every colour call (colours agent); VDC CR shadow (zVdcCrLo, zDisplayDelay: 28 uses in bg_raster_main.s, kernel_sa1_start.s, stage code) is the raster layer's and stage logic's.

## RESUME STATE (clean stop, 2026-12-05)
- Build: `python3 tools/snes/build.py --game` passes (EXIT 0, log build/snes/scn/b2.log). Cold-boot script n_snes.txt (from title.state made at frame 7900) reaches file menu -> name entry -> new game -> carriage -> graveyard (shots n_s3).
- The VDC CR shadow rename (zVdcCrLo -> zLayers; drop VdcCrShadow/zVdcCrHi, bits 3 and 2) was started and REVERTED (git checkout of bg_raster_main.s, kernel_sa1_start.s, fullmap.py, full.map).
  To redo: the names come from asm/rondo/include/ram.inc via tools/snes/logic/fullmap.py (S.ram_names()); a rename must be made in the name source (an alias applied where S.ram_names() is read) so that
  every consumer (full.map generator, the map parser line 'base = names[...]') sees zLayers. Uses: bg_raster_main.s (about 20: and/ora #$BF/#$40 = sprites bit, bit 7 = BG), kernel_sa1_start.s (3).
  Bits 3 and 2 are written but never read: removable. zDisplayDelay is game state used by stage code (stage_*.s, game_mode.s:281, bg_map_core.s:2215).
- Edits kept: story.s/scenes.s display test (queue 0 unless Ack=1 and EngDisplayWant bit 7), story.py CYCLE + SMALL_COST.
- Open: SpcService stall (sound agent), SprSlotOf text (sprites agent), colours (colours agent), BiosExGetfnt build-time glyph table, verification of remaining screens, VDC shadow removal.
