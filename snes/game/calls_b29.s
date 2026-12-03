; Object calls, calls_b29: asm/rondo/object/calls_b29.s converted for the SA-1 (7 routines).
.p816
.include "state.inc"
.include "huc.inc"
.export DissolveFall072C, IntroList088A, LandAnimateByRise0EBF, ChaseOrLeap0F6C, GateOnScreen4_101D, ArmByLeader1180
.export ShieldOfLeader18DC, ChaseOrLeap0F6C_036, LandAnimateByRise0EBF_02E

.segment "CODE"
.a8
.i8


; @original DissolveFall072C 70:BC95
; WHAT IT DOES: Every fourth count a dissolve step and falling; below the second screen becomes kind $22.
; HOW: The calls in turn. The list pointer is one word store. The original runs on from here into FallThenBecome22_072C (calls_b6.s) with A the Y speed's low byte (a byte read, the slot doubled in Y) and C clear: written as that jump (the port had ended here with an rts). No other 16-bit quantity.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 25 27
; @disc bytes Frames072C_4D9 70:BCD9 14
DissolveFall072C:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames072C_4D9)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_D,x
    and #$03
    bne @rts1
    lda OBJ_WORK_O,x
    clc
    adc #$13
    and #$3F
    sta OBJ_WORK_O,x
    CALL EachOfPatterns072C_4E6
    txa
    asl a
    tay
    lda OBJ_VY,y                ; the original runs on into FallThenBecome22_072C with A the speed's low byte and C clear
    clc
    JUMP FallThenBecome22_072C
@rts1:
    rts

; @original IntroList088A 70:ABB8
; WHAT IT DOES: The entrance: roars (sound $99) after a delay, its list (shorter once seen), then the music and a leap.
; HOW: The calls in turn. The list pointer is one word store (16-bit); the Y speed's high byte is set alone (byte store, the slot doubled in X, X pushed and pulled; Y kept).
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load scene 5 0 31 33
; @disc bytes Frames088A_431 70:AC31 126
; @disc bytes Frames088A_4AE 70:ACAE 4
IntroList088A:
    .a8
    .i8
    lda <zWaveCounter
    and #$01
    ora OBJ_WORK_E,x
    bne @at0
    dec OBJ_WORK_D,x
    bne @at0
    lda #$01
    sta OBJ_WORK_E,x
    lda #$99
    CALL VecSoundCommand
@at0:
    rep #$20
    .a16
    lda #.loword(Frames088A_431)
    sta <zTemp10
    sep #$20
    .a8
    lda <zField92
    beq @at1
    rep #$20
    .a16
    lda #.loword(Frames088A_4AE)
    sta <zTemp10
    sep #$20
    .a8
@at1:
    CALL VecStepObjectFrames
    bne @at2
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    lda #$01
    sta <zField92
    CALL StartThreeNumberedObjects
    phx
    txa
    asl a
    tax
    lda #$FC
    sta OBJ_VY+1,x              ; the speed's high byte alone (byte data); Y kept, as the dispatch left it
    plx
    inc OBJ_STATE,x
@at2:
    rts

; @original LandAnimateByRise0EBF 71:D760
; WHAT IT DOES: Fades by OBJ_WORK_H, falls and lands (state on), showing frame $66 falling or the list rising.
; HOW: The calls in turn. 16-bit: the Y speed's sign is tested as a word sign (N identical to the original's high byte test; Z not read), the list pointer is one word store; the position's low byte stays a byte access. Y kept as the original.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes Frames0EBF_7A4 71:D7A4 18
LandAnimateByRise0EBF:
    .a8
    .i8
    lda OBJ_WORK_H,x
    beq LandAnimateByRise0EBF_at0
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    clc
    adc #$8C
    sta OBJ_SPRITE_ATTR,x
    dec OBJ_WORK_H,x
LandAnimateByRise0EBF_at0:
    phx
    txa
    asl a
    tax
    lda OBJ_Y,x                 ; the position's low byte alone (byte data)
    plx
    and #$F0
    cmp #$D0
    bne LandAnimateByRise0EBF_at1
    CALL Sound23ThenDebris0EBF
LandAnimateByRise0EBF_at1:
    lda #$0A
    sta <zProduct1
    CALL VecStopOnLanding
    bcc LandAnimateByRise0EBF_at2
    stz OBJ_SUBSTATE,x
    inc OBJ_STATE,x
LandAnimateByRise0EBF_at2:
LandAnimateByRise0EBF_02E:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x                ; the word's sign (the original tests its high byte)
    plx
    ora #$0000                  ; PLX took N: N from the word again
    sep #$20
    .a8
    bmi LandAnimateByRise0EBF_at3
    lda #$66
    sta OBJ_FRAME,x
    rts
