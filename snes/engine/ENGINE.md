# The engine: contract (read with snes/game/CONVENTIONS.md, docs/rondo/SNES_PLAN.md 3, 10, 12, 13, 16-19; names and addresses in engine.inc)
The engine is everything that touches video, loading, backup RAM, pads and the sound hooks. Converted game code (SA-1) calls its hardware routines as `CALL Name`.
No PC Engine video-chip emulation anywhere; no PC Engine VRAM address is interpreted at run time. Never edit another subsystem's files; ask for a contract change.
`python3 tools/snes/build.py --game` makes the whole cartridge (section 9): build/snes/rondo.sfc, rondo.msu, rondo-N.pcm, rondo.sym, unresolved.txt, rom_overflow.txt.

## 1. The frame
Original (asm/rondo/system/interrupt.s, FrameInterrupt), once per vblank: (a) video setup, (b) EffectStep then RunListChannels, (c) SoundFrameTick, (d) pad, (e) NextRandom,
(f) FrameModeDispatch = THE GAME FRAME, (g) WriteObjectSprites, (h) the SATB DMA. A frame that began while the last ran was dropped (LateFrame): NOT reproduced (ruling:
no slowdown; zero late frames; the build turns a late frame into the LATE halt screen, section 7).

**The SA-1 calls `Sa1GameFrame` (kernel_sa1_frame.s) once per video frame**, in this order (the original's cycle rotated so every output is shown when the original showed it;
where two notes asked for different places the original's order above decided, and the reasons are on the line):
 1 `BudgetReset` (section 5)   2 `CALL SoundFrameTick`   3 `KernelPad`   4 `CALL NextRandom`   5 `OverlaySync` (the window byte, section 8)   6 `CALL FrameModeDispatch` (the game frame)
 7 `OverlaySync` again (the dispatch may have changed mode or stage)   8 `CALL WriteObjectSprites` (obj_: fills EngOam, queues cells within EngBudgetObj)
 then `FrameTail`:
 9 `HudSync`: when a room was just loaded (BgrValid, the screen forced off: EngBlankAck) or a scene profile ended: `HudInit`, `Hud2Init`, `BgPalHudInit` (hud NEEDS 1, hud2 NEEDS 1, bg_pal NEEDS 5), once per room
10 `CALL FrameVideoSetup` (bg_raster: scroll, TM, display on/off, the raster effect as the next frame's HDMA), then `CALL BgRegionFrame` (room2_: the room's palette map of the camera's region)
11 scene profile (EngSceneKind = ENG_PROFILE_SCENE): `CALL MenuFrame` (menu NEEDS 3, scenepic NEEDS 10); stage profiles with EngHudOn: `CALL HudFrame`, `CALL Hud2Frame` (hud NEEDS 1, hud2 NEEDS 1)
    (the HUD's patches follow what the game logic of this frame wrote, so they come after it, as in the original where the draws happened inside the logic)
12 `CALL FrameEffectStep` (bg_pal: the original's first interrupt call, EffectStep; palettes)
13 the MAP share (ENG_UNITS_MAP) is added back to EngBudget; `CALL FrameRunListChannels` (bg_load/vlist: the original's RunListChannels, which draws into the map and loads tiles, so it is paid from the map's share)
14 `CALL ObjFrameTail` (obj2 NEEDS 2: the cells the lists just wrote, for the blank that follows)
15 `CALL FrameMapFlush` (bg_map NEEDS 1: after the lists, because list channels draw into the map)   16 `CALL BgfxFrame` (bgfx NEEDS 1: after the flush)
 then the kernel sets EngFrameDone. The SA-1 runs on EngFrameGo (the S-CPU's interrupt wakes it; it sleeps in `wai`). Before its first frame, `Sa1Boot` runs KernelStart and FrameTail once.
**The S-CPU's blank (Nmi, kernel_scpu_nmi.s), in this order**: 1 save, RDNMI; EngFrameDone clear -> no frame: if not EngWait/EngBulkBusy it is LATE (LATE_HALT = 1: EngHalt = 3, the SA-1's NMI is sent for its program counter; the main loop shows the screen);
send nothing but INIDISP, jump to 9. 2 OAMADD 0, DMA EngOam 544 B (when EngOamOn; boot sets it with the whole shadow hidden, Y $E0, so the first picture has no garbage sprites). 3 CGRAM: DMA each dirty palette of EngCgDirty.
4 VRAM: queues 0, 1, 2 (VQ_BG, VQ_COL, VQ_OBJ) drained, each cleared. 5 EngPpu to the ports (OBSEL from EngObsel; INIDISP last, forced blank from EngDisplayWant). 6 HDMA: channel records (channels 2-7) of EngHdmaEn, HDMAEN; set flip.
7 pad. 8 EngFrameGo = 1, CCNT bit 7 (the SA-1 runs its frame during the display). 9 outside the blank, S-CPU only: `MsuService`. The main loop (after each `wai`): EngHalt -> `HaltScreen`; bulk requests (EngBulkBusy = 1) with the screen off;
MSU fetches (EngMsuBusy = 1); `SpcService`.
Boot (kernel_boot.s): clear bank $41, hide OAM, `MsuInit`, `SpcInit` (display forced off, before the SA-1 posts anything: about 0.7 s), SA-1 released, wait for EngSa1Ready (or EngHalt), NMI on, `Main`. SA-1 NMI vector = Sa1LateProbe.

## 2. Memory: the one table (every claim; checked against the files named; none overlaps another)
The SA-1 reaches internal RAM $3000-$37FF (all the game's: direct page $3000, objects, stack $3700-$37FF) and BW-RAM banks $40-$43 (256 KB, battery backed, 24-bit `f:` addresses; the SA-1's $6000 window shows block 0 = $40:0000-$1FFF, SA1_BMAP = 0).
The S-CPU's work RAM is the kernel's only (direct page $00-$2F for the halt screen, $00-$07 for the blank, stack $1FFF). The S-CPU's $6000 window shows BW-RAM block 3 ($40:6000-$7FFF, SA1_BMAPS = 3) for the sound driver's direct page.

| BW-RAM | size | owner / use |
|---|---|---|
| $40:0000-$00FF | 256 | boot record (unused by --game; reserved) |
| $40:0100-$1FFF | 7,936 | game state window (SA-1 $6100-$7FFF; state.map; highest byte used $1F41) |
| $40:2000-$47FF | 10 KB | menu_ MenuSlotRam, 5 text slots of $800 |
| $40:4800-$4FFF | 2 KB | scenepic (SPV; in a gap of menu_'s range) |
| $40:5000-$50FF, $5100-$5CFF, $5D00-$6CFF | 256, 3 KB, 4 KB | menu_ MenuVars, MenuStage, MenuLut (MENU_RAM_END = $6D00) |
| $40:6D00-$70FF | 1,024 | PalSaveArea (768 used: SNES colours, bg_pal ColourSaveAll/ColourRestoreAll/ColourFadeSaved, menu_ ContinueFade) |
| $40:7200-$73FF | 512 | sound driver block (SND_BLOCK; ring at +$100) -- moved from $1D00, which the game state occupies |
| $40:7400-$74FF | 256 | MSU-1 player block (MSU_BLOCK) -- moved from $1F00 likewise |
| $40:8000-$BFFF | 16 KB | bg_map BGM_SET: the stage's block set (copied from rondo.msu) |
| $40:7800-$7FFF, $C000-$FFFF | 2 KB, 16 KB | MODE3 video memory mirror, granules 0, 1-8 (MODE3_NOTES.txt 6.5) |
| $40:7100-$71FF, $7500-$77FF | 1 KB | free |
| $41:0000-$00FF | 256 | kernel block (EngFrameGo ... EngHudKey, engine.inc; $00-$78 used) |
| $41:0100-$031F, $0400-$05FF, $0600-$06FF | 544, 512, 256 | EngOam, EngCgram, EngPpu + scroll + EngHdmaCh |
| $41:0800 / $1000 / $1800 | 3 x 2 KB | VRAM queues 0/1/2; $2000 EngBulk (2 KB); $2800-$3FFF ENG_STAGE (6 KB) |
| $41:4000 / $5000 | 2 x 4 KB | HDMA sets (bg_raster; its state in set 0's tail $0F00-$0F82) |
| $41:6000-$7FFF | 8 KB | obj_/obj2_ (ENG_OBJ; used to $7747 + the OD_*) |
| $41:8000-$807F | 128 | bg_pal BgPalHud (64 HUD colour pairs: the core's, then hud2's gauge and item box) |
| $41:8800-$AFFF | 10 KB | MODE3 video memory mirror, granules 9-13 |
| $41:8080-$87FF, $B000-$B3FF | 3 KB | free |
| $41:B400-$BFFF | 3 KB | bg_pal (ObjPalWork = the game's sprite colours as SNES words, flash areas, BgPalMap, variables) |
| $41:C000-$DFFF | 8 KB | stage profiles: hud_ ($C000-$C830) and hud2_ ($D000-$D900, flash masks $D630-$D643); scene profiles: menu_'s MenuMap (the HUD is off: EngHudOn) |
| $41:E000-$FFFF | 8 KB | MODE3 video memory mirror, granules 14-17 (was ENG_KERNEL spare: no file uses it) |
| $42:0000-$2213 | 8.5 KB | game: SaveWorkArea $0000, StageVramCopy $0300, RichterKind8Path $0700, Stage08PointBuffer $0800, chain buffers $0900-$0BFF, StageBlockTiles $0C00-$2213 |
| $42:2400-$25FF | 512 | bg_load BgRoom, BgScene |
| $42:2600-$267F | 128 | vlist VL_VARS |
| $42:4000-$5FFF, $6000-$62FF | 8 KB, 768 | TerrainMap, TerrainList (snes/game/terrain.s; moved from $41:0000/$2000, which the kernel shadows hold) |
| $42:A000-$DFFF | 16 KB | the stage's object stream image (copied from rondo.msu by BgLoadRoom; LevelStreamBank = $42) |
| $42:2800-$3FFF, $E000-$FFFF | 6 KB, 8 KB | MODE3 video memory mirror, granules 18-20, 21-24 |
| $42:2214-$23FF, $2680-$27FF, $6300-$9FFF | 24 KB | free ($6300-$A3FF is scenepic's SPS_UNIT staging whenever a picture is drawn) |
| $43:0000-$0FFF | 4 KB | BackupFile (144 B + magic) |
| $43:1000-$3FFF | 12 KB | obj2 OBJDYN (96 dynamic cells x 128 B, local ids $07A0-$07FF; obj2_NOTES.txt OPEN 4) |
| $43:4000-$7FFF, $8000-$803F, $A000-$BFFF | 16 KB, 64, 8 KB | bg_map BGM_BLK, BGM_VALID, BGM_SHADOW |
| $43:C000-$C0FF, $C100-$C8FF | 256, 2 KB | bg_map BGM_VARS, BGM_STAGE |
| $43:E000-$E2BF | 704 | bgfx |
| $43:E800-$E87F | 128 | tally_ banner scratch |
| $43:8540-$85BF | 128 | obj2 OBJSCR (one scratch cell: ObjVramReadWord has the S-CPU copy a paged cell there) |
| $43:E2C0-$E4CF | 528 | scene_banks SceneBankSrc (the track kilobyte of each Super RAM kilobyte) and its variables (MODE3_NOTES.txt 6.3) |
| $43:E4D0-$E53F, $DB00-$DBFF | 112, 256 | scene_banks reader variables (cache tags, SR_MPR; vram_mirror VM_, vlist_m3 VR_, vlist_run VL_M3_Y, bgfx_core VX3_ to $E501); MODE3 mirror changed map (a bit a tile) |
| $43:8800-$9FFF | 6 KB | MODE3 video memory mirror, granules 25-27 |
| $43:C900-$D0FF | 2 KB | scene_banks reader cache (two 1 KB slots) |
| $43:DC00-$DDFF, $DE00-$DEFF, $F880-$FD7F | 512, 256, 1,280 | MODE3 room build (room_m3.s, MODE3_NOTES.txt 7): BgPalOrig, variables, RmPend |
| $43:8040-$853F, $D100-$D4FF, $E880-$F87F | 1,280, 1 KB, 4 KB | MODE3 room build: RmSlotWord, RmStage (16 staging tiles), RmCache (the word cache) |
| $43:D500-$D9FF, $DA00-$DA4F | 1,280, 80 | MODE3 room build: RmFree (slots RmRecycle freed), RmMark (room_m3.s) |
| $43:85C0-$87FF, $DA50-$DAFF, $DF00-$DFFF, $E540-$E7FF, $FD80-$FFFF | 2.3 KB | free |
| ($43:F000-$F807) | 2 KB | the PROFILE diagnostic build only (kernel_sa1_frame.s ProfMark ring and scratch); over RmCache: never in the plain build |
Total claimed about 150 KB of the 256 KB; no region is claimed twice. The game's clear at start covers $40:0100-$1FFF and $42:0000-$22FF only. BW-RAM is not cleared at power on elsewhere: every subsystem checks its own magic.
The game's `outside.map` lines are bank $42 only; the reservations above are in its header comment and in engine.inc.

**VRAM (words), profile GENERAL** (EngSceneKind 0): BG1 tiles $0000-$2FFF (768 4bpp tiles), BG1 map $3000-$3FFF (64x64), HUD tiles $4000-$4FFF (256), HUD map $5000-$53FF (BG2, 32x32, high priority, in front of OBJ),
free $5400-$5FFF, OBJ $6000-$7FFF (two tables of 64 cells). **STAGE0** (1): BG1 tiles $0000-$0FFF, map $1000-$1FFF, HUD $2000-$33FF, OBJ four tables $4000-$7FFF. **SCENE** (2, engine.inc ENG_PROFILE_SCENE): BG1 tiles $0000-$3FFF, BG1 map
$4000-$4FFF (64 x 64), BG2 unused, OBJ $6000-$7FFF; TM = BG1 + OBJ. Mode 1, 224 lines. **CGRAM**: 0-127 BG palettes (HUD 4-7 in stage play), 128-255 the 8 OBJ palettes assigned by obj_. **OAM**: 128 x 16x16 entries, hidden Y $E0.
**Pad**: PadFromCpu = the PC Engine's form (I II Select Run Up Right Down Left), BiosJoyTrigger = new presses; SNES B = I, Y = II.

## 3. Queues and buffers (formats exact in engine.inc)
- VRAM queue record (7 bytes): VMADD word, source word, source bank byte, length word; a queue ends in $FFFF. Queue 0 inc 1, 1 inc 32, 2 OBJ cells, 3 = EngBulk (screen off). `CALL VqAdd`: fill EngVqArg, X = queue; C set = refused.
  Sources: ROM, BW-RAM, or the MSU-1 (BULK records only, section 6).
- Palettes: write EngCgram, `CALL PalDirty`. Scroll: EngPpu. HDMA: bg_raster owns EngHdmaEn every frame FrameVideoSetup runs.
- Screen on/off: EngDisplayWant bit 7 = forced blank, applied by the blank (EngBlankAck says it is on: the kernel's `WaitVblankDisplayOff` and every display-off load wait for it, with EngWait set so the missing frame is not late).
- Sound: MSU ring (snes/sound/msu.inc, `CALL CdPlay*`), SPC ring (spc/apu.inc, `CALL SoundCommand`); `MsuInit`/`SpcInit` at boot, `MsuService` in the blank (step 9), `SpcService` in the main loop.
- Backup: BackupRead/BackupWrite/BackupFormat on $43:0000 and SaveBuffer $42:0000.

## 4. Files and ownership
`kernel_boot.s`, `kernel_header.s`, `kernel_halt.s`, `kernel_scpu_*.s`: raw bank-0 code (S-CPU, and the SA-1's reset/irq/halt entry). `kernel_sa1_*.s`: SA-1 code, wrapped like the game's (Sa1GameFrame, KernelStart, VqAdd, PalDirty, BulkSubmit,
MsuFetch, display/backup/BIOS routines). Every other snes/engine file is SA-1 code, wrapped (so `CALL Name` works), except the DATA units (bg_load_d/i/top, bg_map_blk, obj_data/gc/prof, vlist_d/i/top, scenepic_d: each its own segment, no wrapper).
snes/sound/msu.s and spc/apu.s are raw S-CPU; the rest of snes/sound is SA-1, wrapped; build/snes/sound/spc_rom.s is the segment SPCDATA. A name already defined in snes/game wins. Overlay-copy families are one native routine with every copy name exported.

## 5. THE FRAME BUDGET (enforced by the producers' own EngBudget / EngBudgetObj charges; engine.inc has the numbers)
One blank = 6,293 units (1 unit = 8 clocks; a record costs 59 + length + length/32). BudgetReset gives EngBudget = 6,293 - 1,100 - 2,800 = 2,393 at the start of every frame (screen on) and EngBudgetObj = 765.

| share | units | who | enforced how |
|---|---|---|---|
| fixed (kernel, OAM DMA, registers, HDMA) | 1,100 | the S-CPU's blank | off the top (ENG_UNITS_FIXED) |
| MAP (map flush, dynamic tiles, list channels' tile loads) | 2,800 | bg_map FrameMapFlush, bgfx, vlist | off the top, added back to EngBudget just before FrameRunListChannels (step 13) |
| palettes (all 16 in one frame) | 1,328 | bg_pal, obj_, hud2 (PalDirty) | in EngBudget (not capped separately), kept free because the cell cap leaves them |
| HUD | 300 | hud_, hud2_ (queue 0) | in EngBudget, kept free the same way |
| OBJ cell loads | 765 (3 cells at 250) | obj_/obj2_ (VQ_OBJ) | EngBudgetObj = ENG_UNITS_OBJ, a hard cap: a cell that does not fit gives its slot back and is left out of the frame; the load-ahead (Obj2Ahead, ObjFrameTail) takes only what is left of it |
Sum 1,100 + 2,800 + 1,328 + 300 + 765 = 6,293. The old 5,350-unit cap (85%) cannot coexist with the owner's rule; it is gone (the producers read ENG_UNITS_OBJ, nothing else). Unused palette/HUD shares do not flow to the cells (EngBudgetObj is a cap, not a pool).
With the screen forced off (EngBlankAck): EngBudget = EngBudgetObj = ENG_UNITS_OFF (36,000), loads go through EngBulk (no blank spent).

### KNOWN LATE-FRAME CASES (nothing here is hidden: each is a place where the code still refuses and tries again, or spreads work over blanks; a case that costs only a late tile or a late pose is marked "late content", a LATE halt is "late frame")
1. obj_ partial frames (late content: a sprite is missing for blanks). 765 units = 3 new cells a blank. obj_NOTES O1: a frame that shows a new object needs up to F new cells (F <= 21 in stages 06 07 08 09 0C 83 85 87 8A 8C 8E, build/snes/engine/obj/bounds.txt per profile);
   21 cells = 7 blanks to appear whole; the old cap (21 a blank) gave one. The load-ahead (objects within 128 pixels, current and next frame) hides it only where the object is seen coming. Scene text and letters (dynamic cells, up to 64, 128 B each = 4 cells' worth of units) the same.
2. bg_pal BgPalFlush (late content: a colour one frame late). A palette PalDirty refuses is retried every frame. With the 1,328 reserve it can only happen when other producers (HUD, lists) spend EngBudget first; not expected, code path remains.
3. bg_map dirty carry-over (late content: a column/row arrives a blank late). FrameMapFlush sends within the MAP share; a refused record leaves its screen dirty. Worst frame by bgfx_NOTES 4: two 16-block calls 2,000 + one 145-cell script 800 = 2,800 (exactly the share, nothing left for lists or the water);
   a diagonal crossing (a column and a row in one screen, camera modes 17 and 02) sends rows for the whole screen: up to 4,000 units for that screen, 1,200 over.
4. vlist oversized steps (late content: stage tile-set changes show over several blanks, in order). Lists over one blank with the display on (records of 92 units; 56 records = 5,193 old units, now the MAP share): stage 04 list 135 (485 records = 44,620 units, 16 blanks at 2,800), 06/108 (58 = 5,336), 06/132 (177), 06/133 (125),
   07/108 (75), 09/131 (583 = 53,636), 0A/132 (237), second route 83/108 (57). Copy lists: the biggest step is 28 records = 2,576 units (stage 0E list 2): that alone leaves 224 of the share for the map flush that frame.
5. bgfx dynamic tiles (late content): water 646 units, wave 455, rows 290 sit inside the MAP share beside the map's own 1,470-2,000: stage 02 worst 2,316 of 2,800 only if no list step runs that frame.
6. hud2: the boss gauge's flash dirties up to 32 BG2 tiles (8 cells x 4) = 2,944 units against 300; the item box change (17 cells) = 1,564; a pixel-exact gauge slide would be 2,600. Today the gauge moves in 8-pixel steps and the flash/box are sent as the 300 allows: they complete over 5-10 blanks (late content).
7. menu_ MenuFrame (scene profile): MenuStage holds up to 3 KB of converted rows/columns; a refused record waits (late content). Scene loads are display-off bulk (no blank).
8. Rooms/scenes loaded with the screen ON (bg_load OPEN 7): a gate that changes step forces the screen off for the load; the blink length in frames is not measured.
LATE frames themselves (the SA-1 not done at the blank) are not retried: the first one halts on the LATE screen (kernel_scpu_nmi.s, LATE_HALT). Frames waiting on purpose (EngWait, EngBulkBusy) are not late.

## 6. ROM and MSU-1 data (the placement; build/snes/rom_overflow.txt is the table the build writes, and the build FAILS when a group is outside its class)
The SA-1 and the S-CPU map ROM in four 1 MB windows (SA1_CXB..FXB). **Three stay on blocks 0-2 forever (reset mapping; banks $00-$3F and $80-$9F LoROM-style, $C0-$EF linear): the FIXED class, 3,145,728 bytes** (all code, everything the SA-1 reads, everything read by address from
more than one place). **The fourth window (banks $A0-$BF, $F0-$FF) is the PAGED slot**, a DMA source only: a queue record whose source bank is $C0 or more is paged: bank = $C0 + t, t = (file offset - $300000) >> 16 (the 8 MB ROM's blocks 3-6; the label scheme reaches 4 MB of them);
the S-CPU's NMI (RunQueue) writes SA1_FXB = ($30 + t) >> 4 (block 3-7), DMAs from bank $F0 + (t and $0F), and writes FXB = 3 again at once; nothing outside the NMI leaves a non-default page; the SA-1 never reads through that window, and the build refuses any SA-1 code file that names a
paged unit's label (the tables that store the addresses are data units, not code). **MSU** = rondo.msu, read with the screen off (the S-CPU's main loop).
Classes by name (gamebuild.py): PAGED_RE `obj_cell_NN` (every sprite cell and the stage 0 pinned tables: obj_build.py), `vlist_tNNN` (vlist's tile bytes; its programs, vlist_dNNN, stay FIXED and name a tile by unit number and offset, VlTileTab giving the unit's paged far address); MSU_RE `bg_load_mNNN`, `scenepic_dNNN`, and the voices' sample sets (spc_msu.bin); FIXED everything else. Packing: loose code, the small tables and the fixed data units go into blocks 0-2 together, largest first, best fit (the 30,000-byte units leave gaps the small ones fill); SPCDATA follows the last bank and must end inside block 2.
**Paged cells and the SA-1.** No sprite cell is readable by the SA-1. The one place that needs a cell's bytes is obj2_dyn.s Obj2DynBind (a cell is bound to one of the 64 dynamic cells the moment a game routine edits it: the bind copies the 128 bytes and the routine edits them in the same call), plus ObjVramReadWord on a cell that is not bound. Both call `Obj2CellFetch`: EngCellSrc/EngCellDst/EngCellReq (engine.inc), SIV := SCpuIrq, SCNT := $C0 (an IRQ to the S-CPU at a vector of the SA-1's choosing), then it waits for EngCellReq = 0.
The S-CPU's IRQ (`SCpuIrq`, kernel_scpu_main.s; SIE bit 7 on from boot, `cli` before the SA-1 is released) switches window F to the cell's block, copies the 128 bytes with the CPU (about 0.4 ms), puts window F on block 3 and answers. It is a synchronous wait inside the SA-1's frame, not a bind one frame ahead: the edit routines work on the bytes in the call that binds (and ObjVramReadWord returns a value), so a deferred copy would have to replay the edit or return a wrong value. Nothing else moves window F while the SA-1 is inside a frame: the blank does so only after EngFrameDone, the main loop's bulk loads (BulkRun now takes a paged source too: the pinned tables and resident cells are paged) and MSU fetches are waited on by the SA-1, which is one processor.
Cost: each bind is 0.4 ms of SA-1 time; the worst case is the 27-cell pickup of the Secret stage ($02, ErodePattern05CC058: 27 binds in one game frame, about 11 ms of waiting). A frame that does that and also has a full load of other work could be late (the LATE screen); no measurement was made.
Numbers of the last full build (rom_overflow.txt, which also prints the free bytes of each class): **FIXED 3,057,038 of 3,145,728 (free 88,690; 92 of 96 banks, SPCDATA at $2E0000-$2F1787); PAGED 1,969,632 (74 slots of 32 KB of the 128 the label scheme reaches; free 1,769,472: obj cells and the stage 0 pinned tables 1,701,504, vlist tiles 268,128); MSU 8,289,373** (bg_load tiles/palettes/screens/block tables/stream images 4,340,064; bg_map block sets 393,216; scenepic 1,737,581; voice sets 1,818,512). The build passes its placement check with nothing aliased.
FIXED by group: game logic 693,290; bg_load ROM class 762,535 (translation tables, palette maps, region and dynamic tables, index); vlist 621,060 (the programs and the index; 8 bytes a tile load); obj 749,000 (sets, local-id words, lists, global cell table: no cell pixels); SPC driver/core/tables 71,559; menus/hud/scenepic/etc about 130,000.
Moved earlier: bg_map's 24 block sets to rondo.msu (BgmBlobEnsure copies the stage's set, 16 KB, to $40:8000 when the stage's first block is drawn; BGM_SET); the object stream images to rondo.msu (BgLoadRoom copies the stage's 16 KB to $42:A000, LevelStreamBank = $42, so the original's $A000-$DFFF addresses hold).
Not moved: bgfx's variant tiles (about 52 KB inside bg_load's dynamic tables, read by the SA-1 only as pointers): not needed for the fit; bg_load_build.py would have to put them in a paged pool.
**rondo.msu**: offset 0 the symbol section (the halt screen's names; "RNDO", count word, pad word, names offset, count entries of 6 bytes, names), padded to MSU_BANKS_OFF = $100000; then the MSU units in 64 KB virtual banks (a unit's labels are `k:offset`; file offset MSU_BANKS_OFF + k * $10000 + offset);
then spc_msu.bin (the voices' sample sets) at SpcMsuBase (a 3-byte ROM word the build writes: segment SPCBASE).
**Kernel paths for MSU data** (kernel_scpu_main.s, kernel_sa1_queue.s): (a) VRAM: a BULK record (queue 3) whose VMADD has bit 15 set takes its bytes from the MSU-1 (source bank byte = virtual bank, source word = offset; VMADD = the low 15 bits; BulkRun seeks and DMAs from the fixed A address $2001, display off only). (b) BW-RAM: `CALL MsuFetch`
with EngMsuArg (bank, source word, destination word, destination bank $40-$43, length, 0 = 64 KB). Without an MSU-1 MsuFetch zero-fills.
**Loaders that read MSU data (done):** bg_load_room.s BgLoadRoom: the room's tiles (a bit-15 bulk record), its start colours (MsuFetch into EngCgram) and the stage's block tables (MsuFetch into StageBlockTiles). bg_load_build.py has two pools: ROM (translation table, palette maps, region maps, dynamic tables, index,
stream images) and MPOOL (tiles, palettes, SNES screens, PCE screens, block tables: labels BgMnnn, units bg_load_mNNN.s). Nothing reads the SNES/PCE screen directories after the load (BgrSnesScreens, BgrPceScreens are only copied into BgRoom). vlist_build.py reads either pool's files.
**Sound (done):** the voices' sample sets are spc_msu.bin. snes/sound/spc/apu.s: NEXTBYTE reads SB_PTR from ROM, or, with SB_SRC = 1, the MSU-1 data port; LoadCtxSet sets SB_SRC = 1 and SeekPtr (MSU offset = SpcMsuBase + SB_PTR) after SpcSetTable's offset is loaded, SendClips re-seeks for each clip and back to its list; no MSU-1 = no voice load. spc_voices.py writes spc_msu.bin
(set blob, clip count, (SPC address, clip offset) per clip, then the clips) and a spc_rom.s with only the driver, core and SpcSetTable (offsets); SPCDATA is 71,559 bytes now.
**Scenepic (done, not run):** scenepic_dNNN are MSU units (`sp_*` labels = virtual bank : offset). scenepic_core.s fetches what it draws with MsuFetch into the staging areas of bank $42 ($6300-$B83F: SPS_UNIT 16,640 bytes, SPS_SET, SPS_LUT, SPS_PAL; scenepic_defs.inc), reads it there (a unit's record sources are the unit's own offsets: spDelta turns them into the copy's), sends tiles by bulk records with VMADD bit 15 (BulkRun reads the MSU-1), the title's shadow image straight into MenuMap and the five text regions into the slot RAM. ScenePicWorldTab rows are 12 bytes (+9 the table of unit sizes, scenepic_build.py). A scene world's load clears BgRoom's valid byte (the next stage entry loads its room again).

## 7. Halt screens (kernel_halt.s)
Every placeholder (a name nobody defines) is `rep #$30 / lda #number / jml Sa1HaltPlaceholder`: the SA-1 writes EngHalt = 1, EngHaltId, the return address (EngHaltRet), zGameMode/zStage/zGameSubMode and spins. The S-CPU's main loop (`wai` each blank) sees EngHalt and shows, forced blank to display on, Mode 0, an 8x8 font (kernel_halt_font.inc):
`HALT` / `HALT BRK` (COP, BRK, ABORT on the SA-1; `HALT S-CPU BRK` on the S-CPU: the cartridge's vectors point to HaltVector, which tells them apart by the stack) / `HALT KIND WITHOUT HANDLER` (DispatchKindWithoutHandler, a deliberate halt) / `LATE`;
`MISSING <name>` (from HaltNameTable in ROM, build/snes/game/halt_names.s); `CALLER bb:aaaa` (LATE: `SA-1 AT bb:aaaa`, the SA-1's PC, got by sending it an NMI: Sa1LateProbe); `IN <routine>` (the nearest symbol at or below that address, read from rondo.msu's symbol section; `(NO MSU-1)` when absent);
`MODE xx STAGE xx SUB xx`. Names are shown in capitals. build/snes/rondo.sym lists address and name, sorted; build/snes/unresolved.txt the placeholders with their numbers, classes and first referencing file.
The late halt means the first frame the SA-1 does not finish by the next blank (outside EngWait/EngBulkBusy) stops the game: with the owner's rule that is the intended signal; set LATE_HALT = 0 in engine.inc to count instead (EngLateCount).

## 8. WHAT IS NOT DONE (in order of what stops the title screen first)
 1 (done) The fixed class fits: FIXED 3,057,038 of 3,145,728 (section 6).
 2 (done) scenepic reads its MSU units through MsuFetch / MSU bulk records (section 6).
 3 The overlay loads (done except the cells): LoadSceneScript calls OverlaySync (kernel_sa1_frame.s) with the scene: OvlSceneTable (the disc's replay: the sector at the start of bank $6B and of $6C after each scene) sets OverlayWindow8000 and BgPalCtx (BgPalSetVideoOverlay; vlist reads it). Every stage's program comes from its scene (StageScenes + 2), odd stages and route two included; OverlayEntry0 reaches the shared stage frame for every stage program, the ending's and the screens' steps.
    DONE (header cells): OverlaySync also sets the overlay's header cells from the disc: SetOverlayEffectCells (effect_slots_census.s: OverlayEffectLists/FadeLists/ShadeLists/ColourLists + their Bank bytes, from OverlayEffectCellTable, one row per video overlay sector whose header holds pointers: 1845 1AA0 1C2F 1DDA 25F7 00C5 0111) and OverlayTileScriptsCellSet (tile_script.s: OverlayTileScripts + Bank per stage scene). The tables and what they reach are made by tools/snes/logic/overlaycells.py (`; @cells effects` / `; @cells tilescripts`, gamegen.py) from the disc, in the reading file's bank, every pointer in them native. NOT done: OverlayListChannelSeqs has no row (its only readers are the 14E1/1531/1551 programs, whose header bytes on the disc are $FFFF). DONE: OVLWIN ids 58-62 for the story scenes' programs 224B 23F6 20BC 1E61 2703 (overlay_windows.inc; their $8000 entries are Scene02Step, Scene0AStep, Scene0CStep, Scene0EStep, Scene5AStep; OvlSceneTable rows $03 $0B $0D $0F $5B).
 4 (done) hud2 NEEDS 6(b): the gauge's and the item's pairs follow the core's in BgPalHud ($41:8000, 64 pairs; Hud2HudPairs, BgPalHudExtra). hud2 NEEDS 4: the sprite pass skips
   slots 87, 86 and the gauge in 85 while EngHudOn; slot 86's frame 113 (Maria's big icon, hud2's 14th state) stays a sprite, as the original's. The scene text and letters are
   menu_'s background regions (obj2 OPEN 4: the sprite side is not called); MenuSceneInit (scenepic_core.s) and BgPalSetVideoOverlay (OverlaySync) are in place.
 5 The 17 placeholders: all unreachable (the 152D program, which no scene loads, and the StageOverlayWindow_* calls inside dead copies such as InitStage026E). The 438 rooms over
   the HUD-leftover 4 palettes (room2_NOTES): DECIDED 2026-12-02 (snes/ISSUES.md item 4): Mode 3, the playfield on BG1 at 8 bits a pixel, the HUD as sprites
   as the original, one CGRAM allocator for background and sprites. Work in order: room converter (8-bit tiles, fixed entries), bg_load, bg_pal, obj_, the HUD.
Applied (this pass): the pool split and the MSU-reading BgLoadRoom; the hooks (BgEnsureRoom -> BgPalRoomEnter; BgLoadRoom end -> BgfxRoomLoaded, ObjStageLoad; LoadSceneScript -> WaitVblankDisplayOff, ObjSceneLoad, MenuSceneLoad; the VramListFrom* names -> ScenePicList then ObjLoadList; ListChannelVramCopy -> ObjCopyVram);
BgRegionFrame in the frame; hud_digits.s and hud_frame.s edited in place; the late halt armed only after the first frame with the screen on that follows a room or scene load (EngLoadSeen, EngLateArmed), and never while the screen is off, a bulk/MSU fetch runs or a voice set loads; the paged-window DMA in the NMI.
Earlier passes: kernel frame order, ENG_UNITS_*, PalSaveArea, ENG_PROFILE_SCENE, bg_map_core.s (TallyClearBanner, TallyClearCells, BgfxRows0BFF, Hud2BarMaskWord, ScenePicClear), bg_raster_main.s (scene TM), menu_continue.s (row 21), obj_pal.s (ObjPalSlotOf), menu_title.s and bg_map_ops.s (duplicates), menu_scene.s (long entries of its macro's exports), gamegen.py (an .export inside a .macro is not a routine).

## 9. Building and running
`python3 tools/snes/build.py --game` (about 30 s with the data products current; RONDO_DATA=skip never runs the data tools, =force runs all, =list names the stale ones): gamegen/state, then the data tools in order (bg_load_build 7 min, vlist_build, bg_map_data, obj_build, obj2_build, hud_build, hud2_build, bg_pal_build,
menu_tables/font/scenes, scenepic_build 2.5 min, bg_raster_data, tally_build, spc_build, msu_tracks), each only if its products are older than the tool or any python module it imports; then assemble, link, set the header (8 MB), checksum.
Run: build/snes/ must hold rondo.sfc, rondo.msu and rondo-1.pcm ... rondo-20.pcm, rondo-100.pcm ... rondo-106.pcm together (the MSU-1 finds `<rom name>.msu` and `<rom name>-N.pcm`). Emulator: bsnes (the pinned core in tools/toolchains/bsnes, snesbox) emulates SA-1 and MSU-1; other emulators with both (ares, higan) should; a flash cartridge
that runs SA-1 and MSU-1 (FXPak Pro) needs the files in the ROM's folder: not checked here. The SA-1 carts map ROM as above; the header says map mode $23, type $35, 256 KB BW-RAM, 8 MB ROM.
