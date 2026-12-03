; The enemy routines of asm/rondo/object/enemies_stage07_temp.s converted for the SA-1: object routines of the stage overlays whose enemy kinds the
; original lists together. Conventions: snes/game/player_input.s's head; macros: huc.inc, slot.inc and the word macros below.
;
; The tables and animation lists the routines read are the disc's own, as the overlay held them, declared by @disc lines (the lists
; the routines hand to StepObjectFrames in zTemp10-11 are local tables of this file: the callee reads them in the data bank it was called
; with). The words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept.

.p816
.include "state.inc"
.include "huc.inc"

.export EnterState4IfFlagged, ScrollNotAtRightEnd, SetHitboxSizeFromFrame
.export ChangeToType9C, EnterNextStateWhenPlayerNear, SwingOnCosine
.export AnimateThenFrameRecord, StartThenAnimate, RemoveFirstFreeSlotFrom1C
.export SpawnPiecesWhenFlaggedHit, SpawnEightPiecesType37, AnimateThenRemove
.export StartWithRecordTableRow, FallAndLeaveWhenLow, CountTimerPairDownThenSpawn36
.export StartAtRandomSpeedTowardPlayer, StartFromScreenEdgeByScroll


.segment "CODE"
.a8
.i8

; The animation lists and records the routines point at (listed before the other tables: a pointer takes the first table that holds it).
; @disc load stage 7
; @disc bytes AnimList_LB9F6 70:B9F6 9
; @disc bytes AnimList_LBB4B 70:BB4B 13
; @disc bytes AnimList_LD1BC 71:D1BC 7
; @disc bytes AnimList_LBBA6 70:BBA6 13

; @disc load stage 7
; @disc bytes RichterItemAttacks_T 70:BA38 15

; @original EnterState4IfFlagged 70:B3DC
; WHAT IT DOES: Sends the object to state 4 when bit 7 of its status flags is set.
; HOW: Reads the flags once and masks bit 7; writes the state only when it is set.
; Entry: X object. Exit: A the masked bit, or 4 when entered; N, Z from it; X, Y and C kept.
EnterState4IfFlagged:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original ScrollNotAtRightEnd 70:B941
; WHAT IT DOES: Says, in the carry, that the scroll has not come to the right end of the level:
; carry set when zField82 is set, when two or more screens remain, or when one screen remains
; and the scroll's low byte is under $E0; clear otherwise.
; HOW: Subtracts the first scroll entry's high screen byte from the scroll's limit
; (ScrollXMaxHi) and tests the difference.
; Entry: nothing. Exit: C the answer; A and N, Z from the last load or compare; V from the
; subtract. Y and X kept. The arms past the screen difference of 0 or 1 ran in no script: the
; draft stops there and liftcmp judges only the first tests; the rest waits for coverage
; (PROCEDURE section 6).
ScrollNotAtRightEnd:
.a8
.i8
    lda <zField82
    bne @set
    lda ScrollXMaxHi
    sec
    sbc ScrollXHiScreen
    cmp #$02
    bcs @out
    cmp #$00
    beq @clear
    lda ScrollX
    cmp #$E0
    bcs @clear
@set:
    sec
@out:
    rts
@clear:
    clc
    rts

; @original SetHitboxSizeFromFrame 70:BAAB
; WHAT IT DOES: Sets the object's hit rectangle's half width and half height from a two byte
; row of a table by its frame minus $2A; frame 0 clears both.
; HOW: The table is at overlay address $BAC9.
; Entry: X object. Exit: A the last byte loaded; N, Z from it; C bit 7 of the frame minus $2A
; (the shift); V from the subtract; Y the row's offset; X kept.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 7
; @disc bytes SetHitboxSizeFromFrameRows 70:BAC9 26
SetHitboxSizeFromFrame:
.a8
.i8
    lda OBJ_FRAME,x
    beq @clear
    sec
    sbc #$2A
    asl a
    tay
    lda SetHitboxSizeFromFrameRows,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitboxSizeFromFrameRows+1,y
    sta OBJ_HITBOX_HALF_H,x
    rts
@clear:
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts

; @original ChangeToType9C 70:BBB3
; WHAT IT DOES: Turns the object into one of type $9C, in state 0.
; HOW: Stores $9C in its kind byte and zero in its state.
; Entry: X object. Exit: A $9C, N set, Z clear; X, Y and C kept.
ChangeToType9C:
.a8
.i8
    lda #$9C
    sta OBJ_KIND,x
@at0:
    stz OBJ_STATE,x
    rts

