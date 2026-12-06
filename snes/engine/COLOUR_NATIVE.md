# Colour: the inventory of every user of the colour layer, and the native replacement

Ruling: true native SNES port, no emulation of the PC Engine's video hardware, so none of its colour chip (VCE). The layer this replaces had the converted game code write colours
through `VceSetAddressLo/Hi` and `VceSetDataLo/Hi` (an address latch, separate data bytes, auto-increment), read them back through `Vce*` readers, and kept `BgPalVce`, 512
colours in the chip's nine-bit format indexed by the chip's colour number, which `PutNext` / the palette maps then laid onto CGRAM.
## Status 2026-12-05 (read this first; the inventory below is the earlier one)
Native (CGRAM entries in build-made data, SNES words, no colour-number lookup at run time): the stage's colour effects (kind 1 loads, kind 2 fades, kind 4 one colour,
kind 5 flash save/fill/restore) through bg_pal_core.s StageEffect* on `ColSSC_Units` data, one unit per stage or per room (docs/INTERFACE_colours.md).
Still original-number / run-time translation (disclosed): scene, menu, title, ending and old-card colour paths (LoadPackedPalette*, ColourSet, PalPut, BgMapPut, BgPalMapPalettes
tables of scene sets); every sprite colour (ObjPalWork, obj_pal's per-frame OBJ palette assignment; the sprite runs of the stage lists); kinds 3, 6, 7; master-brightness fades
(whole-screen fades are still CGRAM writes). Sprites' part of the allocator waits for per-unit sprite demand from the sprites builder.

## The model that replaces it (bg_pal_NOTES.txt has the detail)

- Every colour VALUE in code and data is an SNES BGR555 word. The build makes them (`tools/snes/logic/colourconv.py`: level v of 0-7 becomes v << 2 | v >> 1 per channel).
- Every colour PLACE is an SNES CGRAM index. The game's lists still name a colour by its number in the game's own palette set (palette * 16 + entry, +$100 for sprites): that
  number is a key into the place map of the context (room, scene, HUD: bg_load's palette map `BgRoom+BgrPceToSnes` / `BgPalMap`, a scene's `BgPalMapSet` / `BgPalMapPalettes` /
  `mvPalMap`, `BgPalHud`), which gives the CGRAM entries. It is not converted to a CGRAM index in the list because the same list runs in every room of a stage and each room
  packs its own places (the map differs by room; per-room copies of the lists would be 438 rooms of data). A write goes to every place of the entry, a read comes from the first.
- Run time keeps the CGRAM shadow (`EngCgram` 0-127 for the background), `ObjPalWork` (the game's 16 sprite palettes as 256 SNES words; obj_ lays them into the 8 OBJ palettes),
  and SNES-format working copies: `SavedColoursLo`, `PaletteWork`, `BgPalFlashBg` / `BgPalFlashSpr`, `PalSaveBg` / `PalSaveSpr`. No chip format, no latch, no `BgPalVce`.
- Convention of the native routines: the colour number in zTemp08 (low) / zTemp09 (bit 0 set: sprite), a colour in zTemp0A / zTemp0B; each call carries its own number (no cursor).

## Inventory (before) and replacement (after)

| User | What it does for the game | Before | Native replacement |
|---|---|---|---|
| snes/engine/bg_pal_core.s | the layer itself | `BgPalVce` (512 words, nine-bit), `BgPalSnes` (512-word conversion table), `BgPalCursor`/`BgPalLatch`, `PutNext`, `PalPut`, `MapApply` (re-lays all logical colours when a map changes) | rewritten: `PalPut`/`PutNext` take SNES words and write through the map (background: every place; sprite: `ObjPalWork`, the obj_ slot, the HUD copy), `ColourGet`/`BgMapFirst` read the first place; `MapApply` is gone |
| effect_slots_census.s (11 overlays: 0441 0651 1231 1845 1A31 1AA0 1B91 1C2F 1CF1 1DDA 25F7), effect_slots_census_b.s (00C5 0111 14E1 1531 1551), effects_unrun.s (EndingEffectFadeA-D) | the script slots' colour effects: kind 1 list (`LoadPackedPalette`), kind 2 fade, kind 3 shade, kind 4 one colour, kind 5 flash, kinds 6/7 save and restore all colours | 146 `VceSetAddress` Lo/Hi pairs, 31 `VceSetData` pairs, 29 `VceWriteSavedColours`, 16 `VceReadSavedColours`, 4 `VceWriteSlotColours` and 2 `VceReadSlotColours`, 15 `VceSave/RestoreBackground/Sprites` pairs (60 names), 6 `VceSaveAllColours` and 6 `VceRestoreAllColours`, 6 `MapSavedPaletteBank`, 6 `SelectSavedBank` routines | fade: `ColourReadPalette`, `ColourFadeBuffer`, `ColourWritePalette` (the original's per-field loop on nine-bit words is a lookup of the next lower SNES level); shade: `ColourShadeWord` (levels off, from the SNES block colours) and `ColourSet` per colour; colour (kind 4): `ColourSet`; flash: `ColourSaveBackground/Sprites`, `ColourWritePalette`, `ColourRestoreBackground/Sprites`; kinds 6/7: `ColourSaveAll` / `ColourRestoreAll`; `SelectSavedBank*` (Super RAM bank mapping) removed |
| effect_slots_b.s (28 EffectFade/EffectColour copies) | the same, kinds 2 and 3, stage and scene overlays | 14 `EffectVcePaletteRead`/`Write`, 14 `EffectVceColourSet` | `ColourReadPalette` / `ColourFadeBuffer` / `ColourWritePalette` / `ColourSet` |
| `LoadPackedPalette`, B, C, 14E1, 1531 (bg_pal_core.s; callers: the EffectList* routines, ending.s `EndingEffectList`) | loads a palette list entry: first colour number, pointer to a packed block, 8 colours a row | blocks of 9 bytes a row (a byte of ninth bits, 8 low bytes), written colour by colour through the latch | blocks made at build time as a count byte and rows of eight SNES words; one native loop, `PutNext` per colour from the entry's first colour number |
| ending.s `EndingEffectFade` | the ending's fade, 8 rounds | `EndingFadeReadPalette` / `WritePalette` and a 16-bit nine-bit-field loop | `ColourReadPalette` / `ColourFadeBuffer` / `ColourWritePalette` |
| title.s `TitleCycle` | the logo's colour cycle on colour 0 | `TitleCycleColoursHw`: reads colour 0 from the chip, adds $49 to the nine-bit value, writes colours 0, $10, $20; stop test: low three bits all set | `TitleCycleColours`: colour 0 one level up in each channel (UpTab), written to 0, $10, $20, the SNES word left in zTemp00/01; stop test: the SNES blue channel (bits 10-14) at 31. Chosen over a table because the original reads colour 0 at each step; established from the original (dumps of its colour RAM every 4 frames): it starts at $000 and takes $49, $92, $DB, $124, $16D, $1B6, $1FF, no carry between the fields, so one level per channel per step is the same sequence |
| title.s `TitlePaletteRotate` | rotates part of a palette | `TitlePaletteReadHw` / `WriteHw` | `ColourReadPaletteWork` / `ColourWritePaletteWork` (16 SNES words) |
| file_menu.s `FileMenuLeaveStep` | the file menu's fade-out | `MapSavedColoursBank` (Super RAM bank) + `FadeSavedColours` on 512 nine-bit words | `ColourFadeSaved` (A 0) on the SNES colours `ColourSaveAll` saved |
| menu_continue.s `ContinueFade` | the continue screen's fade | `FadeSaved`: nine-bit field loop over the 512 saved words but $2A0-$2BF | `ColourFadeSaved` (A 1: all but the game's sprite palette 5) |
| stage_programs_census_d.s `EffectRestoreColours1531` | restores the program's colours | `EffectRestoreColoursVce1531` | `ColourRestoreBackground` + `ColourRestoreSprites` (the colours its flash saved: the original's `tai`/`tia` use the same buffers) |
| old_card.s (`BiosExColorcmd`) | the old card's colour command | tables of nine-bit colours in `bg_pal_oldcard.inc` | same routine, tables made as SNES words (bg_pal_build.py) |
| obj_pal.s | reads the sprite colours to fill the OBJ palettes | `BgPalVce+512` and the `ObjColour` conversion table | `ObjPalWork` (no conversion); `ObjColour` removed from obj_build.py |
| scenepic_core.s (`LoadPalettes`) | install a scene's place map | `BgPalMapSet` / `BgPalMapPalettes` and `MapApply` of every logical colour | the install only sets the map (colours written afterwards go through it) |
| kernel_sa1_frame.s `HudSync`, bg_pal_core.s `BgPalHudInit` | the HUD palette shows sprite colours of the game | `HudApply` read `BgPalVce` and `BgPalSnes` | reads `ObjPalWork` (SNES words) |
| kernel_sa1_start.s | clears BW-RAM | covers `PalSaveArea` | unchanged (`ObjPalWork` and the saves start at 0) |
| vram_update.s | the original's `LoadPackedPalette` and VRAM commands (not converted) | n/a | n/a: the loaders are bg_pal's |
| bg_raster (effects 8, 14, 23, 25, 29) | sprite colours flattened below a line | works on the CGRAM shadow and `ObjPalSlot` (no logical colours) | unchanged |
| bg_map_core.s `ResetGameState` | colours 0 and $100 black at a stage start | writes `EngCgram` directly | unchanged |

