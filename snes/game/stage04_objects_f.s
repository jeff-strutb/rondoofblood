; Stage 4's (the overlay of sectors 07DA-07E0) object handlers: asm/rondo/object/stage04_objects_f.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export AdvanceWhenRiderHit07DE, FollowCarrier07DE, RaiseSixSegments07DE
.export HomingOnPlayer07DE, CountThenClear07DE, ByState07DEC934
.export SegmentWaitForBody07DE, SegmentSwing07DE, PlaceAlongChain07DE
.export ByState07DECA31, FaceFrameTowardPlayer07DE, EmitFourThenWait07DE
.export EmitOneOfEight07DE, FindEmptyOf20to27_07DE, AscendHitThenByState07DE
.export CountRiseTime07DE, DieWhenHit07DE, SetUpGhost07DE
.export RandomPlaceByScroll07DE, ShiftByScrollDirection07DE, SwayAndRise07DE
.export GhostDrift07DE

.segment "CODE"
.a8
.i8

; @disc load stage 4
; @disc bytes RaiseSixSegments07DEList 71:C8BC 13
; @disc bytes HomingOnPlayer07DEList 71:C922 9
; @disc code ByState07DEC934States 71:C946 3 map=4000:69,6000:6A,8000:6B pick=40D2:VecLoadObjectRecord,C94C:SegmentWaitForBody07DE,C976:SegmentSwing07DE
; @disc bytes SegmentWaitForBody07DEFrames 71:C970 6
; @disc bytes SegmentSwing07DEPulls 71:C9F6 8
; @disc code ByState07DECA31States 71:CA43 2 map=4000:69,6000:6A,8000:6B pick=40D2:VecLoadObjectRecord,CA47:FaceFrameTowardPlayer07DE
; @disc bytes EmitOneOfEight07DEKinds 71:CAA9 8
; @disc code AscendHitThenByState07DEStates 71:CADC 10 map=4000:69,6000:6A,8000:6B pick=CB42:SetUpGhost07DE,CBCB:SwayAndRise07DE,CBFC:GhostDrift07DE,CC92:FallPaleAndLand07DE,CCF0:RestThenRise07DE,CD74:WalkThenChoose07DE,CE18:ThrowAtListEnd07DE,CE4D:LeapAndBounce07DE,CEE6:DieRisingThenFall07DE,CF0E:SinkPaleAndClear07DE
; @disc bytes SetUpGhost07DELives 71:CB72 8
; @disc bytes RandomPlaceByScroll07DEX 71:CB9C 8
; @disc bytes RandomPlaceByScroll07DEY 71:CBA4 4
; @disc bytes ShiftByScrollDirection07DESteps 71:CBC7 4
; @disc bytes GhostDrift07DELeaps 71:CC79 16
; @disc bytes GhostDrift07DEList 71:CC89 9

; Mine: none (the slot doubled in X or Y, old register on the stack; flags kept). SLOT2F and YKEEP (slot.inc) are the same for Y := 2 * X.
; They reach ONE byte of a word (byte data); the words that carry, copy or clear are worked on as 16-bit.

; @original AdvanceWhenRiderHit07DE 71:C829
; WHAT IT DOES: On the first screen follows its rider ($C83D); once the object OBJ_START_ARG names is hit, goes on.
; HOW: A read of that object's hit type.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
AdvanceWhenRiderHit07DE:
.a8
.i8
    SLOT2F
    lda OBJ_X+1,y
    YKEEP
    bne AdvanceWhenRiderHit07DE_at0
    jsr FollowCarrier07DE
    ldy OBJ_START_ARG,x
    lda OBJ_HIT_TAKEN,y
    beq AdvanceWhenRiderHit07DE_at0
    inc OBJ_STATE,x
AdvanceWhenRiderHit07DE_at0:
    rts

; @original FollowCarrier07DE 71:C83D
; WHAT IT DOES: With an argument under $80, on the first screen: takes the place of the object it names and moves down 4.
; HOW: CopyObjectPlaceBack and a tail jump to ApplyVelocityY. 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; its callers read no register after it.
FollowCarrier07DE:
.a8
.i8
    lda OBJ_START_ARG,x
    bmi FollowCarrier07DE_at0
    SLOT2F
    rep #$20
