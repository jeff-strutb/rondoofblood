; Converted from asm/rondo/object/enemies_l6_stage16.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX...) are one word for the
; original's low and high byte arrays: a 16-bit access by the slot doubled (Y, or X pushed and pulled back).

.p816
.include "state.inc"

.export CountThenSpawnInState2, StateFiveOnStatusBit7, LoadThenStartRise, ClearSlotsWhenScrollZero
.export StepListB2A7ThenPlace, CountThenRiseWithFlash, StepListB36AThenCount, CountThenJumpRight
.export StepListB404ThenTimer, StartKindFromTableAtSlot16, JumpAwayThenLand, LoadThenScatterAlongList
.export StepScatterAlongList, LoadThenPlaceAtLeft

.segment "CODE"
.a8
.i8




; @original CountThenSpawnInState2 70:B175
; WHAT IT DOES: In state 2 counts OBJ_WORK_O down; at zero it sets it to $22 and starts a kind $28 object in a free
; slot from $30 at this object's place.
; HOW: DEC, FindFreeSlotFrom30, StartObjectAtPlace.
; Entry: X object. Exit: the last compare, the count, or the start's registers.
CountThenSpawnInState2:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$02
    bne @at0
    lda OBJ_WORK_O,x
    beq @at1
    dec OBJ_WORK_O,x
    rts
@at1:
    lda #$22
    sta OBJ_WORK_O,x
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$28
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original StateFiveOnStatusBit7 70:B1F4
; WHAT IT DOES: An object in a state under 5 whose OBJ_HIT_STATUS has bit 7 set goes to state 5, clears OBJ_SUBSTATE
; and OBJ_HITBOX_ON. (The part after the test ran in no script; it is written from the bytes.)
; HOW: A test, a compare, three stores.
; Entry: X object. Exit: the test, the compare, or A 5.
StateFiveOnStatusBit7:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$05
    bcs @at0
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_HITBOX_ON,x
@at0:
    rts

; @original LoadThenStartRise 70:B20E
; WHAT IT DOES: Loads the object's record, sets its flip byte (OBJ_SPRITE_FLIP) to $80, its Y speed to $FE80 and
; OBJ_WORK_K to $E0.
; HOW: LoadObjectRecord, stores. Word fields of the slot are 16-bit (the slot doubled in Y or X).
; OBJ_VY = $FE80 is one 16-bit store (A, N, Z differ; the next load sets A and the routine returns).
; Entry: X object. Exit: A $E0, N set, Z clear; C and Y from the record.
LoadThenStartRise:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FE80
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$E0
    sta OBJ_WORK_K,x
    rts

; @original ClearSlotsWhenScrollZero 70:B24C
; WHAT IT DOES: When the level's X position high byte and the scroll X low are both zero, clears the objects in slots
; $11 to $4E, sets OBJ_WORK_D to $60 and goes on to the next OBJ_SUBSTATE.
; HOW: Two reads, a loop of ClearObjectInY, a store, an INC.
; Entry: X object. Exit: the OR, or the new OBJ_SUBSTATE's N and Z.
ClearSlotsWhenScrollZero:
.a8
.i8
    lda ScrollXHiScreen
    ora ScrollX
    bne @at0
    ldy #$11
@at1:
    CALL VecClearObjectInY
    iny
    cpy #$4F
    bcc @at1
    lda #$60
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListB2A7ThenPlace 70:B27E
; WHAT IT DOES: Steps the animation list at $B2A7; while it runs the object moves along Y; when it ends the object is
; put at X $007C, Y $0026 relative to its screen, gets frame 0, OBJ_WORK_D $30 and goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, a tail jump into ApplyVelocityY, stores, an INC. Word fields of the slot are 16-bit (the slot doubled in Y or X).
; OBJ_X's low byte alone is set (8-bit); OBJ_Y = $0026 is one 16-bit store (A, N, Z differ; A is loaded next).
; Entry: X object, Y kept unless the step sets it. Exit: as ApplyVelocityY, or the new OBJ_SUBSTATE's N and Z (A $30).
StepListB2A7ThenPlace:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB2A7ThenPlaceListB2A7)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    JUMP VecApplyVelocityY
@at0:
    txa
    asl a
    tay
    lda #$7C
    sta OBJ_X,y
    rep #$20
.a16
    lda #$0026
    sta OBJ_Y,y
    sep #$20
.a8
    stz OBJ_FRAME,x
    lda #$30
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
    rts

