# Address classes of the unsettled video-memory write sites, census reachability, stage copy lists

Measured 2026-12-03, read-only. Nothing built, nothing run in the game. Method: tools/snes/assets/disc.py `Memory` replays each stage's loads (`m.start(); m.stage(id, character)`); tables were read from the replayed banks; sprite cells from tools/snes/assets/kinds.py `sprite_words` (every cell named by a part of a frame of the stage's sprite sets, address/64); lists run through tools/snes/assets/video.py (`tables`, `Video.entries` = the addresses each list entry wrote); copy lists and tables found by tools/snes/engine/vlist_build.py's `Overlay`. Scratch scripts: /private/tmp/claude-501/ms/ (not in the repository).

Classes (the rule given): MAP = original VRAM word address < $1000; SPRITE CELL = address >= $1000 and some sprite frame of the stage names the cell (address / 64); BG TILE = address >= $1000 and no frame names it. "48/48" below means all 24 stage ids x both characters (stages 00 02 04 05 06 07 08 09 0A 0B 0C 0E 10 and secret 82-8A 8C 8E).

## 1. Sites

### 1.1 AndVramWithMask088C: snes/game/calls_b44.s:671, :676, :681, :686 (routine FourMaskedRows088C, from DotsRowByA088C calls_b44.s:~600)
- Address = a word of the table DotsRowByA088CColumns (70:BD0B) + (zBiosDl & $0F), then +$10, +$20, +$30 over the four calls; a word whose high byte is 0 ends the call (calls_b44.s:660-662).
- The code and table exist only in stage $84's replay (the only stage whose bank $70 holds DotsRowByA088C's bytes `da 18 69 09`). Table words read from the disc: $0000 $0000 $5000 $5040 $5080 $50C0 $5100 $5140 $0000 $0000 $0000 $0000 $55C0 $0000 $5600 $5640 $0000 $0000 (the bytes after 36 are code, not table).
- Written: $5000-$517F (six pieces of $40) and $55C0-$567F (three pieces): 576 words. Class: SPRITE CELL, 48/48 (stage $84 itself: all 576 words named by frames).

### 1.2 tile_script.s (game/tile_script.s:38, :87, :111, :152, :153, :162, :173: RunTileScript, the Alternate ops, SetVramFromScript, WriteTile)
- These are the interpreter's internals. The only entry is DrawTileScript (original 6A:644D), through the stage program's group table (word at $8014 of bank $6B). I parsed every script the same way tools/snes/logic/overlaycells.py `ts_parse` does (windows $8000 = bank $6B, $A000 = $70, $C000 = $71) and ran the ops ($FE new address, $F0 next line +$40, $00 literal word, $01-$7F runs, $80-$BF literal run, $E0 jump) to get the address of every written word.
- Result: every word of every script of every stage is below $1000. Class: MAP, for all of it. No script writes a pattern.

| stage | scripts | words | address range |
|---|---|---|---|
| $02 | 21 | 488 | $0090-$0DE7 |
| $04 | 9 | 297 | $025C-$0C57 |
| $05 | 29 | 673 | $0331-$055B |
| $06 | 14 | 170 | $0300-$0DFD |
| $07 | 50 | 505 | $001C-$0657 |
| $08 | 15 | 88 | $039C-$0DE7 |
| $09 | 2 | 24 | $0A96-$0B58 |
| $0A | 21 | 656 | $020C-$066F |
| $0B | 8 | 32 | $02B4-$0BFD |
| $0C | 8 | 116 | $01A0-$0643 |
| $0E | 16 | 206 | $00A2-$04CF |
| $82 | 1 | 36 | $0A08-$0AE7 |
| $83 | 3 | 96 | $0C16-$0DD9 |
| $84 | 6 | 37 | $0535-$0CC2 |
| $85 | 3 | 96 | $02E8-$04AB |
| $86 | 19 | 224 | $020A-$05DA |
| $87 | 11 | 130 | $045A-$09E8 |
| $88 | 3 | 90 | $04BB-$05FF |
| $8A | 2 | 8 | $0508-$0549 |
| $8C | 8 | 116 | $01A0-$0643 |
| $8E | 8 | 84 | $01A0-$05C9 |
| $00, $10, $89 | none: the word at $8014 is not a group table on the disc (as overlaycells.py reports); DrawTileScript has no data there | - | - |

