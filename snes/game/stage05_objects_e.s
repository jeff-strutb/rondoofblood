; stage05_objects_e: asm/rondo/object/stage05_objects_e.s converted for the SA-1 (every routine of the original).
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head. Frame lists and tables the routines read are the
; overlay's own bytes, read from the disc at build time by the `; @disc` lines below (the lists are the pointers StepObjectFrames takes).

.p816
.include "state.inc"
.include "huc.inc"

.export BySubstate0940D81C, PickMinionKind0940, StartMinion0940, EndSummon0940, WaitWhileMinionLives0940
.export DripEmitter0940, SplashOfDrop0940, TrailOfDrop0940, ReadyDoorThenExit0940, ReadyDoorThenTrigger0940
.export ByState0940D9AC, ElevatorWaitForRider0940, HoldPlayerForRide0940, NextStateOfPlatform0940
.export HoldPlayerForOtherRide0940, FloatThenNext0940, RideAndCarryPlayer0940, DriftWithTheCurrent0940
.export MoveAgainstScrollBand0940, SpawnAtScreensEnds0940, FishLeapOut0940, FishFlight0940, FishSink0940

.segment "CODE"
.a8
.i8

; @disc load stage 5
; @disc code BySubstate0940D81CHandlers 71:D82E 3 pick=D834:PickMinionKind0940,D840:StartMinion0940,D878:WaitWhileMinionLives0940
; @disc bytes StartMinion0940Kinds 71:D86D 2
; @disc bytes SplashOfDrop0940List 71:D904 34
; @disc bytes SplashOfDrop0940Dx 71:D925 4
; @disc bytes TrailOfDrop0940List 71:D963 42
; @disc bytes TrailOfDrop0940Offsets 71:D98C 16
; @disc code ByState0940D9ACHandlers 71:D9BE 4 pick=40D2:VecLoadObjectRecord,D9C6:ElevatorWaitForRider0940,DA24:FloatThenNext0940,DA3D:RideAndCarryPlayer0940
; @disc bytes DriftWithTheCurrent0940List 71:DB15 10
; @disc bytes DriftWithTheCurrent0940Ends 71:DB1E 2
; @disc bytes FishLeapOut0940Ys 71:DD3E 4
; @disc bytes FishLeapOut0940Xs 71:DD42 8
; @disc bytes FishFlight0940List 71:DDAD 20
; @disc bytes FishSink0940List 71:DDD9 50
WaitWhileMinionLives0940Kinds = StartMinion0940Kinds

; @original BySubstate0940D81C 71:D81C
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $D82E. The handler address is one 16-bit store into zTemp00; A (the high byte, N, Z) is reproduced with XBA.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate0940D81C:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate0940D81CHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original PickMinionKind0940 71:D834
; WHAT IT DOES: Picks one of two kinds at random and goes to the next substate.
; HOW: NextRandom.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PickMinionKind0940:
.a8
.i8
    CALL VecNextRandom
    and #$01
    sta OBJ_PIECE_PLACE,x
    inc OBJ_SUBSTATE,x
    rts

; @original StartMinion0940 71:D840
; WHAT IT DOES: Starts the picked kind in an empty slot of $34-$37, facing this way, each keeping the other's slot; with none, state 2 ($D86F).
; HOW: A walk of the kinds.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartMinion0940:
.a8
.i8
    ldy OBJ_PIECE_PLACE,x
    lda StartMinion0940Kinds,y
    sta <zTemp00
    ldy #$34
@at0:
    lda OBJ_KIND,y
    beq @at1
    iny
    cpy #$38
    bcc @at0
    bra EndSummon0940
@at1:
    lda <zTemp00
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    txa
    sta OBJ_PIECE_NEXT,y
    tya
    sta OBJ_SWOOP_SPEED_LO,x
    inc OBJ_SUBSTATE,x
    rts

