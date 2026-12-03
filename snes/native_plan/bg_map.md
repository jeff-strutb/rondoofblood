# bg_map: native plan (the stage background map layer, BG1)

Read-only inventory. Everything below is from reading the working tree of branch snes-native (bg_map_core.s has 67 uncommitted lines, the MODE3 ones). "bgc" = snes/engine/bg_map_core.s. Nothing was run.

## 1. What it translates at run time

The subsystem keeps TWO copies of the original's 64 x 64 background table: TerrainMap (PC Engine words, `palette << 12 | tile`, 8 KB, $42:4000; snes/game/terrain.s:60) and BGM_SHADOW (SNES map words, 4 screens of 32 x 32 in order TL, TR, BL, BR; bg_map.inc:7, layout code bgc:249-280). Every write the game makes goes in PC Engine form into TerrainMap, is translated to SNES form by BgmXlat, and lands in the shadow; a dirty-block mask then drives FrameMapFlush to VRAM.

Translators and mirrors (the things the owner has ruled out):

| Routine | PC Engine-form input | SNES-form output | where |
|---|---|---|---|
| BgmXlat | PCE map word in A | SNES map word. Non-MODE3: binary search of bg_load's BgrXlat table (4 bytes an entry, sorted by PCE word), one word remembered (V_MEMOKEY/V_MEMOVAL); 0 if the room lacks the word. MODE3: `CALL RmXlat` | bgc:172-247 (MODE3 branch 175-178) |
| RmXlat (room_m3.s) | PCE map word | allocates the next 8-bit tile slot at run time on first sight of a word (word cache of 1,024 entries, $43:E880), builds the 8-bit tile from the "video memory mirror" of PCE pattern words and sends it to VRAM; tile number < $100 or > $7FF gives 0; slots run out gives 0 and RmOver++ | room_m3.s:128-200 (cache RmCache room_m3.s:46), MODE3_NOTES.txt 7.2 |
| BgXlatPce | PCE word (A low, Y high) | SNES word (A, Y); MODE3 branch calls RmXlat; old branch searches BgrXlat | bg_load_room.s:685-782. It has no callers anywhere in snes/game or snes/engine (grep); only exported (bg_load_room.s:16) |
| BgmPutAt | PCE word A, map address X (< $1000, row * 64 + col) | stores the PCE word in TerrainMap, the translated word in BGM_SHADOW (offset by BgmShOff), marks the 4 x 4 block dirty | bgc:310-331 |
| BgmShOff | PCE table address | byte offset in the SNES 4-screen shadow | bgc:252-280 |
| BgmBlockDraw | block number (0-511, bit 8 = second route), PCE VRAM word address in zTemp10-11 | block's 16 PCE words from the stage's block set (BGM_SET, fetched from rondo.msu by BgmBlobEnsure, bgc:1862-1918) go to TerrainMap (mvn, bgc:2049); each is translated by BgmXlat once per room into the BGM_BLK cache (bgc:2005-2023, 512 x 32 bytes, made-bits BGM_VALID) and copied to the shadow (mvn, bgc:2067) | bgc:1929-2075 |
| BgmGetAt / BgmGetCur / ReadVramWord* | PCE VRAM word address (cursor V_RD) | returns the PCE word from TerrainMap (the game compares PCE tile numbers, e.g. `cmp #$4D` after ReadVramWord093A, game/stage05_objects_a.s:242-248) | bgc:389-436, 2240-2330 |
| BgmAndWord / BgmOrWord | PCE word mask in V_T1; cursors in PCE VRAM word addresses | reads PCE word back, AND/OR, writes via BgmPutAt (map) or, MODE3, `BgmObjWord` (address >= $1000 goes to obj2 ObjVramRead/WriteWord) | bgc:1093-1214, 1132-1175 |
| FrameMapFlush / BgmFlushScreen | dirty bits + shadow | per screen, columns (queue 1, gathered in BGM_STAGE) or rows (queue 0) through VqAdd to VRAM at map base ($3000 GENERAL / $1000 STAGE0; MODE3 $5000 / $3000, bgc:945-956) | bgc:520-931 (flush 936-998) |
| BgmRefill | TerrainMap | MODE3 only: after RmRecycle frees tile slots, every cell whose shadow word is 0 but whose PCE word has a pattern tile ($100-$7FF) is translated again with BgmPutAt; BGM_VALID cleared | bgc:337-381; caller room_m3.s:743 |
| BgmEnsure | BgRoom change key | clears caches/shadow/dirty bits when the room record changes | bgc:118-167 |
| SetVramAddresses (+Long, SetVramWriteAddress12CF) | PCE VRAM word address in X (low), Y (high) | V_WR and V_RD cursors (variables in BW-RAM $43:C000); a "VDC address register" emulation | bgc:1077-1088 |
| WriteTile | tile in A, attribute in zTemp04 (PCE word halves) | BgmPutCur at V_WR, cursor + 1 | bgc:1293-1313 |
| VdcWriteDataLow/High, VdcReadData | VDC data port halves | cursor writes/reads (V_WLO) | bgc:1719-1750 |
| AndVramData*, OrVramData* (X low mask, Y high mask) | masks on the PCE word under the cursors | BgmAndWord/BgmOrWord | bgc:1218-1262 |
| AndVramWithMask088C | StageMaskBuffer byte, address zBiosCl-Ch | both halves ANDed | bgc:1267-1288 |
| RunTileScript, SetVramFromScript, NextVramLine, WriteVramList | script bytes in overlay banks that carry PCE tiles and a PCE attribute byte (zTemp04: palette nibble in $C0-$CF ops) | BgmPutCur per word | bgc:1293-1573 |
| CopyTileBlockToVram / CopyBlockToVram0D6C | A block number, C second-half bit, zTemp10-11 PCE VRAM word address | BgmBlockDraw; leaves zTemp11 at next block row as the original does (zTemp11 = (zTemp11 & $0F) + 1 & $0F, bgc:2100-2104) | bgc:2085-2109 |
| DrawColumnCell0ECB, FillFourColumns161E, BlockDrawTiles0D53, MariaCopyVramWord, WriteVramList | literal PCE words (from tables, `$0110` blank, `$01CF`/`$017E`) | BgmPutAt / BgmPutRaw | bgc:1785-1851, 1655-1680, 1755-1779, 1531-1574 |
| ClearScreenState, ResetGameState, BgmClearMap, ClearVramBlocks12CF, StageClearWords152D/3CD, StageClearVramRowsOn, ClearBannerArea093A/0ECC | blank PCE word `$0110` (PCE_BLANK, bg_map.inc:52) | translated once (BgmXlat) then stored in both arrays | bgc:2125-2152, 2194-2236, 1579-1649, 1603-1619 |
| MaskVramRowsRandom*, ClearStageBitRows* | random/bit masks on PCE words in the map | via BgmAndWord paths | bgc:2453-2590 |
| BgmDirtyAllW, BgMapDirtyAll | base change | all blocks dirty | bgc:458-482, 959-962 |

