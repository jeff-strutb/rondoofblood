; Converted from asm/rondo/object/enemies_l6_stage10.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX...) are one word for the
; original's low and high byte arrays: reached as 16-bit words with the slot doubled in Y.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export LoadThenStartTwoScripts, ClearSlot4EUnlessCamera18, CountThenSoleScriptAndSound, CountScriptsThenStepList
.export StartScriptWhenCountInTable, RiseThenPlaceWithSound, RiseThenCueMusic, SpawnInFreeSlotEvery30
.export StepListB697ThenStopY, RiseThenPlaceAndDrop, StepListB728ThenRiseSlowly, LoadThenFallAndFlash
.export StepListC103ThenPickAim, StepListC170ThenMoveAlongAngle, StepListC192ThenClear, StartFirstObjectWhenCamera2

.segment "CODE"
.a8
.i8

; @original LoadThenStartTwoScripts 70:B28D
; WHAT IT DOES: Loads the object's record, puts it at Y $FFC0 and starts the scripts $82 in slot 5 and $AF in slot 8.
; HOW: LoadObjectRecord, StartScriptSlotKind1 twice. OBJ_Y = $FFC0 is one 16-bit store.
; Entry: X object. Exit: A and Y the last script, N and Z from the object index.
LoadThenStartTwoScripts:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FFC0
    sta OBJ_Y,y
    sep #$20
    .a8
    phx
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$AF
    ldx #$08
    CALL VecStartScriptSlotKind1
    plx
    rts

; @original ClearSlot4EUnlessCamera18 70:B2CB
; WHAT IT DOES: Unless the camera mode is $18, clears the object in slot $4E, sets OBJ_WORK_E to $40 and goes on to
; the next OBJ_SUBSTATE.
; HOW: A compare, ClearObjectInY, a store, an INC.
; Entry: X object. Exit: the compare, or the new OBJ_SUBSTATE's N and Z (A $40).
ClearSlot4EUnlessCamera18:
.a8
.i8
    lda CameraMode
    cmp #$18
    beq @at0
    ldy #$4E
    CALL VecClearObjectInY
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original CountThenSoleScriptAndSound 70:B2E0
; WHAT IT DOES: Counts OBJ_WORK_E down; at zero it starts the sole script 0 in slot 3, sends sound $E4, sets its flags
; to $81, OBJ_WORK_E to $60 and zTemp $9E to 4 and goes on to the next OBJ_SUBSTATE.
; HOW: DEC, StartSoleScriptSlot, SoundCommand, stores, an INC.
; Entry: X object. Exit: see the wrapper.
CountThenSoleScriptAndSound:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    phx
    lda #$00
    ldx #$03
    CALL VecStartSoleScriptSlot
    plx
    lda #$E4
    CALL VecSoundCommand
    lda #$81
    sta OBJ_SCROLL_BAND,x
    lda #$60
    sta OBJ_WORK_E,x
    lda #$04
    sta <zRasterStage
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original CountScriptsThenStepList 70:B3BE
; WHAT IT DOES: Runs StartScriptWhenCountInTable, then steps the animation list at $B3D2; when it ends the object goes
; to the next OBJ_SUBSTATE.
; HOW: StartScriptWhenCountInTable, StepObjectFrames, an INC. The list pointer is one 16-bit store.
; Entry: X object, Y kept unless a callee sets it. Exit: the step, or the new OBJ_SUBSTATE's N and Z when the list
; ended.
CountScriptsThenStepList:
.a8
.i8
    jsr StartScriptWhenCountInTable
    rep #$20
    .a16
    lda #.loword(CountScriptsThenStepListListB3D2)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StartScriptWhenCountInTable 70:B3ED
; WHAT IT DOES: While OBJ_WORK_F is not negative it counts it up and looks its old value up in the eight-byte table at
; $B40D; when found at index n it starts script $98 plus n in slot 5.
; HOW: A search loop, StartScriptSlotKind1.
; Entry: X object. Exit: the compare, or the script start's registers.
StartScriptWhenCountInTable:
.a8
.i8
    lda OBJ_WORK_F,x
    bmi @at0
    inc OBJ_WORK_F,x
    ldy #$00
@at2:
    cmp StartScriptWhenCountInTableLimits,y
    beq @at1
    iny
    cpy #$08
    bcc @at2
@at0:
    rts
