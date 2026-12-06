; The engine's contract in code (snes/engine/ENGINE.md says why). Plain `NAME = value` lines and macros; included by every
; engine file and by any game file that needs a name (`.include "engine.inc"`; the build puts snes/engine on the include path).
; Every engine array lives in BW-RAM bank $41 (24 bits: `lda f:EngX,x`). The SA-1 and the S-CPU both see it there.
; The game's state is untouched: it is in internal RAM $3000-$37FF, BW-RAM $40:0100-$40:1EFF and $42:xxxx (state.inc).

ENG = $410000                       ; BW-RAM bank $41, all of it the engine's

; ports snes/include/hardware.inc does not name (guarded: the shared file may name them later)
.ifndef HVBJOY
HVBJOY          = $4212             ; bit 7 in vblank, bit 0 the automatic pad read is running
.endif
.ifndef HDMAEN
HDMAEN          = $420C
.endif
.ifndef JOY1L
JOY1L           = $4218             ; pad 1: $4218 low (A X L R), $4219 high (B Y Select Start Up Down Left Right)
JOY2L           = $421A
.endif

.ifndef LATE_HALT                    ; (the profiled build, RONDO_PROFILE=1, defines it 0 on the command line)
LATE_HALT       = 0                 ; 1: the first late frame stops the game on the LATE screen (kernel_halt.s); 0: it is only counted in EngLateCount
                                    ; (0 since 2026-12-03, Jeff: the attract demo's colour loads run late, ISSUES.md item 3; counted, the game goes on)
.endif

; ---- kernel block ($41:0000-$41:00FF) ----
EngFrameGo      = ENG + $0000       ; byte  S-CPU writes 1 at the end of its blank; the SA-1 clears it when it takes the frame
EngFrameDone    = ENG + $0001       ; byte  SA-1 writes 1 when its frame (queues, OAM, registers) is complete; S-CPU clears it when it takes it
EngLateCount    = ENG + $0002       ; word  blanks that found EngFrameDone clear (nothing was sent): must stay 0
EngNmiCount     = ENG + $0004       ; word  blanks taken
EngSa1Frames    = ENG + $0006       ; word  frames the SA-1 has run
EngSa1Ready     = ENG + $0008       ; byte  1 once the SA-1 has booted and primed frame 0
EngPadRaw       = ENG + $0009       ; word  pad 1 as $4218/$4219 read it
EngPadRaw2      = ENG + $000B       ; word  pad 2 as $421A/$421B read it
EngPadPrev      = ENG + $000D       ; byte  pad 1 in the game's form one frame back (BiosJoyTrigger = new presses)
EngBlankAck     = ENG + $000E       ; byte  the blank routine writes 1 once a forced blank is on, 0 once it is off
EngDisplayWant  = ENG + $000F       ; byte  bit 7 set: the game wants the screen off (forced blank); bits 0-3 the brightness
EngBudget       = ENG + $0010       ; word  units left this blank (SA-1 side accounting; reset by Sa1GameFrame's start)
EngBudgetObj    = ENG + $0012       ; word  units left for OBJ cell loads this blank (the 85% cap)
EngBlankOff     = ENG + $0014       ; byte  1 while the screen is forced off: the caps are ENG_UNITS_OFF (bulk loads)
EngBulkBusy     = ENG + $0015       ; byte  1 from a bulk request until the S-CPU's main loop has run it (see EngBulk)
EngVqEnd        = ENG + $0020       ; 4 words: the byte offset of each queue's next free record (0 empty)
EngCgDirty      = ENG + $0028       ; word  bit n: CGRAM palette n (16 colours, 32 bytes) changed: BG 0-7, OBJ 8-15
EngHdmaEn       = ENG + $002A       ; byte  HDMA channels (bit n = channel n, 1-7) enabled next blank
EngOamOn        = ENG + $002B       ; byte  0: the blank sends no OAM (the table is not built yet)
EngSceneKind    = ENG + $002C       ; byte  the VRAM profile in use (ENG_PROFILE_*), set with the screen off
EngPpuDirty     = ENG + $0018       ; byte  nonzero: the blank writes the whole register shadow (see EngPpu)
EngPad2Held     = ENG + $0019       ; byte  pad 2 in the game's form (written by the blank)
EngPad2Prev     = ENG + $001A       ; byte  pad 2 one frame back
EngWait         = ENG + $001B       ; byte  nonzero while the SA-1 waits inside a frame on purpose (display off, bulk): not counted late
EngObsel        = ENG + $002D       ; byte  OBSEL value (OBJ base and gap), sent each blank: the sprite engine's table choice

; the halt record (kernel_halt.s): written by the SA-1 when it stops, read by the S-CPU's halt screen
EngHalt         = ENG + $0050       ; byte  0 running; 1 a placeholder (EngHaltId = its number in the name table); 2 BRK/COP/ABORT on the SA-1; 3 LATE; 4 DispatchKindWithoutHandler; 5 a halt the S-CPU raised (BRK/COP on the S-CPU)
EngHaltId       = ENG + $0051       ; word  the placeholder's number
EngHaltRet      = ENG + $0053       ; 3 bytes  the caller's return address (the SA-1's stack top, low, high, bank; for BRK the interrupted PC and bank)
EngHaltMode     = ENG + $0056       ; byte  zGameMode
EngHaltStage    = ENG + $0057       ; byte  zStage
EngHaltSub      = ENG + $0058       ; byte  zGameSubMode
EngLatePc       = ENG + $0059       ; 3 bytes  the SA-1's program counter and bank when the S-CPU found the frame late (the SA-1's NMI handler copies it)
EngLateProbe    = ENG + $005C       ; byte  1 the S-CPU asked the SA-1's NMI for its address, 2 the SA-1 has written it
EngHaltP        = ENG + $005D       ; byte  the SA-1's P register at the halt (BRK) or at the probe
EngMsuBusy      = ENG + $005F       ; byte  1 from the SA-1's MsuFetch request until the S-CPU's main loop has run it
; the MSU-1 fetch request (kernel_sa1_queue.s MsuFetch, kernel_scpu_main.s): bulk data from rondo.msu into BW-RAM (the VRAM way is a bulk record, below)
EngHudOn        = ENG + $0070       ; byte  1 once the kernel has run HudInit/Hud2Init/BgPalHudInit for the room in EngHudKey (stage profiles); 0 in scene profiles
EngHudKey       = ENG + $0071       ; 4 bytes  the room the HUD was set up for (BgrStage, BgrStep, BgrEntry, BgrCharacter)
EngLoadSeen     = ENG + $007A       ; byte  1 once a room or a scene has been loaded (set by bg_load_room.s)
EngLateArmed    = ENG + $007B       ; byte  1 once the first frame after that load has finished with the screen on: only then does a late frame halt (LATE_HALT)
EngMsuArg       = ENG + $0060       ; MSU virtual bank byte, source address word, destination 24-bit (low word, bank), length word: 8 bytes
; the paged-cell copy request (obj2_dyn.s Obj2CellFetch -> kernel_scpu_main.s SCpuIrq): 128 bytes of a PAGED ROM cell into BW-RAM, served at once by the S-CPU's IRQ (ENGINE.md section 6)
EngCellReq      = ENG + $0090       ; byte  1 from the SA-1's request until the S-CPU's IRQ has copied the cell, then 0
EngCellSrc      = ENG + $0091       ; 3 bytes  the cell's far address in the paged form (bank $C0 or more, ObjGCells' entry)
EngCellDst      = ENG + $0094       ; 3 bytes  the BW-RAM destination ($40-$43 bank), 128 bytes


