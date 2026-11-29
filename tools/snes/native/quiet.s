; quiet.s -- the native routines for sound, CD audio, ADPCM voices and scene loading, as far as stage 0's
; prologue needs them now. The sound driver goes to an SPC700 driver and CD audio and voices to the MSU-1
; (PLAN.md, section 3), neither built yet: these keep the RAM the game's own logic reads (the busy flag, the
; card's answers) and play nothing. Scene loading places nothing at run time: native.py's homes hold each bank's
; bytes (BW-RAM bank $40 from the boot, the read-only banks in ROM).

.p816
.smart -
.include "native.inc"
.include "ram.inc"

.export Native_SoundFrameTick, Native_SoundCommand, Native_SoundStopAll, Native_LoadSceneScript
.export Native_AdpcmLoad, Native_WriteScreenTiming
.import NativeVlScene
.export Native_CdSearchTrack, Native_CdPlayOnce, Native_CdPlayRepeat, Native_CdPlayAgain

.segment "GAME"
.a8
.i8

; SoundFrameTick (0043:366): busy returns with A zSoundBusy; else the driver's frame (silent) between setting
; and clearing zSoundBusy. Exit A: the bank put back into MPR4, which in the frame interrupt is $6C.
.a8
.i8
Native_SoundFrameTick:
    lda z:zSoundBusy
    bne @busy
    lda #$80
    sta z:zSoundBusy
    stz z:zSoundBusy
    lda #$6C
@busy:
    rts

; SoundCommand (0043:393): a command dropped while the driver is busy; else taken (silent).
.a8
.i8
Native_SoundCommand:
    bit z:zSoundBusy
    bmi @out
    pha
    lda #$80
    sta z:zSoundBusy
    pla
    stz z:zSoundBusy
@out:
    rts

; SoundStopAll (0043:33F): every channel stopped (silent).
.a8
.i8
Native_SoundStopAll:
    pha
    lda #$80
    sta z:zSoundBusy
    pla
    stz z:zSoundBusy
    rts

; LoadSceneScript (0048:7D8): the scene's bytes are in their homes already (native.py, Homes; ncart.py); its
; overlay calls' VRAM lists were run when the cart was built, and go as the SNES's data (vlist.s, NativeVlScene),
; with the RAM the script and its lists leave. Exit: A the end op, N and Z from comparing it with $80, C 1.
.a8
.i8
Native_LoadSceneScript:
    jmp NativeVlScene

; AdpcmLoad (0048:643): the voice goes to the MSU-1 (not built). Exit A 0, Z 1.
.a8
.i8
Native_AdpcmLoad:
    lda #$00
    rts

; WriteScreenTiming (0043:...): the screen's horizontal timing (HSR, HDR): the SNES's is fixed. zVdcReg ends
; at HDR; A the table's last byte.
.a8
.i8
Native_WriteScreenTiming:
    lda #$0B
    sta z:zVdcReg
    lda a:VdcHdrTable+1,y
    rts

; CD audio (disc_load.s): the track and play mode the game keeps (zCdTrack, zCdPlayMode); the MSU-1 plays it
; (not built yet). CdSearchTrack's track $FF does nothing.
; CdSearchTrack (0048:79E). Exit $FF: A kept, N 0, Z 1, C 1. Else A 0, X and Y kept, N and Z from X.
.a8
.i8
Native_CdSearchTrack:
    cmp #$FF
    beq @out
    sta z:zCdTrack
    lda #$00
    cpx #$00
@out:
    rts

; CdPlayOnce (mode $42), CdPlayRepeat ($41), CdPlayAgain (zCdTrack, repeating). Exit: A 0 (the fade's), X, Y kept.
.a8
.i8
Native_CdPlayOnce:
    pha
    lda #$42
    bra NativeCdPlay
.a8
.i8
Native_CdPlayAgain:
    lda z:zCdTrack
.a8
.i8
Native_CdPlayRepeat:
    pha
    lda #$41
.a8
.i8
NativeCdPlay:
    sta z:zCdPlayMode
    pla
    sta z:zCdTrack
    lda #$00
    rts