@at1:
    tya
    clc
    adc #$98
    phx
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    rts

; @original RiseThenPlaceWithSound 70:B415
; WHAT IT DOES: Moves the object along Y by its speed and takes $0010 off its Y speed. When its Y high byte is $FE it
; sends sound $E7, sets its flags to $81, frame $1D, puts it at X $0000, Y $FFE0, gives it X speed $0400 and Y speed
; $0600 (high bytes) and goes on to the next OBJ_SUBSTATE.
; HOW: ApplyVelocityY, a 16-bit subtract, SoundCommand, stores, an INC. OBJ_VY gets $10 subtracted as one 16-bit subtract; OBJ_Y's high byte alone is compared (byte data); OBJ_X, OBJ_Y are 16-bit stores and the high bytes of OBJ_VY, OBJ_VX alone are set; Y is kept (SLOT2/YKEEP; the compare's flags are kept).
; Entry: X object, Y kept for the sound's push. Exit: see the wrapper.
RiseThenPlaceWithSound:
.a8
.i8
    CALL VecApplyVelocityY
    SLOT2
    rep #$20
    .a16
    sec
    lda OBJ_VY,y
    sbc #$0010
    sta OBJ_VY,y
    sep #$20
    .a8
    lda OBJ_Y+1,y
    cmp #$FE
    YKEEP
    beq :+
    jmp @at0
    :
    lda #$E7
    CALL VecSoundCommand
    lda #$80
    sta OBJ_SCROLL_BAND,x
    lda #$1D
    sta OBJ_FRAME,x
    SLOT2
    rep #$20
    .a16
    lda #$0000
    sta OBJ_X,y
    lda #$FFE0
    sta OBJ_Y,y
    sep #$20
    .a8
    lda #$06
    sta OBJ_VY+1,y
    lda #$04
    sta OBJ_VX+1,y
    YKEEP
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original RiseThenCueMusic 70:B45F
; WHAT IT DOES: Moves the object along Y and takes $0030 off its Y speed. Once the speed's high byte is negative it
; steps the animation list at $B4AA; when that ends it sets bit 4 of zField8E, sends sound $FF, clears bits 3 and 4,
; plays the music again (CdPlayAgain), sets bit 2, clears zTemp $9E and OBJ_HITBOX_ON to 2, clears its animation step
; and timer, goes on to the next state and clears OBJ_SUBSTATE.
; HOW: ApplyVelocity, a 16-bit subtract, StepObjectFrames, SoundCommand, CdPlayAgain, stores. OBJ_VY gets $30 subtracted as one 16-bit subtract (N identical for the bpl); Y is kept (SLOT2/YKEEP). The list pointer is one 16-bit store.
; Entry: X object, Y kept unless the step sets it. Exit: see the wrapper.
RiseThenCueMusic:
.a8
.i8
    CALL VecApplyVelocity
    SLOT2
    rep #$20
    .a16
    sec
    lda OBJ_VY,y
    sbc #$0030
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
    bpl @at0
    rep #$20
    .a16
    lda #.loword(RiseThenCueMusicListB4AA)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    SMB_KEEP 4, <zField8E
    lda #$FF
    CALL VecSoundCommand
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    lda <zField8E
    ora #$04
    sta <zField8E
    stz <zRasterStage
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SpawnInFreeSlotEvery30 70:B5AB
; WHAT IT DOES: Counts OBJ_WORK_M down; at zero it sets it to $1E, looks for an empty slot from $18 to $1F, clears it
; and starts a kind $26 object there at this object's place.
; HOW: DEC, a search loop, ClearObjectInY, StartObjectAtPlace.
; Entry: X object. Exit: the count, the compare, or the start's registers.
SpawnInFreeSlotEvery30:
.a8
.i8
    lda OBJ_WORK_M,x
    beq @at0
    dec OBJ_WORK_M,x
    rts
@at0:
    lda #$1E
    sta OBJ_WORK_M,x
    ldy #$18
@off10:
    lda OBJ_KIND,y
    beq @at1
    iny
    cpy #$20
    bcc @off10
    rts
@at1:
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    rts

