# Measurement: the scene worlds' video-memory writes, copy lists, tile and palette counts

Measured 2026-12-03, read-only, from the disc (build/rondo/disc/track02.bin): `disc.Memory` loads each world's scenes as the game does (the scene ops), `video.Video` runs
the lists of the overlay's two tables as the game's interpreter does, `vlist_build.Overlay.parse_copy` reads the copy lists, `kinds.sprite_words` gives the sprite cells.
Nothing built, nothing run in the game; scenepic_build.py's output was not used. Scripts were throwaway, in /private/tmp/claude-501/scn only.

## Method and how to read the tables

- Class of a written word, by its ORIGINAL VRAM word address: below $1000 = **M** map; $1000 and up = pattern. A pattern address is a sprite cell when a sprite frame names its cell (address >> 6), else a background tile.
- **Problem found: the literal rule is ambiguous in every scene world.** The sprite sets read from the loaded banks (union of all 8 sets of the $81A3 table; 131-399 cells per world) name cells that the pictures' own maps also name as background tiles
  (e.g. front list $0A: 1,180 of its 1,364 named tiles). So each pattern word has four classes here: **B** (no frame names the cell, or a map cell of the world names the tile), **S** (a frame names the cell and no map cell of the world names the tile),
  **A** (a frame names the cell AND a map cell of the world's lists names the tile: literal rule says sprite cell, the map says background tile), plus M. The A words must be decided by the owner/obj2 (which sets a scene really uses is NOT SETTLED: the union is not the scene's own set list).
- "Words written" counts writes with repeats; ranges are distinct addresses written. Addresses >= $8000 are counted as `drop`.
- Each world is the scenes loaded in order (front end: scenes 4 and 6 only; the other worlds: scenes 4, 6 first, then the world's scenes, as scenepic_build's World does). Lists are the overlay's table at $9802 ($00-$7F) and the overlay's second table ($80 and up); every world's overlay gave lists below $80 only (the second table gave none).
- A "picture" here is one list that writes map cells. Lists that draw part of a picture, and the combinations the scene scripts start together, were NOT traced: a picture the player sees may be several lists at once. The "union" line is an upper bound, not a picture.
- Tile count = distinct non-blank 16-word contents among the tile numbers the list's map cells name (the scene loads' words overlaid by the list's own words). A SNES 4bpp BG tile is the same 32 bytes, palette lives in the map word, so distinct contents (flips not merged) is the tile count if each is one SNES tile. Tiles named but written by neither the scene loads nor the list (column `undefined`) are not counted: those counts are lower bounds.
- Palettes = distinct PC Engine palette numbers (map word >> 12) over cells whose content is non-blank (`pals drawn`; the second figure counts every cell).

## Summary of flags

- **Over 1,024 tiles:** front end list $0A: 1,363 distinct contents (1,364 tile numbers, 3,488 cells); story 0A/0B list 06: 1,229 contents (1,230 numbers). Both suspected cases confirmed. No other list is over (next: story 0E/0F list 0D 919; stories 58/5A lists 09: 845; 5C list 05: 842; ending list 12: 855; front list 05: 879), but ending lists with `undefined` tiles are lower bounds.
- **Over 8 palettes in one picture:** only the ending/opening world: lists 00, 01, 02, 03, 09, 0A, 0B, 0E, 0F, 17, 18, 19, 1B draw 11-16 palettes (see table; 0B, 0E, 0F use all 16). Front end max 7 (list 03), story scenes max 4 per list. World unions exceed 8 in the front end (12), 58/59 (15), 5A/5B (14), 0E/0F (11), 02/03 (9), but those are unions of different pictures.
- **Front end copy list 1** copies pattern-space words ($1200 and $13D0) into map row 63 columns 48-63 ($0FF0-$0FFF): source classed B, destination M; the decoded source words are given per step below.
- Copy lists of the story overlays 58/59 and 5A/5B: the table at $829F does not read as a table (first pointer $3B0F); no copy list found there. Story 02, 0A, 0C, 0E, 5C each have the same single copy list as the ending (tile copy $3450/$3490 -> $3410, hold 8, ends), identical bytes; whether any of these scenes starts it is NOT SETTLED.
- Continue screen: measured in the stage-0 overlay (disc sector $0251) with only list $6C run. Its copy lists are stage 0's (map->map, map->sprite); the continue screen starting any of them is NOT SETTLED. The `copy $0001 -> ...` forms there come from vlist_build's parser (the vlist.md caveat 1 applies: they may be VRAM lists, not copy lists), entries 2 and 5 of that table were not parsed.

## Not settled (plainly)

1. Which sprite sets each scene really uses (the A class depends on it); the frame tables in banks $68/$72/$6F after a scene's loads are the union of all sets there.
2. Front-end pictures that draw text: glyph tiles are written by the game's code into the five text regions ($1400 $45C0 $4C00 $49C0 $7000), not by these lists; their tile counts are not in these numbers (scenepic reserved 320 tiles for them in lists $0C and up, per its notes; not re-measured).
3. Pictures built from several lists at once (scene scripts), the title (list 0 is a 128x32 map written as 4,096 words; map ranges are as written), and the lists' order effects.
4. Ending lists with `undefined` tiles (up to 196 of a list's named tiles): content comes from other lists or from game code; counts of tiles and palettes there are lower bounds (palettes: the `all cells` column is the upper bound).
5. Overlay.read_copies drops lists with an address >= $8000 or with a restart but no hold; entries it dropped are listed under each world.
6. Copy steps: count is words as `RunListChannel00C5` reads it (cmd 1: src = b1<<8|(b3&$F0), dst = b2<<8|(b3&$0F)<<4; cmd 3+: lo/hi pairs); holds in frames.

## front end (scenes 4/6)

Overlay at bank $6C: disc sector $00C5; sequence table $9804, list table $9809, copy table $829F, second table $8360. Sprite sets of the loaded banks name 398 cells (union of every set in the $81A3 table, as kinds.py does).
Scene loads (the op lists' own VRAM writes): 28304 distinct words: map 0, background 2944, ambiguous 25360, sprite cell 0.

### VRAM lists

Columns: writes = words written (with repeats) per class; M map, B background tile (no frame names the cell, or a map cell of this world names the tile), S sprite cell (a frame names it, no map cell of this world names the tile), A ambiguous (a frame names the cell AND a map cell of this world names the tile: the literal rule says sprite cell, the map says background tile), drop = addresses >= $8000. Ranges are original VRAM word addresses. 'tiles' = distinct background tile numbers written (addr>>4); 'cells' = distinct sprite cells (addr>>6).

| list | entries | M | B | A | S | drop | map ranges | B+A ranges | B+A tiles | S ranges | S cells |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 00 | 1 | 4096 | 0 | 0 | 0 | 0 | $0000-$0FFF | - | 0 (-) | - | 0 |
| 01 | 1 | 0 | 592 | 0 | 0 | 0 | - | $1100-$134F | 37 ($110-$134) | - | 0 |
| 02 | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 03 | 2 | 2051 | 0 | 0 | 0 | 0 | $0000-$07FF | - | 0 (-) | - | 0 |
| 04 | 6 | 1024 | 2944 | 10544 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $1100-$2C6F, $2C80-$45BF | 843 ($110-$2C6, $2C8-$45B) | - | 0 |
| 05 | 6 | 3587 | 2944 | 4192 | 0 | 0 | $0000-$082F, $0840-$086F, $0880-$08AF, $08C0-$08EF, $0900-$092F, $0940-$096F, $0980-$09AF, $09C0-$09EF, $0A00-$0A2F, $0A40-$0A6F, $0A80-$0AAF, $0AC0-$0AEF (+20 more) | $1100-$2CDF | 446 ($110-$2CD) | - | 0 |
| 06 | 10 | 2048 | 2944 | 19408 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+52 more) | $1100-$2C6F, $2C80-$503F, $6000-$781F | 1397 ($110-$2C6, $2C8-$503, $600-$781) | - | 0 |
| 07 | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 08 | 10 | 4096 | 2944 | 21376 | 0 | 0 | $0000-$0FFF | $1100-$3FFF, $5000-$7FFF | 1520 ($110-$3FF, $500-$7FF) | - | 0 |
| 09 | 2 | 2048 | 0 | 0 | 0 | 0 | $0000-$07FF | - | 0 (-) | - | 0 |
| 0A | 12 | 3488 | 2944 | 23424 | 0 | 0 | $0000-$0B5F, $0B80-$0B9F, $0BC0-$0BDF, $0C00-$0C1F, $0C40-$0C5F, $0C80-$0C9F, $0CC0-$0CDF, $0D00-$0D1F, $0D40-$0D5F, $0D80-$0D9F, $0DC0-$0DDF, $0E00-$0E1F (+7 more) | $1100-$6FFF, $7800-$7FFF | 1648 ($110-$6FF, $780-$7FF) | - | 0 |
| 0B | 0 | 0 | 0 | 0 | 0 | 0 | - | - | 0 (-) | - | 0 |
| 0C | 1 | 0 | 0 | 2048 | 0 | 0 | - | $7000-$77FF | 128 ($700-$77F) | - | 0 |
| 0D | 6 | 0 | 2944 | 15232 | 0 | 0 | - | $1100-$57FF | 1136 ($110-$57F) | - | 0 |
| 0E | 1 | 1024 | 0 | 0 | 0 | 0 | $0020-$003F, $0060-$007F, $00A0-$00BF, $00E0-$00FF, $0120-$013F, $0160-$017F, $01A0-$01BF, $01E0-$01FF, $0220-$023F, $0260-$027F, $02A0-$02BF, $02E0-$02FF (+20 more) | - | 0 (-) | - | 0 |
| 0F | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 10 | 1 | 1024 | 0 | 0 | 0 | 0 | $0020-$003F, $0060-$007F, $00A0-$00BF, $00E0-$00FF, $0120-$013F, $0160-$017F, $01A0-$01BF, $01E0-$01FF, $0220-$023F, $0260-$027F, $02A0-$02BF, $02E0-$02FF (+20 more) | - | 0 (-) | - | 0 |
| 11 | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 12 | 1 | 1024 | 0 | 0 | 0 | 0 | $0020-$003F, $0060-$007F, $00A0-$00BF, $00E0-$00FF, $0120-$013F, $0160-$017F, $01A0-$01BF, $01E0-$01FF, $0220-$023F, $0260-$027F, $02A0-$02BF, $02E0-$02FF (+20 more) | - | 0 (-) | - | 0 |
| 13 | 1 | 1024 | 0 | 0 | 0 | 0 | $0020-$003F, $0060-$007F, $00A0-$00BF, $00E0-$00FF, $0120-$013F, $0160-$017F, $01A0-$01BF, $01E0-$01FF, $0220-$023F, $0260-$027F, $02A0-$02BF, $02E0-$02FF (+20 more) | - | 0 (-) | - | 0 |
| 14 | 1 | 6 | 0 | 0 | 0 | 0 | $0130-$0135 | - | 0 (-) | - | 0 |
| 15 | 1 | 6 | 0 | 0 | 0 | 0 | $0130-$0135 | - | 0 (-) | - | 0 |
| 16 | 2 | 10 | 0 | 0 | 0 | 0 | $012B-$012E, $0130-$0135 | - | 0 (-) | - | 0 |
| 17 | 1 | 7 | 0 | 0 | 0 | 0 | $0564-$056A | - | 0 (-) | - | 0 |
| 18 | 1 | 7 | 0 | 0 | 0 | 0 | $0575-$057B | - | 0 (-) | - | 0 |
| 19 | 7 | 1024 | 2944 | 16368 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $1100-$50EF, $5100-$5C7F | 1207 ($110-$50E, $510-$5C7) | - | 0 |
| 1A | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 1B | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 1C | 1 | 39 | 0 | 0 | 0 | 0 | $0424-$0430, $0464-$0470, $04A4-$04B0 | - | 0 (-) | - | 0 |

### Pictures (lists that write map cells): tiles and palettes at once

'named' = distinct tile numbers (word & $FFF) of the list's map cells; 'undefined' = of those, tiles that neither the scene loads nor this list write (another list or the game's own code writes them: not settled); 'blank' = tiles whose content is all zero; 'contents' = distinct non-blank 16-word tile contents (the SNES 4bpp tile count if each distinct content is one tile; flips are not merged); 'cells' = map cells written; 'pals' = distinct PC Engine palette numbers over cells that draw something (non-blank content), in brackets all cells incl. blank/undefined; 'also sprite cells' = named tiles (>= $100) whose 64-word cell a sprite frame of the loaded sets names (ambiguity, see the A column).