LandAnimateByRise0EBF_at3:
    rep #$20
    .a16
    lda #.loword(Frames0EBF_7A4)
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original ChaseOrLeap0F6C 70:BCFA
; WHAT IT DOES: Runs toward the player; turned away or at an edge, turns or goes to state 5.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP. No 16-bit quantity (the position byte read is slot 0's low byte alone, byte data).
; Entry: X object. Exit: no caller reads a register after it.
ChaseOrLeap0F6C:
    .a8
    .i8
    CALL StartLeapWhenHurtAnswerYes
    bcc ChaseOrLeap0F6C_at0
    rts
ChaseOrLeap0F6C_at0:
    CALL HurtOnceThenAnswerYes
    bcc ChaseOrLeap0F6C_at1
    rts
ChaseOrLeap0F6C_at1:
    CALL StepListByNumberTableC585
    CALL VecApplyVelocityX
    CALL VecDistanceXToPlayer
    cmp #$60
    bcc ChaseOrLeap0F6C_at2
    CALL VecSideOfPlayer
    and #$01
    eor OBJ_FACING_LEFT,x
    bne ChaseOrLeap0F6C_at3
ChaseOrLeap0F6C_at2:
    CALL ProbeTileSideBit1
    bcc ChaseOrLeap0F6C_at4
    lda OBJ_Y+0
    cmp #$9A
    beq ChaseOrLeap0F6C_at3
    CALL ToggleFacing
    JUMP VecNegateVelocityX
ChaseOrLeap0F6C_at4:
    rts
ChaseOrLeap0F6C_at3:
ChaseOrLeap0F6C_036:
    lda #$0C
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    lda #$05
    sta OBJ_STATE,x
    rts

; @original GateOnScreen4_101D 71:C09D
; WHAT IT DOES: On screen 4 shuts the way behind (sound $57); $20 counts on, hit-tested and the state on.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
GateOnScreen4_101D:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda ScrollXHiScreen
    cmp #$04
    bne @at1
    lda #$57
    CALL VecSoundCommand
    lda #$04
    sta ScrollXMinHi
    lda OBJ_START_ARG,x
    clc
    adc #$9C
    sta OBJ_FRAME,x
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$20
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
@at1:
    rts
@at0:
    dec OBJ_WORK_J,x
    bne @at1
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_SPRITE_ATTR,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original ArmByLeader1180 71:D85A
; WHAT IT DOES: A limb of the kind $34 object before it: its place, facing, hit test and the box for its frame.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 11
; @disc bytes ArmByLeader1180Boxes 71:D8DA 180
ArmByLeader1180:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_KIND-1,x
    cmp #$34
    beq @at1
    JUMP VecClearObject
@at1:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_FRAME-1,x
    sec
    sbc #$02
    cmp #$22
    bcc @at2
    lda #$22
@at2:
    asl a
    asl a
    tay
    lda ArmByLeader1180Boxes,y
    sta OBJ_HITBOX_DX,x
    lda ArmByLeader1180Boxes+1,y
    sta OBJ_HITBOX_DY,x
    lda ArmByLeader1180Boxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda ArmByLeader1180Boxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    lda OBJ_FACING_LEFT-1,x
    sta OBJ_FACING_LEFT,x
    lda OBJ_HITBOX_ON-1,x
    sta OBJ_HITBOX_ON,x
    rts

; @original ShieldOfLeader18DC 70:BA7D
; WHAT IT DOES: Rides the kind $A4 object in slot $10 with the box its start argument picks; gone without it.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes ShieldOfLeader18DCBoxes 70:BAC0 16
ShieldOfLeader18DC:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    lda ShieldOfLeader18DCBoxes,y
    sta OBJ_HITBOX_HALF_W,x
    lda ShieldOfLeader18DCBoxes+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda ShieldOfLeader18DCBoxes+2,y
    sta OBJ_HITBOX_DX,x
    lda ShieldOfLeader18DCBoxes+3,y
    sta OBJ_HITBOX_DY,x
    rts
@at0:
    ldy #$10
    lda OBJ_KIND,y
    cmp #$A4
    beq @at1
    JUMP VecClearObject
@at1:
    CALL VecCopyObjectPlaceBack
    lda OBJ_FACING_LEFT+$10
    sta OBJ_FACING_LEFT,x
    lda OBJ_HITBOX_ON+$10
    sta OBJ_HITBOX_ON,x
    rts
