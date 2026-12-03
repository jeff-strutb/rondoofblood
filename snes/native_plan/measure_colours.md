# Colour measurement per stage: background union, CGRAM fit, sprite palettes

Measured 2026-12-03 from the repository's own decode; no game run, no ROM build, no repository file edited (this file is the only write). Scripts were throwaway Python in /private/tmp/claude-501/meas/.

## Results

Columns: **room loads** = loads with at least one screen (834 over all stages and both characters, the number MODE3_NOTES 7 gives). **max room** = most distinct background entries (palette*16+index, index 1-15) one room load uses. **union** = distinct entries over ALL the stage's room loads (the size of a one-layout-per-stage CGRAM plan). **fits 255** = union <= 255 (entries 1-255; entry 0 is the backdrop). **groups taken** = whole sprite groups the union takes under the plan's layout (below). **OBJ left** = 8 - groups. **union+writers** = union plus the entries writers.py says the stage's scripts can write (informational, see Not settled). **groups, worst room** = groups the biggest single room would take under a per-room layout; **rooms by groups** = how many room loads take 0, 1, 2, 3 groups. **sprite palettes at once, observed** = most original sprite palettes (HUD included, as in Mode 3 where the HUD is sprites; w/o HUD in brackets) with a visible pixel in one recorded frame of the existing runs for that stage id. **frames over OBJ left** = recorded frames whose count of original sprite palettes exceeded OBJ left (no sharing counted). **P seen** = distinct original sprite palettes 0-15 seen in the stage's runs.

Characters 0 and 1 give identical background results except stage 00 (union 127 / 131), stage 0C (max room 109 / 108) and stage 8C (126 / 124); "both" means identical.

| stage | char | room loads | max room | union | fits 255 | groups taken | OBJ left | union+writers | groups, worst room | rooms by groups | sprite palettes at once, observed | frames over OBJ left | P seen |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 00 | 0 | 3 | 127 | 127 | yes | 0 | 8 | 130 | 0 | 0:3 | 7 (6 w/o HUD) | 0 of 2046 | 16 |
| 00 | 1 | 3 | 131 | 131 | yes | 0 | 8 | 134 | 0 | 0:3 | 7 (6 w/o HUD) | 0 of 2046 | 16 |
| 02 | both | 30 | 153 | 202 | yes | 5 | 3 | 240 | 2 | 0:26, 1:2, 2:2 | 9 (8 w/o HUD) | 47380 of 55302 | 16 |
| 04 | both | 49 | 173 | 208 | yes | 5 | 3 | 222 | 3 | 0:39, 2:8, 3:2 | 10 (9 w/o HUD) | 6635 of 8117 | 15 |
| 05 | both | 33 | 62 | 63 | yes | 0 | 8 | 105 | 0 | 0:33 | 9 (8 w/o HUD) | 52 of 5458 | 16 |
| 06 | both | 37 | 169 | 192 | yes | 4 | 4 | 192 | 3 | 0:33, 2:2, 3:2 | 7 (6 w/o HUD) | 2717 of 5822 | 14 |
| 07 | both | 37 | 94 | 158 | yes | 2 | 6 | 158 | 0 | 0:37 | 9 (8 w/o HUD) | 138 of 8370 | 16 |
| 08 | both | 59 | 46 | 75 | yes | 0 | 8 | 75 | 0 | 0:59 | 9 (8 w/o HUD) | 50 of 9416 | 16 |
| 09 | both | 27 | 112 | 116 | yes | 0 | 8 | 116 | 0 | 0:27 | 9 (8 w/o HUD) | 40 of 6082 | 15 |
| 0A | both | 18 | 113 | 196 | yes | 5 | 3 | 240 | 0 | 0:18 | 9 (8 w/o HUD) | 4654 of 6212 | 15 |
| 0B | both | 39 | 95 | 111 | yes | 0 | 8 | 111 | 0 | 0:39 | 11 (10 w/o HUD) | 225 of 8051 | 15 |
| 0C | 0 | 7 | 109 | 138 | yes | 1 | 7 | 138 | 0 | 0:7 | 7 (6 w/o HUD) | 0 of 12130 | 15 |
| 0C | 1 | 7 | 108 | 138 | yes | 1 | 7 | 138 | 0 | 0:7 | 7 (6 w/o HUD) | 0 of 12130 | 15 |
| 0E | both | 37 | 150 | 215 | yes | 6 | 2 | 240 | 1 | 0:26, 1:11 | 8 (7 w/o HUD) | 22531 of 24117 | 15 |
| 10 | both | 7 | 30 | 36 | yes | 0 | 8 | 46 | 0 | 0:7 | 7 (6 w/o HUD) | 0 of 2237 | 13 |
| 82 | both | 4 | 89 | 89 | yes | 0 | 8 | 89 | 0 | 0:4 | 9 (8 w/o HUD) | 16 of 556 | 13 |
| 83 | both | 6 | 68 | 91 | yes | 0 | 8 | 91 | 0 | 0:6 | 12 (10 w/o HUD) | 679 of 2349 | 15 |
| 84 | both | 2 | 85 | 112 | yes | 0 | 8 | 112 | 0 | 0:2 | 7 (5 w/o HUD) | 0 of 704 | 10 |
| 85 | both | 2 | 58 | 80 | yes | 0 | 8 | 80 | 0 | 0:2 | 10 (7 w/o HUD) | 132 of 275 | 13 |
| 86 | both | 2 | 81 | 118 | yes | 0 | 8 | 118 | 0 | 0:2 | 9 (6 w/o HUD) | 11 of 466 | 11 |
| 87 | both | 2 | 67 | 81 | yes | 0 | 8 | 81 | 0 | 0:2 | 8 (5 w/o HUD) | 0 of 1099 | 13 |
| 88 | both | 2 | 67 | 73 | yes | 0 | 8 | 73 | 0 | 0:2 | 8 (6 w/o HUD) | 0 of 147 | 14 |
| 89 | both | 2 | 53 | 63 | yes | 0 | 8 | 63 | 0 | 0:2 | 12 (9 w/o HUD) | 1645 of 1726 | 13 |
| 8A | both | 3 | 60 | 77 | yes | 0 | 8 | 77 | 0 | 0:3 | 11 (8 w/o HUD) | 618 of 738 | 14 |
| 8C | 0 | 7 | 126 | 153 | yes | 2 | 6 | 153 | 0 | 0:7 | no run | no run | no run |
| 8C | 1 | 7 | 124 | 153 | yes | 2 | 6 | 153 | 0 | 0:7 | no run | no run | no run |
| 8E | both | 2 | 74 | 91 | yes | 0 | 8 | 91 | 0 | 0:2 | 8 (6 w/o HUD) | 0 of 1937 | 11 |