Build tools that emitted colour data (before: raw nine-bit bytes), now SNES words:
- `tools/snes/logic/gamegen.py`: `; @disc bytes ... fmt=k` (new letter: a nine-bit colour word -> SNES word) for `FlashColours*` (15 tables: 16 flash colours a list) and `fmt=bbk` for the kind 4
  colour lists (`EffectColour*Lists`, `EffectColourSharedLists`, `EffectColourLists0111/1531/1551`: address, then the colour); `pal=1` packed palette blocks copied in the SNES form.
- `tools/snes/logic/overlaycells.py` (`Reloc.colour`, `Reloc.block`): the overlay header cells' kind 4 rows and the packed blocks of the kind 1 and shade lists.
- `tools/snes/logic/gamedata.py`: the stage 0 overlay's ending lists (`EndingEffectListData`, `EndingEffectPosData`): the packed palette pointers made native, their blocks copied in the SNES form.
- `tools/snes/engine/bg_pal_build.py`: `bg_pal_oldcard.inc` (SNES words), `bg_pal_levels.inc` (ShadeTab, UpTab), `bg_pal_hud.inc` unchanged (positions only).
- `tools/snes/engine/obj_build.py`: the `ObjColour` table removed.
- Already SNES: scenepic_build.py / bg_load_build.py / room.py (maps and start colours), hud_build.py / hud2_build.py.

## What stays PC Engine-shaped and why

- The colour NUMBERS in the lists (palette * 16 + entry) as keys into the place maps (above). No colour value, chip address register, latch or auto-increment remains.
- The packed block, effect and list formats are the original's, apart from the colour words.
- Tables in the unreachable overlays whose bytes are not lists (the `EffectLists1845`-style raw bytes) are as before (not colour data).

## Verification (build only)

`python3 tools/snes/build.py --game` completes. The Konami logo (frames 100-810, 10-frame steps) is pixel-identical to the previous build except in three windows where the
title's text is shown (the picture's text rows, 3,103 pixels at frames 280-300, 370-400, 730-740): see bg_pal_NOTES.txt section 4, item 1 (the scene's palette table is corrupt
after frame ~244, which folds PCE palettes 1, 3, 4, 5, 7, 8 onto one SNES palette; the previous build's separate logical palettes hid it). With the table the build made, forced
for the check, the logo shows its real colours (orange logo, silver text, white-grey-black cycle, fade out).