| list | cells | named | undefined | blank | contents | over 1,024? | pals drawn | pals (all cells) | named tiles that are also sprite cells |
|---|---|---|---|---|---|---|---|---|---|
| 00 | 4096 | 137 | 0 | 1 | 136 |  | 4  | 4 | 64 |
| 02 | 1024 | 771 | 0 | 1 | 770 |  | 4  | 5 | 673 |
| 03 | 2048 | 774 | 0 | 1 | 773 |  | 7  | 7 | 774 |
| 04 | 1024 | 439 | 0 | 1 | 438 |  | 3  | 3 | 255 |
| 05 | 3584 | 880 | 0 | 1 | 879 |  | 1  | 2 | 696 |
| 06 | 2048 | 386 | 0 | 1 | 385 |  | 1  | 2 | 386 |
| 07 | 1024 | 439 | 0 | 3 | 436 |  | 3  | 3 | 255 |
| 08 | 4096 | 20 | 0 | 1 | 19 |  | 1  | 1 | 18 |
| 09 | 2048 | 734 | 0 | 3 | 731 |  | 4  | 4 | 550 |
| 0A | 3488 | 1364 | 0 | 1 | 1363 | OVER | 4  | 5 | 1180 |
| 0E | 1024 | 41 | 0 | 2 | 39 |  | 4  | 4 | 8 |
| 0F | 1024 | 44 | 0 | 2 | 42 |  | 3  | 3 | 6 |
| 10 | 1024 | 38 | 0 | 1 | 37 |  | 3  | 3 | 8 |
| 11 | 1024 | 38 | 0 | 0 | 38 |  | 3  | 3 | 14 |
| 12 | 1024 | 48 | 0 | 1 | 47 |  | 4  | 4 | 6 |
| 13 | 1024 | 48 | 0 | 1 | 47 |  | 4  | 4 | 6 |
| 14 | 6 | 6 | 0 | 0 | 6 |  | 1  | 1 | 0 |
| 15 | 6 | 6 | 0 | 0 | 6 |  | 1  | 1 | 0 |
| 16 | 10 | 6 | 0 | 0 | 6 |  | 1  | 1 | 0 |
| 17 | 7 | 1 | 0 | 0 | 1 |  | 1  | 1 | 0 |
| 18 | 7 | 1 | 0 | 0 | 1 |  | 1  | 1 | 0 |
| 19 | 1024 | 611 | 0 | 1 | 610 |  | 4  | 4 | 471 |
| 1A | 1024 | 41 | 0 | 1 | 40 |  | 3  | 3 | 8 |
| 1B | 1024 | 36 | 0 | 1 | 35 |  | 3  | 3 | 8 |
| 1C | 39 | 6 | 0 | 0 | 6 |  | 1  | 1 | 6 |

Union over all these lists (an upper bound, not a picture): 1776 tile numbers, 4331 distinct contents, 12 drawn palettes.

### Copy lists

Steps are `C src->dst n` (n words, original VRAM word addresses), `H n` hold frames. Per step both sides are classed by their own address range (M map, B background tile, S sprite cell, with word counts where a side spans classes). Ends: END or RST (loops).

Copy table $829F: first pointer $82AF gives 8 entries; Overlay.read_copies kept 8: [0, 1, 2, 3, 4, 5, 6, 7].

- **copy list 0** (loops (RST)):
  - hold 4
  - copy $1500 -> $1440, 192 words; source A192, destination A192; tiles 150..15B -> 144..14F
  - hold 4
  - copy $15C0 -> $1440, 192 words; source A192, destination A192; tiles 15C..167 -> 144..14F
  - hold 4
  - copy $1680 -> $1440, 192 words; source A192, destination A192; tiles 168..173 -> 144..14F
  - hold 4
  - copy $1740 -> $1440, 192 words; source A192, destination A192; tiles 174..17F -> 144..14F
  - hold 4
  - copy $1800 -> $1440, 192 words; source B192, destination A192; tiles 180..18B -> 144..14F
  - hold 4
  - copy $18C0 -> $1440, 192 words; source B192, destination A192; tiles 18C..197 -> 144..14F
  - hold 4
  - copy $1980 -> $1440, 192 words; source B192, destination A192; tiles 198..1A3 -> 144..14F
  - hold 4
  - copy $1A40 -> $1440, 192 words; source B192, destination A192; tiles 1A4..1AF -> 144..14F
  - restart
- **copy list 1** (loops (RST)):
  - hold 2
  - copy $13D0 -> $0FF0, 16 words; source B16, destination M16; source words as map entries: tiles 7F8 0FF F00 0FF 0FF F00 0FF 0FF 7F8 FC0 F00 F00 F00 F00 F00 F00 palettes 0,15,3
  - hold 2
  - copy $1200 -> $0FF0, 2 words; source B2, destination M2; source words as map entries: tiles 000 000 palettes 0
  - copy $13D0 -> $0FF2, 6 words; source B6, destination M6; source words as map entries: tiles 7F8 0FF F00 0FF 0FF F00 palettes 0,15
  - hold 2
  - copy $1200 -> $0FF0, 4 words; source B4, destination M4; source words as map entries: tiles 000 000 000 000 palettes 0
  - copy $13D0 -> $0FF4, 4 words; source B4, destination M4; source words as map entries: tiles 7F8 0FF F00 0FF palettes 0,15
  - hold 2
  - copy $1200 -> $0FF0, 6 words; source B6, destination M6; source words as map entries: tiles 000 000 000 000 000 FFF palettes 0,15
  - copy $13D0 -> $0FF6, 2 words; source B2, destination M2; source words as map entries: tiles 7F8 0FF palettes 0
  - hold 2
  - copy $1200 -> $0FF0, 4 words; source B4, destination M4; source words as map entries: tiles 000 000 000 000 palettes 0
  - copy $13D0 -> $0FF4, 4 words; source B4, destination M4; source words as map entries: tiles 7F8 0FF F00 0FF palettes 0,15
  - hold 2
  - copy $1200 -> $0FF0, 2 words; source B2, destination M2; source words as map entries: tiles 000 000 palettes 0
  - copy $13D0 -> $0FF2, 6 words; source B6, destination M6; source words as map entries: tiles 7F8 0FF F00 0FF 0FF F00 palettes 0,15
  - restart
- **copy list 2** (ends (END)):
  - copy $0225 -> $0564, 7 words; source M7, destination M7
  - end
- **copy list 3** (ends (END)):
  - copy $0325 -> $0564, 7 words; source M7, destination M7
  - end
- **copy list 4** (ends (END)):
  - copy $0425 -> $0564, 7 words; source M7, destination M7
  - end
- **copy list 5** (ends (END)):
  - copy $0225 -> $0575, 7 words; source M7, destination M7
  - end
- **copy list 6** (ends (END)):
  - copy $0325 -> $0575, 7 words; source M7, destination M7
  - end
- **copy list 7** (ends (END)):
  - copy $0425 -> $0575, 7 words; source M7, destination M7
  - end

## ending/opening (scenes 7/8/9)

