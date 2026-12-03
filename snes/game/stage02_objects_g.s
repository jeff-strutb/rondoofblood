; Stage 2's (the overlay of sectors 051B-051F) object handlers: asm/rondo/object/stage02_objects_g.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export ChainHeadByState051B, SetUpFlyingHead051B, AimFlyingHead051B
.export PlaceFlyingBody051B, FlyingHeadParts051B, FlyingHeadSwell051B
.export FlyingHeadShrink051B, DripFromBody051B, KillHeadWhenBodyHit051B
.export MoveWithScroll051B, FlyingHeadFall051B, SplashBesideBody051B
.export ClearWhenSlotBelowGone051B, RisingBubblePicture051B, StepBubbleList051B
.export RiseAndClearAtListEnd051B

.segment "CODE"
.a8
.i8

; @disc load stage 2
; @disc code ChainHeadByState051BStates 71:D4FF 5 map=4000:69,6000:6A,8000:6B pick=D509:SetUpFlyingHead051B,D547:AimFlyingHead051B,D678:FlyingHeadSwell051B,D6BF:FlyingHeadShrink051B,D76F:FlyingHeadFall051B
; @disc bytes SetUpFlyingHead051BList 71:D4C4 5
; @disc bytes FlyingHeadParts051BList0 71:D4C4 5
; @disc bytes FlyingHeadParts051BList1 71:D4C9 7
; @disc bytes FlyingHeadParts051BList2 71:D4D0 11
; @disc bytes DripFromBody051BOffsets 71:D72C 8
; @disc bytes FlyingHeadFall051BList 71:D4D0 11
; @disc bytes StepBubbleList051BList 71:D4DB 15


