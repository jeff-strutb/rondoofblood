# Native colours: the stage CGRAM layout, the colour data and the routines

# Update 2026-12-05 (supersedes sections 1, 2 and 4 where they differ; the contract with rooms, sprites and scenes is docs/INTERFACE_colours.md)

- Layout unit: the whole stage (`S`) when its union of background entries leaves the stage's sprite reserve, else one unit per distinct room set (stages 02 04 07 0E).
  `tools/snes/native/colours_alloc.py` holds the rule (`plan`, `allocate`, `room_entry_sets`, `rneed`); `colours.py` makes one set of lists per unit; `layout.json` lists the units
  with their original -> CGRAM maps and the rooms (step, entry) each serves.
- Files: `stage_SS_C.inc` (file 0: `ColSSC_Units` 16 bytes a unit = ptr3 K1Low, K1High, K2High, K4, K5, pad; `ColSSC_UnitOf` = byte steps, byte entries, a unit byte per
  room load) and `stage_SS_C_N.inc` for further banks (a file is at most 30,000 bytes: the tables hold 16-bit addresses); stubs `snes/engine/native_col_SS_C[_N].s`.
  Tables are shared when equal (`Emit.table`). `ColStageTab` (16 bytes a (slot, character)): ptr3 `_Units`, ptr3 `_UnitOf`, 10 pad.
- Run time: `StSelect` takes the stage's unit table, `StRoomSync` (every colour effect enters through `StEnter`) compares the game's room (zField82, zField83) with the one the
  unit was chosen for and calls `ColourRoomEnter`, which copies the room's unit record into `BgPalStData`; the handlers read K1/K2/K4/K5 from there as before.
- `COLOURS_STAGE_UNIT=1` makes one unit per stage whatever its size (the layout rooms.py's `stage_cgram` gives): an integration aid until rooms.py adopts `colours_alloc.plan`.
- Checks: `colours_probe.py` (one list in the built ROM on bsnes, a CGRAM entry per frame) and `colours_check.py` (a kind 1 list compared with the disc's loads through the room's unit).


Written 2026-12-03. Generator: `tools/snes/native/colours.py` (output `build/snes/native/colours/`). Routines: `snes/native/colours.s` (not under snes/engine: the game build does not pick it up).
Inputs read, not changed: NATIVE_PLAN.md, bg_pal.md, measure_colours.md, peer_findings.md, MODE3_NOTES.txt 1-3, tools/snes/assets/{writers,palettes,room,disc}.py, tools/snes/engine/bg_load_build.py, tools/snes/logic/colourconv.py.

## 1. The layout (one per stage, per character where they differ)

Rule (fixed here so the rooms builder computes the same; `assign()` in colours.py is the one implementation):
- CGRAM entry 0 = backdrop = original palette 0 entry 0 (`stage_cgram` maps original 0 -> 0).
- The stage's original background entries (palette * 16 + index, index 1-15, the union over all its room loads that tools/snes/native/rooms.py computes: screens, script words, rows words, all effect frames, animated tiles; `union_entries` calls it) in ASCENDING original order take CGRAM 1-127, then 128+16p for p = 7 down to 0 (240, 224 ... 128), then 128+16p+1..15 for p = 7 down (241-255, 225-239 ...).
- groups = whole sprite groups taken = 0 if the union is <= 135, else ceil((union - 135) / 15). OBJ palettes left = 8 - groups (OBJ palettes 0 .. 7 - groups).
- `stage_cgram(stage, character) -> {original entry: CGRAM entry}`, `stage_obj_groups(stage, character) -> groups`. `layout.json` holds every map (hex original -> CGRAM) per stage and character.

Result (run of colours.py; equal to rooms.py's stage_cgram for all 26 stage ids, both characters, checked): unions equal measure_colours.md except stage 02 (204, was 202) and stage 07 (205 / 208 for characters 0 / 1, was 158: the rows-effect frames draw more entries); groups > 0: 02 5, 04 5, 06 4, 07 5 (was 2), 0A 5, 0C 1, 0E 6, 8C 2 (OBJ left for 07: 3, was 6). Unions run 36 (stage 10) to 215 (0E). The layout differs between the characters only for stage 00 (127 / 131 entries). Every map is one to one and within 1-255.
Entries the tiles draw but are not in a stage's union get no place; so do entries nobody draws (see 2, "dropped").

## 2. The colour data (build/snes/native/colours/stage_SS_C.inc, SS the stage id with bit 7 for the second route, C the character)

Every list the stage overlay holds (the formats palettes.py and writers.py read: bank $6C tables at $9400-$9406, the overlay's own tables for list numbers >= $80, the flash palettes at $8692) is rewritten with the CGRAM entry in place of the original colour number. Colour values are the disc's colours as SNES BGR555 (colourconv.snes); only the place changed. Nothing here is a table from original number to place that the game reads: the places are in the data.

Run list (the one form for loads, fades and the flash): per run `.word count, .word first`, then `count` words when it carries colours; `.word 0` ends it. `first` is a CGRAM entry (background runs) or the original's sprite colour number $100-$1FF (sprite runs, which obj_pal's path takes; they are not placed here). A run is consecutive original colours that are also consecutive CGRAM entries, so a load of 16 colours of one palette is one run when the layout gave them neighbouring entries, several where an entry is dropped or not neighbouring.

Labels (prefix `ColSSC_`, e.g. `ColS000_`):
- `K1Low` (24 words) and `K1High` (the overlay's own list count: 2-49): `.addr` of kind 1 list n (n < $80 from K1Low[n], n >= $80 from K1High[n - $80]); 0 where the list could not be read. List = `.byte timer, rounds`, then one 4-byte entry per original load, in the original's order and with the original's one-load-per-step timing: `.addr background_runs_with_colours, .addr sprite_runs_with_colours`; `.word $FFFF` ends. (The original's entry was the 9-bit colour address and a pointer to a packed block.)
- `K2High` (128 words, list n - $80): kind 2 fade list = `.byte timer`, then per palette `.addr background_runs_without_colours, .addr sprite_runs_without_colours`, `.word $FFFF`. Only lists whose table word points at a structure of palette addresses (low nibble 0, <= $1FF, ended by $FF) are written (stage 00: numbers $80-$83; every other stage 0 entries: its negative table points into kind 1 data, as ISSUES/writers.py note).
- `K4` (256 rows of two words, by list number as the original indexed): `.word entry, .word colour`. entry < $100 a CGRAM entry; $FFFF the stage draws that original colour nowhere (the colour is kept); $8100-$81FF = $8000 + the original's sprite colour number (obj_pal's); rows that are not a colour ($FFFF, 0).
- `K5`: `.addr background_runs_without_colours, .addr sprite_runs_without_colours`: the palettes of the flash's list ($8692), every CGRAM entry of the layout those palettes hold, in CGRAM order. (The flash's colour tables FlashColours* are colours only and unchanged.)
- `levels.inc` (once): `ShadeTab` (8 rows of 32: the SNES level of each channel value after k of the original's 3-bit levels are taken off; the values bg_pal_build.py makes) and `CycleTab` (8 words: the title's colour 0 after step 0-7).
Identical blocks inside a file are shared. No `.segment` is emitted: whoever wires the files chooses it.

