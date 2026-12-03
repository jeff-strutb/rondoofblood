; enemies_stage04_temp: asm/rondo/object/enemies_stage04_temp.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are one word a slot, reached by the slot doubled (SLOT2/YKEEP of slot.inc).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export ClampSpeedXToTwo, ThrowUpward, CountdownThenState4, ChangeToType9B, EnterState6IfFlagged
.export CountdownStopThenState4, RightOfObject4DWithin, LoadRecordStartAngle40, LoadRecordTimer50
.export StepFramesFacingPlayer, WaitThenState2, BecomeType9CWhenAnimationEnds, WalkWhileFrameChanges
.export StepFramesFacingPlayerAlways, SpawnSixPiecesA, LoadRecordFacingAndRandomFrame, PickSpeedAndTurnFromTableB
.export OrbitStepBack, OrbitStepForward, StartTypeAndLaunchUp, AnimateThenFireOrWait, BurstIntoSixPieces
.export BurstWhenFlaggedHit, ChargeWhenPlayerNear, PickStateByPlayerDistance, AnimateMoveThenSetUpNextStep
.export SoundEveryFourthFrameB, TurnOnRandomBeatWalkA, TurnOnRandomBeatWalkFollowA, FallAnimatedThenBecomeKind9B
.export StartLobTowardPlayer, StepLobArc

.segment "CODE"
.a8
.i8

; @original ClampSpeedXToTwo 70:B5FD
; WHAT IT DOES: Keeps an object's X speed from passing 2 pixels a frame either way: a speed over
; HOW: Reads the speed's high byte (twice, as the sign test and the compare each load it) and, The 65816 form: the
; see the 16-BIT line above the label.
; Entry: X object. Exit: A and N, Z, C from the last compare or load (C the compare's, also when the
; +2 becomes +2.00 and one under -2 becomes -2.00.
; past the limit, stores the limit in the high byte and zero in the low byte.
; speed is clamped); X and Y kept.
; 16-BIT: OBJ_VX is one word: sign test, compare with $0200 or $FE00 and the clamped store (high byte and zero low byte) are 16-bit. A, N, Z at the exit are the word's, not the high byte's, and C is the same compare's; the object dispatch ends the handler and reads none of them (it does INX next). Y put back.
ClampSpeedXToTwo:
.a8
.i8
    SLOT2
    rep #$20
    .a16
    lda OBJ_VX,y
    bmi @minus
    cmp #$0200
    bcc @out
    lda #$0200
    bra @store
@minus:
    cmp #$FE00
    bcs @out
    lda #$FE00
@store:
    sta OBJ_VX,y
@out:
    sep #$20
    .a8
    YKEEP
    rts

; @original ThrowUpward 70:B622
; WHAT IT DOES: Throws an object upward at 3 pixels a frame, unless it is already rising slowly
; HOW: Reads the Y speed's high byte; below $FE it stores $FD there and zero in the low byte. The 65816 form: the
; see the 16-BIT line above the label.
; Entry: X object. Exit: A and N, Z, C from the last compare or load; X and Y kept.
; (its Y speed between -2.00 and 0 counted as a high byte of $FE or $FF).
; 16-BIT: OBJ_VY is one word: the compare with $FE00 (C as the high byte's compare) and the store of $FD00. A, N, Z are the word's; the handler's callers (dispatch, and the jumps of two other files' handlers) read none of them. Y put back.
ThrowUpward:
.a8
.i8
    SLOT2
    rep #$20
    .a16
    lda OBJ_VY,y
    cmp #$FE00
@at0:
    bcs @at1
    lda #$FD00
    sta OBJ_VY,y
@at1:
    sep #$20
    .a8
    YKEEP
    rts

; @original CountdownThenState4 70:B71B
; WHAT IT DOES: Counts the object's f3510 timer down and, when it reaches zero, sends the
; HOW: One decrement of the timer; the state byte is written only at zero.
; Entry: X object. Exit: A and N, Z from the timer, or A 4 at zero; X, Y and C kept.
; object to state 4.
CountdownThenState4:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at1
@at0:
    lda #$04
    sta OBJ_STATE,x
@at1:
    rts

