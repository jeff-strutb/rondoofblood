# format_scenes: the native front end world (scenes 4 and 6, video overlay 00C5)

Files: tools/snes/native/scenes.py (build time), snes/native/scenes.s (run time), generated build/snes/native/scenes/ (scenes_data.s, scenes_tab.inc, tiles0-9.bin, report.txt).
Scope: the title, the file menu, name entry: the overlay's VRAM lists $00-$1C (table $9802) and copy lists 0-7 (table $829F). Nothing is run on the PC Engine's form: no command
stream, no PC Engine VRAM mirror, no list pointer; scenepic_build.py and its output are not used. Everything is made once at build time from the disc (tools/snes/assets disc.py and
video.py replay the scene loads and run the lists; vlist_build.py's `Overlay.parse_copy` reads the copy lists, the format of RunListChannel00C5, asm/rondo/system/list_channels.s:64-151).

## 1. The SNES layout (the scene profile, ENG_PROFILE_SCENE)

- Mode 1, BG1 4bpp. A PC Engine pattern tile (16 words) and an SNES 4bpp tile are the same 32 bytes (word r = planes 0/1 of row r, word 8 + r = planes 2/3, bit 7 leftmost), so a
  tile is copied as it is. BG1 tiles at VRAM word $0000: slot s at word s * 16, 1,024 slots, slot 0 blank. BG1 map at word $4000, 64 x 64 as four 32 x 32 screens TL TR BL BR
  (BG1SC $43): cell (row, col) at word $4000 + (row >> 5) * $800 + (col >> 5) * $400 + (row & 31) * 32 + (col & 31). OBJ $6000-$7FFF (not here).
- Map word = slot | palette << 10 (palette 0-7); the PC Engine map word has no flips. A cell whose tile draws nothing (all-zero pixels, a number below $100 or above $7FF) is word 0.
- The title's list $00 is 128 x 32 in the original (ex_scrsiz 3): column c is put on column c & 63 (the fold, one 64 x 32 half of the map). 2,048 distinct cells, 0 lost. Every other
  list is 64 wide (MWR $50, measured on the file screen dump).

## 2. What the build decides, and why (scenes.py)

- Tile contents are state in the original: a list defines the tiles of the lists after it. Each list's tiles are read in the state the game's order gives it: its own writes,
  else its CARRIER's, else the scene loads, else blank. CARRIER (scenes.py, with the evidence): 07 -> 04, 09 -> 08, and the menu's pages and captions 0E-18, 1A-1C -> 0D. The
  file menu's code starts list $0D first (file_menu.s:208), then a page. Checked against the recorded dumps (read only for that): the file screen's 44 tiles are list $0D's (38 of 44
  identical; the other 6 are the waves), list 07's are 04's, 09's are 08's, 00/02/03 are the scene loads'.
