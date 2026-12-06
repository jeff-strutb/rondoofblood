# Native lists: the stage list channels' data against the native rooms

Generator: `tools/snes/native/lists.py`, run by `tools/snes/native/rooms.py` (output in `build/snes/native/rooms/`). Engine: `snes/engine/vlist_run.s` (to be wired).
Original: asm/rondo/system/list_channels.s (RunListChannel: kinds 1/2/3), vram_update.s (VramListFromIndex), object/stream.s (StreamFullWalk, StreamStartListKind2/3),
system/stage_census.s SetUpStageObjects, stage_tables StartStageLists.

## 1. A room's start state (changes rooms.py: every room was built from the section's start list alone)
The original enters a room with: channel 0 = the section's list (StartStageLists, StageListsByStep[step]); SetUpStageObjects takes the entry's 4-byte record
(stream pointer, LevelAxis, clear flags) and StreamFullWalk runs the stream records at positions scroll - $40 .. scroll + $140 on the level's axis (a forward walk of
$141, a backward walk of $41; a record runs where its position equals the walk's) with LevelFullWalk up, so handler 2 records (StreamStartListKind2) start their list
on their channel (the last start on a channel wins); the frame's FrameRunListChannels then runs channels 7 down to 0. `lists.StepLists` builds exactly that video memory;
`rooms.Stage.view(step, entry)` uses it. Example: stage 04 entries 12-14 start list $87 on channel 4 (627 tiles), entries 8-9 $83, entry 10 $85.

## 2. What a room's lists may rewrite in play
- Copy lists (kind 3): every copy list of the overlay whose source words the room's start state holds (as vlist_build).
- VRAM lists: every list of the overlay's tables, less: a section's own start list (unless a sequence names it), a list only stream handler-2 records start (it runs at
  a room's entry only: part of that room's start state), list $6C (the continue screen's picture: scenepic's ScenePicList; the room is loaded again after it).
- A background tile one of them rewrites (`StageLists.listed`) gets, in every room, a slot of its own per (palette, tile) word, no flip sharing, after the effect tiles;
  every index its written patterns draw joins the stage's colour layout (rooms.py `anim_entries`). The words they write to the map join the rooms' words (`map_words`).

## 3. Data
Room record (rooms.py, now 30 bytes): + `RN_LISTS` 27 ptr3 to `RoLs_SS_C_step_ENTRY`: byte ncopy, byte nvram, ncopy x ptr3 (copy list n's program, 0 none),
nvram x (byte VRAM list number, ptr3 program).
Program ops: `$00 n` HOLD | `$01` word VRAM word address (slot * 32), word offset in the tile unit, word length (64), byte tile unit (LsTileTab) LOAD |
`$02` RESTART | `$04` word cell, byte count, count x (word SNES map word, word original word) MAPN (RoomMapPut: shadow + TerrainMap) | `$80` END.
Units: programs `LsDNNN` (FIXED, <= 30,000 bytes), tiles `LsTNNN` (PAGED, 32 KB, each 64-byte tile once in the pool). top.inc: `LsTileTab` (ptr3 per tile unit),
`ListStageProf` by (stage slot, character) as RoomStageIndex: ptr3 sequences `LsSeq_`, ptr3 handles `LsHnd_`, ptr3 sprite mask `LsSpr_` (vlist_build's formats).

Result (all stages, both characters): 834 loads, max 640 tiles (stage 09 step 1 entry 3: the known split, fits), MSU 103 units, list programs 184,563 bytes.

## 4. Which rooms carry a play list (lists.py `ObjectOwners`, 2026-12-03)
Every list a stage starts in play goes through the kernel's vectors ($400C, $400F; $403C for copy lists): asm/rondo/system/channels.s is the only writer of ListChannelList/Kind and
no object code calls VramListRun/VramListFromIndex. lists.py reads every call site (banks $6B stage, $6D/$6E player, $70/$71 objects) with tools/rondo/huc.py and runs the
instructions before it on sets of values (`value_set`: immediates, OBJ_START_ARG through AND/LSR/ORA/ADC, tables indexed by a bounded register).
- Lists below $80 are never pruned (none rewrites a stage background tile in play, measured: only 06 $84 $85, 0E $85-$8C, 83 $AF-$BD do, all 3 stages).
- Object sites: RunObjects' kind table (bank $70 at the DispatchByKind regex; the kind byte is doubled by an 8 bit ASL, so kind >= $81 takes the handler of kind - $80);
  the kind's reachable code (branches, JSR/JMP, indirect-jump tables) gives its sites. A kind can exist in the entries whose stream spawns it (handlers 0 and 5: byte 6 the kind,
  byte 7 OBJ_START_ARG) and in those of the kinds that spawn it by a constant (StartObjectAtPlace, a store to OBJ_KIND). A kind with list sites that no stream names is
  taken to exist in every entry. A list is charged to the entries whose objects can start it; a list nothing can start is not carried (stage 0E $89-$8C).
- Doors (StageDoorTouched, list `(OBJ_START_ARG >> 4) | $80` on channel 6, none for the high nibble 0 or $F) and gates (StageGateRise: frame + table, 0-3 steps) are read from the
  bank $6B routine with each record's argument: a door list is charged to the entries holding the door, as a play list. Results: 06 $84 entry 1, $85 entry 3; 0E $85-$88 entries 0 6 8;
  83 $AF-$BD entry 0.
- Stage/player starts (bank $6B and $6D/$6E): $65, $66, the section's start lists (the room's start state), the opening sequence's lists (table of 13 and $64/$65), the player's
  lists (below $80: writers.py). Any start the build cannot bound switches pruning off for the stage (`no_prune`).