Also in the area (pattern work, not the map, listed so nothing is missed): Erode*/Dissolve*/MaskVramWords* are in obj2_dyn.s/obj2_tabs.s; BlendStageTileRows, CopyWordsToVdc and the Tally* names are `rts`-style stubs or MODE3 sprite-pattern writers in bg_map_ops.s:1-219 (bg_map_NOTES.txt OPEN 1). An address >= $1000 is "the PC Engine's pattern area": writes dropped, reads 0 (bgc:10, 414-416, 392-403).

PC Engine-form data held in RAM by the subsystem: TerrainMap (8 KB PCE words), the video-memory mirror used by RmXlat (MODE3_NOTES.txt 6.5, 56 KB of BW-RAM), the stage block sets in PCE-word form (blk_00..23.bin, 24 x 16 KB, bg_map_NOTES.txt section 4; tool tools/snes/engine/bg_map_data.py:1-17 says outright "PC Engine words are the game's own data").

## 2. Call sites (snes/game and snes/engine, external to bgc)

Method: grep -w over snes/game and snes/engine for every name bgc exports (bgc:18-36) plus the aliased names, minus comments, .export lines and PENDING table entries; one false match (game/stage_loose_t_c.s:310, a comment naming a routine) removed. TOTAL 133 call sites (CALL / JUMP / jsr / jmp): 123 in snes/game, 10 in snes/engine. Plus 5 non-call reads of the PCE-form arrays (section 2.8).

### 2.1 Block / column draws (PCE block number + PCE VRAM word address) - 10 sites
- game/layer_columns.s:64, :240 `CALL CopyTileBlockToVram` (A = block number from the stage block table, C = second bank, zTemp10-11 = PCE VRAM word address; block tables are StageBlockTiles, game/vram_update.s:21-62)
- game/stage08_more_c.s:2702 `CALL CopyBlockToVram0D6C`
- engine/bg_load_alias.s:40 `JUMP CopyTileBlockToVram` (thunk for overlay copies 10C5/12D5)
- game/calls_b45.s:450, :475, :631, :656 `JUMP DrawColumnCell0ECB` (zTemp00 = pointer to PCE words, zTemp05/07 = PCE VRAM address)
- game/stage08_bank4_objects.s:885 `CALL BlockDrawTiles0D53` (object start arg; writes PCE words $01CF, $017E)
- game/stage0e_objects_c.s:1215 `CALL FillFourColumns161E` (writes PCE blank `$0110`)