; @original ChangeToType9B 70:B785
; WHAT IT DOES: Turns the object into one of type $9B, in state 0.
; HOW: Stores $9B in its type byte (OBJ_KIND) and zero in its state.
; Entry: X object. Exit: A $9B, N set, Z clear; X, Y and C kept.
ChangeToType9B:
.a8
.i8
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original EnterState6IfFlagged 70:B7B1
; WHAT IT DOES: Sends the object to state 6 when bit 7 of its f31a0 is set.
; HOW: Reads f31a0 once and masks bit 7; writes the state only when it is set.
; Entry: X object. Exit: A the masked bit, or 6 when entered; N, Z from it; X, Y and C kept.
EnterState6IfFlagged:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original CountdownStopThenState4 70:B89D
; WHAT IT DOES: Counts the object's f34b8 timer down and, when it reaches zero, clears its f3408
; HOW: One decrement of the timer; the rest only at zero.
; Entry: X object. Exit: A and N, Z from the timer, or A 4 at zero; X, Y and C kept.
; and f3460 and sends it to state 4.
CountdownStopThenState4:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original RightOfObject4DWithin 71:D349
; WHAT IT DOES: Says, in the carry, whether the object stands to the right of the object in slot
; HOW: Stores A as the limit in zTemp00; checks slot $4D's type; subtracts the two X positions The 65816 form: the
; see the 16-BIT line above the label.
; Entry: X object, A limit. Exit: C set for yes; A the last value compared; N, Z from it. Clobbers
; $4D by less than the distance in A, when slot $4D holds an object of type $AC.
; (low bytes into zTemp01, then high bytes); the answer is yes only when the high bytes are
; equal and the low difference is under the limit.
; zTemp00-01. The arms after the type check ran in no script, so the draft stops there and
; liftcmp judges only the type check; the rest waits for coverage (PROCEDURE section 6).
; 16-BIT: the two X positions' difference is one 16-bit subtract (sec / sbc, C chain as the original); the low half still goes to zTemp01 and the
; high half is tested with XBA (A = high byte, Z from it, as the original's SBC left it). Y kept (the caller's sound reads it).
RightOfObject4DWithin:
.a8
.i8
    sta <zTemp00
    lda OBJ_KIND+77
    cmp #$AC
    bne @at0
    SLOT2
    rep #$20
    .a16
    lda OBJ_X,y
    sec
    sbc OBJ_X+154
    sep #$20
    .a8
    sta <zTemp01
    xba
    bne @no
    lda <zTemp01
    cmp <zTemp00
    bcs @no
    ply
    sec
    rts
@no:
    ply
@at0:
    clc
    rts

; @original LoadRecordStartAngle40 70:B726
; WHAT IT DOES: Starts an object from its record, moves it by its velocity, and sets its angle's
; HOW: LoadObjectRecord, ApplyVelocity, one store.
; Entry: X object. Exit: A $40, N and Z clear; C and V from ApplyVelocity's add; Y 11; X kept.
; high byte to $40.
LoadRecordStartAngle40:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecApplyVelocity
@at0:
    lda #$40
    sta OBJ_WORK_F,x
    rts

; @original LoadRecordTimer50 70:B7BE
; WHAT IT DOES: Starts an object from its record and sets its f34b8 timer to $50.
; HOW: LoadObjectRecord, one store.
; Entry: X object. Exit: A $50, N and Z clear; C from the record; Y 11; X and V kept.
LoadRecordTimer50:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$50
    sta OBJ_WORK_D,x
    rts

; @original StepFramesFacingPlayer 70:B3ED
; WHAT IT DOES: Steps the object's animation by one frame from the list whose pointer is the
; HOW: SideOfPlayer, then the list pointer into zTemp10-11, then StepObjectFrames as a tail jump. The 65816 form:
; tables read from the disc (@disc).
; Entry: X object, Y the list's offset in the table. Exit: as StepObjectFrames (A $FF and C 1
; pair of bytes at overlay address $B409 plus Y, first turning the object to face the player
; (the facing byte takes bit 0 of the side the player is on) once the object is past state 1.
; when the frame changed; A 0 and C 0 when the list ended; A $FF and C 0 when held; Y changed
; only in the first two cases); V and X kept. Clobbers zTemp00, zTemp10-11.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit copy from the table; A is not read by StepObjectFrames (its entry is X and zTemp10-11).
StepFramesFacingPlayer:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$02
    bcc @at1
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at1:
    rep #$20
    .a16
    lda StepFramesFacingPlayerLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original WaitThenState2 70:B6CE
