# INTERFACE: the colour allocator (CGRAM), what rooms, sprites and scenes consume

Owner: colours. Written 2026-12-05 from the numbers in build/snes/native/colours/room_entries.json (tools/snes/native/colours_measure.py) and
the recorded sprite runs (tools/snes/native/colours_sprmeasure.py). Status words: DECIDED = built on, DEMAND-PENDING = needs input another agent owns.

## 1. The slots (DECIDED)
- CGRAM has 256 entries, 0-255. The run-time shadow is `EngCgram` ($41:0400, 512 bytes = 256 SNES BGR555 words); `EngCgDirty` bit n = 16-entry palette n changed;
  the kernel sends dirty palettes in the blank (kernel_scpu_nmi.s SendCgram). The game writes SNES-form colours into EngCgram and marks palettes. Nothing else.
- Mode 3 BG1 8bpp: a BG pixel value IS the CGRAM entry it shows (1-255; 0 = backdrop/transparent). OBJ palette p (0-7), sprite pixel j (1-15) shows CGRAM entry
  128 + 16p + j. OBJ pixel 0 is transparent, so entry 128 + 16p (j = 0) can never be shown by a sprite: a background may always use it.
- Entry 0 = backdrop = the original's palette 0 entry 0 in every layout.
- One allocator hands out all 255 entries to background and sprites. It never merges two original colours into one entry unless they are static together
  (no effect writes either) AND equal in value (not done yet; every original colour has its own entry today).