; @original CountThenRiseWithFlash 70:B2D4
; WHAT IT DOES: Counts OBJ_WORK_D down; at zero it sets sprite set 4, flash flags $10, OBJ_WORK_D $40 and a Y speed of
; $FFC0 and goes on to the next OBJ_SUBSTATE.
; HOW: DEC, stores, an INC. Word fields of the slot are 16-bit (the slot doubled in Y or X).
; OBJ_VY = $FFC0 is one 16-bit store (A, N, Z differ; the INC after sets N, Z).
; Entry: X object. Exit: the count, or the new OBJ_SUBSTATE's N and Z (A $C0).
CountThenRiseWithFlash:
.a8
.i8
    dec OBJ_WORK_D,x
    beq :+
    JUMP StateMachineWithSoundAndList
    :
    lda #$04
    sta OBJ_SPRITE_SET,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$40
    sta OBJ_WORK_D,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FFC0
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_SUBSTATE,x
    rts

; @original StepListB36AThenCount 70:B2F6
; WHAT IT DOES: Steps the animation list at $B36A and moves the object along Y; counts OBJ_WORK_D down and at zero
; clears OBJ_SPRITE_FLIP, sets OBJ_WORK_E to $40 and goes on to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, ApplyVelocityY, DEC, stores, INC.
; Entry: X object, Y kept unless the step sets it. Exit: the count, or the new OBJ_SUBSTATE's N and Z (A $40).
StepListB36AThenCount:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB36AThenCountListB36A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne @at0
    stz OBJ_SPRITE_FLIP,x
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original CountThenJumpRight 70:B3C8
; WHAT IT DOES: Sets the object's frame to 1 and counts OBJ_WORK_D down; at zero it gives the object an X speed high
; of $12 and a Y speed high of $E0, moves it once, clears its animation step and timer, sets frame 3 and goes on to
; the next OBJ_SUBSTATE.
; HOW: DEC, stores, ApplyVelocity, INC. Word fields of the slot are 16-bit (the slot doubled in Y or X).
; Only the high bytes of OBJ_VX and OBJ_VY are set (the low bytes stay), so these are 8-bit stores by Y doubled.
; Entry: X object. Exit: the count, or the new OBJ_SUBSTATE's N and Z (A 3).
CountThenJumpRight:
.a8
.i8
    lda #$01
    sta OBJ_FRAME,x
    dec OBJ_WORK_D,x
    bne @off25
    txa
    asl a
    tay
    lda #$12
    sta OBJ_VX+1,y
    lda #$E0
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
@off25:
    rts

; @original StepListB404ThenTimer 70:B3EE
; WHAT IT DOES: Steps the animation list at $B404; when it ends, OBJ_WORK_D becomes $48 and the object goes to the
; next OBJ_SUBSTATE.
; HOW: StepObjectFrames, a store, an INC.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or the new OBJ_SUBSTATE's N and Z (A $48) when the
; list ended.
StepListB404ThenTimer:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepListB404ThenTimerListB404)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$48
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StartKindFromTableAtSlot16 70:B54F
; WHAT IT DOES: Takes a kind from the table at $B56B by OBJ_WORK_H, clears the object in slot $16, starts an object of
; that kind there at this object's place, counts OBJ_WORK_H up, sets OBJ_WORK_D to $40 and goes on to the next
; OBJ_SUBSTATE.
; HOW: A table read (bank 70), ClearObjectInY, StartObjectAtPlace, two INCs.
; Entry: X object. Exit: A $40, Y $16, N and Z from the new OBJ_SUBSTATE.
StartKindFromTableAtSlot16:
.a8
.i8
    ldy OBJ_WORK_H,x
    lda StartKindFromTableAtSlot16Table,y
    pha
    ldy #$16
    CALL VecClearObjectInY
    pla
    CALL VecStartObjectAtPlace
    inc OBJ_WORK_H,x
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
    rts

