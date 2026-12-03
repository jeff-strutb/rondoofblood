# Scenes and the menu layer: inventory and native form

Read-only inventory (nothing built, nothing run). Paths are under snes/ unless they start with asm/ or tools/. "Not settled" marks what I could not establish from the repository; nothing is guessed.

## 0. Scope facts

- Scene numbers the game loads (CALL LoadSceneScript, game/game_mode.s and game/stage_load.s): 4/6 front end (game_mode.s:565-568), 5 (336, 405, 447, 678, 725), 7/8/9 attract/ending (354-359, 429-434), 2/3 (153-156), 0A/0B (147-150), 0C/0D (141-144), 0E/0F (135-138), 5C/5D (81-84), 5E (112-113), plus the stage entries (stage_load.s:101-104, 189-198). That is 33 call lines (28 in game_mode.s, 5 in stage_load.s).
- Worlds of scenepic (engine/scenepic_NOTES.txt:25-26): 0 front (scenes 4,6), 1 ending (7,8,9), 2 scene 02, 3 scene 0A, 4 scene 0C, 5 scene 0E, 6 scene 58, 7 scene 5A, 8 scene 5C, 9 continue.
- The scenes' lists, copy lists and scripts are disc data (overlays at 6B/6C); the copy-list table ChannelCopyLists00C5 is only a symbol at asm/rondo/system/list_channels.s:12 ($829F), its bytes are not in the repository text. So per-write address classes below come from the converted code and notes; the per-list classification of the disc lists is NOT SETTLED here (section 3.0 says how to settle it).

## 1. What the scene path does at run time today

All of it is PC Engine form in, SNES form out, at run time or from a build-time snapshot.

engine/scenepic_core.s (1,135 lines, with engine/scenepic_defs.inc 80 lines):
- ScenePicLoadWorld :47 sets the scene VRAM profile (BGMODE 1, BG1SC $43, BG1 map $4000 64x64; :55-70), clears the menu shadow, sets mvPalMap to identity 0-7 and $FF 8-15 (:122-135, the PCE palette number -> SNES palette map), clears the BG1 map (ClearBg1Map :137). SelectWorld :186 picks the world's tables. MenuSceneInit/MenuSceneLoad :226-227 map scene number -> world; 19 MenuSceneLoad_NN entries are generated in engine/scenepic_idx.s (6,564 lines).
- ScenePicList :249: list number -> prebuilt "unit" (a snapshot of the cells that list writes). DrawIndex :297, StageUnit :373 (MsuFetch of the unit into BW-RAM $42:6300), DrawUnit :429 (records to VRAM word $4000+index through queue 0 if <=192 cells, else screen off and bulk), ShadowRecord :611 / ShadowFull :698 (the PC Engine words kept in the menu shadow for the front end and continue). Returns C set when the list has no unit, A nonzero when the list also writes sprite patterns (caller then runs ObjLoadList).
- LoadSet :722 loads a "set" (up to 1,023 tiles, tile numbers renumbered through a tile-number table, LoadLut :887 -> MenuLut), LoadPalettes :966 (PCE palette P -> SNES palette through BgPalMapPalettes :1036 or a 1 KB entry map through BgPalMapSet :1039; the 16-byte table also copied to mvPalMap :1017-1028), LoadRegions :1051 (the five text-tile regions PCE place $1400 $45C0 $4C00 $49C0 $7000 -> SNES words $2C00-$3C00, tables RegionPce/RegionSnes :39-42: PCE tile places -> text regions).
- ScenePicBand :283 (oversize pictures cut in bands; per scenepic_NOTES OPEN 1 and MODE3_NOTES.txt:146 it has no caller), ScenePicClear :170.
- Sets/units: 55 sets, 147 units, 38,194 tiles, 183,425 cells in 59 data files (scenepic_NOTES.txt:19-20, 117-118; build/snes/engine/scenepic/report.txt last line: 59 files, 400 items, 1,737,599 bytes). 12 of 16 ending sets and 3 others are "mode F" with approximate colours (scenepic_NOTES.txt:36-37, OPEN 2). Built by tools/snes/engine/scenepic_build.py (782 lines), which freezes pictures from a model of video memory.

