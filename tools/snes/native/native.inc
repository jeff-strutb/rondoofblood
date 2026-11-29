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
VCgDirty    = $0226             ; CGRAM buffer changed
VOamDirty   = $0227             ; OAM buffer changed
VMapDirty   = $0228             ; 8: one bit per 4 tilemap rows (BG1's 64 rows)
VUpCount    = $0230             ; tile uploads queued
VUpQueue    = $0232             ; 16 x 6: ROM source (3), VRAM word address (2), length / 32 (1)

; ---- BW-RAM bank $40, below work RAM
CgBuf       = $400000           ; 512: CGRAM as the game's colours make it
OamBuf      = $400200           ; 544: OAM
TimeLog     = $400800           ; 64 x 8: per frame: start H, start V, end H, end V
TimeK       = $400A00           ; 64: the vertical blanks each logged frame ran past
NativeScratch = $400B00         ; 256: native routines' work bytes
; ---- BW-RAM bank $41
MapBuf      = $410000           ; 8 KB: BG1's 64 x 64 tilemap, row-major 64 entries a row (the S-CPU moves it
                                ; as the SNES's four 32 x 32 screens)