.a16
    lda OBJ_X,y
    ora OBJ_Y,y
    and #$FF00                  ; the high bytes of both, ORed
    sep #$20
.a8
    YKEEP
    bne FollowCarrier07DE_at0
    ldy OBJ_START_ARG,x
    CALL VecCopyObjectPlaceBack
    SLOT2F
    lda #$04
    sta OBJ_VY+1,y
    YKEEP
    JUMP VecApplyVelocityY
FollowCarrier07DE_at0:
    rts

; @original RaiseSixSegments07DE 71:C859
; WHAT IT DOES: Follows its rider (argument $FF bobs first) and steps the list at $C8BC. At its end: next state with a wait of $F0,
; a hit box and 3 health, and six kind $35 segments two slots on, with their numbers, waits $03 up by 8 and parent.
; HOW: A loop of ClearObjectInY and StartObjectAtPlace. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RaiseSixSegments07DE:
.a8
.i8
    jsr FollowCarrier07DE
    lda OBJ_START_ARG,x
    cmp #$FF
    bne RaiseSixSegments07DE_at0
    CALL BobSlowlyOnCosine07DD
RaiseSixSegments07DE_at0:
    rep #$20
.a16
    lda #.loword(RaiseSixSegments07DEList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne RaiseSixSegments07DE_at2
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    lda #$F0
    sta OBJ_PIECE_NEXT,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$03
    sta OBJ_HEALTH,x
    txa
    tay
    iny
    iny
    lda #$06
    sta <zTemp00
    lda #$03
    sta <zTemp01
    stz <zTemp02
RaiseSixSegments07DE_at1:
    CALL VecClearObjectInY
    lda #$35
    CALL VecStartObjectAtPlace
    txa
    sta OBJ_WORK_L,y
    lda <zTemp01
    sta OBJ_PIECE_NEXT,y
    clc
    adc #$08
    sta <zTemp01
    lda <zTemp02
    sta OBJ_KNOCK_FORWARD,y
    inc <zTemp02
    iny
    dec <zTemp00
    bne RaiseSixSegments07DE_at1
RaiseSixSegments07DE_at2:
    rts

; @original HomingOnPlayer07DE 71:C8C9
; WHAT IT DOES: Steps the list at $C922, turns its angle toward the player 32 dots up by one, and moves at a speed that pulses on
; the cosine of OBJ_FALL_LO ($0140 plus).
; HOW: AngleToPlayerOffset, TurnAngleToward, ScaleByCosine, SetVelocityFromAngle. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
HomingOnPlayer07DE:
.a8
.i8
    rep #$20
.a16
    lda #.loword(HomingOnPlayer07DEList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rep #$20
.a16
    stz <zTemp08                ; the offset words: across 0, up -32
    lda #$FFE0
    sta <zTemp0A
    sep #$20
.a8
    CALL VecAngleToPlayerOffset
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_PIECE_NEXT,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_PIECE_NEXT,x
    rep #$20
.a16
    lda #$00C0
    sta <zTemp00                ; the value word
    sep #$20
.a8
    lda OBJ_FALL_LO,x
    CALL VecScaleByCosine
    lda OBJ_FALL_LO,x
    clc
    adc #$02
    sta OBJ_FALL_LO,x
    rep #$20
.a16
    lda <SpriteFlipMask         ; the product word zProduct1-2
    clc
    adc #$0140
    sta <zTemp00                ; the speed word
    sep #$20
.a8
    lda OBJ_PIECE_NEXT,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original CountThenClear07DE 71:C92B
; WHAT IT DOES: Counts OBJ_PIECE_PLACE out and clears the object.
; HOW: A countdown.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountThenClear07DE:
.a8
.i8
    dec OBJ_PIECE_PLACE,x
    bne CountThenClear07DE_at0
    JUMP VecClearObject
