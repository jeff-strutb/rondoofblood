# obj2 and the sprite-cell side of the sprite engine: inventory and native plan

Read-only inventory, working tree of branch snes-native, 2026-12-03. Nothing was built or run. Every claim cites file:line (snes/engine unless a path is given). "PCE" = PC Engine. The classification rule used (coordinator's addendum): a video-memory write is classified by its ORIGINAL VRAM address, never by the routine that does it: below $1000 the map, $1000 and up patterns, in stages $4000 and up usually sprite cells.

## 1. What it translates at run time

Everything below receives a PCE-form value and turns it into SNES form while the game runs.

### 1.1 The pattern directory (PCE pattern number -> SNES cell id)

- Frame data names PCE pattern numbers. The part record is `flags, dy, dx right, dx left, attr, cell low, cell high` (obj_sprites.s:379-410; built by tools/snes/engine/obj_build.py set_data:150-166, using the PCE alignment rules of part_cells:125-135). The pass forms `OS_P` = a PCE pattern cell 0-$1FF and looks it up in OD_DIR, a 512-word table "pattern cell -> local cell id" (obj_defs.inc:73, `OD_DIR = ENG_OBJ+$0200`). Reads: obj_sprites.s:419 (load-ahead walk), 563 and 615 (the draw walk).
- Input form: PCE pattern number (VRAM word address >> 6). Output: a per-profile local id (1-2047, 0 = blank), then OD_SLOT id -> ring slot (obj_defs.inc:74), then a VRAM address `OV_BASEW + (slot&$78)*64 + (slot&7)*32` (obj_sprites.s ObjQueueLoads:1356-1440, address math from ~1430).
- The directory is filled by `ObjSelectProfile` from the profile's initial pairs (pattern cell word, id word) (obj_cells.s:287-303) and rewritten by lists (1.2) and copies (1.4).

### 1.2 List-driven cell loads: `ObjLoadList` (obj_cells.s:426-510)

- Input: A = the ORIGINAL's VRAM list number (the number VramListFromIndex takes: $00-$7F shared table, $80+ the stage's own table; obj_NOTES.txt "PROFILES").
- Output: indexes the profile's list table (OV_LISTSP, obj_cells.s:457-472), then for each (pattern cell, id) pair writes `OD_DIR[pattern cell*2] = id` (obj_cells.s:480-489). With the display on it also sets a pending bit per pair (`ObjPendSet`, obj_cells.s:513-541; called at 494).
- No cell is loaded here; cells reach video memory later by the ring (ObjResolve obj_sprites.s:975, ObjCellAlloc:1065) and the load-ahead (Obj2Ahead obj2_ahead.inc:13, Obj2AheadCell:73, ObjFrameTail obj_sprites.s:245).
- Related per-load setup: `ObjStageLoad` (obj_cells.s:21: BgrStage/BgrCharacter -> profile), `ObjSceneLoad` (:43: scene number, with the 95 special case for scene $5E in stage $0C), `ObjOldCardLoad` (:68, never called), `ObjSelectProfile` (:79: sets the sprite sets, the cell table, the lists, PH_PSETS, pins; builds OD_DIR; resident load `ObjResidentLoad` :549).
- The profile tables are made at build time from the disc's pattern memory (obj_build.py make_profile:219-290: `init` pairs from `vram[p*64+i]`, `listed[n]` pairs from `video.tables`). Cell conversion PCE words -> SNES 4bpp tiles is already build time (cell_blob obj_build.py:110-122). What stays at run time is the NUMBER-keyed indirection: list number -> pairs, pattern number -> id.

### 1.3 Run-time pixel editors addressed by PCE VRAM word address

All of these take the original's word address (zBiosCl-Ch, zTemp08-09, or A/X as low/high) and convert it to a dynamic cell and a byte offset.

