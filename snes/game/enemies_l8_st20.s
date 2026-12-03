; enemies_l8_st20: asm/rondo/object/enemies_l8_st20.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are 16-bit (rep #$20 runs, the slot doubled in an index register).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export RecordEventWhenSlot10InState0F, FaceThePlayerByStateTableB, MaybeDropItemByPlayerDistance
.export SpawnerByKindAndScreen, HitBoxByFrameTableCE8F, StepListFacePlayerUntilNear, FacePlayerThenPickPhase
.export LeapByPlayerDistance, CountDownThenClearPhase, HopBetweenSidesWithBox

.segment "CODE"
.a8
.i8


; @original RecordEventWhenSlot10InState0F 71:C0A9
; WHAT IT DOES: When the state of slot $10 is $0F records the object's event, takes OBJ_WORK_D from the table at $C0C0
; by OBJ_START_ARG and goes to the next state.
; HOW: A compare, RecordObjectEvent, a table read, a store, an INC. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran. The arm past the compare ran in no script; the draft stops
; there.
RecordEventWhenSlot10InState0F:
    .a8
    .i8
    lda OBJ_STATE+16
    cmp #$0F
    bne @at0
    CALL VecRecordObjectEvent
    ldy OBJ_START_ARG,x
    lda RecordEventWhenSlot10InState0FWorkD,y
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original FaceThePlayerByStateTableB 70:B071
; WHAT IT DOES: Every eighth frame of OBJ_WORK_F, in the states the table at $B089 marks, the object takes the facing
; of the player's side.
; HOW: An AND, a table read by the state, SideOfPlayer, a store. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran.
FaceThePlayerByStateTableB:
    .a8
    .i8
    lda OBJ_WORK_F,x
    and #$07
    bne @at0
    ldy OBJ_STATE,x
    lda FaceThePlayerByStateTableBFacingLeft,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original MaybeDropItemByPlayerDistance 70:A2C5
; WHAT IT DOES: An object with 5 or more hits whose OBJ_HIT_REACTION bits 2 to 4 are not 0 draws a random number
; against the table at $AC70 by those bits; when the number is below it, it picks an item from the table at $AC78 by
; the player's distance and starts it in a free slot of $30 to $3F at its place.
; HOW: NextRandom, PlayerDistanceSum, a table read, FindFreeSlotFrom30, StartObjectAtPlace. The 65816 form: tables
; read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran. The drop arm ran in no script; the draft stops there.
MaybeDropItemByPlayerDistance:
    .a8
    .i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @LA2FD
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @LA2FD
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp MaybeDropItemByPlayerDistanceLimits,y
    bcs @LA2FD
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda MaybeDropItemByPlayerDistanceWords,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @LA2FD
    lda <zTemp00
    CALL VecStartObjectAtPlace
@LA2FD:
    rts

; @original SpawnerByKindAndScreen 71:C2A7
; WHAT IT DOES: In state 0 loads the record. Unless frame $54's byte is 4 it waits OBJ_WORK_D down; then by
; OBJ_START_ARG: 0 starts an object of type $2C in a free slot (every second one from $1A) when the scroll's screen
; byte is 2 or 4, and waits $50 to $8F; 2 starts one of type $CB in a free slot of $30 to $3F and waits $80;
; otherwise, with OBJ_WORK_F below $80, it finds a group of four empty slots from $20 and starts four objects of type
; $49 there (each cleared first) numbered 3, 2, 1, 0 in OBJ_WORK_G with one random number to 3 in OBJ_WORK_I, and
; waits $F0.
; HOW: LoadObjectRecord, searches of the slot kinds, StartObjectAtPlace, ClearObjectInY, NextRandom,
; FindFreeSlotFrom30.
; Entry: X object. Exit: as the last instruction that ran. Everything past state 0 ran in no script; the draft stops
; there and the arms are written from the decoded bytes.
SpawnerByKindAndScreen:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_FRAME+84
    cmp #$04
    beq @at1
    lda OBJ_WORK_D,x
    beq @at2
    dec OBJ_WORK_D,x
@at1:
    rts
@at2:
    lda OBJ_START_ARG,x
    bne @at3
    lda ScrollXHiScreen
    cmp #$02
    bcc @at1
    cmp #$03
    beq @at1
    cmp #$05
    bcs @at1
    ldy #$1A
@at5:
    lda OBJ_KIND,y
    beq @at4
    iny
    iny
    cpy #$20
    bcc @at5
    rts
@at4:
    lda #$2C
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$3F
    clc
    adc #$50
    sta OBJ_WORK_D,x
    rts
@at3:
    cmp #$02
    beq @at6
    lda OBJ_WORK_F,x
    cmp #$80
    bcs @at7
    ldy #$20
@at9:
    lda OBJ_KIND,y
    ora OBJ_KIND+1,y
    ora OBJ_KIND+2,y
    ora OBJ_KIND+3,y
    beq @at8
    iny
    iny
    iny
    iny
    cpy #$40
    bcc @at9
@at7:
    rts
@at8:
    phy
    CALL VecNextRandom
    and #$03
    sta <zTemp01
    ply
    lda #$04
    sta <zTemp00
@at10:
    CALL VecClearObjectInY
    lda #$49
    CALL VecStartObjectAtPlace
    lda <zTemp00
    dec a
    sta OBJ_WORK_G,y
    lda <zTemp01
    sta OBJ_WORK_I,y
    iny
    dec <zTemp00
    bne @at10
    lda #$F0
    sta OBJ_WORK_D,x
    rts
@at6:
    CALL VecFindFreeSlotFrom30
    bcc @at11
    lda #$CB
    CALL VecStartObjectAtPlace
    lda #$80
    sta OBJ_WORK_D,x
@at11:
    rts

; @original HitBoxByFrameTableCE8F 71:CE6D
; WHAT IT DOES: Takes the hit box (OBJ_HITBOX_DX, OBJ_HITBOX_DY, OBJ_HITBOX_HALF_W, OBJ_HITBOX_HALF_H) from a four
; byte row of the table at $CE8F picked by the frame less $45.
; HOW: A subtract, two shifts, four table reads, stores. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: A the last byte, Y the row, C from the shift.
HitBoxByFrameTableCE8F:
    .a8
    .i8
    lda OBJ_FRAME,x
    sec
    sbc #$45
@at0:
    asl a
    asl a
    tay
    lda HitBoxByFrameTableCE8FHitboxDx,y
    sta OBJ_HITBOX_DX,x
    lda HitBoxByFrameTableCE8FHitboxDx+1,y
    sta OBJ_HITBOX_DY,x
    lda HitBoxByFrameTableCE8FHitboxDx+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxByFrameTableCE8FHitboxDx+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original StepListFacePlayerUntilNear 71:CEAB
; WHAT IT DOES: Steps the animation list at $CECF while it faces the player; once the player is within $60 in X it
; clears the animation and goes to the next state.
; HOW: StepObjectFrames, SideOfPlayer, DistanceXToPlayer, a compare, stores, an INC. The 65816 form: animation lists
; are tables of this file, their pointers native addresses. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListFacePlayerUntilNear:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_09_CECF)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original FacePlayerThenPickPhase 71:CEF6
; WHAT IT DOES: Takes the facing of the player's side and sets OBJ_SUBSTATE from the table at $CF0E by the low four
; bits of OBJ_WORK_D, which then counts up.
; HOW: SideOfPlayer, a table read, stores, an INC. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: A the table byte, Y the index, N and Z from the new OBJ_WORK_D.
FacePlayerThenPickPhase:
    .a8
    .i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_WORK_D,x
    and #$0F
    tay
    lda FacePlayerThenPickPhaseSubstate,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_D,x
    rts

