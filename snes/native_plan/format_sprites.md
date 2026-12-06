# Native sprite-cell effects: data format and routine contracts

Written 2026-12-03. Generator: `tools/snes/native/sprites.py` (run from the repository root, 3 s; reads the disc, writes only `build/snes/native/sprites/`). Engine: `snes/native/sprites.s` (includes the generated `sprites_tabs.inc` and `glyph_tabs.inc` from that folder, so the assembler needs `-I build/snes/native/sprites`). Nothing existing was edited; nothing was linked, built into a ROM or run. Proof so far: the generator's own checks (section 6) and `ca65` assembling `sprites.s`.

Rule applied (NATIVE_PLAN.md): no run-time translation. Every translation from the original's PC Engine form (a VRAM word address, a word's high/low bytes, a plane/row word index) is made once, in `sprites.py`; the run-time code adds a fixed offset to a slot's address and does a byte operation.

## 1. The geometry (made once, in sprites.py)

A PC Engine pattern cell is 64 words: word i is plane `i >> 4`, row `i & 15`; its HIGH byte is the left 8 pixels, its LOW byte the right 8 (bit 7 / bit 15 leftmost). The SNES cell (obj2's dynamic cell form, 128 bytes) is: left-top tile, right-top tile, left-bottom tile, right-bottom tile, each 32 bytes (rows 0-7: planes 0/1 at `row*2 + {0,1}`, then planes 2/3 at `16 + row*2 + {0,1}`).

    left byte offset of word i = (row & 8) * 8 + (row & 7) * 2 + (plane & 1) + (plane & 2) * 8      right byte = +32

`woff()` in sprites.py is that function; the generator checks it against `obj_build.cell_blob` (40 cells). Everything below is built from it.

## 2. Slots and profiles

A SLOT is dynamic cell d (0-95) of obj2's OBJDYN store (`$43:1000 + d*128`, obj_defs.inc). The directory/dirty/colour-mask arrays of obj2 (`OD_DIR`, `Obj2DynP`, `Obj2DynMask`, `Obj2DynDirty`) are used as they are: an edit sets `Obj2DynDirty[d]`, `Obj2Reloads` sends a dirty cell that has a ring slot, `ObjQueueLoads` loads one that has none (obj2_NOTES.txt 2.3). A store offset is `slot*128 + byte offset` (0-12,287).

Slot assignment, per profile (`slots.txt` lists every one):

| profile id | what | slots |
|---|---|---|
| `(stage & $1F) \| (stage >> 2 & $20)` (0-$10, $20-$2E) | a stage (both characters) | slots 0-40 = the HUD group, the same in all 25 stages: cells 180-187 190 191 194-19E(even) 1B0-1BF 1F8-1FF; then the stage's own cells (erosion, dissolve, masks, 088C), 41-70 slots in all |
| 48 | scene $58 (disc scene $59) | 96: six text lines of 16 cells, line places $7000 $7400 $7800 $7C00 $0800 $0C00 (slot = line*16 + column) |
| 49 | scene $5A (disc scene $5B) | 96, same layout (places read from 6B:8D84) |
| 50 | the continue screen | 8: cells $1B8-$1BF (the eight letters, $6E00 + $40 each) |

`SprProfBase` holds, per profile, `nslots` then per slot `(pattern cell word, mode byte)`; `SprProfOfs[id]` is the profile's offset, `$FFFF` none. Mode 0: copy the cell the directory names, keep its colour mask; 1: copy it, open the mask to `$FFFE` (the effect adds pixels: HUD digits, bar, gauge); 2: start zeroed, mask `$FFFE` (text, letters). The pattern cell is the sprite pass's directory key (build constant, one per slot), not an address; it goes when frames name slots (obj2.md 3.1).

Checked per stage against the stage's sprite sets' frames (obj_build rule): every slot cell is named by a frame (0 missing); 11 of the 41 HUD-group cells (180 181 190 191 194 195 196 198 19A 19C 19E) are cells obj_build's stage rule drops (section 7, item 3).

## 3. The build's tables (`sprites_tabs.inc`), cited to the original

| Table | Content | Original |
|---|---|---|
| `SprWordOff[64]` | left byte offset of word i | geometry |
| `SprPhaseOff[4][16]` | for phase t, the left offsets of rows t, t+4, t+8, t+12 in planes 0-3 | `DissolveWords0E0A260` etc. (dissolve_b.s): rows `r & 3 = phase`, four planes |
| `SprRowOff[16][4]` | row r: left offsets of planes 0-3 | `MaskVramWords0D6C` (stage08_calls_c.s 74:DF18), `StageClearBitRows152D` (152E:678), `AndVramWithMask088C` (088C:4DB): four words $10 apart |
| `SprMaskL16`, `SprMaskR16` | column index 0-15: left / right byte AND mask (one pixel column) | `MaskVramWords0D6C` Hi/Lo (74:DF73/DF6B, read 16 on) = `StageClearBitHi/Lo` (6B:932F/9327): identical (checked) |
| `SprHudGlyph[16][5][2]` | `StageTileRows` byte v (6B stage banks $C534) -> (part A = v<<2 & $FF, part B = v>>6) | `BlendStageTileRows` 024E:584, `StageDrawDigit152D` 152E:1E9 / `3CD` 03CE:47A |
| `SprHudDest[11][5][6]` | step 0-10, byte 0-4: (store offset A, keep A, store offset B, keep B); byte = (byte & keep) \| part | same; word addresses from `StageTileVramAddress` ($6448 $6408 $6048 $6008 $6546 $6506) |
| `SprHealthOfs[0..$5C]` | level -> store offset of the LEFT byte, plane 0 row | `SetHealthBarAddress` 6B:8C43 (stage_frame.s): $6500 + ((($5E - level) & $F0) << 3) + (($5E - level) & $F); cells 194 196 198 19A 19C 19E |
| `SprGaugeOfs[0..$5E]` | value -> store offset of the RIGHT byte, plane 0 row | `SetGaugeAddress` 6B:8CC4 (stage_gauge.s): $7D00 + $40 + low nibble + (high nibble << 3) + ($1C0 from value $3F); cells 1F9 1FB-1FF |
| `SprFlashSlot[8]`, `SprFlashMasks[8]` | `BossFlashAddresses` entry -> slot; the disc's `BossFlashMasks` | `BossGaugeFlash` 6B:8D25 / `BossFlashMaskCell` 6B:8D64 |
| `SprDeathSlot[6]` | point row j -> slot of cell $182+j | `RichterDeathPointRow` ($6080 + $40j; richter_objects.s), measure_addresses.md 1.5 |
| `SprFadeRowTab`, `SprFadeSlots0-3` | the four `StageEndingFadeRows` rows: columns, slot per column (16 cell passes in all) | `StepStageEndingFade` 024E:866 (rows ($6C00,5,$40) ($6D40,1,$40) ($6D80,5,$80) ($6DC0,5,$80), identical in all stages) |
| `SprFadeWordOps[16][4][2]` (words) | row r, lane j (buffer-byte pairs k = 2/0, 3/1, 6/4, 7/5 of `StageMaskOffsets[k] + 2r`, each pair is one 16-bit word of the cell): (the word's cell offset, that of the row below) | `MaskVramRowsRandom` 024F:0B1 with `MaskStageRowCopy` 024F:113 / `MaskStageRow` 024F:12E; `StageMaskOffsets` = 00 01 20 21 40 41 60 61 (6B:9149); proved against the original's buffer algorithm by tools/snes/native/sprites.py (120 cells x row counts 1-15) |
| `SprLetterBufOff[128]` | Maria's `StageMaskBuffer` byte index -> cell byte | `MariaLetterReveal` 004D:208 (see 7.6) |
| `SprT_<routine>` | per original routine: slot of each pattern of its table | `ErodePattern*` (15), `DissolveStep*` (5), the game's own tables `DissolveStepWorkO12DC` (stage 0C, 13), `DissolveStripX093F` (05, 10), `WipeVramBlock0AA0` (06, 10), `MaskVramWords0D6C` (stage 08: records 74:DF83 use base $3F00 and $3F80 = cells FC, FE: 2 slots), `DotsRowByA088C` (stage 84: 18 table words -> slot, $FF = high byte 0) |
| `SprGlyphImg` | 3,461 glyphs x 64 bytes: planes 0/1 of the four tiles (`tile*16 + row*2 + plane`), by the System Card's glyph number | `Scene58TextDrawGlyph` 267C:0E6 / `Scene5ATextDrawGlyph` 2703:7F8 on a cleared cell, with `expand_12dot_glyph` (card $F2CC) |
| `SprLetterImg` | Richter's letters (78:B754) then Maria's (78:BB54), 8 x 128 bytes each, SNES cell | `RichterLetterStep` / `MariaLetterStep` (continue_screen.s) |
| `SprTextRowImg` | scene $58's five pattern rows (bank $72 `$B980 $B380 $B200 $B680 $B180`), then $5A's: 128 bytes each | `Scene58LoadPatternsHw` (to cells 0-4 of line 0: place $7000, +$40 each) |

## 4. Routines (SA-1, M = X = 1, `CALL name` through the build's `name__L`; X and Y kept, A not; zTemp00-02 kept unless said)

1. `SprProfileLoad` A = profile id: sets the profile, binds every slot (S-CPU cell fetch ~0.4 ms each: display off). Call after `Obj2DynReset`.
2. `SprShift` A = slot: erosion; left tile bytes >> 1, right tile bytes << 1 (the original's `ErodeVramWords05CA43C` word rule: high byte right, low byte left). Stubs `SprErodePattern<id>` (X = pattern index, as the original's callers pass it; And-type ones go to `SprAndPhase`).
3. `SprAndPhase` A = slot, zTemp00 phase (>= 4 does nothing), zTemp01 right mask, zTemp02 left mask: dissolve rows (`SprPhaseOff`). Stubs `SprDissolveStep<id>` are the original's own step (clock, `DissolveMask*`, phase add) looping `lda SprT_<name>,x` / `CALL SprAndPhase`. The three game tables (`SprT_DissolveStepWorkO12DC`, `_DissolveStripX093F`, `_WipeVramBlock0AA0`) have a slot table but no stub: the caller does `lda f:SprT_<name>,x` (X = its table index) and `CALL SprAndPhase` instead of loading `zBiosCl-Ch`.
4. `SprAnd4Mask` A = slot, X = row 0-15, zTemp00 left mask, zTemp01 right mask; `SprAnd4Col` A = slot, X = row, Y = column index 0-15 (masks from `SprMaskL16/R16`): the four plane bytes of a pixel row. Used by `SprMaskVramWords0D6C` (stub: A = record base byte 0 >> 7, zTemp0F = row<<4 | column), the death sweep (slot = `SprDeathSlot[j]`, row = zTemp0F high nibble, column = low nibble) and stage 84's 088C (slot = `SprT_DotsRowByA088C[word]`, row = zBiosDl & $F, both masks = `StageMaskBuffer,x`).
5. `SprAndWord` A = slot, X = word 0-63, zTemp00 mask: both bytes (boss flash's per-word mask; the caller loops 64 words and draws its randoms as the original does).
6. `SprHudRow` A = step 0-10, X = byte 0-4, zTemp00/01 = the glyph byte's pair (`SprHudGlyph`): the two byte patches. `SprHealthSet` / `SprHealthClear` A = level 1-$5C; `SprGaugeSet` / `SprGaugeClear` A = value 1-$5E (or `$0F`/`$F0` masks as the section 3 table).
7. `SprFadeCell` A = slot, X = row count (the original's `SpritesLeft`): `MaskVramRowsRandom` on the cell from `zRandom2`/`zRandom3` (X >= $10 clears it). Caller: `StepStageEndingFade` picks row/column and calls with `SprFadeSlots<row>[column]`.
8. `SprClearCell` A = slot; `SprStoreCell` A = slot, zTemp00-02 = 128-byte SNES image; `SprOrCell` A = slot, zTemp00-02 = 64-byte glyph image; `SprOrGlyph` A = slot, zTemp00-01 = glyph number (builds the far pointer, then `SprOrCell`); `SprCopyRow4` A = slot, X = row, zTemp00-02 = 128-byte image (Richter's letter: row `15 - step`, 8 bytes).
9. Internal: `SprEnsure16` binds a slot again if a list (`ObjLoadList`) rewrote its directory entry; `SprRmw16` is the one read-modify-write all HUD byte ops use. Every effect marks `Obj2DynDirty`.

Call-site changes (the sites that passed addresses): `ObjVram*` at tally/banner/menu glyphs are NOT covered (7.9). Erode/Dissolve call sites change by name only (`ErodePattern05CA41B` -> `SprErodePattern05CA41B`). HUD digit routines (`hud_digits.s`, `bg_map_ops.s`) call `SprHudRow` per byte instead of Read/WriteWord; the bar/gauge steps call `SprHealthSet/Clear`, `SprGaugeSet/Clear`; `StepStageEndingFade` calls `SprFadeCell`; `TallyBitRowsStep` calls `SprAnd4Col`.

## 5. Generated output

`build/snes/native/sprites/`: `sprites_tabs.inc` (all tables, stubs, profile blob), `glyph_tabs.inc` (`.incbin`s, paths relative to the repository root as obj_data_NN.s does), `glyphs.bin` (221,504 bytes), `letters.bin` (2,048), `text_rows.bin` (1,280), `slots.txt` (every profile's slot -> cell/mode), `summary.txt` (the run's summary).

## 6. What the generator proves (it stops on a failure)

Against the original's word rules, on random PC Engine cells converted to SNES form: shift (50 cells), dissolve phases (80), four-words-$10-apart rows (16), the HUD digit blend via hud.py's model of `BlendStageTileRows` on all 11 steps x 16 glyph rows (176 draws, every HUD cell compared), health and gauge offsets against the original's address formulas (92 + 94), the fade's whole buffer algorithm (120 cells, row counts 1-15), the scene text glyph's four ORed quarters and shift (8 glyphs incl. first and last). Also: all 25 stage images hold the same HUD/fade/mask/flash tables; the three mask tables are one table.

## 7. Not settled (stated plainly)

1. `SPR_VARS` (64 bytes, default `ENG_OBJ + $1B00`) is not allocated in ENGINE.md; obj_defs.inc's last used byte is `Obj2DynDirty + 96 = ENG_OBJ + $1AE0`, so the area looks free but was not confirmed.
2. The slot's pattern cell is the old directory key. `SprBind16` copies what `Obj2DynBind` does (own copy: `Obj2DynBind` is not exported). While `Obj2DynBind` stays linked, two binders share `Obj2DynP`; `ObjSelectProfile` -> `Obj2DynReset` -> `SprProfileLoad` must be the order. Wiring was not done.
3. obj_build.py drops cells `$180-$19F` (less $182-$187) from stage profiles (HUD_CELLS, "BG2 draws them"): 11 slot cells of every stage. With them absent a slot binds zeroed and the HUD art is lost; MODE3 (HUD as sprites) must include them. Unchanged here.
4. Mode 1 colour masks are `$FFFE` (all colours), not the colours the edits really add; palette sharing (obj_pal) will see a full mask for those 11 HUD slots (mode 1). Not computed.
5. Assumptions not proven: the VDC increment is 1 for the HUD's word runs (hud.py reads it from RAM); gauge values go to $5E, health to $5C (hud.py HEALTH_FULL).
6. Maria's letters: `StretchLetterPlanes` / `TurnLetterPlanes` work on `StageMaskBuffer` in the PC Engine word order; `SprLetterBufOff` is the build's mapping to cell bytes, but no routine uses it (that would be a run-time conversion). The game code must work on an SNES-order buffer, then `SprStoreCell`. Not written.
7. Scene text: the lines hold Shift-JIS pairs; `SprGlyphImg` is by the card's glyph number (what `sjis_to_font_index` makes), so the line data must be converted to glyph numbers at build (not done). Pattern lines (`Scene58TextPatterns`: cells from `$B000 + code*$80`) and the 5A overlay's own pattern codes: images not made except the five rows at $7000. `SprOrGlyph` and the TextStart clear (`SprClearCell` x 16) are not wired.
8. The continue screen's scene number is not identified (profile 50 maps to no scene); its letter cells were read from 78:B754/BB54 as menu_scenes.py does.
9. Not covered: tally board and banner ($5000/$5400/$5D80, $0C00; they would use `SprStoreCell`, `SprClearCell` and `SprRmw16`-style byte writes; no table made), Maria's item copy ($6F00 -> $6C00), the copy lists (`ObjCopyVram` is a directory copy, vlist's), the title's glyph rows, `ObjVramPatternPlace`; the unreachable census copies.
10. obj_build.py's stage slot `(stage & $0F) | (stage >> 3 & $10)` gives stage $10 slot 0, the same as stage $00: `ObjStageProfile` holds stage $10's profile for stage 0 (the later write wins). Found, not edited; this file uses its own ids.
11. Tables are from character 0's image; the player's cells $182-$187 (death sweep) are named in both characters' sets per measure_addresses.md 1.5, not re-checked per character here.
12. Not run: no ROM, no emulator, no timing. The cost of the loops (16-byte phase loops, 64-word shift, 128-byte stores) is not measured. The fade cell clear and `SprShift` touch 128 bytes at BW-RAM speed.
13. Linking not tried: `SprGlyphImg` (221 KB) needs ROM banks the build must give (`glyph_tabs.inc` is `.incbin`); the `__L` entries come from the build's exports; `ObjGChunks` and `SCpuIrq` are imported.
