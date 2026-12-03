; asm/rondo/object/calls_b42.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc and batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export HomeAboveSlot16_0E0C, LoadAboveByWork10CD, FlutterUpUntilOff10CD, TimeThenOrbit13FC, HomeAroundSlot16_13FC, TimeThenHome16CB
.export HomeOnPoint16CB, FollowSlot16ThenHold16CC, HoldPlayer16CC, HomeAroundSlot16_13FC_at51

.segment "CODE"
.a8
.i8

; @original HomeAboveSlot16_0E0C 70:BA35
; WHAT IT DOES: Homes on the point 24 above slot $10; cleared on reaching it or after OBJ_WORK_E frames.
; HOW: The list pointer, the speed word $01C0 and the player's point (X, Y - $18: 16-bit copy and subtract) are 16-bit operations; each distance test is one word: (slot - player + offset) compared with 8 unsigned (C identical; the exit flags are read by no caller); OBJ_VX's high byte alone is rotated for its sign (byte data); the slot doubled once in Y.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 55 57
; @disc bytes List_0E0C_B9FA 70:B9FA 7
HomeAboveSlot16_0E0C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_0E0C_B9FA)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    lda OBJ_VX+1,y
    rol a
    rol a
    and #$01
    eor #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda #$01C0
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rep #$20
    .a16
    lda OBJ_X+32
    sta <zTemp08
    sec
    lda OBJ_Y+32
    sbc #$0018
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$04
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FC
    sta OBJ_WORK_D,x
    dec OBJ_WORK_E,x
    bne @at0
    JUMP VecClearObject
@at0:
    txa
    asl a
    tay
    rep #$20
    .a16
    sec
    lda OBJ_X,y
    sbc OBJ_X+32
    clc
    adc #$0004
    sta <zTemp00
    cmp #$0008
    sep #$20
    .a8
    bcs @at1
    rep #$20
    .a16
    sec
    lda OBJ_Y,y
    sbc OBJ_Y+32
    clc
    adc #$001C
    sta <zTemp00
    cmp #$0008
    sep #$20
    .a8
    bcs @at1
    CALL VecClearObject
@at1:
    rts

; @original LoadAboveByWork10CD 71:C3F5
; WHAT IT DOES: Loads above the player's place offset by OBJ_WORK_G, with its list and turning rate, then AnimateByWorkF10CD.
; HOW: OBJ_Y = $00DC is a 16-bit store; OBJ_X's low byte alone is copied from the player (byte data) and the table's offset is then added to OBJ_X as one 16-bit add (X holds the doubled slot inside the run and is restored).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes LoadAboveByWork10CDLists 71:C4C5 8
; @disc load scene 5 0 67 69
; @disc bytes LoadAboveByWork10CDOffsets 71:C4D3 32 at=LoadAboveByWork10CDRates:16
LoadAboveByWork10CD:
.a8
.i8
    lda OBJ_STATE,x
    beq :+
    jmp FlutterUpUntilOff10CD
:
    CALL VecLoadObjectRecord
    lda OBJ_WORK_G,x
    and #$07
    tay
    lda LoadAboveByWork10CDLists,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$00DC
    sta OBJ_Y,x
    sep #$20
    .a8
    lda OBJ_X+0
    sta OBJ_X,x
    tya
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_X,x
    adc LoadAboveByWork10CDOffsets,y
    sta OBJ_X,x
    sep #$20
    .a8
    plx
    lda LoadAboveByWork10CDRates,y
    sta OBJ_WORK_I,x
    lda LoadAboveByWork10CDRates+1,y
    sta OBJ_WORK_J,x
    JUMP AnimateByWorkF10CD         ; the routine falls on into the next routine of the overlay