CountThenClear07DE_at0:
    rts

; @original ByState07DEC934 71:C934
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $C946. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: as the handler leaves them.
ByState07DEC934:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07DEC934States,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original SegmentWaitForBody07DE 71:C94C
; WHAT IT DOES: Follows its body; once the body is in state 3, counts OBJ_PIECE_NEXT out, takes its frame and a wait of $40.
; HOW: The body's slot in OBJ_WORK_L.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SegmentWaitForBody07DE:
.a8
.i8
    ldy OBJ_WORK_L,x
    CALL VecCopyObjectPlaceBack
    lda OBJ_STATE,y
    cmp #$03
    bcc SegmentWaitForBody07DE_at0
    dec OBJ_PIECE_NEXT,x
    bne SegmentWaitForBody07DE_at0
    ldy OBJ_KNOCK_FORWARD,x
    lda SegmentWaitForBody07DEFrames,y
    sta OBJ_FRAME,x
    lda #$40
    sta OBJ_PIECE_PLACE,x
    inc OBJ_STATE,x
SegmentWaitForBody07DE_at0:
    rts

; @original SegmentSwing07DE 71:C976
; WHAT IT DOES: Takes the body's attribute and its place along the chain ($C9FE); its attack power out, becomes kind $9B with
; sound $10. Else swings: the radius grows to six steps, and the angle swings by a pendulum of two accelerations.
; HOW: ScaleByCosine; a 16-bit angle and speed. Also 16-bit: zTemp00, SpriteFlipMask, SegmentSwing07DEPulls handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SegmentSwing07DE:
.a8
.i8
    ldy OBJ_WORK_L,x
    lda OBJ_SPRITE_ATTR,y
    sta OBJ_SPRITE_ATTR,x
    jsr PlaceAlongChain07DE
    lda OBJ_ATTACK_POWER,x
    beq SegmentSwing07DE_at0
    dec OBJ_ATTACK_POWER,x
    bne SegmentSwing07DE_at0
    lda #$10
    CALL VecSoundIfOnFirstScreen
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
SegmentSwing07DE_at0:
    lda OBJ_WORK_J,x
    cmp #$06
    bcs SegmentSwing07DE_at1
    lda OBJ_WORK_J,x
    xba
    lda OBJ_WORK_K,x
    rep #$20
.a16
    clc
    adc #$0008                  ; the radius word (OBJ_WORK_J over OBJ_WORK_K) plus 8
    sep #$20
.a8
    sta OBJ_WORK_K,x
    xba
    sta OBJ_WORK_J,x
SegmentSwing07DE_at1:
    rep #$20
.a16
    lda #$0400
    sta <zTemp00                ; the value word
    sep #$20
.a8
    lda OBJ_SWOOP_SPEED_HI,x
    CALL VecScaleByCosine
    lda OBJ_PIECE_PLACE,x
    xba
    lda OBJ_SWOOP_SPEED_LO,x
    rep #$20
.a16
    clc
    adc <SpriteFlipMask         ; the angle word (OBJ_PIECE_PLACE over OBJ_SWOOP_SPEED_LO) plus the product word
    sep #$20
.a8
    sta OBJ_SWOOP_SPEED_LO,x
    xba
    sta OBJ_PIECE_PLACE,x
    lda OBJ_RAIN_COUNT,x
    and #$03
    asl a
    tay
    lda OBJ_SWOOP_SPEED_HI,x
    xba
    lda OBJ_FALL_LO,x
    rep #$20
.a16
    clc
    adc SegmentSwing07DEPulls,y ; the speed word (OBJ_SWOOP_SPEED_HI over OBJ_FALL_LO) plus the table's word
    sep #$20
.a8
    sta OBJ_FALL_LO,x
    xba
    sta OBJ_SWOOP_SPEED_HI,x
    bcc SegmentSwing07DE_at2
    lda #$40
    sta OBJ_PIECE_PLACE,x
    stz OBJ_SWOOP_SPEED_LO,x
    inc OBJ_RAIN_COUNT,x