; @original JumpAwayThenLand 70:B5A8
; WHAT IT DOES: OBJ_SUBSTATE 0: clears OBJ_HITBOX_ON, faces the player's side (bit 0 of SideOfPlayer), takes its X
; speed from the table at $B619 by that side and gets a Y speed of $FC00. Later it moves, adds $0020 to its Y speed,
; and once it falls (Y speed high not negative) to a Y low of $94 or more it stops at $94, sets OBJ_HITBOX_ON to 2,
; turns round, flips bit 1 of OBJ_WORK_H, halves OBJ_WORK_K twice and goes to state 2 with OBJ_SUBSTATE 0.
; HOW: SideOfPlayer, table reads (bank 70), ApplyVelocity, a 16-bit add, stores. Word fields of the slot are 16-bit (the slot doubled in Y or X).
; OBJ_VX is one table word copied and OBJ_VY = $FC00 one store, both 16-bit; the fall adds $0020 to OBJ_VY as one 16-bit add (N as the original's high-byte sum, which SEP keeps for BMI; C, V identical; Z differs and is not read); OBJ_Y's low byte alone is compared and set (8-bit).
; Entry: X object. Exit: the last test or store.
JumpAwayThenLand:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    stz OBJ_HITBOX_ON,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    asl a
    tay
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda JumpAwayThenLandVxLo,y
    sta OBJ_VX,x
    lda #$FC00
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    inc OBJ_SUBSTATE,x
    rts
@at0:
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VY,y
    adc #$0020
    sta OBJ_VY,y
    sep #$20
.a8
    bmi @at1
    lda OBJ_Y,y
    cmp #$94
    bcc @at1
    lda #$94
    sta OBJ_Y,y
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_WORK_H,x
    eor #$02
    sta OBJ_WORK_H,x
    lsr OBJ_WORK_K,x
    lsr OBJ_WORK_K,x
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original LoadThenScatterAlongList 70:B6EC
; WHAT IT DOES: In state 0 loads the object's record, sets flash flags $10, gives it a random X speed high of -8 to 7
; and Y speed high of -16 to -1, moves it once, then overwrites the speeds from the two tables at $B73F and $B747 by
; random rows and clears its animation step and timer. In any other state it goes on as StepScatterAlongList (the code
; after the tables).
; HOW: LoadObjectRecord, NextRandom four times, ApplyVelocity, table reads (bank 70), StepObjectFrames,
; ApplyVelocityY, ClearObject. Word fields of the slot are 16-bit (the slot doubled in Y or X).
; The first two speeds set only a high byte (8-bit by Y doubled); the next two are table words copied to OBJ_VX and OBJ_VY by 16-bit load and store (X doubled, pushed and pulled back).
; Entry: X object, Y kept unless the step sets it. Exit: the last instruction's registers.
LoadThenScatterAlongList:
.a8
.i8
    lda OBJ_STATE,x
    beq :+
    jmp StepScatterAlongList
    :
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$10
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda LoadThenScatterAlongListVxLo,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda LoadThenScatterAlongListVyLo,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original StepScatterAlongList 70:B74F
; WHAT IT DOES: Steps the animation list at $B763; when it ends the object is cleared, otherwise it moves along Y (the
; part of LoadThenScatterAlongList after its two speed tables).
; HOW: StepObjectFrames, then ApplyVelocityY or a tail jump into ClearObject.
; Entry: X object, Y kept unless the step sets it. Exit: ended: as the step; else as ApplyVelocityY.
StepScatterAlongList:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepScatterAlongListListB763)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyVelocityY
    rts

; @original LoadThenPlaceAtLeft 70:B782
; WHAT IT DOES: Loads the object's record, sets the raster effect to $0B with argument $BF, puts the object at X
; $0010, Y $00F6 and sets OBJ_WORK_D to $40.
; HOW: LoadObjectRecord, stores. Word fields of the slot are 16-bit (the slot doubled in Y or X).
; OBJ_X = $0010 and OBJ_Y = $00F6 are 16-bit stores (A, N, Z differ; A is loaded next).
; Entry: X object. Exit: A $40.
LoadThenPlaceAtLeft:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$0B
    sta <zRasterEffect
    lda #$BF
    sta <zRasterArg
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0010
    sta OBJ_X,y
    lda #$00F6
    sta OBJ_Y,y
    sep #$20
.a8
    lda #$40
    sta OBJ_WORK_D,x
    rts

; @disc load scene 84
; @disc bytes StepListB2A7ThenPlaceListB2A7 70:B2A7 46
; @disc bytes StepListB36AThenCountListB36A 70:B36A 10
; @disc bytes StepListB404ThenTimerListB404 70:B404 8
; @disc bytes StartKindFromTableAtSlot16Table 70:B56B 16
; @disc bytes JumpAwayThenLandVxLo 70:B619 16
; @disc bytes LoadThenScatterAlongListVxLo 70:B73F 16
; @disc bytes LoadThenScatterAlongListVyLo 70:B747 16
; @disc bytes StepScatterAlongListListB763 70:B763 8
