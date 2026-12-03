# vlist: the VRAM list runner and the list channels (inventory for the native plan)

Read-only inventory, 2026-12-03. Every claim has file:line. Measurements marked (M) were made by running tools/snes/engine/vlist_build.py's own parsers
(`Overlay`, `parse_copy`) and tools/snes/assets/video.py over the disc (build/rondo/disc/track02.bin); the throwaway scripts are in the scratchpad only. Nothing was built or run in the game.

## 0. The state in one paragraph

There are TWO run-time paths, and neither is native.
1. Default build (MODE3 = 0, snes/engine/vlist_run.s:196-197): `vlist_build.py` pre-converts the lists room by room into "programs" (HOLD/LOAD/RESTART/MAP/END ops, snes/engine/vlist.inc:49-54). The run time (vlist_run.s) looks up the room's program by the ORIGINAL's list number (VlRunList, :566) and, for MAP ops, calls `SetVramAddresses` + `WriteTile` with PC Engine map words (:814-861), which bg_map translates through the room's table. That is run-time translation of PC Engine map words, and the LOAD ops are keyed by the original's list numbers and the original's room identity.
2. MODE3 build (vlist_m3.s, untracked, not yet run: snes/ISSUES.md:14): the original's PC Engine command streams are interpreted at run time (`VmListRun`, `VmCommands`, `VmPut`) and every word is written to a PC Engine VRAM address: below $1000 to bg_map (PCE map word), $1000-$7FFF into a 56 KB PC Engine VRAM mirror (vram_mirror.s). This is exactly the "SNES as PC Engine emulator" form the owner ruled out on 2026-12-03 (snes/engine/MODE3_NOTES.txt:100-111 section 6.6 is still the design of record there; section 9, :158-172, was marked REJECTED for scenes only). It needs to be withdrawn for stages too.
Also: the scene overlays' (00C5 title/file screen/story, 0111 ending) background writes have NO native data at all today (vlist_NOTES.txt OPEN 4, vlist_run.s:1126-1130): `ListChannelVramCopy` only forwards to the sprite engine's `ObjCopyVram`, which does nothing for background tiles (obj2_dyn.s:451-457). The file screen's waves therefore do not animate natively today.

## 1. What it translates at run time

