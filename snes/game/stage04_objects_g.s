; Stage 4's (the overlay of sectors 07DA-07E0) object handlers: asm/rondo/object/stage04_objects_g.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached as 16-bit words through the doubled slot.

.p816
.include "state.inc"
.include "huc.inc"

.export FallPaleAndLand07DE, PictureByRise07DE, DebrisWithSound07DE
.export RestThenRise07DE, RestOffEdge07DE, WalkThenChoose07DE
.export ChooseGhoulAttack07DE, WalkSpeedByFacing07DE, ThrowAtListEnd07DE
.export LeapAndBounce07DE, SlowAndLandAfterLeap07DE, DieRisingThenFall07DE
.export SinkPaleAndClear07DE, DroppedBoneRise07DE, DieCheckThenByState07DE
.export DieWhenHit07DECFB3, EnterAtRandomEdge07DE

.segment "CODE"
.a8
.i8

; @disc load stage 4
; @disc bytes PictureByRise07DEList 71:CCD6 17
; @disc bytes RestThenRise07DEList 71:CD4C 9
; @disc bytes WalkThenChoose07DEList 71:CD4C 9
; @disc bytes WalkThenChoose07DESpeeds 71:CD9B 4
; @disc bytes ChooseGhoulAttack07DEChoices 71:CE04 16
; @disc bytes WalkSpeedByFacing07DESpeeds 71:CE14 4
; @disc bytes ThrowAtListEnd07DEList 71:CE40 13
; @disc bytes LeapAndBounce07DEBounces 71:CE7C 4
; @disc bytes SlowAndLandAfterLeap07DESlows 71:CEE2 4
; @disc bytes SinkPaleAndClear07DEList 71:CF27 49
; @disc bytes DroppedBoneRise07DESpeeds 71:CF8D 4
; @disc bytes DroppedBoneRise07DEList 71:CF91 5
; @disc code DieCheckThenByState07DEStates 71:CFAB 4 map=4000:69,6000:6A,8000:6B pick=CFE2:EnterAtRandomEdge07DE,D029:BatSwoop07DF,D0B8:FallBurstAtLine07DF,CF0E:SinkPaleAndClear07DE
; @disc bytes EnterAtRandomEdge07DESides 71:D01D 8
; @disc bytes EnterAtRandomEdge07DERows 71:D025 4