; ---- OAM shadow ($41:0100): 128 entries x (X, Y, tile, attr), then 32 bytes of the high table (X bit 8, size) ----
EngOam          = ENG + $0100       ; 544 bytes, sent to OAM in every blank (DMA, 4,888 clocks). Hidden entry: Y = $E0.

; ---- CGRAM shadow ($41:0400): 256 colours as SNES BGR555 words; 0-127 the 8 BG palettes, 128-255 the 8 OBJ palettes ----
EngCgram        = ENG + $0400       ; 512 bytes; only the palettes whose EngCgDirty bit is set are sent

; ---- PPU register shadow ($41:0600): a register's shadow is EngPpu + (its port - $2100), so BGMODE ($2105) is EngPpu + $05 ----
; Every blank writes INIDISP (last), OBSEL (from EngObsel), TM, TS and the scroll words of BG1-BG3; the rest (BGMODE ... SETINI: $2105-$210C,
; $2123-$212B, $212E-$2133, COLDATA's three bytes at +$38 red, +$39 green, +$3A blue, each with its channel bits $20/$40/$80 already set)
; only when EngPpuDirty is nonzero (the writer sets it; the blank clears it).
EngPpu          = ENG + $0600
PPU_INIDISP     = $00               ; brightness 0-15; bit 7 is overridden from EngDisplayWant
PPU_OBSEL       = $01
PPU_BGMODE      = $05
PPU_BG1SC       = $07
PPU_BG2SC       = $08
PPU_BG3SC       = $09
PPU_BG12NBA     = $0B
PPU_BG34NBA     = $0C
PPU_TM          = $2C
PPU_TS          = $2D
PPU_CGWSEL      = $30
PPU_CGADSUB     = $31
PPU_COLDATA     = $38               ; 3 bytes
PPU_SETINI      = $33
; scroll words (BG layer's own 16 bits, low byte first): H then V per layer
EngScroll       = ENG + $0680
PPU_BG1HOFS     = $00
PPU_BG1VOFS     = $02
PPU_BG2HOFS     = $04
PPU_BG2VOFS     = $06
PPU_BG3HOFS     = $08
PPU_BG3VOFS     = $0A

; HDMA channel records ($41:0640): channels 2-7 (channel 0 is the blank's DMA, channel 1 the main loop's bulk loader), 8 bytes each:
; DMAP, BBAD, A1T (word), A1B, 3 spare. The kernel copies the records of the channels in EngHdmaEn and writes HDMAEN; table bytes
; are the owner's (EngHdmaSet*).
EngHdmaCh       = ENG + $0640       ; record of channel n is EngHdmaCh + (n-2)*8

; ---- VRAM write queues ($41:0800, 3 x 2 KB) ----
; A record is 7 bytes: VMADD word (bit 15 clear), source address word, source bank byte, length word (bytes, even, >0).
; A queue ends with a word $FFFF after its last record (VqAdd keeps it). Sources: ROM, or BW-RAM ($40-$43), never WRAM.
EngVq0          = ENG + $0800       ; queue 0: rows and words, VMAIN $80 (increment 1 word): background, HUD, terrain, text
EngVq1          = ENG + $1000       ; queue 1: columns, VMAIN $81 (increment 32 words): tilemap columns
EngVq2          = ENG + $1800       ; queue 2: OBJ cells, VMAIN $80: the sprite engine's loads (the 85% cap)
VQ_SIZE         = $0800
VQ_RECORD       = 7
VQ_BG           = 0
VQ_COL          = 1
VQ_OBJ          = 2
VQ_BULK         = 3                 ; run by the S-CPU's main loop with the screen forced off (see EngBulk)

; The VqAdd argument block: the caller fills it, then `CALL VqAdd` with X = queue number; C set on return = not queued.
EngVqArg        = ENG + $0030       ; VMADD word, source word, bank byte, length word (7 bytes, a record)
EngTmp          = ENG + $0040       ; 16 bytes of scratch for the kernel's SA-1 routines (clobbered by any CALL into the kernel)

; Budget units: 8 master clocks (a blank is 6,293 units at 224 lines, measured 50,350 clocks; docs/rondo/SNES_PLAN.md 12.1).
; A record costs 59 + length + length/32 units (469 clocks a run + 8.25 clocks a byte, measured: LoadCells).
ENG_UNITS_BLANK = 6293              ; the vertical blank
ENG_UNITS_FIXED = 1100              ; kernel, OAM (4,888 clocks), registers and HDMA reserved off the top each frame (ENGINE.md section 1)
ENG_UNITS_PAL   = 83                ; one dirty palette sent: 660 clocks
ENG_UNITS_PAL_ALL = 16 * ENG_UNITS_PAL   ; 1,328: every palette changed in one frame (bg_pal's ask), reserved
ENG_UNITS_MAP   = 2800              ; the background map's flush and the dynamic tiles (bgfx's ask): reserved off the top, handed back to FrameMapFlush
ENG_UNITS_HUD   = 300               ; the HUD's tile sends (3 tiles at 92 units): reserved
; What is left for sprite cell loads (ENGINE.md section 1, "THE FRAME BUDGET"): 6,293 - 1,100 - 2,800 - 1,328 - 300 = 765 units = 3 cells a blank (250 units a cell).
ENG_UNITS_OBJ   = ENG_UNITS_BLANK - ENG_UNITS_FIXED - ENG_UNITS_MAP - ENG_UNITS_PAL_ALL - ENG_UNITS_HUD
ENG_UNITS_OFF   = 36000             ; per frame while the screen is forced off (bulk loads: no picture to tear)

; ---- Bulk request (screen off): the SA-1 puts records in EngBulk (queue format, VMAIN $80), sets EngBulkBusy, waits for 0 ----
EngBulk         = ENG + $2000       ; 2 KB, queue format; the S-CPU's main loop drains it between blanks, then clears EngBulkBusy
BULK_SIZE       = $0800

; ---- HDMA table sets ($41:4000 and $41:5000, 4 KB each) ----
; Two sets: the SA-1 builds the set the blank is not showing (EngHdmaBuild), the blank copies the channel records and the
; set shown flips with it. A set's inside belongs to bg_raster; the kernel only flips EngHdmaShown.
EngHdmaSet0     = ENG + $4000
EngHdmaSet1     = ENG + $5000
EngHdmaShown    = ENG + $0016       ; byte  0 or 1: the set the S-CPU last published
EngHdmaBuild    = ENG + $0017       ; byte  0 or 1: the set the SA-1 is filling (the other one)

; ---- private regions of the subsystems (the owner lays them out; nobody else touches them) ----
ENG_OBJ         = ENG + $6000       ; 8 KB   obj_*: cell directory, ring, palette assignment, line counts, OAM work
ENG_BG          = ENG + $8000       ; 16 KB  $8000-$B3FF FREE (bg_map keeps its map shadow in bank $43); $B400-$BFFF bg_pal (BGPAL, bg_pal.inc)
ENG_HUD         = ENG + $C000       ; 8 KB   stage profiles: hud_ ($0000-$0830) and hud2_ ($1000-$1900); scene profiles: menu_'s map shadow (MenuMap, 8 KB)
ENG_KERNEL      = ENG + $E000       ; 8 KB   kernel_*: backup staging and spare
ENG_STAGE       = ENG + $2800       ; 6 KB   strip staging shared by the producers (queue sources); SA-1 side, valid for one blank

; The persistent backup file: BW-RAM is battery backed. $43:0000 holds three save slots as the original's backup file (BackupFile).
BackupFile      = $430000           ; 144 bytes ($90) + magic; BackupRead/BackupWrite copy it to/from SaveBuffer ($42:0000)

; ---- the other BW-RAM claims (ENGINE.md section 2 has the whole table; every number below is the one table's) ----
; bank $40: $0100-$1FFF game state (the SA-1's window $6100-$7FFF), $2000-$6CFF menu_ (menu_defs.inc; scenepic's $4800-$4FFF sits in a gap of it),
;           $6D00-$70FF PalSaveArea (768 bytes used), $7200-$73FF sound block, $7400-$74FF MSU block; $7500-$FFFF free.
; bank $42: game outside state $0000-$2213, bg_load $2400-$25FF, vlist $2600-$267F, TerrainMap $4000-$5FFF, TerrainList $6000-$62FF; rest free.
; bank $43: BackupFile $0000-$0FFF, obj2 dynamic cells $1000-$2FFF, bg_map $4000-$C8FF, bgfx $E000-$E2BF; rest free.
; (TerrainMap = $424000 and TerrainList = $426000 are defined by snes/game/terrain.s, not here.)
.ifndef PalSaveArea
PalSaveArea     = $406D00           ; 1,024 bytes (768 used): the all-colours save area, SNES colours (bg_pal's ColourSaveAll / ColourRestoreAll / ColourFadeSaved, menu_'s ContinueFade)
.endif
.ifndef SND_BLOCK
SND_BLOCK       = $407200           ; the sound driver's block (snes/sound/spc/apu.inc; the build passes -D to the sound files)
SND_DP          = $7200             ; the S-CPU's direct page for it: BW-RAM block 3 ($40:6000-$7FFF) is at $6000-$7FFF for the S-CPU (SA1_BMAPS = 3)
.endif
.ifndef MSU_BLOCK
MSU_BLOCK       = $407400           ; the MSU-1 player's block (snes/sound/msu.inc)
.endif
SCPU_WAIT       = $0200             ; WRAM, 2 bytes: WAI, RTS (written by kernel_boot.s); the S-CPU's main loop waits there, off the ROM bus
S_CPU_BWRAM_BLOCK = 3               ; SA1_BMAPS

; The MSU-1 data file (rondo.msu): build/snes/rondo.msu. Offset 0 holds the symbol section (the halt screen's names), MSU_BANKS_OFF the virtual banks.
MSU_BANKS_OFF   = $100000           ; a virtual bank k (64 KB, address $0000-$FFFF in the link) is at file offset MSU_BANKS_OFF + k * $10000 + address
MSU_SYM_CAP     = $100000           ; the symbol section may not grow past this

; VRAM profiles (words): a scene's layout, set with the screen off (EngSceneKind).
ENG_PROFILE_GENERAL = 0             ; BG1 tiles $0000-$2FFF, BG1 map $3000-$3FFF, HUD tiles $4000-$4FFF, HUD map $5000-$53FF, OBJ $6000-$7FFF
ENG_PROFILE_STAGE0  = 1             ; BG1 tiles $0000-$0FFF, map $1000-$1FFF, HUD $2000-$33FF, OBJ four tables $4000-$7FFF
ENG_PROFILE_SCENE   = 2             ; BG1 tiles $0000-$3FFF, BG1 map $4000-$4FFF (64 x 64), BG2 map $5000 (unused), OBJ $6000-$7FFF (scenepic_NOTES.txt NEEDS 1)

; MODE3 (snes/engine/MODE3_NOTES.txt, Jeff's decision 2026-12-02): 1 = stage rooms in BG mode 3, BG1 8 bits a pixel, the HUD as sprites, one CGRAM
; allocator, the room built as game code from the original's own VRAM and colour writes (MODE3_NOTES.txt 6-8; the record's tile, palette and map fields unused,
; 7.4); 0 = today's mode 1 data.
; Profiles with MODE3: GENERAL BG1 tiles $0000-$4FFF (640), map $5000-$5FFF, OBJ $6000-$7FFF; STAGE0 tiles $0000-$2FFF (384), map $3000-$3FFF, OBJ $4000-$7FFF.
.ifndef MODE3
MODE3           = 1               ; 2026-12-03: the native rooms (snes/native, format_rooms.md); MODE3 0 is the retired Mode 1 room path
.endif

; The sound agents' blocks, for reference: MSU-1 player snes/sound/msu.inc (MSU_BLOCK $40:1F00), SPC700 keeper snes/sound/spc/apu.inc.