Overlay at bank $6C: disc sector $0111; sequence table $9804, list table $9809, copy table $829F, second table $82AE. Sprite sets of the loaded banks name 370 cells (union of every set in the $81A3 table, as kinds.py does).
Scene loads (the op lists' own VRAM writes): 28368 distinct words: map 0, background 4736, ambiguous 22320, sprite cell 1312.

### VRAM lists

Columns: writes = words written (with repeats) per class; M map, B background tile (no frame names the cell, or a map cell of this world names the tile), S sprite cell (a frame names it, no map cell of this world names the tile), A ambiguous (a frame names the cell AND a map cell of this world names the tile: the literal rule says sprite cell, the map says background tile), drop = addresses >= $8000. Ranges are original VRAM word addresses. 'tiles' = distinct background tile numbers written (addr>>4); 'cells' = distinct sprite cells (addr>>6).

| list | entries | M | B | A | S | drop | map ranges | B+A ranges | B+A tiles | S ranges | S cells |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 00 | 3 | 480 | 0 | 6864 | 128 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | $4000-$5ACF | 429 ($400-$5AC) | $5AD0-$5B4F | 3 |
| 01 | 3 | 480 | 0 | 7072 | 0 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | $6000-$7B9F | 442 ($600-$7B9) | - | 0 |
| 02 | 6 | 2341 | 3008 | 3344 | 0 | 0 | $0140-$04EF, $0940-$0CCF | $1100-$29CF | 397 ($110-$29C) | - | 0 |
| 03 | 10 | 3732 | 1941 | 12672 | 1024 | 0 | $0160-$08F4, $0940-$0FFF | $1000-$10D4, $29D0-$3D0F, $3E40-$5ACF, $5BF0-$5BFF, $5C20-$5C2F, $5EA0-$5EAF, $5F00-$673F | 914 ($100-$10D, $29D-$3D0, $3E4-$5AC, $5BF, $5C2, $5EA, $5F0-$673) | $5AD0-$5BEF, $5C00-$5C1F, $5C30-$5E9F, $5EB0-$5EFF | 17 |
| 04 | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 05 | 4 | 2048 | 3408 | 4416 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+52 more) | $1100-$2F8F | 489 ($110-$2F8) | - | 0 |
| 06 | 3 | 1024 | 3008 | 3120 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $1100-$28EF | 383 ($110-$28E) | - | 0 |
| 07 | 3 | 1024 | 1216 | 2528 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $3000-$3D9F, $3F00-$3FFF | 234 ($300-$3D9, $3F0-$3FF) | - | 0 |
| 08 | 9 | 4096 | 192 | 13120 | 1024 | 0 | $0000-$0FFF | $3400-$49FF, $4E00-$5ACF, $5BF0-$5BFF, $5C20-$5C2F, $5EA0-$5EAF, $5F00-$6FFF | 832 ($340-$49F, $4E0-$5AC, $5BF, $5C2, $5EA, $5F0-$6FF) | $5AD0-$5BEF, $5C00-$5C1F, $5C30-$5E9F, $5EB0-$5EFF | 17 |
| 09 | 4 | 904 | 0 | 5465 | 0 | 0 | $0000-$0387 | $6800-$76FF | 240 ($680-$76F) | - | 0 |
| 0A | 4 | 1405 | 450 | 2925 | 0 | 0 | $0000-$019A, $0201-$05E2 | $1100-$12C1, $1CC0-$272E | 196 ($110-$12C, $1CC-$272) | - | 0 |
| 0B | 4 | 2702 | 0 | 2168 | 976 | 0 | $0000-$0A8D | $4400-$4406, $5000-$5192, $5BF0-$5BFF, $5C20-$5C2F, $5EA0-$5EAF, $5F00-$65AD | 137 ($440, $500-$519, $5BF, $5C2, $5EA, $5F0-$65A) | $5B00-$5BEF, $5C00-$5C1F, $5C30-$5E9F, $5EB0-$5EFF | 16 |
| 0C | 3 | 3072 | 0 | 0 | 0 | 0 | $0000-$081F, $0840-$085F, $0880-$089F, $08C0-$08DF, $0900-$091F, $0940-$095F, $0980-$099F, $09C0-$09DF, $0A00-$0A1F, $0A40-$0A5F, $0A80-$0A9F, $0AC0-$0ADF (+20 more) | - | 0 (-) | - | 0 |
| 0D | 2 | 359 | 0 | 0 | 0 | 0 | $0940-$0AA6 | - | 0 (-) | - | 0 |
| 0E | 9 | 3645 | 1808 | 3857 | 0 | 0 | $0000-$06E3, $0800-$0997 | $1100-$134F, $2000-$2278, $3000-$3B93, $3DC0-$3DC3, $4000-$45BF | 356 ($110-$134, $200-$227, $300-$3B9, $3DC, $400-$45B) | - | 0 |
| 0F | 6 | 5810 | 512 | 6347 | 0 | 815 | $0000-$0B9E | $2680-$2FFF, $34C0-$44BF | 408 ($268-$2FF, $34C-$44B) | - | 0 |
| 10 | 6 | 1024 | 1216 | 12032 | 960 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $3000-$524F, $5300-$5ACF, $5BF0-$5BFF, $5C20-$5C2F, $5EA0-$5EAF, $6310-$6C7F | 828 ($300-$524, $530-$5AC, $5BF, $5C2, $5EA, $631-$6C7) | $5AD0-$5BEF, $5C00-$5C1F, $5C30-$5E9F, $5EB0-$5EBF | 16 |
| 11 | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 12 | 13 | 2048 | 4736 | 22352 | 1312 | 0 | $0000-$07FF | $1100-$5ACF, $5BF0-$5BFF, $5C20-$5C2F, $5EA0-$5EAF, $5F00-$63EF, $6400-$7E3F, $7ED0-$7EDF, $7F00-$7F0F, $7F40-$7F4F, $7F70-$7F8F, $7FA0-$7FCF, $7FE0-$7FFF | 1693 ($110-$5AC, $5BF, $5C2, $5EA, $5F0-$63E, $640-$7E3, $7ED, $7F0 (+4 more)) | $5AD0-$5BEF, $5C00-$5C1F, $5C30-$5E9F, $5EB0-$5EFF, $7E40-$7ECF, $7EE0-$7EFF, $7F10-$7F3F, $7F50-$7F6F, $7F90-$7F9F, $7FD0-$7FDF | 24 |
| 13 | 6 | 3072 | 4432 | 4416 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+21 more) | $1100-$338F | 553 ($110-$338) | - | 0 |
| 14 | 9 | 4096 | 192 | 13120 | 1024 | 0 | $0000-$0FFF | $3400-$49FF, $4E00-$5ACF, $5BF0-$5BFF, $5C20-$5C2F, $5EA0-$5EAF, $5F00-$6FFF | 832 ($340-$49F, $4E0-$5AC, $5BF, $5C2, $5EA, $5F0-$6FF) | $5AD0-$5BEF, $5C00-$5C1F, $5C30-$5E9F, $5EB0-$5EFF | 17 |
| 15 | 9 | 4096 | 192 | 13120 | 1024 | 0 | $0000-$0FFF | $3400-$49FF, $4E00-$5ACF, $5BF0-$5BFF, $5C20-$5C2F, $5EA0-$5EAF, $5F00-$6FFF | 832 ($340-$49F, $4E0-$5AC, $5BF, $5C2, $5EA, $5F0-$6FF) | $5AD0-$5BEF, $5C00-$5C1F, $5C30-$5E9F, $5EB0-$5EFF | 17 |
| 16 | 1 | 480 | 0 | 0 | 0 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | - | 0 (-) | - | 0 |
| 17 | 4 | 904 | 0 | 5465 | 0 | 0 | $0000-$0387 | $6800-$76FF | 240 ($680-$76F) | - | 0 |
| 18 | 4 | 5684 | 2200 | 0 | 0 | 0 | $0489-$0C5B, $0C89-$0FFF | $1000-$145B | 70 ($100-$145) | - | 0 |
| 19 | 4 | 5610 | 2126 | 0 | 0 | 0 | $0489-$0C36, $0C89-$0FFF | $1000-$1436 | 68 ($100-$143) | - | 0 |
| 1A | 4 | 0 | 0 | 0 | 0 | 0 | - | - | 0 (-) | - | 0 |
| 1B | 4 | 5094 | 1610 | 0 | 0 | 0 | $0489-$0B34, $0C89-$0FFF | $1000-$1334 | 52 ($100-$133) | - | 0 |

### Pictures (lists that write map cells): tiles and palettes at once

'named' = distinct tile numbers (word & $FFF) of the list's map cells; 'undefined' = of those, tiles that neither the scene loads nor this list write (another list or the game's own code writes them: not settled); 'blank' = tiles whose content is all zero; 'contents' = distinct non-blank 16-word tile contents (the SNES 4bpp tile count if each distinct content is one tile; flips are not merged); 'cells' = map cells written; 'pals' = distinct PC Engine palette numbers over cells that draw something (non-blank content), in brackets all cells incl. blank/undefined; 'also sprite cells' = named tiles (>= $100) whose 64-word cell a sprite frame of the loaded sets names (ambiguity, see the A column).

| list | cells | named | undefined | blank | contents | over 1,024? | pals drawn | pals (all cells) | named tiles that are also sprite cells |
|---|---|---|---|---|---|---|---|---|---|
| 00 | 480 | 426 | 0 | 0 | 426 |  | 13 [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13] | 13 | 426 |
| 01 | 480 | 442 | 0 | 1 | 441 |  | 13 [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12] | 13 | 442 |
| 02 | 1856 | 208 | 132 | 3 | 73 |  | 14 [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 13, 14, 15] | 16 | 43 |
| 03 | 3669 | 346 | 179 | 4 | 144 |  | 11 [0, 1, 3, 4, 6, 7, 8, 12, 13, 14, 15] | 15 | 56 |
| 04 | 1024 | 312 | 0 | 1 | 311 |  | 1  | 1 | 124 |
| 05 | 2048 | 489 | 0 | 1 | 488 |  | 1  | 1 | 276 |
| 06 | 1024 | 383 | 0 | 1 | 382 |  | 1  | 1 | 195 |
| 07 | 1024 | 218 | 0 | 1 | 217 |  | 1  | 1 | 142 |
| 08 | 4096 | 344 | 0 | 1 | 343 |  | 4  | 4 | 339 |
| 09 | 904 | 250 | 171 | 0 | 79 |  | 12 [0, 1, 3, 4, 6, 7, 8, 9, 12, 13, 14, 15] | 14 | 41 |
| 0A | 1405 | 235 | 160 | 2 | 73 |  | 12 [0, 1, 3, 4, 7, 8, 9, 11, 12, 13, 14, 15] | 14 | 37 |
| 0B | 2702 | 481 | 174 | 4 | 301 |  | 16 [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15] | 16 | 206 |
| 0C | 3072 | 504 | 0 | 2 | 502 |  | 5  | 6 | 396 |
| 0D | 359 | 90 | 49 | 1 | 40 |  | 5  | 11 | 25 |
| 0E | 2172 | 293 | 123 | 4 | 162 |  | 16 [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15] | 16 | 90 |
| 0F | 2975 | 460 | 196 | 2 | 260 |  | 16 [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15] | 16 | 170 |
| 10 | 1024 | 435 | 0 | 1 | 434 |  | 3  | 4 | 435 |
| 11 | 1024 | 549 | 3 | 8 | 538 |  | 2  | 2 | 473 |
| 12 | 2048 | 856 | 0 | 1 | 855 |  | 1  | 1 | 560 |
| 13 | 3072 | 632 | 0 | 12 | 620 |  | 3  | 3 | 355 |
| 14 | 4096 | 344 | 0 | 1 | 343 |  | 4  | 4 | 339 |
| 15 | 4096 | 344 | 0 | 1 | 343 |  | 4  | 4 | 339 |
| 16 | 480 | 290 | 3 | 8 | 279 |  | 4  | 4 | 241 |
| 17 | 904 | 250 | 171 | 0 | 79 |  | 12 [0, 1, 3, 4, 6, 7, 8, 9, 12, 13, 14, 15] | 14 | 41 |
| 18 | 2890 | 277 | 138 | 2 | 127 |  | 13 [0, 1, 2, 3, 4, 6, 7, 8, 10, 12, 13, 14, 15] | 16 | 73 |
| 19 | 2853 | 235 | 118 | 1 | 106 |  | 13 [0, 1, 2, 3, 4, 6, 7, 8, 10, 12, 13, 14, 15] | 16 | 57 |
| 1B | 2595 | 237 | 123 | 3 | 103 |  | 12 [0, 1, 2, 3, 4, 6, 7, 8, 12, 13, 14, 15] | 16 | 62 |

Union over all these lists (an upper bound, not a picture): 2228 tile numbers, 5587 distinct contents, 16 drawn palettes.

### Copy lists

Steps are `C src->dst n` (n words, original VRAM word addresses), `H n` hold frames. Per step both sides are classed by their own address range (M map, B background tile, S sprite cell, with word counts where a side spans classes). Ends: END or RST (loops).

Copy table $829F: first pointer $82A1 gives 1 entries; Overlay.read_copies kept 1: [0].

- **copy list 0** (ends (END)):
  - copy $3450 -> $3410, 64 words; source B64, destination B64; tiles 345..348 -> 341..344
  - hold 8
  - copy $3490 -> $3410, 64 words; source B48+A16, destination B64; tiles 349..34C -> 341..344
  - end

## story 02/03