SegmentSwing07DE_at2:
    rts

; @original PlaceAlongChain07DE 71:C9FE
; WHAT IT DOES: Places itself at radius OBJ_WORK_J-K and angle OBJ_PIECE_PLACE from the segment before: the first from two slots
; before and 4 down, others from the one before.
; HOW: CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocity. 16-bit: OBJ_Y, zTemp00 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept, Y 0 (SetVelocityFromAngle's, which ApplyVelocity keeps); SegmentSwing07DE's sound
; takes that Y.
PlaceAlongChain07DE:
.a8
.i8
    txa
    tay
    dey
    lda OBJ_KNOCK_FORWARD,x
    beq PlaceAlongChain07DE_at0
    CALL VecCopyObjectPlaceBack
    bra PlaceAlongChain07DE_at1
PlaceAlongChain07DE_at0:
    dey
    CALL VecCopyObjectPlaceBack
    SLOT2F
    rep #$20
.a16
    lda OBJ_Y,y
    clc
    adc #$0004                  ; one 16-bit add (the original's carry into the high byte)
    sta OBJ_Y,y
    sep #$20
.a8
    YKEEP
PlaceAlongChain07DE_at1:
    lda OBJ_WORK_J,x
    xba
    lda OBJ_WORK_K,x
    rep #$20
.a16
    sta <zTemp00                ; the speed word: OBJ_WORK_J over OBJ_WORK_K
    sep #$20
.a8
    lda OBJ_PIECE_PLACE,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original ByState07DECA31 71:CA31
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $CA43. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: as the handler leaves them.
ByState07DECA31:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07DECA31States,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original FaceFrameTowardPlayer07DE 71:CA47
; WHAT IT DOES: Takes the attribute and place of the slot below and the frame for the angle to the player.
; HOW: AngleToPlayer in eighths from frame $85.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FaceFrameTowardPlayer07DE:
.a8
.i8
    lda OBJ_SPRITE_ATTR-1,x
    sta OBJ_SPRITE_ATTR,x
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    CALL VecAngleToPlayer
    clc
    adc #$10
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc #$85
    sta OBJ_FRAME,x
    rts

; @original EmitFourThenWait07DE 71:CA67
; WHAT IT DOES: State 0: loads the record, sets raster effect $19 with argument $C8 and emits four times ($CA8C). Later counts
; OBJ_PIECE_NEXT out between emissions.
; HOW: A loop with Y on the stack.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
EmitFourThenWait07DE:
.a8
.i8
    lda OBJ_STATE,x
    bne EmitFourThenWait07DE_at1
    CALL VecLoadObjectRecord
    lda #$19
    sta <zRasterEffect
    lda #$C8
    sta <zRasterArg
    CLY_KEEP
EmitFourThenWait07DE_at0:
    phy
    jsr EmitOneOfEight07DE
    ply
    iny
    cpy #$04
    bcc EmitFourThenWait07DE_at0
    rts
EmitFourThenWait07DE_at1:
    lda OBJ_PIECE_NEXT,x
    beq EmitOneOfEight07DE
    dec OBJ_PIECE_NEXT,x
    rts

; @original EmitOneOfEight07DE 71:CA8C
; WHAT IT DOES: Counts OBJ_PIECE_PLACE up and, a slot of $20-$27 free, starts the kind the table gives there with the wait
; OBJ_START_ARG.
; HOW: FindEmptyOf20to27_07DE.
; Entry: X the object. Exit: X kept; its callers read no register after it.
EmitOneOfEight07DE:
.a8
.i8
    inc OBJ_PIECE_PLACE,x
    jsr FindEmptyOf20to27_07DE
    bcc EmitOneOfEight07DE_at0
    phy
    lda OBJ_PIECE_PLACE,x
    and #$07
    tay
    lda EmitOneOfEight07DEKinds,y
    ply
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    sta OBJ_PIECE_NEXT,x
EmitOneOfEight07DE_at0:
    rts

; @original FindEmptyOf20to27_07DE 71:CAB1
; WHAT IT DOES: Clears and gives in Y the first empty slot of $20-$27, carry set; carry clear when none is.
; HOW: A walk of the kinds, then ClearObjectInY.
; Entry: nothing. Exit: true (C set) with Y the first empty slot of $20 to $27, cleared; else C clear, Y $28.
FindEmptyOf20to27_07DE:
.a8
.i8
    ldy #$20
FindEmptyOf20to27_07DE_at0:
    lda OBJ_KIND,y
    beq FindEmptyOf20to27_07DE_at1
    iny
    cpy #$28
    bcc FindEmptyOf20to27_07DE_at0
    clc
    rts
FindEmptyOf20to27_07DE_at1:
    CALL VecClearObjectInY
    sec
    rts

; @original AscendHitThenByState07DE 71:CAC4
; WHAT IT DOES: Counts the rise down ($CAF0), takes a hit ($CB13) and goes to the state's handler.
; HOW: A table of handlers at $CADC. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: as the handler leaves them.
AscendHitThenByState07DE:
.a8
.i8
    jsr CountRiseTime07DE
    jsr DieWhenHit07DE
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda AscendHitThenByState07DEStates,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original CountRiseTime07DE 71:CAF0
; WHAT IT DOES: In state 5 counts the 16-bit OBJ_SWOOP_SPEED out and goes to state 8.
; HOW: A 16-bit decrement.
; Entry: X the object. Exit: X kept; AscendHitThenByState07DE reads no register after it.
CountRiseTime07DE:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bne CountRiseTime07DE_at0
    lda OBJ_SWOOP_SPEED_LO,x
    xba
    lda OBJ_SWOOP_SPEED_HI,x    ; the 16-bit count: OBJ_SWOOP_SPEED_LO over OBJ_SWOOP_SPEED_HI
    rep #$20
.a16
    dec a
    sep #$20
.a8
    php                         ; Z of the whole count
    sta OBJ_SWOOP_SPEED_HI,x
    xba
    sta OBJ_SWOOP_SPEED_LO,x
    plp
    bne CountRiseTime07DE_at0
    lda #$08
    sta OBJ_STATE,x
CountRiseTime07DE_at0:
    rts

; @original DieWhenHit07DE 71:CB13
; WHAT IT DOES: A hit under state 9 turns it into sprite set 3 rising slowly, without a hit box, in state 9.
; HOW: Stores. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; AscendHitThenByState07DE reads no register after it.
DieWhenHit07DE:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq DieWhenHit07DE_at0
    lda OBJ_STATE,x
    cmp #$09
    bcs DieWhenHit07DE_at0
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    SLOT2F
    rep #$20
.a16
    lda #$FEFE
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    lda #$09
    sta OBJ_STATE,x
DieWhenHit07DE_at0:
    rts

; @original SetUpGhost07DE 71:CB42
; WHAT IT DOES: Loads the record with attribute $8F, a random place ($CB7A), random bob phase and life, facing the player, rising
; at -0.75.
; HOW: NextRandom and a table. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SetUpGhost07DE:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$8F
    sta OBJ_SPRITE_ATTR,x
    jsr RandomPlaceByScroll07DE
    CALL VecNextRandom
    sta OBJ_WORK_J,x
    CALL VecNextRandom
    and #$03
    tay
    lda SetUpGhost07DELives,y
    sta OBJ_SWOOP_SPEED_HI,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    SLOT2F
    rep #$20
.a16
    lda #$FF40
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    rts

; @original RandomPlaceByScroll07DE 71:CB7A
; WHAT IT DOES: Puts the object at a random X and Y from the tables, shifted to the screen edge the camera moves toward.
; HOW: Two NextRandom and ShiftByScrollDirection07DE. 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; SetUpGhost07DE reads no register after it.
RandomPlaceByScroll07DE:
.a8
.i8
    CALL VecNextRandom
    and #$07
    tay
    lda RandomPlaceByScroll07DEX,y
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
.a16
    and #$00FF
    sta OBJ_X,x                 ; the table's byte as the word
    sep #$20
.a8
    plx
    jsr ShiftByScrollDirection07DE
    CALL VecNextRandom
    and #$03
    tay
    lda RandomPlaceByScroll07DEY,y
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    rts

; @original ShiftByScrollDirection07DE 71:CBA8
; WHAT IT DOES: When the camera scrolls sideways, moves X by the table's step for its direction.
; HOW: The sign of ScrollSpeedX. 16-bit: OBJ_X, ShiftByScrollDirection07DESteps handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; RandomPlaceByScroll07DE reads no register after it.
ShiftByScrollDirection07DE:
.a8
.i8
    lda ScrollSpeedX
    beq ShiftByScrollDirection07DE_at0
    rol a
    rol a
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    clc
    adc ShiftByScrollDirection07DESteps,y
    sta OBJ_X,x
    sep #$20
.a8
    plx
ShiftByScrollDirection07DE_at0:
    rts

; @original SwayAndRise07DE 71:CBCB
; WHAT IT DOES: Sways sideways on the cosine of OBJ_WORK_J and rises; above Y $E0 on the first screen goes on.
; HOW: ScaleByCosine, ApplyVelocityX and ApplyVelocity. 16-bit: zTemp00, SpriteFlipMask, OBJ_VX, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SwayAndRise07DE:
.a8
.i8
    rep #$20
.a16
    lda #$00A0
    sta <zTemp00                ; the value word
    sep #$20
.a8
    lda OBJ_WORK_J,x
    CALL VecScaleByCosine
    SLOT2F
    rep #$20
.a16
    lda <SpriteFlipMask         ; the product word
    sta OBJ_VX,y
    sep #$20
.a8
    YKEEP
    CALL VecApplyVelocityX
    inc OBJ_WORK_J,x
    CALL VecApplyVelocity
    SLOT2F
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$00E0                  ; Y under $E0: the high byte zero and the low byte under $E0
    sep #$20
.a8
    YKEEP
    bcs SwayAndRise07DE_at0
    inc OBJ_STATE,x
SwayAndRise07DE_at0:
    rts

; @original GhostDrift07DE 71:CBFC
; WHAT IT DOES: Steps the list at $CC89, wandering on a sine and cosine and counting its life. While the life lasts, once $38 or
; more from the player, leaps with a random speed, sound $8F, and goes on.
; HOW: ScaleBySine and ScaleByCosine. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, zTemp00, SpriteFlipMask, OBJ_VY, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
GhostDrift07DE:
.a8
.i8
    rep #$20
.a16
    lda #.loword(GhostDrift07DEList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rep #$20
.a16
    lda #$0080
    sta <zTemp00                ; the value word
    sep #$20
.a8
    lda OBJ_RAIN_COUNT,x
    CALL VecScaleBySine
    SLOT2F
    rep #$20
.a16
    lda <SpriteFlipMask         ; the product word
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    CALL VecApplyVelocityY
    rep #$20
.a16
    lda #$00A0
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_J,x
    CALL VecScaleByCosine
    SLOT2F
    rep #$20
.a16
    lda <SpriteFlipMask
    sta OBJ_VX,y
    sep #$20
.a8
    YKEEP
    CALL VecApplyVelocityX
    inc OBJ_RAIN_COUNT,x
    inc OBJ_WORK_J,x
    dec OBJ_SWOOP_SPEED_HI,x
    beq GhostDrift07DE_at0
    CALL VecDistanceXToPlayer
    cmp #$38
    bcc GhostDrift07DE_at0
    SLOT2F
    rep #$20
.a16
    lda #$F680
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    lda #$40
    sta OBJ_FALL_LO,x
    CALL VecNextRandom
    and #$0E
    tay
    lda GhostDrift07DELeaps+1,y
    sta OBJ_SWOOP_SPEED_LO,x
    lda GhostDrift07DELeaps,y
    sta OBJ_SWOOP_SPEED_HI,x
    lda #$8F
    CALL VecSoundIfOnFirstScreen
    inc OBJ_STATE,x
GhostDrift07DE_at0:
    rts