; @original ChainHeadByState051B 71:D4EA
; WHAT IT DOES: Checks the head for a hit ($D734) and goes to the state's handler.
; HOW: A table of handlers at $D4FF.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object, Y as the dispatch left it (the sound's Y when the body is hit). Exit: as the handler leaves
; them.
ChainHeadByState051B:
.a8
.i8
    jsr KillHeadWhenBodyHit051B
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ChainHeadByState051BStates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original SetUpFlyingHead051B 71:D509
; WHAT IT DOES: State 0 of the two-slot flier: loads the record, starts the body's list in the next slot, sets the angle, swing
; speed and counts, and makes the next slot kind $4A.
; HOW: LoadObjectRecord, StepObjectFrames and ClearObject on slot X+1.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SetUpFlyingHead051B:
.a8
.i8
    CALL VecLoadObjectRecord
    inx
    rep #$20
.a16
    lda #.loword(SetUpFlyingHead051BList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    dex
    lda #$C0
    sta OBJ_PIECE_PLACE,x
    lda #$00
    sta OBJ_SWOOP_SPEED_LO,x
    lda #$20
    sta OBJ_SWOOP_SPEED_HI,x
    lda #$00
    sta OBJ_FALL_LO,x
    lda #$10
    sta OBJ_RAIN_COUNT,x
    lda #$40
    sta OBJ_KNOCK_FORWARD,x
    lda #$01
    sta OBJ_KNOCK_FORWARD,x
    inx
    CALL VecClearObject
    dex
    lda #$4A
    sta OBJ_KIND+1,x
    rts

; @original AimFlyingHead051B 71:D547
; WHAT IT DOES: State 1: moves the parts ($D60E) unless the head is gone; with II newly pressed, copies the swing sizes to the
; next slot, aims at the player from there, sets a velocity of $0140 that way, turns it back when rising leftward and
; starts a count of $30. Then moves as $D59C.
; HOW: AngleToPlayer from slot X+1, SetVelocityFromAngle.
; 16-bit: zTemp00, OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It runs on into
; PlaceFlyingBody051B.
AimFlyingHead051B:
.a8
.i8
    jsr FlyingHeadParts051B
    lda OBJ_SUBSTATE,x
    cmp #$02
    bne :+
    jmp PlaceFlyingBody051B
    :
    TST_KEEP $02, <zPadPressed
    bne :+
    jmp PlaceFlyingBody051B
    :
    lda OBJ_SWOOP_SPEED_LO,x
    sta OBJ_SWOOP_SPEED_LO+1,x
    lda OBJ_SWOOP_SPEED_HI,x
    sta OBJ_SWOOP_SPEED_HI+1,x
    lda OBJ_FALL_LO,x
    sta OBJ_FALL_LO+1,x
    lda OBJ_RAIN_COUNT,x
    sta OBJ_RAIN_COUNT+1,x
    inx
    CALL VecAngleToPlayer
    dex
    sta OBJ_WORK_J,x
    rep #$20
.a16
    lda #$0140
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_J,x
    CALL VecSetVelocityFromAngle
    SLOT2F
    rep #$20
.a16
    lda OBJ_VX,y
    sep #$20
.a8
    YKEEP
    bpl AimFlyingHead051B_at0
    CALL VecNegateVelocityX
AimFlyingHead051B_at0:
    SLOT2F
    rep #$20
.a16
    lda OBJ_VX,y
    sep #$20
.a8
    YKEEP
    bpl AimFlyingHead051B_at1
    CALL VecNegateVelocityY
AimFlyingHead051B_at1:
    lda #$30
    sta OBJ_WORK_K,x
    inc OBJ_STATE,x

; @original PlaceFlyingBody051B 71:D59C
; WHAT IT DOES: Places the next slot on the cosine and sine of the angle at the swing sizes from the head, after moving the head
; with the camera, and advances the angle unless the head is gone.
; HOW: ScaleByCosine and ScaleBySine into X+1.
; 16-bit: zTemp00, OBJ_X, OBJ_Y as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the object. Exit: X kept; its callers read no register after it.
PlaceFlyingBody051B:
.a8
.i8
    inx
    jsr MoveWithScroll051B
    dex
    lda OBJ_SWOOP_SPEED_HI,x
    xba
    lda OBJ_SWOOP_SPEED_LO,x
    rep #$20
.a16
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_PIECE_PLACE,x
    CALL VecScaleByCosine
    SLOT2F
    lda <zPlaneRowsLeft
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:
    clc
    adc OBJ_X,y
    sta OBJ_X+2,y
    sep #$20
.a8
    YKEEP
    lda OBJ_RAIN_COUNT,x
    xba
    lda OBJ_FALL_LO,x
    rep #$20
.a16
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_PIECE_PLACE,x
    CALL VecScaleBySine
    SLOT2F
    lda <zPlaneRowsLeft
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:
    clc
    adc OBJ_Y,y
    sta OBJ_Y+2,y
    sep #$20
.a8
    YKEEP
    lda OBJ_SUBSTATE,x
    cmp #$02
    beq PlaceFlyingBody051B_at2
    lda OBJ_KNOCK_FORWARD,x
    clc
    adc OBJ_PIECE_NEXT,x
    sta OBJ_PIECE_NEXT,x
    lda OBJ_KNOCK_FORWARD,x
    adc OBJ_PIECE_PLACE,x
    sta OBJ_PIECE_PLACE,x
PlaceFlyingBody051B_at2:
    rts

; @original FlyingHeadParts051B 71:D60E
; WHAT IT DOES: Drips ($D6E7). Substate 0 steps the body's list and, five hits taken, remembers the substate and goes to
; substate 2, speeding the angle when health is low. Substate 1 steps another list the same way. Substate 2 steps
; the third list and, at its end, goes back.
; HOW: StepObjectFrames on slot X+1; the hit count of X+1.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; its callers read no register after it.
FlyingHeadParts051B:
.a8
.i8
    jsr DripFromBody051B
    lda OBJ_SUBSTATE,x
    bne FlyingHeadParts051B_at2
    inx
    rep #$20
.a16
    lda #.loword(SetUpFlyingHead051BList)
    sta <zTemp10
    sep #$20
.a8
FlyingHeadParts051B_at0:
    CALL VecStepObjectFrames
    dex
    lda OBJ_HIT_TAKEN+1,x
    cmp #$05
    bcc FlyingHeadParts051B_at1
    lda OBJ_SUBSTATE,x
    sta OBJ_WORK_L,x
    lda #$02
    sta OBJ_SUBSTATE,x
    lda OBJ_HEALTH+1,x
    cmp #$04
    bcs FlyingHeadParts051B_at1
    lda #$C0
    sta OBJ_KNOCK_FORWARD,x
    lda #$02
    sta OBJ_KNOCK_FORWARD,x
    lda #$01
    sta OBJ_WORK_L,x
FlyingHeadParts051B_at1:
    rts
FlyingHeadParts051B_at2:
    dec a
    bne FlyingHeadParts051B_at3
    inx
    rep #$20
.a16
    lda #.loword(FlyingHeadParts051BList1)
    sta <zTemp10
    sep #$20
.a8
    bra FlyingHeadParts051B_at0
FlyingHeadParts051B_at3:
    inx
    rep #$20
.a16
    lda #.loword(FlyingHeadParts051BList2)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    dex
    cmp #$00
    bne FlyingHeadParts051B_at4
    stz OBJ_ANIM_TIMER,x
    stz OBJ_ANIM_STEP,x
    lda OBJ_WORK_L,x
    sta OBJ_SUBSTATE,x
FlyingHeadParts051B_at4:
    rts

; @original FlyingHeadSwell051B 71:D678
; WHAT IT DOES: State 2: moves the parts and the body; unless the head is gone, grows the swing sizes by the velocity and, its
; count over, turns the velocity back and goes on.
; HOW: 16-bit adds of VX into the two swing words.
; Entry: X the object. Exit: X kept; FlyingHeadShrink051B reads no register after it.
FlyingHeadSwell051B:
.a8
.i8
    jsr FlyingHeadParts051B
    jsr PlaceFlyingBody051B
    lda OBJ_SUBSTATE,x
    cmp #$02
    beq FlyingHeadSwell051B_at0
    SLOT2F
    lda OBJ_SWOOP_SPEED_HI,x
    xba
    lda OBJ_SWOOP_SPEED_LO,x
    rep #$20
.a16
    clc
    adc OBJ_VX,y
    sep #$20
.a8
    sta OBJ_SWOOP_SPEED_LO,x
    xba
    sta OBJ_SWOOP_SPEED_HI,x
    lda OBJ_RAIN_COUNT,x
    xba
    lda OBJ_FALL_LO,x
    rep #$20
.a16
    clc
    adc OBJ_VX,y
    sep #$20
.a8
    sta OBJ_FALL_LO,x
    xba
    sta OBJ_RAIN_COUNT,x
    YKEEP
    dec OBJ_WORK_K,x
    bne FlyingHeadSwell051B_at0
    CALL VecNegateVelocityX
    CALL VecNegateVelocityY
    lda #$30
    sta OBJ_WORK_K,x
    inc OBJ_STATE,x
FlyingHeadSwell051B_at0:
    rts

; @original FlyingHeadShrink051B 71:D6BF
; WHAT IT DOES: State 3: as state 2 until the next, then back to state 1 with the swing sizes taken from the next slot.
; HOW: A call and four copies.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlyingHeadShrink051B:
.a8
.i8
    jsr FlyingHeadSwell051B
    lda OBJ_STATE,x
    cmp #$04
    bcc FlyingHeadShrink051B_at0
    lda #$01
    sta OBJ_STATE,x
    lda OBJ_SWOOP_SPEED_LO+1,x
    sta OBJ_SWOOP_SPEED_LO,x
    lda OBJ_SWOOP_SPEED_HI+1,x
    sta OBJ_SWOOP_SPEED_HI,x
    lda OBJ_FALL_LO+1,x
    sta OBJ_FALL_LO,x
    lda OBJ_RAIN_COUNT+1,x
    sta OBJ_RAIN_COUNT,x
FlyingHeadShrink051B_at0:
    rts

; @original DripFromBody051B 71:D6E7
; WHAT IT DOES: Every fourth frame, a kind $4B drop beside the next slot at one of eight offsets, 12 above.
; HOW: FindFreeSlotFrom30 and NextRandom.
; 16-bit: zTemp00, OBJ_X, OBJ_Y as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the object. Exit: X kept; its callers read no register after it.
DripFromBody051B:
.a8
.i8
    TST_KEEP $03, <zWaveCounter
    beq @far4
    jmp DripFromBody051B_at0
@far4:
    CALL VecFindFreeSlotFrom30
    bcs @far3
    jmp DripFromBody051B_at0
@far3:
    phy
    CALL VecNextRandom
    and #$07
    asl a
    tay
    rep #$20
.a16
    lda DripFromBody051BOffsets,y
    sta <zTemp00
    sep #$20
.a8
    ply
    lda #$4B
    sta OBJ_KIND,y
    SLOT2F
    phx
    lda 2,s
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X+2,y
    clc
    adc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda OBJ_Y+1,x
    xba
    lda OBJ_Y+2,y
    rep #$20
.a16
    clc
    adc #$FFF4
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    YKEEP
DripFromBody051B_at0:
    rts

; @original KillHeadWhenBodyHit051B 71:D734
; WHAT IT DOES: Under state 4, a hit on the next slot sounds $83, records the event and goes to state 4 with the next slot's hit
; box off.
; HOW: SoundCommand and RecordObjectEvent.
; Entry: X the object, Y the dispatch's (the sound's Y). Exit: X kept; ChainHeadByState051B reads no register after it.
KillHeadWhenBodyHit051B:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$04
    bcs KillHeadWhenBodyHit051B_at0
    lda OBJ_HIT_STATUS+1,x
    and #$80
    beq KillHeadWhenBodyHit051B_at0
    lda #$83
    CALL VecSoundCommand
    CALL VecRecordObjectEvent
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_HITBOX_ON+1,x
KillHeadWhenBodyHit051B_at0:
    rts