; @original EndSummon0940 71:D86F
; WHAT IT DOES: State 2, substate 0.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
EndSummon0940:
.a8
.i8
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original WaitWhileMinionLives0940 71:D878
; WHAT IT DOES: Once the minion's slot no longer holds its kind, state 2.
; HOW: A compare of the kind.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WaitWhileMinionLives0940:
.a8
.i8
    ldy OBJ_PIECE_PLACE,x
    lda WaitWhileMinionLives0940Kinds,y
    sta <zTemp00
    ldy OBJ_SWOOP_SPEED_LO,x
    lda OBJ_KIND,y
    cmp <zTemp00
    bne EndSummon0940
    rts

; @original DripEmitter0940 71:D88B
; WHAT IT DOES: State 0 loads it off the right with a wait. Every wait starts a kind $3C drop with a random argument in an empty slot of $30-$33.
; HOW: ClearObjectInY, StartObjectAtPlace, NextRandom. Its start position word OBJ_X is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DripEmitter0940:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0120
    sta OBJ_X,y
    sep #$20
    .a8
    lda #$20
    sta OBJ_PIECE_NEXT,x
    rts
@at0:
    dec OBJ_PIECE_NEXT,x
    bne @at2
    lda #$E0
    sta OBJ_PIECE_NEXT,x
    ldy #$30
@at1:
    lda OBJ_KIND,y
    beq @at3
    iny
    cpy #$34
    bcc @at1
@at2:
    rts
@at3:
    CALL VecClearObjectInY
    lda #$3C
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$07
    sta OBJ_START_ARG,y
    rts

; @original SplashOfDrop0940 71:D8CB
; WHAT IT DOES: State 0 loads it. While its drop (OBJ_WORK_D) is kind $3C, steps the list at $D904 with the frame's X offset; else cleared.
; HOW: StepObjectFrames. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SplashOfDrop0940:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$02
    sta OBJ_HITBOX_DY,x
    rts
@at0:
    ldy OBJ_PIECE_NEXT,x
    lda OBJ_KIND,y
    cmp #$3C
    beq @at1
    JUMP VecClearObject
@at1:
    rep #$20
    .a16
    lda #.loword(SplashOfDrop0940List)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at2
    JUMP VecClearObject
@at2:
    lda OBJ_FRAME,x
    sec
    sbc #$8A
    tay
    lda SplashOfDrop0940Dx,y
    sta OBJ_HITBOX_DX,x
    rts

; @original TrailOfDrop0940 71:D929
; WHAT IT DOES: As SplashOfDrop0940 with the list at $D963 and both offsets.
; HOW: StepObjectFrames. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
TrailOfDrop0940:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    ldy OBJ_PIECE_NEXT,x
    lda OBJ_KIND,y
    cmp #$3C
    beq @at1
    JUMP VecClearObject
@at1:
    rep #$20
    .a16
    lda #.loword(TrailOfDrop0940List)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at2
    JUMP VecClearObject
@at2:
    lda OBJ_FRAME,x
    sec
    sbc #$8E
    asl a
    tay
    lda TrailOfDrop0940Offsets,y
    sta OBJ_HITBOX_DX,x
    lda TrailOfDrop0940Offsets+1,y
    sta OBJ_HITBOX_DY,x
    rts

; @original ReadyDoorThenExit0940 71:D99C
; WHAT IT DOES: Sets the door ready and runs ExitWhenDoorHit093A.
; HOW: A store and a tail jump.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ReadyDoorThenExit0940:
.a8
.i8
    lda #$01
    sta PlayerDoorReady
    JUMP ExitWhenDoorHit093A

; @original ReadyDoorThenTrigger0940 71:D9A4
; WHAT IT DOES: Sets the door ready and runs the stage trigger object ($8AFC).
; HOW: A store and a tail jump.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: as StageTriggerObjectB (a tail jump into the stage overlay at $8000; the result);
; no caller reads more (it ends an object's handler).
ReadyDoorThenTrigger0940:
.a8
.i8
    lda #$01
    sta PlayerDoorReady
    JUMP StageTriggerObjectB

; @original ByState0940D9AC 71:D9AC
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $D9BE. The handler address is one 16-bit store into zTemp00; A (the high byte, N, Z) is reproduced with XBA.
; Entry: X the object. Exit: as the handler leaves them.
ByState0940D9AC:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ByState0940D9ACHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original ElevatorWaitForRider0940 71:D9C6
; WHAT IT DOES: A platform: frame 7 for odd numbers. Once the player stands on it ($30 by $16), starts a kind $33 below and: even numbers sink at $0140 with a wait; others at $DA19.
; HOW: ContactWithPlayer. OBJ_VY is a 16-bit store ($0140).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). With a rider it runs on into
; HoldPlayerForRide0940 with A $80, or goes to HoldPlayerForOtherRide0940 with the new object's slot.
ElevatorWaitForRider0940:
.a8
.i8
    TST_KEEP $01, {OBJ_START_ARG,x}
    beq @at0
    lda #$07
    sta OBJ_FRAME,x
