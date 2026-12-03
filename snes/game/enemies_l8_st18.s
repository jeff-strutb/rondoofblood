; enemies_l8_st18: asm/rondo/object/enemies_l8_st18.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached by the slot doubled: the WD_ macros below (SlotDoubled).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export CountDownOrPickNextTimer, StepListThenPickStateByLuck, StepListThenLeapByDistance, CountDownThenState5
.export SoundAndTileWriteAtFrame24, SoundAndSpawnFiveAtFrame27, StepListThenState5, SoundThenLeapByFacing
.export MaybeSound19AndSpawnPiece

.segment "CODE"
.a8
.i8

; The word fields of an object slot (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY: two bytes a slot, the original's _LO and _HI arrays) are reached
; by the slot doubled, taken from the table SlotDoubled (which, unlike TXA / ASL, leaves A and C alone), in the other index
; register; that register is put back, and A, X, Y and the flags are as the original's instruction leaves them.
.macro WD_STA_Y field
    php
    phx
    ldx SlotDoubled,y
    sta field,x
    plx
    plp
.endmacro

; @original CountDownOrPickNextTimer 70:B807
; WHAT IT DOES: Counts OBJ_WORK_D down and says no (C 0). At zero it clears the animation and OBJ_WORK_L, goes to
; state 7, advances OBJ_WORK_G, takes OBJ_WORK_D from the table at $B830 by its low two bits and says yes (C 1).
; HOW: A test, a memory decrement, stores, an INC, a table read. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: C 1 when the timer ran out, 0 when not; N and Z from the last load or decrement.
CountDownOrPickNextTimer:
    .a8
    .i8
    lda OBJ_WORK_D,x
    beq @LB811
    dec OBJ_WORK_D,x
    clc
    rts
@LB811:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$07
    sta OBJ_STATE,x
    stz OBJ_WORK_L,x
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    and #$03
    tay
    lda CountDownOrPickNextTimerWorkD,y
    sta OBJ_WORK_D,x
    sec
    rts

; @original StepListThenPickStateByLuck 70:B851
; WHAT IT DOES: In state 0, when the frame is 4, advances OBJ_SUBSTATE; otherwise (and in later states when the
; animation list at $B8D2 ends) it takes frame 2, the facing of the player's side, clears the animation timer and
; picks the next state and OBJ_SUBSTATE from the tables at $B8A2 and $B89D by OBJ_HEALTH and a random number.
; HOW: StepObjectFrames, SideOfPlayer, NextRandom, table reads, stores. The 65816 form: animation lists are tables of 16-bit runs (rep #$20 / sep #$20): zTemp10.
; this file, their pointers native addresses; tables read from the disc (@disc).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran. The state 0 arm ran in no
; script; the draft stops there.
StepListThenPickStateByLuck:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    lda OBJ_FRAME,x
    cmp #$04
    bne @at1
    inc OBJ_SUBSTATE,x
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(AnimList_17_B8D2)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @LB89C
@at1:
    lda #$02
    sta OBJ_FRAME,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_HEALTH,x
    lsr a
    and #$F0
    sta <zTemp00
    CALL VecNextRandom
    and #$0F
    clc
    adc <zTemp00
    tay
    lda StepListThenPickStateByLuckState2,y
    tay
    lda StepListThenPickStateByLuckState,y
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@LB89C:
    rts

; @original StepListThenLeapByDistance 70:B8EF
; WHAT IT DOES: Steps the animation list at $B936; when it ends plays sound $B5, clears the animation, and from the
; distance to the player in X (eight steps) sets the speed from the table at $B93F, goes to the next OBJ_SUBSTATE and,
; when facing left, reverses the X speed.
; HOW: StepObjectFrames, SoundCommand, DistanceXToPlayer, table reads, stores, NegateVelocityX. The 65816 form: the OBJ_VX and OBJ_VY each take the table's word in one 16-bit load and store.
; object's word fields by the slot doubled (WD_ macros); animation lists are tables of this file, their pointers
; native addresses; tables read from the disc (@disc).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran. Reversing the speed ran in
; no script; the draft stops there.
StepListThenLeapByDistance:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_17_B936)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$B5
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StepListThenLeapByDistanceVxLo,y
    sta OBJ_VX,x
    lda StepListThenLeapByDistanceVxLo+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original CountDownThenState5 70:B98A
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero clears the animation and goes to state 5.
; HOW: A memory decrement, stores.
; Entry: X object. Exit: as the last instruction that ran.
CountDownThenState5:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original SoundAndTileWriteAtFrame24 70:BB36
; WHAT IT DOES: At frame $24 plays sound $19 and writes two tile words into the background map at the column the
; object's X names (its position plus the scroll less 2, divided by 8, low six bits).
; HOW: SoundCommand, SelectVramWriteAddress, a 16-bit add and three shifts, VDC writes, ClearVdcControlHigh, OBJ_X + (screen byte : ScrollX low byte) - $0200 is one 16-bit add and subtract, shifted right three times by 16-bit LSRs and stored as the word zTemp00-01.
; SelectVramData. The 65816 form: the object's word fields by the slot doubled (WD_ macros).
; Entry: X object, Y kept for the sound. Exit: A $51, C from the last rotate, V from the subtract.
SoundAndTileWriteAtFrame24:
    .a8
    .i8
    lda OBJ_FRAME,x
    cmp #$24
    bne @at0
    lda #$19
    CALL VecSoundCommand
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX                 ; A the screen byte over the scroll's low byte
    rep #$20
    .a16
    clc
    adc OBJ_X,y
    sec
    sbc #$0200
    lsr a
    lsr a
    lsr a
    sta <zTemp00                ; zTemp00-01 as the original's shifts leave them
    sep #$20
    .a8
    and #$3F
    CALL SoundAndTileWriteAtFrame24Vdc          ; A the map column 0-63; the video chip's writes (hardware)
@at0:
    rts

; @original SoundAndSpawnFiveAtFrame27 70:BB8C
; WHAT IT DOES: At frame $27 plays sound $B5 and starts up to five objects of type $27 in free slots of $20 to $3F at
; its place, each facing as this one and numbered 0 to 4 in OBJ_WORK_D.
; HOW: SoundCommand, a loop of FindFreeSlotFrom20 and StartObjectAtPlace with a counter in zTemp00.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
SoundAndSpawnFiveAtFrame27:
    .a8
    .i8
    lda OBJ_FRAME,x
    cmp #$27
    bne @at0
    lda #$B5
    CALL VecSoundCommand
    stz <zTemp00
@LBB9A:
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$27
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda <zTemp00
    sta OBJ_WORK_D,y
    cmp #$04
    beq @at0
    inc <zTemp00
    bra @LBB9A
@at0:
    rts

; @original StepListThenState5 70:BC09
; WHAT IT DOES: Steps the animation list at $BC22; when it ends clears the animation and goes to state 5.
; HOW: StepObjectFrames, stores. The 65816 form: animation lists are tables of this file, their pointers native 16-bit runs (rep #$20 / sep #$20): zTemp10.
; addresses.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListThenState5:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_17_BC22)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original SoundThenLeapByFacing 70:BC47
; WHAT IT DOES: Plays sound $B8, gives the object the X speed from the table at $BC6B by its facing and the Y speed
; -$0340 (high $FC, low $C0) and goes to the next OBJ_SUBSTATE.
; HOW: SoundCommand, table reads, stores, an INC. The 65816 form: the object's word fields by the slot doubled (WD_ OBJ_VX takes the table's word and OBJ_VY a constant, each by one 16-bit store.
; macros); tables read from the disc (@disc).
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
SoundThenLeapByFacing:
    .a8
    .i8
    lda #$B8
    CALL VecSoundCommand
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda SoundThenLeapByFacingVxLo,y
    sta OBJ_VX,x
    lda #$FCC0
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
    rts

