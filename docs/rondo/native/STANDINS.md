# Stand-ins: code that stands for converted-later code

A stand-in is listed here with what it stands for, what it sets or does, and the stage that replaces it. It prints its name
once on stderr when it runs (PLAN, "Cross-area calls"). It is not a departure (DEPARTURES.md).

None at present. The last one (the file menu not asking for the intro scenes) was removed on 2026-12-02: mode 10
(`menu/ending.c`) is converted, so `ASK_FOR_INTRO` is 1 and a slot's first game sets bit 3 of `g.mode_events` as the record does
(`src/rondo/menu/file_menu.c:1496-1505`, `:4552`); mode 4 then loads the screens' scenes and goes to mode 10.