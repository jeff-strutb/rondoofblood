# Stand-ins: code that stands for converted-later code

A stand-in is listed here with what it stands for, what it sets or does, and the stage that replaces it. It prints its name
once on stderr when it runs (PLAN, "Cross-area calls"). It is not a departure (DEPARTURES.md).

## File menu (title overlay entry 4)

- **File:** `native/rondo/src/menu/file_menu_standin.c`, entry `stage_load_frame` (in `Overlay.entry[4]` of scene 4).
- **Stands for:** `FileMenuFrame` (`@routine 00C3:1E2`, `src/rondo/menu/file_menu.c:6377`): the file menu, mode 4, 17 pages
  (96 routines in `file_menu.c`, 61 in `file_select.c`, `name_entry.c`, the glyph text engine).
- **What it does** (one path only: a new game with Richter on slot 0, no name typed, no pad read, nothing drawn):
  1. the slot picked: `g.save_slot = 0` (`file_menu.c:2972`);
  2. the character page's start item, page 7 item `$13` (`file_menu.c:1457-1507`): `g.character` from the slot's character
     (`g.menu_slot_character[0]`), `g.stage` from the start-stage table for the slot's progress (`g.menu_slot_progress[0]`;
     table `$9574`, or `$9581` when pads 1 and 3 hold nothing but button I and pad 2 holds `$8E`), the slot's byte `$24`
     set to 1 when it was 0 and, in the record, bit 3 of `g.mode_events` set (the intro scenes: mode 4 then loads the screens' scenes and goes to mode 10, the cutscene overlay). **The stand-in does not set the bit** (`ASK_FOR_INTRO` is 0): the intro scenes are stage 7's, and with the bit the game would stop in mode 10 (found by n-verify's run: mode 10 after `g.mode_done`); so it plays as a slot whose intro has been seen. Stage 7 sets `ASK_FOR_INTRO` to 1 or deletes the file;
  3. the leave page, `FileMenuLeaveStep` (`file_menu.c:4636-4757`): the CD fade `$0C` (step 0), the screen's first row of tiles
     at video word `$1100` blanked, the game state wiped (`game_reset`, two waits), the slot copied to its work area
     (`SlotToWorkArea`, `file_select.c:902`: the character, continues, stages reached and visited), the save written when a
     slot is picked, and `g.mode_done` counted up.
- **What it does not do:** the menu's pages and their text, the pad, the slot and character choice (the slot's character and
  progress are the save file's as `save_read` left them), the name (the slot's name stays as `save_read`/format left it:
  blank), the palette fades of the leave page, the erase, copy, shop, map and music pages.
- **Replaced by:** stage 7 (the menus, file select, name entry and saves). That stage deletes the file whole and puts the
  real `FileMenuFrame` in `Overlay.entry[4]`.
- **Harness:** `FileMenuLeaveStep`'s end state cannot be compared: it waits through `ResetGameState` (the vertical blank, the
  colour encoder and video ports, the interrupt wait) and writes the card's backup memory (`BackupWrite`); see
  `native/checks/unit/cases/menu/NOT_RUN.md`.
