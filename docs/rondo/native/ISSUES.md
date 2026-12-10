# Native port: issues seen in Jeff's runs

Logged, not chased: the port is finished first (Jeff, 2026-12-02: "don't bug chase right now, just log there's issues and finish
the port"). Each entry: what was seen, the run's log, and what the log shows. Run logs are in `~/Library/Logs/Rondo/`, written
by a build with the development aids (BUILD.md).

## 2026-12-09, run rondo-20261209-195934: Shaft never appears and Richter disappears

Seen (Jeff, playing the macOS build by hand, at HEAD `b2dce380`, with a screenshot): in the fight with Shaft, after the four
earlier bosses he brings back are beaten, Shaft is meant to appear and fight. Instead Richter disappears and Shaft never shows. The
screenshot has the curtained hall with its two gold ledges at the right, the HUD (hearts 39, score 0071580, the axe), and neither
Richter nor Shaft. Not traced. Both recorded runs play the same as the original end to end, so this is a path or a state neither run
reaches (not yet checked which).

Log (`~/Library/Logs/Rondo/rondo-20261209-195934.log`, 5,619 lines): the last stage starts at update
75,853 (mode 05 sub-mode 00, then 05, then 01 at 76,048); the stage is in mode 05 sub-mode 01 to the log's end at update 84,181,
with Jeff's presses reaching the game. Faults, each "the game goes on" (system/fault.h):

- update ~78,350 (after the press at 78,350): `stage12_piece_vx` and `stage12_piece_vy`, index 13 where the table
  (`data/stage12_tables.c`, piece_speeds) has 8. A piece number past the original's table: the first thing to trace.
- update ~83,613: `sprite_frame`, frame 71, which the scene did not write.
- earlier, update ~17,263: `stage5s_boss_health_mark` index 3, bound 2, in an earlier stage.

Traced (2026-12-10, Jeff's live run `richter`, stage $0C from its keyframe at logic frame 99,603): four causes, each fixed (below,
"Fixed"): the drip's piece numbers past the port's table, the sequence after an extra life a frame late, the boss rush's scene
($5E) drawing Richter from tables the generator had not decoded in its context, and that scene's object code and lists not taken
up by the port. Stage $0C is now the same as the original in every traced field from its start to its end, Shaft's fight
included (12,434 logic frames). Not yet seen on screen by hand.

## 2026-12-09, Jeff's play: Richter falls through the bridge in stage 2

Seen (Jeff, playing the macOS build by hand, with a screenshot): at the drawbridge in stage 2 (zStage $04; the bridge of balls
on its chain over the water), the stage walks Richter onto the bridge and he falls through it, off the world, and dies; then it
goes on as if he walked off the bridge and died again, over and over, with him no longer on screen.

Traced (2026-12-09, both runs): the same fall, at richter's logic frame 27,623 and maria's 26,206, after the bridge comes down.
The bridge's terrain had been written to the wrong cells; fixed (below, "The bridge's terrain"). Both runs now cross it in step
with the original. Not yet seen on screen by hand.

## 2026-12-09, the recorded runs: the first differences found and fixed, in order

Each was the first logic frame that differed when it was found; after each fix both runs traced the same up to it or further.

1. **Richter falls at the room change (richter 19,514, stage 1).** The original's room change (StageClearedNextRoom 024D:513)
   sets zField8E bit 1 (keep the player where he walked to) and, for raster effects $0E and $0F, calls SetUpStageScrollTwice
   (050E:0FB), which keeps zField8E on the stack across its first two loads of the entry, so only the last load takes the bit.
   The port's reload took the bit on its first load, so the last one put Richter at the entry's start ($20, $9A), in the air.
   `system/stage_start.c` now has one set-up for InitStage and SetUpStageScrollTwice, with the flags kept across the first two
   loads, the first set-up run and the second only when the effect has one.
2. **The wave counter in the cleared stage (richter 16,596, seen at 20,148).** StageClearedByKind (024D:400) counts zWaveCounter
   once a logic frame; the port counted it again each time a waiting way out was entered again, two ahead after the walk out,
   and stage 1's drip (kind $9E, by the counter) came a frame wrong. `system/stage_flow.c` counts it once a logic frame.
3. **Opposite directions in the inputs (maria 17,289, richter 26,112).** The input, not the port: the runs' core (Beetle PCE,
   pce_up_down_allowed off by default) clears Left and Right, or Up and Down, held together before the game reads them, and
   `rondoplay trace` stored the libretro buttons before that. It now stores the pad the game read (BiosPadState, $2228, at
   69:4246), and the inputs and manifest were made again (`runs.py traces --update`): 295 of richter's pads and 865 of maria's
   changed, none with opposite directions left, and the original's traced values are the same in every frame. The port's
   `system/pad.c` also clears opposite directions, as a pad does, for keys or a stick that can hold both.