- Set-up starts: an object whose first frame runs in SetUpStageObjects and starts a list there is part of the room's start state: stage 0A kind 70 (ChannelScriptThenClear101F,
  calls_b15.s:262: with zGameSubMode 0 it starts list $88 on channel 6): entries whose stream holds its record within scroll-$40..scroll+$140 get channel 6 = $88.
- Kind 3 (copy lists) is unchanged: section 2.

## 5. Not settled
- Unbounded object spawns: a SPAWN whose kind the code takes from a table or the arg of a non-record owner is not followed (stage 06: $A247 $A2FA $A34F ...; the lists are
  `ObjectOwners.unresolved_spawns`). A kind with list sites that no stream names is put everywhere, but a stream-named kind spawned by such an object in an entry whose stream
  does not name it is missed.
- Event flags: a handler-2 record whose event already happened is skipped by the original (RunStreamRecord); the build assumes none happened.
- Door transitions: the door list runs in the room with the door; the VRAM it leaves is carried into the next room by the original (pattern memory is not cleared by
  ClearScreenState). The next room's start state here is its own start list only. Stage 06 step 0: list $84 rewrites 176 tiles, 104 of them drawn by entries 3 4 6's rooms.
  Whether the next room's pictures need them is not settled (it needs the original run through a door).
- Player starts are assumed to name lists below $80 (writers.py), not read further.

## 6. Site images (the words the game's objects write into the map themselves; built 2026-12-05, bg_map_site.s, lists.py `site_spec` / `site_image`)
The room's list record ends with one more ptr3 (after ncopy copy programs and nvram (number, program) entries): the site image, or 0. The image is a unit of its own,
`out[("s", 0)]` of `programs()`: word length, then word NT (= 13 site ids), NT x word offset (0 none), tables of word count + words.
- "pairs" tables hold (SNES map word, collision word = the original's word) per original word, ended by the pair $FFFF,$FFFF where the routine reads a sequence; "pointers"
  tables (column draws) hold the index of a sequence's first pair for each column.
- Ids (bg_map.inc SITE_*): 0 BLOCK (block set: BlockDrawTiles0D53, words $01CF $017E), 1-8 the ripple floor's column draws (COLDN/COLUP/COLDNB/COLUPB, pointers + data),
  9 COLTILE (DrawColumnWhenReady161E's 20 words), 10 HIT (HitCountdown...: $0111), 11 SOUND ($518F twice at frame 24), 12 SWING (two strips of 16).
- A stage has a site when its memory holds the bytes the routine reads (`_SITE_BYTES`, compared with the reference stage of the @disc line: stage 8 block, 9 column,
  0E coltile + hit, 4 swing, 17 / 86 sound). Measured with `site_spec`: stage 8 {BLOCK 2 words}, 9 {4 pointer tables 23/23/20/20 + data 36/39/41/44 words}, 0E {COLTILE 20,
  HIT 1}, 4 {SWING 32}, 17 and 86 {SOUND 1}. The words join the stage's room tile sets (`map_words`): no word without a slot (`site_word_without_slot` never counted).
- Run time (SiteEnsure): the image is copied to SITE_IMG ($41:B000) when RoomRecPtr changes (key at SITE_KEYV $40:7100, magic $5A5A at +4, because battery RAM comes up
  with whatever it held). Routines look up by plain indexes (column number, block argument); RoomMapPut(SNES word, cell, collision word) writes the shadow and TerrainMap.
- Result: list programs 197,794 bytes (was 184,563), max 640 tiles per room (rooms.py built without a tile-limit failure).