; @original LeapByPlayerDistance 71:CF1E
; WHAT IT DOES: When the player is $40 or more away in X clears OBJ_WORK_F and gives the object the speed X -$01C0, Y
; -$00C0; when nearer plays sound $C6, sets OBJ_WORK_F 1 and the speed X -$00E0, Y -$0400. Goes to the next
; OBJ_SUBSTATE and, facing left, reverses the X speed.
; HOW: DistanceXToPlayer, SoundCommand, stores, an INC, NegateVelocityX. 16-bit: OBJ_VX and OBJ_VY are set by word stores (the slot doubled in Y). Flags at exit: those of the facing test or of the call it jumps to.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. The near arm and the reverse ran in
; no script; the draft stops there.
LeapByPlayerDistance:
    .a8
    .i8
    CALL VecDistanceXToPlayer
    cmp #$40
    bcc @at0
    stz OBJ_WORK_F,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FE40
    sta OBJ_VX,y
    lda #$FF40
    sta OBJ_VY,y
    sep #$20
    .a8
    bra @at1
@at0:
    lda #$C6
    CALL VecSoundCommand
    lda #$01
    sta OBJ_WORK_F,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF20
    sta OBJ_VX,y
    lda #$FC00
    sta OBJ_VY,y
    sep #$20
    .a8