; WHAT IT DOES: A two-step wait. First time through (step byte 0) it sets the object's f34b8
; HOW: StepFramesFacingPlayer with Y 2, then a decrement of the timer.
; Entry: X object. Exit: N, Z from the timer or A 2 at zero; C and Y as the animation step left
; timer to $1C and the step to 1. After that it animates the object facing the player with the
; list at index 2 and counts the timer down; at zero the object enters state 2.
; them (Y 2 if it did not change it).
WaitThenState2:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at1
    lda #$1C
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
    rts
@at1:
    ldy #$02
    jsr StepFramesFacingPlayer
    dec OBJ_WORK_D,x
    bne @at2
    lda #$02
@at0:
    sta OBJ_STATE,x
@at2:
    rts

; @original BecomeType9CWhenAnimationEnds 70:B6EC
; WHAT IT DOES: Animates the object (list 8, facing the player) and, when the animation list has
; HOW: StepFramesFacingPlayer with Y 8; Z from it says the list ended.
; Entry: X object. Exit: as the animation step, or A $9C and N set, Z clear (C and Y from the step).
; ended, turns it into an object of type $9C in state 0.
BecomeType9CWhenAnimationEnds:
.a8
.i8
    ldy #$08
    jsr StepFramesFacingPlayer
    bne @at0
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at0:
    rts

