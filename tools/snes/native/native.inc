; native.inc -- what the translated game (build/snes/native/game.s) and the native routines share.
;
; The SA-1 runs the game in native mode, A, X and Y 8-bit, D = $0000 (the game's zero page in I-RAM), S = $01xx
; (its stack, I-RAM), the data bank $40 (BW-RAM: work RAM and the kernel at their logical addresses; native.py,
; Homes). The S-CPU sees I-RAM at $00:3000-$37FF: the shared variables below are given as the SA-1 sees them
; ($00:0200-$07FF); the S-CPU adds $3000.

; (NativeTrap, NativeMissing, NativeBlock, NativeTst: the files are assembled with --auto-import)

; ---- I-RAM, shared
TrapCode    = $0200             ; 16-bit: why the SA-1 stopped (a trap's number; $8000 + n: native n missing)
TrapWhere   = $0202             ; 3: the address after the trap's JSL
SaReady     = $0205             ; the SA-1 has booted and takes frames
FrameReady  = $0206             ; the SA-1 finished a frame: the S-CPU moves its buffers at the next vblank
InFrame     = $0207             ; frame handlers running (nested ones too)
IrqCount    = $0208             ; frame interrupts taken (8-bit, wraps)
IrqAtStart  = $0209
TimeIdx     = $020A             ; 16-bit: next TimeLog entry (bytes)
TimeTmp     = $020C             ; 4: H, V at the frame's start
SaFrames    = $0210             ; 16-bit: frames the SA-1 has finished
PadNow      = $0212             ; 16-bit: JOY1 as the S-CPU read it
GameVec     = $0214             ; 2: the frame handler ex_setvec 1 gave (a translated address in the code bank)
; the picture, as the native routines leave it for the S-CPU's vertical blank
VInidisp    = $0220             ; INIDISP: $80 forced blank, else brightness
VTm         = $0221             ; TM: the layers on the main screen
VBg1H       = $0222             ; 16-bit: BG1's scroll
VBg1V       = $0224
VCgDirty    = $0226             ; bit p: background palette p (CgBuf's colours 16p-16p+15) changed (ANALYSIS-STAGE0.md 3.13)
VOamDirty   = $0227             ; OAM buffer changed
VMapDirty   = $0228             ; 8: one bit per 4 tilemap rows (BG1's 64 rows)
VUpHead     = $0230             ; the tile uploads' ring: the next entry the S-CPU moves (the S-CPU writes it)
VUpTail     = $0231             ; the next entry the SA-1 fills (the SA-1 writes it); head = tail: empty
VUpQueue    = $0232             ; 16 x 8: source (3), VRAM word address (2), bytes (2), unused (1)
VUpSize     = 16
; the raster interface (PLAN.md 5.1.4; raster.s, the raster agent's): the frame's BG1 scroll by line, by HDMA
VMapCols    = $02C8             ; 8: one bit per tilemap column changed (BG1's 64; map.s, scpu.s MoveMap)
OamSeq      = $02C0             ; the sprite tables finished (8-bit, counting): table n is in buffer n AND 1 (sprites.s)
ShownSpr    = $02C1             ; the S-CPU: the SprFrame of the table on screen (sprites.s frees slots older than it)
OamShownBuf = $02C2             ; the S-CPU: the buffer of the table on screen (0, 1)
ShownUseW   = $02D0             ; 32: the S-CPU: the slots the table on screen uses, window A then B (sprites.s SlotUseW)
NmiCount    = $02C3             ; 16-bit: the S-CPU's vertical blanks (diagnosis)
VRaster     = $02B4             ; 0: no raster table this frame (BG1's scroll is VBg1H/VBg1V); else the S-CPU runs
                                ; RasterTable on an HDMA channel for the frame it shows
RasterTable = $401F00           ; 256: the HDMA table (BW-RAM bank $40), as raster.s builds it
RasterTm    = $400E00           ; 128: a TM HDMA table (sprites off below a line), raster.s's
RasterPal   = $400E80           ; 128: the line sprite palette 0 is flattened at and its 15 saved colours, raster.s's
                                ; VRaster: bit 0 RasterTable (scroll), bit 1 RasterTm, bit 2 the flatten

; ---- BW-RAM bank $40, below work RAM
CgBuf       = $400000           ; 512: CGRAM as the game's colours make it
OamBuf      = $400200           ; 544: OAM
TimeLog     = $400800           ; 64 x 8: per frame: start H, start V, end H, end V
TimeK       = $400A00           ; 64: the vertical blanks each logged frame ran past
NativeScratch = $400B00         ; 256: native routines' work bytes
CellSrc     = $401000           ; 512 x 3: each PC Engine sprite cell's graphics as the SNES's (vlists.py), in ROM
; the sprite cell slots and sprite palettes (sprites.s)
SprFrame    = $401880           ; the sprite table's frame count (the slots' and palettes' "used this frame")
SlotPal     = $401890           ; 8: the PC Engine sprite palette each SNES sprite palette holds ($FF none)
SlotPalFrame = $401898          ; 8: the frame each SNES sprite palette was last used
PalSlotOf   = $4018A0           ; 16: the SNES sprite palette each PC Engine sprite palette has ($FF none)
SlotCursor  = $4018B0           ; 2: where the next free slot is looked for
SprPalShadow = $401A00          ; 16 x 32: the PC Engine's sprite palettes as SNES colours (NativeColour)
CellUpCount = $401C80           ; 2: the cell transfers queued (a count: the list's next entry is it AND 127)
CellUpDone  = $401C82           ; 2: the cell transfers the S-CPU has made (in each vertical blank, as time allows)
CellUpList  = $422400           ; 128 x 8: the ready list: source (3), unused, VRAM word (2), bytes (2) (sprites.s)
; ---- BW-RAM bank $42 (bank $40's buffers for the sprite tables' hand-over, sprites.s and scpu.s)
OamBuf2     = OamBuf + $220     ; 544: the second OAM buffer (the tables are built in the two by turns)
SprCg       = $421000           ; 2 x 256: each buffer's table's sprite colours (CGRAM $80-$FF)
PendMark    = $421400           ; 2 x 2: each buffer's table's cell upload mark (CellUpCount at its end)
PendSpr     = $421404           ; 2: each buffer's table's SprFrame
TableCgVer  = $421406           ; 2: each buffer's table's sprite colours' version (the S-CPU moves them when it changes)
SlotUseW    = $421440           ; 2 x 32, by buffer: the slots its table uses in window A (16), then B (16), a bit each
CellSlotW   = $420400           ; 2 x 512, by window: the OAM cell slot each PC Engine cell has there ($FF none; bit 7:
                                ; its graphics changed, to be uploaded again into the slot; sprites.s)
SlotCellW   = $420800           ; 2 x 128 x 2, by window: the PC Engine cell each slot holds ($FFFF none, $FFFE a copy)
SlotFrameW  = $420B00           ; 2 x 128, by window: the table each slot was last used by
TablePalOf  = $421410           ; 2 x 16: each buffer's table's PC Engine -> SNES sprite palette map ($FF none)
RasterTableBig = $422000        ; 1024: raster.s's (effect 26's table of 112 bands)
; ---- BW-RAM bank $41
MapBuf      = $410000           ; 8 KB: BG1's 64 x 64 tilemap in the SNES's layout (four 32 x 32 screens)
MapCol      = $416000           ; 8 KB: MapBuf by columns (column c's 64 entries at 128 c), for the S-CPU's column moves
BatWords    = $412000           ; 8 KB: the BAT's entries as the game wrote them, 64 x 64 row-major: the game reads
                                ; them back (TerrainTileRead: a tile's terrain from its entry), so they are kept