Overlay at bank $6C: disc sector $224F; sequence table $9804, list table $9809, copy table $829F, second table $82AE. Sprite sets of the loaded banks name 131 cells (union of every set in the $81A3 table, as kinds.py does).
Scene loads (the op lists' own VRAM writes): 28416 distinct words: map 0, background 20032, ambiguous 192, sprite cell 8192.

### VRAM lists

Columns: writes = words written (with repeats) per class; M map, B background tile (no frame names the cell, or a map cell of this world names the tile), S sprite cell (a frame names it, no map cell of this world names the tile), A ambiguous (a frame names the cell AND a map cell of this world names the tile: the literal rule says sprite cell, the map says background tile), drop = addresses >= $8000. Ranges are original VRAM word addresses. 'tiles' = distinct background tile numbers written (addr>>4); 'cells' = distinct sprite cells (addr>>6).

| list | entries | M | B | A | S | drop | map ranges | B+A ranges | B+A tiles | S ranges | S cells |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 00 | 2 | 2048 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+52 more) | - | 0 (-) | - | 0 |
| 01 | 1 | 1024 | 0 | 0 | 0 | 0 | $0800-$081F, $0840-$085F, $0880-$089F, $08C0-$08DF, $0900-$091F, $0940-$095F, $0980-$099F, $09C0-$09DF, $0A00-$0A1F, $0A40-$0A5F, $0A80-$0A9F, $0AC0-$0ADF (+20 more) | - | 0 (-) | - | 0 |
| 02 | 1 | 672 | 0 | 0 | 0 | 0 | $0082-$009D, $00C2-$00DD, $0102-$011D, $0142-$015D, $0182-$019D, $01C2-$01DD, $0202-$021D, $0242-$025D, $0282-$029D, $02C2-$02DD, $0302-$031D, $0342-$035D (+12 more) | - | 0 (-) | - | 0 |
| 03 | 1 | 674 | 0 | 0 | 0 | 0 | $0082-$009D, $00C2-$00DD, $0102-$011D, $0142-$015D, $0182-$019D, $01C2-$01DD, $0202-$021D, $0242-$025D, $0282-$029D, $02C2-$02DD, $0302-$031E, $0342-$035E (+12 more) | - | 0 (-) | - | 0 |
| 04 | 9 | 672 | 20032 | 192 | 8192 | 0 | $0002-$001D, $0042-$005D, $0082-$009D, $00C2-$00DD, $0102-$011D, $0142-$015D, $0182-$019D, $01C2-$01DD, $0202-$021D, $0242-$025D, $0282-$029D, $02C2-$02DD (+12 more) | $1100-$5FFF | 1264 ($110-$5FF) | $6000-$7FFF | 128 |
| 05 | 1 | 471 | 0 | 0 | 0 | 0 | $0087-$0098, $00C7-$00D8, $0107-$0118, $0147-$0158, $0187-$0198, $01C7-$01D8, $0207-$0218, $0247-$0258, $0287-$0298, $02C7-$02D8, $0307-$0318, $0347-$0358 (+14 more) | - | 0 (-) | - | 0 |
| 06 | 5 | 0 | 12032 | 0 | 4864 | 0 | - | $1100-$3FFF | 752 ($110-$3FF) | $6000-$62FF, $7000-$7FFF | 76 |
| 07 | 6 | 672 | 12032 | 0 | 4864 | 0 | $0082-$009D, $00C2-$00DD, $0102-$011D, $0142-$015D, $0182-$019D, $01C2-$01DD, $0202-$021D, $0242-$025D, $0282-$029D, $02C2-$02DD, $0302-$031D, $0342-$035D (+12 more) | $1100-$3FFF | 752 ($110-$3FF) | $6000-$62FF, $7000-$7FFF | 76 |
| 08 | 3 | 513 | 4096 | 0 | 0 | 0 | $0087-$0098, $00C7-$00D8, $0107-$0118, $0147-$0158, $0187-$0198, $01C7-$01D8, $0207-$0218, $0247-$0258, $0287-$0298, $02C7-$02D8, $0307-$0318, $0347-$0358 (+14 more) | $2000-$2FFF | 256 ($200-$2FF) | - | 0 |
| 09 | 2 | 672 | 4096 | 0 | 0 | 0 | $0082-$009D, $00C2-$00DD, $0102-$011D, $0142-$015D, $0182-$019D, $01C2-$01DD, $0202-$021D, $0242-$025D, $0282-$029D, $02C2-$02DD, $0302-$031D, $0342-$035D (+12 more) | $2000-$2FFF | 256 ($200-$2FF) | - | 0 |
| 0A | 1 | 397 | 0 | 0 | 0 | 0 | $0087-$0096, $00C7-$00D6, $0107-$0116, $0147-$0156, $0187-$0197, $01C7-$01D7, $0207-$0217, $0247-$0257, $0287-$0297, $02C7-$02D7, $0307-$0317, $0347-$0357 (+12 more) | - | 0 (-) | - | 0 |
| 0B | 1 | 6 | 0 | 0 | 0 | 0 | $038F-$0390, $03CF-$03D0, $040F-$0410 | - | 0 (-) | - | 0 |
| 0C | 1 | 6 | 0 | 0 | 0 | 0 | $038F-$0390, $03CF-$03D0, $040F-$0410 | - | 0 (-) | - | 0 |
| 0D | 1 | 35 | 0 | 0 | 0 | 0 | $02CC-$02D2, $030C-$0312, $034C-$0352, $038C-$0392, $03CC-$03D2 | - | 0 (-) | - | 0 |
| 0E | 1 | 42 | 0 | 0 | 0 | 0 | $028C-$0292, $02CC-$02D2, $030C-$0312, $034C-$0352, $038C-$0392, $03CC-$03D2 | - | 0 (-) | - | 0 |
| 0F | 11 | 874 | 20032 | 192 | 8192 | 0 | $0087-$0098, $00C7-$00D8, $0107-$0118, $0147-$0158, $0187-$0198, $01C7-$01D8, $0207-$0218, $0247-$0258, $0287-$0298, $02C7-$02D8, $0307-$0318, $0347-$0358 (+14 more) | $1100-$5FFF | 1264 ($110-$5FF) | $6000-$7FFF | 128 |

### Pictures (lists that write map cells): tiles and palettes at once

'named' = distinct tile numbers (word & $FFF) of the list's map cells; 'undefined' = of those, tiles that neither the scene loads nor this list write (another list or the game's own code writes them: not settled); 'blank' = tiles whose content is all zero; 'contents' = distinct non-blank 16-word tile contents (the SNES 4bpp tile count if each distinct content is one tile; flips are not merged); 'cells' = map cells written; 'pals' = distinct PC Engine palette numbers over cells that draw something (non-blank content), in brackets all cells incl. blank/undefined; 'also sprite cells' = named tiles (>= $100) whose 64-word cell a sprite frame of the loaded sets names (ambiguity, see the A column).

| list | cells | named | undefined | blank | contents | over 1,024? | pals drawn | pals (all cells) | named tiles that are also sprite cells |
|---|---|---|---|---|---|---|---|---|---|
| 00 | 2048 | 392 | 1 | 0 | 387 |  | 1  | 1 | 0 |
| 01 | 1024 | 388 | 1 | 0 | 387 |  | 1  | 1 | 0 |
| 02 | 672 | 386 | 0 | 0 | 386 |  | 3  | 3 | 0 |
| 03 | 674 | 492 | 0 | 0 | 492 |  | 4  | 4 | 12 |
| 04 | 672 | 645 | 0 | 0 | 645 |  | 1  | 1 | 0 |
| 05 | 471 | 335 | 0 | 1 | 334 |  | 2  | 2 | 0 |
| 07 | 672 | 345 | 0 | 1 | 344 |  | 1  | 2 | 0 |
| 08 | 471 | 335 | 0 | 1 | 334 |  | 2  | 2 | 0 |
| 09 | 672 | 346 | 0 | 0 | 345 |  | 2  | 2 | 0 |
| 0A | 397 | 298 | 0 | 1 | 296 |  | 2  | 2 | 0 |
| 0B | 6 | 6 | 0 | 1 | 5 |  | 1  | 1 | 0 |
| 0C | 6 | 5 | 0 | 1 | 4 |  | 1  | 1 | 0 |
| 0D | 35 | 32 | 0 | 1 | 31 |  | 1  | 1 | 0 |
| 0E | 42 | 40 | 0 | 1 | 39 |  | 1  | 1 | 0 |
| 0F | 471 | 333 | 0 | 1 | 332 |  | 1  | 2 | 0 |

Union over all these lists (an upper bound, not a picture): 1265 tile numbers, 2694 distinct contents, 9 drawn palettes.

### Copy lists

Steps are `C src->dst n` (n words, original VRAM word addresses), `H n` hold frames. Per step both sides are classed by their own address range (M map, B background tile, S sprite cell, with word counts where a side spans classes). Ends: END or RST (loops).

Copy table $829F: first pointer $82A1 gives 1 entries; Overlay.read_copies kept 1: [0].

- **copy list 0** (ends (END)):
  - copy $3450 -> $3410, 64 words; source B64, destination B64; tiles 345..348 -> 341..344
  - hold 8
  - copy $3490 -> $3410, 64 words; source B64, destination B64; tiles 349..34C -> 341..344
  - end

## story 0A/0B