4. **The bridge chain's kept Y (both runs, stage $04, richter 27,496).** Kind $39 keeps a link's Y in its Y speed's high byte
   (SwingSlotChain07DF, ShakeAnchorOrSag07DF), a traced field; the port kept it in a field of its own. It now uses the byte.
5. **The bridge's last draw (richter 27,561 and 27,623).** Two things in SwingSlotChain07DF's end: its strip loop leaves X at
   $20, so the object loop goes on from slot $21 and runs $21 and $22 again that frame (`object/loop.c` objects_loop_left_at);
   and the strips' terrain goes to ring column 44, which the section's map holds more than once, so with no writer's place the
   port wrote the first such cells (a `cell_in_box` fault), not the bridge's, and Richter fell through. The write now takes the
   anchor's place.
6. **The chain segments break too soon (richter 28,657).** Kind $35's own state was laid out with 16-bit fields, so its radius
   overlapped byte 10, the hit tests' attack power (OBJ_WORK_N), and the swing counted that out and turned the segment to debris.
   `object/stage4_h_own.h` now keeps each byte at the original's column.

**Now (2026-12-09): both runs the same as the original in every traced field, end to end** (richter 188,763 logic frames,
maria 152,631), with the terrain ring's proven wraps given in the test mode (DEPARTURES.md, "The terrain ring"). The fixes after
the six above are under "Fixed".

## 2026-12-09, the recorded runs through the port's trace mode

The recorded runs fed to the port by logic frame (`RONDO_TRACE_INPUT`, system/dev_trace.c) and compared with
`runs.py compare` (docs/rondo/VERIFY.md section 5).

**The file menu's one-frame lag (fixed: it was the input, not the port).** Jeff, watching the richter run on screen: timing
gets off; at the dragon boss Richter's axes hit in the original and miss in the port, so the run's inputs go on as if the boss
were beaten. The trace's first difference was logic frame 7,289 in the file menu (mode 04): the original moved the cursor pair
and took its extra random steps a frame before the port. The original's replay (rondoplay's frame log and RAM at each frame
start) shows it took the I press in logic frame 7,288, whose pad in `richter.input` was 0: the core's video frame had ended
between FrameInterrupt's start (69:418B, where `rondoplay trace` took the pad) and its call of the BIOS's pad read (69:4243),
so the game read the next video frame's pad. `rondoplay trace` now takes the pad as that read returns (69:4246); the inputs
and the manifest were made again (`runs.py traces --update`): 1,525 of richter's logic frames and 4,798 of maria's have a
different pad, and the original's traced values are the same in every frame.

The first differences after this were richter's logic frame 19,514 and maria's 17,289, both in stage 1; they and those after
them are in the entry above.

## 2026-12-09, found while moving the stop checks to the fault module (system/fault.h), not chased

Read in the code, not seen in a run; neither recorded run reaches any of them (both trace the same as before, and a Debug build, which
stops at a fault, plays both through).

- Maria's crash with item 1 (`player/maria_attack.c` crash_start): MariaCrashKinds gives 0 for item 1, so the crash kind less $0D is
  243 and the original reads past MariaCrashSounds and MariaCrashHandlers. Item 1 costs 0 hearts (MariaItemCosts) and
  `maria_try_item_crash` does not refuse it, so the crash is reached whenever she holds item 1. Now a fault, and crash kind entry 0.
- Stage 8 writes slots it does not check: `object/stage8_roamer.c` start_roamer (slot+1 to slot+7) and kind $50's owner,
  `object/stage8_swing.c` start_link (`link` a byte from slot+1). The stream's slots keep them in the table.
- Slot 0 (the player) accepted as another object: `object/stage8_still.c` held_block with start argument 0 (the plank would move the
  player's Y; the stream uses $42 to $4D), `object/stage8_nest.c` a whip's nest of 0.
- Gate route 0 (stage 0) has `has_pieces` true and `piece_count` 0 (`data/gate_tables.c`).
- `menu/list_channels.c` run_copies loops for good on a copy list with a restart and no hold or end; no list on the disc is so.
- `data/stage9_tables.c` stage9_message_code reads a text's pairs up to its end pair with no count to check a glyph against (the
  generated table has none).