Stages 82-8E are the second-route stage ids (bit 7 of the stage id, bg_load_build.py `_stage_secret`). Their sprite figures come from one attract-demo run each (attract_82 ... attract_8E), not from played stages; stage 8C has no run in build/snes/measure.

## What it says (numbers only)

1. Every stage's union fits 1-255: the largest is stage 0E at 215, then 04 at 208, 02 at 202, 0A at 196, 06 at 192. One CGRAM layout per stage is possible for all 26 stage ids and both characters as far as the count of background entries goes.
2. The plan's layout hands out 1-127, then the eight 128+16p, then 15 entries per whole sprite group from p=7 down. With union U: 0 groups if U <= 135, else ceil((U-135)/15). Stages that take groups as a stage layout: 02 (5), 04 (5), 06 (4), 07 (2), 0A (5), 0C (1), 0E (6), 8C (2). They leave 3, 3, 4, 6, 3, 7, 2, 6 OBJ palettes. All other stages take 0 groups.
3. Per-room layouts take fewer: the worst room takes 3 groups (stage 04, 06), 2 (02), 1 (0E); every other stage's rooms take 0. Room loads that take any group: stage 02: 4, 04: 10, 06: 4, 0E: 11 (columns above).
4. Sprites (observed, a lower bound, see below): the stage-wide count of distinct original sprite palettes P seen is 10-16 for every stage, never <= 8, so a single fixed P-to-OBJ-palette map for a whole stage does not exist. The most at once in a recorded frame is 7-12 (HUD included); every frame count above 8 is a recorded frame over the SNES's 8 before any sharing.
5. With the stage layout's OBJ left, the observed frames over: stage 02 47,380 of 55,302; 04 6,635 of 8,117; 0A 4,654 of 6,212; 0E 22,531 of 24,117; 06 2,717 of 5,822. With the worst-room layout instead (stage 02: 6 left; 04: 5; 06: 5; 0A: 8; 0E: 7; others 8) the counts of frames over are lower (02: 1,993; 04: 2,926; 06: 1,125; 0A: 4; 0E: 3) but this pairs a room's group count with all frames of the stage, not with the room the frame was in. It is not a per-room figure.

## Method

Background (items 1 and 2):