@at0:
    lda #$30
    sta <zTemp08
    lda #$16
    sta <zTemp09
    CALL ContactWithPlayer
    bcc NextStateOfPlatform0940_at0
    ldy #$10
    CALL VecClearObjectInY
    lda #$33
    CALL VecStartObjectAtPlace
    TST_KEEP $01, {OBJ_START_ARG,x}
    bne HoldPlayerForOtherRide0940
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$0140
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$01
    sta OBJ_PIECE_NEXT,x
    lda #$80
    sta OBJ_PIECE_PLACE,x

; @original HoldPlayerForRide0940 71:DA02
; WHAT IT DOES: The player's piece place A, start pose 2 and swoop count 0; loop flag bit 0, then on ($DA15).
; HOW: Stores.
; Entry: A the player's piece place, X the object. Exit: X and Y kept; HoldPlayerForOtherRide0940 reads Y after it
; (it keeps the new object's slot). It runs on into NextStateOfPlatform0940.
HoldPlayerForRide0940:
.a8
.i8
    sta OBJ_PIECE_PLACE
    lda #$02
    sta PlayerStartPose
    stz OBJ_SWOOP_SPEED_LO
    lda OBJ_LOOP_FLAGS,x
    ora #$01
    sta OBJ_LOOP_FLAGS,x

; @original NextStateOfPlatform0940 71:DA15
; WHAT IT DOES: Goes on.
; HOW: An increment.
; Entry: X the object. Exit: X and Y kept; its callers read no other register after it.
NextStateOfPlatform0940:
.a8
.i8
    inc OBJ_STATE,x
NextStateOfPlatform0940_at0:
    rts

; @original HoldPlayerForOtherRide0940 71:DA19
; WHAT IT DOES: Holds the player with $40 ($DA02), marks the other object's argument and goes on.
; HOW: HoldPlayerForRide0940.
; Entry: X the object, Y the other object's slot. Exit: X kept; no caller reads more (it ends an object's handler).
; The state goes on twice: once in HoldPlayerForRide0940, which runs on into NextStateOfPlatform0940 before it
; returns, and once more after, as the bytes do.
HoldPlayerForOtherRide0940:
.a8
.i8
    lda #$40
    jsr HoldPlayerForRide0940
    lda #$01
    sta OBJ_START_ARG,y
    bra NextStateOfPlatform0940

; @original FloatThenNext0940 71:DA24
; WHAT IT DOES: With the player's weight, floats to Y $9C; the wait over, on.
; HOW: FloatToLine0940.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FloatThenNext0940:
.a8
.i8
    lda #$30
    sta <zTemp08
    lda #$16
    sta <zTemp09
    CALL ContactWithPlayer
    lda #$9C
    CALL FloatToLine0940
    dec OBJ_PIECE_PLACE,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original RideAndCarryPlayer0940 71:DA3D
; WHAT IT DOES: Follows the scroll bands ($DB20), floats to Y $9C and drifts ($DAC6). After its wait, a standing player is pushed along, with a dip as they step on.
; HOW: ContactWithPlayer and zPlayerPush. OBJ_VX is a 16-bit copy into zPushXLo-Hi and OBJ_VY a 16-bit store ($0140); OBJ_Y's low byte alone is compared (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RideAndCarryPlayer0940:
.a8
.i8
    jsr MoveAgainstScrollBand0940
    lda #$9C
    CALL FloatToLine0940
    jsr DriftWithTheCurrent0940
    lda OBJ_PIECE_PLACE,x
    beq @at0
    dec OBJ_PIECE_PLACE,x
    rts