Literal ops ($00, $80-$BF) carry the tile low byte from the script and the attribute from zTemp04; the count above counts them as written words. Ops with a count field of 0 ($20, $40, $60 = 256 in the original) do not occur in these scripts' counts as parsed; not separately checked per op.

### 1.3 DrawColumnCell0ECB: snes/game/calls_b45.s:450, :475, :631, :656 (ColumnDown0ECB, ColumnUp0ECB, ColumnDownB0ECB, ColumnUpB0ECB; stage 09 only)
- Start address from ScreenTileAddress0ECB (asm/rondo/object/leaf_b2.s:38): low byte = ((x + ScrollX) >> 3 & $3F) + (((y + ScrollY) << 3) & $C0), high byte = (ScrollYHi & 1) << 3 | ((y + ScrollY) low byte >> 5): a 4-bit high byte, so $0000-$0FFF always. Run-time state only picks the cell inside the map.
- DrawColumnCell0ECB (asm/rondo/object/stage_loose_s_c.s:677) then writes 2-6 words down the column with the VDC increment set by high byte $10 (+64 words, one map row each): column cell lengths read from the tables ($D5C8, $D5F6, $D7FD, $D825 of stage 9's object bank): 2 to 6 words.
- Class: MAP, start address $0000-$0FFF. Not settled: a column that starts in the last four map rows (start >= $0EC0) would run its 5th/6th word past $0FFF into $1000-$113F; whether the ripple columns can start that low (a function of the object's Y and the scroll) was not measured. All words below that are MAP.

### 1.4 CopyBlockToVram0D6C: snes/game/stage08_more_c.s:2702, via DrawBlockListToVram0D6C (stage 08)
- The seven block lists (table DrawBlockListToVram0D6CLists 74:DC5D, bank $74 at $C000) read from the disc: start addresses $0824, $0924, $0A24, $0B24, $0C24, $0D24, $0E24, each 3 blocks wide (+4 words per block), four rows of 4 words $40 apart, high byte masked `and #$0F` (asm/rondo/object/stage08_calls_c.s:3998-4001).
- Written: $0824-$0EFF. Class: MAP. Never reaches $1000 (the mask keeps it below).

### 1.5 ClearStageBitRows*: stage_flow.s:116 (ClearStageBitRowsFour), stage_programs_census_b.s:2475-2478 (026F), stage_programs_census_c.s:1238-1241 (031F)
- The only caller of the vector $8009 (ClearStageBitRowsFour) in the original is RichterDeathPointRow/Step (asm/rondo/object/richter_objects.s:1000-1046): zTemp08-09 = $6080, six points $40 apart ($6080 $60C0 $6100 $6140 $6180 $61C0). Each point runs ClearStageBitRows four times; each row address = zTemp08 + (zTemp0F >> 4) in the low byte (+$10 per row, high byte fixed, peer_findings.md), so the largest low-byte sum is $C0 + $0F + $30 = $FF: no wrap.
- Written: $6080-$61FF (the player's cells $182-$187). Class: SPRITE CELL, 48/48 (every word of $6080-$61FF is named by a frame in every stage x character).
- The 026F and 031F copies (stage_programs_census_b/c) are the same code in sectors no scene loads (section 2): same addresses, never run.
- bg_map.md's guess (stage select board at $5008) is not what the code does: there is no stage-select caller; the only caller is Richter's death.

### 1.6 VRAM list streams: engine/vlist_run.s:833, :856; engine/vlist_m3.s:219, :223 (SetVramAddresses + WriteTile per word)
Measured by running every list of both tables of every stage overlay (video.py `tables`) and the two scene overlays, classing each write by its own address.
- Stage overlays ($1 per stage, 24 stages): the ONLY lists with map writes: list 108 ($6C) in every stage, and stage $0E lists $85-$8C.
  - List 108: 1,024 map words ($0000-$07DF, written in full) + 784 pattern words $1100-$140F, of which 784 are BG TILE (stage $06: 768 BG TILE + 16 SPRITE CELL). Mixed list: map side and pattern side are separate writes with their own classes.
  - Stage $0E lists $85-$8C: map only, 48 or 16 words each inside $0400-$04FF ($85 $040C-$04D7, $86 $0400-$04FF, $87 $042C-$04F7, $88 $041C-$04E7, $89 $0408-$04CB, $8A $0438-$04FB, $8B $0428-$04EB, $8C $0418-$04DB): MAP.
  - Every other stage list (about 3,100) writes only addresses >= $1100: SPRITE CELL words (60-80 thousand words a stage) or BG TILE words (0.8-55 thousand a stage); about 30 lists in all stages together name both kinds. Per stage totals are in section 4.
- Scene overlay 00C5 (scene 4), 29 lists: lists $00 $02 $03 $07 $09 $0E-$18 $1A-$1C write only the map; lists $04 $05 $06 $08 $0A $19 write map (1,024-4,096 words) and patterns (2,944 not named by a frame, 4,192-23,424 named, per the loaded scene's own sprite sets). Scene overlay 0111 (scene 7): lists $00-$02 each write map and patterns (63 / 2,498 / 3,443 map words). These scene counts use the sprite sets that `kinds.sprite_words` finds in the scene's memory; I did not check that set is the one active on the file/ending screens, so the SPRITE CELL / BG TILE split of scene patterns is not settled (see 3.3).
- Class of the sites: data-dependent per record; the runtime test (address < $1000) the sites make today is the right test; no site mixes classes inside one write.

### 1.7 SetVramAddresses thunks: game/map_draw.s:30, :52; engine/bg_load_alias.s:53, :57
- No address of their own. Their callers (all `CALL SetVramAddresses*` in snes/game): stage_tick.s:188 and :325 (health bar: $6500 + (($5E - health) & $F0) * 8 + (($5E - health) & $F) = $6500-$6537), stage_gauge.s:155 and :268 and stage0c_objects_c.s:372 (boss gauge: $7D00 + $40 + the same two nibbles + 0 or $1C0 = $7D40-$7F37), stage_boss_flash.s:69 (BossFlashAddresses $7E00 $7E40 ... $7FC0, 64 words each), plus the census copies through bg_load_alias.s:49-57 (SetVramAddresses026F/031F/152D/3CD: ClearStageBitRows, StageHealthBarAddress, boss bar, StageBarErase).
- Class of every one of those: SPRITE CELL. Checked: $6500-$6537, $7D40-$7F37, $6080-$61FF, $7E00-$7FFF are named by frames in 48/48 stage x character cases.

### 1.8 stage_c_census And/Or sites: stage_c_census.s:2138, :2152, :2281, :2299, :2417
- :2138, :2152 StageHudStep3CD: address from StageHealthBarAddress3CD (stage_c_census.s:2202): `adc #$6500` + the nibbles above = $6500-$6537. SPRITE CELL (48/48).
- :2281, :2299 StageBossBarStep3CD: StageBossBarAddress3CD (:2308) `adc #$7D00` + $40 + nibbles + 0/$1C0 = $7D40-$7F37. SPRITE CELL (48/48).
- :2417 StageBarErase3CD: 64 words at each of the eight pieces of StageBossBarPieces3CD (disc bytes, stage_c_census.s:4983): $7E00 $7E40 $7E80 $7EC0 $7F00 $7F40 $7F80 $7FC0. SPRITE CELL (48/48).
- Same program family, same bases: stage_census.s (18 And/Or sites, `AndVramDataAt..`: SetHealthBarAddress026E etc., $6500 / $7D00 family), stage_programs_census_b.s:1697, :1723, :1847 (gauge $7D00+$40, BossFlashAddresses026E = $7E00-$7FC0, stage_programs_census_b.s:3423), stage_programs_census_c.s:490, :516, :603, stage_b_census.s:1676, :1690, :1831, :1849 (152D copy: health bar `adc #$65`, boss bar `adc #$5D40`, pieces StageBossBarPieces152D = $5E00 $5E40 ... $5FC0, stage_b_census.s:3544): all PAT. For the 152D copy ($5D40-$5FFF) I did not run the sprite-cell test; it is unreachable code (section 2).
- Note: stage_c_census.s:3125 and :4727 `adc #$5D00` (TallyReveal3CD, the tally cell row) is $5D80-$5DFF region: tally cell words; class from bg_map.md 2A (tally board $5000-$5D80), tested for the five tally base addresses in 1.9.

### 1.9 Other sites whose address bg_map.md 2A gave: tested with the sprite-cell rule
Each address below is named by sprite frames in 48/48 stage x character cases, unless noted:
- HUD digit blend StageTileVramAddress $6448 $6408 $6048 $6008 $6546 $6506: SPRITE CELL.
- Stage fade / ending fade $6C00 $6D40 $6D80 $6DC0 (MaskVramRowsRandom, StageRowRead3CD, StageOpeningWriteRow152D): SPRITE CELL.
- Tally board clears (ClearVramBlocks12CF, StageClearWords152D/3CD) $5000 $5400 $5D80 $5440 $5540: SPRITE CELL.
- Boss gauge/boss flash $7E00-$7FC0, health bar $6500/$6540: SPRITE CELL.
- Maria's item copy source $6F00, destination $6C00: SPRITE CELL.
- Erode (stage 16) $5000-$51C0: SPRITE CELL.
- $5D00-$5D7F (the census tally/boss cells): SPRITE CELL in every stage except $07, $8A, $8E (not named there, 128 words of the range). Only reached in the census copy.
- MAP, as bg_map.md 2A has them and not re-measured: CopyTileBlockToVram, BlockDrawTiles0D53 ($0844-$0ACE read), FillFourColumns161E, Vram*ByArg161E, HitCountdown ($02DE-$03DE), SwingSlotChain07DF ($062C/$066C), SoundAndTileWriteAtFrame24, BossPhasesHurtFall (<$1000), ReadVramWord* (3 sites), ReadVramWord0394/0418/05BE/05FB, ProbeTileRead3CD, ClearBannerArea093A/0ECC, ClearScreenState/ResetGameState.

## 2. Census files: reachability

Evidence: (a) which disc sectors any load replays: I replayed every scene $00-$5E (start + `Memory.scene(n)`) and every stage x character x route (`Memory.stage`) and collected the sectors read. Of the sectors the census files stand for, only 00C5, 0111 (video overlays), and the stage programs 024D, 024E, 024F, 12CF, 12D1, 13F1, 0EB1 are ever read. Not read: 0441 0651 1231 1845 1A31 1AA0 1B91 1C2F 1CF1 1DDA 25F7 14E1 1531 1551, 026D 026E 026F 031D 031E 031F 03CD-03D0 043D 043E 064D 064E 10DD 10DE 122D 122E 14DD 152D-1530 1A2D 1A2E 1B8D 1B8E 1CED 1CEE. (b) The source notes in each file. (c) Code (not comment) references into each file's exports from files outside the census group (grep with comments stripped). (d) Linked: tools/snes/logic/gamebuild.py assembles every snes/game/*.s; build/snes/game/rondo_game.map shows all ten census objects linked (game_effect_slots_census 0x7114 bytes, _b 0x4DAB, list_channels_census 0x151D, stage_b_census 0x1C58, stage_c_census 0x29DD, stage_census 0x3179, stage_programs_census 0x47, _b 0x1D5E, _c 0x2BB4, _d 0x1BC7). vram_update_census.s is empty (no code, no object).

| file | routines | sectors it stands for | loaded by any scene/stage? | notes in file | code references from outside the census files | verdict |
|---|---|---|---|---|---|---|
| effect_slots_census.s | 107 | 0441 0651 1231 1845 1A31 1AA0 1B91 1C2F 1CF1 1DDA 25F7 | none | no @unreachable text | game/stage_script_slots.s:48 `JUMP EffectFlash1A31`; game/effect_slots_b.s (about 20 `JUMP ClearEffectSlot1A31` / `EffectColour1A31` / `EffectFade1A31`); engine/kernel_sa1_frame.s:336 `CALL SetOverlayEffectCells` | LINKED AND REACHED in part: the 1A31 family is the effect code the loaded stages use (same bytes as in loaded programs); the other overlays' sets are never selected. Not split per routine. |
| effect_slots_census_b.s | 39 | 00C5 0111 14E1 1531 1551 | 00C5, 0111 yes; 14E1 1531 1551 no | 16 routines "Nothing the game does loads this program" (the 14E1/1531/1551 ones) | game/front_end_copies.s:252 and engine/vlist_run.s:305 `JUMP RunListChannels0111`; game/ending.s:1915 `JUMP EffectFlash0111`; kernel_sa1_frame.s:338 `CALL SetOverlayEffectCellsB` | 00C5/0111 routines REACHED; the 14E1/1531/1551 ones UNREACHABLE (16 flagged) |
| list_channels_census.s | 19 | 0441 0651 1231 1A31 1B91 1CF1 25F7 1531 14E1 1551 | none | 8 routines "Nothing the game does loads" | engine/vlist_run.s:282 `CALL RunListChannel14E1`, :296 `CALL RunListChannel1531`, on BgPalCtx 3 / 4 | UNREACHABLE: BgPalCtx 3/4 are set by BgPalSetVideoOverlay (engine/bg_pal_core.s:1176-1215) only when the loader reads sector 14E1 / 1531 into bank $6C; no load does. The two calls are dead branches. |
| stage_b_census.s | 117 | 152D-1530 | none | "No read the game makes loads these sectors" | none | UNREACHABLE (linked, never entered) |
| stage_c_census.s | 154 | 03CD-03D0 and 031D's tally | none | same note | only comments (engine/tally_draw.s:72 etc. name TallyCell3CD in a comment; no code uses the exports) | UNREACHABLE |
| stage_census.s | 54 | 026E 031E 043E 064E 10DE 122E 1A2E 1B8E 1CEE | none | same note | none | UNREACHABLE |
| stage_programs_census.s | 1 | 026D | none | "Nothing the game does loads this program" | game/overlay_vectors.s:24 `JUMP StageModeStep026D` (StageVec8000_050D, the loaded program 050D's frame vector) | REACHED through that vector: StageModeStep026D is a jump table by zGameSubMode, with the loaded stage program's own bytes; the "unloaded" note is about the sector, not the converted routine. The 026D census file is how the loaded stages' dispatch is linked. |
| stage_programs_census_b.s | 112 | 026D/026E/026F programs | none | 108 flagged "Nothing the game does loads" | game/stage_demo_pads.s:594 is a comment | UNREACHABLE (108 flagged; the 4 unflagged have no outside code reference either) |
| stage_programs_census_c.s | 90 | 031D 043D 064D 10DD 122D (031F...) | none | 86 flagged | comments only (stage_demo_pads.s, bg_load_alias.s:3) | UNREACHABLE |
| stage_programs_census_d.s | 38 | 1A2D 1B8D 1CED 14DD 1531 | none | 38 of 38 flagged | comments only | UNREACHABLE |
| vram_update_census.s | 0 | - | - | - | - | empty |

Consequences for section 1: every And/Or/clear site in stage_census.s, stage_b_census.s, stage_c_census.s, stage_programs_census_b/c/d.s is in unreachable code; the addresses there are given only because the task asked. Of the site rows above, the reachable ones are: stage_tick.s, stage_gauge.s, stage_boss_flash.s, stage0c_objects_c.s (And/Or, cursor), stage_flow.s:116 (ClearStageBitRowsFour), calls_b44.s (stage $84), tile_script.s, calls_b45.s, stage08_more_c.s, vlist_run.s, map_draw.s, bg_load_alias.s:53/:57 (the thunks themselves, called by reachable and unreachable callers).

Not settled: whether a reachable game file reaches a census routine through a jump table (`.addr NEAR_...` words in the programs' own tables) instead of a `JUMP` text; I searched call text only.

## 3. Stage copy lists, and the open item in vlist.md

### 3.1 The answer
The stage tables vlist.md called "mixed" or "map-writing" copy lists ($00, $07, $0A, $10, $83-$8A) are NOT copy lists. They are second-table VRAM lists ($80 + n) that vlist_build.py's `parse_copy` read as if they were copy commands:
1. In every one of those stages `copy_at == second_at`: the copy-table address the parser finds in the overlay code equals the table of VRAM lists $80 and up (`video.second_table`). It is one table of pointers; entry n is a copy list only if a kind-3 channel starts list n, and VRAM list $80+n only if a kind-2 channel starts $80+n.
2. Nothing starts a kind-3 channel in those stages. Kind 3 is started only by: StartListChannelKind3 callers in asm/rondo (stage05_objects_a.s:585 list 0 ch 5; stage0c_objects_c.s:1519, calls_b45.s:854, calls_b37.s:254 lists (ScrollX>>1)&7 ch 4; calls_b37.s:406 lists (ScrollX>>3 & $F)+3 ch 4; enemies_l8_st17.s:343 list 0 ch 5; file_menu.s and ending.s:870 scene lists) and by the object stream's record handler 3 (StreamStartListKind3, asm/rondo/object/stream.s:600). I scanned every loaded bank of every stage for `jsr $403C` (VecStartListChannelKind3) and parsed every stream record of every section ($A000 window = bank $6F, 10-byte records, section table found from the `LevelStreamLo` store, e.g. stage 00 $9BD2): no call and no kind-3 record in stages $00 $02 $07 $09 $0A $10 $82 $83 $84 $87 $89 $8A $8E. The stream's kind-2 records in $07 start $83 $84 $85 $87 and in $0A $83 $84 $85: exactly entries n = 3 4 5 of $07 and 3 of $0A that the parser called "copy lists".
3. The parsed "copy commands" are junk: the "sources" are $0001, $0080, $12FF, $14FF, $10FF (VRAM-list header bytes read as copy operands). Read as VRAM lists, the same entries run in video.py and write 128-8,704 pattern words each (stage $84 list $80 writes 4,608 words, stage $0A list $88 writes 4,096 BG TILE + 4,096 SPRITE CELL words).
Result: of the stages vlist.md marked "map->pattern / pattern->map / mixed" (00, 07, 0A, 10, 83-8A) none has a real copy list that writes the map. Their lists belong in the VRAM-list class (3.2, all pattern writes; the map writes of these stages are list 108 and 0E $85-$8C, section 1.6). Also: stage $02's entry n=4, $09 none, $10 entries 1, 2, 15 are the same case.
- Not settled: stages $06 and $08: my stream parse of $06 finds 0 records and of $08 channel numbers 28, 38, 144 (a misparse; the stream there is laid out differently). Their copy lists (below) therefore have no start found; stage $06 is not a shared table (`copy_at != second_at`), $08 is not either. Also $88 list 0: no starter found (stream has 9 records, none kind 3; no `jsr $403C` in the stage); $0B/$0C/$8C starts are code ($93BB bank $70, $9063 / $8495 bank $71, matching `and #7` on the scroll).

### 3.2 The real copy lists (tables not shared), source and destination classed separately, per word
Each side classed by its own address (SPR = sprite cell named by a frame of the stage; BGT = BG tile; MAP).

| stage | list(s) | steps | source range | source class | destination range | dest class | started by |
|---|---|---|---|---|---|---|---|
| $04 | 0 | 7 | $1110-$1170 | BGT | $34D0-$35E0 | BGT | stream kind-3 records, ch 5 |
| $04 | 1 | 3 | $11B0-$13F0 | BGT | $1990-$1A50 | BGT | stream kind-3 records, ch 5 |
| $05 / $85 | 0 | 31 / 9 | $1EB0-$20C0 / $1150-$12D0 | BGT | $1D70-$1EB0 / $1C20-$2410 | BGT | WavingBackdrop093A (stage 05); stream record (stage 85) |
| $06 | 0 | 9 | $20B0-$3170 | BGT | $2080-$2BD0 | BGT | not found (see 3.1) |
| $08 | 0-7 | 3 each | $2120-$22A0 | SPR | $20F0-$2120 | SPR | not found (see 3.1) |
| $0B, $0C, $8C | 0-7 | 1 each | $1400-$1580 | BGT | $1390-$13C0 | BGT | code, list = (ScrollX >> 1) & 7, ch 4 |
| $0E | 0 | 3 | $2040-$2060 | BGT | $1D80-$1DA0 | BGT | stream, ch 5 |
| $0E | 1 | 56 | $2D00-$3AC0 | SPR (5,632 words) | $14E0-$2640 | BGT 3,072 + SPR 2,560 | stream, ch 5 |
| $0E | 2 | 6 | $3300-$3840 | SPR | $1E00-$1FC0 | BGT | stream, ch 1 |
| $0E | 3-18 | 2 each | $2400-$2500 | SPR | $19A0-$19C0 | BGT | code, list = (ScrollX >> 3 & $F) + 3, ch 4 |
| $86, $88 | 0 | 1 | $2DC0-$2DFF | SPR | $0FC0-$0FFF | MAP | $86: object code at bank $70:$8F09 (list/channel from the code before it: ldx #5); $88: not found |

The $86/$88 entry reads a sprite-cell source and writes the map's last row (cells 48-63 of row 63): a source class SPR and a destination class MAP in one step. This is the only stage copy step whose two sides differ in this way (the shared-table "mixed" ones in 3.1 are not copy steps).

### 3.3 Scene overlays (00C5, 0111): copy lists, source and destination separately
| overlay | list | steps | source | source class | destination | dest class |
|---|---|---|---|---|---|---|
| 00C5 | 0 (ch 7, file screen) | 8 x 192 words | $1500-$1AFF in 8 frames | SPRITE CELL for the first four ($1500-$17FF), PAT (not named) for the last four | $1440-$14FF | SPRITE CELL (per the scene's sprite sets; contradicts the vlist.md/NATIVE_PLAN assumption that $1440 are background tiles $144-$14F) |
| 00C5 | 1 (ch 6) | 11 steps of 2-16 words | $13D0 and $1200 | not named by a frame (PAT) | $0FF0-$0FFF | MAP (pattern source, map destination) |
| 00C5 | 2-7 | 1 x 7 words | $0225 $0325 $0425 | MAP | $0564 / $0575 | MAP |
| 0111 | 0 | 2 x 64 words | $3450 / $3490 | $3450: PAT; $3490: 48 PAT + 16 SPRITE CELL | $3410-$344F | PAT |
Not settled: whether the sprite sets I read for scene 4 and scene 7 (`kinds.sprite_words` over the scene's loaded memory) are the sets active when these screens run; that decides the SPRITE CELL/PAT labels in this table. The MAP sides do not depend on it.

## 4. Stage VRAM list totals (all lists of both tables, words written, with repeats)
Lists classed by write. Columns: SPR = sprite-cell words, BGT = BG tile words, MAP = map words; every stage has list 108 (MAP 1,024 + BGT 784, stage $06 has 16 of those in a sprite cell). Stage $0E adds MAP 256 (lists $85-$8C).
| stage | SPR | BGT | MAP |
|---|---|---|---|
| 00 | 61,056 | 784 | 1,024 |
| 02 | 56,832 | 4,880 | 1,024 |
| 04 | 68,864 | 55,312 | 1,024 |
| 05 | 74,288 | 10,384 | 1,024 |
| 06 | 78,928 | 11,968 | 1,024 |
| 07 | 59,200 | 10,400 | 1,024 |
| 08 | 61,632 | 4,608 | 1,024 |
| 09 | 71,680 | 22,416 | 1,024 |
| 0A | 77,888 | 13,072 | 1,024 |
| 0B | 72,576 | 23,440 | 1,024 |
| 0C | 80,192 | 784 | 1,024 |
| 0E | 70,272 | 3,520 | 1,280 |
| 10 | 76,288 | 784 | 1,024 |
| 82 | 75,072 | 784 | 1,024 |
| 83 | 75,072 | 1,808 | 1,024 |
| 84 | 65,152 | 784 | 1,024 |
| 85 | 37,056 | 784 | 1,024 |
| 86 | 76,096 | 784 | 1,024 |
| 87 | 54,720 | 1,296 | 1,024 |
| 88 | 74,112 | 784 | 1,024 |
| 89 | 37,056 | 784 | 1,024 |
| 8A | 68,928 | 784 | 1,024 |
| 8C | 57,152 | 784 | 1,024 |
| 8E | 37,056 | 784 | 1,024 |
(These count only the lists whose pointers parse in both tables (`video.tables` stops at the first bad entry); a list past a bad pointer is not in them.)

## 5. Not settled (stated plainly)
1. Stage $06 and $08 copy lists: no starter found (stream parse failed for these two stages: 0 records, impossible channel numbers); their sources/destinations are measured, who starts them is not.
2. Stage $88 copy list 0 ($2DC0 -> $0FC0): no starter found.
3. Column draws (1.3): whether a column can start in map rows 59-63 and spill past $0FFF.
4. Scene copy lists (3.3): SPRITE CELL vs PAT labels depend on which sprite sets are active on those screens.
5. Census files (section 2): reachability through jump tables, and the per-routine split inside effect_slots_census.s (which of its 107 routines the loaded stages actually run: only the 1A31 family was matched by name).
6. stage_b_census.s' 152D copy bases ($5D40, $5E00-$5FC0) were not run through the sprite-cell test (unreachable code).
7. The unflagged routines of stage_programs_census_b.s (4 of 112) have no "Nothing the game does loads" note; no outside reference to them was found.