Counts per stage (summary.txt; both characters shown in it): K1 lists 26-79, loads 45-155, placed colours 192-2,141, dropped as index 0 of a palette > 0 (37-224: never drawn) and as drawn by no tile of the stage (163-2,001); K2 4 lists at stage 00 only; K4 15-57 rows placed, 41-76 sprite rows; K5 = union + 1 CGRAM entries. Total 1.30 MB of text for 52 files.

## 3. The routines (snes/native/colours.s; SA-1, D = $3000, M = X = 1 at entry and exit, `CALL`; all keep A, X, Y and the flags unless stated; list readers are `@db caller`)

| Routine | Replaces (original / bg_pal_core.s) | Contract |
|---|---|---|
| ColourPut | PalPut core:1825, ColourSet core:213 (EffectColour* four stores, orig menu/effect_slots_b.s:8-45) | zTemp08 = CGRAM entry 0-255, zTemp0A/0B = colour; stores in EngCgram; marks the entry's palette if the word changed |
| ColourGet | ColourGet core:1851 / the VCE read | zTemp08 = entry -> zTemp0A/0B = EngCgram word |
| ColourSetRow | EffectColour* kind 4 | zTemp02/03 -> a K4 row; zTemp08/09, zTemp0A/0B = the row; put when zTemp09 = 0, else not put (caller reads zTemp09: not drawn / sprite) |
| ColourLoadRuns | LoadPackedPalette 0251:4BF (B, C, 14E1, 1531), ColourLoadBlock core:359 (orig system/vram_update.s:1379-1425) | zTemp02/03 -> run list with colours; copies each run into EngCgram[first...], marks palettes once per run when a word changed; zTemp02/03 left after the end word (the sprite list of the load follows) |
| ColourShadeRuns | EffectShade* kind 3 (orig effect_slots_census.s:2594-2700), ColourShadeBlock core:347 | as ColourLoadRuns with zTemp06 (0-7) levels taken off each channel (ShadeTab row) first |
| ColourFadeRuns | EffectFade* kind 2 (orig :2486-2590) = ColourReadPalette + ColourFadeBuffer + ColourWritePalette | zTemp02/03 -> run list without colours; each entry one level down per channel (ShadeTab row 1, 0 stays), written back, marked when changed |
| ColourFillRuns | EffectFlash* kind 5 fill (orig :2870-2900) | zTemp02/03 -> run list without colours, zTemp0A/0B = colour; every entry of the runs set to it |
| ColourSaveRuns / ColourRestoreRuns | the flash's TAI save and TIA restore (orig :2837-2850, 2905-2915), ColourSave/RestoreBackground core:763-812 | the runs' entries to / from ColSaveBuf (PalSaveArea, <= 256 words) in list order; only the layout's own entries, so obj_'s OBJ palettes in CGRAM are not rewound |
| ColourCycleStep | TitleCycle 00C1:111 (orig menu/title.s:131-166), TitleCycleColours core:732 | A = step 0-7 -> CycleTab word to entry 0, palette 0 marked; zTemp00/01 = colour (colours $10/$20 are entry 0 of palettes 1/2, not drawn, not written) |
| ColourFlush | BgPalFlush core:1219 | PalDirty again for each palette whose bit BgPalPend holds; clears the bit when taken |