; @original EnterNextStateWhenPlayerNear 70:B3E9
; WHAT IT DOES: When the player is nearer along X than the distance in the object's next_kind byte,
; sets f3250 to 2 and life_timer to $20 and moves the object on to its next state.
; HOW: DistanceXToPlayer compared with next_kind (read once).
; Entry: X object, D clear. Exit: as the compare left them (V from the distance's subtract), or
; A $20 and N, Z from the new state; X, Y kept.
EnterNextStateWhenPlayerNear:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp OBJ_START_ARG,x
    bcs @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$20
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SwingOnCosine 70:B9C6
; WHAT IT DOES: Animates the object along the list at overlay address $B9F6, gives it a Y speed
; of its life_timer's angle's cosine (speed 1.0), moves it, and turns life_timer on by 2.
; HOW: StepObjectFrames, ScaleByCosine with zTemp00-01 set to 256, ApplyVelocity.
; The scale $0100 (zTemp00-01) and the product's two upper bytes (zProduct1-2, the original's SpriteFlipMask and zProduct2) copied to OBJ_VY are 16-bit; A, N, Z differ and are set again by the next load or call; Y kept.
; Entry: X object, D clear. Exit: A the new life_timer, N, Z, C and V from the add of 2; Y 0.
; Clobbers zTemp00-01, zTemp10-12, zProduct0-2, zMultiplierLo-Hi.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
SwingOnCosine:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LB9F6)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rep #$20
.a16
    lda #$0100
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecScaleByCosine
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
.a8
    ply
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    clc
    adc #$02
    sta OBJ_WORK_D,x
    rts

; @original AnimateThenFrameRecord 70:BB30
; WHAT IT DOES: Animates the object along the list at overlay address $BB4B; when the list has
; ended, sets f3358 to 2 and f3300 to $0E and moves the object on to its next state.
; HOW: StepObjectFrames; its result says the list ended.
; Entry: X object, D clear. Exit: as StepObjectFrames, or at the end A $0E and N, Z from the new
; state; X kept. Clobbers zTemp10-11.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
AnimateThenFrameRecord:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LBB4B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$02
    sta OBJ_WORK_C,x
    lda #$0E
    sta OBJ_WORK_B,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StartThenAnimate 71:D1A3
; WHAT IT DOES: The first time the object runs (state 0), starts it from its record and sets its
; f2a10 to 6. Every time, it animates it along the list at overlay address $D1BC.
; HOW: LoadObjectRecord when the state is 0, then StepObjectFrames as the last call.
; Entry: X object, D clear. Exit: as StepObjectFrames (Y 11 from the record start when the
; animation does not change it); X and V kept. (A JSR then RTS, not a tail jump.) Clobbers zTemp10-11.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StartThenAnimate:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
@at0:
    rep #$20
.a16
    lda #.loword(AnimList_LD1BC)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rts