; @original StepListB697ThenStopY 70:B680
; WHAT IT DOES: Steps the animation list at $B697; when it ends, the object's Y speed is cleared and it goes to the
; next OBJ_SUBSTATE.
; HOW: StepObjectFrames, then stores and an increment. OBJ_VY is zeroed as one 16-bit store; Y is kept (SLOT2/YKEEP). The list pointer is one 16-bit store.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or the new OBJ_SUBSTATE's N and Z when the list
; ended.
StepListB697ThenStopY:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StepListB697ThenStopYListB697)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    SLOT2
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original RiseThenPlaceAndDrop 70:B6B6
; WHAT IT DOES: Moves the object along Y by its speed and takes $0018 off its Y speed. When its Y high byte is $FE it
; puts the object at X $0070, Y $FFC0, gives it X speed $0030 and Y speed $0400, sets its flags to $81 and zTemp $9E
; to 4 and goes on to the next OBJ_SUBSTATE.
; HOW: ApplyVelocityY, a 16-bit subtract, stores, an INC. OBJ_VY gets $18 subtracted as one 16-bit subtract; OBJ_Y's high byte alone is compared (byte data, its flags are the exit's); OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are set by 16-bit stores; A = 4 is reloaded before the inc as the original leaves it.
; Entry: X object. Exit: the compare, or the new OBJ_SUBSTATE's N and Z (A 4).
RiseThenPlaceAndDrop:
.a8
.i8
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
    .a16
    sec
    lda OBJ_VY,y
    sbc #$0018
    sta OBJ_VY,y
    sep #$20
    .a8
    lda OBJ_Y+1,y
    cmp #$FE
    beq :+
    jmp @at0
    :
    lda #$81
    sta OBJ_SCROLL_BAND,x
    lda #$04
    sta <zRasterStage
    rep #$20
    .a16
    lda #$0070
    sta OBJ_X,y
    lda #$FFC0
    sta OBJ_Y,y
    lda #$0030
    sta OBJ_VX,y
    lda #$0400
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$04
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepListB728ThenRiseSlowly 70:B702
; WHAT IT DOES: Steps the animation list at $B728; while it runs the object moves and its Y speed loses $0010 a frame;
; when it ends the object goes to the next OBJ_SUBSTATE.
; HOW: StepObjectFrames, ApplyVelocity, a 16-bit subtract, an INC. OBJ_VY gets $10 subtracted as one 16-bit subtract (C V N identical; A = the high byte and Z reproduced by xba); Y is kept (SLOT2/YKEEP). The list pointer is one 16-bit store.
; Entry: X object, Y kept unless the step sets it. Exit: the subtract's, or the new OBJ_SUBSTATE's N and Z.
StepListB728ThenRiseSlowly:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StepListB728ThenRiseSlowlyListB728)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    CALL VecApplyVelocity
    SLOT2
    rep #$20
    .a16
    sec
    lda OBJ_VY,y
    sbc #$0010
    sta OBJ_VY,y
    sep #$20
    .a8
    xba
    YKEEP
    rts
@at0:
    inc OBJ_SUBSTATE,x
    rts

; @original LoadThenFallAndFlash 70:BF4F
; WHAT IT DOES: In state 0 loads the object's record and sets flags 1, frame $59, X speed $00C0, Y speed $0030 and
; OBJ_WORK_E $34. Later it adds $0008 to its Y speed, moves, sets its flash flags to $10 while OBJ_WORK_E is under
; $10, counts OBJ_WORK_E down and clears the object at zero.
; HOW: LoadObjectRecord, a 16-bit add, ApplyVelocity, DEC, ClearObject. OBJ_VX and OBJ_VY are set by 16-bit stores, and OBJ_VY gets $08 added as one 16-bit add; Y is kept (SLOT2/YKEEP).
; Entry: X object. Exit: the record's registers and A $34 in state 0; else the count.
LoadThenFallAndFlash:
.a8
.i8
    lda OBJ_STATE,x
    bne @off2C
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_SCROLL_BAND,x
    lda #$59
    sta OBJ_FRAME,x
    SLOT2
    rep #$20
    .a16
    lda #$00C0
    sta OBJ_VX,y
    lda #$0030
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
    lda #$34
    sta OBJ_WORK_E,x
    rts
@off2C:
    SLOT2
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0008
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
    CALL VecApplyVelocity
    lda OBJ_WORK_E,x
    cmp #$10
    bcs @at0
    lda #$10
    sta OBJ_SPRITE_ATTR,x
@at0:
    dec OBJ_WORK_E,x
    bne @at1
    JUMP VecClearObject
@at1:
    rts