| Routine | PCE-form input | SNES output | file:line |
|---|---|---|---|
| `Obj2DynBind` | pattern cell A (= address >> 6) | binds one of OBJDYN_N=96 dynamic cells (128 bytes each, BW-RAM $43:1000-$3FFF), copies the ROM cell through an S-CPU IRQ fetch, sets directory id `OBJDYN_ID0 + d` ($07A0+) | obj2_dyn.s:230-383, Obj2CellFetch :388 |
| `Obj2WordPlace` | word index 0-63 in the cell (plane = i>>4, row = i&15) | byte offset d*128 + (row&8)*8 + (row&7)*2 + (plane&1) + (plane&2)*8 (left tile byte; right tile byte at +32) | obj2_dyn.s:676-712 |
| `ObjVramWriteWord` | A low byte, X high byte, zBiosCl-Ch address (stepped +1) | high byte -> left tile byte, low byte -> right tile byte; cell dirty | obj2_dyn.s:612-672 |
| `ObjVramReadWord` | zBiosCl-Ch address | reads the dynamic cell, or has the S-CPU copy a PAGED ROM cell to scratch OBJSCR to read one word | obj2_dyn.s:982-1075 |
| `ObjVramOrWord` | as WriteWord, ORs | same | obj2_dyn.s:917-975 |
| `ObjVramOrRun16` | 16 words from StageMaskBuffer, mode 0/1/2, address in zBiosCl-Ch | ORs into one or two cells via Obj2PlaceTab | obj2_dyn.s:786-910 |
| `ObjVramWriteCell` | zBiosCl-Ch cell address, zTemp00-02 far pointer to 64 PCE words | writes a whole dynamic cell | obj2_dyn.s:1085-1165 |
| `ObjVramClearCells` | zBiosCl-Ch first cell, A count | zeroes cells (DNEW=2: no ROM copy) | obj2_dyn.s:1168-1231 |
| `ObjVramPatternPlace` | A/X an address | tests PH_PSETS[address>>6] to decide "sprite place or tile place" | obj2_dyn.s:717-780 |
| `Obj2WordsShift` | zBiosCl-Ch cell address | erosion: left-tile bytes >>1, right-tile bytes <<1 (the original's "low byte shifted left, high byte right", asm/rondo/object/pickup_b.s:44-72) | obj2_dyn.s:34-100 |
| `Obj2WordsAnd` | zBiosCl-Ch, zTemp00 row phase, zTemp01 low mask, zTemp02 high mask | rows r&3 = zTemp00 ANDed in all four planes (asm/rondo/object/dissolve_b.s:120-165) | obj2_dyn.s:105-205 |
| ErodePattern* (15), ErodeVramWords* (15), DissolveWords* (6), DissolveStep* (5), MaskVramWords0AA0, MaskVramWords0D6C | a table of PCE VRAM word addresses per routine (e.g. `.word $5000,$5040,...`) | tables hold PCE addresses; each calls Obj2WordsShift/And, MaskVramWords0D6C does read-AND-write of 4 words $10 apart | obj2_tabs.s:11-523 (made by tools/snes/engine/obj2_build.py); e.g. :101 ErodePattern05CA41B, :115 05CC058, DissolveStep0E0B7ED ~:322, MaskVramWords0D6C ~:495-523 |

### 1.4 VRAM-to-VRAM copy lists: `ObjCopyVram` (obj2_dyn.s:463-566)

Input: zTemp00-01 source word address, zTemp02-03 destination, zTemp04 words. Only when all are multiples of $40 (:497-501): it copies directory ids `OD_DIR[dst cell] = OD_DIR[src cell]` and sets pending bits (ObjPendBit :568-600). Returns C set when it did the sprite copy. Alias risk: a dynamic cell copied shares its pixel store (obj2_NOTES.txt OPEN 6).

### 1.5 Other PCE-address users of sprite pattern memory (found by original address)

- Menu text layer: `MenuTileAt_` (menu_core.s:256-318) takes a PCE VRAM place, tries the text-tile regions, else calls `ObjVramPatternPlace` (:319) and keeps the cursor `mvSprAt`; `SprWriteWord/SprOrWord/SprReadWord` (:503-530) swap zBiosCl-Ch (SprEnter/SprLeave :533-560); `MenuTileOrRun16_` (:565-586); `MenuTileClearCells_` (:590-598).
- Stage map cursor: the engine's map cursor `V_WR/V_RD` holds a PCE word address; `BgmGetAt` (bg_map_core.s:389) returns 0 for X >= $1000 and `BgmPutCur` (:407-415) drops writes >= $1000, except in MODE3 where `BgmAndWord/BgmOrWord` (bg_map_core.s:1090-1110 region) send >= $1000 to `BgmObjWord` (:1132-1190), which calls ObjVramReadWord/WriteWord at 1143 and 1170.
- MODE3 also keeps a PCE pattern memory model for BACKGROUND tiles: `vram_mirror.s` (granules keyed by PCE word address $1000-$7FFF) and `vlist_m3.s` (the original's VRAM command streams run as converted code, writing to the map, the mirror, or nowhere). That is another subsystem's, but it runs on the same list numbers as ObjLoadList (vlist_run.s:579 then :587-600 VmRunNumber), so sprite-range words in a list are handled twice.

## 2. Call sites

Totals: 30 direct ObjVram* call sites in snes/engine, 27 pixel-op call sites in snes/game, 1 ObjCopyVram, 2 ObjLoadList, 1 ObjStageLoad, 1 ObjSceneLoad, 1 ObjFrameTail, plus 19 game callers of the list-copy hook and 14+ of the list-start entries (counts in 2.4). Counts by grep; "census" files hold per-overlay copies of the same routine.

### 2.1 ObjVram* (original address and form in the last column)

| file:line | routine | form passed |
|---|---|---|
| tally_bits.s:60, 67 | TallyBitRowsStep (Richter/Maria death sweep, original StageClearBitRows 152E:678) | ReadWord/WriteWord at zTemp08-09 + (zTemp0F>>4), 4 words $10 apart; death sweep walks the player's pattern cells $6080 + $40k = cells $182.. (tally_bits.s:1-6) |
| tally_draw.s:31, 44 | TallyCellRows (original TallyCell12CF 6B:948E) | word address $5000-based, read-OR-write of 8 rows of plane `shade` (rows 8-15) |
| tally_draw.s:66 | TallyRevealWords | WriteWord of 16 words (one plane) at zBiosCl-Ch |
| tally_draw.s:295 | TallyClearCells | A blocks: $5000 (14 cells), $5400 (12), $5D80 (10) |
| tally_banner.s:102 | WriteBannerGlyph093A / DrawGlyph0ECC (original 093B:022) | WriteCell, address from `TallyBannerPlaces` ($0C00-$0FFF = cells $30-$3F) |
| tally_banner.s:132 | TallyClearBanner | ClearCells $0C00, 16 cells |
| hud_digits.s:59, 68, 84, 91, 109, 112 | StageDrawDigit152D / 3CD (original 152E:1E9, 03CE:47A) | address from `StageDigitAddresses3CD` (6B:8D09), HUD sprite pattern words (cells $180-$19F, hud_digits.s:25-30), 5 words per digit, read-modify-write of bit fields |
| bg_map_ops.s:68, 77, 89, 96, 110, 113 | BlendStageTileRows (original 024E:584 6B:8D84), MODE3 branch | address from `BlendRowAddress` = V_WR after `SetStageTileVramAddress` (game/map_draw.s:21; table `StageTileVramAddress` 6B:8E96): $6448 $6408 $6048 $6008 $6546 $6506 (coordinator). These look like map writes (they go through the map cursor) but are sprite pattern writes, cells $180-$195 (HUD: $6008 = cell $180, $6546 = cell $195) |
| bg_map_core.s:1143, 1170 | BgmObjWord via BgmAndWord/BgmOrWord (:1090, :1100) | PCE word address in V_RD / V_WR >= $1000 |
| menu_core.s:319 | MenuTileAt_ | PCE address of the text/letters cursor |
| menu_core.s:507, 513, 519 | SprWriteWord/SprOrWord/SprReadWord | cursor `mvSprAt`, called from MenuTileWriteWord_ :398, MenuTileReadWord_ :434, MenuTileOrLow_ :476 |
| menu_core.s:576, 597 | MenuTileOrRun16_, MenuTileClearCells_ | cursor, mode 0-2 / cell count |
| obj2_tabs.s:507, 514 | MaskVramWords0D6C | zTemp08-09 base ($3F00 + record byte, stage 08) + (zTemp0F>>4), +$10 per plane (game/stage08_calls_c.s:4692-4731) |

### 2.2 Routines that reach those through the menu tile layer (sprite only when the ORIGINAL address is a sprite place)

MenuTileAt/Fill/WriteWord/OrLow/OrRun16/ClearCells callers: menu_scene.s 35, 41, 78, 89, 133, 188, 215; menu_glyph.s 201, 218, 279, 284-294, 333, 346, 352, 378, 384, 404, 410; menu_continue.s 34, 39, 56, 77, 91, 139, 144, 250, 275, 320; menu_text.s 351, 355 (34 sites). The ones that land in sprite cells by original address:
- Scene $58/$5A text: line places $7000 $7400 $7800 $7C00 $0800 $0C00 (scene_text_c.s data, obj2_NOTES.txt:193-209), five pattern rows at $7000 (`Scene58LoadPatternsHw` menu_scene.s:~196-230, macro LOAD_PATTERNS ~:193-230), `TextStartVramHw` clear ($400 words) :24-40, `TextGlyphVramAddress` :44-64, `TextDrawGlyph` :80-110 (original asm/rondo/menu/scene_text_c.s:236), `TextPatternsCopyHw` :116-130. Six live lines = 96 cells.
- Continue-screen letters at $6E00 + $40 per letter: `WriteLetterColumn` (continue_screen.s:183, snes menu_continue.s ~:34-95), `MariaLetterReveal` (continue_screen.s:391, menu_continue.s ~:130-150 and :250-325, writes 128 words of two planes from StageMaskBuffer).
- Title glyph rows: ClearVramBlockWipe menu_glyph.s:279-296 (16 cells), OrBufferIntoVramLow :330-350 etc.

### 2.3 The stage fade at $6C00/$6D40/$6D80/$6DC0 (coordinator's addendum)

- Original: `StepStageEndingFade` (asm/rondo/object/stage_ending.s:83, 024E:866) reads four-byte rows (address, columns, step) from `StageEndingFadeRows` (6B:9056); the disc bytes (game/stage_programs_census_c.s:3662-3663) are: ($6C00, 5 columns, step $40), ($6D40, 1, $40), ($6D80, 5, $80), ($6DC0, 5, $80). It calls `MaskVramRowsRandom` (asm/rondo/system/stage_vram_mask.s:1, 024F:0B1) once a column: reads $80 words (2 cells) from the address into StageMaskBuffer, masks rows with zRandom2/zRandom3, writes back.
- Native-side state: `MaskVramRowsRandom` (bg_map_core.s:2453-2520) reads through `BgmGetCur`->`BgmGetAt` (:389, returns 0 for >= $1000) and writes through `BgmPutRaw`->`BgmPutCur` (:407, skips >= $1000). From reading the code, the fade on these sprite cells reads zeros and writes nothing: its sprite-cell effect is NOT DONE (not run to confirm). It is not in obj2_NOTES' DONE list.
- Callers of the PCE-address routine: game/stage_ending.s:147 (StepStageEndingFade :109), game/stage06_calls_c.s:234 (same table, `MaskVramRowsByLevel0A8FRuns` @disc 6B:9056, stage06_calls_c.s:49), game/stage_programs_census_b.s:2107 (026F), game/stage_programs_census_c.s:861 (031F), engine/bg_load_alias.s:45-47 (026F/031F jump to it). 5 sites.

### 2.4 Every other entry into this subsystem

- `ObjLoadList`: vlist_run.s:579 (VlRunList, called from vlist_run.s:360, 418, 428, 1059), bg_load_alias.s:105 (JUMP; VramListFromIndex and the 30 VramListFromTable* aliases). Game callers of VramListFromIndex: game/list_channels_census.s:36, 73, 200, 237, 364, 401, 528, 565, 692, 729, 853, 890, 1014, 1051; game/front_end_copies.s:32, 69, 211 (VramListFromIndex0111, VramListFromTableB). The list number comes from the game's own data (object fields, section start tables, channel kinds).
- `ObjCopyVram`: vlist_run.s:1157 (ListChannelVramCopy :1130). Game callers of ListChannelVramCopy: game/list_channels_census.s 145, 171, 309, 335, 473, 499, 637, 663, 801, 827, 962, 988, 1123, 1149, 1300, 1535, 1770; game/front_end_copies.s 141, 167 (19).
- `ObjStageLoad`: bg_load_room.s:672. `ObjSceneLoad`: bg_load_room.s:206. `ObjFrameTail`: kernel_sa1_frame.s:103. `ObjSelectProfile`: only the two above (obj_cells.s:39, 64, 74). `ObjOldCardLoad`: no caller.
- Game-side pixel ops (27 sites): ErodePattern 15 (pickup_b.s 65, 359, 650, 1221, 1239, 1533, 1827, 2397, 2415, 2989, 3007, 3298; calls_b2.s 39, 110, 195); DissolveStep 6 (calls_b7.s 267, 564; calls_b4.s 515; calls_b5.s 710, 869; calls_b6.s 882); DissolveWords 2 (calls_b13.s 272; stage05_objects_d.s 737); MaskVramWords0D6C 3 (stage08_calls_c.s 4720, 4725, 4731); MaskVramWords0AA0 1 (stage06_calls_c.s 3876).
- HUD callers (original addresses are sprite cells): `BlendStageTileRows*` 35 call sites (stage_census.s 18, stage_programs_census_b.s 4, _c.s 4, stage_tick.s 4, stage_tile_rows.s 4, bg_load_alias.s 1); `StageDrawDigit*` 8 (stage_b_census.s, stage_c_census.s, etc.). Tally: TallyCell/TallyBoard/TallyReveal 15; banner 3; TallyClearCells 1 (grep counts, file spread not itemised).

## 3. The native form

Ruling applied: no run-time translation of PCE addresses, no PCE pattern memory model. Each item names the original routine it is converted from. These are proposals for Jeff to rule on; none was built.

### 3.1 Sprite graphics and frame tables, built once

- Cells: SNES 4bpp 16x16 sprite cells are already made at build time (cell_blob obj_build.py:110-122: top two tiles then bottom two, with a colour mask). Keep. Dynamic cells keep the same 128-byte form (obj2_dyn.s header :1-12).
- Frame parts: the build resolves each part to a NATIVE CELL SLOT instead of a PCE pattern number. A stage/scene "cell set" is a dense array 0..N-1 of the cells the profile can ever show; a part stores the slot index (+ cols/rows), so the pass does `slot -> OAM tile` without OD_DIR keyed by PCE number. The renumbering is computed in obj_build.py where `named`/`psets` already exist (obj_build.py:262-275). OAM-ready frame data: parts also carry the already-computed OAM size bit, flips and priority (build tool already resolves facing, mirror and attribute: set_data :150-166).
- Cell loads from lists: a list becomes a table of (native slot, cell id) pairs applied to the slot array (what `ObjLoadList` does now at obj_cells.s:480-489, minus the PCE index). The game still calls it with a number; whether the number stays as an opaque index or the callers' data tables are rebuilt as native list ids is an architecture question (see 5).
- Per-scene/per-stage sets: profiles stay (obj_build.py:219; 91 profiles). Resident profiles (PH_RES) and the streamed ring stay as the load mechanism; their keys become native slot ids.
- VRAM-to-VRAM copies (ObjCopyVram): a build-time list of (slot, slot) native copy entries with the list-channel id, applied as a slot array copy. Source of truth is obj2_data.copy_entries (obj2_data.py:29-70).

### 3.2 Run-time pixel effects, done on SNES cells

Layout used everywhere (from obj2_dyn.s:131-134 and Obj2WordPlace :676): a PCE word is one row of one plane; its HIGH byte is the left 8 pixels (the SNES left tile's byte), its LOW byte the right 8; so every original word operation is a pair of byte operations at fixed offsets. Native code uses constant offsets, not an address-to-offset function.

- One cell per editable pattern, assigned at build: each editor's address table (`Obj2T_*`, obj2_tabs.s) becomes a table of dynamic cell numbers `d` (per profile). `Obj2DynBind`, the address -> directory lookup, and the S-CPU ROM fetch (obj2_dyn.s:388-415, ~0.4 ms each) disappear: the profile load (display off, as ObjResidentLoad does, obj_cells.s:549-664) copies those ROM cells into OBJDYN once, and the cells have fixed ring slots (pinned) so no ring lookup is needed.
- Erosion (original ErodePattern05CA41B/ErodeVramWords05CA43C, asm/rondo/object/pickup_b.s:25-72 and 14 copies): for the cell's 64 PCE words: low byte shifted left (right tile byte `<<1`), high byte right (left tile byte `>>1`). SNES: 16 left-tile bytes `lsr`, 16 right-tile bytes `asl`, times two row halves and planes = 128 bytes, as 16-bit ops with $7F7F/$FEFE (already what Obj2WordsShift does, obj2_dyn.s:34-100, minus the address decode).
- Dissolve (DissolveStep*/DissolveWords*, asm/rondo/object/dissolve_b.s:120-230; DissolveMask is game code): AND rows r&3 = phase with the mask pair, left byte `&= zTemp02`, right byte `&= zTemp01`, in all four planes. Native: byte offsets of rows with (r&3)==phase are build constants (row sets for phases 0-3 x 4 planes), loop over the cell's d from the cell-number table.
- Masks (MaskVramWords0AA0 asm/rondo/object/stage06_calls_c.s:3333; MaskVramWords0D6C asm/rondo/object/stage08_calls_c.s:4170): 0AA0 same as dissolve. 0D6C: four words $10 apart = four planes of one row; the offset byte `zTemp0F>>4` picks the ROW, the low nibble picks a mask pair from two 8-entry tables; native: row r of cell c at fixed offsets (plane stride 1/16 bytes), AND with the 8-entry byte masks (tables already in the disc, Obj2M0D6CLo/Hi obj2_tabs.s:495-498). Cells `$FC-$FF` in stage 08 (obj2_NOTES.txt:124-128).
- HUD digits (StageDrawDigit152D/3CD 152E:1E9 and BlendStageTileRows 024E:584): each place is a bit field inside 5 consecutive words of the HUD cell ($6448 $6408 $6048 $6008 $6546 $6506 for the blend). Native: build precomputes, per (place, digit 0-13), five (byte offset in the SNES cell, AND mask, OR value) patches from the original's glyph bytes (`StageDigitGlyphs3CD`, 6B:8D15 72 bytes; `StageTileRows`, 79:C534 80 bytes) so the run-time step is 5 byte read-modify-writes with no PCE word, no address table. The blend (roll between two digits, StageBlendStep 0-5) uses the same patches with two source rows (BlendRowValue bg_map_ops.s:125-160).
- Stage fade at $6C00/$6D40/$6D80/$6DC0 (StepStageEndingFade 024E:866 + MaskVramRowsRandom 024F:0B1): the table rows become four (cell number, columns, step) records; each column copies the cell pair's 256 bytes (2 cells = $80 words) to the mask buffer, applies MaskStageRowCopy/MaskStageRow (game code, snes/game stage_mask.s) per row-pair, writes back. The conversion of the original's word-buffer layout (StageMaskBuffer: 128 words of low/high bytes per two cells) to SNES byte layout is fixed (plane 0/1 interleave at +0/+1 per row, planes 2/3 at +16). The mask logic is the original's; only the buffer <-> cell transfer is new.
- Scene text (Scene58/5A TextStartVramHw clear; TextDrawGlyph asm/rondo/menu/scene_text_c.s:236; TextPatternsCopyHw; LoadPatternsHw): six line places x 16 cells = 96 dynamic cells (OBJDYN_N, obj_defs.inc:182). Build gives each line a fixed cell range and fixes the glyph write offsets; the glyph (already converted to SNES form at build from the System Card font, menu_font0.s/menu_font1.s) is ORed in at (column, quarter) byte offsets; the half-shift (`Scene58TextShiftGlyph` 6B:8970) is a 16-bit shift of the left/right byte pair per row. The five pattern rows copied to $7000 (320 words) become a build-time SNES cell block, DMA-copied into the line's cells.
- Continue letters (WriteLetterColumn continue_screen.s:183, MariaLetterReveal :391, with StretchLetterPlanes/TurnLetterPlanes game code): letter n owns a fixed dynamic cell (cells $1B8..$1BF, eight letters x 128 bytes); the letter patterns are stored SNES-form at build; the column write and the reveal's 128-word write to cells become byte stores at fixed offsets; Stretch/Turn operate on StageMaskBuffer in the original's word order, so either they are converted to the SNES byte order (build the buffer as SNES cell bytes) or a fixed 128-byte transpose runs once per step. This choice is open (5).
- Tally board (TallyCell12CF 6B:948E, TallyReveal; $5000 14 cells, $5400 12, $5D80 10) and banner glyphs ($0C00, 16 cells): fixed cell numbers from the build; glyph rows and the shade planes are byte writes at (plane, row) offsets; banner glyphs are ORed from the build-converted font.
- Death sweep (StageClearBitRows152D 152E:678 on $6080+$40k): the masks TallyBitLo/Hi (tally_bits_data.inc) are per-bit byte masks; row address becomes (cell k, row, plane) byte offsets.
- Sending: dirty dynamic cells go as two 64-byte VQ_OBJ records exactly as Obj2Reloads does (obj2_ahead.inc:150-256, budget 250 units each); the cells are pinned in OBJ VRAM so a reload is a fixed destination.

## 4. Dependencies

- Scenes: profile selection `ObjSceneLoad` from bg_load_room.s:206; scene text and letters need the scene profile to carry the text cell ranges (obj2_NOTES.txt:226 notes PH_PSETS naming them was NOT checked).
- HUD: hud_digits.s, bg_map_ops.s and bg_map_core.s depend on the MODE3 decision "HUD as sprites" (engine.inc:192-197, MODE3_NOTES.txt 5.5); non-MODE3 uses the BG2 HUD (hud_digits.s `.if MODE3`, bg_map_ops.s `.else` branch calling HudSetDigit). The HUD cells $180-$19F are excluded from stage profiles when MODE3 is off (obj_build.py HUD_CELLS :54, :258-260) and must be included when on.
- List runner: vlist_run.s (VlRunList :568, ListChannelVramCopy :1130) and vlist_m3.s (VmRunNumber) run on the same list numbers; vlist_build.py (tools/snes/engine/vlist_build.py) makes its programs.
- Palettes: obj_pal.s ObjPalAssign (obj_NOTES.txt section 0) uses the per-cell colour mask (`Obj2DynMask`, obj_defs.inc:182-190) so a dynamic cell keeps the mask of the ROM cell it was made from (erosion only removes pixels; text/letters/HUD bar edits add colours: their mask is `$FFFE` in the zero case, obj2_dyn.s ~:347-350). A native effect that adds colours must carry its mask from the build.
- Frame/blank budget: EngBudget/EngBudgetObj (250 units a cell), OA_CAP=3 cells a frame for the load-ahead (obj2_ahead.inc:3; the NOTES text says 12, the code says 3: unsettled), ObjFrameTail at kernel_sa1_frame.s:103, S-CPU IRQ cell fetch (kernel_scpu_main.s SCpuIrq, ENGINE.md section 6).
- BW-RAM: OBJDYN $43:1000-$3FFF (obj_defs.inc:181-183), ENG_OBJ $41:6000-$7FFF with OD_DIR/OD_SLOT/OD_OWNER/Obj2Dyn*.
- Data: obj_data_NN.s (75 files, ~2.35 MB, obj2_NOTES.txt:183), obj_cell_NN.s (paged cells).

## 5. Size and what could not be settled

Size (current code, lines): obj_cells.s 664, obj2_dyn.s 1231, obj2_ahead.inc 256, obj2_tabs.s 523 (generated), obj_defs.inc 216, obj_sprites.s 1728 (the directory reads at 419/563/615 and ObjQueueLoads :1356), obj2_NOTES.txt 255, obj_NOTES.txt 141, obj_build.py 649, obj2_build.py 267, obj2_data.py 140.

Call sites to change if the PCE address/number forms are removed: 30 ObjVram* sites in engine (2.1), 27 game pixel-op sites (2.4; changing the editors' tables changes none of these call lines if the routine keeps its name and takes the X pattern index), 5 stage-fade sites (2.3), 34 menu tile sites (2.2, text/letters only), 1 ObjCopyVram, 2 ObjLoadList entries plus 17 (14+3) list start sites and 19 copy sites if the list numbers are renumbered, 3 load sites. The pixel-op sites could stay unchanged: they pass X = pattern index. The sites that pass addresses (tally, HUD, menu, banner, fade) must change.

Not settled (stated plainly, nothing guessed):
1. List numbers: they are the original's data (object fields, section tables). Keeping them as an opaque index into a build-made table is cheapest; renumbering them in the game data is native but touches the census files. This is Jeff's call (architecture).
2. Whether the stage fade ($6C00...) and the other sprite-address writers in MODE3 actually do nothing today: read from bg_map_core.s:389/407, not run.
3. Whether the 5 pattern rows at $7000 and the six text lines fit the profile's dynamic-cell and VRAM allocation with the HUD cells present: 96 cells fill OBJDYN_N exactly (obj2_NOTES.txt:206-220).
4. Stretch/TurnLetterPlanes buffer byte order for the continue letters (3.2).
5. The F > 21 cells per object frame cases (obj2_NOTES.txt 1.4-1.5, 75 profile rows in build/snes/engine/obj/bounds.txt): not a PCE issue; unresolved by this plan.
6. OA_CAP: obj2_ahead.inc:3 says 3, obj2_NOTES.txt:1.3 says 12; which is current was not determined.
7. The census game files (list_channels_census.s, stage_census.s, ...) may be per-overlay copies not all linked at once; which sites are live was not determined.
8. The old System Card profile (U=0, no pixels) is unreached (menu_title.s OldCardMain returns at once); nothing to convert.