@at1:
    inc OBJ_SUBSTATE,x
    lda OBJ_FACING_LEFT,x
    beq @at2
    CALL VecNegateVelocityX
@at2:
    rts

; @original CountDownThenClearPhase 71:CFB9
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero clears OBJ_SUBSTATE.
; HOW: A memory decrement and a store.
; Entry: X object. Exit: the decrement's N and Z. The store ran in no script; the draft stops there.
CountDownThenClearPhase:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne @at0
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HopBetweenSidesWithBox 71:D006
; WHAT IT DOES: Sets the hit box by the frame (HitBoxByFrameTableCE8F). In state 0 loads the record, picks a side at
; random, places the object from the table at $D0BD (X) and a random Y near $00DC, and launches it up and aside. In
; state 1 it steps the list at $D0B8 and moves; its X speed grows by the table at $D0C1 for its side until it changes
; sign, then it stops, takes the Y speed $FFC0, OBJ_WORK_D $10 and goes to state 2. In later states it counts
; OBJ_WORK_D down while it moves in Y and at zero goes back to state 1 and launches again.
; HOW: HitBoxByFrameTableCE8F, LoadObjectRecord, NextRandom twice, StepObjectFrames, ApplyVelocityY and X, 16-bit: the position and speeds are word stores and copies from the tables, the speed plus the step one word add whose sign change (old against new, bit 15) is tested on the words (the slot doubled in X or Y); OBJ_Y's low byte alone is a byte store. Flags at exit: dead (the object loop ignores them).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
HopBetweenSidesWithBox:
    .a8
    .i8
    jsr HitBoxByFrameTableCE8F
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$01
    sta OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda HopBetweenSidesWithBoxXLo,y
    sta OBJ_X,x                 ; the position word from the table
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    clc
    adc #$DC
    txa
    asl a
    tay
    sta OBJ_Y,y                 ; the low byte alone (byte data)
@at5:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FE90
    sta OBJ_VX,y
    lda #$FFE0
    sta OBJ_VY,y
    sep #$20
    .a8
    lda OBJ_FACING_LEFT,x
    bne @at1
    rts
@at1:
    JUMP VecNegateVelocityX
@at0:
    dec a
    beq :+
    jmp @at2
:
    rep #$20
    .a16
    lda #.loword(AnimList_09_D0B8)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    CALL VecApplyVelocityX
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VX,x
    sta <zTemp00                ; the old speed (its sign)
    clc
    adc HopBetweenSidesWithBoxSteps,y
    sta OBJ_VX,x
    plx
    eor <zTemp00
    and #$8000                  ; the sign changed?
    sep #$20
    .a8
    beq @at3
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    lda #$00C0
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$10
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at3:
    rts
@at2:
    dec OBJ_WORK_D,x
    beq @at4
    JUMP VecApplyVelocityY
@at4:
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_ANIM_STEP,x
    jmp @at5

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 23
; @disc bytes RecordEventWhenSlot10InState0FWorkD 71:C0C0 13
; @disc load stage 25
; @disc bytes FaceThePlayerByStateTableBFacingLeft 70:B089 16
; @disc load stage 9
; @disc bytes MaybeDropItemByPlayerDistanceLimits 70:AC70 40
; @disc bytes MaybeDropItemByPlayerDistanceWords 70:AC78 32
; @disc bytes HitBoxByFrameTableCE8FHitboxDx 71:CE8F 28
; @disc bytes FacePlayerThenPickPhaseSubstate 71:CF0E 16
; @disc bytes HopBetweenSidesWithBoxXLo 71:D0BD 8
; @disc bytes HopBetweenSidesWithBoxSteps 71:D0C1 4
; @disc bytes AnimList_09_CECF 71:CECF 9
; @disc bytes AnimList_09_D0B8 71:D0B8 5