Overlay at bank $6C: disc sector $23FA; sequence table $9804, list table $9809, copy table $829F, second table $82AE. Sprite sets of the loaded banks name 198 cells (union of every set in the $81A3 table, as kinds.py does).
Scene loads (the op lists' own VRAM writes): 28336 distinct words: map 0, background 15664, ambiguous 5376, sprite cell 7296.

### VRAM lists

Columns: writes = words written (with repeats) per class; M map, B background tile (no frame names the cell, or a map cell of this world names the tile), S sprite cell (a frame names it, no map cell of this world names the tile), A ambiguous (a frame names the cell AND a map cell of this world names the tile: the literal rule says sprite cell, the map says background tile), drop = addresses >= $8000. Ranges are original VRAM word addresses. 'tiles' = distinct background tile numbers written (addr>>4); 'cells' = distinct sprite cells (addr>>6).

| list | entries | M | B | A | S | drop | map ranges | B+A ranges | B+A tiles | S ranges | S cells |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 00 | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 01 | 2 | 1024 | 0 | 0 | 4096 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | $7000-$7FFF | 64 |
| 02 | 8 | 3099 | 10160 | 5376 | 0 | 0 | $0020-$003F, $0060-$007F, $00A0-$00BF, $00E0-$00FF, $0120-$013F, $0160-$0180, $01A0-$01C0, $01E0-$0200, $0220-$0240, $0260-$0280, $02A0-$02C0, $02E0-$0300 (+20 more) | $1100-$42AF, $5000-$5AFF | 971 ($110-$42A, $500-$5AF) | - | 0 |
| 03 | 8 | 3099 | 10160 | 5120 | 0 | 0 | $0020-$003F, $0060-$007F, $00A0-$00BF, $00E0-$00FF, $0120-$013F, $0160-$0180, $01A0-$01C0, $01E0-$0200, $0220-$0240, $0260-$0280, $02A0-$02C0, $02E0-$0300 (+20 more) | $1100-$42AF, $5000-$59FF | 955 ($110-$42A, $500-$59F) | - | 0 |
| 04 | 2 | 2050 | 0 | 0 | 0 | 0 | $0020-$003F, $0060-$007F, $00A0-$00BF, $00E0-$00FF, $0120-$013F, $0160-$017F, $01A0-$01BF, $01E0-$01FF, $0220-$023F, $0260-$027F, $02A0-$02C0, $02E0-$02FF (+51 more) | - | 0 (-) | - | 0 |
| 05 | 2 | 2050 | 0 | 0 | 0 | 0 | $0020-$003F, $0060-$007F, $00A0-$00BF, $00E0-$00FF, $0120-$013F, $0160-$017F, $01A0-$01BF, $01E0-$01FF, $0220-$023F, $0260-$027F, $02A0-$02BF, $02E0-$02FF (+51 more) | - | 0 (-) | - | 0 |
| 06 | 3 | 3073 | 0 | 0 | 0 | 0 | $0000-$07FF, $0820-$083F, $0860-$087F, $08A0-$08BF, $08E0-$08FF, $0920-$093F, $0960-$097F, $09A0-$09BF, $09E0-$09FF, $0A20-$0A3F, $0A60-$0A7F, $0AA0-$0ABF (+21 more) | - | 0 (-) | - | 0 |
| 07 | 1 | 1024 | 0 | 0 | 0 | 0 | $0800-$081F, $0840-$085F, $0880-$089F, $08C0-$08DF, $0900-$091F, $0940-$095F, $0980-$099F, $09C0-$09DF, $0A00-$0A1F, $0A40-$0A5F, $0A80-$0A9F, $0AC0-$0ADF (+20 more) | - | 0 (-) | - | 0 |
| 08 | 8 | 3074 | 11520 | 3104 | 0 | 0 | $0000-$081F, $0840-$085F, $0880-$089F, $08C0-$08DF, $0900-$091F, $0940-$095F, $0980-$099F, $09C0-$09DF, $0A00-$0A1F, $0A40-$0A5F, $0A80-$0A9F, $0AC0-$0ADF (+20 more) | $1100-$2DFF, $3000-$39FF, $4000-$521F | 914 ($110-$2DF, $300-$39F, $400-$521) | - | 0 |
| 09 | 9 | 3074 | 12032 | 2048 | 0 | 0 | $0000-$081F, $0840-$085F, $0880-$089F, $08C0-$08DF, $0900-$091F, $0940-$095F, $0980-$099F, $09C0-$09DF, $0A00-$0A1F, $0A40-$0A5F, $0A80-$0A9F, $0AC0-$0ADF (+20 more) | $1100-$30DF, $3100-$35FF, $4000-$521F | 880 ($110-$30D, $310-$35F, $400-$521) | - | 0 |

### Pictures (lists that write map cells): tiles and palettes at once

'named' = distinct tile numbers (word & $FFF) of the list's map cells; 'undefined' = of those, tiles that neither the scene loads nor this list write (another list or the game's own code writes them: not settled); 'blank' = tiles whose content is all zero; 'contents' = distinct non-blank 16-word tile contents (the SNES 4bpp tile count if each distinct content is one tile; flips are not merged); 'cells' = map cells written; 'pals' = distinct PC Engine palette numbers over cells that draw something (non-blank content), in brackets all cells incl. blank/undefined; 'also sprite cells' = named tiles (>= $100) whose 64-word cell a sprite frame of the loaded sets names (ambiguity, see the A column).

| list | cells | named | undefined | blank | contents | over 1,024? | pals drawn | pals (all cells) | named tiles that are also sprite cells |
|---|---|---|---|---|---|---|---|---|---|
| 00 | 1024 | 57 | 0 | 1 | 56 |  | 1  | 1 | 0 |
| 01 | 1024 | 57 | 0 | 1 | 56 |  | 1  | 1 | 0 |
| 02 | 3085 | 794 | 0 | 1 | 793 |  | 1  | 1 | 160 |
| 03 | 3085 | 794 | 0 | 1 | 793 |  | 1  | 1 | 160 |
| 04 | 2050 | 622 | 0 | 1 | 621 |  | 2  | 2 | 33 |
| 05 | 2050 | 685 | 0 | 1 | 684 |  | 2  | 2 | 46 |
| 06 | 3073 | 1230 | 0 | 1 | 1229 | OVER | 1  | 1 | 336 |
| 07 | 1024 | 289 | 0 | 0 | 289 |  | 1  | 1 | 33 |
| 08 | 3072 | 753 | 0 | 3 | 745 |  | 3  | 3 | 33 |
| 09 | 3072 | 798 | 0 | 2 | 793 |  | 3  | 3 | 46 |

Union over all these lists (an upper bound, not a picture): 1298 tile numbers, 3307 distinct contents, 8 drawn palettes.

### Copy lists

Steps are `C src->dst n` (n words, original VRAM word addresses), `H n` hold frames. Per step both sides are classed by their own address range (M map, B background tile, S sprite cell, with word counts where a side spans classes). Ends: END or RST (loops).

Copy table $829F: first pointer $82A1 gives 1 entries; Overlay.read_copies kept 1: [0].

- **copy list 0** (ends (END)):
  - copy $3450 -> $3410, 64 words; source A64, destination A64; tiles 345..348 -> 341..344
  - hold 8
  - copy $3490 -> $3410, 64 words; source A64, destination A64; tiles 349..34C -> 341..344
  - end

## story 0C/0D

Overlay at bank $6C: disc sector $20C0; sequence table $9804, list table $9809, copy table $829F, second table $82AE. Sprite sets of the loaded banks name 372 cells (union of every set in the $81A3 table, as kinds.py does).
Scene loads (the op lists' own VRAM writes): 25344 distinct words: map 0, background 3200, ambiguous 18112, sprite cell 4032.

### VRAM lists

Columns: writes = words written (with repeats) per class; M map, B background tile (no frame names the cell, or a map cell of this world names the tile), S sprite cell (a frame names it, no map cell of this world names the tile), A ambiguous (a frame names the cell AND a map cell of this world names the tile: the literal rule says sprite cell, the map says background tile), drop = addresses >= $8000. Ranges are original VRAM word addresses. 'tiles' = distinct background tile numbers written (addr>>4); 'cells' = distinct sprite cells (addr>>6).

| list | entries | M | B | A | S | drop | map ranges | B+A ranges | B+A tiles | S ranges | S cells |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 00 | 7 | 1024 | 3168 | 7552 | 5568 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $1100-$1D5F, $1D80-$3A7F, $5040-$50BF | 670 ($110-$1D5, $1D8-$3A7, $504-$50B) | $3A80-$503F | 87 |
| 01 | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 02 | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 03 | 8 | 1024 | 0 | 6896 | 5568 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $2800-$34EF, $3500-$3A7F, $6CC0-$753F | 431 ($280-$34E, $350-$3A7, $6CC-$753) | $3A80-$503F | 87 |
| 04 | 7 | 1024 | 0 | 9968 | 5568 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $2800-$34EF, $3500-$3A7F, $5040-$64BF | 623 ($280-$34E, $350-$3A7, $504-$64B) | $3A80-$503F | 87 |
| 05 | 3 | 1024 | 0 | 7264 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $5040-$6C9F | 454 ($504-$6C9) | - | 0 |
| 06 | 3 | 1024 | 0 | 3648 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $2800-$363F | 228 ($280-$363) | - | 0 |
| 07 | 8 | 3072 | 3200 | 7424 | 3840 | 0 | $0000-$07FF, $0820-$083F, $0860-$087F, $08A0-$08BF, $08E0-$08FF, $0920-$093F, $0960-$097F, $09A0-$09BF, $09E0-$09FF, $0A20-$0A3F, $0A60-$0A7F, $0AA0-$0ABF (+21 more) | $1100-$3A7F | 664 ($110-$3A7) | $3AC0-$49BF | 60 |
| 08 | 2 | 2048 | 0 | 0 | 0 | 0 | $0000-$07FF | - | 0 (-) | - | 0 |
| 09 | 7 | 1024 | 1104 | 13632 | 4160 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $2800-$32FF, $5040-$7ECF | 921 ($280-$32F, $504-$7EC) | $4000-$503F | 65 |
| 0A | 5 | 1024 | 3200 | 4992 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $1100-$22BF, $2800-$363F | 512 ($110-$22B, $280-$363) | - | 0 |

### Pictures (lists that write map cells): tiles and palettes at once

'named' = distinct tile numbers (word & $FFF) of the list's map cells; 'undefined' = of those, tiles that neither the scene loads nor this list write (another list or the game's own code writes them: not settled); 'blank' = tiles whose content is all zero; 'contents' = distinct non-blank 16-word tile contents (the SNES 4bpp tile count if each distinct content is one tile; flips are not merged); 'cells' = map cells written; 'pals' = distinct PC Engine palette numbers over cells that draw something (non-blank content), in brackets all cells incl. blank/undefined; 'also sprite cells' = named tiles (>= $100) whose 64-word cell a sprite frame of the loaded sets names (ambiguity, see the A column).

| list | cells | named | undefined | blank | contents | over 1,024? | pals drawn | pals (all cells) | named tiles that are also sprite cells |
|---|---|---|---|---|---|---|---|---|---|
| 00 | 1024 | 312 | 0 | 1 | 311 |  | 1  | 1 | 312 |
| 01 | 1024 | 312 | 0 | 1 | 311 |  | 1  | 1 | 312 |
| 02 | 1024 | 198 | 0 | 1 | 197 |  | 1  | 1 | 0 |
| 03 | 1024 | 207 | 0 | 1 | 206 |  | 1  | 1 | 207 |
| 04 | 1024 | 207 | 0 | 1 | 206 |  | 1  | 1 | 207 |
| 05 | 1024 | 454 | 0 | 1 | 453 |  | 1  | 1 | 454 |
| 06 | 1024 | 198 | 0 | 1 | 197 |  | 1  | 1 | 0 |
| 07 | 3072 | 664 | 0 | 1 | 663 |  | 1  | 1 | 464 |
| 08 | 2048 | 412 | 0 | 1 | 411 |  | 1  | 1 | 212 |
| 09 | 1024 | 417 | 0 | 1 | 416 |  | 1  | 1 | 348 |
| 0A | 1024 | 240 | 0 | 1 | 239 |  | 1  | 1 | 40 |

Union over all these lists (an upper bound, not a picture): 1409 tile numbers, 2647 distinct contents, 7 drawn palettes.

### Copy lists

Steps are `C src->dst n` (n words, original VRAM word addresses), `H n` hold frames. Per step both sides are classed by their own address range (M map, B background tile, S sprite cell, with word counts where a side spans classes). Ends: END or RST (loops).

Copy table $829F: first pointer $82A1 gives 1 entries; Overlay.read_copies kept 1: [0].

- **copy list 0** (ends (END)):
  - copy $3450 -> $3410, 64 words; source A64, destination A64; tiles 345..348 -> 341..344
  - hold 8
  - copy $3490 -> $3410, 64 words; source A64, destination A64; tiles 349..34C -> 341..344
  - end

## story 0E/0F