; @original FlutterUpUntilOff10CD 71:C451
; WHAT IT DOES: Rises with a sideways sway; cleared above the band, off its sides or above the screen.
; HOW: The halves of OBJ_Y and OBJ_X are tested one at a time as the original does (byte data); OBJ_VX = $FEC0, the sine speed (zProduct1-2) and OBJ_VY = $FE40 are 16-bit stores/copies; the slot doubled in Y.
; Entry: X object. Exit: no caller reads a register after it.
FlutterUpUntilOff10CD:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bmi @at0
    lda OBJ_Y,y
    cmp #$68
    bcc @at0
    lda OBJ_X+1,y
    beq @at1
    lda OBJ_X,y
    cmp #$D0
    bcs @at1
    cmp #$30
    bcc @at1
@at0:
    JUMP VecClearObject
@at1:
    CALL AnimateByWorkF10CD
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FEC0
    sta OBJ_VX,y
    sep #$20
    .a8
    lda OBJ_FACING_LEFT,x
    beq @at2
    CALL VecNegateVelocityX
@at2:
    CALL VecApplyVelocityX
    rep #$20
    .a16
    lda #$0020
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_D,x
    CALL VecScaleBySine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VX,y
    lda #$FE40
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    lda OBJ_WORK_E,x
    clc
    adc OBJ_WORK_I,x
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    adc OBJ_WORK_J,x
    sta OBJ_WORK_D,x
    rts

; @original TimeThenOrbit13FC 70:BB08
; WHAT IT DOES: Picks a new point at random as its time runs out, then HomeAroundSlot16_13FC.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
TimeThenOrbit13FC:
.a8
.i8
    lda OBJ_WORK_J,x
    bne @at0
    CALL VecNextRandom
    and #$3F
    clc
    adc #$50
    sta OBJ_WORK_J,x
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_G,x
@at0:
    dec OBJ_WORK_J,x

; @original HomeAroundSlot16_13FC 70:BB23
; WHAT IT DOES: Flies turning toward a point about slot $10, speeding up to the shared limit on target.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 76 78
; @disc bytes HomeAroundSlot16_13FCPoints 70:BBBB 36
HomeAroundSlot16_13FC:
.a8
.i8
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_G,x
    asl a
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_X+32
    adc HomeAroundSlot16_13FCPoints,y
    sta <zTemp08
    clc
    lda OBJ_Y+32
    adc HomeAroundSlot16_13FCPoints+2,y
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$04
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FC
    sta OBJ_WORK_D,x
; @entry HomeAroundSlot16_13FC_at51 70:BB74
HomeAroundSlot16_13FC_at51:
.a8
.i8
    sec
    sbc <zTemp02
    clc
    adc #$04
    cmp #$08
    bcs @at0
    lda OBJ_WORK_E,x
    cmp WorkByteA
    bcc @at1
    lda WorkByteA
    sta OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    rts
@at1:
    lda OBJ_WORK_F,x
    clc
    adc WorkByteB
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc #$00
    sta OBJ_WORK_E,x
@at2:
    rts
@at0:
    lda OBJ_WORK_E,x
    beq @at2
    lda OBJ_WORK_F,x
    sec
    sbc StreamStepLo
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    sbc #$00
    sta OBJ_WORK_E,x
    rts

; @original TimeThenHome16CB 70:B453
; WHAT IT DOES: Faces the player; counts OBJ_WORK_K down into HomeOnPoint16CB, and at 0 reloads it and steps the state.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
TimeThenHome16CB:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_WORK_K,x
    bne @at0
    lda #$E0
    sta OBJ_WORK_K,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at0:
    dec OBJ_WORK_K,x

; @original HomeOnPoint16CB 70:B46F
; WHAT IT DOES: Flies on its heading turning to one of the points, speeding up on target and slowing off it.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: Y as the angle to the point leaves it (a caller keeps it across a CD play).
; @disc load scene 5 0 82 84
; @disc bytes HomeOnPoint16CBPoints 70:B510 32
; @disc load scene 5 0 82 84
; @disc bytes List_16CB_B530 70:B530 9
HomeOnPoint16CB:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_16CB_B530)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_H,x
    asl a
    asl a
    tay
    rep #$20
    .a16
    lda HomeOnPoint16CBPoints,y
    sta <zTemp08
    lda HomeOnPoint16CBPoints+2,y
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_E,x
    sec
    sbc <zTemp02
    clc
    adc #$04
    cmp #$08
    bcs @at0
    lda OBJ_WORK_F,x
    cmp #$01
    bcc @at1
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc @at1
    lda #$01
    sta OBJ_WORK_F,x
    lda #$C0
    sta OBJ_WORK_G,x
    rts