; @original MoveWithScroll051B 71:D756
; WHAT IT DOES: Adds the camera's signed X speed to the object's X.
; HOW: A signed 8-bit add to the 16-bit X.
; Entry: X the object (the body). Exit: X kept; PlaceFlyingBody051B reads no register after it.
MoveWithScroll051B:
.a8
.i8
    SLOT2F
    lda ScrollSpeedX
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    sep #$20
.a8
    YKEEP
    rts

; @original FlyingHeadFall051B 71:D76F
; WHAT IT DOES: State 4: substate 0 starts the next slot falling at $0100 without loop flag bit 0. Then drips, splashes ($D7C6),
; steps the next slot's list and moves it down, flickering; off the bottom both slots are cleared.
; HOW: ApplyVelocityY on slot X+1.
; 16-bit: OBJ_VY, zTemp10, OBJ_Y as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlyingHeadFall051B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne FlyingHeadFall051B_at0
    stz OBJ_ANIM_TIMER+1,x
    stz OBJ_ANIM_STEP+1,x
    SLOT2F
    rep #$20
.a16
    lda #$0100
    sta OBJ_VY+2,y
    sep #$20
.a8
    YKEEP
    inc OBJ_SUBSTATE,x
    lda OBJ_LOOP_FLAGS+1,x
    and #$FE
    sta OBJ_LOOP_FLAGS+1,x
    rts