Overlay at bank $6C: disc sector $1E65; sequence table $9804, list table $9809, copy table $829F, second table $82AE. Sprite sets of the loaded banks name 287 cells (union of every set in the $81A3 table, as kinds.py does).
Scene loads (the op lists' own VRAM writes): 26368 distinct words: map 0, background 8000, ambiguous 14272, sprite cell 4096.

### VRAM lists

Columns: writes = words written (with repeats) per class; M map, B background tile (no frame names the cell, or a map cell of this world names the tile), S sprite cell (a frame names it, no map cell of this world names the tile), A ambiguous (a frame names the cell AND a map cell of this world names the tile: the literal rule says sprite cell, the map says background tile), drop = addresses >= $8000. Ranges are original VRAM word addresses. 'tiles' = distinct background tile numbers written (addr>>4); 'cells' = distinct sprite cells (addr>>6).

| list | entries | M | B | A | S | drop | map ranges | B+A ranges | B+A tiles | S ranges | S cells |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 00 | 1 | 480 | 0 | 0 | 0 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | - | 0 (-) | - | 0 |
| 01 | 5 | 704 | 5952 | 5824 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+10 more) | $1100-$1FFF, $3000-$46FF, $4800-$4FFF | 736 ($110-$1FF, $300-$46F, $480-$4FF) | - | 0 |
| 02 | 0 | 0 | 0 | 0 | 0 | 0 | - | - | 0 (-) | - | 0 |
| 03 | 5 | 480 | 7104 | 2048 | 4096 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | $1100-$2CBF, $6000-$67FF | 572 ($110-$2CB, $600-$67F) | $7000-$7FFF | 64 |
| 04 | 4 | 0 | 7936 | 4096 | 4096 | 0 | - | $1100-$2FFF, $6000-$6FFF | 752 ($110-$2FF, $600-$6FF) | $7000-$7FFF | 64 |
| 05 | 5 | 480 | 7104 | 2048 | 4096 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | $1100-$2CBF, $6000-$67FF | 572 ($110-$2CB, $600-$67F) | $7000-$7FFF | 64 |
| 06 | 1 | 504 | 0 | 0 | 0 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+9 more) | - | 0 (-) | - | 0 |
| 07 | 1 | 480 | 0 | 0 | 0 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | - | 0 (-) | - | 0 |
| 08 | 1 | 1024 | 0 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | - | 0 (-) | - | 0 |
| 09 | 4 | 2565 | 0 | 0 | 0 | 0 | $0000-$09FF | - | 0 (-) | - | 0 |
| 0A | 9 | 560 | 10048 | 11712 | 1920 | 0 | $0142-$015D, $0182-$019D, $01C2-$01DD, $0202-$021D, $0242-$025D, $0282-$029D, $02C2-$02DD, $0302-$031D, $0342-$035D, $0382-$039D, $03C2-$03DD, $0402-$041D (+8 more) | $1100-$56FF, $6100-$6FFF | 1360 ($110-$56F, $610-$6FF) | $7000-$777F | 30 |
| 0B | 1 | 480 | 0 | 0 | 0 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | - | 0 (-) | - | 0 |
| 0C | 1 | 480 | 0 | 0 | 0 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | - | 0 (-) | - | 0 |
| 0D | 10 | 4096 | 10048 | 13472 | 0 | 0 | $0000-$0FFF | $1100-$6CDF | 1470 ($110-$6CD) | - | 0 |
| 0E | 9 | 560 | 10048 | 11712 | 1920 | 0 | $0142-$015D, $0182-$019D, $01C2-$01DD, $0202-$021D, $0242-$025D, $0282-$029D, $02C2-$02DD, $0302-$031D, $0342-$035D, $0382-$039D, $03C2-$03DD, $0402-$041D (+8 more) | $1100-$56FF, $6100-$6FFF | 1360 ($110-$56F, $610-$6FF) | $7000-$777F | 30 |
| 0F | 1 | 480 | 0 | 0 | 0 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | - | 0 (-) | - | 0 |
| 10 | 1 | 480 | 0 | 0 | 0 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | - | 0 (-) | - | 0 |
| 11 | 1 | 80 | 0 | 0 | 0 | 0 | $0349-$0358, $0389-$0398, $03C9-$03D8, $0409-$0418, $0449-$0458 | - | 0 (-) | - | 0 |
| 12 | 2 | 2048 | 0 | 0 | 0 | 0 | $0000-$07FF | - | 0 (-) | - | 0 |
| 13 | 2 | 2048 | 0 | 0 | 0 | 0 | $0000-$07FF | - | 0 (-) | - | 0 |

### Pictures (lists that write map cells): tiles and palettes at once

'named' = distinct tile numbers (word & $FFF) of the list's map cells; 'undefined' = of those, tiles that neither the scene loads nor this list write (another list or the game's own code writes them: not settled); 'blank' = tiles whose content is all zero; 'contents' = distinct non-blank 16-word tile contents (the SNES 4bpp tile count if each distinct content is one tile; flips are not merged); 'cells' = map cells written; 'pals' = distinct PC Engine palette numbers over cells that draw something (non-blank content), in brackets all cells incl. blank/undefined; 'also sprite cells' = named tiles (>= $100) whose 64-word cell a sprite frame of the loaded sets names (ambiguity, see the A column).

| list | cells | named | undefined | blank | contents | over 1,024? | pals drawn | pals (all cells) | named tiles that are also sprite cells |
|---|---|---|---|---|---|---|---|---|---|
| 00 | 480 | 183 | 0 | 0 | 183 |  | 1  | 1 | 0 |
| 01 | 704 | 1 | 0 | 0 | 1 |  | 1  | 1 | 1 |
| 03 | 480 | 130 | 0 | 0 | 130 |  | 2  | 2 | 0 |
| 05 | 480 | 130 | 0 | 0 | 130 |  | 2  | 2 | 0 |
| 06 | 504 | 267 | 0 | 0 | 267 |  | 2  | 2 | 0 |
| 07 | 480 | 177 | 0 | 0 | 177 |  | 2  | 2 | 0 |
| 08 | 1024 | 2 | 0 | 0 | 2 |  | 1  | 1 | 0 |
| 09 | 2560 | 857 | 128 | 1 | 707 |  | 1  | 1 | 239 |
| 0A | 560 | 443 | 0 | 1 | 442 |  | 3  | 4 | 0 |
| 0B | 480 | 247 | 61 | 0 | 176 |  | 1  | 2 | 128 |
| 0C | 480 | 229 | 68 | 1 | 141 |  | 2  | 3 | 156 |
| 0D | 4096 | 920 | 0 | 1 | 919 | near | 1  | 1 | 296 |
| 0E | 560 | 443 | 0 | 1 | 442 |  | 3  | 4 | 0 |
| 0F | 480 | 263 | 58 | 1 | 171 |  | 2  | 3 | 199 |
| 10 | 480 | 306 | 1 | 14 | 252 |  | 1  | 2 | 305 |
| 11 | 80 | 64 | 0 | 0 | 64 |  | 1  | 1 | 0 |
| 12 | 2048 | 640 | 0 | 16 | 567 |  | 1  | 1 | 551 |
| 13 | 2048 | 628 | 4 | 0 | 613 |  | 1  | 1 | 128 |

Union over all these lists (an upper bound, not a picture): 1520 tile numbers, 2737 distinct contents, 11 drawn palettes.

### Copy lists

Steps are `C src->dst n` (n words, original VRAM word addresses), `H n` hold frames. Per step both sides are classed by their own address range (M map, B background tile, S sprite cell, with word counts where a side spans classes). Ends: END or RST (loops).

Copy table $829F: first pointer $82A1 gives 1 entries; Overlay.read_copies kept 1: [0].

- **copy list 0** (ends (END)):
  - copy $3450 -> $3410, 64 words; source A64, destination A64; tiles 345..348 -> 341..344
  - hold 8
  - copy $3490 -> $3410, 64 words; source A64, destination A64; tiles 349..34C -> 341..344
  - end

## story 58/59

Overlay at bank $6C: disc sector $267F; sequence table $9804, list table $9809, copy table $829F, second table $829F. Sprite sets of the loaded banks name 352 cells (union of every set in the $81A3 table, as kinds.py does).
Scene loads (the op lists' own VRAM writes): 28416 distinct words: map 0, background 7936, ambiguous 5600, sprite cell 14880.

### VRAM lists

Columns: writes = words written (with repeats) per class; M map, B background tile (no frame names the cell, or a map cell of this world names the tile), S sprite cell (a frame names it, no map cell of this world names the tile), A ambiguous (a frame names the cell AND a map cell of this world names the tile: the literal rule says sprite cell, the map says background tile), drop = addresses >= $8000. Ranges are original VRAM word addresses. 'tiles' = distinct background tile numbers written (addr>>4); 'cells' = distinct sprite cells (addr>>6).

| list | entries | M | B | A | S | drop | map ranges | B+A ranges | B+A tiles | S ranges | S cells |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 00 | 1 | 896 | 0 | 0 | 0 | 0 | $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F (+16 more) | - | 0 (-) | - | 0 |
| 01 | 6 | 896 | 7936 | 4688 | 4096 | 0 | $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F (+16 more) | $1100-$424F | 789 ($110-$424) | $7000-$7FFF | 64 |
| 02 | 3 | 832 | 4096 | 4096 | 0 | 0 | $0081-$00A0, $00C1-$00E0, $0101-$0120, $0141-$0160, $0181-$01A0, $01C1-$01E0, $0201-$0220, $0241-$0260, $0281-$02A0, $02C1-$02E0, $0301-$0320, $0341-$0360 (+14 more) | $2000-$3FFF | 512 ($200-$3FF) | - | 0 |
| 03 | 5 | 256 | 7936 | 4688 | 0 | 0 | $01C8-$01D7, $0208-$0217, $0248-$0257, $0288-$0297, $02C8-$02D7, $0308-$0317, $0348-$0357, $0388-$0397, $03C8-$03D7, $0408-$0417, $0448-$0457, $0488-$0497 (+4 more) | $1100-$424F | 789 ($110-$424) | - | 0 |
| 04 | 6 | 0 | 7472 | 5600 | 10784 | 0 | - | $1100-$2E2F, $3000-$45DF | 817 ($110-$2E2, $300-$45D) | $45E0-$6FFF | 169 |
| 05 | 9 | 3478 | 7472 | 5600 | 4640 | 0 | $0040-$06FF, $0840-$0EFF | $1100-$2E2F, $3000-$45DF | 817 ($110-$2E2, $300-$45D) | $45E0-$57FF | 73 |
| 06 | 1 | 832 | 0 | 0 | 0 | 0 | $0081-$00A0, $00C1-$00E0, $0101-$0120, $0141-$0160, $0181-$01A0, $01C1-$01E0, $0201-$0220, $0241-$0260, $0281-$02A0, $02C1-$02E0, $0301-$0320, $0341-$0360 (+14 more) | - | 0 (-) | - | 0 |
| 07 | 10 | 1632 | 7936 | 5088 | 9504 | 0 | $0040-$05DF, $0600-$061F, $0640-$065F, $0680-$069F, $06C0-$06DF, $0700-$071F | $1100-$35FF, $3800-$45DF | 814 ($110-$35F, $380-$45D) | $45E0-$6AFF | 149 |
| 08 | 7 | 864 | 7936 | 5264 | 6400 | 0 | $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F, $0340-$035F (+15 more) | $1100-$448F | 825 ($110-$448) | $6000-$68FF, $7000-$7FFF | 100 |
| 09 | 5 | 896 | 7936 | 5600 | 0 | 0 | $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F (+16 more) | $1100-$45DF | 846 ($110-$45D) | - | 0 |
| 0A | 6 | 832 | 7936 | 2864 | 6144 | 0 | $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F, $0340-$035F (+14 more) | $1100-$3B2F | 675 ($110-$3B2) | $6000-$67FF, $7000-$7FFF | 96 |
| 0B | 7 | 1632 | 7936 | 3040 | 2592 | 0 | $0040-$05DF, $0600-$061F, $0640-$065F, $0680-$069F, $06C0-$06DF, $0700-$071F | $1100-$35FF, $4000-$45DF | 686 ($110-$35F, $400-$45D) | $45E0-$4FFF | 41 |
| 0C | 1 | 224 | 0 | 0 | 0 | 0 | $0580-$059F, $05C0-$05DF, $0600-$061F, $0640-$065F, $0680-$069F, $06C0-$06DF, $0700-$071F | - | 0 (-) | - | 0 |
| 0D | 1 | 224 | 0 | 0 | 0 | 0 | $0580-$059F, $05C0-$05DF, $0600-$061F, $0640-$065F, $0680-$069F, $06C0-$06DF, $0700-$071F | - | 0 (-) | - | 0 |
| 0E | 1 | 224 | 0 | 0 | 0 | 0 | $0580-$059F, $05C0-$05DF, $0600-$061F, $0640-$065F, $0680-$069F, $06C0-$06DF, $0700-$071F | - | 0 (-) | - | 0 |
| 0F | 2 | 1024 | 368 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $1100-$126F | 23 ($110-$126) | - | 0 |

### Pictures (lists that write map cells): tiles and palettes at once

'named' = distinct tile numbers (word & $FFF) of the list's map cells; 'undefined' = of those, tiles that neither the scene loads nor this list write (another list or the game's own code writes them: not settled); 'blank' = tiles whose content is all zero; 'contents' = distinct non-blank 16-word tile contents (the SNES 4bpp tile count if each distinct content is one tile; flips are not merged); 'cells' = map cells written; 'pals' = distinct PC Engine palette numbers over cells that draw something (non-blank content), in brackets all cells incl. blank/undefined; 'also sprite cells' = named tiles (>= $100) whose 64-word cell a sprite frame of the loaded sets names (ambiguity, see the A column).