## 2026-12-02, run rondo-20261202-195308 (stage 0, the prologue's carriage chase)

Seen (Jeff's screenshot): Richter on the carriage roof, the forest and grass layers drawing.

- The boss does not draw.
- The boss's weapons and attacks do not draw.
- The carriage is broken (drawn in pieces; two plain squares, white and blue, where parts belong).
- No horses.
- Two dark-blue rectangles in the sky near the top, and two at the carriage's middle, that do not belong.

Log: boot → title → file menu → stage load → mode 05 (the stage) from update 1741; no "not converted" line, so every kind the stage
started has a handler. Pad presses reach the game (`pad press 40` from update 1747).

## Found in the original while writing (not run)

- Stage 10 secret, kind $26 (`10CD:126`, `$C163`): `stz $0002,x` stores 0 at the I/O page address $0002 plus its slot, which is
  one of the video chip's ports (by the slot's low two bits: the register select, or the data's low or high byte). The native port
  has no such port; `object/stage10s_kinds.c` does not make the store. What the store did to the video memory on the original
  depends on the chip's state at that moment; not measured.

## Fixed

- 2026-12-10, richter (live) 124,710 (stage $0E, the brute kind $4D and its partner kind $4E): BoxByPreviousFrame161E (161E:07F)
  takes the partner's hit box from $C8B5 by the brute's frame less $57, and the brute's walk, lunge and slide show frames $57 to
  $6C: entries 8 to 21 are the bytes after the eight the port had, and they are boxes. `tools/tablegen/gen_stage14.c` writes 22
  (`data/stage14_data.h` STAGE14_BLOCK_PARTNERS).
- 2026-12-10, richter (live) 127,117 (an eleventh life): the original keeps the stock in BCD, the port as a number; the trace wrote
  the port's number (10 as $0A where the original holds $10). `system/dev_trace.c` writes it as BCD, as it does the score and the
  hearts, and the keyframe start reads the stock and the shown stock back as numbers. Not the game's: only the dev aids. With these
  two, Jeff's live run plays from boot to its ending the same as the original in every traced field but one frame (92,368, mode 9
  between stages $8A and $0C: the port still holds the camera mode, the scroll and objects the original has cleared).

