# Native rooms: data format and routine contracts

Generator: `tools/snes/native/rooms.py` (output `build/snes/native/rooms/`). Engine: `snes/native/rooms.s`. Nothing is wired into existing files.
Meets the architecture: every translation of the original's data (pattern words to 8bpp pixels, colour entries to CGRAM entries, map words to SNES words with
flips, effect source rows to prepared frames, block words to SNES words) is made in `rooms.py`; `rooms.s` only chooses which prepared piece goes where and when.

## 1. Colour layout rule: `stage_cgram(stage, character)`
Entry 0 the backdrop. The stage's original background entries (palette * 16 + index 1-15), union over all the stage's rooms, ascending: the first 127 get CGRAM
1-127, the next 8 get 128 + 16p for p = 7..0, then 128 + 16p + 1..15 for p = 7 down (a whole sprite group per 15; `groups_taken`). Function `cgram_of_entries`.
The union (`Stage.entries`) = every non-zero index of every word of every room (screens + the stage's tile-script words + the rows effect's map words), every
frame of the three tile effects (all states), and the animated tiles' indices (vlist's `animated.json`, as `bg_load_build.animated_needs`). The colours
builder must use that same union. Differences from measure_colours.md (screens + script words + animated only): stage 02 204 (was 202), stage 07 205 (was 158;
the rows effect's frames draw 47 more entries; groups 5, not 2); every other stage equals the measure (00: 127/131, 04 208, 05 63, 06 192, 0A 196, 0E 215 ...).

## 2. Tiles
8bpp, 64 bytes: word r planes 0 (low byte) 1 (high), word 8 + r planes 2 3, 16 + r planes 4 5, 24 + r planes 6 7; bit 7 the left pixel; a pixel = the CGRAM entry
(0 transparent). Slot 0 blank. Identical grids share a slot; a grid whose X and/or Y flip is another room tile's shares it: the map word carries bit 14 (X) and
bit 15 (Y); palette bits 10-12 and priority bit 13 are 0. Slots are in order of the sorted PC Engine words that first need them (static), then the effect tiles.
Effect tiles (stage 02 tiles $180-$18E, stage 05 $176-$181, stage 07 $200-$205: `bgfx_data.tile_class`; every word of those tiles, any palette) each get their own
slot after the static ones, no flips, image = the section's start pattern. Words of tiles >= $800 or past video memory are blank (as room.py).
Result over the 834 loads: max 640 tiles (stage 04: 634; stage 09 step 1 entry 3 split to 640; stage 0: 202), 124 loads over 384 (all GENERAL stages).
A room over its profile's tiles (640 GENERAL, 384 STAGE0) is split by camera key, section 6.

## 3. Room record (ROM, `RoRoom_SS_C_step_ENTRY`, 30 bytes; `RN_LISTS` 27 ptr3: format_lists.md)
`RN_TILES` 0 ptr3 MSU: slot images, slot 0 first | `RN_TILES_LEN` 3 word bytes | `RN_NTILES` 5 word | `RN_CGRAM` 7 ptr3 MSU 512 bytes CGRAM 0-255 as the section starts
(entries the stage layout does not own 0) | `RN_OBJRES` 10 byte sprite groups the layout takes (to BgRoom+BgrObjRes) | `RN_FLAGS` 11 | `RN_BLOCKS` 12 ptr3 MSU 16,384
bytes: 512 blocks x 16 SNES words (index = bank bit * 256 + block number; a block with a word the room has no slot for is 0: all blocks of the room's screens are
present, 51,128 of 51,128; other blocks only when all 16 words are in the room's set) | `RN_COLL` 15 ptr3 MSU 16,384 bytes: the stage's 512 blocks x 16 ORIGINAL words
(the game's collision form: terrain.s reads bits of the original word; the same format as bg_map's BGM_SET) | `RN_FX` 18 | `RN_SCRIPTS` 21 | `RN_REGION` 24 (ptr3, 0 none).
Index: `RoomStageSlotOf` (256 bytes by stage id), `RoomStageIndex` (3 bytes a (slot, character)) -> `RoIdx_SS_C`: byte steps, byte entries, ptr3 per (step * entries + entry),
the same scheme as BgStageIndex. Units: ROM `RoD000..` (32 KB), MSU `RoM000..` (64 KB virtual banks); text `ri000.s`, `top.inc`. MSU units must be placed as virtual
banks named by the labels (the wiring of rondo.msu is the build's, not done here).

## 4. Collision and the map
No PC Engine form of the display map exists. The game's draws write both: SNES word into the shadow (`BGM_SHADOW`, dirty bits as bg_map.inc), original word into
`TerrainMap` ($42:4000, linear 64 x 64, row * 64 + column, as terrain.s reads). The room's screens are not stored: the game's own set-up draws them block by block
(`RoomBlockDraw`), as the original does (rooms.py checks every block of every screen has its words).

## 5. Tile scripts (`RN_SCRIPTS`)
The stage's OverlayTileScripts tables [group][item] (read from the stage's own overlay, so both overlay builds work), flattened (jumps followed, attribute ops folded):
word groups; word group-table offsets; per group word item offsets; streams (offsets from the start). Stream: word cell (row * 64 + column), then ops: $01-$7F n,
n x (word SNES, word original); $80 next line (cursor = line start + $40); $81 + word cell; $00 end.

## 6. Effects (`RN_FX`) and routines
`RoFx`: 4 x ptr3 class descriptors (0 none), ptr3 rows map table. Class: word runs, word states, runs x (word slot, word tiles, word byte offset in a state's block),
states x ptr3 (the state's block in the stage's frame blob, ROM, 64 bytes a tile in the stage's key order). Classes: 0 water rows (16 states: the phase), 1 water merge
(4 states: phase & 3), 2 wave (32: the original's argument A & $1F), 3 rows (32: A & $1F). States are indexed by the original's argument itself. The runs are maximal
runs of consecutive slots with consecutive frames (one BG record each). The rows map table: 32 states x (8 SNES words, 8 original words) for row 63, columns 48-55.
Original timing: the effect routine is called where the original's object called its copy (once per game frame); the record goes out in that blank (VQ_BG).
- `RoomFxWater` A = phase 0-15 (CopyEightWordsToVram051B + MergeEightWordsToVram051B), `RoomFxWave` A (CopyWaveColumns093A), `RoomFxRows` A (CopyEightVramRows0BFF; also
  writes the 8 map cells with `RoomMapPut`). Exit C set = a record was refused (the next call sends its own frame).

## 7. Region (`RN_REGION`), only rooms over their profile
Two tiles whose 64 x 64 blocks no camera key's window shows together (room2_regions.word_windows, margin 256 with a raster effect) share a slot; pairs only, as many as
needed (smallest windows first). Descriptor: word kx0, ky0 (signed), byte nkx, nky, word nshared, byte keybytes, word startx, starty (key less kx0), ptr3 shared slot numbers
(words), ptr3 pool chunk table (ptr3 per 256 tiles; tile 2 i = A, 2 i + 1 = B of shared slot i), ptr3 key row table (a ptr3 per key row; row = nkx x keybytes, 2 bits a shared slot:
0 neither shown, 1 A, 2 B). `RN_TILES` holds the start key's tiles. Routine `RoomRegionFrame` (once a frame): key as room2_region.s; on a change sends the wanted tile of each
shared slot that holds the other. Stage 09 step 1 entry 3 (both characters): 697 tiles, 57 pairs, 640 slots, 3,072 keys of which 196 show a shared tile.

## 8. Engine routines (snes/native/rooms.s; BW-RAM variables $40:7500-$75FF, CGRAM scratch $40:7600-$77FF)
- `RoomFind` (zStage, zField82, zField83, zCharacter) A 0 found: RmRec. `RoomLoad` (RmRec, screen off): tiles (BULK records of 256 tiles from MSU to VRAM word 0), BG1 map clear
  ($3000 stage 0, $5000), CGRAM image into EngCgram (0-127, the eight 128 + 16p, the whole groups taken) and PalDirty, block table to BGM_BLK, collision words to BGM_SET, TerrainMap,
  TerrainList, BGM_SHADOW and dirty bits cleared, effect/script/region state.
- `RoomMapPut` A SNES word, X cell, Y collision word. `RoomBlockDraw` = CopyTileBlockToVram's entry/exit on SNES words + collision words. `RoomRunScript` A item, Y group.
- Bank $42 `TerrainMap`, `BGM_*` as bg_map.inc. Requires `FrameMapFlush` to stay bg_map's.

## 9. Overlay builds (coordinator's finding, 2026-12-03)
Nothing built here reads the stage overlay's tables past $933F by a fixed address: tile scripts are found through the overlay pointer at $8014, the level maps and entry
records through the code operands (sections.py), the blocks from banks $73/$74. Checked on the disc: first build (bytes $93B0 = BD D0 93) = zStage 00 02 04-0B 0E; long build = 0C 10
and 82-8E. `snes/game/terrain.s` TerrainTileHandler jumps through one `TileHandlers` table loaded from `6B:971A` of scene 5 (first build): for the long-build stages that table's
values ($9A2C build: 64 9A 71 9A ...) differ from the first build's (52 97 5F 97 ...), so those stages would use the wrong handlers; `player_tile_probe.s` only names $9A2C in comments
(its code jumps to TerrainTileHandler). Not edited. The collision words here (block words) do not depend on the overlay build.

## 10. Not settled
- Blocks not in a room's screens: present only when all their words are in the room's tile set (stage minimum 24 of 512, maximum 455); blocks the game draws from tables outside the
  screens and the scripts are not known (a block with a missing word is blank).
- Settled 2026-12-03 (format_lists.md): list-written tiles get own slots, list map words are placed, rooms start from the entry's stream lists. Stage 04's 634 leaves 6 slots; if those tiles must be unshared the
  load needs the split as well. The words need `stage.room_info`/`build_room` `snes` (word -> SNES word) as an API.
- Region timing: a one-key step can need up to 34 tiles (upper bound), about 4,200 budget units, more than a blank's share; the pass spreads them over frames and a tile can arrive late.
- Colour values: the CGRAM image is the section's start colours; fades/flashes are the colours builder's. MSU unit placement and the index wiring are not done.
- Stage 07's rows map write at row 63 happens only for rooms holding rows effect words.