; @original RemoveFirstFreeSlotFrom1C 70:BA47
; WHAT IT DOES: Finds the first empty object slot from $1C to $1F and empties it fully (it is
; already empty; this is the slot search's tail without its start), carry set when it found one.
; HOW: A loop on the type byte; ClearObjectInY through its vector.
; Entry: nothing, D clear. Exit: found: C 1, Y the slot, A 0, N 0, Z 1; none: C 0, Y $20, A the
; last type, N 0, Z 1. X kept.
RemoveFirstFreeSlotFrom1C:
.a8
.i8
    ldy #$1C
@at1:
    lda OBJ_KIND,y
    beq @at0
    iny
    cpy #$20
    bcc @at1
    clc
    rts
@at0:
    CALL VecClearObjectInY
    sec
    rts

; @original SpawnPiecesWhenFlaggedHit 70:BA7C
; WHAT IT DOES: When the object is past state 0 and bit 7 of its status flags is set, spawns its
; eight pieces (SpawnEightPiecesType37) and enters state 4.
; HOW: Two tests, then the spawn.
; Entry: X object, D clear. Exit: A 4 and N, Z clear, C, V and Y as the spawn left them; or A, N,
; Z from the failing test.
SpawnPiecesWhenFlaggedHit:
.a8
.i8
    lda OBJ_STATE,x
    beq @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    jsr SpawnEightPiecesType37
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original SpawnEightPiecesType37 70:BA91
; WHAT IT DOES: Starts up to eight objects of type $37 at the object's place, each in a free slot
; from $30, each with its piece number in life_timer.
; HOW: A loop over pieces 0 to 7 (kept in zHitSlot): FindFreeSlotFrom30, StartObjectAtPlace.
; Entry: X object, D clear. Exit: after eight pieces A the last piece number, N, Z, C from the
; compare of Y with 8, Y 8; when no slot was free as FindFreeSlotFrom30 left it. X kept.
SpawnEightPiecesType37:
.a8
.i8
    CLY_KEEP
@at1:
    sty <zHitSlot
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$37
    CALL VecStartObjectAtPlace
    lda <zHitSlot
    sta OBJ_WORK_D,y
    ldy <zHitSlot
    iny
    cpy #$08
    bcc @at1
@at0:
    rts

; @original AnimateThenRemove 70:BB95
; WHAT IT DOES: Animates the object along the list at overlay address $BBA6; when the list has
; ended the object removes itself.
; HOW: StepObjectFrames; ClearObject as a tail jump.
; Entry: X object, D clear. Exit: as StepObjectFrames. Clobbers zTemp10-11.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
AnimateThenRemove:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LBBA6)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original StartWithRecordTableRow 70:BBBC
; WHAT IT DOES: The first time (state 0) starts the object from its record and gives it a row of
; a table at overlay address $BBF5 (eight bytes, picked by its life_timer): a first Y speed (the
; object is moved once by it), its frame, and its X and Y speeds. Past state 0 it runs
; FallAndLeaveWhenLow, which it jumps to.
; HOW: LoadObjectRecord; the row offset is kept on the stack across ApplyVelocityY.
; The first speed sets OBJ_VY's high byte alone (8-bit); then OBJ_VX and OBJ_VY each take a record word by 16-bit load and store (X doubled, pushed and pulled back; Y kept as the row offset). The exit's A and N, Z (the last byte loaded) are not read by the dispatch and not reproduced.
; Entry: X object, D clear. Exit: A the last row byte, N, Z from it, C and V from ApplyVelocityY,
; Y the row offset; past state 0 as FallAndLeaveWhenLow.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 7
; @disc bytes StartWithRecordTableRowRows 70:BBF5 64
StartWithRecordTableRow:
.a8
.i8
    lda OBJ_STATE,x
    bne FallAndLeaveWhenLow
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    asl a
    asl a
    asl a
    tay
    phy
    lda StartWithRecordTableRowRows,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    ply
    lda StartWithRecordTableRowRows+1,y
    sta OBJ_FRAME,x
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda StartWithRecordTableRowRows+2,y
    sta OBJ_VX,x
    lda StartWithRecordTableRowRows+4,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    rts

; @original FallAndLeaveWhenLow 70:BC35
; WHAT IT DOES: Pulls the object down with gravity, moves it, and removes it when its Y high
; byte is not zero (it has fallen off the screen).
; HOW: ApplyGravityUnlimited, ApplyVelocity, a test; ClearObject as a tail jump.
; OBJ_Y's high byte alone is tested for zero (8-bit, Y doubled and put back; A, N, Z as the original).
; Entry: X object, D clear. Exit: A the Y high byte, N, Z from it; C and V from ApplyVelocity.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept.
FallAndLeaveWhenLow:
.a8
.i8
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocity
    phy
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    ply
    ora #$00
    beq @at0
    JUMP VecClearObject
@at0:
    rts

; @original CountTimerPairDownThenSpawn36 70:B9FF
; WHAT IT DOES: In state 0 it loads its record. Later it counts the sixteen bit value life_timer (high) and
; f3510 (low) down; when it is zero it frees the first empty slot of $1C to $1F, starts an object of type $36
; there at its place and sets the pair again from a table of word pairs at overlay address $BA3F by two bits of
; PlayerDistanceSum.
; HOW: RemoveFirstFreeSlotFrom1C, StartObjectAtPlace, PlayerDistanceSum. The arm with no empty slot ran in no
; script: the draft stops there, so liftcmp does not judge it.
; Entry: X object, D clear. Exit: state 0: as LoadObjectRecord; counting: A the new high byte and N, Z, C, V from
; the borrow subtract; when none of the four slots is empty, as RemoveFirstFreeSlotFrom1C; otherwise A the low
; byte set, N, Z from it, C and V from the sum, Y the table index.
CountTimerPairDownThenSpawn36:
.a8
.i8
    lda OBJ_STATE,x
    bne CountTimerPairDownThenSpawn36_at0
    JUMP VecLoadObjectRecord