engine/menu_core.s (871 lines): a PCE-form map shadow (MenuCursor_ :35, MenuPutCell_ :113, MenuGetCell_ :136, MenuSetLow_ :156, MenuFillCells_ :192, MenuClearMap_ :227) and 5 text-tile slots (MenuTileAt_ :256: PCE tile place -> region slot or, if none holds it, obj2's sprite-cell write via ObjVramPatternPlace :317; MenuTileWriteWord_ :371, MenuTileReadWord_ :410, MenuTileOrLow_ :446, MenuTileFill_ :488, MenuTileOrRun16_ :565, MenuTileClearCells_ :590). MenuFrame_ :607 flushes the dirty shadow each frame: MenuSendRow :728 converts every dirty cell tile t -> MenuLut word, palette p -> mvPalMap (&7), word = tile | p<<10 (the @cell loop), ring column = column & 63, queued as VQ_BG. This is real-time conversion of PCE map words.

Other halves, all taking PCE places/words:
- menu_text.s (422): file menu text: DrawSlotName, DrawSlotDetails, DrawSlotPercent, WriteHexByteTiles, RecolorTextRun, BlankTextRow, FileMenuEraseStartRow, DrawEntryPlace/Tiles, NameTypeCharacterDraw, ShowNameCursorDraw, NameBackspaceDraw (exports in menu_text.s; the map writes are MenuPutCell calls, e.g. :36, :79, :122-125, :165, :196, :258, :286, :332, :386, :402, :418; palette recolour through MenuSetLow :215). Places are (row, column) converted from PCE BAT addresses by menu_tables.py with row = place>>6 (menu_b_defs.inc MENU_PLACE_SHIFT).
- menu_glyph.s (440) and menu_font0.s/menu_font1.s (94 + 94 lines, 62,298 bytes of glyph data): BiosExGetfnt (the card's ex_getfnt, Shift-JIS -> 12x12 glyph into StageMaskBuffer), glyph rows into the text regions or sprite cells (WriteGlyphRows :208, OverlayGlyphRows :362, OverlayGlyphRowsBoth :394, ClearVramBlockWipe :270, WriteGlyphMapRow :226).
- menu_scene.s (262): Scene58/5A text halves (TextStartVramHw, TextGlyphVramAddress, TextDrawGlyph, TextPatternsCopyHw, TextGetFontHw) and Scene58/5ALoadPatternsHw (:228, five rows to PCE place $7000 = sprite cells), MenuBulkAdd :239, MenuSetVar :257; Scene*LoadBanksHw and *StepMapHw are no-ops.
- menu_continue.s (336): ClearVramRows :26, SetVramAddressXY :47, WriteLetterColumn :62, MariaLetterReveal :96, ContinueFade :160 (fade of PalSaveArea), ContinueShowMenu :205, ContinueWaitMaria :229, CopyWordsToVdc0111 :304. Writes to PCE place $6E00 (letters) go to obj2 cells through MenuTileAt.
- menu_title.s (91): TitleTileRowsHw :18 (two rows of cycling tiles at the folded column 96-97), TitleTileWrite :42, MirrorVramBlock :57 (counts a frame and clears the object; the block was to be baked in).
- Not scene-layer but the scene's moving parts today: bg_pal (TitleCycleColours, ColourWritePaletteWork, ColourFadeSaved, EndingEffect*), bg_raster_main.s (HDMA bands from the original's raster effects), vlist_run.s (channels).

Channel/list path: the game starts lists with VecStartListChannel0Kind2 etc. (game/channels.s:21-138) and RunListChannel0111 (game/front_end_copies.s:22-175, original asm/rondo/system/list_channels.s) steps kind 1 sequences, kind 2 single lists and kind 3 copy lists, calling VramListFromIndex0111 (:207) and ListChannelVramCopy. In the engine, VramListFrom* names (engine/bg_load_alias.s:60-100) and VlRunList (engine/vlist_run.s:563-575) first call ScenePicList (snapshot unit) then ObjLoadList. ListChannelVramCopy (vlist_run.s:1127-1172) is a stub that forwards to the sprite engine's ObjCopyVram; its own header says no native data exists for scene tile copies (OPEN 6, :1127-1128): so scene tile animation does not move on screen today.

## 2. Call sites into it

Engine hooks (5): engine/bg_load_room.s:209 (LoadSceneScript -> MenuSceneLoad, A = scene number); engine/vlist_run.s:573 and engine/bg_load_alias.s:97 (ScenePicList with the PCE list number in A); engine/bg_map_core.s:2207 (ScenePicClear); engine/kernel_sa1_frame.s:82 (MenuFrame each frame in the scene profile).

Game code into the menu-layer halves (86 call/jump lines found by grep of the exported names in game/*.s; value form passed in brackets). Full list was gathered mechanically; per file:
- game/continue_screen.s (6): :75 ClearVramRows [X,Y = PCE place $6E00 low/high, A = rows 8], :211-217 WriteLetterColumn x4 [A = column count], :337 MariaLetterReveal.
- game/ending.s (1): :450 EndingLoadAdpcmBank.
- game/file_select.s (3): :65, :67 WriteGlyphRows, :598 ClearVramBlockWipe [zTemp08/09 = PCE tile place from GlyphPlaces].
- game/glyph_reveal.s (1): :77 BiosExGetfnt. game/glyph_text.s (5): :69 GlyphTileAddress, :98, :151 BiosExGetfnt, :211, :230 WriteGlyphMapRow [zTemp08 = PCE BAT place].
- game/name_entry.s (3): :38 NameTypeCharacterDraw, :62 ShowNameCursorDraw, :83 NameBackspaceDraw.
- game/file_menu.s (42): :316 FileMenuEraseStartRow; :372, 1639-1801 (13 lines) RecolorTextRun [PCE palette number]; :376, 1625 BlankTextRow; DrawSlotName :385, 1023, 1165, 1632, 1748, 1786, 3250; DrawSlotDetails :1160, 3245; DrawSlotPercent :1169, 1636, 1790, 3254; DrawSlotMarkAddress :1817; DrawSlotRecordAddress :1894; WriteHexByteTiles :1825, 1927-1931; WriteDimHexByte :1938-1942; DrawEntryPlace :2043, 2064; DrawEntryTiles :2073; FileMenuBlankFirstRow :2547; MapMenuOverlayBank :3685.
- Scenes 58/5A/0C/0E/02/5C (21): LoadBanksHw: scene_02.s:386, scene_0c.s:397, scene_0e.s:395, scene_58.s:486, scene_5a.s:385, scene_5c.s:448; StepMapHw: scene_58.s:45, scene_5a.s:857; LoadPatternsHw: scene_58.s:757, scene_copies.s:264; text halves: scene_text_c.s:70, 120, 133, 178, 188 and scene_text_c_b.s:118, 168, 181, 226, 236 (+ jumps :140, :240, :188, :288 into local labels).
- game/title.s (1): :266 TitleTileRowsHw [zTemp00 = tile number, attribute $31 added inside].

Total: 86 game lines + 5 engine hooks = 91 call sites. Indirect triggers: 33 LoadSceneScript lines (section 0) and 44 list starts by channel in the scene programs (title_steps.s:97,145; ending.s:272,515,1017,1181,2088; scene_02.s:173; scene_0c.s:184; scene_0e.s:172; scene_58.s:210,225,559; scene_5a.s:161,176,419; scene_5c.s:175,190; scene_copies.s:83,143,155; attract.s:266,279; continue_screen.s:599 [list $6C]; file_menu.s 20 sites at :209-215, 425, 480, 504, 565, 983, 1100, 1133, 1149, 1381, 1550, 2598, 3097, 3171-3177, 3192, 3227), plus 3 in front_end_copies.s (:32, :69, :211). The operand is the original's list number (PCE form) in A, from the script byte (`lda (<zScriptPtr),y`) or an immediate ($0D, $0F, $17, $18, $19, $1C, $6C, $0C...).

## 3. Native form

Rule applied: scenes are SNES data built once from the original's data (tiles in SNES 4bpp, BG map in SNES words, palettes as CGRAM, in the original's draw order); every moving part is a SNES routine. The original's list/copy-list opcode streams are not run and no PCE VRAM mirror exists; the build-time tool reads the original's lists and copy lists only to emit SNES-form per-frame data (e.g. a tile-animation table: SNES VRAM address, source in ROM/MSU, length, hold frames), and the game's channel start (VecStartListChannel*) becomes a call into a native "scene step" routine that is told a scene-local step number instead of a PCE list number. Where the game code passes a list number today (section 2) the converted call keeps the same game logic and gets a native routine bound to that number at build time.

### 3.0 Classes by ORIGINAL VRAM address (per write, per coordinator's request)

Class A map ($0000-$0FFF, BAT cell words); B pattern copy / tile (>= $1000, BG tile $100 = word $1000; PCE tile n = word n*16); C sprite cell (a place a sprite frame names, ObjVramPatternPlace, engine/menu_core.s:317); D colour (VCE writes, not VRAM). Class B vs C per list cannot be fixed from address alone ($1000-$7FFF holds both); it needs obj2's frame->cell table for the scene profile.

Writes I could classify from converted code (per write):
- Title: TitleTileRowsHw (title.s:257-266, menu_title.s:18): VRAM $0060 and $00E0, 4 words each (tile, $31) = A (map). Title picture list 0 = A + B (title is a 128x32 map, ex_scrsiz 3, title_steps.s:90-98). TitleCycleColours/TitlePaletteRotate = D.
- File menu: list $0D at entry (file_menu.s:208) = A+B; waves = tiles $144.. (word $1440+) rewritten by kind-3 copy lists on channels 7 and 6 (:210-215; MODE3_NOTES.txt:161-162) = B (pattern copy VRAM->VRAM, ListChannelVramCopy, front_end_copies.s:98-150). Text: strings via DrawSlot*/RecolorTextRun/WriteHexByteTiles = A map writes (menu_text.s MenuPutCell) with the glyph tiles written to PCE places $1400 $45C0 $4C00 $49C0 $7000 (64 tiles each; menu_b_defs, menu_text_NOTES.txt:25-29) = B for $1400-$49C0 and, for $7000, B/C not settled; ClearVramBlockWipe (file_select.s:598, 1024 words at a GlyphPlaces place) = B; BlankTextRow/FileMenuEraseStartRow (eight tiles over the row, file_menu.s:316-376) = A; RecolorTextRun = A (palette bits of map words); WriteGlyphMapRow (glyph_text.s:211, :230) = A. Pages: lists $0F $17 $18 $19 $1C $13 $12 $11 $1A (file_menu.s:504, 565, 1149, 1381, 2598) = A+B, scroll = register (FileMenuSlideLeft).
- Name entry: Name*Draw (name_entry.s:38-83) = A (map entry at the next place) and glyph patterns B (GlyphPlaces).
- Continue: list $6C (continue_screen.s:599) = A+B (+ C: report "sprite patterns also"); ClearVramRows at place $6E00 8 rows (:75) = C; WriteLetterColumn (:211-217) and MariaLetterReveal (:337) writes = C (menu_continue.s:3 says no region holds $6E00, goes to obj2 cells); ContinueShowMenu blanks 32 map cells at VRAM $0540 with $0110 (menu_continue.s:205) = A; ContinueFade = D.
- Story scenes 58/5A: text lines are sprite objects (asm/rondo/menu/scene_text_c.s); the line's pattern words go to PCE places $4000-$7C00 (menu_scene_NOTES.txt:3, scenepic_NOTES.txt:124 OPEN 3) = C; Scene58/5ALoadPatternsHw writes 5 rows x $80 bytes to $7000 (scene_58.s:757, scene_copies.s:264) = C; Scene58CycleLists/Scene5ACycleLists start lists $0C-$0F in turn (scene_58.s:556, scene_5a.s:416) = A+B (picture swap).
- Ending credit scroll: list $18+(frame&3) on channel 7 every frame (ending.s:515; EndingCreditScrollStart) = A (rows) + B; ending list 0 kind 3 on channel 7 (ending.s:1017) = B (copy list); lists 4/5/$0E/$0F/$10 played by EndingLinkAnimationA/B, EndingPlayList* = per-list, not settled.
- MirrorVramBlock (menu_title.s:57) = A (a block of cells mirrored in the attract).
- Stage endings (game/stage_ending.s StepStageEndingFade): masks VRAM rows with random bytes = A (stage BAT) - belongs to bg_map, not here.
- Every other list written by the scene scripts: the notes give totals only (65 of 147 units also write sprite patterns, ISSUES.md item 7; the scenepic tool classifies by "cells named by the BAT" = A and "pattern words that no cell names" = C). The per-list class table is NOT SETTLED in this pass; to settle it: parse each scene's list (tools/snes/assets/video.py) and tag each VRAM write by address (<$1000 A, else B if some BAT cell names the tile, else C), plus each copy list entry (source, destination, count) the same way. This is read-only analysis, one pass over 147 units.

### 3.1 Front end: logo, title, file menu, name entry (world 0, scenes 4/6 plus 5 and the menu overlay)

Data (build time, SNES form): BG1 map words (SNES tile slot | palette<<10 | flips) for the 26 units (scenepic_NOTES.txt:19: lists 0,1,2..$1C), tiles as SNES 4bpp (same 32 bytes as PCE, scenepic_NOTES.txt:30-31), CGRAM images per scene state, draw order = the order the scripts call the lists (read from title_steps.s:90-146 and file_menu.s call sites; the mapping list -> SNES unit is by build). Title map is 128x32 in the original: folding onto 64 columns is today's choice (scenepic_NOTES.txt:21-27); native form should use the SNES's own 64x32 two-screen layout with scroll registers (BG1HOFS) instead of the fold: decision for the owner, not mine.
Moving parts (SNES native):
1. Title scroll-in: TitleScrollIn (title.s:26) subtracts 8 from the X scroll per frame and calls TitleTileRows: native = BG1HOFS write from the scroll bytes (bg_raster FrameVideoSetup already does this).
2. Cycling title tiles: TitleTileRows (title.s:257): 2+2 map cells at (0,96),(1,96) get tile $96+((frame<<1)&$C) -> native = 4 map-word writes to the BG1 map (DMA of 4 words via queue), tile numbers are build-time SNES slots.
3. Title palette rotation/cycle: TitlePaletteRotate (title.s:222), TitleBlink (:50), TitleLogoFade (:116), TitleCycle (:161) -> CGRAM word writes (bg_pal ColourWritePaletteWork, already SNES colours, COLOUR_NATIVE.md).
4. Title wipe: TitleWipe (title.s:70) raster effect 1 at line $10 -> HDMA scroll table (bg_raster, effect 1 converted).
5. Logo/list sequences: kind 2 lists on channel 0 (title_steps.s:97, 145) -> map+tile DMA of the SNES unit, screen off or queue.
6. File menu waves: tiles $144.. rewritten every few frames by copy lists 1 and 0 on channels 7/6 after list $0D (file_menu.s:208-215): native = a routine "FileWaves" that every N frames DMA-copies the next precomputed SNES tile frames (from the copy list's source rectangles; the copy list's holds and restart are build-time constants) into BG1 tile slots; zPaused bit 0 stops it (as the original, vlist_NOTES.txt:15). Original routine RunListChannel0111 kind 3 (front_end_copies.s:98-150) + ListChannelVramCopy.
7. File menu pages/slide: FileMenuSlideLeft/Back (file_menu.s, 6B:9A3A/9B67) -> BG1HOFS per frame (step ramps by $40 per frame), page text drawn "a screen to the side" (FileMenuSlideDraw) -> map writes at the SNES column of the next screen of the 64-wide map.
8. File menu text: slot names, numbers, percent, marks, record lines (DrawSlotName ... menu_text.s): native = text written directly as SNES map words into BG1 rows with a build-time font tile table (glyph tiles preloaded by DMA); EXEC: BiosExGetfnt expansions of Shift-JIS to 12x12 glyph tiles written into tile slots (menu_glyph.s) stay as native tile DMA from the font data (menu_font*.s, 62 KB).
9. RecolorTextRun (file_menu.s 13 sites): palette bits of map words (greyed / highlighted) -> map-word attribute rewrite (SNES palette number fixed at build time, no mvPalMap).
10. Cursor, portraits, marks, map screen: objects (file_select.s ObjectFrameFromTick, GlideCursorObject, PlaceMapMarks...) -> OAM via obj2 (dependency).
11. Name entry: NameTypeCharacterDraw/ShowNameCursorDraw/NameBackspaceDraw (name_entry.s:38-83, menu_text.s) -> one map word per character; NameEntryStart grid objects -> OAM.
12. Fade/leave: FileMenuLeaveStep colour save/fade (ColourFadeSaved) -> CGRAM writes.
13. Stage select: StageSelectStageDraw (title_steps.s:243) -> text rows (map writes).

### 3.2 Opening and ending world (scenes 7/8/9, ending.s, attract.s; worlds 1)

Data: 27 units (scenepic_NOTES.txt:19), 16 sets, many pictures need 13-16 palettes (mode F, scenepic_NOTES.txt:36-37, OPEN 2): native form must allocate CGRAM per picture in the original's draw order (SNES has 8 BG palettes in mode 1; options are Mode 3 8bpp playfield per snes-mode3-colour-plan memory, approved 2026-12-02) - this is the unresolved colour question and is NOT SETTLED here.
Moving parts:
- Script engine (EndingScriptStep ending.s 6B:804F, attract.s ScriptStep 6B:880F) stays converted game code; its commands start lists (EndingCommandStartList ending.s:272 / attract.s:266) -> native scene-step call.
- Scroll slots set by object handlers (EndingScrollWindow*, EndingScrollDown/Up/Squeeze, EndingScrollPull/RunUp/Slide, EndingSplitScrolls..., ending.s) and raster effects $13/$14 set by them -> scroll registers + HDMA (bg_raster, effects 19/20).
- EndingCreditScrollStart (ending.s:515): list $18+(frame&3) every frame on channel 7 = scrolling credits rows -> native: the credit text as SNES map rows written one row per frame, or a vertical scroll register plus row refill.
- EndingFrame list animations: EndingPlayList10/0F/0EThenClear, EndingLinkAnimationA/B (list 4/5), EndingWaitForList: successive kind-1 lists that swap picture parts -> native frame DMA (tiles) / map rect writes per step.
- Kind-3 copy list (ending.s:1017, EndingStartList3) -> tile DMA animation as 3.1 item 6.
- Palette effects: EndingEffectStep/Dispatch/Fade (ending.s 6C:82AE-8371, EffectVceSave/Restore copies) -> CGRAM fades (bg_pal).
- MirrorVramBlock (menu_title.s:57, attract) -> a baked mirrored map block in the data.
- Attract objects (attract.s FlingObject*, ScatterDebris, SplitScreenObject, DropAndShakeScreen, RiseAndFallObject...) -> OAM + scroll/raster; the 'ending program 010D with video overlay 0111' copy (front_end_copies.s).
- Sound: EndingLoadAdpcmBank (ending.s:450), CommandCdPlay/PlayAdpcm -> MSU-1 / sound driver.

### 3.3 Story scenes 02, 0A, 0C, 0E, 58, 5A, 5C (worlds 2-8)

Per scene: units 02:15, 0A:11, 0C:11, 0E:18, 58:15, 5A:17, 5C:6 (scenepic_NOTES.txt:19). Pictures are maps + tiles + palettes (a few 0E/5A units are mode F). Pictures larger than one tile set: scene 0A list 6 (1,229 tiles) and front list $0A (1,363) (OPEN 1) - need a SNES layout that splits by rows or uses Mode 3.
Common moving parts (shared script engine, converted: scene_5c.s Scene5CFrame :1F... and copies in each scene file):
- Script commands: StartListAndClear (clears ClearScreenState + objects + scroll block, starts list): scene_02.s:165-175, scene_0c.s:184, scene_0e.s:172, scene_58.s:210, scene_5a.s:161, scene_5c.s:175 -> native: clear BG1 map (ScenePicClear equivalent), draw the next SNES picture unit; StartList (scene_copies.s:83,143,155, scene_58.s:225, scene_5a.s:176, scene_5c.s:190) -> picture swap without clear; SetScroll -> BG1H/VOFS high bits.
- Object animation (PlaceKind/Next/Frame/Timed, FrameList, PlayListOnce, SlideForCount, Bob/Swing/Orbit/Swoop...) -> OAM via obj2.
- Scroll handlers: Scene02ScrollSet/Up (scene_02.s 6B:8290/8299), Scene0AScrollStart/Right (6B:8376/837F), Scene0ERiseScroll (6B:8236), Scene5CScrollUpAndClear/DriftFiveObjects (6B:8226/8249), Scene58ScrollLayers (6B:8574, raster effect $1E, 4 layers at 24-bit speeds), Scene5AScrollLayers (6B:848F, effect $1F), Shake (Scene58Shake/Scene5AShake) -> BG1 scroll registers + HDMA (bg_raster effects $13, $1E, $1F).
- Scene0EBandsA/B (6B:8312/837E): raster effect $13 bands pulled apart -> HDMA table.
- Scene58CycleLists (6B:863D, lists $0C,$0D,$0E every 9 frames) and Scene5ACycleLists (6B:8558, $0C-$0F every $11 frames): picture frame cycling = A+B list swaps -> native: DMA of N prebuilt tile/map frames on the original's timer.
- Sparkles (Scene58Sparkles/SpawnSparkle/SparkleFall, 5A copies): sprites (OAM).
- Text lines (scene 58 and 5A: Scene58TextObject 6B:87AB ... Scene58TextShow 6B:89C7; scene_text_c.s, scene_text_c_b.s): per line the glyphs are drawn into sprite pattern cells at PCE places $4000-$7C00 then shown as an object: native = glyph tiles DMA'd (font data) to OBJ tile slots, line shown through OAM; the text-position/Y-rise (Scene58TextRise) are OAM moves. Scene58/5ALoadPatterns (5 rows at $7000): OBJ tile DMA of the build's SNES tiles.
- Scene02 Descend/RaiseSecond/Bob etc. are object motion only (OAM).
- Sound: CommandPlayAdpcm / CommandCdPlay in every scene (scene_*.s) -> MSU-1.
Per-scene lists/pictures differ; the list numbers each script uses are disc data (not settled here).

### 3.4 Continue screen (world 9, list $6C)

Data: one unit, 25 tiles (build/snes/engine/scenepic/report.txt "cont set 0"), 3 palettes. Moving parts: list $6C start (continue_screen.s:599); ContinueClear/ContinueFade (CGRAM fade of saved palette PalSaveArea, menu_continue.s:160); the eight letters as objects (RichterLetterStep, MariaLetterStep, LetterPlace 75:811F) writing letter tiles into sprite cells at $6E00 + $40 words a letter (WriteLetterColumn menu_continue.s:62, ClearVramRows :26) and Maria's letters' turn (StretchLetterPlanes, TurnLetterPlanes, TransposeTile; MariaLetterReveal :96) -> native: letter tiles computed by these routines are written to OBJ tile VRAM by DMA of 16 words per cell (they are tile pixel arithmetic: the same routines, SNES tile address); menu rows (ContinueMenu 75:843E, ContinueCursorBlink 75:84A0 -> script on OAM); ContinueShowMenu blanks 32 map cells (menu_continue.s:205).

## 4. Dependencies

- vlist (engine/vlist_run.s, vlist_NOTES.txt): channels, kinds 1/2/3, zPaused rule, VramListFrom* (bg_load_alias.s). The scene path calls into ScenePicList from there (vlist_run.s:573). Native form removes the PCE list interpretation for scenes; the channel table (ListChannelKind/List/Hold/Place) stays as game state.
- obj2/obj_cells: ObjSceneLoad (called at bg_load_room.s:204-206), ObjLoadList, ObjVramPatternPlace (menu_core.s:317), ObjCopyVram; sprite-cell writes of scene text and continue letters; ISSUES.md item 7: scene profiles have no list tables, so the sprite parts of scene pictures (65 units) are wrong today.
- bg_pal (bg_pal_core.s): BgPalMapPalettes/BgPalMapSet/BgPalMapIdentity, PalSaveArea (menu_continue.s), ColourFadeSaved, TitleCycleColours, ColourWritePaletteWork, EffectVce*, EndingEffect*; the scene palette map (mvPalMap) is removed by native colours.
- bg_raster (bg_raster_main.s): scroll/HDMA for every scene scroll and raster band; rule bg_raster_NOTES.txt:73-74 and OPEN 3 (scenes wanting their own HDMA).
- bg_map: ClearScreenState (bg_map_core.s:2207).
- kernel_sa1_frame.s:82 (MenuFrame), MODE3 notes: SceneBanksLoad (scene_banks.s) feeds the VRAM list streams; MODE3_NOTES.txt:158-173 records the design that was rejected (real-time conversion).
- sound: VecSoundCommand/StopAll in every scene script, ADPCM and CD track commands (scene Command*PlayAdpcm/CdPlay), EndingLoadAdpcmBank.
- MSU-1: scene data is fetched with MsuFetch (scenepic_core.s StageUnit :373).

## 5. Size

Hand-written code in scope (lines): scenepic_core.s 1,135 + scenepic_defs.inc 80 + menu_core.s 871 + menu_text.s 422 + menu_glyph.s 440 + menu_scene.s 262 + menu_continue.s 336 + menu_title.s 91 + menu_defs.inc 73 + menu_b_defs.inc 31 = 3,741 lines to replace or rewrite (font data menu_font0/1.s 188 lines / 62 KB is data and stays). Generated and to be dropped: scenepic_idx.s 6,564 lines, 59 scenepic_d*.s files 35,665 lines (2.1 MB source, 1.74 MB data), tools/snes/engine/scenepic_build.py 782 lines, menu_scenes.py 120, menu_tables.py 73. Game code that changes only at its Hw calls: 86 call lines in 17 files (section 2); the converted scene programs themselves (title*.s 658, ending.s 2,197, scene_*.s 5,000+, attract.s 1,384, file_menu.s 3,723, continue_screen.s, name_entry.s, file_select.s, front_end_copies.s 263) stay as converted logic.

Counts: 10 worlds, 55 sets, 147 units (front 26, ending 27, 02:15, 0A:11, 0C:11, 0E:18, 58:15, 5A:17, 5C:6, continue 1), 38,194 tiles, 65 units with sprite patterns. Moving-part inventory by class (from sections 3.1-3.4): tile pattern copies: file menu waves (2 copy lists), ending kind-3 copy list (1), other copy lists of 0111/14E1/1531/1551 overlays (count not settled); map changes: title cycling cells, list swaps in every scene (cycle lists 58/5A, ending credit rows, pages), menu text and name entry; sprite-cell edits: continue letters (16 objects), scene 58/5A text lines and pattern rows, scene list sprite patterns (65 units); colour changes: title rotate/cycle (4 routines), ending palette effects, continue/menu fades, scene fades; scroll/raster: title wipe, 58/5A layers, 0E bands, ending windows (about 8 handlers).

Not settled (plain list):
1. Contents of the disc's copy lists and each scene's list order (disc data, not in the repository text); per-list A/B/C classification (3.0).
2. Colour budget for the 12 ending sets and scene 0E/5A units needing more than 8 palettes in mode 1 (scenepic_NOTES.txt OPEN 2) - needs the owner's choice (Mode 3 plan).
3. Pictures with more than 1,023 distinct tiles (front list $0A, scene 0A list 6): layout under the SNES's 64x64 mode-1 tile budget.
4. Whether the title's 128x32 map is folded (today) or laid out as two screens; the original used ex_scrsiz 3 (title_steps.s:90).
5. Sprite-cell places of scene text ($4000-$7C00) versus obj2's OBJ tile layout (obj2_NOTES OPEN 4).
6. Exact count of scene copy lists across overlays 00C5/0111/14E1/1531/1551.