; @original WalkWhileFrameChanges 70:B7F1
; WHAT IT DOES: Animates the object facing the player and, on the frames where the picture
; HOW: StepFramesFacingPlayerAlways with Y 0; when it says the frame changed, the speed byte The 65816 form: the
; see the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object. Exit: after a change, as ApplyVelocityX; otherwise as the animation step
; changed, gives it an X speed from a two byte table by its f3510 and moves it along X.
; at overlay address $B804 plus f3510 goes to the X speed's high byte and ApplyVelocityX runs.
; (A $FF, C 0, or A 0, C 0). Clobbers zTemp00, zTemp10-11, zTemp-bytes of the move.
; 16-BIT: no 16-bit run: only the HIGH byte of OBJ_VX is stored (the original's OBJ_VX_HI alone), an 8-bit access at the doubled slot.
WalkWhileFrameChanges:
.a8
.i8
    CLY_KEEP
    jsr StepFramesFacingPlayerAlways
    bcc @at0
    ldy OBJ_WORK_E,x
    lda WalkWhileFrameChangesVxHis,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    plx
    CALL VecApplyVelocityX
@at0:
    rts

; @original StepFramesFacingPlayerAlways 70:B817
; WHAT IT DOES: StepFramesFacingPlayer without the state test: the object always turns to face
; HOW: SideOfPlayer, the list pointer into zTemp10-11, then StepObjectFrames as a tail jump. The 65816 form: tables
; read from the disc (@disc).
; the player, and the animation list is the pair of bytes at overlay address $B82C plus Y.
; Entry, exit: as StepFramesFacingPlayer.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit copy from the table; A is not read by StepObjectFrames.
StepFramesFacingPlayerAlways:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rep #$20
    .a16
    lda StepFramesFacingPlayerAlwaysLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original SpawnSixPiecesA 70:B336
; WHAT IT DOES: Starts up to six objects of type $21 at the object's place, each from a free slot
; HOW: A loop over pieces 0 to 5 (kept in zHitSlot, the object in zRichterObject while the The 65816 form: the
; see the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: after six pieces A the last speed byte, N, Z, C from the compare
; from $30, giving each its life_timer, f3510 and speeds from a four byte entry of a table at
; overlay address $B36C.
; table is read): FindFreeSlotFrom30, StartObjectAtPlace, the four stores; it stops when no slot
; is free.
; of Y with 6, Y 6; when no slot was free as FindFreeSlotFrom30 left it. X kept. Clobbers
; zHitSlot, zRichterObject, zTemp10-11 (record reads), and the stage's cleared slots.
; 16-BIT: no 16-bit run: only the HIGH bytes of OBJ_VX and OBJ_VY are stored (the original's _HI alone), 8-bit accesses at the doubled new slot.
SpawnSixPiecesA:
.a8
.i8
    CLY_KEEP
@at1:
    sty <zHitSlot
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$21
    CALL VecStartObjectAtPlace
    stx <zRichterObject
    lda <zHitSlot
    asl a
    asl a
    tax
    lda SpawnSixPiecesAWorkDs,x
    sta OBJ_WORK_D,y
    lda SpawnSixPiecesAWorkDs+1,x
    sta OBJ_WORK_E,y
    lda SpawnSixPiecesAVxHis,x
    pha
    lda SpawnSixPiecesAVxHis+1,x
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VY+1,x
    pla
    sta OBJ_VX+1,x
    ldx <zRichterObject
    ldy <zHitSlot
    iny
    cpy #$06
    bcc @at1
@at0:
    rts

; @original LoadRecordFacingAndRandomFrame 70:B384
; WHAT IT DOES: Starts the object from its record, makes its facing bit 0 of its next_kind, and
; HOW: LoadObjectRecord, NextRandom masked to a nibble.
; Entry: X object, D clear. Exit: A the random nibble, N, Z from it; C and V from NextRandom's
; gives its animation step a random value from 0 to 15.
; last add; Y 11; X kept.
LoadRecordFacingAndRandomFrame:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecNextRandom
    and #$0F
    sta OBJ_ANIM_STEP,x
    rts

; @original PickSpeedAndTurnFromTableB 70:B4E7
; WHAT IT DOES: PickSpeedAndTurnFromTable in this stage's overlay: sets the object's X and Y
; HOW: SideOfPlayer; NegateVelocityX as a tail jump. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; speeds from a table of four byte entries (at overlay address $B513) by its f3670, adds one to
; f3510, and reverses its X speed when the player is on its left.
; Entry, exit: as PickSpeedAndTurnFromTable.
; 16-BIT: OBJ_VX and OBJ_VY are each one 16-bit copy from the table's word.
PickSpeedAndTurnFromTableB:
.a8
.i8
    lda OBJ_WORK_I,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda PickSpeedAndTurnFromTableBVxLos,y
    sta OBJ_VX,x
    lda PickSpeedAndTurnFromTableBVyLos,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_WORK_E,x
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    JUMP VecNegateVelocityX
@at0:
    rts

; @original OrbitStepBack 70:B73B
; WHAT IT DOES: Moves the object on a circle: its velocity from the angle in angle_hi at speed
; HOW: zTemp00-01 = $0100, SetVelocityFromAngle, ApplyVelocity, a subtract.
; Entry: X object, D clear. Exit: A, N, Z, C from the compare with $E0, or A $40 and N, Z from the
; 1.0 (SetVelocityFromAngle), moves it, and turns the angle back by 4; when the angle reaches
; $E0 it is set to $40 and the object moves on to its next state.
; new state; V from the subtract; X, Y kept (Y 0 from the scale).
; 16-BIT: zTemp00-01 is one word, $0100, stored at once; the next instruction is a load that sets A, N, Z.
OrbitStepBack:
.a8
.i8
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    sec
    sbc #$04
    sta OBJ_WORK_F,x
    cmp #$E0
    bne @at0
    lda #$40
    sta OBJ_WORK_F,x
    inc OBJ_STATE,x
@at0:
    rts

; @original OrbitStepForward 70:B760
; WHAT IT DOES: OrbitStepBack the other way: the angle turns on by 4; at $A0 it is set to $40
; HOW: As OrbitStepBack with an add and a decrement.
; and the object goes back one state.
; Entry, exit: as OrbitStepBack, the compare being with $A0.
; 16-BIT: zTemp00-01 is one word, $0100, stored at once; the next instruction is a load that sets A, N, Z.
OrbitStepForward:
.a8
.i8
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    clc
    adc #$04
    sta OBJ_WORK_F,x
    cmp #$A0
    bne @at0
    lda #$40
    sta OBJ_WORK_F,x
    dec OBJ_STATE,x
@at0:
    rts

; @original StartTypeAndLaunchUp 71:D331
; WHAT IT DOES: Starts a new object of type $9C where this one is (the new slot is in Y), gives
; HOW: StartObjectAtPlace, a store through Y, then ApplyVelocityY on the new object (X and Y The 65816 form: the
; see the 16-BIT line above the label.
; Entry: X object, Y new slot, D clear. Exit: A, N, Z, C, V from ApplyVelocityY; X and Y kept.
; it a Y speed of -$10 high byte ($F0) and moves it once by it.
; swapped around it), and its Y speed high byte cleared again.
; 16-BIT: no 16-bit run: only the HIGH byte of OBJ_VY is stored and cleared (the original's _HI alone), 8-bit accesses at the doubled slot; the second keeps A and every flag of ApplyVelocityY.
StartTypeAndLaunchUp:
.a8
.i8
    lda #$9C
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    lda #$F0
    sta OBJ_VY+1,x
    plx
    SXY_KEEP
    CALL VecApplyVelocityY
    php
    phx
    pha
    txa
    asl a
    tax
    stz OBJ_VY+1,x
    pla
    plx
    plp
    SXY_KEEP
@end:
    rts

; @original AnimateThenFireOrWait 70:B8C8
; WHAT IT DOES: Animates the object facing the player (list 2). When the list has ended it
; HOW: StepFramesFacingPlayerAlways; FindFreeSlotFrom30; StartObjectAtPlace. The 65816 form: tables read from the disc
; (@disc).
; Entry: X object, D clear. Exit: as the last step that ran (the animation step, a compare, the
; stops the animation, enters state 3, counts f3568 up and sets its life_timer from a four byte
; table at overlay address $B806 by f3568's low two bits. When the frame changed to $32 it starts
; an object of type $23 at its place in a free slot from $30.
; slot search or the start); Y 2, the table index, or the slot.
AnimateThenFireOrWait:
.a8
.i8
    ldy #$02
    jsr StepFramesFacingPlayerAlways
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$32
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$23
    CALL VecStartObjectAtPlace
    rts
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    and #$03
    tay
    lda AnimateThenFireOrWaitWorkDs,y
    sta OBJ_WORK_D,x
@at1:
    rts

; @original BurstIntoSixPieces 70:B96B
; WHAT IT DOES: Replaces the object by up to six objects of type $24 started at its place in free
; HOW: A loop over pieces 0 to 5 as SpawnSixPiecesA; ClearObject as a tail jump. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: as the last compare of the piece count (C 1, Z 1, A the last
; slots from $30, each facing as this one does and with its life_timer, f3510 and both speed
; bytes pairs from an eight byte entry of a table at overlay address $B9B6; then removes the
; object.
; speed byte), or as FindFreeSlotFrom30 left it when no slot was free; Y 6 or $40; X kept.
; 16-BIT: OBJ_VX and OBJ_VY are each one 16-bit store; the table holds the high byte first, so each word is the table's two bytes swapped (XBA).
BurstIntoSixPieces:
.a8
.i8
    CLY_KEEP
@at1:
    sty <zHitSlot
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$24
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    stx <zRichterObject
    lda <zHitSlot
    asl a
    asl a
    asl a
    tax
    lda BurstIntoSixPiecesWorkDs,x
    sta OBJ_WORK_D,y
    lda BurstIntoSixPiecesWorkDs+1,x
    sta OBJ_WORK_E,y
    rep #$20
    .a16
    lda BurstIntoSixPiecesVxHis,x
    xba
    pha
    lda BurstIntoSixPiecesVyHis,x
    xba
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_VY,x
    pla
    sta OBJ_VX,x
    sep #$20
    .a8
    ldx <zRichterObject
    ldy <zHitSlot
    iny
    cpy #$06
    bcc @at1
@at0:
    JUMP VecClearObject

; @original BurstWhenFlaggedHit 70:B311
; WHAT IT DOES: When the object is not yet in state 6 and bit 7 of its status flags is set, plays
; HOW: Two tests, SoundIfOnFirstScreen, SpawnSixPiecesA.
; Entry: X object, D clear. Exit: A 6 and N, Z clear when it burst, C and V as the piece spawn left
; sound $8B (first screen only), spawns its six pieces (SpawnSixPiecesA), stops its f3250 and its
; animation and enters state 6.
; them; otherwise A, N, Z, C from the failing test; X kept; Y as the spawn left it.
BurstWhenFlaggedHit:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    beq @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$8B
    CALL VecSoundIfOnFirstScreen
    jsr SpawnSixPiecesA
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original ChargeWhenPlayerNear 70:B398
; WHAT IT DOES: Animates the object facing the player (list 0). When its next_kind bit 7 is
; HOW: StepFramesFacingPlayer, DistanceXToPlayer, PlayerDistanceSum. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: A 2 and N, Z clear, C and V from the add of $48 when it
; clear and the player is under $68 pixels away along X, it stops its animation, keeps bit 7 of
; its flags, takes an X speed from a table by its facing (at overlay address $B3E7) and Y speed
; from a table by its next_kind (at $B3E9), sets f36c8 to $48 plus five bits of PlayerDistanceSum,
; enters state 4 with step 2.
; charged; else as the animation step, the next_kind test or the distance compare left them.
; 16-BIT: OBJ_VY is one 16-bit copy from the table's word; OBJ_VX gets only its HIGH byte (the original's _HI alone), an 8-bit access.
ChargeWhenPlayerNear:
.a8
.i8
    CLY_KEEP
    jsr StepFramesFacingPlayer
    lda OBJ_START_ARG,x
    bmi @at0
    CALL VecDistanceXToPlayer
    cmp #$68
    bcs @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_SCROLL_BAND,x
    and #$80
    sta OBJ_SCROLL_BAND,x
    ldy OBJ_FACING_LEFT,x
    lda ChargeWhenPlayerNearVxHis,y
    pha
    lda OBJ_START_ARG,x
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    lda 2,s
    sta OBJ_VX+1,x
    rep #$20
    .a16
    lda ChargeWhenPlayerNearVyLos,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    pla
    CALL VecPlayerDistanceSum
    and #$1F
    clc
    adc #$48
    sta OBJ_WORK_J,x
    lda #$04
    sta OBJ_STATE,x
    lda #$02
    sta OBJ_SUBSTATE,x
@at0:
    rts

; @original PickStateByPlayerDistance 70:B46E
; WHAT IT DOES: Clears the step byte, then: an object off the first screen across goes to state
; HOW: Two tests of the position's high bytes, then PlayerDistanceSum. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, C in (kept to the sum), D clear. Exit: A the state stored, N, Z from it; C and V
; 3; one off it down goes to state 4; one on it takes a state from a table at overlay address
; $B494 indexed by the low nibble of PlayerDistanceSum.
; from PlayerDistanceSum on the last path; Y the table index there. The second branch ran in no
; script: the draft stops there, so liftcmp does not judge it.
; 16-BIT: no 16-bit run: the original tests the HIGH bytes of OBJ_X and OBJ_Y alone, 8-bit accesses at the doubled slot (C, kept to the sum, is kept).
PickStateByPlayerDistance:
.a8
.i8
    stz OBJ_SUBSTATE,x
    SLOT2F
    lda OBJ_X+1,y
    YKEEP
    beq @at0
    lda #$03
    sta OBJ_STATE,x
    rts
@at0:
    SLOT2F
    lda OBJ_Y+1,y
    YKEEP
    beq @at1
    lda #$04
    sta OBJ_STATE,x
    rts
@at1:
    CALL VecPlayerDistanceSum
    and #$0F
    tay
    lda PickStateByPlayerDistanceStates,y
    sta OBJ_STATE,x
    rts

; @original AnimateMoveThenSetUpNextStep 70:B568
; WHAT IT DOES: Animates the object facing the player (list 4), moves it, and counts life_timer
; HOW: StepFramesFacingPlayer, ApplyVelocity, a decrement, then the calls named.
; Entry: X object, C in (kept to the sum), D clear. Exit: while counting, N, Z from the timer, C and
; down; at zero it plays sound $8B (first screen only), picks a speed and turn
; (PickSpeedAndTurnFromTableB), sets f36c8 to $58 plus six bits of PlayerDistanceSum, stops its
; animation and advances its step.
; V from ApplyVelocity, Y as the animation step left it; at zero A the timer value, N, Z from the
; new step, C and V from the add of $58, Y from the speed pick.
AnimateMoveThenSetUpNextStep:
.a8
.i8
    ldy #$04
    jsr StepFramesFacingPlayer
    CALL VecApplyVelocity
    dec OBJ_WORK_D,x
    bne @at0
    lda #$8B
    CALL VecSoundIfOnFirstScreen
    jsr PickSpeedAndTurnFromTableB
    CALL VecPlayerDistanceSum
    and #$3F
    clc
    adc #$58
    sta OBJ_WORK_J,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SoundEveryFourthFrameB 70:B632
; WHAT IT DOES: Plays sound $22, on the first screen only, on the frames when the low two bits of
; HOW: One test and SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: A the masked bits and N, Z from them when no sound; else as
; the object's f3618 are zero.
; SoundIfOnFirstScreen leaves it.
SoundEveryFourthFrameB:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    lda #$22
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original TurnOnRandomBeatWalkA 70:B67B
; WHAT IT DOES: A walk that turns on a random beat: at its first step it turns to the player's side,
; HOW: The shared body; the two tables lie between the two parts and stay data. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, D clear. Exit: first step: A the timer, N, Z from the new step, C and V from
; takes an X speed from a table at overlay address $B6AC (two bytes by side), picks life_timer
; at random from eight bytes at $B6B0, stops the animation and moves on; after that it runs
; TurnOnRandomBeatWalkFollowA.
; NextRandom, Y its index; later as TurnOnRandomBeatWalkFollowA.
; 16-BIT: OBJ_VX is one 16-bit store of the table's two bytes swapped (the table holds the high byte first).
TurnOnRandomBeatWalkA:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne TurnOnRandomBeatWalkFollowA
    CALL VecSideOfPlayer
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda TurnOnRandomBeatWalkAVxHis,y
    xba
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$07
    tay
    lda TurnOnRandomBeatWalkAWorkDs,y
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    rts

; @original TurnOnRandomBeatWalkFollowA 70:B6B8
; WHAT IT DOES: The later steps of TurnOnRandomBeatWalkA: animates the object facing the player (list 2),
; HOW: StepFramesFacingPlayer, a decrement, ApplyVelocityX as a tail jump.
; Entry: X object, D clear. Exit: as the animation step, the decrement and ApplyVelocityX leave them
; counts life_timer down and moves it along X; at zero it enters state 5 with step 0.
; (A 5 and N, Z clear at zero).
TurnOnRandomBeatWalkFollowA:
.a8
.i8
    ldy #$02
    jsr StepFramesFacingPlayer
    dec OBJ_WORK_D,x
    beq @done
    JUMP VecApplyVelocityX
@done:
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original FallAnimatedThenBecomeKind9B 70:BA50
; WHAT IT DOES: In state 0 it loads its record and, when the player is on its left (bit 0 of
; HOW: LoadObjectRecord, SideOfPlayer, NegateVelocityX; or a decrement; or StepObjectFrames, The 65816 form: tables
; read from the disc (@disc).
; Entry: X object, D clear. Exit: state 0: as LoadObjectRecord, then SideOfPlayer's bit, and the
; SideOfPlayer), reverses its X speed. In any other state it counts f3510 down; at zero it becomes
; kind $9B in state 0. Until then it steps the frame list picked by life_timer from a table at
; overlay address $BA89 (two bytes each), applies gravity without a limit and moves.
; ApplyGravityUnlimited and ApplyVelocity as a tail jump. The reversal ran in no script: the draft
; stops there, so liftcmp does not judge it.
; reversal's add when it ran; counting out: A, N, Z from the decrement (A 0); moving: A, N, Z, C
; and V from ApplyVelocity, Y from the frame step.
; 16-BIT: the list pointer in zTemp10-11 is one 16-bit copy from the table; A is not read by StepObjectFrames.
FallAnimatedThenBecomeKind9B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecSideOfPlayer
    and #$01
    beq @at1
    CALL VecNegateVelocityX
@at1:
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at2
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at2:
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda FallAnimatedThenBecomeKind9BLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original StartLobTowardPlayer 70:B9E6
; WHAT IT DOES: In state 0 it loads its record and throws itself on an arc toward the player: an X speed from a
; HOW: LoadObjectRecord, ApplyVelocityY, DistanceXToPlayer, SideOfPlayer, NegateVelocityX; the table lies between The
; 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; tables read from the disc (@disc).
; Entry: X object, Y kept to the frame step, D clear. Exit: state 0: A the Y speed's low byte or the reversal's, N, Z
; table of word pairs at overlay address $BA21 by the player's distance along X (a pair per 32 pixels), the Y speed
; -$0480, reversed in X when the player is on its left. In any other state it runs StepLobArc.
; the two parts and stays data. The reversal ran in no script: the draft stops there, so liftcmp does not judge it.
; from it, C from the table shift, V from the distance, Y the table index; later as StepLobArc.
; 16-BIT: OBJ_VX is one 16-bit copy from the table's word and OBJ_VY one 16-bit store of $FB80; the first store of $F0 is of the HIGH byte alone (8-bit) as in the original.
StartLobTowardPlayer:
.a8
.i8
    lda OBJ_STATE,x
    bne StepLobArc
    CALL VecLoadObjectRecord
    SLOT2
    lda #$F0
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocityY
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda RichterItemUseCosts+4,y
    sta OBJ_VX,x
    lda #$FB80
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original StepLobArc 70:BA31
; WHAT IT DOES: The later frames of the arc: steps the frame list at overlay address $B848, makes the Y speed
; HOW: StepObjectFrames, a sixteen bit add, ApplyVelocity as a tail jump. The 65816 form: the 16-bit runs are noted on the 16-BIT line above the label; animation lists are tables of this file, their pointers native addresses.
; Entry: X object, Y kept by the step, D clear. Exit: A, N, Z, C, V from ApplyVelocity; Y the step's.
; grow by $24 and moves the object.
; 16-BIT: the list pointer is one 16-bit store; OBJ_VY plus $0024 is one 16-bit add (C V N as the original; Z is the word's: ApplyVelocity, jumped to next, ignores the flags in). Y kept as the step left it.
StepLobArc:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_04_B848)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    SLOT2
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0024
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
    JUMP VecApplyVelocity

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 4
; @disc ptrs StepFramesFacingPlayerLists 70:B409 5
; @disc bytes WalkWhileFrameChangesVxHis 70:B804 19
; @disc ptrs StepFramesFacingPlayerAlwaysLists 70:B82C 4
; @disc bytes SpawnSixPiecesAWorkDs 70:B36C 24
; @disc bytes SpawnSixPiecesAVxHis 70:B36E 22
; @disc bytes PickSpeedAndTurnFromTableBVxLos 70:B513 64
; @disc bytes PickSpeedAndTurnFromTableBVyLos 70:B515 62
; @disc bytes AnimateThenFireOrWaitWorkDs 70:B806 17
; @disc bytes BurstIntoSixPiecesWorkDs 70:B9B6 48
; @disc bytes BurstIntoSixPiecesVxHis 70:B9B8 46
; @disc bytes BurstIntoSixPiecesVyHis 70:B9BA 44
; @disc bytes ChargeWhenPlayerNearVxHis 70:B3E7 6
; @disc bytes ChargeWhenPlayerNearVyLos 70:B3E9 4
; @disc bytes PickStateByPlayerDistanceStates 70:B494 16
; @disc bytes TurnOnRandomBeatWalkAVxHis 70:B6AC 12
; @disc bytes TurnOnRandomBeatWalkAWorkDs 70:B6B0 8
; @disc ptrs FallAnimatedThenBecomeKind9BLists 70:BA89 4
; @disc bytes RichterItemUseCosts 70:BA1D 20
; @disc bytes AnimList_04_B848 70:B848 9
; @disc bytes AnimList_04_B413 70:B413 63
; @disc bytes AnimList_04_B452 70:B452 9
; @disc bytes AnimList_04_B45B 70:B45B 9
; @disc bytes AnimList_04_B464 70:B464 3
; @disc bytes AnimList_04_B467 70:B467 7
; @disc bytes AnimList_04_B80A 70:B80A 13
; @disc bytes AnimList_04_B8FE 70:B8FE 13
; @disc bytes AnimList_04_B834 70:B834 9
; @disc bytes AnimList_04_B83D 70:B83D 11
; @disc bytes AnimList_04_B872 70:B872 3
; @disc bytes AnimList_04_B875 70:B875 3
; @disc bytes AnimList_04_B85A 70:B85A 7
; @disc bytes AnimList_04_B861 70:B861 17
