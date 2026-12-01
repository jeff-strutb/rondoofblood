# Rondo of Blood native conversion: inventory (stage 1)

Written 2026-11-30 from reading `src/rondo`, `asm/rondo`, `config/rondo` and `docs/rondo` at `795b98b8`, by grep and awk
over the files; nothing was built or run. Every entry cites `file:line` (paths from the repository root). The CSVs beside
this file hold the full lists:

| File | Rows | What |
|---|---:|---|
| `load_calls.csv` | 83 | the call sites of every loader routine outside `disc_load.c` (section 1.4) |
| `overlays.csv` | 296 | each `.c` file: routines, sector range, run banks and addresses (section 2.1) |
| `overlay_sectors.csv` | 410 | each disc sector that holds filed code: routines, run bank, run range, files (section 2.1) |
| `merges.csv` | 167 | routines the record itself says are copies, and in what words (section 3) |
| `waits.csv` | 354 | every routine whose `WAITS:` header is not "no", classified (section 4) |
| `unreachable.csv` | 459 | every `@unreachable` with its proof text (section 5) |

## What is not in the record (read first)

1. **The disc's data is not in this repository, so no list here gives a concrete sector number for a table-driven load.**
   `asm/rondo` and `src/rondo` hold code only; `tools/rondo/image.py` rebuilds track 02 from the disc's own bytes
   (`tools/rondo/image.py:2-9`), and `config/rondo/tables.csv` points into the disc by byte offset. Every load the game makes
   is driven by a table that lives on the disc: the 95 scene records and their op lists, the ADPCM records, the CD track
   table, the stage tables. The record names those tables by RAM address (`src/rondo/include/ram.h`) and the code that reads
   them. Section 1 maps every load to its table and routine, and `native/rondo/tools/assets.csv` makes the extractor read the
   tables from the disc at its first run (`native/rondo/tools/extract_assets.py`). The sector numbers come out in
   `assets/manifest.csv` then, not here. The disc is not on this machine (PLAN section 1.7).
2. **The glyph codes (decision 5) are disc bytes too** (section 6). `native/rondo/tools/strings.csv` names the 11 tables of strings the game draws; the extractor reads them from the disc and packages those glyphs.
3. **The proof for decision 7 is the record's own wording**, not a byte comparison made here (section 3).
4. **No icon exists** in the repository or on this machine; `native/rondo/icon/` is empty and the build leaves the icon out.
5. **Depth of waits** is stated only where a header names the routine it waits through; 277 of 354 do not (section 4).

## 1. Disc loads

### 1.1 The mechanisms, and what each reads

The BIOS addresses in records are absolute less `TRACK_START` 0x000F32 (`src/rondo/system/disc_load.c:16`); user sector
numbers count from track 02's first user sector (`docs/rondo/HANDBOOK.md:37`). A RAM address in the kernel's first 16 KB
is disc sector 0x43 + (address - 0x4000) / 0x800 (`docs/rondo/HANDBOOK.md:58-60`); checked against two routine tags:
`@routine 0049:100 SceneCallOverlay @run 6A:7100` (`disc_load.c:850`) and `0048:643 AdpcmLoad @run 6A:6E43` (`disc_load.c:370`).

