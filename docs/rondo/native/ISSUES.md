# Native port: issues seen in Jeff's runs

Logged, not chased: the port is finished first (Jeff, 2026-12-02: "don't bug chase right now, just log there's issues and finish
the port"). Each entry: what was seen, the run's log, and what the log shows. Run logs are in `~/Library/Logs/Rondo/`, written
by a build with the development aids (BUILD.md).

## 2026-12-09, Jeff's play: Richter falls through the bridge in stage 2

Seen (Jeff, playing the macOS build by hand, with a screenshot): at the drawbridge in stage 2 (zStage $04; the bridge of balls
on its chain over the water), the stage walks Richter onto the bridge and he falls through it, off the world, and dies; then it
goes on as if he walked off the bridge and died again, over and over, with him no longer on screen. Not yet traced: neither run
reaches stage 2 in step with the original yet (below).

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

**Now the first differences**, both in stage 1 (mode 05, stage $02):

- richter, logic frame 19,514: the scroll wraps from $1FF to 0 as Richter walks left; the original leaves him at X $22,
  Y $A2 and he walks on (state 1); the port puts him at X $20, Y $9A and he falls (state 4). The first 19,513 logic frames
  are the same in every traced field.
- maria (Richter's part of it), logic frame 17,289: the scroll at $2E4 in the original, $2E6 in the port, the player's state
  0 against 1, and every object two or three pixels apart. The first 17,288 are the same.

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