## 2. Layout units (DECIDED)
A layout unit is the set of CGRAM places of one stretch of play. Key = (stage id with bit 7 for the second route, character, unit), unit = `S` (the whole stage)
or `step,entry` (one room load, the key bg_load/rooms use).
- Background order inside a unit (the rooms builder's rule, unchanged): the unit's original background entries (palette * 16 + index, index 1-15) in ASCENDING
  original order take entries 1-127, then 128 + 16p for p = 7 down to 0, then 128 + 16p + 1..15 for p = 7 down (a whole OBJ palette at a time, `groups`).
- OBJ palettes left for sprites in a unit: R = 8 - groups (OBJ palettes 0 .. R-1, entries 128 + 16p + 1..15).
- A stage gets ONE unit `S` when its union of background entries fits its sprite reserve (groups <= 8 - Rneed(stage)); otherwise each room load gets its own unit and
  every colour effect list of the stage is prebuilt per unit (equal blocks shared). Which stages (character 0; character 1 identical except 00/07/0C/83/86/8C by 1-3 entries):
  stage unit `S`: 00 05 06 08 09 0A 0B 0C 10 82-8C 8E; per-room units: 02 04 07 0E.
- Rneed(stage) (the sprite reserve, DEMAND-PENDING: from recorded frames, a lower bound; 60 = the most distinct sprite colours seen in one frame / 15 rounded up):
  4 for 00 02 06 07 08 09 0A 0C 0E 10 82 84 85 86 87 8C 8E, 5 for 04 05 0B 88 89 8A, 6 for 83.
- Maximum background entries one room load needs: 185 (stage 07), so groups <= 4 and R >= 4 holds in every room of the game.

## 3. Python API and the files (tools/snes/native/colours_alloc.py)
- `room_entry_sets(stage)` -> {(step, entry): original background entries the room can show} for a `rooms.Stage`. `plan(stage_id, union, room_sets)` -> (mode, {unit: (entries,
  [(step, entry)])}) with mode "stage" (unit `S`) or "room" (units u0, u1 ...). `allocate(entries)` -> ({original entry: CGRAM entry}, groups). `rneed(stage_id)` = R needed.
  The rooms builder MUST use exactly these three calls (tile pixel = `allocate(unit entries)[0][palette * 16 + index]`, the room's CGRAM image = the unit's colours at the
  section's start with every other entry 0, `RN_OBJRES` = groups) so that rooms and colour effects agree. tools/snes/native/colours.py is the one caller that makes the data.
- `build/snes/native/colours/alloc.json` (colours_alloc.py, from colours_measure.py's room_entries.json) and `layout.json` (colours.py, per stage and character: mode,
  units, each unit's `cg` map hex original -> CGRAM, groups, obj_left, rooms) are the same facts for tools in other languages.
- Run time (no call needed from rooms.s): bg_pal chooses the unit of the game's room (zField82 step, zField83 entry) by itself before any colour effect runs
  (bg_pal_core.s StRoomSync -> ColourRoomEnter), from `ColSSC_UnitOf`. The sprites builder reads `Layout.obj_palettes` (R, per unit) to know how many OBJ palettes the room has.

## 4. Sprites (DEMAND-PENDING: the only open piece)
A sprite part shows OBJ palette p (OAM attribute) and its pixels are j = 1-15. The allocator side is fixed: OBJ palette p of a unit owns CGRAM 128 + 16p + 1..15,
p < R. What it cannot decide alone is WHICH original sprite colours (palette P 0-15, index i) occupy which (p, j) in which unit. Measured (recorded runs, a lower
bound): per frame 50-76 distinct sprite colours (HUD included), but per stage 138-721 distinct (P, i, value) triples and 8-13 compatible OBJ palettes needed
(stage-fixed whole-P packing), against R = 4-6. So the sprite slots cannot be one fixed table per stage: they are per layout unit with the sprite sets of the unit.
Needed from the sprites builder (tools/snes/native/sprites.py): for every unit the list of (P, i) its objects can show, and the cell pixels re-indexed to j.
The allocator then returns `Layout.obj` = {(P, i): CGRAM entry in 128 + 16p + j} by value packing (equal static values share one entry; an entry any effect writes keeps
its own). Until that input exists the allocator reserves R palettes and assigns nothing in them; effect lists carry background entries only. Disclosed gap.

## 5. Effects (DECIDED; routines in snes/native/colours.s, data made by tools/snes/native/colours.py)
Every colour effect list (stage palette loads, fades, one-colour sets, flashes) is data in CGRAM entries of the unit and SNES-form colours. The game writes
colours with ColourPut / ColourLoadRuns / ColourFadeRuns / ColourFillRuns and friends, all into EngCgram. No original colour number exists at run time.
Master brightness (INIDISP) is used where an original fade covers the whole screen.

## 6. Scene, menu, title, ending and old-card colours (FORMAT DECIDED 2026-12-05; conversion in progress, see NOTES_colours.md)
What exists now: a scene set's CGRAM image is already a build-time blob (StImage / ScSetTab). What still runs through original colour numbers is (a) ScSetPal (set row: PC Engine palette P -> SNES BG palette q)
handed to BgPalMapPalettes, and (b) the game's calls ColourSet / LoadPackedPalette* / PalPut / BgMapPut (snes/game/effect_slots*.s, ending.s, story.s) that name a colour by its original number.
Target form, replacing both:
- Every colour the scene, menu, title or ending code writes is named by CGRAM ENTRY (0-255), chosen by the builder per set (scenes agent's sets: entry = 16*q + i, q the set's BG palette, as the image already
  lays out), and carried in the call's data: `ColourPut` (entry in X, SNES word in A), run lists `count, first-entry, words` (ColourLoadRuns), fade/flash lists as K2/K5 with entries.
- A set has no P->q table at run time: ScSetPal and mvPalMap and BgPalMapPalettes go; the builder converts each P-keyed operand to its entry when it writes the set's list/step data.
- Sprite colours named by original number (colour numbers >= $100) become OBJ entries 128 + 16p + j of the unit's sprite layout (section 4); until section 4's input exists they stay on ObjPalWork. Disclosed gap.
- Whole-screen fades (every visible colour scaled together) are INIDISP master brightness, not CGRAM writes.
