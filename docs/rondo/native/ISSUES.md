# Native port: issues seen in Jeff's runs

Logged, not chased: the port is finished first (Jeff, 2026-12-02: "don't bug chase right now, just log there's issues and finish
the port"). Each entry: what was seen, the run's log, and what the log shows. Run logs are in `~/Library/Logs/Rondo/`.

## 2026-12-02, run rondo-20261202-195308 (stage 0, the prologue's carriage chase)

Seen (Jeff's screenshot): Richter on the carriage roof, the forest and grass layers drawing.

- The boss does not draw.
- The boss's weapons and attacks do not draw.
- The carriage is broken (drawn in pieces; two plain squares, white and blue, where parts belong).
- No horses.
- Two dark-blue rectangles in the sky near the top, and two at the carriage's middle, that do not belong.

Log: boot → title → file menu → stage load → mode 05 (the stage) from update 1741; no "not converted" line, so every kind the stage
started has a handler. Pad presses reach the game (`pad press 40` from update 1747).

## Fixed

- 2026-12-02: the file menu froze on page $10 (leave) after GAME START: the native page dispatcher refused step 1 of a page that
  is one routine in the original (FileMenuFrame dispatches by page; FileMenuLeaveStep reads the step itself). Pages that are one
  routine now run it at every step (`menu/file_menu.c`). Seen working in the run above.

## Log tool notes

- The log's "built" stamp is run_log.c's compile time, not the program's link time: it stays old when only other files change.
- `pad press` is logged at the end of the frame; on the title and file menu no presses were logged though Jeff pressed keys (the
  menus clear the press when they take it).