- A SET is the tile slots of one family of lists. Slots are by tile NUMBER (not content) so a later write to one tile (the waves, the title's font patch) is one slot; numbers whose
  pixels are all 0 are slot 0. Lists of the scene loads' state (00 02 03, non-menu) are packed into sets by agreement and size; each carrier family is one set; each band of list $0A is a
  set; list $19 (menu, own tiles) is a set. Menu sets leave slots 704-1023 free (the five 64-tile text regions of the menu layer, scenepic's RegionSnes: $2C00 $3000 $3400 $3800 $3C00).
  Every set carries tile $110 (ClearScreenState's fill, asm/rondo/system/video.s:183: tile $0110 in every cell) so the map's blank cell is a slot.
  The title set also carries tiles $196-$1A5 (TitleTileRows' runtime write names them, title.s:257).
- PALETTES, per set: the PC Engine palette P (0-15) a drawing cell carries becomes SNES BG palette q: P itself when P < 8, else the lowest free q. 16 bytes, $FF = not drawn (ScSetPal).
  The colour POSITIONS stay the original's (position j of q = the original's entry P * 16 + j): bg_pal reads this table to put the game's colours in CGRAM; no colour is made here.
- LISTS: a list that draws cells is a UNIT: its writes in the original's entry order, each entry's surviving cells (a later write to a cell wins) as runs of contiguous SNES map
  words, one queue record per run. A tile-only list is either a set LOADER ($0D: starting it writes its set's tiles) or a PATCH of one set's slots ($01: the title's font tiles, to
  the set of list $00, started right after it; $0C writes the story scenes' sprite cells: no records; $0B is empty).
- BANDS (list $0A, 1,364 tile numbers, 3,488 cells): rows 0-23 band 0 (997 tile numbers), rows 24-63 band 1 (761), each its own set (NATIVE_PLAN "Settled earlier"). Band 0 is the
  list's own unit; band 1 is unit 29.
- COPY LISTS become step streams (section 3.4); each step's source and destination are classed by their own address: a destination of $1440 (tiles $144-$14F) is a BACKGROUND tile
  write (frames of 12 tile slots), a destination below $1000 is a map write (map words), both source classes read from the state list $0D leaves ($0E for copy lists 2-7).

## 3. Data (scenes_data.s; segment SCTAB is the fixed-bank part, SCTILEn / SCMAPn are DMA sources and may live in any ROM bank class the queue reads: bank byte < $C0 direct or $C0+ paged)

### 3.1 Records
7 bytes, the engine's queue record (engine.inc, VqAdd): VMADD word (SNES VRAM word, bit 15 clear), source address word, source bank byte, length word in BYTES. The routines copy a
record to EngVqArg and call VqAdd as it stands. A record's source never crosses a bank (each blob is in its own segment).

### 3.2 ScUnitTab (8 bytes a unit; units $00-$1C are the original's list numbers, units 29 on are the bands)
`set` byte ($FF none), `flags` byte, `nrec` word, `records` ptr3, pad. Flags: bit 0 BULK (more than 192 cells: the screen goes off, the bulk queue sends it), bit 1 TILEONLY (a loader
or a patch), bit 2 BAND0 (band 0 of a banded list), bit 3 LOADER (its set's tiles are written whenever it is started; nrec 0). Records of a drawing unit are SNES map word runs; of
a patch, tile slot runs (VMADD = slot * 16).
### 3.3 ScSetTab (16 bytes a set), ScSetPal (16 bytes a set), ScBandTab
ScSetTab: tile records ptr3, record count word (1: the whole set, slot 0 first), tile slot count word, pad, fill word (slot of tile $110 | palette << 10: the blank cell), fill blob ptr3
(1,024 fill words, sent four times for the four screens), pad x3. ScSetPal: PC Engine palette -> SNES palette. ScBandTab: per banded list 8 bytes: list, first band unit, bands,
first map row of bands 1-3, 2 pad; $FF ends (one entry: $0A, 29, 2, 24).
### 3.4 ScCopyTab (a word per copy list 0-7) and ScSteps (the command streams; ScCopyTab[n] is a byte offset into ScSteps)
Commands: `$00 n` hold (the channel's Hold = n, return), `$01` + a 7-byte queue record (send through queue 0, go on), `$02` restart (back to the list's first command, same frame),
bit 7 set (`$80`) end (free the channel). Exactly the original's hold / copy / restart / end, with the copy's source and destination already SNES.
- copy list 0 (channel 7, the file screen's waves): 8 x [hold 4, copy], restart. Each copy is one record: 192 words = 384 bytes (12 tiles) to VMADD slot(tile $144) * 16 = slot 29 * 16
  = $01D0, from one of 8 prepared tile frames (the words at $1500 + $C0 k, k = 0..7, of the state list $0D leaves). Period 5 frames (hold 4 + 1), a full loop 40 frames.
- copy list 1 (channel 6): hold 2, then 6 steps of map-word records into map row 63, columns 48-63 (SNES word $4FF0-$4FFF), as ruled: the source words $1200 / $13D0 are map
  entries (tile | palette << 12). Period 3 frames. See "not settled" 1.
- copy lists 2-7: one record of 7 map words, once (the file slot highlight copies: source $0225/$0325/$0425 of list $0E's text to $0564 or $0575).

## 4. Routines (snes/native/scenes.s; JSR from the engine, D = $3000, DB = 0, M = X = 1; BW-RAM variables $40:7800-$7815)

1. `ScStartList` A = the original's list number (plain index of ScUnitTab, < 29). Loads the list's set when it is not in VRAM (screen off, bulk: tiles, then the map filled with
   the set's blank cell), then sends the unit's records: the bulk queue (screen off) for a BULK unit, queue 0 for a small one in the loaded set; if queue 0 refuses a record the unit
   is sent whole again with the screen off. A LOADER rewrites its set's tiles every start. Exit C clear drawn / nothing to draw, C set not a front end list. X, Y kept.
2. `ScChannelStep` A = kind, X = channel: kind 2 = ScStartList(ListChannelList) then free the channel; kind 3 = the copy list's steps on the original's Place / Hold / ListWord, paused
   by zPaused bit 0, ListWord = byte offset into ScSteps, a refused queue-0 record is retried next frame; kind 1 returns C set (no caller exists).
3. `ScBandSwitch` A = list, X = band: loads the band's set (screen off) and draws its rows. `ScBandUpdate` A = top map row (scroll Y >> 3): switches when the row is in another band.
4. `ScClearMap`: ClearScreenState's map fill, as the loaded set's blank cell, screen off. `ScReset`: forget the loaded set and band (scene world setup).

## 5. Measured by scenes.py (python3 tools/snes/native/scenes.py; report.txt)
29 lists: 25 draw cells (26 units with the two bands), tile-only $01 $0C $0D, empty $0B; 10 sets, 6,589 tile slots, 79 unit records; copy lists: 8 wave frames (8 x 384 bytes), 11 + 6
map-word records. Set 8 (the file menu family, 14 lists) 68 slots + 320 reserved; set 6 998 slots, set 7 762; data about 282 KB. The linked data decoded back
(scratch, not a build file): copy list 0 sends a frame every 5 frames, and the file screen built from set 8, list $0F's records and the wave frame the dump holds matches the dump in
3,998 of 4,096 cells (814 of the 896 visible); the 82 other visible cells are text the game recolours from palette 1 to 4 (RecolorTextRun), 16 are row 63, invisible.

## 6. NEEDS (wiring, none done here)
- ROM layout: SCTAB in a fixed bank; SCTILEn (up to 32 KB) and SCMAPn in DMA-source segments; the build's linker config names them; scenes_data.s also needs `-I build/snes/native/scenes
  --bin-include-dir build/snes/native/scenes`. scenes.s needs only the includes of the proof command (it carries SC_NLISTS = 29 itself).
- The call sites: RunListChannel00C5's callers (FrameRunListChannels, BgPalCtx for the front end) call ScChannelStep for kinds 2 and 3; VramListFromIndex for these scenes calls
  ScStartList; ClearScreenState's hook calls ScClearMap; the scene world setup calls ScReset; bg_raster calls ScBandUpdate with the top row while list $0A is on screen.
- bg_pal reads ScSetPal for the loaded set (scSetP1 - 1) to place the game's colours; the menu layer writes text map words with the set's slots and ScSetPal.
- BW-RAM $40:7800-$7815 reserved.

## 7. Not settled (plainly)
1. Copy list 1. The data does not read as map entries: the source words at $13D0 in the game's state are 1C00 221C 635D 4900 0049 4177 0814 1414 (the first of the six steps' sources),
   which look like pixel rows (tile $0FF's pattern words are the BAT's row 63 columns 48-63), not tile | palette words (tile $C00 is past the video memory). The dump's $0FF0-$0FFF
   is exactly the state after the list's third hold step. Row 63 is not on screen (BYR 0, 28 visible rows) and no cell or sprite of the dump names tile $0FF, so nothing visible
   depends on it either way. Built as ruled (map words); against the dump only 4 of those 16 cells match (the original shows the table's own words as tile $000's pixels). Needs the owner's call.
2. Tiles the game's own code names (digits, glyph strings, the five text regions $1400 $45C0 $4C00 $49C0 $7000: file_menu / menu_text writes) are not in any list; set 8 holds only
   the lists' 67 tile numbers + 320 reserved slots (704-1023). How the menu layer's strings reach slots is the menu piece's.
3. Palette values of the game's recolour (TextPalettes $6F:A91B, not loaded by scenes 4/6): set 8's palettes {0,1,2,3,4,6,15} come from the original's file screen and copy list 1's words.
4. CARRIER is evidence for lists 07, 09, 0F (the dumps) and the code order for the menu family; the other pages (0E 10-13 1A 1B 14-18 1C) are assumed to sit over $0D too. List 05's
   434 tiles not defined by the list are read from the scene loads and do not match attract dumps a13/a14 (they hold other content then).
5. Bands: the settled cut leaves scroll tops 0-23 straddling (13 of 37 tops are served whole); no overlapping cut can serve a 28-row window (widest sets: rows 0-23 and 15-63).
6. Copy lists 2-7 take list $0E's static text (palette 1); at run time the game may have recoloured those cells (palette 4).
7. Patch list $01's target (the title's set) is by call order (TitleSetUp, TitleScreenBegin), not measured.
8. Not run: scenes.s is assembled only (ca65 clean); the routines were read back against RunListChannel00C5, not executed.
