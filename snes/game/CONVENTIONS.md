# Converting a file: the rules (every converter reads this, WORDS.txt, huc.inc and the original source)

Never edit a shared file: snes/game/state.map, map.d/*.map, WORDS.txt, huc.inc, call.inc, tools/snes/*. A converter writes
`snes/game/<file>.s` (and `snes/game/hw/<file>.txt`) and nothing else. Name the file after the original's (`object/camera.s` -> `camera.s`;
if taken, `<dir>_<name>.s`). Build: `python3 tools/snes/build.py --game` (links at any time; see Build). Nothing is run or proved.

## 1. Memory (decided once; snes/game/state.map + map.d/*.map, read through `.include "state.inc"`)
- Every name of asm/rondo/include/ram.inc in base RAM ($2000-$3FFF) is in state.inc, once. Zero page -> direct page: `lda <zTemp00` (D = $3000,
  the zero-page address is the offset). Other bytes: absolute (`lda OBJ_KIND,x`): the object table and state are in internal RAM $3100-$36FF and
  the BW-RAM window $6100-$7FFF, all reachable with any data bank. A name with `+n` or an array read past its end behaves as in the original.
- A pair NameLo/NameHi (and ArrayLo/ArrayHi) is ONE word, listed in WORDS.txt (new name, the two originals, element count). Never write the
  old names (they do not exist in state.inc). Access: `rep #$20 / .a16 / lda OBJ_X,y / sep #$20 / .a8`, Y = 2 * the element (the slot doubled).
  Zero-page pairs are NOT merged: they are adjacent bytes; a 16-bit access `lda <zTemp00` in `rep #$20` reads them as the original's word.
- Names mapped `none` (zSoundBusy, zVdcReg, SavedMpr*, zBios*, SoundCommandIn..., 19 names: video-chip/BIOS/sound-driver internals) have no
  address: a routine that uses them is hardware (section 4).
- RAM outside base RAM is in snes/game/map.d/outside.map (SaveWorkArea = $7D00-$7FFF of bank $6A, StageVramCopy, RichterKind8Path,
  Stage08PointBuffer): BW-RAM banks $42-$43, 24-bit: `lda f:SaveBuffer,x`. Every other PC Engine RAM bank holds loaded code and data (tables:
  section 2). A name you need that state.inc lacks is a missing line: stop and report it; do not invent an address.
- Original bytes in the stack page ($2100-$21FF) are not state.

## 2. Tables from the disc, and pointers (one rule)
- A constant table is read at build time by a comment line in YOUR file; the build makes `<stem>_disc.inc` and appends it to your segment:
  `; @disc bytes NAME BB:AAAA LEN [fmt=F] [map=8000:6B,A000:6D,C000:6E] [at=Label:off,...] [pick=AAAA:Routine,...]`
  `; @disc words|ptrs|code|rets NAME BB:AAAA COUNT`; `; @disc load stage S [C]` / `load scene N ...` picks the image the lines below read
  (default stage 0, character 0). BB:AAAA is the PC Engine RAM bank and logical address (what `@run` lines use; the 8 KB bank $6D at $A000,
  $6E at $C000, ...). fmt letters, repeated over LEN: b byte, w raw 16-bit value, p pointer to data, c routine address, r routine address - 1.
- Tables are LOCAL labels of your file (never `.export`ed, never imported from another file): the file that reads a table declares it, so two
  files reading the same table both declare it. (Files pinned `@bank core`, the first 58, still import their tables; leave that as it is.)
- THE POINTER RULE. An original 16-bit address stored in data or RAM is a native 16-bit address in the bank of the file that holds the data
  and dereferences it (the data bank equals the code bank, section 3). In a table it is written by the build: `p` -> `.addr Region+offset`
  of a `@disc` table of the SAME file that covers the address (an uncovered address stops the build and names it: add the table); `c` -> the
  routine's name, `.addr Name` if your file defines `Name:`, else `.addr NEAR_Name` (a stub the build makes; section 3); `r` as `c` with `-1`
  (the RTS dispatch: push the word, `rts`). A routine address with no routine starting there: put `; @entry Label BB:AAAA` above the label
  in the converted routine; two overlays' routines at one address: `pick=AAAA:Name`. In RAM a pointer word holds the native address and the
  pointed data must be in the dereferencing file; a pointer that must reach another file's data is not decided: stop and report it.
- Example 1 (data pointers). The disc's 51-word animation table at 6D:BC1B points into the lists at 6D:BC81 (525 bytes). The old
  gamedata.py wrote `.addr RichterAnimationData + $074`; now two lines write the same:
  `; @disc ptrs RichterAnimationLists 6D:BC1B 51` and `; @disc bytes RichterAnimationData 6D:BC81 525`.
- Example 2 (routine tables). Richter's 13 state handlers are the words at 6D:A27E: `; @disc code PlayerStateHandlers 6D:A27E 13` writes
  `.addr NEAR_RichterStateStand, NEAR_RichterStateWalk, ...` (each is another file's routine; richter_state.s writes the same by hand);
  `rets` writes the same less one for the `pha ... rts` dispatch (snes/game/object_dispatch.s's KindHandlerJump).
- CROSS-FILE POINTERS. `; @db caller` on the comment lines above a routine's label: its `Name__L` entry does not switch the data bank, so its
  `(zp),y` / indexed reads through a pointer the caller handed over (registers, zero page, fields the caller's file wrote) read the caller's
  bank; it reaches its own tables with `f:` and RAM as usual. A pointer stored in RAM and dereferenced later from another file (script slots,
  list channels, level stream, animation lists) has a parallel byte array `<PointerName>Bank` (same count): the storing routine (`@db caller`)
  does `phb / pla / sta <Name>Bank,x`; the dereferencing routine sets DB from it around the read (`phb`/`plb` in these engine routines only).
  Pre-placed: ListChannelListBank[8], ScriptSlotScriptBank[12], LevelStreamBank. A Bank name or any name state.inc lacks: write
  `MISSING STATE: Name[count]` in snes/game/hw/<file>.txt (the full --game stops and lists them; tools/snes/logic/pointerbanks.py places them).
- Test one file only: `python3 tools/snes/build.py --game-one snes/game/NAME.s` (assembles into build/snes/game/one/NAME/; never run --game).

## 3. Code placement, calls, registers
- One ca65 segment per file: write `.segment "CODE"`; the build renames it `C_<file>` and puts the file's code AND its tables in one bank
  (bank k = ROM offset k * $8000; banks $00-$3F then $80-$BF, $8000-$FFFF; bank $00 is boot + `@bank core`; files are packed first-fit from
  bank $01 by size, generated linker config, nothing to edit). One file must fit in 32 KB; split larger ones (`name_a.s`, `name_b.s`).
  `; @bank NAME` (anywhere) puts every file with that NAME in one bank (use only when files share tables or near calls).
- On entry to every routine: D = $3000; DB = the bank of the routine's own file (so absolute reads of its tables and of $3000-$37FF,
  $6000-$7FFF all work: I-RAM and BW-RAM are visible in every bank $00-$3F); M = 1, X = 1 (8-bit A, X, Y). A routine that widens a register
  restores 8-bit before it returns. B (A's high byte) is free. Stack: the SA-1's, in $3700-$37FF. Routines end in `rts`.
- Calls inside your file: `jsr Name` / `jmp Name`, `rts`. To a routine of another file (converted, not converted, hardware: all the same):
  `CALL Name` (= `jsl Name__L`); the original's `JMP Name` out of your file: `JUMP Name` (CALL, then `rts`). `.import` nothing: the
  build assembles with auto-import. Every routine you `.export` gets its `Name__L` entry automatically (it sets DB to your bank,
  `jsr`s, restores the caller's DB, keeps A X Y and C V Z N D I; the flags on ENTRY are not kept: N and Z are lost). Export every routine another
  file may call, and each secondary entry label. A routine must return with M = 1, X = 1.
- Code in tables: `.addr NEAR_Name` (written by hand only in a table you write yourself); `jmp (Table,x)` and `-1`/`rts` dispatch work as before.
- Names are the original's, unique in the disassembly (773 addresses have several overlay copies, each with its own name: convert the one you
  are given, keep its name). A converted routine's header names the original bank and address.
- Hardware-only: see 4. Overlay vectors (`Vec...`, `StageVec...`) are routines like any other: convert the jump to `JUMP Target`.

## 4. The hardware boundary
- Routines that touch the video chip, colour chip, sound (PSG, driver), CD, ADPCM, timer or bank mapping (MPR, TAM, TMA) are not emulated,
  not stubbed and, when they are only that, not converted. A converted routine that calls one leaves `CALL OriginalName` and goes on.
- Per file, `snes/game/hw/<file>.txt`: one line per such name, `Name: what it does FOR THE GAME (not for the chip)`; hardware-only routines you
  skipped are listed there too, with `(not converted)`. A routine that mixes decisions with hardware is split: convert the decisions, `CALL`
  the hardware half's name. Never write to a register of the SNES from a converted routine; video/sound/loading are written fresh elsewhere.

## 5. Build and unresolved names
- `python3 tools/snes/build.py --game`: state.inc, gamedata.py's tables (for the first 58 files), the wrapper of each file, assembly with
  `ca65 -U`, a link only to find undefined names, a halting placeholder (`stp`) for each, banks packed, final link, header, checksum ->
  build/snes/rondo.sfc. Undefined names are listed in build/snes/game/unresolved.txt. No PENDING stubs: do not write any.
  A placeholder for the name you are converting disappears when your file defines it. A range error from ld65 means a `jsr`/`jmp` or `.addr`
  to a name of another file: use `CALL`/`JUMP`/`NEAR_`.

## 6. House style (see snes/game/player_input.s, object_loop.s)
- Top of file: a comment saying what the original file is, `.p816`, `.include "state.inc"`, `.include "huc.inc"` (if used), `.export` lines,
  `.segment "CODE"`, `.a8`, `.i8`. Macros shared by many files: huc.inc (below), slot.inc (doubled slot), batch1.inc; a macro only you use is yours.
- Per routine, above its label: `; @original Name BB:AAAA` (the original's `@run`), then `; WHAT IT DOES:`, `; HOW:` (one line on the
  conversion's choices), `; Entry: ... Exit: ...` (registers, flags and state read/changed, as the original's own header says them).
  Keep the original's branch structure and local labels `@name`; a routine is converted, not rewritten.
- HuC6280-only instructions come from huc.inc, one macro each: `TST_KEEP mask, addr` (TST), `BBS_KEEP`/`BBR_KEEP bit, zp, label`,
  `SMB_KEEP`/`RMB_KEEP bit, zp`, `CLA_KEEP`/`CLX_KEEP`/`CLY_KEEP`, `SXY_KEEP`. Where A or a flag is dead after it, write the plain form
  (`ldx #0`, `trb`). `SAX`/`SAY`/`CSL`/`CSH`/`ST0-2`/TAM/TMA/TII/TIA are hardware or block moves (write a loop, or `mvn`/`mvp`).
- Doubled-slot word arrays (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, every word in WORDS.txt): `SLOT2`/`YKEEP` (slot.inc, Y := 2 * X), `SLOT_Y2` (batch1.inc),
  or `txa / asl a / tay` where flags and A are dead; byte arrays take X as it is. A 16-bit access needs `rep #$20 / .a16 ... sep #$20 / .a8`.
- Flags and registers: the original's callers may test what the last instruction left. Keep N and Z as the original's last load/compare
  left them (`ora #0` after a borrowed load), keep C after `adc`/`sbc`/`cmp` chains across the 16-bit part, and the registers the original's header
  says are kept. `php/plp` around a widened section where a flag is live. `inc`/`dec` on memory exist for X-indexed only.
- Decimal mode (BCD score, hearts) is the original's `sed`/`cld`; keep the pair around the arithmetic only.
- No `jsl` or `rtl` by hand, no `phb/plb`, no `mvn` into BW-RAM bank $40+ without an `f:`. No test, proof or trace code in the file.

## 7. Integration rules (added when the files were linked: snes/game/INTEGRATION.txt)
- BANKS. No file is pinned to bank $00 any more (`; @bank core` is gone from every game file); bank $00 holds the boot and kernel only. A
  `jsr`/`jmp`/`.addr` to a name of another file is wrong whatever the file's age (it silently truncates the 24-bit address): `CALL`, `JUMP`,
  `.addr NEAR_Name`. A table another file reads is read by that file from its own copy: the tables of the prebuilt includes (richter_data.inc,
  batch1_data.inc, batch2_data.inc) are copied by the build into every file that names them (local labels; no `.import`), with the routine
  names in them turned into NEAR_ stubs.
- ROUTINES THAT DROP THEIR CALLER'S FRAME (`pla`/`pla`/`rts` to return to the caller's caller: the *AnimationWait* family, TallyWait*,
  HoldBy*, MariaCrouchChecks/GroundChecks) work only for a `jsr` of the same file. Never CALL one. A file that needs it calls the routine that
  tests (RichterAnimationRunning, MariaAnimationRunning: Z set = the wait is over) and returns itself:
  `CALL RichterAnimationRunning / beq :+ / rts / :` (the original returns to the caller's caller, which is what its own `rts` does).
- RAM OUTSIDE THE NATIVE WINDOW (state.inc names with six hex digits: BW-RAM banks $42-$43, the `xbyte` lines of outside.map). A long
  address has no `,y` form: use snes/game/xram.inc: `XB_ON` / `XB_OFF` around a loop with `.loword(Name),y`, `XLD_Y`/`XST_Y Name+k` for one
  access, `XLD_IZY zTemp04` for a read through a pointer into it (the pointers SelectBlockTables* make lead into StageBlockTiles, bank $42).
  Between XB_ON and XB_OFF the data bank is $42: no other absolute name there. N and Z are not kept across XB_OFF (the macros restore them
  for a load with ORA).
- BLOCK CLEARS. The original clears by address ranges (TAI from zeros, STZ loops over a name with a count longer than the name); the port's
  names are spread. Never loop over a name for more than its size. Write `CLEAR_ORIG_<hex address>_<count>` (e.g. CLEAR_ORIG_3E66_136): the
  build (gamegen.py clear_macros) makes the macro, one STZ run per run of native bytes of exactly those original bytes, X used.
- SAME ORIGINAL BYTES, TWO NAMES. One placement and an alias line (`NAME - alias SRC`, src `$base-RAM-address` or `Name+n`) in
  snes/game/map.d/pointerbanks.map; tools/snes/logic/pointerbanks.py holds the table (NATIVE, ALIASES). `MISSING STATE: Name[n]` still
  works for a name with no known alias; the arrays the original reads past their end are extended in fullmap.py (EXTEND).
- THE PLAYER PROGRAM'S VECTORS ($A000-$A027: PlayerProgramFrame, PlayerOvlMoved, PlayerOvlWall, ...) are routines in player_vectors.s that
  choose Richter's or Maria's by zCharacter (0 Richter); the key is the one the loader uses to load the character's overlay.
- A POINTER READ THROUGH ANOTHER FILE'S BANK. `@db caller` routines (StepObjectFrames, VecStepObjectFrames) read the caller's bank. A stored
  pointer read later by another file's routine takes its bank from a `...Bank` byte (zScriptPtrBank for zScriptPtr: attract.s's ScriptStep
  sets the data bank from it around the script and reads its own table with `f:`). A pointer into extended RAM sets the bank to $42.
- TABLE TARGETS WITH NO ROUTINE (`NoRoutine*`): the code is converted from the disc bytes into the table's file (jump_tables_b.s,
  hit_test.s, stage08_*.s); a lone RTS is a label before one `rts` (jump_tables_b.s). Entries into the middle of a routine are `@entry`
  labels named `Name_atNN` (the converter's local label) and the callers use that name.
