# Stand-ins: code that stands for converted-later code

A stand-in is listed here with what it stands for, what it sets or does, and the stage that replaces it. It prints its name
once on stderr when it runs (PLAN, "Cross-area calls"). It is not a departure (DEPARTURES.md).

## File menu: the intro scenes are not asked for

- **Where:** `native/rondo/src/menu/file_menu.h` (`ASK_FOR_INTRO`, 0), used by the character page's start item (`file_menu.c`)
  and the notice page's wait (`file_notice.c`).
- **Stands for:** setting bit 3 of `g.mode_events` (`src/rondo/menu/file_menu.c:1496-1505`, `:4552`), which asks mode 4 to load the
  screens' scenes and go to mode 10, the cutscene overlay (the intro scenes), the first time a slot's game starts.
- **What it does:** the slot's byte `$24` is set as in the record; the bit is not. A slot's first game starts the stage at once.
- **Replaced by:** the stage that converts mode 10; it sets `ASK_FOR_INTRO` to 1 and deletes this entry.
- The file menu itself (all 17 pages, the name, the map, the shop, the music, the saves through `save_read`/`save_write`) is
  real: `menu/file_menu.c`, `file_pages.c`, `name_entry.c`, `file_map.c`, `file_shop.c`, `file_notice.c`, `file_text.c`.