Marking: an inner routine calls PalDirty (kernel_sa1_queue.s:190) per palette whose EngCgDirty bit is not set; refused (C set: no budget) the bit goes to BgPalPend. SendCgram (kernel_scpu_nmi.s:172) sends dirty palettes as before. Scratch is bg_pal.inc's BgPalVars (BgPalS, K32, N, Pal, W, Tmp, Tmp2, PalM, Mask, Loop, Loop2, Pend); with the old core gone these names are the file's.

## 4. How the game's call sites change (mechanical; not done)

kind 1 EffectList*: the list pointer table comes from `K1Low`/`K1High`; each step `CALL ColourLoadRuns` on entry's first word, the second word is the sprite list for obj_pal. kind 2: per list entry `CALL ColourFadeRuns`. kind 4: `CALL ColourSetRow` on `K4 + 4 * n`. kind 5: first round `ColourSaveRuns`, each round `ColourFillRuns` with FlashColours, round 16 `ColourRestoreRuns`, all on the stage's `K5` runs. The stage's data set is chosen with the stage id and character the stage loads with (the same way the overlay cells are chosen).

## 5. Not settled (no guess made)

1. Only the STAGE contexts. Not made: the census/scene overlays' lists (sectors 0441 0651 1231 1845 1A31 1AA0 1B91 1C2F 1CF1 1DDA 25F7 00C5 0111 14E1 1531 1551: scenes in mode 1 keep their own palette-to-palette map), the ending's lists in stage 0's overlay (gamedata.py), kind 3 shade lists (no stage play starts kind 3: writers.py; ColourShadeRuns exists but no data is made for it), kinds 6/7 and the file menu's and continue screen's fades (bg_pal.md 3.3 item 6 proposes master brightness; no routine here), TitlePaletteRotate, the old-card command.
2. Sprite colours: the sprite parts of loads, fades and the flash, and K4 rows with bit 15 are data for obj_pal's path with the original's numbers ($100+); no routine here writes them and obj_pal was not changed. Stage-wide fixed sprite palette assignment remains the Settled-earlier ruling's (obj_pal's run-time sharing).
3. Dropped colours: a load or fade of an original entry no tile of the stage draws has no CGRAM place and is dropped (counts in 2). This leaves a case unchecked, as measure_colours.md "Not settled" says: a script writing an entry that no tile draws, whose colour a later tile would show. Also unchecked: whether the dropped index-0 colours of palettes > 0 matter (they are never drawn).
4. The lists are written for EVERY list number the overlay's tables hold (K1) and every K4 number, not only those writers.py's `starts()` found: for the second route's stages writers.py's SITES (object call sites) are empty, so the started set is incomplete there. Kind 1 list $86 of stage 06 (both characters) is not readable (a palette list reads $2401, outside the banks mapped): no data, `K1High` word 0. Settled 2026-12-03: nothing in stage 06 starts script $86 (read: stream handler-1 records start $83 $84 $85 $8A, the section scripts are $80 $81 $82 $8A, object and stage code start slot scripts only from the cue table $A13C, the flash and the sequence tables; the own table's word for $86 points into the next list's bytes), so no data is needed. Kind 3 (EffectShade) is started by no stage (a scan of every stage's loaded banks for the vectors $4036/$4039 finds none; ScriptSlotKind is written only by channels.s), so no shade data is needed either.
5. Stage 0C's scene $5E brings a second overlay mid-play (writers.py): its lists are not in the data (the layout union does not depend on it).
6. Kind 2's lists below $80 are not made (their table words point at colour bytes: writers.py "a stage's kind 2 has no list below $80 that works"). The negative table of stages other than 00 points into kind 1 data; no list is made from it.
7. The routines were assembled (ca65) only; not run, no data checked against a running original. The flash's per-round fill assumes the list of palettes is the whole stage (K5 = union + 1 entries for all 26 stage ids, so the original named every background palette).
8. The data text per character is not shared (1.30 MB of text over 52 files; the binary size was not measured). Whether to merge equal blocks across stages or characters is a packing decision for the wiring.