; @original FallPaleAndLand07DE 71:CC92
; WHAT IT DOES: While OBJ_WORK_H counts down, a palette from $8C by it. At Y $D0-$DF bursts debris ($CCE7). Lands (height 8) to
; the next state; then shows frame $79 or steps ($CCC0).
; HOW: StopOnLanding with SpriteFlipMask 8. OBJ_Y's low byte alone is tested (byte data); Y is kept for StopOnLanding.
; Entry: X the object, Y as the dispatch left it (StopOnLanding's column when it is not falling pale). Exit: X kept; no
; caller reads more (it ends an object's handler). It runs on into PictureByRise07DE.
FallPaleAndLand07DE:
.a8
.i8
    lda OBJ_FALL_LO,x
    beq FallPaleAndLand07DE_at0
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    clc
    adc #$8C
    sta OBJ_SPRITE_ATTR,x
    dec OBJ_FALL_LO,x
FallPaleAndLand07DE_at0:
    phx
    txa
    asl a
    tax
    lda OBJ_Y,x
    plx
    and #$F0
    cmp #$D0
    bne FallPaleAndLand07DE_at1
    jsr DebrisWithSound07DE
FallPaleAndLand07DE_at1:
    lda #$08
    sta <SpriteFlipMask
    CALL VecStopOnLanding
    bcc PictureByRise07DE
    stz OBJ_SUBSTATE,x
    inc OBJ_STATE,x

; @original PictureByRise07DE 71:CCC0
; WHAT IT DOES: Frame $79 while falling; while rising, steps the list at $CCD6.
; HOW: The sign of the Y speed. The list pointer zTemp10-11 is one 16-bit store. The sign of OBJ_VY is a 16-bit load (N identical; A and Z are not read after).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PictureByRise07DE:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bmi PictureByRise07DE_at0
    lda #$79
    sta OBJ_FRAME,x
    rts
PictureByRise07DE_at0:
    rep #$20
    .a16
    lda #.loword(PictureByRise07DEList)
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original DebrisWithSound07DE 71:CCE7
; WHAT IT DOES: Sound $23 on the first screen and a debris burst with count 0.
; HOW: A tail jump to StartDebrisBurst.
; Entry: X the object, Y kept through the calls. Exit: as StartDebrisBurst (a tail jump) with A 0: true (C set) when
; all six started; Y kept.
DebrisWithSound07DE:
.a8
.i8
    lda #$23
    CALL VecSoundIfOnFirstScreen
    lda #$00
    JUMP StartDebrisBurst

; @original RestThenRise07DE 71:CCF0
; WHAT IT DOES: Substate 0: stops with a wait of $20 and clears the object far off the screen. Then steps the list at $CD4C and,
; the wait over, faces the player and goes on; checks the ground ($CD55).
; HOW: Substate branches. The list pointer zTemp10-11 is one 16-bit store. OBJ_VX is a 16-bit clear; OBJ_X's high byte (zero and sign) and low byte are tested as bytes.
; Entry: X the object, Y as the dispatch left it (the frame list's step keeps it when it holds, and it reaches the
; probe). Exit: X kept; no caller reads more (it ends an object's handler).
RestThenRise07DE:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne RestThenRise07DE_at3
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    lda #$20
    sta OBJ_PIECE_PLACE,x
    inc OBJ_SUBSTATE,x
    lda OBJ_X+1,y
    beq RestThenRise07DE_at2
    bmi RestThenRise07DE_at1
    lda OBJ_X,y
    cmp #$40
    bcc RestThenRise07DE_at0
    JUMP VecClearObject
RestThenRise07DE_at0:
    rts
RestThenRise07DE_at1:
    lda OBJ_X,y
    cmp #$C0
    bcs RestThenRise07DE_at2
    JUMP VecClearObject
RestThenRise07DE_at2:
    rts
RestThenRise07DE_at3:
    rep #$20
    .a16
    lda #.loword(RestThenRise07DEList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PIECE_PLACE,x
    bne RestThenRise07DE_at4
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$40
    sta OBJ_PIECE_PLACE,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
RestThenRise07DE_at4:
    jmp RestOffEdge07DE

; @original RestOffEdge07DE 71:CD55
; WHAT IT DOES: Without ground below (probe $2B), stops and goes to state 3.
; HOW: ProbeTerrain with SpriteFlipMask 8. OBJ_VX and OBJ_VY are cleared by two 16-bit stores.
; Entry: X the object; Y and C as the step before left them (the probe's column and carry). Exit: X kept; no caller
; reads more (it ends an object's handler).
RestOffEdge07DE:
.a8
.i8
    lda #$08
    sta <SpriteFlipMask
    lda #$2B
    CALL VecProbeTerrain
    and #$01
    bne RestOffEdge07DE_at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$03
    sta OBJ_STATE,x
RestOffEdge07DE_at0:
    rts

; @original WalkThenChoose07DE 71:CD74
; @stop CD9B
; WHAT IT DOES: Steps the list at $CD4C and walks the way it faces while OBJ_PIECE_PLACE counts; at zero chooses ($CD9F).
; HOW: A speed table by facing; then the ground check. The list pointer zTemp10-11 is one 16-bit store. OBJ_VX is a 16-bit store of the table's speed word.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkThenChoose07DE:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(RestThenRise07DEList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_PIECE_PLACE,x
    beq ChooseGhoulAttack07DE
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WalkThenChoose07DESpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityX
    jmp RestOffEdge07DE

; @original ChooseGhoulAttack07DE 71:CD9F
; WHAT IT DOES: Faces the player, stops, and by a random table goes to state 6, to state 4, or leaps (state 7) walking on
; ($CDF2).
; HOW: NextRandom's high bits. OBJ_VX is a 16-bit clear; the leap's OBJ_VY is a 16-bit store ($FE00).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). For a leap it runs on into
; WalkSpeedByFacing07DE.
ChooseGhoulAttack07DE:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecNextRandom
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda ChooseGhoulAttack07DEChoices,y
    beq ChooseGhoulAttack07DE_at0
    dec a
    beq ChooseGhoulAttack07DE_at1
    bra ChooseGhoulAttack07DE_at2
ChooseGhoulAttack07DE_at0:
    lda #$06
    sta OBJ_STATE,x
    rts
ChooseGhoulAttack07DE_at1:
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
ChooseGhoulAttack07DE_at2:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$16
    sta OBJ_HITBOX_HALF_W,x
    lda #$08
    sta OBJ_HITBOX_HALF_H,x
    lda #$74
    sta OBJ_FRAME,x
    stz OBJ_WORK_K,x
    lda #$07
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x

; @original WalkSpeedByFacing07DE 71:CDF2
; WHAT IT DOES: The X speed the table gives for the facing.
; HOW: Two loads. OBJ_VX is a 16-bit store of the table's speed word.
; Entry: X the object. Exit: X kept; its callers read no register after it.
WalkSpeedByFacing07DE:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WalkSpeedByFacing07DESpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    rts

; @original ThrowAtListEnd07DE 71:CE18
; WHAT IT DOES: Steps the list at $CE40; at its end starts a kind $2F object facing the same way and goes to state 4. Then the
; ground check.
; HOW: FindFreeSlotFrom30 and StartObjectAtPlace. The list pointer zTemp10-11 is one 16-bit store.
; Entry: X the object, Y as the dispatch left it (it reaches the calls below). Exit: X kept; no caller reads more (it
; ends an object's handler).
ThrowAtListEnd07DE:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ThrowAtListEnd07DEList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne ThrowAtListEnd07DE_at1
    CALL VecFindFreeSlotFrom30
    bcc ThrowAtListEnd07DE_at0
    lda #$2F
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
ThrowAtListEnd07DE_at0:
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
ThrowAtListEnd07DE_at1:
    jmp RestOffEdge07DE

; @original LeapAndBounce07DE 71:CE4D
; @stop CE7C
; WHAT IT DOES: Substate 0: on landing takes the walking speed and bounces up to twice by the table; then substate 1 ($CE80).
; HOW: StopOnLanding with height $0A. OBJ_VY is a 16-bit store of the table's word.
; Entry: X the object; Y and C as the dispatch left them (StopOnLanding's column and carry). Exit: X kept; no caller
; reads more (it ends an object's handler).
LeapAndBounce07DE:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne SlowAndLandAfterLeap07DE
    lda #$0A
    CALL VecStopOnLanding
    bcc LeapAndBounce07DE_at0
    jsr WalkSpeedByFacing07DE
    lda OBJ_WORK_K,x
    cmp #$02
    bcs LeapAndBounce07DE_at1
    lda OBJ_WORK_K,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LeapAndBounce07DEBounces,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_WORK_K,x
LeapAndBounce07DE_at0:
    rts
LeapAndBounce07DE_at1:
    inc OBJ_SUBSTATE,x
    rts

; @original SlowAndLandAfterLeap07DE 71:CE80
; WHAT IT DOES: Slows the X speed and moves with the ground. Stopped, hit a wall or fallen off: hops up in state 3 ($CEA9) or
; rests ($CECD).
; HOW: MoveAndLand with height $0A. OBJ_VX plus the table's word is one 16-bit add; the original's test of the sum's two bytes ORed is Z of the 16-bit result, taken before X is restored.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SlowAndLandAfterLeap07DE:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    clc
    lda OBJ_VX,x
    adc SlowAndLandAfterLeap07DESlows,y
    sta OBJ_VX,x
    sep #$20
    .a8
    beq SlowAndLandAfterLeap07DE_z
    plx
    lda #$0A
    CALL VecMoveAndLand
    bcs SlowAndLandAfterLeap07DE_at0
    and #$01
    beq SlowAndLandAfterLeap07DE_at1
    rts
SlowAndLandAfterLeap07DE_z:
    plx
SlowAndLandAfterLeap07DE_at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    lda #$FD00
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$0C
    sta OBJ_HITBOX_HALF_W,x
    lda #$10
    sta OBJ_HITBOX_HALF_H,x
    lda #$03
    sta OBJ_STATE,x
    rts
SlowAndLandAfterLeap07DE_at1:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original DieRisingThenFall07DE 71:CEE6
; WHAT IT DOES: Substate 0 starts a rise of -4; later bursts at Y $D0-$DF, falls, and shows the falling picture.
; HOW: Into PictureByRise07DE. OBJ_VY is a 16-bit store ($FC00); OBJ_Y's low byte alone is tested.
; Entry: X the object, Y as the dispatch left it (the debris sound's Y). Exit: X kept; no caller reads more (it ends an
; object's handler). It runs on into PictureByRise07DE.
DieRisingThenFall07DE:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne DieRisingThenFall07DE_at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FC00
    sta OBJ_VY,y
    sep #$20
    .a8
    inc OBJ_SUBSTATE,x
    rts
DieRisingThenFall07DE_at0:
    phx
    txa
    asl a
    tax
    lda OBJ_Y,x
    plx
    and #$F0
    cmp #$D0
    bne DieRisingThenFall07DE_at1
    jsr DebrisWithSound07DE
DieRisingThenFall07DE_at1:
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocity
    jmp PictureByRise07DE

; @original SinkPaleAndClear07DE 71:CF0E
; WHAT IT DOES: Palette $8B, moves down the Y speed and clears the object when the list at $CF27 ends.
; HOW: ApplyVelocityY and StepObjectFrames. The list pointer zTemp10-11 is one 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SinkPaleAndClear07DE:
.a8
.i8
    lda #$8B
    sta OBJ_SPRITE_ATTR,x
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #.loword(SinkPaleAndClear07DEList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne SinkPaleAndClear07DE_at0
    JUMP VecClearObject
SinkPaleAndClear07DE_at0:
    rts

; @original DroppedBoneRise07DE 71:CF58
; WHAT IT DOES: State 0: sound $25, loads the record, rises one step and takes the X speed by facing. Later steps the list at
; $CF91 and moves sideways.
; HOW: Stores and tail jumps. The list pointer zTemp10-11 is one 16-bit store. Only the high byte of OBJ_VY is stored (byte data); OBJ_VX is a 16-bit store of the table's word.
; Entry: X the object, Y as the dispatch left it (the sound's Y in state 0). Exit: X kept; no caller reads more (it
; ends an object's handler).
DroppedBoneRise07DE:
.a8
.i8
    lda OBJ_STATE,x
    bne DroppedBoneRise07DE_at0
    lda #$25
    CALL VecSoundIfOnFirstScreen
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$F5
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda DroppedBoneRise07DESpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    rts
DroppedBoneRise07DE_at0:
    rep #$20
    .a16
    lda #.loword(DroppedBoneRise07DEList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    JUMP VecApplyVelocityX

; @original DieCheckThenByState07DE 71:CF96
; WHAT IT DOES: Takes a killing hit ($CFB3) and goes to the state's handler.
; HOW: A table of handlers at $CFAB. The handler address is one 16-bit store into zTemp00; A (the high byte, N, Z) is reproduced with XBA.
; Entry: X the object. Exit: as the handler leaves them.
DieCheckThenByState07DE:
.a8
.i8
    jsr DieWhenHit07DECFB3
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda DieCheckThenByState07DEStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original DieWhenHit07DECFB3 71:CFB3
; WHAT IT DOES: A hit under state 3 turns it into sprite set 3 rising slowly, without a hit box, in state 3.
; HOW: Stores. OBJ_VY is a 16-bit store ($FEFE).
; Entry: X the object. Exit: X kept; DieCheckThenByState07DE reads no register after it.
DieWhenHit07DECFB3:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq DieWhenHit07DECFB3_at0
    lda OBJ_STATE,x
    cmp #$03
    bcs DieWhenHit07DECFB3_at0
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FEFE
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$03
    sta OBJ_STATE,x
DieWhenHit07DECFB3_at0:
    rts

; @original EnterAtRandomEdge07DE 71:CFE2
; WHAT IT DOES: Loads the record; a random speed and X from one of two sides, a random Y, facing the player.
; HOW: Tables by NextRandom. OBJ_VX and OBJ_X are 16-bit stores of the table's words; OBJ_Y's low byte alone is stored.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
EnterAtRandomEdge07DE:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    sta OBJ_PIECE_NEXT,x
    and #$01
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda EnterAtRandomEdge07DESides,y
    sta OBJ_VX,x
    lda EnterAtRandomEdge07DESides+2,y
    sta OBJ_X,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$03
    tay
    lda EnterAtRandomEdge07DERows,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_Y,y
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rts