; @original MaybeSound19AndSpawnPiece 70:BDBB
; WHAT IT DOES: When the low two bits of A are 0 plays sound $19 and starts an object of type $9A in a free slot of
; $30 to $3F at the object's place at Y low $BE with OBJ_WORK_D 1 and OBJ_WORK_E a random number to 7 plus the facing.
; HOW: An AND, SoundCommand, FindFreeSlotFrom30, StartObjectAtPlace, NextRandom. The 65816 form: the object's word
; fields by the slot doubled (WD_ macros).
; Entry: A the number, X object, Y kept for the sound. Exit: as the last instruction that ran.
MaybeSound19AndSpawnPiece:
    .a8
    .i8
    and #$03
    bne @at0
    lda #$19
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom30
    bne @at0
    lda #$9A
    CALL VecStartObjectAtPlace
    lda #$BE
    WD_STA_Y OBJ_Y
    lda #$01
    sta OBJ_WORK_D,y
    CALL VecNextRandom
    and #$07
    clc
    adc OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,y
@at0:
    rts

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 23
; @disc bytes CountDownOrPickNextTimerWorkD 70:B830 4
; @disc bytes StepListThenPickStateByLuckState2 70:B8A2 48
; @disc bytes StepListThenPickStateByLuckState 70:B89D 53
; @disc bytes StepListThenLeapByDistanceVxLo 70:B93F 32
; @disc bytes SoundThenLeapByFacingVxLo 70:BC6B 4
; @disc bytes AnimList_17_B8D2 70:B8D2 5
; @disc bytes AnimList_17_B936 70:B936 9
; @disc bytes AnimList_17_BC22 70:BC22 13

; Twice the slot, for the word fields of the object table (the WD_ macros).
SlotDoubled:
    .byte $00,$02,$04,$06,$08,$0A,$0C,$0E,$10,$12,$14,$16,$18,$1A,$1C,$1E
    .byte $20,$22,$24,$26,$28,$2A,$2C,$2E,$30,$32,$34,$36,$38,$3A,$3C,$3E
    .byte $40,$42,$44,$46,$48,$4A,$4C,$4E,$50,$52,$54,$56,$58,$5A,$5C,$5E
    .byte $60,$62,$64,$66,$68,$6A,$6C,$6E,$70,$72,$74,$76,$78,$7A,$7C,$7E
    .byte $80,$82,$84,$86,$88,$8A,$8C,$8E,$90,$92,$94,$96,$98,$9A,$9C,$9E
    .byte $A0,$A2,$A4,$A6,$A8,$AA,$AC,$AE