@at0:
    lda #$30
    sta <zTemp08
    lda #$16
    sta <zTemp09
    CALL ContactWithPlayer
    bcs @at2
    lda OBJ_PIECE_NEXT,x
    beq @at1
    lda #$08
    sta OBJ_PIECE_PLACE,x
@at1:
    stz OBJ_PIECE_NEXT,x
    rts
@at2:
    lda <zPlayerPush
    ora #$10
    and #$F9
    sta <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sta <zPushXLo
    sep #$20
    .a8
    lda OBJ_PIECE_NEXT,x
    bne @at3
    lda OBJ_Y,y
    cmp #$9C
    bne @at3
    rep #$20
    .a16
    lda #$0140
    sta OBJ_VY,y
    sep #$20
    .a8
@at3:
    lda #$01
    sta OBJ_PIECE_NEXT,x
    rts

; @original DriftWithTheCurrent0940 71:DAC6
; WHAT IT DOES: Steps the list at $DB15 (odd numbers' frames 6 on). At the argument's end frame turns back at -$0190; else eases toward rest from the left, and moves sideways.
; HOW: ApplyVelocityX. The list pointer zTemp10-11 is one 16-bit store. OBJ_VX is a 16-bit store ($FE70), a 16-bit add of 4 (N from the word is the original's N from the high byte) and a 16-bit clear.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; RideAndCarryPlayer0940 reads no register after it.
DriftWithTheCurrent0940:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(DriftWithTheCurrent0940List)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at1
    ldy OBJ_START_ARG,x
    beq @at0
    lda OBJ_FRAME,x
    clc
    adc #$06
    sta OBJ_FRAME,x
@at0:
    lda OBJ_FRAME,x
    cmp DriftWithTheCurrent0940Ends,y
    bne @at1
    inc OBJ_SWOOP_SPEED_LO,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FE70
    sta OBJ_VX,y
    sep #$20
    .a8
    bra @at2
@at1:
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VX,y
    adc #$0004
    sta OBJ_VX,y
    sep #$20
    .a8
    bmi @at2
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
@at2:
    CALL VecApplyVelocityX
    rts

; @original MoveAgainstScrollBand0940 71:DB20
; WHAT IT DOES: Moves the object against its scroll band's movement this frame, in X and Y.
; HOW: The band's scroll less the main one, subtracted from the position. OBJ_X and OBJ_Y are each one 16-bit subtract of the band's step sign-extended to 16 bits (the borrow of the fraction subtract kept in C into the X one; the Y one starts with SEC as the original does). ScrollX/ScrollBgx/ScrollY/ScrollBgy low bytes are byte data. zTemp10 (scratch) is not written.
; Entry: X the object. Exit: X kept; RideAndCarryPlayer0940 reads no register after it.
MoveAgainstScrollBand0940:
.a8
.i8
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    phx
    tya
    asl a
    tax
    lda ScrollXFrac,y
    sec
    sbc ScrollBandFirst,y
    sta <zTemp00
    lda ScrollX,x
    sbc ScrollBgx,x
    sta <zTemp01
    lda ScrollYFrac,y
    sec
    sbc ScrollBandFourth,y
    sta <zTemp02
    sta ScrollBandYFracStep,y
    lda ScrollY,x
    sbc ScrollBgy,x
    sta <zTemp03
    plx
    txa
    asl a
    tay
    lda OBJ_X_FRAC,x
    sec
    sbc <zTemp00
    sta OBJ_X_FRAC,x
    rep #$20
    .a16
    lda <zTemp01
    and #$00FF
    bit #$0080
    beq @at0
    ora #$FF00
@at0:
    pha
    lda OBJ_X,y
    sbc 1,s
    sta OBJ_X,y
    pla
    sep #$20
    .a8
    lda OBJ_Y_FRAC,x
    sec
    sbc <zTemp02
    sta OBJ_Y_FRAC,x
    rep #$20
    .a16
    lda <zTemp03
    and #$00FF
    bit #$0080
    beq @at1
    ora #$FF00
@at1:
    pha
    sec
    lda OBJ_Y,y
    sbc 1,s
    sta OBJ_Y,y
    pla
    sep #$20
    .a8
    rts

; @original SpawnAtScreensEnds0940 71:DCC6
; WHAT IT DOES: On map screens other than 0 and 3, every wait starts a kind $46 object in a free slot from $20; the next wait is this one's argument, or $20 before screen 3.
; HOW: FindFreeSlotFrom20.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SpawnAtScreensEnds0940:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda ScrollXHiScreen
    beq @at2
    cmp #$03
    beq @at2
    lda OBJ_PIECE_NEXT,x
    beq @at1
    dec OBJ_PIECE_NEXT,x
    rts
@at1:
    CALL VecFindFreeSlotFrom20
    bcc @at2
    lda #$46
    sta OBJ_KIND,y
    lda OBJ_START_ARG,x
    sta OBJ_PIECE_NEXT,x
    lda ScrollXHiScreen
    cmp #$03
    bcs @at2
    lda #$20
    sta OBJ_PIECE_NEXT,x
@at2:
    rts

; @original FishLeapOut0940 71:DCFD
; WHAT IT DOES: State 0: loads it with attribute $8F at a random place, facing the player, leaping at -$0A with sound $98. Later at $DD4A.
; HOW: Position tables. OBJ_VY is a 16-bit store ($F680); the low bytes of OBJ_X and OBJ_Y alone are stored (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Later states go to
; FishFlight0940 with the state. Y at SoundCommand (a tail jump) is passed as 0: it only pushes and pulls it back
; (Jeff, 2026-11-28).
FishLeapOut0940:
.a8
.i8
    lda OBJ_STATE,x
    bne FishFlight0940
    CALL VecLoadObjectRecord
    lda #$8F
    sta OBJ_SPRITE_ATTR,x
    CALL VecNextRandom
    and #$03
    tay
    phx
    txa
    asl a
    tax
    lda FishLeapOut0940Ys,y
    sta OBJ_Y,x
    plx
    CALL VecNextRandom
    and #$07
    tay
    phx
    txa
    asl a
    tax
    lda FishLeapOut0940Xs,y
    sta OBJ_X,x
    plx
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$F680
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$40
    sta OBJ_FALL_LO,x
    lda #$98
    JUMP VecSoundCommand

; @original FishFlight0940 71:DD4A
; WHAT IT DOES: State 1: a hit turns it into sprite set 3 rising slowly; else its paling counts out, at Y $A0-$AF bursting debris, moving and falling while the list at $DDAD steps. Later at $DDC0.
; HOW: StartDebrisBurst. The list pointer zTemp10-11 is one 16-bit store. OBJ_VY is a 16-bit store ($FE80); OBJ_Y's low byte alone is tested (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: A the state (not 0), X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at
; SoundCommand and StartDebrisBurst is passed as 0: each only pushes and pulls it back, and nothing reads it after
; (Jeff, 2026-11-28).
FishFlight0940:
.a8
.i8
    dec a
    beq @lb639
    jmp FishSink0940
@lb639:
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_HITBOX_ON,x
    lda #$03
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FE80
    sta OBJ_VY,y
    sep #$20
    .a8
    inc OBJ_STATE,x
    rts
@at0:
    lda OBJ_FALL_LO,x
    beq @at1
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc #$8C
    sta OBJ_SPRITE_ATTR,x
    dec OBJ_FALL_LO,x
@at1:
    txa
    asl a
    tay
    lda OBJ_Y,y
    and #$F0
    cmp #$A0
    bne @at2
    lda #$23
    CALL VecSoundCommand
    CLA_KEEP
    CALL StartDebrisBurst
    lda #$8F
    sta OBJ_SPRITE_ATTR,x
@at2:
    CALL VecApplyVelocity
    CALL VecApplyGravity
    rep #$20
    .a16
    lda #.loword(FishFlight0940List)
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original FishSink0940 71:DDC0
; WHAT IT DOES: Palette $8B, moves down and is cleared when the list at $DDD9 ends.
; HOW: ApplyVelocityY. The list pointer zTemp10-11 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FishSink0940:
.a8
.i8
    lda #$8B
    sta OBJ_SPRITE_ATTR,x
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #.loword(FishSink0940List)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    rts

