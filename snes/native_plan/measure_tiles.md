# Mode 3 room tiles: measured after build-time dedupe (all 834 room loads)

Measurement only, 2026-12-03. Nothing in the repository was changed except this file. The scripts are throwaway Python in
`/private/tmp/claude-501/measure_tiles/` (`common.py`, `measure.py`, `count1.py`; per-room results in `rooms.jsonl`, one JSON line a load). They import
`tools/snes/assets` and `tools/snes/engine` read-only. The ROM was not built and the game was not run.

## 1. Method

**The loads.** The same 834 room loads as `tools/snes/engine/bg_load_build.py` (stages `00 02 04 05 06 07 08 09 0A 0B 0C 0E 10` and the second route
`82-8A 8C 8E`, both characters, every step x every entry record whose camera rectangle holds a screen; a beyond-record camera mode widens the rectangle by
one screen as `bg_load_build.room_record` does). Enumerated by my own copy of that loop (screens = `maps.py` + `blocks.py`), not by calling `room.convert`.

**Check that it is the same set.** The distinct PC Engine words (screens' words + the stage's script words, `bgfx_words.stage_words`) come to a most of 716,
more than 640 in 6 loads (stage 09 step 1 entry 3; stage 04 step 0 entries 0 and 11; both characters), more than 384 in 126 loads, none of stage 0. That is
exactly MODE3_NOTES section 7. The 716 includes the word 0 (blank).

**The tile.** Video memory at the section start is `vlist_build.stage_view` = `background.section_view` (disc replay + the start list). A PC Engine word
(palette p, tile t) is decoded as `room.py` decodes it: `background.indices` of the 16 pattern words of tile t; a tile of $800 or more (or past video memory) is
blank. A pixel of the 8bpp tile is the fixed CGRAM entry of the original entry: pixel = `p*16 + index`, index 0 = 0 (transparent). No allocation order is
needed for the count: each original entry is one distinct pixel value, so identical 8x8 grids of entry numbers = identical SNES tiles.