- Same decode as room.py's `convert`: its `record`, `FIELDS`, `BEYOND_RECORD` (the beyond-record rectangle widened by one screen as bg_load_build.py `room_record` does), `sections.Sections`, `maps.Maps`, `blocks.blocks`, `background.section_view(stage, step, character)` for the stage's video memory and colours, `background.indices` for each pattern's pixel indices. For each (stage, character, step, entry) with at least one screen: the tilemap words of the room's screens, plus the stage's script words (`bgfx_words.stage_words`, via `bg_load_build.room_options`, the `soft` words that bg_load_build packs with `pack_soft=True`), plus the animated tiles' extra indices (`animated_needs`, from build/snes/engine/vlist/animated.json); a word whose tile is >= $800 or past the video memory is blank (room.py `decode`). Counted: the set of (palette, index) for every non-zero index of every such word.
- Stages = bg_load_build.NORMAL (00 02 04 05 06 07 08 09 0A 0B 0C 0E 10) and SECOND (82-8E, 11 ids), characters 0 and 1.
- Check: the counts reproduce MODE3_NOTES 7 exactly: 834 loads, most 173 entries, 58 loads over 135, 8 loads over 165. Cross-check: for stage 04 c0 step 0 entry 0 (173), stage 0C c0 step 0 entry 0 (96) and stage 85 c0 step 0 entry 0 (46), the key set of room.convert's `pce_to_snes` (mixed packing, same options, no budget) equals my set.
- Union per stage = the set union over that stage's room loads, per character.
- Groups taken: entries 1-127, plus the eight index-0 entries of the OBJ palettes (128+16p) cost no sprite group (OBJ index 0 is transparent), then each further 15 entries take one whole group, p=7 down. Union 255 = 127+8+120 takes all 8. This is arithmetic on the plan's layout in the task text, not a CGRAM allocator run; whether the BG pixel values that land on 128+16p are legal is the plan's, not checked.

Sprites (item 3): no build-time per-stage sprite palette table exists. tools/snes/engine/obj_build.py keeps the pixels and assigns the 8 OBJ palettes at run time (its docstring, "CELL"; obj_pal.s ObjPalAssign). The part's palette is `attr & 15` of the object and the part's attribute (tools/snes/assets/sprites.py `emit`: replace if object attr bit 7, add if bit 6, else the part's own), and the object's attr is set by the game's object code at run time, so it is not a frame-table property. What I used instead is the existing recorded data: build/snes/measure/*/owners.jsonl (written by tools/snes/measure/run.py from earlier emulator runs; I ran nothing new). Each frame record names, per object, the original sprite palettes with a visible pixel and the colour indices (`objs[..][10]` = [[P, index mask]]), HUD objects = slots 85-87 kind 0 (owners.py `HUD`). Frames before owners.py's `start()` are skipped as it does. All runs named stage_XX, section_XX_n, play_XX_n, room_XX_..., attract_8X were grouped by the stage id in the name (198 runs). Counted per frame: distinct P with a visible pixel (no merging), HUD included (the Mode 3 HUD is sprites) and not included.

## Not settled (plainly)

- **Sprite palettes needed per stage are not determined.** The recorded runs are scripted plays of some sections, not every frame of the game, and the record keeps only frames over 8 palettes, frames with more than 6 background palettes and every 30th frame (owners.py header). So the "at once" maxima are lower bounds, the "frames over" counts for thresholds below 8 undercount (every frame over 8 is kept, other frames only every 30th), and "P seen" is a union over what happened to be played. I did not determine which character each run played. No static count from frame tables was made: it would need the object code's attr values.
- Consequence for the ruling's "fixed OBJ palette per original sprite palette": the data above only shows that, stage-wide, 10-16 distinct original sprite palettes are seen and up to 12 are on screen in a frame, against 8 minus the groups taken. Whether a build-time per-section or per-room assignment (sharing where colours agree for the whole time) fits was not measured: it needs the colour history of each P per section (fades and flashes), which I did not compute.
- **Colours written by scripts.** `union` counts entries the rooms' tiles draw. writers.py's `keep` set (entries the stage's scripts can write) is much larger for stages 02, 0A, 0E (256 entries: it covers whole palettes by fades) and is shown only as union+writers (union plus the keep entries of index 1-15); entries no tile draws need no CGRAM place unless a script makes a tile draw them, which this does not check. For stages 07, 08, 0B and 82-8E the writers keep set is empty (writers.py gave none; whether that means "none write" or "not analysed" I did not check). The 240 of stages 02, 0A and 0E is that whole-palette write coverage, not tile use.
- **Entries recoloured between steps.** An entry keeps one CGRAM place but its colour changes between a stage's steps (stage 0B: 111 entries, 121 distinct colour values over steps; counted from the steps' initial colours, not from what scripts write). A stage layout holds the entry; the colour is written at the step. Not counted further.
- Colours merged by value (two entries of equal colour sharing one CGRAM entry) would lower the unions (MODE3_NOTES 7 gives 153 as the most per room that way); not measured per stage, because a merge is only safe where writers.py shows no script writes either entry.
- Fit of the plan beyond counts (allocation order, which BG pixel values land on 128+16p, the HUD palette copies, effects that hold 255 CGRAM writes) not examined.
- Scene pictures and menus (mode 1, 4bpp) are outside this measurement; stage 8C has no sprite run; second-route stage sprite data comes from one demo each.