| list | cells | named | undefined | blank | contents | over 1,024? | pals drawn | pals (all cells) | named tiles that are also sprite cells |
|---|---|---|---|---|---|---|---|---|---|
| 00 | 896 | 760 | 0 | 1 | 759 |  | 1  | 2 | 264 |
| 01 | 896 | 315 | 0 | 1 | 314 |  | 2  | 2 | 0 |
| 02 | 832 | 292 | 0 | 1 | 291 |  | 1  | 1 | 111 |
| 03 | 256 | 185 | 0 | 0 | 185 |  | 1  | 1 | 180 |
| 05 | 3456 | 457 | 0 | 1 | 456 |  | 1  | 2 | 0 |
| 06 | 832 | 292 | 0 | 1 | 291 |  | 1  | 1 | 111 |
| 07 | 1600 | 437 | 1 | 1 | 434 |  | 3  | 4 | 92 |
| 08 | 864 | 823 | 0 | 1 | 822 |  | 4  | 5 | 327 |
| 09 | 896 | 846 | 0 | 1 | 845 |  | 2  | 3 | 350 |
| 0A | 832 | 674 | 0 | 0 | 674 |  | 2  | 2 | 179 |
| 0B | 1600 | 437 | 1 | 1 | 434 |  | 3  | 4 | 92 |
| 0C | 224 | 63 | 0 | 0 | 63 |  | 1  | 1 | 0 |
| 0D | 224 | 72 | 0 | 0 | 72 |  | 1  | 1 | 0 |
| 0E | 224 | 82 | 0 | 0 | 82 |  | 1  | 1 | 0 |
| 0F | 1024 | 23 | 0 | 1 | 22 |  | 1  | 2 | 0 |

Union over all these lists (an upper bound, not a picture): 847 tile numbers, 4768 distinct contents, 15 drawn palettes.

### Copy lists

Steps are `C src->dst n` (n words, original VRAM word addresses), `H n` hold frames. Per step both sides are classed by their own address range (M map, B background tile, S sprite cell, with word counts where a side spans classes). Ends: END or RST (loops).

Copy table $829F: first pointer $3B0F gives -9160 entries; Overlay.read_copies kept 0: [].


## story 5A/5B

Overlay at bank $6C: disc sector $2707; sequence table $9804, list table $9809, copy table $829F, second table $829F. Sprite sets of the loaded banks name 351 cells (union of every set in the $81A3 table, as kinds.py does).
Scene loads (the op lists' own VRAM writes): 28416 distinct words: map 0, background 8000, ambiguous 19136, sprite cell 1280.

### VRAM lists

Columns: writes = words written (with repeats) per class; M map, B background tile (no frame names the cell, or a map cell of this world names the tile), S sprite cell (a frame names it, no map cell of this world names the tile), A ambiguous (a frame names the cell AND a map cell of this world names the tile: the literal rule says sprite cell, the map says background tile), drop = addresses >= $8000. Ranges are original VRAM word addresses. 'tiles' = distinct background tile numbers written (addr>>4); 'cells' = distinct sprite cells (addr>>6).

| list | entries | M | B | A | S | drop | map ranges | B+A ranges | B+A tiles | S ranges | S cells |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 00 | 1 | 896 | 0 | 0 | 0 | 0 | $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F (+16 more) | - | 0 (-) | - | 0 |
| 01 | 4 | 896 | 7936 | 2832 | 1264 | 0 | $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F (+16 more) | $1100-$2FFF, $7000-$7B0F | 673 ($110-$2FF, $700-$7B0) | $7B10-$7FFF | 20 |
| 02 | 9 | 337 | 8000 | 19136 | 144 | 0 | $0189-$0197, $01C9-$01D7, $0209-$0217, $0249-$0257, $0289-$0297, $02C9-$02D7, $0309-$0317, $0349-$0357, $0389-$0397, $03C9-$03D7, $0409-$0417, $0449-$0457 (+10 more) | $1100-$5E8F, $5EA0-$7B0F | 1696 ($110-$5E8, $5EA-$7B0) | $5E90-$5E9F, $7F80-$7FFF | 3 |
| 03 | 6 | 0 | 7536 | 16304 | 16 | 0 | - | $1100-$2E2F, $3000-$5E8F, $5EA0-$6FFF | 1490 ($110-$2E2, $300-$5E8, $5EA-$6FF) | $5E90-$5E9F | 1 |
| 04 | 7 | 864 | 7936 | 10400 | 1264 | 0 | $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F, $0340-$035F (+15 more) | $1100-$448F, $6000-$68FF, $7000-$7B0F | 1146 ($110-$448, $600-$68F, $700-$7B0) | $7B10-$7FFF | 20 |
| 05 | 5 | 896 | 7936 | 5600 | 0 | 0 | $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F (+16 more) | $1100-$45DF | 846 ($110-$45D) | - | 0 |
| 06 | 9 | 480 | 8000 | 19136 | 144 | 0 | $0144-$015B, $0184-$019B, $01C4-$01DB, $0204-$021B, $0244-$025B, $0284-$029B, $02C4-$02DB, $0304-$031B, $0344-$035B, $0384-$039B, $03C4-$03DB, $0404-$041B (+8 more) | $1100-$5E8F, $5EA0-$7B0F | 1696 ($110-$5E8, $5EA-$7B0) | $5E90-$5E9F, $7F80-$7FFF | 3 |
| 07 | 1 | 936 | 0 | 0 | 0 | 0 | $0083-$009C, $00C3-$00DC, $0103-$011C, $0143-$015C, $0183-$019C, $01C3-$01DC, $0203-$021C, $0243-$025C, $0283-$029C, $02C3-$02DC, $0303-$031C, $0343-$035C (+24 more) | - | 0 (-) | - | 0 |
| 08 | 1 | 480 | 0 | 0 | 0 | 0 | $00C6-$00D9, $0106-$0119, $0146-$0159, $0186-$0199, $01C6-$01D9, $0206-$0219, $0246-$0259, $0286-$0299, $02C6-$02D9, $0306-$0319, $0346-$0359, $0386-$0399 (+12 more) | - | 0 (-) | - | 0 |
| 09 | 9 | 598 | 7936 | 14624 | 1264 | 0 | $00C3-$00DC, $0103-$011C, $0143-$015C, $0183-$019C, $01C3-$01DC, $0203-$021C, $0243-$025C, $0283-$029C, $02C3-$02DC, $0303-$031C, $0343-$035C, $0383-$039C (+11 more) | $1100-$46CF, $5000-$573F, $6000-$7B0F | 1410 ($110-$46C, $500-$573, $600-$7B0) | $7B10-$7FFF | 20 |
| 0A | 3 | 1344 | 0 | 0 | 0 | 0 | $00C0-$055F, $0580-$059F, $05C0-$05DF, $0600-$061F, $0640-$065F, $0680-$069F | - | 0 (-) | - | 0 |
| 0B | 1 | 700 | 0 | 0 | 0 | 0 | $00C2-$00DD, $0102-$011D, $0142-$015D, $0182-$019D, $01C2-$01DD, $0202-$021D, $0242-$025D, $0282-$029D, $02C2-$02DD, $0302-$031D, $0342-$035D, $0382-$039D (+13 more) | - | 0 (-) | - | 0 |
| 0C | 1 | 192 | 0 | 0 | 0 | 0 | $0540-$055F, $0580-$059F, $05C0-$05DF, $0600-$061F, $0640-$065F, $0680-$069F | - | 0 (-) | - | 0 |
| 0D | 1 | 193 | 0 | 0 | 0 | 0 | $0540-$055F, $0580-$059F, $05C0-$05DF, $0600-$061F, $0640-$0660, $0680-$069F | - | 0 (-) | - | 0 |
| 0E | 1 | 192 | 0 | 0 | 0 | 0 | $0540-$055F, $0580-$059F, $05C0-$05DF, $0600-$061F, $0640-$065F, $0680-$069F | - | 0 (-) | - | 0 |
| 0F | 1 | 192 | 0 | 0 | 0 | 0 | $0540-$055F, $0580-$059F, $05C0-$05DF, $0600-$061F, $0640-$065F, $0680-$069F | - | 0 (-) | - | 0 |
| 10 | 11 | 3478 | 7600 | 18288 | 16 | 0 | $0040-$06FF, $0840-$0EFF | $1100-$2E2F, $3000-$5E8F, $5EA0-$6FFF | 1490 ($110-$2E2, $300-$5E8, $5EA-$6FF) | $5E90-$5E9F | 1 |
| 11 | 2 | 1024 | 368 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $1100-$126F | 23 ($110-$126) | - | 0 |

### Pictures (lists that write map cells): tiles and palettes at once

'named' = distinct tile numbers (word & $FFF) of the list's map cells; 'undefined' = of those, tiles that neither the scene loads nor this list write (another list or the game's own code writes them: not settled); 'blank' = tiles whose content is all zero; 'contents' = distinct non-blank 16-word tile contents (the SNES 4bpp tile count if each distinct content is one tile; flips are not merged); 'cells' = map cells written; 'pals' = distinct PC Engine palette numbers over cells that draw something (non-blank content), in brackets all cells incl. blank/undefined; 'also sprite cells' = named tiles (>= $100) whose 64-word cell a sprite frame of the loaded sets names (ambiguity, see the A column).