@at1:
    lda OBJ_WORK_G,x
    clc
    adc #$10
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    adc #$00
    sta OBJ_WORK_F,x
@at3:
    rts
@at0:
    lda OBJ_WORK_F,x
    bne @at2
    lda OBJ_WORK_G,x
    cmp #$80
    bcc @at3
@at2:
    lda OBJ_WORK_G,x
    sec
    sbc #$10
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc #$00
    sta OBJ_WORK_F,x
    rts

; @original FollowSlot16ThenHold16CC 70:BA97
; WHAT IT DOES: Cleared without slot $16's kind $23; else placed beside it, then HoldPlayer16CC.
; HOW: Only the high bytes of OBJ_VY and OBJ_VX are set (byte data); the slot doubled in Y.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 82 84
; @disc bytes FollowSlot16ThenHold16CCSides 70:BB69 4 at=HoldPlayer16CCSteps:2
FollowSlot16ThenHold16CC:
.a8
.i8
    lda OBJ_KIND+22
    cmp #$23
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    bne @at1
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$23
    sta OBJ_VY+1,y
    rts
@at1:
    ldy #$16
    CALL VecCopyObjectPlaceBack
    txa
    sec
    sbc #$17
    tay
    lda FollowSlot16ThenHold16CCSides,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    CALL VecApplyVelocity

; @original HoldPlayer16CC 70:BAC2
; WHAT IT DOES: A weak hit takes hold of the player; held on screen it draws him to itself and moves him with its speed.
; HOW: The low bytes of OBJ_X and OBJ_Y are byte data here (offsets from the player, never carried into the high bytes); slot 0's OBJ_VX and OBJ_VY are 16-bit stores (the copy of slot 22's speed and $FF00); the slot doubled in Y.
; Entry: X object. Exit: no caller reads a register after it.
HoldPlayer16CC:
.a8
.i8
    lda <zGameSubMode
    cmp #$04
    beq @at0
    lda OBJ_WORK_N,x
    bne @at1
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    txa
    asl a
    tay
    lda OBJ_X+0
    sec
    sbc OBJ_X,y
    sta OBJ_WORK_O,x
    lda OBJ_Y+0
    sec
    sbc OBJ_Y,y
    sta OBJ_WORK_P,x
    lda #$01
    sta OBJ_WORK_N,x
@at0:
    rts
@at1:
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$20
    bcs :+
    jmp @at2
:
    lda OBJ_X,y
    cmp #$30
    bcc @at2
    cmp #$D0
    bcs @at2
    ldy #$00
    CALL VecCopyObjectPlace
    lda OBJ_WORK_O,x
    sta OBJ_VX+1
    lda OBJ_WORK_P,x
    sta OBJ_VY+1
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    lda OBJ_WORK_O,x
    beq @at3
    rol a
    rol a
    and #$01
    tay
    lda OBJ_WORK_O,x
    clc
    adc HoldPlayer16CCSteps,y
    sta OBJ_WORK_O,x
@at3:
    lda OBJ_WORK_P,x
    beq @at4
    rol a
    rol a
    and #$01
    tay
    lda OBJ_WORK_P,x
    clc
    adc HoldPlayer16CCSteps,y
    sta OBJ_WORK_P,x
@at4:
    rep #$20
    .a16
    lda OBJ_VX+44
    sta OBJ_VX+0
    lda #$FF00
    sta OBJ_VY+0
    sep #$20
    .a8
    lda #$02
    sta OBJ_WORK_E
    stz OBJ_WORK_F
    rts
@at2:
    stz OBJ_HITBOX_ON,x
    stz OBJ_WORK_N,x
    rts
