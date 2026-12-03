# Native plan: removing run-time conversion from the SNES engine

Jeff, 2026-12-03: no real-time conversion; the SNES must not act as a PC Engine emulator. The game logic (snes/game, converted routine by routine) stays.
What goes is the engine layer that takes PC Engine-form values (map words, colour numbers, VRAM addresses, list numbers and pointers) and translates them
as the game runs. Native form: the game writes SNES-form data; every translation from the original's data is made once, at build time.

Inventories (read-only, file:line for each claim): native_plan/bg_map.md, bg_pal.md, obj2.md, vlist.md, scenes.md, rooms.md.

## What is translated at run time today, and its size

| Layer | Translates | Lines | Game call sites |
|---|---|---|---|
| bg_map | PCE map words -> SNES map words (BgmXlat; TerrainMap kept in PCE form) | ~3,300 | 133 (28 map, 66 really patterns, ~30 unsettled) |
| bg_pal | original colour number -> CGRAM entries (PalPut, BgMapPut, room maps); sprite palettes reassigned each frame | ~2,900 | 259 |
| obj2 / sprite cells | PCE VRAM word address -> cell + byte; pattern directory; list number -> cells | ~1,900 | ~130 |
| vlist | list number / PCE list pointer -> prebuilt records; MAP ops -> bg_map | ~1,700 | 227 channel starts |
| scenes + menu layer | list number -> prebuilt units; PCE palette -> SNES palette; PCE tile places -> text regions | ~3,700 + 42,000 generated | 91 |
| MODE3 room build | a PCE VRAM mirror; tiles made pixel by pixel as the game runs | ~2,700 + 5.4 MB disc sectors | (behind MODE3, off) |

## Found while inventorying (faults in today's ROM, from the code)
- The file screen's waves never move: ListChannelVramCopy (vlist_run.s:1127) sends copies only to sprite cells.
- The stage/ending fade on sprite cells $6C00-$6DC0 does nothing: MaskVramRowsRandom (bg_map_core.s:2453) goes through BgmGetAt/BgmPutCur, which drop addresses of $1000 and up.
- About 66 bg_map call sites write patterns, not the map (health bar, boss gauge, HUD digits, tally board, fades, Maria's item copy, stage 7's water).

## The native form, per layer (details in each inventory, section 3)
- Map: the game writes SNES BG1 words. Block sets, tile scripts and list map writes are SNES words made at build time. No translation, no PCE-form copy of the display map.
- Colours: each original colour's CGRAM entry is chosen at build time and written into the effect and list data; the game writes SNES colours to the CGRAM shadow. Fades/flashes/cycles are CGRAM writes (master brightness where a fade covers the screen). Sprite palettes chosen at build time, carried in OAM.
- Sprite cells: frames name SNES cell slots set at build time; each pixel effect (erosion, dissolve, masks, HUD digits, scene text, continue letters) is a byte operation at a fixed offset on an SNES cell.
- Lists and channels: each list and copy list becomes SNES tile frames and SNES map-word runs as DMA records with the original's holds and loops; a native routine sends them on the original's timing. Writes are split by their original address (below $1000 map, above patterns, sprite cells where a frame names them).
- Scenes: SNES tiles, map and palettes per picture, in the original's draw order; every moving part (scrolls, raster bands, colour cycles, tile animation, text) a native SNES routine.
- Rooms (Mode 3, BG1 8bpp): per room, 8bpp tiles, SNES map words, a CGRAM image and prepared effect frames, made at build time. Water, wave and rows: native routines sending prepared frames. The MODE3 room build, vram_mirror, vlist_m3, scene_banks and scene_pool go.

## Jeff's rulings (2026-12-03)
1. Colour entries: measure each stage's colours across all its rooms first; one CGRAM layout per stage where it fits, prebuilt per-room copies of the effect lists where it doesn't.
2. Collision: a separate collision table in the game's own form, made at build time, beside the SNES display map (the display map is pure SNES words).
3. List numbers: kept as plain indexes into SNES-form list data made at build time; the 227 game calls are unchanged.

## Settled earlier (do not re-ask; read the source named)
- Sprite palettes (the original uses up to 16, 7-12 at once; the SNES has 8): obj_pal's assignment shares the 8 OBJ palettes as sprites appear (obj_pal.s
  ObjPalAssign and its sharing rule); under Mode 3 it uses palettes 0 .. 7 - the groups the room takes (MODE3_NOTES.txt 3). A hardware resource handed out,
  not a conversion. Background colours fit one layout per stage everywhere (measure_colours.md: every union <= 255; 0E 215 the most).
- Pictures over 1,024 tiles (front list $0A 1,363; scene 0A list 6 1,229): bands of rows switched with the scroll (scenepic_NOTES.txt: 00A rows 0-23,
  10A rows 24-63; ScenePicBand).
- Pictures over 8 palettes (the opening/ending world's lists, 11-16 palettes): Mode 3 (Jeff 2026-12-03, memory snes-mode3-scene-sets).
- Rooms over the tile budget (6 loads over 640): tile sets split by camera position at build time, as room2 splits palettes by camera key.
  Measured (measure_tiles.md): with X/Y flip sharing the 4 stage-04 loads fit (634); only stage 09 step 1 entry 3 (both characters) needs the split (697, 57 over).
  Stage 0 at most 251 of 384. Effect frames push no room over.

- Address classes settled (measure_addresses.md): DrawTileScript, DrawColumnCell0ECB, CopyBlockToVram0D6C, stage 0E lists $85-$8C write the MAP; the health
  bar, boss gauge/flash, tally, fades, ClearStageBitRows (Richter's death sweep, $6080-$61FF) and AndVramWithMask088C (stage 84, $5000-$517F, $55C0-$567F) write
  SPRITE CELLS; list 108 writes 1,024 map words and 784 background-tile words in every stage. The "mixed copy lists" of stages 00 07 0A 10 83-8A are second-table
  VRAM lists, not copy lists. Correction to that file: the file screen's wave destination $1440 is a BACKGROUND tile (the original's file-screen map uses
  tile $144, word $3144: paltrace snapshot); a cell's class depends on the sprite sets active on that screen, not the union of all sets.

## Measurements before writing (no ruling needed)
- Each stage's union of colour entries; each stage's sprite palettes against 8 OBJ palettes.
- Tiles per room after build-time dedupe (6 loads exceed 640 before it).
- The unsettled call sites' address classes (tile scripts, column draws, clear-rows: the peer session's ClearStageBitRows facts settle 9).
- Which census files are linked and reachable.

## Order of work (after the rulings)
1. Lists and channels' SNES-form data (everything else consumes it).
2. Map and colours (stages), then rooms' build-time data, then the tile effects.
3. Sprite cells.
4. Scenes, the file screen's waves first.
Parallel agents only on disjoint files; each change built and proved by a run from fresh power-on states.