| list | cells | named | undefined | blank | contents | over 1,024? | pals drawn | pals (all cells) | named tiles that are also sprite cells |
|---|---|---|---|---|---|---|---|---|---|
| 00 | 896 | 760 | 0 | 1 | 759 |  | 1  | 2 | 264 |
| 01 | 896 | 315 | 0 | 1 | 314 |  | 2  | 2 | 0 |
| 02 | 337 | 234 | 0 | 1 | 233 |  | 1  | 1 | 16 |
| 04 | 864 | 823 | 0 | 1 | 822 |  | 4  | 5 | 327 |
| 05 | 896 | 846 | 0 | 1 | 845 |  | 2  | 3 | 350 |
| 06 | 480 | 403 | 0 | 0 | 403 |  | 1  | 1 | 124 |
| 07 | 936 | 608 | 0 | 458 | 149 |  | 3  | 4 | 600 |
| 08 | 480 | 461 | 0 | 46 | 218 |  | 6  | 6 | 458 |
| 09 | 598 | 207 | 0 | 0 | 207 |  | 1  | 1 | 0 |
| 0A | 1344 | 196 | 0 | 0 | 196 |  | 1  | 1 | 0 |
| 0B | 700 | 402 | 0 | 101 | 301 |  | 1  | 1 | 365 |
| 0C | 192 | 33 | 0 | 0 | 33 |  | 1  | 1 | 0 |
| 0D | 193 | 35 | 0 | 0 | 35 |  | 1  | 1 | 0 |
| 0E | 192 | 30 | 0 | 0 | 30 |  | 1  | 1 | 0 |
| 0F | 192 | 30 | 0 | 0 | 30 |  | 1  | 1 | 0 |
| 10 | 3456 | 457 | 0 | 1 | 456 |  | 1  | 2 | 0 |
| 11 | 1024 | 23 | 0 | 1 | 22 |  | 1  | 2 | 0 |

Union over all these lists (an upper bound, not a picture): 1696 tile numbers, 4273 distinct contents, 14 drawn palettes.

### Copy lists

Steps are `C src->dst n` (n words, original VRAM word addresses), `H n` hold frames. Per step both sides are classed by their own address range (M map, B background tile, S sprite cell, with word counts where a side spans classes). Ends: END or RST (loops).

Copy table $829F: first pointer $3B0F gives -9160 entries; Overlay.read_copies kept 0: [].


## story 5C/5D

Overlay at bank $6C: disc sector $25D7; sequence table $9804, list table $9809, copy table $829F, second table $82AE. Sprite sets of the loaded banks name 315 cells (union of every set in the $81A3 table, as kinds.py does).
Scene loads (the op lists' own VRAM writes): 28416 distinct words: map 0, background 8256, ambiguous 5232, sprite cell 14928.

### VRAM lists

Columns: writes = words written (with repeats) per class; M map, B background tile (no frame names the cell, or a map cell of this world names the tile), S sprite cell (a frame names it, no map cell of this world names the tile), A ambiguous (a frame names the cell AND a map cell of this world names the tile: the literal rule says sprite cell, the map says background tile), drop = addresses >= $8000. Ranges are original VRAM word addresses. 'tiles' = distinct background tile numbers written (addr>>4); 'cells' = distinct sprite cells (addr>>6).

| list | entries | M | B | A | S | drop | map ranges | B+A ranges | B+A tiles | S ranges | S cells |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 00 | 1 | 896 | 0 | 0 | 0 | 0 | $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F (+16 more) | - | 0 (-) | - | 0 |
| 01 | 5 | 0 | 5440 | 3776 | 8192 | 0 | - | $1100-$24FF, $3000-$3FFF | 576 ($110-$24F, $300-$3FF) | $5000-$6FFF | 128 |
| 02 | 1 | 256 | 0 | 0 | 0 | 0 | $0B90-$0B9F, $0BD0-$0BDF, $0C10-$0C1F, $0C50-$0C5F, $0C90-$0C9F, $0CD0-$0CDF, $0D10-$0D1F, $0D50-$0D5F, $0D90-$0D9F, $0DD0-$0DDF, $0E10-$0E1F, $0E50-$0E5F (+4 more) | - | 0 (-) | - | 0 |
| 03 | 5 | 720 | 3328 | 0 | 11136 | 0 | $00C1-$00DE, $0101-$011E, $0141-$015E, $0181-$019E, $01C1-$01DE, $0201-$021E, $0241-$025E, $0281-$029E, $02C1-$02DE, $0301-$031E, $0341-$035E, $0381-$039E (+12 more) | $1100-$1DFF | 208 ($110-$1DF) | $5000-$5B7F, $6000-$7FFF | 174 |
| 04 | 5 | 896 | 8256 | 3776 | 4096 | 0 | $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF, $0300-$031F (+16 more) | $1100-$3FFF | 752 ($110-$3FF) | $7000-$7FFF | 64 |
| 05 | 7 | 1460 | 8256 | 5232 | 1104 | 0 | $00C3-$00DC, $00E3-$00FC, $0103-$011C, $0123-$013C, $0143-$015C, $0163-$017C, $0183-$019C, $01A3-$01BC, $01C3-$01DC, $01E3-$01FC, $0203-$021C, $0223-$023C (+44 more) | $1100-$45AF | 843 ($110-$45A) | $45B0-$45FF, $7000-$73FF | 18 |
| 06 | 1 | 494 | 0 | 0 | 0 | 0 | $008D-$009F, $00CD-$00DF, $010D-$011F, $014D-$015F, $018D-$019F, $01CD-$01DF, $020D-$021F, $024D-$025F, $028D-$029F, $02CD-$02DF, $030D-$031F, $034D-$035F (+14 more) | - | 0 (-) | - | 0 |
| 07 | 0 | 0 | 0 | 0 | 0 | 0 | - | - | 0 (-) | - | 0 |

### Pictures (lists that write map cells): tiles and palettes at once

'named' = distinct tile numbers (word & $FFF) of the list's map cells; 'undefined' = of those, tiles that neither the scene loads nor this list write (another list or the game's own code writes them: not settled); 'blank' = tiles whose content is all zero; 'contents' = distinct non-blank 16-word tile contents (the SNES 4bpp tile count if each distinct content is one tile; flips are not merged); 'cells' = map cells written; 'pals' = distinct PC Engine palette numbers over cells that draw something (non-blank content), in brackets all cells incl. blank/undefined; 'also sprite cells' = named tiles (>= $100) whose 64-word cell a sprite frame of the loaded sets names (ambiguity, see the A column).

| list | cells | named | undefined | blank | contents | over 1,024? | pals drawn | pals (all cells) | named tiles that are also sprite cells |
|---|---|---|---|---|---|---|---|---|---|
| 00 | 896 | 726 | 0 | 0 | 726 |  | 1  | 1 | 231 |
| 02 | 256 | 83 | 0 | 0 | 83 |  | 1  | 1 | 0 |
| 03 | 720 | 205 | 0 | 0 | 205 |  | 1  | 1 | 0 |
| 04 | 896 | 746 | 0 | 0 | 746 |  | 1  | 1 | 236 |
| 05 | 1460 | 843 | 0 | 1 | 842 |  | 1  | 1 | 327 |
| 06 | 494 | 235 | 0 | 1 | 234 |  | 1  | 1 | 0 |

Union over all these lists (an upper bound, not a picture): 843 tile numbers, 2493 distinct contents, 5 drawn palettes.

### Copy lists

Steps are `C src->dst n` (n words, original VRAM word addresses), `H n` hold frames. Per step both sides are classed by their own address range (M map, B background tile, S sprite cell, with word counts where a side spans classes). Ends: END or RST (loops).

Copy table $829F: first pointer $82A1 gives 1 entries; Overlay.read_copies kept 1: [0].

- **copy list 0** (ends (END)):
  - copy $3450 -> $3410, 64 words; source A64, destination A64; tiles 345..348 -> 341..344
  - hold 8
  - copy $3490 -> $3410, 64 words; source A64, destination A64; tiles 349..34C -> 341..344
  - end

## continue screen (list $6C, stage overlay)

Overlay at bank $6C: disc sector $0251; sequence table $9804, list table $9819, copy table $901F, second table $901F. Sprite sets of the loaded banks name 399 cells (union of every set in the $81A3 table, as kinds.py does).
### VRAM lists

Columns: writes = words written (with repeats) per class; M map, B background tile (no frame names the cell, or a map cell of this world names the tile), S sprite cell (a frame names it, no map cell of this world names the tile), A ambiguous (a frame names the cell AND a map cell of this world names the tile: the literal rule says sprite cell, the map says background tile), drop = addresses >= $8000. Ranges are original VRAM word addresses. 'tiles' = distinct background tile numbers written (addr>>4); 'cells' = distinct sprite cells (addr>>6).

| list | entries | M | B | A | S | drop | map ranges | B+A ranges | B+A tiles | S ranges | S cells |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 6C | 2 | 1024 | 784 | 0 | 0 | 0 | $0000-$001F, $0040-$005F, $0080-$009F, $00C0-$00DF, $0100-$011F, $0140-$015F, $0180-$019F, $01C0-$01DF, $0200-$021F, $0240-$025F, $0280-$029F, $02C0-$02DF (+20 more) | $1100-$140F | 49 ($110-$140) | - | 0 |

### Pictures (lists that write map cells): tiles and palettes at once

'named' = distinct tile numbers (word & $FFF) of the list's map cells; 'undefined' = of those, tiles that neither the scene loads nor this list write (another list or the game's own code writes them: not settled); 'blank' = tiles whose content is all zero; 'contents' = distinct non-blank 16-word tile contents (the SNES 4bpp tile count if each distinct content is one tile; flips are not merged); 'cells' = map cells written; 'pals' = distinct PC Engine palette numbers over cells that draw something (non-blank content), in brackets all cells incl. blank/undefined; 'also sprite cells' = named tiles (>= $100) whose 64-word cell a sprite frame of the loaded sets names (ambiguity, see the A column).

| list | cells | named | undefined | blank | contents | over 1,024? | pals drawn | pals (all cells) | named tiles that are also sprite cells |
|---|---|---|---|---|---|---|---|---|---|
| 6C | 1024 | 25 | 0 | 1 | 24 |  | 3  | 3 | 0 |

Union over all these lists (an upper bound, not a picture): 25 tile numbers, 24 distinct contents, 3 drawn palettes.

### Copy lists

Steps are `C src->dst n` (n words, original VRAM word addresses), `H n` hold frames. Per step both sides are classed by their own address range (M map, B background tile, S sprite cell, with word counts where a side spans classes). Ends: END or RST (loops).

Copy table $901F: first pointer $902D gives 7 entries; Overlay.read_copies kept 5: [0, 1, 3, 4, 6].

- **copy list 0** (ends (END)):
  - copy $0080 -> $0040, 160 words; source M160, destination M160
  - hold 20
  - end
- **copy list 1** (ends (END)):
  - copy $0001 -> $0040, 160 words; source M160, destination M160
  - end
- **copy list 3** (ends (END)):
  - copy $0001 -> $2A53, 182 words; source M182, destination S182
  - end
- **copy list 4** (ends (END)):
  - copy $0001 -> $0040, 192 words; source M192, destination M192
  - end
- **copy list 6** (ends (END)):
  - copy $0001 -> $7850, 175 words; source M175, destination S175
  - end
- copy table entry 2 ($9043) not kept by read_copies (filtered or unparsable); NOT SETTLED.
- copy table entry 5 ($905E) not kept by read_copies (filtered or unparsable); NOT SETTLED.