| # | Load | Routine, source | Table (RAM address, disc place by the rule above) | Entries |
|---|---|---|---|---|
| 1 | Boot loader's three blocks | `LoadBootBlocks` `src/rondo/system/boot_program.c:237`; table at $312F of sector 2 (`:241`) | record 0: 10 sectors from $43, 12 from $4D, 8 from $59, each to $8000 (`docs/rondo/HANDBOOK.md:25-34`) | 3 reads, 30 sectors |
| 2 | Old-card program | `BootStart` `boot_program.c:141`; `boot_program_02b1.c:30`; `old_card.c:211` | 20 sectors from $23 (and 8 from $03 in the 02B1 build) | dropped: the native game is always the 3.0 path (PLAN section 3) |
| 3 | The card's own reads | `HANDBOOK.md:79` | sectors 0 and 1 (warning text, boot block) | the card's, not the game's |
| 4 | Scene scripts | `LoadSceneScript` `disc_load.c:1064`; `SceneReadSectors` `:1035`; op loop `scene_ops` `:982`, `scene_read` `:943` | `SceneRecords` $74D1 (sector 0x49, offset 0x4D1), 95 records of 5 bytes: a 24-bit disc address and a list pointer (`ram.h:819`; `vram_update_census.c:52` for the 95); destinations `SceneReadDestinations` $70F8 (`ram.h:384`), indexed by op, used for ops 1 to 3 ($8000, $9000, $9400) by all 95 scenes (first extractor run's manifest, 756, 4 and 4 reads); `StageTrack` begins at $7115 | per scene: its op list. Op 0 maps 3 banks (4 bytes); 1 to $7F read `count` sectors from the record's address + offset to the op's destination (3 bytes); $80, $81, $82, $83 call the scene overlay or copy $1400 bytes of tiles (1 byte); $C0 jumps; any other op ends (`disc_load.c:982-1032`) |
| 5 | Stage scenes | `StageLoad` `src/rondo/system/stage_load.c:176` | `StageScenes` $74B1 (17 bytes), `StageScenesSecret` $74C2 (15); the first scene is the byte + the character, the second the byte + 2 (`stage_load.c:204-238`; `ram.h:820-821`) | 17 stages and 15 secret stages |
| 6 | Character scene | `stage_load.c:225` | `zCharacter` is the scene number | 1 per character |
| 7 | ADPCM loaded into the unit | `AdpcmLoad` `disc_load.c:370`; sound by `StageAdpcm` $7230 (17) and `StageAdpcmSecret` $7241 (15) + the character (`stage_load.c:251-255`) | `AdpcmRecords` $7135, 4 bytes each: a 24-bit address, a sector count (`ram.h:817`); at most 54 (to the next table at $720D) | extractor reads and skips records that name no sector on track 02, and says how many |
| 8 | ADPCM, fixed | `AdpcmLoadFixed` `disc_load.c:442`; caller `src/rondo/system/game_mode.c:212` | constant: address 0x10AB + 0x20 sectors, 0x20 sectors (`disc_load.c:23-24`), i.e. track 02 sectors 0x199 to 0x1B8 | 1 |
| 9 | ADPCM played from the disc | `AdpcmPlayFromDisc` `disc_load.c:492`; callers `menu/scene_engine.c:344`, `menu/scene_engine_b.c:381`, `menu/attract.c:527`, `system/vectors.c:1046` | `AdpcmStreamRecords` $720D, 5 bytes: a 24-bit address, then `_AL`, `_AH` (a count, low first, by the card's `ad_cplay`, `cards/super-3.0-j/src/adpcm.c:790`); 7 records: the table ends where `StageAdpcm` begins at $7230 (`config/rondo/symbols.csv`), 35 bytes. An earlier version of this file bounded it at $7250 (13 records), so six of the 13 were `StageAdpcm` and `StageAdpcmSecret`; the disc bytes show the seven (`dd` of $720D, 65 bytes: seven addresses on track 02, then stage tables) | rate in `_DH` = 0x0E (`disc_load.c:25`) |
| 10 | CD audio | `CdPlayOnce` `disc_load.c:714` (mode $42), `CdPlayRepeat` `:753` ($41), `CdPlayAgain` `:733`, `CdSearchTrack` `:771`; `play_track` `:646` | `CdTrackTable` $7250, 6 bytes: start and end as minutes, seconds, frames (BCD, the card's `cd_address.c`), 20 entries (to $72C8, `ram.h:770,385`) | 20 = the 20 CD-DA tracks of the disc (tracks 01, 03 to 21, `docs/rondo/HANDBOOK.md:8-9`) |
| 11 | Stage CD track | `stage_load.c:260-262` | `StageTrack` $7115 (17), `StageTrackSecret` $7126 (15) | |
| 12 | Backup memory | `BackupRead` `disc_load.c:32`, `BackupWrite` `:71`, `BackupFormat` `:131`, `BackupFailed` `:163`; 16 `bm_*` mentions | file name at $6C9A, 0x90 bytes at $7D00 | one file |
| 13 | IPL (information block) | `IplStart` `src/rondo/system/ipl.c:~230`: three graphics reads, ADPCM, the program | the disc's sector 0 information block at $3000, read by the card | the card's loader for the 3.0 path's first reads; the C is the original's, not a game load |

Counts the record gives of the reads the game can make: 95 scene records and their op lists, the boot's three reads, the
card's reads of sectors 0 to 2, the old-card program's 20 sectors from $23, five reads from constants (sectors 0 to 3 and
$23), `LoadSceneScript` for each A, `SceneReadSectors` entered only from the op loop at $7001, and the ADPCM loads
(`src/rondo/system/vram_update_census.c:52-56`).

### 1.2 What `assets.csv` holds

`native/rondo/tools/assets.csv` has 10 rows (the adpcm_stream row now 7 records, the scene destinations 4): the three boot blocks (`sectors`), the fixed ADPCM (`sectors`), the scene
destinations (`reads`), scenes, ADPCM, stream, CD tracks, and the stage tables. The extractor gives each read a file named
by its sector and count (`data/sNNNNN_CC.bin`), ADPCM sounds by number, CD tracks by track, and writes them in
`manifest.csv` with the scene and op each came from. The names of the pieces by their use (a scene's overlay, a stage's
tiles) come from `stages.csv` and the manifest; a game's `data/` module looks them up there.

### 1.3 Open about the loads

- The ADPCM table's 54 and the stream table's 7 are the room the tables have before the next symbol
  (`config/rondo/symbols.csv:826-828`), not counts the record states. All 54 and all 7 name sectors on track 02 (the first
  extractor run). The extractor now refuses a record that names none, so no record is skipped.
- Whether the tables are static (`CdTrackTable` and the rest are read from the resident kernel's disc bytes, as the record
  reads them; nothing in the record writes them). Not checked here: a write to $72xx would show in a search for the address.
- The mode of `ad_cplay`'s count: the card's header says "_AL, _AH, _BL sectors (low first)" and the loader sets `_BL` 0.

### 1.4 Call sites

`load_calls.csv` lists each call of `AdpcmLoad` (10 sites), `AdpcmLoadFixed` (1), `AdpcmPlayFromDisc` (4),
`LoadSceneScript` (22), `CdPlayOnce` (6), `CdPlayRepeat` (4), `CdPlayAgain` (15), `CdSearchTrack` (1), `StageEnter` (6),
`StageLoad` (3), `BackupRead` (5), `BackupWrite` (5), `BackupFormat` (1), outside `disc_load.c`. The scene numbers named in
C: `SCENE_COMMON` 5, `SCENE_MENU_A` 4, `SCENE_MENU_B` 6, `ADPCM_MENU` 0x24, `SCENE_SCREENS_A/B/C` 7, 8, 9, `SCENE_ENDING_A/B`
0x5C, 0x5D, `SCENE_BOSS` 0x5E, `ADPCM_BOSS` 0x22, `SCENE_CLEAR` 0x58 (`src/rondo/system/game_mode.c:18-21`). CD tracks named
in C: 0x03 (`object/calls_b13.c:389`), 0x05 (`calls_b18.c:195`), 0x0E (`menu/file_menu.c:409`). Others are passed in
registers set by the assembly the C stands for, or come from tables.

## 2. Overlays

### 2.1 What is where

- `overlays.csv`: 296 of the 300 `.c` files hold filed routines (7,553 `@routine` tags), each with its first and last disc
  sector, the number of distinct sectors, the run banks and the run range. The 4 without tags (`object/richter_exits.c`, `menu/scene_engine.c`, `menu/scene_engine_b.c`, `system/stage_copies.c`) hold only calls through other routines.
- `overlay_sectors.csv`: 410 distinct sectors hold filed code. By run bank: $6B 142, $70 94, $71 49, $6C 46, $6F 29, $74 12,
  $6E 8, $6D 8, $69 4, $6A 3, $F8 2 (a few sectors run under two). Bank $6B at $8000 is the stage overlay and the scene
  overlay (`system/stage_census.c:2-5`, `stage_b_census.c:2`); $6C at $8000 the ending's effect overlay
  (`menu/effect_slots_census.c:2-4`); $6F at $A000 the stage camera and column code (`system/stage_camera.c:2`); $70 and $71
  the stage objects at $A000 to $FFFF; $74 to $76 the sound driver (`audio/sound_driver.c`, banks of its own); $69 and $6A the
  resident kernel at $4000 to $7FFF; $F8 the boot at $3000.
- Banks are `zRamBaseBank` ($68) plus the number: MPR4 to MPR6 are set by scene op 0 (`disc_load.c:1000`), and
  `MapOverlayBanks5And6` / `MapOverlayBank7` (`object/player_leaves.c:360,332`) map banks 5 to 7 for the stage overlay.
- Which scene maps which banks is in the scene records' op 0 and the reads that follow, all on the disc, so it comes out of
  the extractor's manifest. The record says: every scene record that loads one of 21 overlays reads sector B + $44 for 12
  sectors to $8000 under MPR4 7, after an op reading B + $38 into bank 7's first three sectors (`system/layer_columns.c:278-280`).

### 2.2 Entry vectors and calling routines

- `src/rondo/system/overlay_vectors.c` (137 lines): the jump tables at the start of each overlay (`StageVec8000_050D`
  and the rest, `:12-137`). Each is one JMP; the target is "that overlay's own routine", so the C goes by `run_routine`
  (`:1-6`). Native: a stage's table of function pointers, chosen once per stage.
- `src/rondo/object/calls_b.c` and `calls_b2.c` to `calls_b49.c`: 49 files, 977 `@routine` tags, 40,859 lines in all. "Small
  routines of stages $09 to $10 and the secret stages that call the kernel or the routine their overlay holds"
  (`object/calls_b.c:2-3`). No more is stated; the files are not split by stage.
- `src/rondo/menu/scene_copies.c` and `front_end_copies.c`: the scene overlays' copies of script commands and object helpers
  (`scene_copies.c:2-3`); byte copies filed at their own places so their assembly is assembled there (`front_end_copies.c:2-3`).

### 2.3 The repeated stage overlays

- Stage overlay groups: the 024F group (11 overlays) and the 05BF group (13) hold the same blends at $9151, $9181 and $91AC
  (`system/stage_copies.c:2-4`); the VRAM masks and bank mapping are $312 apart. Disc: of 739 sectors that call the kernel's
  jump table, 605 are distinct (`docs/rondo/HANDBOOK.md:65-67`).
- The 17 stage overlays' `RunObjects` are "the same code" as the original (`object/object_loop.c:303-655`, in
  section 3).
- Each overlay carries its own `ScoreForKind`, `DropItemWhenHit`, `PlayHitSound` with its own table
  (`object/hit_copies.c:2-4`, 47 routines).
- The camera and scroll setup of the programs at 10C5 and 12D5 are CameraStep and the setup routines with their module
  moved $390 and $389 (`system/stage_camera_copies.c:2-3`, 101 routines).

## 3. Routines proven the same: the merge list (decision 7)

`merges.csv` lists the 167 routines whose own `WHAT IT DOES` text says they are a copy (by the words "copy of", "'s
copy", "its copy", "same code as", "same bytes as", "duplicate of"). **It is the record's claim, not a proof made
here**: the writer of a unit merges a group only on the record's evidence. 21 rows say "same code" or "same bytes"; 146 say
"copy", with the module or table the copy differs by.

| Group | Source | Rows | Wording |
|---|---|---:|---|
| `RunObjects` in 17 stage overlays (sectors 07D9, 0889, 0A99, 0B49, 0CA9, 0D59, 0E09, 0EB9, 0F69, 1019, 10C9, 1179, 12D9, 13F9, 1619, 16C9, 18D9) | `src/rondo/object/object_loop.c:303-655` | 17 | "the same code" |
| Camera and scroll setup, programs 10C5 and 12D5 | `src/rondo/system/stage_camera_copies.c` | 101 | the original's body told how far the module moved: one function with an offset |
| `ScoreForKind`, `DropItemWhenHit`, `PlayHitSound` per overlay | `object/hit_copies.c` | 47 | the same code as sector 0259's, each with its own table: one function taking its table |
| Layer columns, the layers | `system/layer_columns.c` (10), `system/layers.c` (11) | 21 | "the code is the same in the overlays of the stages (sector 0255 and its copies); each overlay has its own block tables" (`layer_columns.c:2-5`) |
| Dispatch and pickups | `object/object_dispatch.c` (10), `pickup_b.c` (3) | 13 | copies |
| Scene script commands | `menu/scene_copies.c`, `menu/file_select.c:2646,2671`, `menu/ending.c:2352` | | "the overlay's copy of ClearScriptSlot / ScriptPlaceObject" |
| Ending effect versions | `menu/list_channels_census.c`, `menu/effect_slots_census.c`, `system/vram_update_census.c` | | "the same code in every version but for the table of kind 3's lists"; `AddToListWord` "the same bytes in every version as 00C5" (`menu/list_channels_census.c:2-6`); `vram_update_census.c:2-5` "byte for byte the 00C5 overlay's" |
| Stage start and frame in nine census copies of the overlay | `system/stage_census.c:2-8` | | "024E's routine with other operands: the same bodies run with this copy's layout" |

Where a copy differs by a table or a module offset, the merged function takes the table or offset as a parameter; the
verifier's recordings compare the result.

## 4. Routines that wait

354 routines have a `WAITS:` header that is not "no" (7,426 headers, 7,072 "no"; `awk` over `src/rondo`), listed in
`waits.csv` with source line, class and chain depth:

| Class | Count | Meaning |
|---|---:|---|
| root-vblank | 26 | waits on the vertical blank (`ResetGameState` and the like) |
| root-drive | 30 | waits on the drive (`cd_pause`, the loads) |
| root-adpcm | 5 | waits on the ADPCM unit (`ad_read`, `ad_stat`) |
| via-named | 16 | "as X" or "through X" where X is itself in the list; depth 1 to 4 |
| via-unnamed | 187 | "where its calls wait", "it can wait where a handler's code does" (58), "as the step": the header does not name the routine |
| via-card/other | 67 | wait through a card call or a held or conditional wait |
| other | 23 | e.g. `MariaHurtHeldLanding` "held, never ends" (`object/maria_hurt.c:790-866`), `BackupFailed` "for ever" (`system/disc_load.c:163`) |

Depth: 40 have depth 0 (roots), 20 depth 1, 15 depth 2, 2 depth 3, and **277 are unresolved**: the header gives no callee, so
the depth comes from the call graph, which the writer of each unit reads. The densest files: `stage_programs_census.c` 64,
`stage_c_census.c` 26, `stage_scroll.c` 23, `stage_objects.c` 23, `stage_b_census.c` 23, scenes 0C, 02 and 0E 19, 19 and 18,
`stage_start_b.c` 16, `disc_load.c` 12.

**113 of the 354 are in files whose overlays no read can load** (section 5), so 241 are live by the headers. Not every one
in those files is tagged `@unreachable` (section 5).

## 5. Unreachable code

459 `@unreachable` tags (the PLAN's 460 counts a sentence in `system/old_card.c:9` that says its C "is not marked
@unreachable"), all in 6 files, each with its proof in the tag's text (`unreachable.csv`, column `proof`):

| File | Tags | Routines in file | What the proof says |
|---|---:|---:|---|
| `system/stage_c_census.c` | 146 | 163 | overlay at sectors 03CD to 03D0, no read loads it; 134D, 14DD, 154D, 15BD, 162D and 177D hold the same bytes (`:2-3`) |
| `system/stage_b_census.c` | 134 | 134 | overlay at 152D to 1530, another build of 024D (`:2-4`) |
| `menu/effect_slots_census.c` | 111 | 152 | the ending's palette effects at 0441, 0651 and 1231 (`:2-4`) |
| `system/stage_census.c` | 54 | 54 | the nine copies of the stage overlay: 026E, 031E, 043E, 064E, 10DE, 122E, 1A2E, 1B8E, 1CEE (`:2-5`) |
| `system/vram_update_census.c` | 7 | 7 | 15 bytes at $8142, ending-overlay versions 0441, 0651, 1231, 1A31, 1B91, 25F7 (`:2-5`) |
| `menu/list_channels_census.c` | 7 | 33 | the list channels' versions, same sectors (`:2-6`) |

The proof text each tag carries is the same chain: "no read the game makes loads disc sector S, so these bytes are never
in memory. Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the five
constant `cd_read` calls; `LoadSceneScript` for every value of A (the records past scene $5E name no sector); `SceneReadSectors`
entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot run" (`system/vram_update_census.c:47-56`,
`menu/list_channels_census.c:345-356`). The C of these is optimistic and marked (census ruling).

Files whose headers say the same but whose routines carry no tag: `system/stage_programs_census.c` (250 routines, 0 tags, "the
stage programs no read the game makes loads", sectors 026D, 031D, 043D, 064D, 10DD, 122D, 1A2D, 1B8D, 1CED, `:2-3`);
the rest of `effect_slots_census.c` (41), `list_channels_census.c` (26), `stage_c_census.c` (17). **These 334 need the same
decision as the tagged ones** (listed dead with proof, PLAN section 8.5); the header is the proof reference, not a per-routine
tag. The old-card path: `system/old_card.c:9` says its C is "filed, not certified" and not marked `@unreachable`; the native game
drops it (PLAN section 3).

## 6. Modules the game needs

- **`npce_songs`: no.** Nothing in `src/rondo` calls `vec_psg_*` or the card's `$E0D8` `psg_bios` entry: the 21 distinct `vec_*`
  names in the C are `cd_fade`, `ad_stop`, `ad_stat`, `cd_pause`, `ex_getfnt`, `ad_read`, `ma_mul8u`, `ex_scrsiz`, `cd_play`,
  `ex_joysns`, `ex_getver`, `cd_stat`, `cd_search`, `cd_read`, `bm_write`, `bm_read`, `bm_free`, `bm_delete`, `ad_trans`,
  `ad_play`, `ad_cplay`, and a search for `psg_` in code finds none; `$E0D8` appears in no source or asm. The game's
  sound driver is its own (`src/rondo/audio/sound_driver.c`, 76 routines), so it becomes the music code (PLAN section 3).
- **`npce_canvas`: no.** No `grp_*` and no `$E0DB` (`grp_bios`) anywhere in `src/rondo` and `asm/rondo`.
- **`npce_font`: yes** (decision 5).
- Card entries called by absolute address outside these names are the old-card program's and the IPL's
  (`system/old_card.c:45-59`, `system/ipl.c:29`): `ex_vsync`, `ex_dspoff`, `ex_setwrt` and the like, all in the dropped path.

### The glyphs the text uses

`ex_getfnt` is called in 5 files, 8 mentions; the code reaching it is Shift-JIS from strings in disc data:

| Where | Size | The strings |
|---|---|---|
| `menu/glyph_reveal.c:90` (`GlyphRevealNext`) | 12 dots (`_DH` 1, `:84`) | `GLYPH_STRINGS` $A230, a table by the object's `work_d`: its place, then codes high byte first (`:20`) |
| `menu/glyph_text.c:135` (`get_glyph`, `DrawGlyphPair`) | 12 dots (`_DH` 1, `:133`) | the string at `zTemp00-01`; codes with high byte $9C (and $9CC9, $9C72, $E081) come from tables at $8620, $8600, $8640, $85E0 instead, so the card's font is not asked for them (`:100-140`, `:190-220`); a zero second byte leaves it blank |
| `menu/scene_text_c.c:290,304,926` (`SceneTextDrawGlyphAt`, `Scene58TextWrite`) | 16 dots (`_DH` 0, `:304`) | the line pointed to by a scene's text object; a code $E0.. is a blank glyph (`:301`) |
| `object/stage05_objects_a.c:384` (`WriteBannerGlyph093A`) | 12 dots (`_DH` 1, `:380`) | the pair at `zTemp00-01`, the stage banner |
| `object/calls_b49.c:52` (`get_font_shim`) | not set there (`_DH` is the caller's) | called from a stage's overlay |

The strings are in overlays read from the disc. `native/rondo/tools/strings.csv` (11 rows) names each table by the tag and
`@run` address of a routine of its overlay, so a RAM address in it is sector x 0x800 + offset + address - run on track 02 (the
rule `overlay_vectors.c:1-6` and the tags give; each table's first pointer was checked by reading the disc: the table ends where
the first string begins):

| Table | Pointers | Format | Dots |
|---|---:|---|---|
| `GLYPH_STRINGS` $A230, sector 0xDD | 29 | place byte, code pairs, zero (`menu/glyph_reveal.c:20`) | 12 |
| `STAGE_SELECT_TEXTS` $82D5, sector 0xC1 | 23 | `DrawGlyphText`: 4 header bytes, code pairs, zero (`menu/glyph_text.c:262-290`) | 12 |
| `MARK_TEXTS` $AA7B, sector 0xDE | 13 (a string at $AA95 follows the table and no pointer names it; the first pointer is $AAB6) | as above | 12 |
| `MENU_MESSAGES` $BD6D, sector 0xE0 | 4 | as above | 12 |
| `MAP_NAMES` $B23A, `MAP_TEXTS_A` $B365, `MAP_TEXTS_B` $B4F8, sector 0xDF | 13 each | as above | 12 |
| Scene $58 lines $89E2, sector 0x267B; scene $5A lines $88F4, sector 0x2703 | 80 each | place, attribute (bit 7: drawn from patterns, not the font), code pairs, zero; high byte $E0 is blank | 16 |
| Banners $AFC3 (sector 0x93A) and $DA19 (sector 0xECC) | 2 and 4 | code pairs, zero (`object/stage05_objects_a.c:269-325`, `object/stage_loose_s_c.c:1019-1110`) | 12 |

`DrawGlyphPair` takes a pair's first glyph from its own tables when the high byte is $9C, and the second for $9CC9, $9C72 and
$E081 (`menu/glyph_text.c:193-221`), so those are not font codes. The extractor turns the codes into the packaged fonts by
the card's own rules (`nativepce/cards/super-3.0-j/src/font.c`, `sjis_to_font_index` and `ex_getfnt`): glyph index from the
Shift-JIS code and `FontRowStarts` ($F27E, card image offset 0x127E), 16-dot glyph at 0x10000 + 32 x index (bank 8), 12-dot at
0x30000 + 18 x index (bank 24, expanded to 32 bytes), and writes `font/codes.csv` with where each code is first seen.
**Codes the card refuses.** `banner_093a` string 1 (at $AFE8, ends at its zero, 12 pairs on, in the overlay of sector 0x93A, the table's second pointer) holds, after
its text and a blank $8140, the pairs $0909, $0920, $8140 and $8140 (an earlier version of this paragraph named $131F and $77BE too: they were raw bytes of the next sector read across the 2,352-byte frame, not user data); `BannerSpelledOut093A` (`object/stage05_objects_a.c:301-325`)
stops only at a zero first byte, so it asks `ex_getfnt` for them, and the card's rules refuse them (`sjis_to_font_index`, first byte
less $81 not below $6F: `cards/super-3.0-j/src/font.c`). The extractor lists such codes in `font/codes.csv` with status `refused`
and gives them no glyph; `npce_font_glyph` then answers 0 as `ex_getfnt` answered A 1. What the original drew for them (the
glyph buffer left as it was) is the stage-5 comparison's to settle; it may be a quirk of the original's data, not a misreading.

**Not covered:** text drawn by code the record does not file, or strings reached by a table this inventory did not find. The
`ex_getfnt` callers above are the five the record has (`grep ex_getfnt`); a glyph the game draws that is in none of these tables
would show as a missing glyph in the stage-5 comparison, and goes into `tools/glyphs.csv` (`code,size`) then.

## 7. What the plan said and what was found

No conflict with a decision or the architecture was found. Three things the plan leaves to be settled:

1. Stage 0's extractor and stage 1's sector map need the disc for their data (this file's first section); the extractor
   is written against the formats the record shows, and its first run (the verifier's, when the disc is here) is the
   first test of it.
2. `CMakeLists.txt` leaves out the icon while `icon/icon.png` is absent (no suitable source exists; no art was made).
3. Decision 7's merge proof (section 3) is as good as the record's wording until a comparison of the assembly bodies is run.