| Routine | PC Engine-form input | SNES output | file:line |
|---|---|---|---|
| `FrameRunListChannels` | none; reads ListChannelKind[0..7], BgPalCtx, zStage | picks the overlay profile, calls `VlPending`, then `VlChannelRun` for channels 7..0; for contexts 3/4/5 calls the converted original runners RunListChannel14E1/1531/0111 | vlist_run.s:241-305 (context test :253-261; profile pick `VlCtxProf` :308-337); called once per frame kernel_sa1_frame.s:101 |
| `VlChannelRun` (kind dispatch) | A = kind (1, 3, other), X = channel; ListChannelList/Place/Hold, ListWord = original's state | kind 1: walks (hold, list#) pairs of the profile's sequence table (original's `$9800` table, copied at build time); kind 3: runs the room's copy-list program; other: one list then frees | vlist_run.s:341-461 (kind 1 :363-436, kind 3 :438-461) |
| `VlKind3` | copy-list NUMBER (original's) | looks up the program by (room record, list number) and runs it with `VlExec`; ListWord = byte offset into the program | vlist_run.s:478-558 |
| `VlRunList` | A = the ORIGINAL's VRAM list number (<$80 first table, >=$80 overlay second table) | (a) `ScenePicList` (scenepic units, scenepic_core.s:249), (b) ALWAYS `ObjLoadList` for sprite cells (obj_cells.s:421-), (c) the room program: finds (list#, ptr3) in the room record and `VlExec`s it; refused records go to `VlPendAdd`/`VlPending` (4 slots) | vlist_run.s:566-641, :647-715 |
| `VlExec` op LOAD | SNES VRAM address + offset of 32 prepared SNES tile bytes (already SNES form) | one `VqAdd` DMA record (queue VQ_BG) per tile | vlist_run.s:766-813 |
| `VlExec` op MAP | the table cell (PCE BAT cell number) + count x **PC Engine tilemap word** | `SetVramAddresses` + `WriteTile` per word: run-time translation by bg_map's room table into the SNES word and into `TerrainMap` | vlist_run.s:814-861; format vlist.inc:52 ("count x word PC Engine tilemap word: bg_map writes them (translating by the room's table)") |
| `VramListRun` / `VramListRun0111` / `...14E1` / `...1531` | zProduct1/2 = a PCE overlay address of a list (original's pointer); Y place | **searches the profile's handle table (PCE list address -> list number)**, then `VlRunList`; for 14E1/1531 returns at once; under MODE3 interprets the PCE stream (`VmListRun`) | vlist_run.s:1004-1082 (handle search :1019-1076) |
| `VramListFromIndex`, `VramListFromTableA..W`, `...0441/0651/1231/1A31/1B91/1CF1/25F7` | A = original's list number | `ScenePicList`, then `ObjLoadList` (A kept), sprite part only; background part is not done here | bg_load_alias.s:73-109 |
| `VramListFromIndex0111` | A = list number; reads the PCE overlay table copy and rebuilds the original's `$9841+offset` pointer into zp $14 so the handle table matches | then `JUMP VramListRun0111` | front_end_copies.s:196-230 (pointer rebuild :217-228; fix documented ISSUES.md:42) |
| `VramCommands*` (24 names) | none | return A=$FF (stream interpreter removed) | vlist_run.s:1085-1114 |
| `SaveVramToRam` | none | returns (copy of $400 PCE VRAM words to StageVramCopy; no reader exists, vlist_run.s:1117-1123); called stage_load.s:201, :220 |
| `ListChannelVramCopy` | zTemp08/09 = PCE VRAM source word address, zTemp0A/0B = PCE VRAM destination word address, zTemp0C = word count | `ObjCopyVram` (sprite cells only, whole-cell aligned; else "nothing is done") | vlist_run.s:1126-1172; obj2_dyn.s:451-463 |
| **MODE3 only** `VmRunNumber`, `VmSecondTable`, `VmListRun`, `VmCopyBlocks`, `VmCommands`, `VmPut`, `VmWriteWord`, `VmReadWord` | the original's list bytes, read from the PCE overlay image via SceneByte; write address in PCE VRAM words | per word: addr<$1000 -> `SetVramAddresses`+`WriteTile` (PCE map word -> SNES map word at run time); $1000-$7FFF -> `VramMirrorWrite`; >=$8000 dropped | vlist_m3.s:60 (VmRunNumber), :195 (VmPut), :250/:280 (VmWriteWord/VmReadWord), :309 (VmListRun), :378, :410; hooked at vlist_run.s:581-587, :1033-1048 |
| the converted copies of the channel runner | the original's kind-counted runner, copy lists read as PCE bytes, copy source/dest PCE VRAM addresses | `ListChannelVramCopy` | front_end_copies.s:25-181 (0111, copy calls :141, :167); list_channels_census.s (see sec 2) |

State shared: BW-RAM $42:2600-$267F (vlist.inc:5-22).

## 2. Call sites (total)

Counted by grep of `CALL/JUMP/jsr/jmp/bra` to the names across snes/ (commands/data lines excluded). 309 matching lines in all, of which:

**Game code -> the channel API (227 calls):**
- `VecStartListChannelKind2`: 106 sites; value = A the ORIGINAL's VRAM list number (immediate or table value), X channel. Files include calls_b5..b45.s, pickup_b.s (12), player_input.s (6), stage_census.s (9), stage_programs_census_b/c/d.s, stage_pickups.s, enemies_l8_st*.s, richter_state.s, stream.s:672, stage_attack.s:129, stage_spawn.s:65,84, file_menu.s:565.
- `VecStartListChannel0Kind2`: 71 sites (X = 0); e.g. stage_start.s (23, one per stage program: `lda StageListByStep,x` table, stage_start.s:33-66), stage_tables.s:104, scene_*.s, attract.s:266,279, title_steps.s:97,145, file_menu.s (13), ending.s, continue_screen.s.
- `VecStartListChannelKind3`: 14 sites; value = A copy-list number (original's), X channel: file_menu.s:212,215 (ch7 list 0, ch6 list 1 at the menu entry), :3174,:3177 (same pair, FileMenuMapLeaveStart), :425 and :480 (ch0, list = OBJ_WORK_D - $0C and - $09), stage05_objects_a.s:580 (ch5 list 0, the waving backdrop), stage0c_objects_c.s:1467 (ch4, list = (ScrollX>>1)&7), stream.s:688, calls_b37.s:283,405, calls_b45.s:1001, stage0e_objects_c.s (kind-2 :1346), and others.
- `VecClearListChannels`: 36 sites (23 in stage_start.s). It is a plain RAM clear of the 127 channel bytes (channels.s ClearListChannels).
- `StartListChannelKind1` / `StartListChannel0Kind1`: **0 callers** in snes/game (definition only, channels.s:38,120; asm/rondo has the definition only). Kind-1 sequences are only reachable if script data sets ListChannelKind=1; no write was found (grep of asm/rondo and snes/game for stores to ListChannelKind: only channels.s:44 and asm channels.s:30). Not settled whether any data sets kind 1; scenes use kind 2 (single list) in every observed call.
- Other kind setter: menu_continue.s:172 zeroes ListChannelKind.

**Engine / vector glue (the rest):**
- kernel_sa1_frame.s:101 `CALL FrameRunListChannels` (1).
- vram_vectors.s:20 `JUMP VramListRun`; overlay_vectors.s:81 `JUMP VramListRun0111`; overlay_windows.s:171,180,182 map VecVramListRun, VecVramListRun14E1, VecVramListRun1531 to window slots.
- effect_slots_census_b.s:61,86 (RunListChannels00C5 loop calls RunListChannel00C5), :504 (RunListChannel0111).
- front_end_copies.s:32,69,80,141,167,211,229,252; list_channels_census.s: 54 call lines, 19 of them `CALL ListChannelVramCopy` (lines 145,171,309,335,473,499,637,663,801,827,962,988,1123,1149,1300,1535,1770 and front_end_copies.s:141,167), `VramListFromIndex` x14 etc.
- vlist_run.s: VlRunList called at :360,:418,:428,:1059; RunListChannel14E1/1531 :282,:296; RunListChannels0111 :305.
- stage_load.s:201,220 `CALL SaveVramToRam`.
- bg_load_alias.s:73-109: 30 names all equal to one routine.

**Dead overlays:** list_channels_census.s (RunListChannel0441/0651/1231/1A31/1B91/1CF1/25F7/1531/14E1/1551) says "Nothing the game does loads this program" (list_channels_census.s:1405, same text for the others, sectors no scene loads). These are census conversions; no native work is needed for them. FrameRunListChannels still dispatches 14E1/1531 (vlist_run.s:274-300) for BgPalCtx 3/4.

## 3. The native form

Ruling applied: the game code writes SNES-form data; any translation of the original's data happens once at build time. No PCE command streams, no PCE VRAM mirror, no PCE map/BAT words, no list-number/PCE-pointer lookup at run time.

### 3.1 Classification of writes by ORIGINAL VRAM address (per write, (M))

PCE VRAM: words below $1000 are the 64x64 map (BAT); $1000 and above are pattern words (tile = addr>>4 as 16 words; sprite cells live in the same pattern space, roughly $2600-$5FFF per bgfx_NOTES.txt:19-23, split by stage). The SAME list or copy list can write both, and a kind-3 copy can copy map->map, map->pattern, pattern->map, pattern->pattern. Each entry/step below is classified by its own addresses.

**A. The 00C5 overlay (title, file screen, front-end), copy table at $829F, read from sector 00C5 (M):**

| list | steps (original format, asm/rondo/system/list_channels.s `RunListChannel00C5` :64-151) | writes by address | native |
|---|---|---|---|
| 0 (channel 7, file screen) | 8 x [hold 4, copy 192 words from $1500+$C0*k (k=0..7) to $1440], then restart (list ends with cmd 2) | **pattern -> pattern**: destination $1440-$14FF = tiles $144-$14F (12 tiles/step); source $1500-$1AFF = 8 frames x 12 tiles stored in pattern space. This is the measured wave animation | 8 prepared SNES tile frames (12 tiles each, SNES 4bpp/8bpp per the scene profile) built once; native routine DMAs frame k to the wave tiles' SNES VRAM address every 4 frames, loops 0..7 |
| 1 (channel 6) | hold 2; copy 16 words $13D0 -> $0FF0; hold 2; copy 2 words $1200->$0FF0 + 6 words $13D0->$0FF2; hold 2; 4+4; hold 2; 6+2; hold 2; 4+4; hold 2; 2+6; restart | **pattern -> MAP**: destination $0FF0-$0FFF is the last row (cells 48-63) of the 64x64 map; sources $1200 and $13D0 are pattern-space words used as stored map words. The destination is a map write (below $1000) even though the source is above it | 6 prepared 16-cell SNES map-word rows (the six states the steps leave in $0FF0-$0FFF), DMA'd to SNES BG1 map row 63 cols 48-63 every 2 frames |
| 2..7 | one step, copy 7 words from $0225/$0325/$0425 to $0564 (2,3,4) or $0575 (5,6,7), then END | **map -> map** (both below $1000): the file slot highlight copies (started by file_menu.s:425,480 with list = OBJ_WORK_D less $0C/$09) | prepared 7-cell SNES map-word runs, written once per start (DMA/direct), no per-frame state |

The two lists the coordinator named match: channels 7 and 6, started by file_menu.s:209-216 right after channel 0 runs list $0D (file_menu.s:207-208).

**B. The 0111 overlay (ending), copy table pointer at $829F -> $82A1 (M):** list 0: copy 64 words $3450 -> $3410; hold 8; copy 64 words $3490 -> $3410; END ($FF). **Pattern -> pattern** (dest = tiles $341-$344 region; $3410 is in sprite-range per stage maps, not settled whether background or sprite there): 2 prepared tile frames of 4 tiles each; native DMA at the hold. (asm/rondo/menu/front_end_copies.s, front_end_copies.s:25-181; data front_end_copies.s:262-263.)

**C. Stage overlays: copy lists (from `Overlay.parse_copy`, M; per-step writes classified by source/destination address):**

| stage | list(s) | steps / holds | writes (original address class) |
|---|---|---|---|
| 04 | 0 | 7 steps, hold 8, restart | pattern->pattern (dst $34D0..) |
| 04 | 1 | 3 steps, hold 16, restart | pattern->pattern (dst $1990) |
| 05 | 0 (waving backdrop, started stage05_objects_a.s:580) | 31 steps, hold 15, restart | pattern->pattern (dst $1D70..) |
| 06 | 0 | 9 steps, hold 7, restart | pattern->pattern (dst $2080,$20A0,$2BB0) |
| 08 | 0-7 | 3 steps each, no holds, END | pattern->pattern (dst $20F0,$2100,$2110) |
| 0B, 0C, 8C | 0-7 each | 1 step, END | pattern->pattern (dst $1390) |
| 0E | 0 | 3 steps, hold 4, restart | pattern->pattern (dst $1D80,$1D90) |
| 0E | 1 | 56 steps, holds 2/1, restart | pattern->pattern (dst $14E0.. $2500) |
| 0E | 2 | 6 steps, hold 8, restart | pattern->pattern (dst $1E00,$1EE0) |
| 0E | 3-18 | 2 steps, END | pattern->pattern (dst $19A0,$19B0) |
| 85 | 0 | 9 steps, hold 5, restart | pattern->pattern (dst $1C20,$1CA0,$23D0) |
| 00 | 0,1,4 | 1 step | **map->map** (dst $0040) |
| 00 | 3, 6 | 1 step | **map->pattern** (dst $2A53, $7850) |
| 02 | 4 | 1 step | map->pattern (dst $1558) |
| 07 | 3,4,5 | 1-4 steps | map->map (dst $0020/$0030) AND map->pattern (dst $4F20,$4423,$4E27) in the same list |
| 0A | 3, 8 | 1-2 steps | map->map (dst $0030,$0020); list 6 map->pattern ($6850) |
| 10 | 1, 15 | 1-2 steps | map->map; list 2 (4 steps, holds 128,126,188) mixes map->map, map->pattern ($6B50), pattern->map ($0001..) |
| 83 | 28,29,46,48..60 | 2-4 steps | mixed: map->map, pattern->map (dst $0011,$0080), pattern->pattern (dst $4080) |
| 84, 86, 88, 89 | 0 | 1-2 steps | map->pattern ($5000) / pattern->map ($0FC0, $0080,$01FF) |
| 8A | 0,1,2,12-14,21-23,25,26,34,41,42 | 2-4 steps, long holds (168-216) | mixed in the same list: map->map, pattern->map, pattern->pattern ($4080) |

Caveats (not settled): (1) the "map->pattern/pattern->map" lists above (stages 00, 07, 0A, 10, 83-8A) are what vlist_build's parser (`read_copies`, vlist_build.py:233-255) decodes from the table found by the code-operand regex; where an overlay's "second table" and copy table coincide (`shared`, vlist_build.py:560) these may be VRAM lists rather than copy lists. I did not trace which of them any game code starts. (2) "pattern" does not split background tiles from sprite cells; that split depends on the stage's tile numbers ($2600-$5FFF sprite per bgfx_NOTES.txt:19), and a $4080 destination is a sprite cell. (3) Per-write breakdown for all 243 individual copy steps is in the scratchpad measurement, not reproduced here.

**D. VRAM lists (kind 2 and sequence entries), classified per write by running every list of every stage overlay through video.py (M, 25 overlays, 3,157 lists):** pattern-only 3,111; map-only 8 (stage 0E lists 133-140: 16 or 48 map words each in $0400-$04FF, 0x40C..0x4D7); mixed 24 (list 108 / $6C in each stage: 1,024 map words + 784 pattern words = the continue screen picture, plus ScenePic); empty 14. "Pattern" again includes sprite cells ($2600+) which belong to obj2, plus background tile sets. So per stage almost every list is a pattern-word list, not map: the MAP ops of vlist_build (15,986 records in vlist_NOTES.txt:3) come essentially from list 108 plus the room-specific lists.

### 3.2 Native design

For each class, built ONCE by tools (vlist_build.py becomes the sole translator of the lists; nothing PCE remains at run time):

1. **Pattern -> pattern (tile animation, kind 3).** The build runs each copy list on the PCE VRAM model of the scene or room (as vlist_build already does, :371-412), converts every distinct source frame into SNES tile bytes in the room's/scene's SNES colour form, and emits per list an animation record: `{hold frames, SNES VRAM dest word address, SNES source (ROM) address, byte length}` steps, and a RESTART/END marker. Native routine: per frame, per active channel (still the original's eight channels and timing: Hold counts down, a step runs in the frame its hold ends, every command up to a hold in the same frame, zPaused bit 0 stops kind 3: asm/rondo/system/list_channels.s:64-67) it issues one VqAdd DMA per step from ROM. File screen: list 0 = 8 steps x 12 tiles x 32 bytes = 384 bytes DMA every 4 frames. Frames that are identical to an earlier one are shared in ROM.
2. **Anything written below $1000 (map->map, pattern->map, list 1 at $0FF0, lists 2-7 at $0564/$0575, stage lists like 00 list 0/1/4 dst $0040).** Build time bakes SNES map words (tile number + palette + flip already SNES form) into DMA-ready runs `{SNES map VRAM address, count, words}`; the native step is the same DMA step as 1 (or a direct write for <=16 cells). No PCE BAT word, no `WriteTile`, no `SetVramAddresses` at run time. Where the original reads the map back (TerrainMap for collisions) the build also emits the terrain entry in the record (this is bg_map's contract; see sec 4).
3. **Mixed lists (a list that writes map and pattern, e.g. 07 list 3/4, 83 list 28, 8A list 12).** Split per write at build time into a map record and a tile record emitted in the original's order inside one step (per-address classification as in 3.1), same holds.
4. **VRAM lists (kind 2, the sequence entries): per original list number the build emits the SNES records the list produces** (map runs, tile DMA records, sprite cell directory for obj2). Today's `VlRunList` keyed by the original's list number is replaced by game code calling the channel API with a native list ID ("record set") whose index is made at build time; the original's list number is the build-time key only, and the PCE-pointer handle table (PF_HND, vlist.inc:46; `VlHandleRun`, vlist_run.s:1019) disappears with the VramListRun callers. Scene pictures (continue screen list 108, front end, ending, story scenes) are scenepic units already SNES-form map runs (scenepic_NOTES.txt:15-24, `ScenePicList` scenepic_core.s:249); they must stop keeping PCE-form shadows (`MenuMap`, scenepic_NOTES.txt:16) for the file screen if the owner means that too (not decided here).
5. **Sprite cells** (pattern words in $2600+ and `ObjCopyVram` cases) stay in obj2: `ObjLoadList` already is a build-time directory (obj_cells.s:421-) but is fed the original's list number; native: pass the native record-set ID.
6. **Channel runner:** the kinds collapse to three native routines sharing one state block (kind 1 sequence = array of {hold, record-set}; kind 2 = one record set then free; kind 3 = animation steps) on the original's per-channel fields (ListChannelKind/List/Place/Hold, ListWord = offset). Because 23 stage overlays each have a copy of the same body (vlist_run.s:73-185 entry names), one native routine and a per-stage animation table indexed by stage replaces the 23 + 7 census + 0111/00C5 copies; list-channel numbering stays (callers: 227 sites pass the original's list number; they get a native ID by a build-time constant table, changed at the call site by the converter, not by a run-time lookup).
7. **VBlank budget:** a 32-byte tile record costs 92 units and 5,193 units are available after the fixed part (vlist_NOTES.txt:OPEN 1; vlist_build.py:48-51); the largest copy step is 28 records (stage 0E list 2) = 2,576 units, within budget (vlist_NOTES.txt:OPEN 1). The file-screen steps (12 tiles) fit.

What goes: vlist_m3.s, vram_mirror.s' list path (VmListRun/VmCommands/VmPut/VmReadWord for lists), VramListRun handle search, `VramCommands*` stubs, `ListChannelVramCopy`, the PF_HND handle tables, the run-time `MAP` op with PCE words (vlist_run.s:814-861), PCE `ListWord` pointers in the converted census/front-end runners.

## 4. Dependencies

- **bg_map** (bg_map_core.s:1077 `SetVramAddresses`, :1293 `WriteTile`, :936 `FrameMapFlush`; kernel_sa1_frame.s:103 runs FrameMapFlush right after FrameRunListChannels): MAP ops translate PCE words at run time; native map records must write SNES words into the BG1 map and also keep `TerrainMap` (TerrainMap is read for collisions and by `VmReadWord`, vlist_m3.s:280). The TerrainMap contract needs an owner decision: baked terrain bytes in the record.
- **bg_load / rooms** (BgRoom, BgrRoomRec): every program is selected by the loaded room's record (`VlRoomRec`, vlist_run.s:900-995; VL_V_KEY per channel, vlist_run.s:430-453); 834 rooms, 285 shared records. Animation tiles need room.py to give animated PCE tiles their own SNES tiles and pack their colour entries into the room's palettes (vlist_NOTES.txt NEEDS 5: 10,006 + 53,989 pixel entries transparent today).
- **obj2 / obj_cells** (`ObjLoadList`, obj_cells.s:421; `ObjCopyVram`, obj2_dyn.s:451): sprite part of every list, keyed by the original's list number.
- **scenepic** (`ScenePicList`, scenepic_core.s:249; `ScenePicBand`): scene pictures; PCE-form shadow (`MenuMap`) kept for the menu layer; scene tile sets and the file screen's wave tiles ($144..) live in the set VRAM profile (scenepic_NOTES.txt:6-24).
- **bgfx** (bgfx_core.s): Stage 02 water, Stage 05 wave (`CopyWaveColumns093A`), Stage 07 rows are separate pattern effects. Stage 05 list 0 (copy list, 31 steps) and the wave routine are two writers of the same tiles ($1D70.. vs wave tiles $176-$181 in bgfx_NOTES.txt:19-22 are different addresses, so they are different; whether both are active at once is not settled). bgfx_NOTES.txt:108 states a copy list overwrites bgfx's effect tiles.
- **bg_pal** (BgPalCtx 0/2/3/4/5 picks the profile, vlist_run.s:308-337; bg_pal_NOTES.txt:32).
- **menu_ / front end**: the file screen draws through MenuMap/MenuTileWriteWord (menu_continue.s:307 `CopyWordsToVdc0111` writes PCE words to a tile cursor).
- **video queue** `VqAdd` (engine.inc; VQ_BG): LOAD/animation DMA.
- Build: vlist_build.py (793 lines) needs bg_load products and the disc (vlist_NOTES.txt:NEEDS 2).

## 5. Size

- Run-time source: vlist_run.s 1,172 lines, vlist_m3.s 526 (MODE3 only, to delete), vlist.inc 41, vlist_NOTES.txt 109, bg_load_alias.s 109, front_end_copies.s 263, list_channels_census.s 1,860 (dead overlays), list_channels.s/_b.s/_stages.s 10 each (stubs), overlay_vectors.s 113, vram_vectors.s 20, vlist_build.py 793.
- Call sites: 227 game-code calls into the channel API (106 + 71 + 14 + 36 clear), 1 frame-hook call, 0 callers for kind 1; 309 matching lines in all with the engine, vector and census glue.
- Generated data today: 26 units, 750,905 bytes, 71,653 tile LOADs, 15,986 MAPs, ~28 ROM banks (vlist_NOTES.txt:§3).
- Channels: 8 (ListChannelKind[0..7]); copy lists: 00C5 8 lists (file screen 2 animated: lists 0,1; 6 one-shot), 0111 1 list, stage overlays 13 normal + 11 second-route profiles with ~100 copy lists (stage 0E 19, 0B/0C/8C 8 each, 08 8, 83 10, 8A 14, ...); VRAM lists 3,157 over 25 overlays (of which 8 map-only, 24 mixed, 3,111 pattern-only, 14 empty, M). Animated (loop) copy lists: 00C5 lists 0 and 1; stage 04 lists 0,1; 05 list 0; 06 list 0; 0E lists 0,1,2; 85 list 0 = 10 of them.
- Unsettled, plainly: (a) which of the stage copy lists marked mixed/map-writing are really copy lists vs second-table VRAM lists (caveat 1 in 3.1); (b) whether any data ever sets a channel to kind 1; (c) for pattern destinations, which are background tiles and which sprite cells per stage (e.g. $3410 in 0111, $4080 in stages 83/8A); (d) the scene pictures' SNES tile format for the file screen waves ($1440 frames) vs the room tile form (vlist_NOTES.txt OPEN 4 says no map exists from the copy's addresses to menu_'s scene tiles); (e) the cycle budget of stage 0E list 1 (56 steps, holds 1-2) per frame; (f) whether a sequence (kind 1) list contains copy steps; I did not run the 0111/00C5 VRAM lists through the per-write classifier (scene lists' map/pattern split is in scenepic_NOTES.txt:15-24 as 147 units, not re-measured).
- The MODE3 stage path (vlist_m3.s + vram_mirror.s + RmFlush room build, vlist_run.s:222-224 comment :192-195) is a design the 2026-12-03 ruling contradicts for stages as well; the owner has to say so, I have only marked it.