FlyingHeadFall051B_at0:
    jsr DripFromBody051B
    jsr SplashBesideBody051B
    inx
    rep #$20
.a16
    lda #.loword(FlyingHeadParts051BList2)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    dex
    lda #$10
    ora OBJ_SPRITE_ATTR+1,x
    sta OBJ_SPRITE_ATTR+1,x
    SLOT2F
    rep #$20
.a16
    lda OBJ_Y+2,y
    sep #$20
.a8
    YKEEP
    xba
    cmp #$01
    beq FlyingHeadFall051B_at1
    xba
    cmp #$F0
    bcs FlyingHeadFall051B_at1
    rts
FlyingHeadFall051B_at1:
    CALL VecClearObject
    inx
    CALL VecClearObject
    dex
    rts

; @original SplashBesideBody051B 71:D7C6
; WHAT IT DOES: One frame in eight, a kind $9D splash in a free slot within 8 of the next slot each way.
; HOW: Two signed random offsets.
; 16-bit: zTemp00, zTemp02, OBJ_X, OBJ_Y as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; FlyingHeadFall051B reads no register after it.
SplashBesideBody051B:
.a8
.i8
    lda <zWaveCounter
    and #$07
    cmp #$06
    beq @far2
    jmp SplashBesideBody051B_at2
@far2:
    CALL VecFindFreeSlotFrom30
    bcs @far1
    jmp SplashBesideBody051B_at2
@far1:
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:
    sta <zTemp00
    sep #$20
.a8
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:
    sta <zTemp02
    sep #$20
.a8
    SLOT2F
    phx
    lda 2,s
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X+2,y
    clc
    adc <zTemp00
    sta OBJ_X,x
    lda OBJ_Y+2,y
    clc
    adc <zTemp02
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    YKEEP
    lda #$9D
    sta OBJ_KIND,y
SplashBesideBody051B_at2:
    rts

; @original ClearWhenSlotBelowGone051B 71:D81B
; WHAT IT DOES: State 0 loads the record; later clears the object once the slot below holds no object.
; HOW: The kind of slot X-1.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ClearWhenSlotBelowGone051B:
.a8
.i8
    lda OBJ_STATE,x
    bne ClearWhenSlotBelowGone051B_at0
    JUMP VecLoadObjectRecord
ClearWhenSlotBelowGone051B_at0:
    lda OBJ_KIND-1,x
    bne ClearWhenSlotBelowGone051B_at1
    JUMP VecClearObject
ClearWhenSlotBelowGone051B_at1:
    rts

; @original RisingBubblePicture051B 71:D82C
; WHAT IT DOES: State 0 loads the record as sprite set 6, then steps ($D839); later rises ($D845).
; HOW: A branch by state.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). In state 0 it runs on into
; StepBubbleList051B.
RisingBubblePicture051B:
.a8
.i8
    lda OBJ_STATE,x
    bne RiseAndClearAtListEnd051B
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x

; @original StepBubbleList051B 71:D839
; WHAT IT DOES: Steps the list at $D4DB.
; HOW: StepObjectFrames.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: the step (Z the list ended); RiseAndClearAtListEnd051B tests only Z.
StepBubbleList051B:
.a8
.i8
    rep #$20
.a16
    lda #.loword(StepBubbleList051BList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rts

; @original RiseAndClearAtListEnd051B 71:D845
; WHAT IT DOES: Rises one dot, steps the list and clears the object at its end.
; HOW: StepBubbleList051B.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RiseAndClearAtListEnd051B:
.a8
.i8
    SLOT2X
    dec OBJ_Y,x
    XKEEP
    jsr StepBubbleList051B
    bne RiseAndClearAtListEnd051B_at0
    JUMP VecClearObject
RiseAndClearAtListEnd051B_at0:
    rts