; @original StepListC103ThenPickAim 71:C0C6
; WHAT IT DOES: Steps the animation list at $C103; when it ends the object picks OBJ_WORK_D: half the time the angle
; to the player, otherwise a random $00 to $7F plus the byte the table at $C088 gives for the player's side; it then
; clears OBJ_WORK_E and OBJ_WORK_F, sets OBJ_HITBOX_ON to 2 and goes on to the next state.
; HOW: StepObjectFrames, NextRandom, SideOfPlayer, AngleToPlayer, stores, an INC. The list pointer is one 16-bit store.
; Entry: X object, Y kept unless the step sets it. Exit: the step, or the new state's N and Z (A 2) when the list
; ended.
StepListC103ThenPickAim:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StepListC103ThenPickAimListC103)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    CALL VecNextRandom
    and #$01
    beq @at1
    CALL VecSideOfPlayer
    and #$01
    tay
    CALL VecNextRandom
    and #$7F
    clc
    adc StepListC103ThenPickAimSteps,y
    sta OBJ_WORK_D,x
    bra @at2
@at1:
    CALL VecAngleToPlayer
    sta OBJ_WORK_D,x
@at2:
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepListC170ThenMoveAlongAngle 71:C126
; WHAT IT DOES: Steps the animation list at $C170, sets the object's speed from its angle OBJ_WORK_D with the length
; OBJ_WORK_E:OBJ_WORK_F, moves it and adds $000C to the length. When the object in slot $10 is in state 6 or more, or
; this object's OBJ_HIT_STATUS has bit 7 set, it clears its animation step and timer and goes on to the next state
; (and writes 0 to the byte at $0002 plus its slot).
; HOW: StepObjectFrames, SetVelocityFromAngle, ApplyVelocity, a 16-bit add, stores, an INC. The list pointer is one 16-bit store.
; Entry: X object, Y kept unless the step sets it. Exit: the last test, or the new state's N and Z.
StepListC170ThenMoveAlongAngle:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StepListC170ThenMoveAlongAngleListC170)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    clc
    adc #$0C
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc #$00
    sta OBJ_WORK_E,x
    lda OBJ_STATE+16
    cmp #$06
    bcs @off3D
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
@off3D:
    ; (the original's STZ to $0002 plus the slot lands on the video chip's ports: a stray write, dropped)
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepListC192ThenClear 71:C181
; WHAT IT DOES: Steps the animation list at $C192; when it ends the object is cleared.
; HOW: StepObjectFrames, a tail jump into ClearObject. The list pointer is one 16-bit store.
; Entry: X object, Y kept unless the step sets it. Exit: as the step.
StepListC192ThenClear:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StepListC192ThenClearListC192)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @off10
    JUMP VecClearObject
@off10:
    rts

; @original StartFirstObjectWhenCamera2 71:C334
; WHAT IT DOES: When the level's Y high byte is 2, the scroll Y low is under $30 and the first object's state and
; OBJ_SUBSTATE are both 0, it sets that object's OBJ_WORK_E to $40 and OBJ_WORK_F to $10 and this object goes to the
; next state.
; HOW: Compares and stores, an INC.
; Entry: X object. Exit: the last compare or load, or the new state's N and Z (A $10).
StartFirstObjectWhenCamera2:
.a8
.i8
    lda ScrollYHiScreen
    cmp #$02
    bne @at0
    lda ScrollY
    cmp #$30
    bcs @at0
    lda OBJ_STATE
    ora OBJ_SUBSTATE
    bne @at0
    lda #$40
    sta OBJ_WORK_E
    lda #$10
    sta OBJ_WORK_F
    inc OBJ_STATE,x
@at0:
    rts

; @disc load scene 69
; @disc bytes CountScriptsThenStepListListB3D2 70:B3D2 28
; @disc bytes StartScriptWhenCountInTableLimits 70:B40D 16
; @disc bytes RiseThenCueMusicListB4AA 70:B4AA 10
; @disc bytes StepListB697ThenStopYListB697 70:B697 32
; @disc bytes StepListB728ThenRiseSlowlyListB728 70:B728 8
; @disc bytes StepListC103ThenPickAimListC103 71:C103 36
; @disc bytes StepListC103ThenPickAimSteps 71:C088 18
; @disc bytes StepListC170ThenMoveAlongAngleListC170 71:C170 18
; @disc bytes StepListC192ThenClearListC192 71:C192 16
