; quiet.s -- the native routines for scene loading and the screen's timing, as far as stage 0's prologue needs
; them now (the sound, CD and ADPCM calls are snd.s's). Scene loading places nothing at run time: native.py's homes
; hold each bank's bytes (BW-RAM bank $40 from the boot, the read-only banks in ROM).

.p816
.smart -
.include "native.inc"
.include "ram.inc"

.export Native_LoadSceneScript, Native_WriteScreenTiming
.import NativeVlScene

.segment "GAME"
.a8
.i8

; LoadSceneScript (0048:7D8): the scene's bytes are in their homes already (native.py, Homes; ncart.py); its
; overlay calls' VRAM lists were run when the cart was built, and go as the SNES's data (vlist.s, NativeVlScene),
; with the RAM the script and its lists leave. Exit: A the end op, N and Z from comparing it with $80, C 1.
.a8
.i8
Native_LoadSceneScript:
    jmp NativeVlScene

; WriteScreenTiming (0043:...): the screen's horizontal timing (HSR, HDR): the SNES's is fixed. zVdcReg ends
; at HDR; A the table's last byte.
.a8
.i8
Native_WriteScreenTiming:
    lda #$0B
    sta z:zVdcReg
    lda a:VdcHdrTable+1,y
    rts