CountTimerPairDownThenSpawn36_at0:
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    beq CountTimerPairDownThenSpawn36_at1
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    rts
CountTimerPairDownThenSpawn36_at1:
    jsr RemoveFirstFreeSlotFrom1C
    bcc CountTimerPairDownThenSpawn36_E3F
    lda #$36
    CALL VecStartObjectAtPlace
    CALL VecPlayerDistanceSum
    and #$03
    asl a
    tay
    lda RichterItemAttacks_T+8,y
    sta OBJ_WORK_D,x
    lda RichterItemAttacks_T+7,y
    sta OBJ_WORK_E,x
CountTimerPairDownThenSpawn36_E3F:
    rts

; @original StartAtRandomSpeedTowardPlayer 70:BAE3
; WHAT IT DOES: Loads the record, gives the object an X speed (high byte) from a table at overlay address $BB20
; by three bits of PlayerDistanceSum and moves it along X. When the player is nearer than $18 along X it removes
; itself; otherwise it takes a speed from a table of word pairs at $BB28 by two bits of PlayerDistanceSum, faces
; the player's side (bit 0 of SideOfPlayer into facing_left) and reverses its speed when that bit is set.
; HOW: LoadObjectRecord, PlayerDistanceSum twice, ApplyVelocityX, DistanceXToPlayer, SideOfPlayer, NegateVelocityX.
; The first speed sets OBJ_VX's high byte alone (8-bit); the second is one table word copied to OBJ_VX by 16-bit load and store (X doubled, pushed and pulled back).
; Entry: X object, D clear. Exit: removed: A the distance, N, Z, C from its compare with $18; otherwise
; A, N, Z, C, V from NegateVelocityX when it ran, else A the side bit and N, Z from it.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept; its tables are read from the disc into this file (@disc).
; @disc load stage 7
; @disc bytes StartAtRandomSpeedTowardPlayerSpeeds 70:BB20 16
; @disc bytes StartAtRandomSpeedTowardPlayerWords 70:BB28 8
StartAtRandomSpeedTowardPlayer:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecPlayerDistanceSum
    and #$07
    tay
    lda StartAtRandomSpeedTowardPlayerSpeeds,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    CALL VecDistanceXToPlayer
    cmp #$18
    bcs @far
    JUMP VecClearObject
@far:
    CALL VecPlayerDistanceSum
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda StartAtRandomSpeedTowardPlayerWords,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original StartFromScreenEdgeByScroll 70:B95F
; WHAT IT DOES: Loads the record, then puts the object at one edge of the screen heading across it: on the left
; edge (X $FFE0, speed $0140, facing left set) when the player's X low byte is $C0 or more, or between $40 and
; $BF when the scroll is not at its right end or the player faces left; otherwise on the right (X $0120, speed
; -$0140). Its Y is the player's, thrown up at -$1000 and moved once, kept at $30 or more.
; HOW: LoadObjectRecord, ScrollNotAtRightEnd, ApplyVelocityY.
; OBJ_X and OBJ_VX are set by 16-bit stores ($FFE0/$0140 or $0120/$FEC0); the player's OBJ_Y word is copied to the object's by one 16-bit load and store; OBJ_VY's high byte alone is set and OBJ_Y's low byte alone is compared and set (8-bit). Y is doubled where used (the calls in between may change it). The exit's A and N, Z are not read and not reproduced.
; Entry: X object, D clear. Exit: A $30 and N, Z clear when the player's Y low byte is below $30; otherwise A the
; player's Y low byte, N, Z, C from its compare with $30; V from ApplyVelocityY; Y 11.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (16-bit accesses), X kept.
StartFromScreenEdgeByScroll:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_X
    cmp #$40
    bcc StartFromScreenEdgeByScroll_at0
    cmp #$C0
    bcs StartFromScreenEdgeByScroll_at1
    jsr ScrollNotAtRightEnd
    bcc StartFromScreenEdgeByScroll_at1
    lda OBJ_FACING_LEFT
    beq StartFromScreenEdgeByScroll_at0
StartFromScreenEdgeByScroll_at1:
    lda #$01
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FFE0
    sta OBJ_X,y
    lda #$0140
    sta OBJ_VX,y
    sep #$20
.a8
    bra StartFromScreenEdgeByScroll_E46
StartFromScreenEdgeByScroll_at0:
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0120
    sta OBJ_X,y
    lda #$FEC0
    sta OBJ_VX,y
    sep #$20
.a8
StartFromScreenEdgeByScroll_E46:
    rep #$20
.a16
    lda OBJ_Y
    sta OBJ_Y,y
    sep #$20
.a8
    lda #$F0
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y
    cmp #$30
    bcs StartFromScreenEdgeByScroll_at2
    lda #$30
    sta OBJ_Y,y
StartFromScreenEdgeByScroll_at2:
    rts