**Counts (a tile is a distinct 64-pixel grid; the blank tile is always counted once, because slot 0 stays blank; a room fits when the count is 640 or less).**
- `W`  distinct PC Engine words, screens + script words (MODE3_NOTES 7's number).
- `A`  distinct 8bpp tiles at the section's start, dedupe of identical grids.
- `AF` the same where an X-, Y- or XY-flipped copy of a grid shares a tile (the canonical grid is the smallest of the 4 flips).
- `S`, `SF`  slots needed when every word whose pattern changes in play (effects, copy lists, VRAM lists: below) gets a slot of its own that nothing shares, and all
  other words are deduped (`SF`: with flips for the unchanging ones). Upper bound for "every word resident, content changed in place".
- `U`  the union of every tile the room can show: `A` + all frames of the tile effects (water 16 phases + 4 merge states, wave 8 lists x 4 turns, rows 8 x 4,
  from `bgfx_data.state_words`, the words whose tile is in `bgfx_data.tile_class`) + all frames of the copy lists of the stage's overlay (the build's walk,
  `vlist_build.make_copy_program`, each list run from the section's start memory). `U+V` adds the results of the overlay's VRAM lists (`make_vlist_program`'s rules,
  incl. its sprite-entry skip). `UF`, `U+VF` the same with flips. `U` is everything resident at once, never needed at once in play: it is a ceiling.
- `L`  the most tiles one single state of the room needs (the start state, each effect state, each step of each copy list, each VRAM list's result, each applied
  alone to the start memory), deduped as `A`; `LF` with flips.

**The "lists the room can run" is the build's own rule, not proved per room:** `vlist_build.build` runs every copy list and VRAM list of the stage's overlay
for every room of the stage (only lists that rewrite a tile the room's words use count). So `S`, `U`, `U+V` are upper bounds.

## 2. Result: maximum per stage (tiles, blank included)

| stage | loads | W | A | AF | S | U (effects + copy lists) | UF | U+V (all lists) | U+VF |
|---|---|---|---|---|---|---|---|---|---|
| 00 | 6 | 256 | 203 | 202 | 205 | 203 | 202 | 251 | 250 |
| 02 | 60 | 470 | 463 | 436 | 464 | 552 | 533 | 591 | 572 |
| 04 | 98 | 656 | 654 | 634 | 655 | 660 | 639 | 1064 | 1013 |
| 05 | 66 | 501 | 491 | 473 | 500 | 569 | 551 | 633 | 615 |
| 06 | 74 | 476 | 474 | 413 | 476 | 496 | 434 | 782 | 705 |
| 07 | 74 | 390 | 386 | 382 | 387 | 597 | 593 | 646 | 642 |
| 08 | 118 | 159 | 157 | 145 | 157 | 157 | 145 | 199 | 187 |
| 09 | 54 | 716 | 703 | 697 | 714 | 703 | 697 | 1312 | 1299 |
| 0A | 36 | 410 | 399 | 395 | 407 | 399 | 395 | 603 | 590 |
| 0B | 78 | 305 | 305 | 285 | 305 | 326 | 306 | 372 | 352 |
| 0C | 14 | 381 | 378 | 338 | 379 | 399 | 359 | 450 | 410 |
| 0E | 74 | 391 | 385 | 324 | 385 | 533 | 439 | 558 | 464 |
| 10 | 14 | 462 | 455 | 382 | 455 | 455 | 382 | 455 | 382 |
| 82 | 8 | 301 | 297 | 271 | 297 | 297 | 271 | 345 | 319 |
| 83 | 12 | 219 | 217 | 209 | 217 | 217 | 209 | 275 | 267 |
| 84 | 4 | 259 | 259 | 243 | 259 | 259 | 243 | 304 | 288 |
| 85 | 4 | 240 | 241 | 211 | 241 | 259 | 229 | 290 | 260 |
| 86 | 4 | 251 | 251 | 237 | 251 | 251 | 237 | 291 | 277 |
| 87 | 4 | 165 | 163 | 163 | 164 | 163 | 163 | 188 | 188 |
| 88 | 4 | 149 | 149 | 138 | 149 | 149 | 138 | 180 | 169 |
| 89 | 4 | 176 | 176 | 149 | 176 | 176 | 149 | 202 | 175 |
| 8A | 6 | 438 | 435 | 404 | 435 | 435 | 404 | 482 | 451 |
| 8C | 14 | 381 | 378 | 338 | 379 | 399 | 359 | 450 | 410 |
| 8E | 4 | 106 | 105 | 101 | 106 | 105 | 101 | 112 | 108 |
| all | 834 | 716 | 703 | 697 | 714 | 703 | 697 | 1312 | 1299 |

`L` / `LF` (the single worst state): most 703 / 697 (the same 6 loads; every other load's `L` is at most 640 by a wide margin: the next highest `W` is 501).

Loads over each line (count of the 834):

| measure | over 640 | over 384 |
|---|---|---|
| W (words) | 6 | 126 |
| A (dedupe) | 6 | 124 |
| AF (dedupe + flips) | 2 | 92 |
| S / SF | 6 / 6 | 126 / 98 |
| L / LF | 6 / 2 | 126 / 98 |
| U (effects + copy lists) / UF | 6 / 2 | 182 / 156 |
| U+V / U+VF (every list of the overlay) | 82 / 72 | 270 / 244 |

**STAGE0 profile (384 tiles, stage 00 only).** No load is over: the most is `W` 256, `A` 203, `S` 205, `U` 203, `U+V` 251 (6 loads: steps 0, 1, 3, both characters).
The 126 / 124 / 92 loads over 384 are all GENERAL-profile stages (cap 640).

**Tile effects, extra tiles over `A`** (frames all resident): stage 02 water up to +120 (463 -> 552 max over `A` of the room), stage 05 wave up to +85, stage 07 rows
up to +224 (386 -> 597). Copy lists add at most 150 more over the effects. None of these loads is near 640 in `S`.

## 3. The loads over budget (GENERAL, 640)

Each of the 6 loads, both characters equal.

| load (stage, step, entry; chars 0 and 1) | words W (screens / script) | A | AF | `S` | `SF` | `L` / `LF` | A, colour-merged* | AF, colour-merged* |
|---|---|---|---|---|---|---|---|---|
| 04, step 0, entry 00 | 656 (584 / 72) | 654 | 634 | 655 | 652 | 654 / 638 | 654 | 634 |
| 04, step 0, entry 0B | 656 (584 / 72) | 654 | 634 | 655 | 652 | 654 / 638 | 654 | 634 |
| 09, step 1, entry 03 | 716 (715 / 1) | 703 | 697 | 714 | 714 | 703 / 697 | 700 | 694 |

*colour-merged: pixel = the colour value for original entries no script writes (`writers.py`'s set kept apart), as `room.py --pack mixed` merges; a secondary figure, not the
plan's one-entry-per-original-entry rule.

Over 640 by (640 allowed, blank counted): stage 04 loads: `W` 656 is 16 over; after dedupe `A` 654 is 14 over; with flips `AF` 634 fits (6 to spare);
`S` 655 is 15 over, `SF` 652 is 12 over. Stage 09 step 1 entry 3: `W` 716 is 76 over; `A` 703 is 63 over; `AF` 697 is 57 over; `S`/`SF` 714 is 74 over; colour-merged 700 / 694 is 60 / 54 over.

So: **after dedupe 6 loads are over; with flip sharing the 4 stage-04 loads fit the start state (634) and 2 stage-09 loads do not (697, 57 over).** Dedupe alone saves only 2 (stage 04) and 13
(stage 09) tiles; flips save 20 and 6. Flip-pair candidates exist in 658 loads (up to 73 tiles saved in one load, 10,754 in all).

## 4. What each addition does to the 6 loads

- Tile effects (water, wave, rows): none of the 6 loads is in stage 02, 05 or 07; they add nothing to these loads.
- Copy lists: stage 04 `U` 660 (+6 over A); stage 09 +0.
- VRAM-list rewrites (the "U+V" column): stage 04 loads reach 1064 and stage 09 1312 because two lists of the overlay (stage 04: list $87 = 135 and $6C = 108, 314 + 90 new
  tiles in the entry-0 load; stage 09: the second-table list 3 = $83 = 131 and $6C, 557 + 52) rewrite hundreds of the room's tile numbers with other patterns. A swap replaces
  content in place; whether the room needs both pictures at once is not shown by this data, so `U+V` is a ceiling and `S` / `L` are the figures to read.
- Words the lists write to the 64 x 64 map (MAP ops; screens' words not included): up to 113 extra words in a load, raising `U+V` by at most 54 tiles. Not in `W`, `A`, `S`.

## 5. Not settled (stated plainly, nothing guessed)

1. Whether the VRAM-list rewrites (stage 04 lists $87 / $6C, stage 09 list $83 / $6C, also pushing 60 stage-04, 8 stage-06, 6 stage-07 and 4 stage-09 loads over 640 in `U+V`) can run in the
   loads where I counted them. The build runs every list of the overlay in every room of the stage; I followed it. The 6 loads' fit therefore depends on `A` / `AF` (start state) if the swaps change tiles in the same slots,
   and on `S` / `SF` (714 / 652) if each rewritten word needs its own slot.
2. Flip sharing in play: `AF` is the start state. A tile that shares a slot with a flipped copy of another at the start can lose the sharing when a list rewrites one of them. `LF` (638 for stage 04) assumes the
   build can re-draw the affected map words; I did not check it. For stage 04, `AF` 634 fits and `SF` 652 does not.
3. The second-route stages: `bgfx_data.tile_class` and `DYNAMIC` test the stage id as given, so stages 82 and 85 get no effect frames. Their rooms do hold effect tiles (stage 82 steps 0 and 3 entry 0: 15 words in $180-$18E;
   stage 85 step 0 entry 0: 12 words in $176-$181). Whether the original runs the water / wave there is not read. The most that can be added is bounded: their `A` is 297 and 241, so even with all 20 / 16 frames of each of those
   words resident they stay far under 640.
4. Tiles numbered $100 or lower (47 words in a load at most) and $800 or more (72 words at most): I decoded them as `room.py` does (the first from whatever the video model holds, the second as blank). MODE3_NOTES 7.2 maps both to blank.
   Blanking the first changes no figure of the 6 loads (their low-tile count is 0) or any maximum.
5. Colour: counted one fixed CGRAM entry per original entry (the plan's rule). The merge of equal colours is shown for the 6 loads only as a secondary figure (-3 tiles at most there); the per-load effect of the writers' merge on all 834 is in `rooms.jsonl` (`D0_m`, `F0_m`, ...), most 700 / 694, over 640 in 6 / 2 loads.
6. The frames of tiles drawn by object code outside tile scripts and the stage's own list tables (anything not in `bgfx_words`' scripts and SPECIAL table, the screens, or the overlay's copy/VRAM lists) are not in these counts, as they were not in MODE3_NOTES 7.
7. Whether a stage-04 or stage-09 room load can instead be split by camera region (not measured, as the task asked for the whole-room set only).
