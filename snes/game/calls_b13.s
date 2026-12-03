; calls_b13.s: asm/rondo/object/calls_b13.s converted for the SA-1 (snes/game/CONVENTIONS.md): 9 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export FallToLineInA0EBA, ClearOffScreenElseState0EBC, SwayDownThenState0EBF, OrbitPrevious117F
.export LoadWithEightStreamers12DC, TurnThenSubstate12DC, DissolveStepWorkO12DC, ListThenWakeWithMusic13FB
.export ShudderWhenHit16CB

.segment "CODE"
.a8
.i8


; @original FallToLineInA0EBA 70:AFA9
; WHAT IT DOES: Falls toward the line given in A, gravity taken off as it goes; at the line it stops there (Stage 09's overlay).
; HOW: OBJ_VY is 16-bit: $40 subtracted as one word (C V N as the original; A high byte and Z from it reproduced by xba); OBJ_Y's low byte is byte data (compared with the line, stored alone); the slot doubled once in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
FallToLineInA0EBA:
.a8
.i8
    sta <zTemp00
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp <zTemp00
    beq @at0
    bcc @at0
    rep #$20
    .a16
    lda OBJ_VY,y
    sec
    sbc #$0040
    sta OBJ_VY,y
    sep #$20
    .a8
    xba
    rts
@at0:
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    lda <zTemp00
    sta OBJ_Y,y
    rts

; @disc load stage 9
; @disc code ClearOffScreenElseState0EBCStates 70:BBB3 4 pick=BBBB:StartBellAbove0EBC,BC41:BellRiseTo0EBC,BC6D:SwingingBell0EBC,BD41:BellDownTo0EBC
; @original ClearOffScreenElseState0EBC 70:BB82
; WHAT IT DOES: An object below the first screen, or off its right edge, is cleared; else its state's handler runs
; (Stage 09's overlay).
; HOW: The slot doubled once in Y; the halves of OBJ_Y and OBJ_X are tested one at a time as the original does (byte data); the handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the last call, compare or load left them.
ClearOffScreenElseState0EBC:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    beq @at0
    lda OBJ_Y,y
    cmp #$E0
    bcs @at0
    lda OBJ_X+1,y
    beq @at1
    bmi @at1
    lda OBJ_X,y
    cmp #$18
    bcc @at1
@at0:
    JUMP VecClearObject
@at1:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ClearOffScreenElseState0EBCStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original SwayDownThenState0EBF 71:D699
; WHAT IT DOES: Drifts down swaying by the cosine of OBJ_WORK_J; above Y $E0 on the first screen the state counts on (Stage 09's overlay).
; HOW: The $00A0 into zTemp00-01 and zProduct1-2 into OBJ_VX are one 16-bit store/copy each (the following CALLs lose N and Z; A low byte is the same); OBJ_Y's halves are tested one at a time (byte data).
; Entry: X object. Exit: as the last call, compare or load left them.
SwayDownThenState0EBF:
.a8
.i8
    rep #$20
    .a16
    lda #$00A0
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_J,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecApplyVelocityX
    inc OBJ_WORK_J,x
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at0
    lda OBJ_Y,y
    cmp #$E0
    bcs @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original OrbitPrevious117F 71:D20B
; WHAT IT DOES: Placed on the previous slot (or the one before, 4 down), then out at angle OBJ_WORK_E (Stage 0B's overlay).
; HOW: OBJ_Y gets 4 added as one 16-bit add (the next instruction loads A, so Z and A need no reproducing; C is dead there too).
; Entry: X object. Exit: as the last call, compare or load left them.
OrbitPrevious117F:
.a8
.i8
    txa
    tay
    dey
    lda OBJ_WORK_M,x
    beq @at0
    CALL VecCopyObjectPlaceBack
    bra @at1
@at0:
    dey
    CALL VecCopyObjectPlaceBack
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_Y,y
    adc #$0004
    sta OBJ_Y,y
    sep #$20
    .a8
@at1:
    lda OBJ_WORK_K,x
    sta <zTemp00
    lda OBJ_WORK_J,x
    sta <zTemp01
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original LoadWithEightStreamers12DC 70:BBA8
; WHAT IT DOES: Loads, fills the 240 bytes at $BA41 with $C0, and starts eight numbered kind $2D objects in the next slots (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadWithEightStreamers12DC:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_WORK_K,x
    lda #$C0
    sta OBJ_WORK_D,x
    ldy #$00
@at0:
    sta OverlayRamBA41,y
    iny
    cpy #$F0
    bcc @at0
    txa
    tay
    iny
    lda #$08
    sta <zTemp00
    stz <zTemp01
@at1:
    CALL VecClearObjectInY
    lda #$2D
    CALL VecStartObjectAtPlace
    lda <zTemp01
    sta OBJ_WORK_D,y
    iny
    inc <zTemp01
    dec <zTemp00
    bne @at1
    rts

; @disc load stage 12
; @disc bytes TurnThenSubstate12DCAngles 70:BCD9 2
; @disc code TurnThenSubstate12DCHandlers 70:BF8A 3 pick=BF90:FallListThenWait12DC,BFB6:ScriptsAtCounts12DC,BFE3:DissolveThenClear12DC
; @original TurnThenSubstate12DC 70:BF59
; WHAT IT DOES: Turns OBJ_WORK_D toward the facing's angle in eighths, clears OBJ_WORK_E-F and goes to the substate's handler (Stage 0C's overlay).
; HOW: The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the last call, compare or load left them.
TurnThenSubstate12DC:
.a8
.i8
    ldy OBJ_FACING_LEFT,x
    lda TurnThenSubstate12DCAngles,y
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$F8
    sta OBJ_WORK_D,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda TurnThenSubstate12DCHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @disc bytes DissolveStepWorkO12DCPatterns 71:C01D 26
; @original DissolveStepWorkO12DC 70:BFEF
; WHAT IT DOES: Every other count of OBJ_WORK_H one step of a dissolve over 13 patterns, its phase OBJ_WORK_O (Stage 0C's overlay).
; HOW: Each pattern's two bytes go to zBiosCl-Ch as one 16-bit copy (the CALL after loses N Z).
; Entry: X object. Exit: as the last call, compare or load left them.
DissolveStepWorkO12DC:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$01
    bne @at0
    lda OBJ_WORK_O,x
    clc
    adc #$13
    and #$3F
    sta OBJ_WORK_O,x
    phx
    CALL DissolveMask12DA33A
    ldx #$00
@at1:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda DissolveStepWorkO12DCPatterns,y
    sta <zBiosCl
    sep #$20
    .a8
    CALL DissolveWords12DA365
    inx
    cpx #$0D
    bcc @at1
    plx
@at0:
    rts

; @disc load scene 5 0 76 78
; @disc bytes List13FB_B455 70:B455 55
; @original ListThenWakeWithMusic13FB 70:B420
; WHAT IT DOES: Runs $B48C and $B4A7 and the list at $B455; then the sound stopped, CD track 3 repeating, the object hit-tested, state on (secret stage 0C's overlay).
; HOW: The list pointer is one 16-bit store. The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenWakeWithMusic13FB:
.a8
.i8
    CALL SpawnAtStep18_13FB
    CALL FireTwiceAtStep13_13FB
    rep #$20
    .a16
    lda #.loword(List13FB_B455)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    SMB_KEEP 4, <zField8E
    lda #$FE
    CALL VecSoundCommand
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    lda #$03
    CALL VecCdPlayRepeat
    lda <zField8E
    ora #$04
    sta <zField8E
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original ShudderWhenHit16CB 70:B195
; WHAT IT DOES: A hit of 5 or more shakes the object for 16 counts of OBJ_WORK_M (sound $8D); in state 2 it also goes to state 4 (secret stage 0E's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ShudderWhenHit16CB:
.a8
.i8
    lda OBJ_WORK_M,x
    beq @at0
    CALL SpitDebrisEvery8_16CB
    dec OBJ_WORK_M,x
    rts
@at0:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    lda #$10
    sta OBJ_WORK_M,x
    lda #$8D
    CALL VecSoundCommand
    lda OBJ_STATE,x
    cmp #$02
    bne @at1
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