### 2.2 Tile scripts / single words (A = PCE tile, zTemp04 = PCE attribute; cursor from PCE VRAM address) - 9 sites
- game/tile_script.s:38, :87, :111, :153 `JUMP RunTileScript`; :152 `CALL SetVramFromScript`; :162, :173 `CALL WriteTile`
- engine/vlist_run.s:856 and engine/vlist_m3.s:223 `CALL WriteTile` (the original's VRAM list streams: PCE words; VR_Z04 keeps zTemp04, vlist_m3.s:21)
- (engine/bg_load_alias.s:47, :53, :57 `JUMP MaskVramRowsRandom / SetVramAddresses / SetVramWriteAddress12CF` are counted in 2.4 and 2.3)
- game/maria_item4.s:105 `jsr MariaCopyVramWord` (zTemp00-03 PCE VRAM addresses)
- game/enemies_l8_st17.s:489 `CALL BossPhasesHurtFallAndTileWritesVdc`, game/enemies_l8_st18.s:211 `CALL SoundAndTileWriteAtFrame24Vdc`, game/stage0e_objects_c.s:1555 `CALL HitCountdownThenTileRowsDraw161E`, game/stage_unreached_c.s:712 `CALL SwingSlotChain07DFWriteStrips`, game/calls_b41.s:660 `VramWriteByArg161E`, :668 `VdcWriteDataLow`, :671 `VdcWriteDataHigh` (PCE words by halves)
  (WriteTile count 2.2 above: 4 WriteTile sites + 4 RunTileScript + 1 SetVramFromScript = 9 with the two in vlist; the other items here are single-site data writes, counted in 2.7.)

### 2.3 Cursor setting (PCE VRAM word address in X low / Y high) - 12 sites
- game/map_draw.s:30 `JUMP SetVramAddresses`, :52 `JUMP SetVramAddressesLong`
- game/stage_tick.s:188, :325; game/stage_gauge.s:155, :268; game/stage0c_objects_c.s:372; game/stage_boss_flash.s:69 (these are the health-bar / boss-gauge cells at $6500+/$7E00: pattern memory, section 3.5)
- engine/vlist_run.s:833, engine/vlist_m3.s:219 `CALL SetVramAddresses` (addresses < $1000 are map words)
- engine/bg_load_alias.s:53 `JUMP SetVramAddresses`, :57 `JUMP SetVramWriteAddress12CF`

### 2.4 AND / OR of a PCE word (X low mask, Y high mask) - 49 sites (AndVramData*/OrVramData* 45, AndVramWithMask088C 4)
- game/stage_tick.s:82, :96, :249, :263; game/stage_gauge.s:68, :94, :184, :209; game/stage_boss_flash.s:82
- game/stage_census.s:443, :457, :831, :845, :1221, :1235, :1629, :1643, :2019, :2033, :2451, :2465, :2864, :2878, :3301, :3315, :3704, :3718
- game/stage_b_census.s:1676, :1690, :1831, :1849
- game/stage_c_census.s:2138, :2152, :2281, :2299, :2417
- game/stage_programs_census_b.s:1697, :1723, :1847; game/stage_programs_census_c.s:490, :516, :603
- game/stage0c_objects_c.s:341, :359, :385 (AndVramDataLong / OrVramDataLong)
- game/calls_b44.s:671, :676, :681, :686 `AndVramWithMask088C`
Sampled callers (stage_tick, stage_gauge, stage0c_objects_c, census files, boss_flash) set their cursor with SetHealthBarAddress/SetGaugeAddress; the health bar is at `$6500 + ...` (stage_tick.s:60-100, 188-192 `adc #$6500`), the boss gauge at the $7E00-$7FFF pattern area (bgc:1116-1127, ENG_HUD). They are sprite pattern words in MODE3, not BG1 map words. I did not read every one of the 49 sites' addresses; see section 5.

### 2.5 Clears / state (blank PCE word) - 29 sites
- game/stage0c_objects_c.s:500, :504, :508 `CALL ClearVramBlocks12CF`; :763, :787 `JUMP ClearVramBlocks12CF`
- game/stage_b_census.s:2604, :2608, :2612 `CALL StageClearWords152D`; game/stage_c_census.s:3007, :3011, :3015 `CALL StageClearWords3CD`, :3364, :3388 `JUMP StageClearWords3CD`
- game/stage_programs_census_c.s:1238-1240 `CALL ClearStageBitRows031F`, :1241 `JUMP`; game/stage_programs_census_b.s:2475-2477 `CALL ClearStageBitRows026F`, :2478 `JUMP`; game/stage_flow.s:116 `JUMP ClearStageBitRowsFour`
- game/stage_ending.s:147, game/stage06_calls_c.s:234 `CALL MaskVramRowsRandom`; engine/bg_load_alias.s:47 `JUMP MaskVramRowsRandom`
- game/stage05_objects_a.s:289 `CALL ClearBannerArea093A`; game/stage_loose_s_c.s:909 `CALL ClearBannerArea0ECC`
- game/vectors.s:39 `JUMP ResetGameState`, :48 `JUMP ClearScreenState`

### 2.6 Reads of PCE words (PCE VRAM address in A/Y or cursor) - 11 sites
- game/stage05_objects_a.s:242 `ReadVramWord093A`, :245 `ReadVramNextWord093A`, :428 `ReadVramWord093A` (compares the PCE tile low byte to $4D)
- game/stage07_calls_c.s:3792, :3850, :3910 `ReadVramWord0394_0BFF / 0418_0BFF / 05BE_0BFF`
- game/enemies_stage0c_temp.s:1850 `ReadVramWord05FB`
- game/calls_b41.s:644 `VramReadByArg161E`, :645 `VdcReadData`
- game/stage_c_census.s:2708 `StageRowRead3CD`, :3932 `ProbeTileRead3CD`
- game/stage_c_census.s:2713, :2741 `JUMP StageOpeningWriteRow152D` (write, counted here for the 152D/3CD overlay copies)

### 2.7 Pattern work reaching bg_map (not the map) - 1 site
- game/stage07_more_c.s:1710 `CALL CopyEightVramRows0BFF` (JUMPs to BgfxRows0BFF, bgc:2114-2117)

### 2.8 Engine-internal links
- engine/kernel_sa1_frame.s:105 `CALL FrameMapFlush` (after FrameRunListChannels)
- engine/room_m3.s:743 `CALL BgmRefill`; engine/bg_load_room.s:698 and engine/bg_map_core.s:176 `CALL RmXlat` (the translators)
- Reads/writes of the PCE-form array TerrainMap outside bg_map (not call sites, but the same dependency): game/terrain.s:133 (TerrainTileRead), game/player_tile_probe.s:65, engine/room_m3.s:663 (RmRecycle scans the whole table), engine/vlist_m3.s:291 (VmReadWord), engine/bg_load_room.s:649 (clears it), engine/kernel_sa1_start.s:57 (CLEAR_BW). Also game/terrain.s:148-170 reads TerrainList (768 bytes, page = (PCE word >> 8) & 7, entry = PCE word & $FF).
- engine/tally_draw.s:227 reads the PCE cursor V_WR (`BGM_VARS+V_WR`); engine/bg_map_ops.s:164-199 reads/writes V_WR (BlendRowAddress, StageDigitAddress3CD).

## 2A. Address class of every call site (by the ORIGINAL VRAM address written, not by routine)

Classes: MAP = original VRAM < $1000 (the 64 x 64 table); PAT = $1000 and up (tile or sprite-cell patterns; $4000 and up in stages is sprite cells). Table data below was read from the disc with tools/snes/assets/disc.py's Memory (stage load replay; a read-only Python dump, not a run of the game); each address is quoted with its source. The routine name is NOT the evidence; the address is. This overrides section 2's grouping wherever they disagree: several routines whose names look like map work write patterns.

Read from the disc:
- BossFlashAddresses (6B:8D0D, stage 0): $7E00 $7E40 $7E80 $7EC0 $7F00 $7F40 $7F80 $7FC0 -> PAT (boss gauge sprite cells).
- StageTileVramAddress (6B:8E96): $6448 $6408 $6048 $6008 $6546 $6506 -> PAT (HUD digit blend; SetStageTileVramAddress puts these in the map cursor, BlendRowAddress bg_map_ops.s:150-160).
- StageEndingFadeRows (6B:9056) = MaskVramRowsByLevel0A8FRuns (stage 6, 6B:9056): $6C00 $6D40 $6D80 $6DC0 (rows, columns, step 5/1/5/5) -> PAT. Same four addresses are the stage fade (StageOpeningCopyRow/StageRowRead3CD/StageOpeningWriteRow152D rows, 024E:866 / 024F:0B1 copies).
- BlockTileAddresses0D53 (stage 8, 6C:938F): $0844 $0885 $08C6 $0907 $0948 $0989 $09CA $0A0B $0A4C $0A8D $0ACE -> MAP.
- HitCountdownTileAddresses (stage 14, 71:D02C): $03DE $039E $035E $031E $02DE $029E $025E -> MAP.
- SwingSlotChain07DF strips: $062C and $066C (bgc:2419-2434; hw/stage_unreached_c.txt) -> MAP.
Read from source: health bar `adc #$6500` (game/stage_tick.s:182, :319; stage_b_census.s:1759; stage_c_census.s:2224; stage_programs_census_c.s:421; stage_programs_census_b.s:1632 `adc #$65`) -> PAT; boss gauge cells `adc #$5D00` / `$5D40` (stage_c_census.s:3125, :4727; stage_b_census.s:1883; stage_gauge.s:100-101 "$7D00 offset"-class family: the cell is the gauge's sprite cells) -> PAT; tally board clears `ClearVramBlocks12CF` with Y = $50, $54, $5D (+X $00/$00/$80/$40) = $5000, $5400, $5D80, $5440, $5540 (stage0c_objects_c.s:496-508, :755-787; stage_b_census.s:2597-2612; stage_c_census.s:3000-3015, :3355-3388) -> PAT (bgc:1627 already diverts Y >= $20 to TallyClearCells).

Per call site (counts are sites; the six site groups of section 2 are re-split by class):

| Class | Sites | Evidence |
|---|---|---|
| MAP, settled | CopyTileBlockToVram: game/layer_columns.s:64, :240, engine/bg_load_alias.s:40 (3). BlockDrawTiles0D53 stage08_bank4_objects.s:885 (1). FillFourColumns161E stage0e_objects_c.s:1215 (1: via VramWriteByArg161E, high byte $04). VramReadByArg161E / VdcReadData / VramWriteByArg161E / VdcWriteDataLow / VdcWriteDataHigh calls_b41.s:644, 645, 660, 668, 671 (5: cursor high byte $04, DrawColumnWhenReady161E, tile words $B1xx). HitCountdownThenTileRowsDraw161E stage0e_objects_c.s:1555 (1). SwingSlotChain07DFWriteStrips stage_unreached_c.s:712 (1). SoundAndTileWriteAtFrame24Vdc enemies_l8_st18.s:211 (1: row 6, `$0180 + column`, hw/enemies_l8_st18.txt). BossPhasesHurtFallAndTileWritesVdc enemies_l8_st17.s:489 (1: `$0F00 + OBJ_WORK_E`, still < $1000, rows 60-63; hw/enemies_l8_st17.txt). ReadVramWord093A / ReadVramNextWord093A stage05_objects_a.s:242, 245, 428 (3: Y = 3, A = $31 + 2*arg = $03xx). ReadVramWord0394_0BFF / 0418_0BFF / 05BE_0BFF stage07_calls_c.s:3792, 3850, 3910 (3) and ReadVramWord05FB enemies_stage0c_temp.s:1850 (1) (the address is in the name). ProbeTileRead3CD stage_c_census.s:3932 (1: `and #$0FC0` map index). ClearBannerArea093A stage05_objects_a.s:289 and ClearBannerArea0ECC stage_loose_s_c.s:909 (2: $0C00-$0FFF; bgc:1603-1619 also clears the tally's sprite cells). ClearScreenState vectors.s:48, ResetGameState vectors.s:39 (2: the original writes $0110 over VRAM $0000-$0FFF, asm/rondo/system/video.s ClearScreenState, 16 x 256 words). | about 28 |
| PAT, settled | Health-bar / boss-gauge / boss-flash And/Or and cursor setting: stage_tick.s:82, 96, 188, 249, 263, 325; stage_gauge.s:68, 94, 155, 184, 209, 268; stage_boss_flash.s:69, 82; stage0c_objects_c.s:341, 359, 372, 385; stage_census.s (18 And/Or sites); stage_b_census.s:1676, 1690, 1831, 1849; stage_c_census.s:2138, 2152; stage_programs_census_b.s:1697, 1723, 1847; stage_programs_census_c.s:490, 516, 603 (45 sites in all; bases $6500, $5D00-$5D40, $7E00-$7FC0 from the lists above and the setter directly above each one). ClearVramBlocks12CF / StageClearWords152D / StageClearWords3CD: stage0c_objects_c.s:500, 504, 508, 763, 787; stage_b_census.s:2604, 2608, 2612; stage_c_census.s:3007, 3011, 3015, 3364, 3388 (13: $5000-$5540). MaskVramRowsRandom: stage_ending.s:147, stage06_calls_c.s:234 (2: $6C00-$6DC0); alias bg_load_alias.s:47 (the same routine; its overlay copies use the same fade addresses by name only: not read). StageRowRead3CD stage_c_census.s:2708, StageOpeningWriteRow152D stage_c_census.s:2713, 2741 (3: fade rows $6C00-$6DC0). MariaCopyVramWord maria_item4.s:105 (1: reads $6Fxx, writes $6Cxx: Maria item 4's sprite cells; bgc:1673 drops it, so the effect is lost today). CopyEightVramRows0BFF stage07_more_c.s:1710 (1: $2000 up, stage 7's water). HUD digit blend BlendStageTileRows (via SetStageTileVramAddress, not a bg_map call site but writes through bg_map's cursor: bg_map_ops.s:150-160). | about 66 |
| Not settled | See the list below. | rest |

Not settled (class not proved; do not treat as map or as pattern):
1. AndVramWithMask088C: calls_b44.s:671, 676, 681, 686 (4). The address is zBiosBl-table based (DotsRowByA088C); the table's bytes were not read.
2. RunTileScript / SetVramFromScript / WriteTile in game/tile_script.s:38, 87, 111, 152, 153, 162, 173 (7): each script begins with its own address bytes (SetVramFromScript, bgc:1353-1363; op $FE, bgc:1389); the scripts live in overlay data and were not enumerated. They are background-tile scripts by purpose; the address of each script was not read.
3. DrawColumnCell0ECB: calls_b45.s:450, 475, 631, 656 (4): ColumnDown0ECB takes the address from ScreenTileAddress0ECB (table-based); not read. DrawColumnCell0ECB itself ignores addresses >= $1000 (bgc:1807).
4. CopyBlockToVram0D6C: stage08_more_c.s:2702 (1): reads stage 8's floor from a different bank (bg_map_NOTES.txt OPEN 5); the address bytes in zTemp10-11 not read.
5. ClearStageBitRows* (8 sites in the unreached 026F/031F programs: stage_programs_census_b.s:2475-2478, stage_programs_census_c.s:1238-1241) and ClearStageBitRowsFour via stage_flow.s:116 (9 total): "the stage select picture's marks" (bgc:2526), base zTemp08-09 set by the overlay; bg_map_NOTES.txt OPEN 4 says the stage-select board is at $5008 (outside the table), which would be PAT; not proved.
6. The VRAM list streams in engine/vlist_run.s:833/856 and engine/vlist_m3.s:219/223 (4 sites): each word is classified at run time by its address (vlist_m3.s: a word at >= $1000 goes to the mirror, below to WriteTile, vlist_run.s:825-860). Data-dependent: the native form must classify each stream record at build time; the full set of streams was not enumerated.
7. SetVramAddresses thunks: game/map_draw.s:30, :52 (the converted original's routines; their class is the caller's), engine/bg_load_alias.s:53, :57 (thunks for overlay copies).
8. And/Or sites whose setter was not traced to its base: stage_c_census.s:2281, 2299, 2417 (stage 3CD gauge family; the 3CD setters read show $5D00, so they are very likely PAT, not proved).
9. HUD routines outside this list that write through bg_map's cursor (the boss gauge flash via Hud2BarMaskWord, bgc:1116-1127): addresses $7E00-$7FFF, PAT.

Consequence for the plan: by the address-class rule, bg_map proper (BG1 map, address < $1000) has about 28 settled call sites plus the not-settled groups 2-7 above (roughly 30 more sites whose class depends on data); about 66 sites (the And/Or, clears and masks of health bar, boss gauge, tally board, stage fade/ending fade, Maria item 4) are PATTERN writes that belong to the sprite-cell / tile-data owners (obj2, hud, bgfx), not to bg_map. Section 3.5 and 5 below are read with this.

## 3. The native form

Binding direction (user, 2026-12-03): no run-time conversion, no PCE emulation. Game code writes SNES words straight into the SNES map; translation is build-time from disc/asm.

### 3.1 The BG1 map word (SNES)
BG tile word, 16 bits (hardware, bsnes sfc/ppu/background.cpp as read in MODE3_NOTES.txt section 1): bits 0-9 character number; bits 10-12 palette group; bit 13 priority; bit 14 H flip; bit 15 V flip. In BG mode 3 (the decided mode, MODE3_NOTES.txt:1-3 and memory "SNES Mode 3 colour plan") BG1 is 8 bits a pixel, a pixel is its CGRAM entry directly, palette bits 10-12 do nothing (MODE3_NOTES.txt section 1: "tile.palette = paletteGroup << 8 truncated to 8 bits = 0"), priority bit 13 selects BG1 3/7. The original has only tile + palette (no flip, no priority), so the native word is: character number in bits 0-9 (slot 0 = blank; cap 640 GENERAL / 384 STAGE0, MODE3_NOTES.txt:30-33), bits 10-12 = 0, bit 13 = 0, bits 14-15 = 0 (the room build already forms exactly this: "The SNES map word: the slot, no flips, priority 0", MODE3_NOTES.txt 7.2). Layout in memory: the 64 x 64 map as 4 screens of 32 x 32 words in order TL, TR, BL, BR at VRAM map base (cell offset rule bgc:249-280; BG1SC = base>>10 << 2 | 3, MODE3_NOTES.txt:25-27). That 8 KB array is the one array; it is DMA source and the game's own view.

### 3.2 What replaces the run-time tables (all build time, from disc/asm)
1. Stage block sets in SNES form. tools/snes/engine/bg_map_data.py (183 lines) already unpacks the 24 distinct stage block sets (512 blocks x 16 words) from track02.bin (bg_map_data.py:1-17). Natively it emits each set with its 16 words already SNES words (the stage/room's tile slot numbers) so CopyTileBlockToVram's `A`+carry just selects 32 bytes of finished SNES words and copies them 4 words a row, rows 32 words (one SNES screen row, wrapping across screen boundaries at column/row 32) apart. This removes BgmXlat, BGM_BLK, BGM_VALID and the TerrainMap write from the block draw (bgc:1929-2075, 2005-2023).
2. Tile-script / list / column data converted at build time to SNES words: the RunTileScript scripts in the overlay banks, the DrawColumnCell tables (game/calls_b45.s), the list streams the original sends through VramListRun (MODE3_NOTES.txt 6.1; vlist_run.s, vlist_m3.s), and the literal words ($0110 blank, $01CF, $017E, tile writes with a PCE attribute byte in zTemp04: ops $C0-$DF in RunTileScript, bgc:1367-1369). Each PCE (palette, tile) pair becomes the SNES character number (slot) from the stage/room's tile table. `A` + `zTemp04` pairs in WriteTile become one SNES word argument (low byte A, high byte the SNES attribute byte).
3. Tile table: a build-time table PCE tile identity -> SNES slot per stage (or per room) replaces the run-time slot allocator RmXlat (room_m3.s:128-200, 1,024-entry cache, RmRecycle/BgmRefill). The 8-bit tiles themselves are made at build time from the stage's graphics banks (the pattern words and palette entries the original's streams write), as bg_load_room's older RR_TILES did for mode 1 and as MODE3_NOTES.txt 6/7 intends, but by the build, not at room start. (This is the one place the existing MODE3 design is run-time; see section 5.)
4. Terrain: TerrainMap/TerrainList. The original's TerrainTileRead (asm/rondo/object/terrain.s, converted at game/terrain.s:96-170) reads the PCE word at the cell, picks a page of $7D00-$7FFF by bits 8-10 and an entry by the low byte. Natively the terrain read takes the SNES word from the map array (the same array the flush sends), and TerrainList is rebuilt at build time keyed by the SNES character number (<= 10 bits, which fits within the 640-slot cap) instead of PCE tile number & $7FF. Same for the tile-identity compares in game code (`cmp #$4D`, game/stage05_objects_a.s:243, :428; ReadVramWord* sites 2.6): the compared constants become the SNES slot numbers of those tiles, build-time constants.
5. Per-room tile-slot sets and the 512-block cache disappear: nothing is cached at run time.

### 3.3 How each original routine's effect is reproduced natively
Write path (all write one SNES word into the native map array at the SNES cell offset, then mark the 4 x 4 block (or row) dirty; flush as today):
- CopyTileBlockToVram (original asm/rondo/system/vram_update.s:14-80, "6F:A000"): same loop shape (16 words, 4 per row, row advance $40 PCE words = one table row). Natively the destination is a cell index (row * 64 + col, only used to find the shadow offset), the source 32 bytes of SNES words from the build-time block set, destination zTemp10-11 stepping $40 with `and $0F` wrap as the original does on its high byte (the table is 64 rows). No translation, no TerrainMap copy.
- SetVramAddresses / SetVramWriteAddress (asm/rondo/system/map_draw.s:26-34): the original sets two VDC address registers. Natively "cursor" is a map cell index kept in game RAM (V_WR/V_RD are already variables, bg_map.inc:21-22); no emulation of the VDC register file is needed because the game's own converted callers can pass the cell index. For addresses >= $1000 (pattern area) the call is not a map call: those belong to obj2/hud (sprite patterns, MODE3_NOTES.txt 6.2 and 5.5) and the call site should call the obj2 writer directly, not go through bg_map.
- WriteTile (asm/rondo/system/tile_script.s:249-258): one word at the cursor, cursor + 1. Native: store the SNES word, cell + 1.
- RunTileScript / SetVramFromScript / NextVramLine (tile_script.s:138-300): same decoder (ops $00-$FF), the script bytes are the build-time SNES-word data; $C0-$DF attribute ops are folded into the words at build time.
- And/Or (map_draw.s:43-70): mask AND/OR on the word under the cursor. For the map: natively a bit operation on the SNES word with build-converted masks. For the sampled sites (health bar/boss gauge/boss-flash cells) the target is not the map (pattern memory), so they route to obj2/hud, not here. No map-targeting And/Or site was proved (section 5).
- ClearScreenState / ResetGameState / ClearVramBlocks / StageClearVramRowsOn / ClearBannerArea / FillFourColumns / MariaCopy / BlockDrawTiles0D53 / DrawColumnCell: the blank word is SNES word 0 (slot 0), or the build-time word for `$0110`; fills are `rep`/`mvn` of the SNES array; MariaCopyVramWord copies one SNES word.
- Reads (ReadVramWord*, VdcReadData, VramReadByArg161E, TerrainTileRead): read the SNES word from the map array; the callers' tile compares use SNES slot constants (3.2.4).
- FrameMapFlush: unchanged in role (SNES array to VRAM, rows or columns, VqAdd) with VMADD base 3000/1000 (non-MODE3) or 5000/3000 (MODE3), bgc:936-998.

### 3.4 Nothing in the native form
No BgmXlat, no RmXlat/RmCache/RmRecycle/BgmRefill, no BGM_BLK/BGM_VALID, no TerrainMap in PCE form, no video-memory mirror for the map, no V_MEMOKEY cache, no BgrXlat table.

### 3.5 Boundary with pattern work
Addresses >= $1000 are pattern memory in the original (VDC VRAM $1000-$7FFF: tiles and sprite cells). bg_map currently carries them in two ways: dropped (bgc:414) and, in MODE3, passed through BgmObjWord to obj2 (bgc:1132-1175). Native: those call sites (health bar, boss gauge, Erode/Dissolve, tally) address SNES tile data / sprite data directly via obj2/hud/bgfx; they are not part of bg_map. The count of the call sites in 2.3/2.4 that fall in this class is not settled (section 5).

## 4. Dependencies on other subsystems
- bg_load (room data, snes/engine/bg_load_room.s, bg_load.inc): BgRoom fields BgrValid/BgrStep/BgrEntry/BgrRoomRec/BgrXlat/BgrPairs drive BgmEnsure (bgc:118-167) and the translation; BgrVramMap sets the map base the flush uses (bg_load_room.s:409, 439, 515; flush bgc:945-956 hard-codes the same values); RR_SDIR screens (SNES words, bg_load_room.s:359) are the room's initial map; the loader clears TerrainMap/TerrainList (bg_load_room.s:640-660) and copies stage block tables into StageBlockTiles by MSU (:625-640; the game's block-index tables). Natively the room data must supply, at build, the slot table per room and the initial SNES map.
- bg_pal: the colour numbers live in the 8-bit tile pixels (MODE3: CGRAM entry in the pixel) via BgPalMap/BgPalOrig; RmXlat builds tiles from BgPalMap (room_m3.s). Natively the tile images and their CGRAM entry numbers come from the same build-time allocation as the map words (a map word's slot is only meaningful with its tile's colours). BgmEnsure/bg_pal order dependence: bg_pal's BgPalRoomEnter puts the room build's map in force (MODE3_NOTES.txt 7.4).
- room_m3.s (MODE3 room build): owns RmXlat, RmRecycle, the tile slots, the video-memory mirror (vram_mirror.s). Its role is what the build-time table replaces; BgmRefill (bgc:337) exists only to patch the run-time allocator.
- bgfx (snes/engine/bgfx_core.s): water, waves, Stage 07 rows edit tile patterns of room tiles (CopyEightVramRows0BFF to BgfxRows0BFF, bgc:2117; bg_map_ops.s:1-10); needs fixed SNES tile numbers for the tiles it rewrites.
- vlist (vlist_run.s, vlist_m3.s): the original's VRAM list streams write both map words (addresses < $1000: SetVramAddresses + WriteTile, vlist_run.s:833-856, vlist_m3.s:219-223) and pattern words; natively the lists are build-time converted (map words as SNES words straight into the array).
- obj2 (obj2_dyn.s): ObjVramReadWord/WriteWord receive the >= $1000 And/Or words (bgc:1132-1175); Erode/Dissolve pattern effects.
- hud_/hud2 (Hud2BarMaskWord, ENG_HUD, bgc:1116-1127): the boss gauge flash from And/Or.
- kernel: FrameMapFlush is called from engine/kernel_sa1_frame.s:105; VqAdd/EngBudget/EngVqArg queues; MsuFetch (BgmBlobEnsure, bgc:1897-1907); EngSceneKind (bgc:941).
- game: terrain.s/terrain_b.s/player_tile_probe.s read TerrainMap/TerrainList (PCE form); vram_update.s (BlockIndexForPlace, StageBlockTiles); layer_columns.s; tile_script.s; every call site in section 2. `tally_*` engine files read V_WR (engine/tally_draw.s:227).
- Original asm cited: asm/rondo/system/map_draw.s (SetVramAddresses 26, AndVramData 43, OrVramData 59), asm/rondo/system/vram_update.s:14 (CopyTileBlockToVram), asm/rondo/system/tile_script.s (RunTileScript 138, WriteTile 249, SetVramFromScript 265, NextVramLine 287), asm/rondo/system/video_unrun.s:15 (WriteVramList), asm/rondo/system/video.s:192 (ClearScreenState), asm/rondo/object/stage_attack.s:7 (StageClearVramRowsOn), asm/rondo/object/terrain.s (TerrainTileRead). The other converted routines carry their `; @original NAME BANK:ADDR` in bgc (e.g. bgc:1066, 1074, 1218, 1241, 1290, 1315, 1334, 1366, 1526, 1576, 1621, 1651, 1682, 1752, 1781, 1824, 2080, 2111, 2188, 2213, 2329, 2448, 2525, 2582).

## 5. Size, and what is not settled

Lines in the subsystem (wc -l): bg_map_core.s 2,590; bg_map_ops.s 219; bg_map.inc 52; bg_map_NOTES.txt 120; bg_map_dir.s 261; bg_map_runs.s 42; = 3,284. Related: BgXlatPce in bg_load_room.s about 100 lines (685-782), tools/snes/engine/bg_map_data.py 183, bg_map_blk_00..23.s (24 stubs, `.incbin` of 24 x 16 KB sets; bg_map_blk_24..108 are the scene pool of scene_banks.s, not this subsystem), room_m3.s 872 lines (the MODE3 run-time translator that bg_map calls), terrain.s 2,109 / terrain_b.s 356 / player_tile_probe.s 1,473 (the TerrainMap readers: terrain.s:133, player_tile_probe.s:65 are the only two reads in the terrain code).
BW-RAM held (bg_map.inc): BGM_BLK 16 KB, BGM_VALID 64 B, BGM_SHADOW 8 KB, BGM_SET 16 KB, BGM_VARS 256 B, BGM_STAGE 2 KB, plus TerrainMap 8 KB and TerrainList 768 B; the native form keeps only the 8 KB SNES array (plus BGM_STAGE gather area and variables).
Call sites to change: 133 (123 in snes/game, 10 in snes/engine), plus 5 direct reads of the PCE-form arrays in terrain.s, player_tile_probe.s, room_m3.s, vlist_m3.s, bg_load_room.s (and kernel_sa1_start.s's clear). By group: block/column draws 10, tile scripts/words 9, cursor setting 12, And/Or/mask 49, clears 29, reads 11, pattern work 1, engine links 12 (of which FrameMapFlush and BgmRefill are not changed by the direction).

Not settled (stated plainly, not guessed):
1. Whether the stable tile numbering is per stage or per room. A build-time slot table per room (834 room loads, MODE3_NOTES.txt 7) with the block sets pre-made in SNES form would need one SNES set per (room, block set), which could be large; per-stage numbering conflicts with the 640 / 384-slot caps, where six loads exceed 640 (MODE3_NOTES.txt 7, 7.2: stage 09 step 1 entry 3 needs 715). I did not measure either size; not decided here.
2. The current MODE3 design makes the 8-bit tiles at run time from the mirror (RmXlat). That is run-time translation under the ruling; the build-time replacement (tiles pre-made from stage banks and palettes per room) is outside bg_map's files (room.py / room_m3.s owner).
3. Tile scripts, list streams and the column tables: the complete set of overlay-bank scripts to convert is not enumerated (bg_map_NOTES.txt NEEDS 5 says the script words were never collected).
4. Which of the 49 And/Or/mask call sites hit the map and which hit pattern memory. Read: stage_tick, stage_gauge, stage_boss_flash, stage0c_objects_c, and a sample of the census files (health bar at $6500+, gauge cells, boss flash); all of those address pattern memory. Not read: every census overlay's address setter; AndVramWithMask088C's target addresses (calls_b44.s:671-686, via zBiosBl tables); the contents of the 088C table. bg_map_NOTES.txt reports the map and pattern effects together and says half the area's names are pattern effects (OPEN 1).
5. The PCE attribute bits other than palette that may be in a map word: the original words are `palette << 12 | tile` (bg_map.inc:3-5 comments); the scripts' `$D0-$DF` low-nibble attribute ops (bgc:1367-1369) change the high byte's low nibble, which in a PCE word is tile bits 8-11; whether any script sets bits that mean something other than tile/palette is not checked.
6. Whether terrain-class lookup keyed by SNES slot is exact for every handler in terrain.s (attributes $80-$9B go to stage handlers by page); only the data flow was read (terrain.s:96-170), not the handlers.
7. The uncommitted state: bg_map_core.s has 67 uncommitted MODE3 lines; the NOTES file bg_map_NOTES.txt predates MODE3 (it describes BgrXlat and mode-1 addresses). Sizes and line references above are the working tree's.