- 2026-12-10, richter (live) 102,041 (stage $0C, the boss rush's drips): DripWhenLow12DB (12DB:6A1) numbers its piece (kind $2B) a
  random byte masked to $0F, and LoadPieceByWork12DB (12DB:0A4) takes its speeds at $B0D0 + number * 4: numbers 8 to 15 read the
  32 bytes after the burst's eight speeds. The port's table had eight. `tools/tablegen/gen_stage12.c` writes sixteen, from the
  disc (`data/stage12_data.h` STAGE12_PIECES).
- 2026-12-10, richter (live) 75,634 and 105,470 (stages $88 and $0C, an extra life with the score blend on): GiveExtraLife
  (0519:6EC) ends with a jump to BlendStockRows, which asks for the HUD's sequence that frame; the port left the blend to the next
  stage tick, so the sequence (slot 87's frame) ran a frame late. `system/progress.c` give_extra_life runs the stock blend; the
  tally's StockUpWithSound12CF (12CF:597), which does not blend, is its own `stock_up`.
- 2026-12-10, richter (live) 107,333 (stage $0C, the boss rush's last boss): the boss rush asks for scene $5E (ModeStage), which
  reads the secret stage 12's third scene's sectors over stage $0C's banks. Its sprite set table points at the character's frames
  that stage $0C's scenes left, but `tools/tablegen/gen_sprites.c` decoded the scene alone, so every frame of Richter's was
  unknown and he was drawn as nothing ("Richter disappears"). It now decodes the scene after stage $0C's three, by character.
- 2026-12-10, richter (live) 107,334 (the same scene): with it the object code is the secret stage 12's (sectors 13F9 on), where
  kind $BC is the boss (`object/stage12s_boss.c`); the port kept stage $0C's dispatch, where $BC is an empty handler, so the
  boss never started ("Shaft never shows"). `system/stage_load.c` stage_boss_scene_loaded binds the secret stage 12's objects
  after the scene, until the next StageLoad (stage_boss_banks). The effect code reads its lists by number through the new banks,
  so `tools/tablegen/gen_system_lists.c` decodes a boss rush route in that context (SYSTEM_LISTS_BOSS_ROUTE), which the lists use
  then. A run started at a keyframe after the scene cannot tell it was loaded (the original keeps the number in a scratch byte).

- 2026-12-09, richter 33,697 and maria 31,757 (stage $04, the fall into the next section): StageFallRight (024D:361). Its first
  step sets the speed and runs into StageFallPose, whose BRA ends at the INC of zFallStep and returns: the landing is the next
  frame's step. Only StageFallLeft goes on into its landing the same frame (JMP after its JSR to the pose). The port ran the
  landing in the first step both ways, so the right-hand fall ended, and the room changed, a frame early. `system/stage_flow.c`
  fall now runs the landing in the first step only to the left. Both runs then trace the same to stage $06.
- 2026-12-09, maria 51,046 and a crash in both runs in stage $06: CheckPartnerOrHit0A9B (0A9B:33F) and the chain part's other
  routines (kind $2B). The part's own state (`object/stage6_b_chain_own.h` ChainPart) was laid out with aligned 16-bit fields,
  so its direction, swing, number and last wait stood a byte off the original's columns (D wait, E:F direction, G:H swing, I
  number, J last wait), where part A's view (Stage6RingPart) writes them. The number read was a direction byte, the partner slot
  ran past the table and the game stopped. The view is now packed with each field's place checked. Richter's run then plays to
  its end; maria's first difference is 57,575.
- 2026-12-09, richter 44,917 (stage $06, the cave walker kind $24 stays in state 4 where the original goes to 9): ChooseNextMove
  (0A9D:1CF). Its two PlayerDistanceSum calls start a far distance's sum from the carry the code before them left (the
  substate's compare with 1, the distance's with $50, the first sum's own subtract); the port started both with the carry
  clear. `object/sense.c` gives the sum with a carry in and its carry out (object_player_distance_sum_carried), and
  `object/stage6_b_cave.c` passes them as the original does.
- 2026-12-09, richter 63,951 and maria 60,771 (stage $86, the boss's dying bounces): RideThrowing0B4C (0B4C:627). The bounce's
  speed is picked by its own count, column K, while the times struck are column L (StepListFallThenCountLandings 0B4C:46F); the
  port kept both in one field, so the dying boss's first bounce took the speed of a later one. `object/stage6s_h_own.h` gives the
  bounces their own field and checks the view's places. Richter's run is then the same as the original's in every traced field,
  end to end (with the terrain ring's proven wraps given, DEPARTURES.md).
- 2026-12-09, maria 64,237 (stage $08, the sliding block kind $32 struck once): SlideInThenRideOrFall0D5D (0D5D:084). It keeps its
  offset from the player while it rides with him in its speeds' fraction bytes (STA OBJ_VX_LO, OBJ_VY_LO), traced fields; the
  port kept them in fields of its own, so its traced speeds differed. `object/stage8_blocks.c` keeps them where the original does.
- 2026-12-09, maria 69,697 (stage $08, her item thrown with Up and II): MariaUseItem (01E0:442). A throw asks for and costs the
  hearts of MariaItemThrowCosts ($BCDE: item 2 costs 3), not those of the crash (MariaItemCosts, $BD4A: item 2's is 20); the port
  read the crash's, so with 16 hearts she gave her plain attack instead of throwing. `data/maria_input_tables.h`
  maria_item_throw_cost reads the throw's table (generated from the disc, tools/tablegen/gen_maria_input.c). Both runs are then
  the same as the original in every traced field, end to end: phase 1 is done.

- 2026-12-05: the stage 0 issues of run rondo-20261202-195308 (boss and its weapons not drawn, the carriage in pieces, no horses,
  dark-blue rectangles) are not in the current build: a headless run of stage 0 with shots (3000 updates) set beside the original's
  frames from the 100% save shows the carriage whole, both horses, Death and his sickles drawn, and no stray rectangles.
- 2026-12-02: the file menu froze on page $10 (leave) after GAME START: the native page dispatcher refused step 1 of a page that
  is one routine in the original (FileMenuFrame dispatches by page; FileMenuLeaveStep reads the step itself). Pages that are one
  routine now run it at every step (`menu/file_menu.c`). Seen working in the run above.

## Log tool notes

- The log's "built" stamp is dev_log.c's compile time, not the program's link time: it stays old when only other files change.
- `pad press` is logged at the end of the frame; on the title and file menu no presses were logged though Jeff pressed keys (the
  menus clear the press when they take it).
