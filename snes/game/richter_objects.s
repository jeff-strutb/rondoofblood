; Richter's own objects (the whip, its two pieces, the strike's spark): asm/rondo/object/richter_objects.s
; converted for the SA-1 (the routines Stage 0 runs, and the ones they run on into). Conventions:
; snes/game/player_input.s's head. An object's word fields (OBJ_X, OBJ_Y) by slot are reached with the slot
; doubled in Y; where the original keeps Y (or a caller could read it), Y is pushed meanwhile, and N and Z,
; which the pull takes, are made again from A where the original's last operation left them from A.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export RichterObjectAddXLow, RichterObjectAddXHigh, RichterObjectMarkOn, RichterCompanions
.export RichterCompanionByKind, RichterCompanionKind3, RichterCompanionKind4, RichterCompanionAtPlayer
.export RichterObjects, RichterObjectByKind, RichterObjectMarkOff, RichterObjectFromPlayer, RichterObjectTake2FE8
.export RichterObjectSlot, RichterWhipFrame, RichterObjectQuicken, RichterObjectFlash, RichterObjectCharge
.export RichterWhipStrike, RichterWhipSpark, RichterKind22Frame, RichterObjectStartAnimation
.export RichterObjectNextState, RichterObjectScrollAndMove, RichterObjectApplyVelocity, RichterObjectAtPlayer
.export RichterObjectAtPlayerPlace, RichterObjectToPoint, RichterObjectAnimationRunning
.export RichterObjectAnimationTick, RichterObjectSetAnimation, RichterObjectAnimationList
.export RichterObjectHitboxOff, RichterObjectHitboxOn, RichterObjectHitboxByFrame, RichterObjectHitboxFrom

.export RichterObjectStopX, RichterObjectStop, RichterObjectStopY, RichterDeathObjects, RichterDeathFrame
.export RichterDeathPointRow, RichterDeathPointStep, RichterDeathPieceFrame, RichterDeathPieceStart
.export RichterDeathPieceMove, RichterDeathPieceFly, RichterDeathPieceFall, RichterDeathPieceEnd, RichterObjectFall
.export RichterObjectSetFall, RichterObjectFallSlow, RichterCompanionKind1, RichterObjectMarkThenFromPlayer
.export RichterKind2Frame, RichterKind2Fly, RichterObjectFallCapped, RichterKind3Frame, RichterKind3Start
.export RichterKind3Rise, RichterKind3Out, RichterKind3Move, RichterKind3Back, RichterKind3Drop, RichterKind3Count
.export RichterKind3Trail, RichterKind9Frame, RichterKind5Frame, RichterKind5Spread, RichterKind5Start
.export RichterKind5Throw, RichterKind5Fly, RichterKind5Stuck, RichterObjectFall38, RichterKind6Frame
.export RichterKind6Start, RichterKind6Circle, RichterKind6Hold, RichterKind6Count, RichterKind6Wait
.export RichterKind6Gather, RichterKind6Fade, RichterKind7End, RichterKind7Frame, RichterKind4Frame
.export RichterKind4Start, RichterObjectProbeBelow, RichterObjectProbe, RichterKind4Fall, RichterObjectHitAndMove
.export RichterKind4LandMarked, RichterKind4Landed, RichterKind4Splash, RichterKind4Burn, RichterKind4Drop
.export RichterKind4Spawn, RichterKind10Frame, RichterAngleToObject, RichterKind11Frame, RichterKind11Start
.export RichterKind11Fly, RichterKind11Move, RichterKind6CircleStart, RichterKind6CircleStep, RichterKind12Frame
.export RichterKind12Start, RichterKind8Frame, RichterKind8Fly, RichterKind13Frame, RichterKind13Start
.export RichterKind13Fly, RichterKind13Hold, RichterKind13AtPlayer, RichterKind13Swing, RichterKind13Place
.export RichterKind13Pieces, RichterKind14Frame, RichterKind15Frame, RichterKind15Shot, RichterKind16Frame
.export RichterKind16Start, RichterKind16Aim, RichterKind16Fly, RichterFindTarget, RichterKind17Frame
.export RichterKind18Frame, RichterKind18Start, RichterKind18Fly, RichterKind18Pair, RichterKind18Hold
.export RichterKind18Rise, RichterKind18Mark, RichterKind18End, RichterKind18Fade, RichterKind18Points
.export RichterClaimKind3Slot, RichterObjectNegateVelocityY, RichterKind19Frame, RichterKind19Start
.export RichterKind19AtPlayer, RichterKind19Hold, RichterKind19Fly, RichterKind20Frame, RichterKind20Struck
.export RichterKind20Swing, RichterObjectSlotLast, RichterObjectAnimationWait, MariaClaimSlotsB
.export MariaReplaceSlotsOneTwo, MariaClearSlotAsKind, MariaObjectAddXLow, MariaObjectAddXHigh
.export MariaObjectFallCapped, MariaObjectAgainstScroll, MariaObjectMove, MariaObjectApplyVelocity
.export MariaObjectFacingVelocity, MariaObjectMarkOn, MariaObjectFromPlayer, MariaObjectTake2FE8
.export MariaObjectAtPlayer, MariaObjectNextState, MariaObjectClear, MariaObjectSlot, MariaObjectAccelerate
.export MariaObjectNearPlayer, MariaObjectAnimationRunning, MariaObjectAnimationTick, MariaObjectSetAnimation
.export MariaObjectAnimationList

.import VecClearObject, VecApplyVelocityX, VecApplyVelocityY
.import RichterCompanionPlaces, RichterCompanionPlaceByState, RichterChargePads, RichterFlashFlags
.import RichterWhipAnimations, RichterFrameHitboxes, RichterObjectHitboxes, RichterObjectAnimations

.segment "CODE"
.a8
.i8

; In a 16-bit run: A = its low byte sign-extended to 16 bits (N and Z are not meaningful afterwards).
.macro SEXT8
.local pos
    and #$00FF
    bit #$0080
    beq pos
    ora #$FF00
pos:
.endmacro

; @original RichterObjectAddXLow 6E:C00C
; WHAT IT DOES: Adds to an object's X low byte. HOW: OBJ_X's low byte by the slot doubled.
; Entry: A the amount, X object. Exit: A the low byte, N, Z, C and V from the add. X and Y kept.
RichterObjectAddXLow:
.a8
.i8
    phy
    pha
    txa
    asl a
    tay
    pla
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    ply
    ora #$00                    ; N and Z from the sum again; C and V are the add's
    rts

; @original RichterObjectAddXHigh 6E:C014
; WHAT IT DOES: Adds, with the carry, to an object's X high byte. HOW: OBJ_X's high byte by the slot doubled.
; Entry: A the amount, C the carry, X object. Exit: A the high byte, N, Z, C and V from the add. X and Y kept.
RichterObjectAddXHigh:
.a8
.i8
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    adc OBJ_X+1,y
    sta OBJ_X+1,y
    ply
    ora #$00
    rts

; @original RichterObjectMarkOn 6E:C238
; WHAT IT DOES: Sets bit 4 of an object's sprite attribute. HOW: ORA.
; Entry: X object. Exit: A the new OBJ_SPRITE_ATTR, N and Z from it. X, Y, C and V kept.
RichterObjectMarkOn:
.a8
.i8
    lda #$10
    ora OBJ_SPRITE_ATTR,x
    sta OBJ_SPRITE_ATTR,x
    rts

; @original RichterCompanionKind3 6E:C2F7
; WHAT IT DOES: A whip piece of kind 3: cleared while he is hit (state 9); first, his flip, his place, sprite
; set 3, frame $14 and $80 frames; then kept at his place, marked, until the frames run out.
; HOW: RichterObjectTake2FE8, RichterObjectAtPlayerPlace, RichterObjectMarkOn, VecClearObject.
; Entry: zRichterObject the slot. Exit: X the slot; no caller reads more.
RichterCompanionKind3:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    beq CompanionClear
    lda OBJ_STATE,x
    bne @kept
    jsr RichterObjectTake2FE8
    jsr RichterObjectAtPlayerPlace
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$14
    sta OBJ_FRAME,x
    lda #$80
    sta OBJ_ANIM_TIMER,x
    jmp RichterObjectNextState
@kept:
    jsr RichterObjectAtPlayerPlace
    jsr RichterObjectMarkOn
    dec OBJ_ANIM_TIMER,x
    beq CompanionClear
    rts
CompanionClear:
    JUMP VecClearObject

; @original RichterCompanions 6E:C32C
; WHAT IT DOES: Runs the whip's two pieces, slots 1 and 2. HOW: RichterCompanionByKind with zRichterObject the slot.
; Entry: nothing. Exit: X 3; Y as the last handler left it; no caller reads more.
RichterCompanions:
.a8
.i8
    ldx #$01
@next:
    stx <zRichterObject
    jsr RichterCompanionByKind
    inx
    cpx #$03
    bne @next
    rts

; @original RichterCompanionByKind 6E:C338
; WHAT IT DOES: A piece's handler by its kind. HOW: RichterCompanionKinds.
; Entry: the slot (X). Exit: X as the handler leaves it (the slot, from zRichterObject).
RichterCompanionByKind:
.a8
.i8
    lda OBJ_KIND,x
    asl a
    tax
    jmp (RichterCompanionKinds,x)

; The pieces' handlers by kind, as the disc's table at $C340 holds them (gamedata.py checks its words).
RichterCompanionKinds:
    .addr RichterObjectSlot, NEAR_RichterCompanionKind1, NEAR_RichterCompanionKind1, RichterCompanionKind3
    .addr RichterCompanionKind4

; @original RichterCompanionKind4 6E:C34A
; WHAT IT DOES: A whip piece of kind 4: first, his facing and flip, marked, at its place by him, sprite set 3,
; animation $1B; then moved with the scroll and its speed, and cleared at the animation's end; else kept at
; its place (runs on into RichterCompanionAtPlayer).
; HOW: RichterObjectFromPlayer, RichterObjectMarkOn, RichterObjectSetAnimation, RichterObjectScrollAndMove,
; RichterObjectAnimationRunning.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last call leaves it; no caller reads more.
RichterCompanionKind4:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne @moving
    jsr RichterObjectFromPlayer
    jsr RichterObjectMarkOn
    jsr RichterCompanionAtPlayer
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$1B
    jsr RichterObjectSetAnimation
    jmp RichterObjectNextState
@moving:
    jsr RichterObjectScrollAndMove
    jsr RichterObjectAnimationRunning
    beq CompanionClear

; @original RichterCompanionAtPlayer 6E:C36E
; WHAT IT DOES: Puts a piece at its place by him: the place by piece and his state.
; HOW: RichterCompanionPlaceByState and RichterCompanionPlaces into zTemp04 and zTemp06, RichterObjectAtPlayer.
; Entry: the slot (X). Exit: X kept; Y the offset into the places; no caller reads more.
RichterCompanionAtPlayer:
.a8
.i8
    txa
    dec a
    asl a
    ldy OBJ_STATE
    clc
    adc RichterCompanionPlaceByState,y
    tay
    lda RichterCompanionPlaces,y
    sta <zTemp04
    lda RichterCompanionPlaces+1,y
    sta <zTemp06
    jmp RichterObjectAtPlayer

; @original RichterObjects 6E:C3A7
; WHAT IT DOES: His objects' frame: the two pieces, then slots 3 to 15 by kind.
; HOW: RichterCompanions, RichterObjectByKind.
; Entry: nothing. Exit: X $10; Y as the last handler left it; no caller reads more.
RichterObjects:
.a8
.i8
    jsr RichterCompanions
    ldx #$03
@next:
    jsr RichterObjectByKind
    inx
    cpx #$10
    bne @next
    rts

; @original RichterObjectByKind 6E:C3B4
; WHAT IT DOES: An object's handler by its kind, with zRichterObject the slot. HOW: RichterObjectKinds.
; Entry: the slot (X). Exit: X and Y as the handler leaves them.
RichterObjectByKind:
.a8
.i8
    stx <zRichterObject
    lda OBJ_KIND,x
    asl a
    tax
    jmp (RichterObjectKinds,x)

; His objects' handlers by kind, as the disc's table at $C3BE holds them (gamedata.py checks its words).
RichterObjectKinds:
    .addr RichterObjectSlot, RichterWhipFrame, NEAR_RichterKind2Frame, NEAR_RichterKind3Frame, NEAR_RichterKind4Frame
    .addr NEAR_RichterKind5Frame, NEAR_RichterKind6Frame, NEAR_RichterKind7Frame, NEAR_RichterKind8Frame, NEAR_RichterKind9Frame
    .addr NEAR_RichterKind10Frame, NEAR_RichterKind11Frame, NEAR_RichterKind12Frame, NEAR_RichterKind13Frame, NEAR_RichterKind14Frame
    .addr NEAR_RichterKind15Frame, NEAR_RichterKind16Frame, NEAR_RichterKind17Frame, NEAR_RichterKind18Frame, NEAR_RichterKind19Frame
    .addr NEAR_RichterKind20Frame, NEAR_RichterObjectSlotLast, RichterKind22Frame

; @original RichterObjectMarkOff 6E:C3EC
; WHAT IT DOES: Clears bit 4 of an object's sprite attribute. HOW: AND.
; Entry: X object. Exit: A the new OBJ_SPRITE_ATTR, N and Z from it. X, Y, C and V kept.
RichterObjectMarkOff:
.a8
.i8
    lda #$EF
    and OBJ_SPRITE_ATTR,x
    sta OBJ_SPRITE_ATTR,x
    rts

; @original RichterObjectFromPlayer 6E:C3F8
; WHAT IT DOES: An object takes his flip (doubled) and his facing. HOW: RichterObjectTake2FE8.
; Entry: X object. Exit: A the facing, N and Z from it, C as RichterObjectTake2FE8. X, Y and V kept.
RichterObjectFromPlayer:
.a8
.i8
    jsr RichterObjectTake2FE8
    lda OBJ_FACING_LEFT
    sta OBJ_FACING_LEFT,x
    rts

; @original RichterObjectTake2FE8 6E:C401
; WHAT IT DOES: An object takes his sprite flip, shifted left. HOW: OBJ_SPRITE_FLIP of slot 0, ASL.
; Entry: X object. Exit: A the value, N and Z from it, C Richter's bit 7. X, Y and V kept.
RichterObjectTake2FE8:
.a8
.i8
    lda OBJ_SPRITE_FLIP
    asl a
    sta OBJ_SPRITE_FLIP,x
    rts

; @original RichterObjectSlot 6E:C409
; WHAT IT DOES: The slot being run, into X (kind 0's handler: nothing to do). HOW: zRichterObject.
; Entry: nothing. Exit: X the slot, N and Z from it. A, Y, C and V kept.
RichterObjectSlot:
.a8
.i8
    ldx <zRichterObject
    rts

; @original RichterWhipFrame 6E:C40C
; WHAT IT DOES: The whip (kind 1): first, power 5, his facing and flip, his place, and the animation his state
; gives; then unmarked, his facing and flip, its charge counted and the charging press taken, at his place,
; the animation his state gives ($FF: cleared), and, while he attacks (step 1): quickened on a strike, run,
; coloured by its charge, flashed, the strike checked and the hitbox set; marked near the screen's top;
; cleared at the animation's end.
; HOW: OBJ_WORK_D counts the charge, OBJ_WORK_F charged; RichterWhipAnimations by his state; the whip's Y by
; the slot doubled (Y kept).
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index or call leaves it.
RichterWhipFrame:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne @running
    lda #$05
    sta OBJ_WORK_N,x
    jsr RichterObjectFromPlayer
    jsr RichterObjectAtPlayerPlace
    ldy OBJ_STATE
    lda RichterWhipAnimations,y
    jmp RichterObjectStartAnimation
@running:
    jsr RichterObjectMarkOff
    jsr RichterObjectFromPlayer
    inc OBJ_WORK_D,x
    jsr RichterObjectCharge
    jsr RichterObjectAtPlayerPlace
    ldy OBJ_STATE
    lda RichterWhipAnimations,y
    cmp #$FF
    sta OBJ_ANIMATION,x
    beq @clear
    lda OBJ_SUBSTATE
    cmp #$01
    bne @clear
    jsr RichterObjectQuicken
    jsr RichterObjectAnimationRunning
    beq @clear
    lda OBJ_WORK_D,x
    cmp #$0E
    bcc @flash
    sec
    sbc #$0E
    tay
    lda RichterChargePads+2,y
    ora #$80
    sta OBJ_SPRITE_ATTR,x
@flash:
    jsr RichterObjectFlash
    jsr RichterWhipStrike
    jsr RichterObjectHitboxOn
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y                 ; the whip's Y low byte
    ply
    cmp #$28
    bcc @top
    rts
@top:
    jmp RichterObjectMarkOn
@clear:
    JUMP VecClearObject

; @original RichterObjectQuicken 6E:C47C
; WHAT IT DOES: Once a swing, at step 6 after a strike: the whip's frame and his held four frames longer (his
; one less).
; HOW: OBJ_WORK_G marks it done; OBJ_HURT_TIMER of the whip and of slot 0.
; Entry: X object. Exit: X and Y kept. Stopped, A what was read last, N and Z from it, or from comparing the
; step with 6; quickened, A the whip's timer less 1, N and Z from the mark's increment, C clear, V from the add.
RichterObjectQuicken:
.a8
.i8
    lda OBJ_WORK_G,x
    bne @done
    lda OBJ_ANIMATION_AT,x
    cmp #$06
    bne @done
    lda PlayerWhipStruck
    beq @done
    lda #$04
    clc
    adc OBJ_HURT_TIMER,x
    sta OBJ_HURT_TIMER,x
    dec a
    sta OBJ_HURT_TIMER
    inc OBJ_WORK_G,x
    rts
@done:
    rts

; @original RichterObjectFlash 6E:C49F
; WHAT IT DOES: A charged whip at frame 7, $0E, $15 or $1C shows the flash frame $8E-$91 instead, coloured by
; its charge.
; HOW: OBJ_WORK_F charged; RichterFlashFlags by the charge less $0E.
; Entry: X object. Exit: X kept. Not charged, A 0, Z set, Y $8E. Not one of the four, A the frame, Y the last
; tried. Flashed, A the colour, N clear... as the original's last ORA and store leave them.
RichterObjectFlash:
.a8
.i8
    ldy #$8E
    lda OBJ_WORK_F,x
    beq @done
    lda OBJ_FRAME,x
    cmp #$07
    beq @flash
    iny
    cmp #$0E
    beq @flash
    iny
    cmp #$15
    beq @flash
    iny
    cmp #$1C
    beq @flash
@done:
    rts
@flash:
    tya
    sta OBJ_FRAME,x
    lda OBJ_WORK_D,x
    sec
    sbc #$0E
    tay
    lda RichterFlashFlags,y
    ora #$80
    sta OBJ_SPRITE_ATTR,x
    rts

; @original RichterObjectCharge 6E:C4D1
; WHAT IT DOES: After $0C frames of a swing, a press of the way it faces charges the whip.
; HOW: OBJ_WORK_D, OBJ_WORK_F; RichterChargePads by the whip's facing against zPadPressed.
; Entry: X object. Exit: X kept. Before $0C, A OBJ_WORK_D, N, Z and C from comparing it with $0C. Otherwise as
; the original's last load, AND or increment leaves them.
RichterObjectCharge:
.a8
.i8
    lda OBJ_WORK_D,x
    cmp #$0C
    bcc @done
    lda OBJ_WORK_F,x
    bne @done
    ldy OBJ_FACING_LEFT,x
    lda <zPadPressed
    and RichterChargePads,y
    beq @done
    inc OBJ_WORK_F,x
@done:
    rts

; @original RichterWhipStrike 6E:C512
; WHAT IT DOES: The whip struck an object (its hit test's slot below $10, that object's hitbox kind 2 or more):
; the spark, and PlayerWhipStruck. The hit's slot cleared.
; HOW: OBJ_HIT_BY_SLOT, OBJ_HITBOX_ON, RichterWhipSpark.
; Entry: the whip's slot (X). Exit: X kept; Y the hitter's slot, or as the spark left it.
RichterWhipStrike:
.a8
.i8
    ldy OBJ_HIT_BY_SLOT,x
    cpy #$10
    bcc @done
    lda OBJ_HITBOX_ON,y
    cmp #$02
    bcc @done
    jsr RichterWhipSpark
    lda #$01
    sta PlayerWhipStruck
@done:
    stz OBJ_HIT_BY_SLOT,x
    rts

; @original RichterWhipSpark 6E:C52B
; WHAT IT DOES: The strike's spark: between the whip's point and the struck object (StageHitReport's corners
; averaged), in the slot after the whip's (kind $16, frame $7D, sprite set 1, animation $1A), unless slot 4
; holds something.
; HOW: zTemp00-01 the point; VecClearObject; the spark's X and Y low bytes by its slot doubled (Y is the
; animation's after).
; Entry: the whip's slot (X). Exit: X kept; Y as the spark's animation leaves it.
RichterWhipSpark:
.a8
.i8
    lda StageHitReport+2
    clc
    adc StageHitReport
    ror a
    clc
    adc StageHitReport
    ror a
    sta <zTemp00
    lda StageHitReport+3
    clc
    adc StageHitReport+1
    ror a
    sta <zTemp01
    lda OBJ_KIND+4
    beq @spark
    rts
@spark:
    inx
    CALL VecClearObject
    lda #$16
    sta OBJ_KIND,x
    txa
    asl a
    tay
    lda <zTemp00
    sta OBJ_X,y
    lda <zTemp01
    sta OBJ_Y,y
    lda #$7D
    sta OBJ_FRAME,x
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$1A
    jsr RichterObjectSetAnimation
    dex
    rts

; @original RichterKind22Frame 6E:C56E
; WHAT IT DOES: The spark (kind $16): moved with the scroll and its speed, cleared at the animation's end.
; HOW: RichterObjectScrollAndMove, RichterObjectAnimationRunning.
; Entry: zRichterObject the slot. Exit: X the slot; Y as the animation's step leaves it.
RichterKind22Frame:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectScrollAndMove
    jsr RichterObjectAnimationRunning
    beq @clear
    rts
@clear:
    JUMP VecClearObject

; @original RichterObjectStartAnimation 6E:C5BD
; WHAT IT DOES: Starts an object's animation, sprite set 1, and its next state (runs on into
; RichterObjectNextState).
; HOW: RichterObjectSetAnimation.
; Entry: the object and the animation (X, A). Exit: X kept; Y, C and V as RichterObjectSetAnimation left them.
RichterObjectStartAnimation:
.a8
.i8
    jsr RichterObjectSetAnimation
    lda #$01
    sta OBJ_SPRITE_SET,x

; @original RichterObjectNextState 6E:C5C5
; WHAT IT DOES: An object's next state. HOW: INC.
; Entry: X object. Exit: N and Z from the new state. A, X, Y, C and V kept.
RichterObjectNextState:
.a8
.i8
    inc OBJ_STATE,x
    rts

; @original RichterObjectScrollAndMove 6E:CE3D
; WHAT IT DOES: Moves an object with the scroll (both ways, against the scroll's speed; not in camera mode
; $17), then by its own speed (runs on into RichterObjectApplyVelocity).
; HOW: ScrollSpeedX and ScrollSpeedY each negated as a byte, sign-extended to 16 bits and added to OBJ_X and OBJ_Y
; as words by the slot doubled (Y kept). The original's flags after the adds are dead (RichterObjectApplyVelocity
; sets them); zTemp10, its scratch for the sign byte, is not written.
; Entry: the object (X). Exit: as RichterObjectApplyVelocity.
RichterObjectScrollAndMove:
.a8
.i8
    lda CameraMode
    cmp #$17
    beq RichterObjectApplyVelocity
    phy
    txa
    asl a
    tay
    lda ScrollSpeedX
    eor #$FF
    inc a
    rep #$20
.a16
    SEXT8
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    sep #$20
.a8
    lda ScrollSpeedY
    eor #$FF
    inc a
    rep #$20
.a16
    SEXT8
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
.a8
    ply

; @original RichterObjectApplyVelocity 6E:CE73
; WHAT IT DOES: Moves an object by its speeds. HOW: VecApplyVelocityY, then VecApplyVelocityX.
; Entry: the object (X). Exit: X and Y kept; A, N, Z, C and V as ApplyVelocityX leaves them.
RichterObjectApplyVelocity:
.a8
.i8
    CALL VecApplyVelocityY
    JUMP VecApplyVelocityX

; @original RichterObjectAtPlayer 6E:CE7B
; WHAT IT DOES: Puts an object at his place plus an offset (zTemp04 across, mirrored when the object faces
; left; zTemp06 down), both sign-extended through zTemp05 and zTemp07.
; HOW: The offsets (zTemp04, zTemp06) sign-extended to words in place, zTemp04-05 negated as a word when the
; object faces left, then OBJ_X and OBJ_Y of slot 0 plus the words, one 16-bit run, into the object's by its slot
; doubled (Y kept). Flags reproduced: Z and A from the Y's high byte (XBA after the run); N, C, V are the add's.
; Entry: X object, zTemp04 and zTemp06. Exit: A the Y position's high byte, N, Z, C and V from its add. X and Y
; kept.
RichterObjectAtPlayer:
.a8
.i8
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zTemp04
    SEXT8
    sta <zTemp04
    lda <zTemp06
    SEXT8
    sta <zTemp06
    sep #$20
.a8
    lda OBJ_FACING_LEFT,x
    beq @place
    rep #$20
.a16
    sec
    lda #$0000
    sbc <zTemp04
    sta <zTemp04
    sep #$20
.a8
@place:
    rep #$20
.a16
    lda OBJ_X
    clc
    adc <zTemp04
    sta OBJ_X,y
    lda OBJ_Y
    clc
    adc <zTemp06
    sta OBJ_Y,y
    sep #$20
.a8
    ply
    xba
    rts

; @original RichterObjectAtPlayerPlace 6E:CEBE
; WHAT IT DOES: Puts an object at his place (runs on into RichterObjectToPoint with his X and Y).
; HOW: His OBJ_X and OBJ_Y as words into zTemp00-01 and zTemp02-03.
; HOW (words): 16-bit: OBJ_X and OBJ_Y of slot 0 copied as words (no flag read after).
; Entry: X object. Exit: as RichterObjectToPoint.
RichterObjectAtPlayerPlace:
.a8
.i8
    rep #$20
.a16
    lda OBJ_X
    sta <zTemp00
    lda OBJ_Y
    sta <zTemp02
    sep #$20
.a8

; @original RichterObjectToPoint 6E:CED2
; WHAT IT DOES: Puts an object at a point. HOW: zTemp00-01 and zTemp02-03 as words into its OBJ_X and OBJ_Y
; by the slot doubled; the Y's high byte into A (XBA).
; HOW (words): 16-bit: zTemp00-01 and zTemp02-03 stored as words; the Y high byte into A by XBA (N, Z; C and V kept).
; Entry: X object. Exit: A the Y position's high byte, N and Z from it. X, Y, C and V kept.
RichterObjectToPoint:
.a8
.i8
    phy
    php
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zTemp00
    sta OBJ_X,y
    lda <zTemp02
    sta OBJ_Y,y
    sep #$20
.a8
    plp
    ply
    xba                         ; A the Y's high byte, N and Z from it; C and V kept
    rts

; @original RichterObjectAnimationRunning 6E:DA48
; WHAT IT DOES: Steps an object's animation; a caller looks at whether it has ended.
; HOW: RichterObjectAnimationTick, then the timer against $FF.
; Entry: X object. Exit: A the timer, N, Z and C from comparing it with $FF. Y as the tick. X and V kept.
RichterObjectAnimationRunning:
.a8
.i8
    jsr RichterObjectAnimationTick
    lda OBJ_HURT_TIMER,x
    cmp #$FF
    rts

; @original RichterObjectAnimationTick 6E:DA51
; WHAT IT DOES: An object's RichterAnimationTick: counts down the frame on show, at zero the next step.
; HOW: OBJ_HURT_TIMER, OBJ_ANIMATION_AT and OBJ_FRAME by slot.
; Entry: X object. Exit: as RichterAnimationTick.
RichterObjectAnimationTick:
.a8
.i8
    lda OBJ_HURT_TIMER,x
    cmp #$FF
    bne @running
    rts
@running:
    dec OBJ_HURT_TIMER,x
    bne ObjectAnimationSameStep
    inc OBJ_ANIMATION_AT,x
    bra ObjectAnimationRead

; @original RichterObjectSetAnimation 6E:DA63
; WHAT IT DOES: Starts an object's animation from its first step.
; HOW: As RichterSetAnimation, by slot, on the objects' lists (RichterObjectAnimations).
; Entry: A animation, X object. Exit: as RichterAnimationTick. Clobbers zTemp00-01.
RichterObjectSetAnimation:
.a8
.i8
    sta OBJ_ANIMATION,x
ObjectAnimationFirst:
    stz OBJ_ANIMATION_AT,x
ObjectAnimationRead:
    jsr RichterObjectAnimationList
    lda (<zTemp00),y
    sta OBJ_HURT_TIMER,x
    cmp #$FF
    bne @not_end
    rts
@not_end:
    cmp #$FE
    beq ObjectAnimationFirst
ObjectAnimationFrame:
    iny
    lda (<zTemp00),y
    sta OBJ_FRAME,x
    rts
ObjectAnimationSameStep:
    jsr RichterObjectAnimationList
    bra ObjectAnimationFrame

; @original RichterObjectAnimationList 6E:DA84
; WHAT IT DOES: Points zTemp00-01 at an object's animation list and gives Y twice its step.
; HOW: OBJ_ANIMATION doubled indexes RichterObjectAnimations (the lists' SNES addresses).
; HOW (words): 16-bit: the list pointer loaded as a word into zTemp00-01.
; Entry: X object. Exit: A and Y twice the step, N and Z from it, C the step's bit 7. X and V kept.
RichterObjectAnimationList:
.a8
.i8
    lda OBJ_ANIMATION,x
    asl a
    tay
    rep #$20
.a16
    lda RichterObjectAnimations,y
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_ANIMATION_AT,x
    asl a
    tay
    rts

; @original RichterObjectHitboxOff 6E:DD1B
; WHAT IT DOES: No hitbox for an object. HOW: OBJ_HITBOX_ON 0.
; Entry: X object. Exit: all registers and flags kept.
RichterObjectHitboxOff:
.a8
.i8
    stz OBJ_HITBOX_ON,x
    rts

; @original RichterObjectHitboxOn 6E:DD1F
; WHAT IT DOES: An object's hitbox on, by its frame (runs on into RichterObjectHitboxByFrame).
; HOW: OBJ_HITBOX_ON 1.
; Entry: X object. Exit: as RichterObjectHitboxByFrame.
RichterObjectHitboxOn:
.a8
.i8
    lda #$01
    sta OBJ_HITBOX_ON,x

; @original RichterObjectHitboxByFrame 6E:DD24
; WHAT IT DOES: An object's hitbox by its frame (runs on into RichterObjectHitboxFrom).
; HOW: RichterFrameHitboxes by OBJ_FRAME.
; Entry: X object. Exit: none, A 0, Z set, N clear, Y the frame. Otherwise as RichterObjectHitboxFrom.
RichterObjectHitboxByFrame:
.a8
.i8
    ldy OBJ_FRAME,x
    lda RichterFrameHitboxes,y

; @original RichterObjectHitboxFrom 6E:DD2A
; WHAT IT DOES: An object's hitbox from the table; none clears it.
; HOW: RichterObjectHitboxes by the hitbox times four.
; Entry: A the hitbox, Z set for none, X object. Exit: none, as RichterObjectHitboxOff. Otherwise A the half
; height, N and Z from it, Y four times the hitbox, C from the shifts. X and V kept.
RichterObjectHitboxFrom:
.a8
.i8
    beq RichterObjectHitboxOff
    asl a
    asl a
    tay
    lda RichterObjectHitboxes,y
    sta OBJ_HITBOX_DX,x
    lda RichterObjectHitboxes+1,y
    sta OBJ_HITBOX_DY,x
    lda RichterObjectHitboxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda RichterObjectHitboxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @disc load stage 0
; @disc code RichterDeathPieceStates 6E:C13D 4
; @disc bytes RichterDeathPieceSpeedsY 6E:C1E8 16
; @disc bytes RichterDeathPieceSpeedsX 6E:C1F8 32
; @disc bytes RichterDeathPieceOffsetsX 6E:C218 16
; @disc bytes RichterDeathPieceOffsetsY 6E:C228 16
; @disc bytes RichterCompanionOffsetsY 6E:C2EF 4
; @disc bytes RichterCompanionOffsetsX 6E:C2F3 4
; @disc code RichterKind3States 6E:C653 5
; @disc bytes RichterKind3DeflectSpeeds 6E:C7C7 4
; @disc bytes RichterKind3EdgeScreens 6E:C7FD 2
; @disc bytes RichterKind3Animations 6E:C7FF 16
; @disc bytes RichterKind3Eases 6E:C80F 4
; @disc bytes RichterKind3TopSpeeds 6E:C813 2
; @disc code RichterKind5States 6E:C85E 4 pick=C8DF:RichterKind5Fly
; @disc bytes RichterKind5SpeedsY 6E:C866 18
; @disc bytes RichterBounceSpeedsX 6E:C98D 4
; @disc code RichterKind6States 6E:C997 7
; @disc bytes RichterKind6Places 6E:CA87 48
; @disc bytes RichterKind6Timers 6E:CAB7 24
; @disc bytes RichterKind7Frames 6E:CB5F 13
; @disc code RichterKind4States 6E:CB72 6
; @disc bytes RichterKind4WallReach 6E:CE0F 4
; @disc code RichterKind10States 6E:CE19 2
; @disc code RichterKind11States 6E:CF12 2
; @disc bytes RichterKind11Wobble 6E:CF57 8
; @disc bytes RichterKind11WobbleSteps 6E:CF5F 16
; @disc bytes RichterKind11Angles 6E:CFFF 16
; @disc bytes RichterKind6Angles 6E:D025 16
; @disc code RichterKind12States 6E:D065 4 pick=C8DF:RichterKind5Fly
; @disc bytes RichterKind12Across 6E:D0A0 4
; @disc bytes RichterKind12Drops 6E:D0A4 22
; @disc bytes RichterKind8Delays 6E:D133 16
; @disc code RichterKind13States 6E:D2E4 4
; @disc bytes RichterKind13ReachA 6E:D392 4
; @disc bytes RichterKind13ReachB 6E:D396 4
; @disc bytes RichterKind15Frames 6E:D569 4
; @disc bytes RichterKind14Drops 6E:D56D 15
; @disc code RichterKind16States 6E:D5B3 7
; @disc bytes RichterKind17Attributes 6E:D6EA 2
; @disc code RichterKind18States 6E:D6F2 7
; @disc bytes RichterKind18Sounds 6E:D843 2
; @disc code RichterKind19States 6E:D875 3
; @disc bytes RichterKind19Pulls 6E:D8D4 4
; @disc bytes RichterKind20Angles 6E:DA2F 14
; @disc ptrs RichterKind13Lists 6E:DD48 7
; @disc bytes RichterKind13PieceData 6E:DE64 274
; @disc load stage 0 1
; @disc bytes MariaObjectAccelSteps 6E:C8A2 4
; @disc ptrs MariaObjectAnimations 6E:DDDD 11
; @disc bytes MariaObjectAnimationData 6E:DEAA 142

; @original RichterObjectStopX 6D:BFFC
; WHAT IT DOES: Stops an object along X.
; HOW: One 16-bit store of zero into OBJ_VX by the slot doubled; A, X and the flags saved around it.
; Entry: X object. Exit: all registers and flags kept.
RichterObjectStopX:
.a8
.i8
    php
    pha
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VX,x
    sep #$20
.a8
    plx
    pla
    plp
    rts

; @original RichterObjectStop 6E:C003
; WHAT IT DOES: Stops an object along X and Y.
; HOW: RichterObjectStopX, then runs on into RichterObjectStopY.
; Entry: X object. Exit: all registers and flags kept.
RichterObjectStop:
.a8
.i8
    jsr RichterObjectStopX

; @original RichterObjectStopY 6E:C005
; WHAT IT DOES: Stops an object along Y.
; HOW: One 16-bit store of zero into OBJ_VY by the slot doubled; A, X and the flags saved around it.
; Entry: X object. Exit: all registers and flags kept.
RichterObjectStopY:
.a8
.i8
    php
    pha
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    plx
    pla
    plp
    rts

; @original RichterDeathObjects 6E:C076
; WHAT IT DOES: The frame of his death's objects: the player's object, the scroll's steps stopped, then
; each of slots 1 to 15 as a piece.
; HOW: RichterDeathFrame for slot 0; ScrollStepX and ScrollStepY cleared as words; RichterDeathPieceFrame for X 1 to $0F.
; Entry: nothing. Exit: X $10; Y as the last piece left it; no caller reads more.
RichterDeathObjects:
.a8
.i8
    ldx #$00
    jsr RichterDeathFrame
    rep #$20
.a16
    stz ScrollStepX
    stz ScrollStepY
    sep #$20
.a8
    inx
RichterDeathObjects_at0:
    jsr RichterDeathPieceFrame
    inx
    cpx #$10
    bne RichterDeathObjects_at0
    rts

; @original RichterDeathFrame 6E:C090
; WHAT IT DOES: The player's object in his death (state 0 on the floor, then state 1): moved with the
; scroll, held between $10 and $F0 across, falling; when the animation ends, slots 1 to 15 become pieces
; (kind 1, a timer of four times the slot), the death's row of points starts ($60, OBJ_WORK_K 0), the
; death's sound, state 1. In state 1, moved and falling on even frames; the row of points from $6080 once
; OBJ_WORK_J is down to $40.
; HOW: RichterObjectScrollAndMove, RichterObjectFall, RichterAnimationRunning, RichterDeathSound;
; RichterDeathPointRow.
; HOW (words): Byte data kept: OBJ_X low byte alone is clamped between $10 and $F0.
; Entry: the player's slot, 0 (X). Exit: X 0; Y as the callees and the loop leave it (a later sound call
; pushes it); no caller reads more.
RichterDeathFrame:
.a8
.i8
    lda OBJ_KIND,x
    bne RichterDeathFrame_at0
    rts
RichterDeathFrame_at0:
    lda OBJ_STATE
    bne RichterDeathFrame_at1
    jsr RichterObjectScrollAndMove
    lda OBJ_X
    cmp #$10
    bcs RichterDeathFrame_at2
    lda #$10
    sta OBJ_X
    bra RichterDeathFrame_at3
RichterDeathFrame_at2:
    cmp #$F0
    bcc RichterDeathFrame_at3
    lda #$F0
    sta OBJ_X
RichterDeathFrame_at3:
    jsr RichterObjectFall
    CALL RichterAnimationRunning
    beq RichterDeathFrame_at4
    rts
RichterDeathFrame_at4:
    ldy #$01
RichterDeathFrame_at5:
    lda #$01
    sta OBJ_KIND,y
    tya
    asl a
    asl a
    sta OBJ_ANIM_TIMER,y
    iny
    cpy #$10
    bne RichterDeathFrame_at5
    lda #$60
    sta OBJ_WORK_J
    stz OBJ_WORK_K
    CALL RichterDeathSound
    inc OBJ_STATE
    rts
RichterDeathFrame_at1:
    lda <zFrameTick
    and #$01
    bne RichterDeathFrame_at6
    jsr RichterObjectScrollAndMove
    jsr RichterObjectFall
RichterDeathFrame_at6:
    lda OBJ_WORK_J
    cmp #$41
    bcc RichterDeathFrame_at7
    dec OBJ_WORK_J
    rts
RichterDeathFrame_at7:
    lda #$60
    sta <zTemp09
    lda #$80
    sta <zTemp08
    ldx #$06

; @original RichterDeathPointRow 6E:C100
; WHAT IT DOES: Gives the stage overlay's entry at $8009 X points $40 apart from zTemp08-09, each with his
; OBJ_WORK_K in A as zTemp0F; what the stage's code leaves in zTemp0F is his OBJ_WORK_K after; his OBJ_WORK_J
; counts down, and at 0 his frame and kind go.
; HOW: RichterDeathPointStep X times.
; Entry: the count (X), zTemp08-09 the first point. Exit: X 0; Y as the stage's code left it; no caller
; reads more.
RichterDeathPointRow:
.a8
.i8
    lda OBJ_WORK_K
    sta <zTemp0F
    jsr RichterDeathPointStep
    bne RichterDeathPointRow
    lda <zTemp0F
    sta OBJ_WORK_K
    dec OBJ_WORK_J
    beq RichterDeathPointRow_at0
    rts
RichterDeathPointRow_at0:
    stz OBJ_FRAME
    stz OBJ_KIND
    rts

; @original RichterDeathPointStep 6E:C11C
; WHAT IT DOES: Gives the stage overlay's entry at $8009 the point in zTemp08-09, then moves the point $40
; on and counts X down.
; HOW: The JSR to $8009 (the C of the routine resident there), a 16-bit add of $0040 into zTemp08-09, DEX. The A
; (the point's high byte) is made again by XBA after the add; C and V are the add's.
; Entry: X the count, the rest as the stage's code takes them. Exit: the count left (X, N and Z from it),
; one below the X the stage's code left; A the point's high byte, C and V from its add (the next call to the
; stage's code is entered with them); Y as the stage's code left it.
RichterDeathPointStep:
.a8
.i8
    CALL StageVecClearBitRows
    rep #$20
.a16
    lda <zTemp08
    clc
    adc #$0040
    sta <zTemp08
    sep #$20
.a8
    xba
    dex
    rts

; @original RichterDeathPieceFrame 6E:C12D
; WHAT IT DOES: One of the death's pieces, slots 1 to 15: its state's handler, if the slot holds an object.
; HOW: zRichterObject keeps the slot; the four words at $C13D by OBJ_STATE.
; Entry: the slot (X). Exit: X the slot, as the handler leaves it from zRichterObject (the caller counts on
; from it); Y as the handler leaves it.
RichterDeathPieceFrame:
.a8
.i8
    lda OBJ_KIND,x
    bne RichterDeathPieceFrame_at0
    rts
RichterDeathPieceFrame_at0:
    stx <zRichterObject
RichterDeathPieceFrame_at1:
    lda OBJ_STATE,x
    asl a
    tax
    jmp (RichterDeathPieceStates,x)

; @original RichterDeathPieceStart 6E:C145
; WHAT IT DOES: A death piece's state 0: when its timer runs out, put at the player by the slot's offsets,
; flung up and across by the slot's speeds, marked, animation $14.
; HOW: The slot's bytes at $C218 and $C228 as RichterObjectAtPlayer's offsets; Y speed the word $FF00 plus the byte
; at $C1E8; X speed the word at $C1F8 (both one 16-bit run, no flag read after); RichterObjectMarkOn; a jump to
; RichterObjectStartAnimation.
; Entry: zRichterObject the slot. Exit: X the slot; Y as the animation's start leaves it once it starts; no
; caller reads more.
RichterDeathPieceStart:
.a8
.i8
    ldx <zRichterObject
    dec OBJ_ANIM_TIMER,x
    beq RichterDeathPieceStart_at0
    rts
RichterDeathPieceStart_at0:
    lda RichterDeathPieceOffsetsX,x
    sta <zTemp04
    lda RichterDeathPieceOffsetsY,x
    sta <zTemp06
    jsr RichterObjectAtPlayer
    txa
    asl a
    tay
    rep #$20
.a16
    lda RichterDeathPieceSpeedsY,x
    and #$00FF
    ora #$FF00
    sta OBJ_VY,y
    lda RichterDeathPieceSpeedsX,y
    sta OBJ_VX,y
    sep #$20
.a8
    jsr RichterObjectMarkOn
    lda #$14
    jmp RichterObjectStartAnimation

; @original RichterDeathPieceMove 6E:C17C
; WHAT IT DOES: A death piece moves with the scroll and falls slowly; then X against $0F.
; HOW: RichterObjectScrollAndMove, RichterObjectFallSlow, CPX.
; Entry: zRichterObject the slot. Exit: the slot (X); Z set (with N and C of the compare) for the last
; piece, which its callers branch on.
RichterDeathPieceMove:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectScrollAndMove
    jsr RichterObjectFallSlow
    cpx #$0F
RichterDeathPieceMove_at0:
    rts

; @original RichterDeathPieceFly 6E:C187
; WHAT IT DOES: A death piece's state 1: moves until its animation ends, then the next state.
; HOW: RichterDeathPieceMove, RichterObjectAnimationWait, a jump to RichterObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot; no caller reads more. Where the animation still runs,
; RichterObjectAnimationWait drops this routine's return address.
RichterDeathPieceFly:
.a8
.i8
    jsr RichterDeathPieceMove
    jsr RichterObjectAnimationWait
    jmp RichterObjectNextState

; @original RichterDeathPieceFall 6E:C190
; WHAT IT DOES: A death piece's state 2: moves; the last piece (slot $0F), once the player's OBJ_WORK_J is
; 0, starts the end's row ($40, OBJ_WORK_K 0) and goes on.
; HOW: RichterDeathPieceMove; its RTS where it is not the last ($C186); RichterObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot; no caller reads more.
RichterDeathPieceFall:
.a8
.i8
    jsr RichterDeathPieceMove
    bne RichterDeathPieceMove_at0
    lda OBJ_WORK_J
    bne RichterDeathPieceMove_at0
    lda #$40
    sta OBJ_WORK_J
    stz OBJ_WORK_K
    jmp RichterObjectNextState

; @original RichterDeathPieceEnd 6E:C1A5
; WHAT IT DOES: A death piece's state 3: moves; the last piece gives the end's row of six points from $6C00,
; and when the player's OBJ_WORK_J runs out clears slots 1 to 15 and sets zField89 to 1.
; HOW: RichterDeathPieceMove; RichterDeathPointRow; ClearObject (through its kernel vector).
; Entry: zRichterObject the slot. Exit: X the slot; Y as the stage's code left it on the last piece; no
; caller reads more.
RichterDeathPieceEnd:
.a8
.i8
    jsr RichterDeathPieceMove
    bne RichterDeathPieceMove_at0
    lda #$6C
    sta <zTemp09
    lda #$00
    sta <zTemp08
    ldx #$06
    jsr RichterDeathPointRow
    ldx <zRichterObject
    lda OBJ_WORK_J
    bne RichterDeathPieceMove_at0
    ldx #$01
RichterDeathPieceEnd_at0:
    CALL VecClearObject
    inx
    cpx #$10
    bne RichterDeathPieceEnd_at0
    lda #$01
    sta <zField89
    ldx <zRichterObject
    rts

; @original RichterObjectFall 6E:C1CF
; WHAT IT DOES: Pulls an object down: its Y speed grows by 6.
; HOW: A = 6, runs on into RichterObjectSetFall (the 16-bit add).
; Entry: X object. Exit: as RichterObjectSetFall.
RichterObjectFall:
.a8
.i8
    lda #$06

; @original RichterObjectSetFall 6E:C1D5
; WHAT IT DOES: Adds A to an object's Y speed (the whole word, the original's low byte add and the carry into the
; high byte).
; HOW: One 16-bit add of A (unsigned) to OBJ_VY by the slot doubled in X; XBA afterwards makes A the high byte with
; N and Z from it (the original's), C and V are the add's.
; Entry: A the amount, X object. Exit: A the high byte, N, Z, C and V as the original's high-byte add left them.
; X and Y kept.
RichterObjectSetFall:
.a8
.i8
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
.a16
    and #$00FF
    clc
    adc OBJ_VY,x
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    xba
    rts

; @original RichterObjectFallSlow 6E:C1E0
; WHAT IT DOES: Pulls an object down more gently: its Y speed grows by 3.
; HOW: A = 3, RichterObjectSetFall (the 16-bit add).
; Entry: X object. Exit: as RichterObjectSetFall.
RichterObjectFallSlow:
.a8
.i8
    lda #$03
    bra RichterObjectSetFall

; @original RichterCompanionKind1 6E:C241
; WHAT IT DOES: Slot 1 or 2 holding kind 1 or 2. State 0: when its timer runs out (or was 0), animation
; $11, sprite set 3, state 1, its place from the player's by the offsets at $C2EF and $C2F3 (by the slot
; less 1 and bit 1 of zFrameTick, kept in OBJ_WORK_E), and the timer $10 when the stage's terrain $10 below
; him has bit 3. State 1: when the timer runs out, script 8 and the slot emptied; otherwise it rises with
; OBJ_WORK_D, and once the animation ends goes back to state 0 unless the player's OBJ_ANIM_TIMER is below
; 8, his invincibility runs, or the game is in sub-mode 3 (then emptied).
; HOW: RichterObjectSetAnimation; StageTileRead ($8006); RichterStartHitScript with X pushed;
; RichterObjectAnimationWait; ClearObject (through its kernel vector). The slot's Y is the player's OBJ_Y word plus
; the unsigned offset, one 16-bit add; the X's and the rising Y's stores are the low byte alone (byte data, as the original).
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index or call leaves it; no caller
; reads more.
RichterCompanionKind1:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    beq Skip_richter_objects_1259
    jmp RichterCompanionKind1_at0
Skip_richter_objects_1259:
    lda OBJ_ANIM_TIMER,x
    beq RichterCompanionKind1_at1
    dec OBJ_ANIM_TIMER,x
    bne RichterCompanionKind1_at2
RichterCompanionKind1_at1:
    lda #$11
    jsr RichterObjectSetAnimation
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
    txa
    dec a
    sta <zTemp00
    lda <zFrameTick
    and #$02
    ora <zTemp00
    sta OBJ_WORK_E,x
    tay
    lda RichterCompanionOffsetsY,y
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
.a16
    and #$00FF
    clc
    adc OBJ_Y
    sta OBJ_Y,x
    sep #$20
.a8
    lda OBJ_X
    clc
    adc RichterCompanionOffsetsX,y
    sta OBJ_X,x
    plx
    lda OBJ_X
    sta <zTemp00
    stz <zTemp01
    lda OBJ_Y
    clc
    adc #$10
    sta <zTemp02
    bcs RichterCompanionKind1_at2
    stz <zTemp03
    CALL StageVecTerrainTileRead
    and #$08
    beq RichterCompanionKind1_at2
    lda #$10
    sta OBJ_ANIM_TIMER,x
RichterCompanionKind1_at2:
    rts
RichterCompanionKind1_at0:
    lda OBJ_ANIM_TIMER,x
    beq RichterCompanionKind1_at3
    dec OBJ_ANIM_TIMER,x
    bne RichterCompanionKind1_at3
    phx
    lda #$08
    CALL RichterStartHitScript
    plx
RichterCompanionKind1_at4:
    JUMP VecClearObject
RichterCompanionKind1_at3:
    ldy OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    eor #$FF
    inc a
    clc
    adc RichterCompanionOffsetsY,y
    clc
    adc OBJ_Y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_Y,x
    plx
    inc OBJ_WORK_D,x
    jsr RichterObjectAnimationWait
    lda OBJ_ANIM_TIMER
    cmp #$08
    bcc RichterCompanionKind1_at4
    lda PlayerInvincibleTimer
    bne RichterCompanionKind1_at4
    lda <zGameSubMode
    cmp #$03
    beq RichterCompanionKind1_at4
    stz OBJ_WORK_D,x
    stz OBJ_STATE,x
    rts

; @original RichterObjectMarkThenFromPlayer 6E:C3F5
; WHAT IT DOES: Marks the object on, then as RichterObjectFromPlayer.
; HOW: RichterObjectMarkOn; runs on into RichterObjectFromPlayer.
; Entry: the object (X). Exit: as RichterObjectFromPlayer.
RichterObjectMarkThenFromPlayer:
.a8
.i8
    jsr RichterObjectMarkOn
    jmp RichterObjectFromPlayer    ; the original runs on into RichterObjectFromPlayer

; @original RichterKind2Frame 6E:C57C
; WHAT IT DOES: Kind 2, an item thrown in an arc: in flight, as RichterKind2Fly; at state 0, emptied while
; the player is hurt; else, once RichterFlagsAgainstFour lets it, his facing, his place offset ($14, $E8),
; the throw's speeds (X entry 0 by facing, Y entry 1), hit timer 8, hitbox on, animation 7 started.
; HOW: RichterFlagsAgainstFour; RichterObjectFromPlayer, RichterObjectAtPlayer, SetVelocityXFromTable,
; NegateVelocityXIfFacingLeft, SetVelocityYFromTable; runs on into RichterObjectStartAnimation.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last call leaves it; no caller reads more.
RichterKind2Frame:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    beq RichterKind2Frame_at0
    jmp RichterKind2Fly
RichterKind2Frame_at0:
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    bne RichterKind2Frame_at1
    JUMP VecClearObject
RichterKind2Frame_at1:
    CALL RichterFlagsAgainstFour
    beq RichterKind2Frame_at2
    rts
RichterKind2Frame_at2:
    jsr RichterObjectFromPlayer
    lda #$14
    sta <zTemp04
    lda #$E8
    sta <zTemp06
    jsr RichterObjectAtPlayer
    lda #$00
    CALL SetVelocityXFromTable
    CALL NegateVelocityXIfFacingLeft
    lda #$01
    CALL SetVelocityYFromTable
    lda #$08
    sta OBJ_WORK_N,x
    inc OBJ_HITBOX_ON,x
    lda #$07
    jmp RichterObjectStartAnimation    ; the original runs on into RichterObjectStartAnimation

; @original RichterKind2Fly 6E:C5C9
; WHAT IT DOES: Kind 2 in flight: with its hitbox on, sound 6 every eighth wave count; deflected (OBJ_WORK_P
; 2), hitbox and mark off, the bounce's speeds (X entry 7 by facing, Y entry 2), animation $1C and sound $11;
; animation 8 once its own ends; hitbox by frame; emptied below the map or off the screen's sides; else moved
; with the scroll and falling at $44 a frame to $0700.
; HOW: zWaveCounter; SoundCommand; SetVelocityXFromTable, NegateVelocityXIfFacingLeft, SetVelocityYFromTable;
; RichterObjectSetAnimation, RichterObjectAnimationRunning, RichterObjectHitboxByFrame; ClearObject;
; RichterObjectScrollAndMove; runs on into RichterObjectFallCapped.
; HOW (words): Byte data kept: the high bytes of OBJ_Y and OBJ_X are tested alone against constants and the low bytes against constants (no word compare).
; Entry: the slot (X). Exit: X the slot; Y as its last call leaves it (its sounds push X and Y); no caller
; reads more.
RichterKind2Fly:
.a8
.i8
    lda OBJ_HITBOX_ON,x
    beq RichterKind2Fly_at0
    lda <zWaveCounter
    and #$07
    bne RichterKind2Fly_at0
    lda #$06
    CALL VecSoundCommand
RichterKind2Fly_at0:
    lda OBJ_WORK_P,x
    cmp #$02
    bne RichterKind2Fly_at1
    stz OBJ_HITBOX_ON,x
    stz OBJ_WORK_P,x
    lda #$07
    CALL SetVelocityXFromTable
    CALL NegateVelocityXIfFacingLeft
    lda #$02
    CALL SetVelocityYFromTable
    lda #$1C
    jsr RichterObjectSetAnimation
    lda #$11
    CALL VecSoundCommand
RichterKind2Fly_at1:
    jsr RichterObjectAnimationRunning
    bne RichterKind2Fly_at2
    lda #$08
    jsr RichterObjectSetAnimation
RichterKind2Fly_at2:
    jsr RichterObjectHitboxByFrame
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    beq RichterKind2Fly_at3
    cmp #$FF
    beq RichterKind2Fly_at4
    lda OBJ_Y,y
    cmp #$F0
    bcs RichterKind2Fly_at3
RichterKind2Fly_at4:
    lda OBJ_X+1,y
    beq RichterKind2Fly_at5
    lda OBJ_X,y
    cmp #$10
    bcc RichterKind2Fly_at5
    cmp #$F0
    bcs RichterKind2Fly_at5
RichterKind2Fly_at3:
    JUMP VecClearObject
RichterKind2Fly_at5:
    jsr RichterObjectScrollAndMove
    lda #$44

; @original RichterObjectFallCapped 6E:C637
; WHAT IT DOES: Adds A to an object's Y speed as a fall, held at $0700.
; HOW: RichterObjectSetFall (the word add, A the high byte after it); at 7 and up the speed is the word $0700, one 16-bit
; store; the flags the compare left (C, V) are kept around it and A is 7 as the original's.
; Entry: the object and the pull (X, A). Exit: X kept; A, N, Z, C and V as RichterObjectSetFall left them,
; or as the compare with 7 and the hold at it did; no caller reads more.
RichterObjectFallCapped:
.a8
.i8
    jsr RichterObjectSetFall
    bmi RichterObjectFallCapped_at0
    cmp #$07
    bcc RichterObjectFallCapped_at0
    php
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$0700
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    plp
    lda #$07
RichterObjectFallCapped_at0:
    rts

; @original RichterKind3Frame 6E:C64D
; WHAT IT DOES: Kind 3: runs its state's handler.
; HOW: RichterStateDoubled; the five words at $C653.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind3Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind3States,x)

; @original RichterKind3Start 6E:C65D
; WHAT IT DOES: Kind 3's state 0: emptied while the player is hurt; once RichterFlagsAgainstFour lets it, his
; facing, his place offset ($0A, $EF), X speed entry 1 by facing, hit timer 9, animation 9 started.
; HOW: RichterFlagsAgainstFour, RichterObjectFromPlayer, RichterObjectAtPlayer, SetVelocityXFromTable,
; NegateVelocityXIfFacingLeft; a jump to RichterObjectStartAnimation.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind3Start:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    bne RichterKind3Start_at0
    JUMP VecClearObject
RichterKind3Start_at0:
    CALL RichterFlagsAgainstFour
    beq RichterKind3Start_at1
    rts
RichterKind3Start_at1:
    jsr RichterObjectFromPlayer
    lda #$0A
    sta <zTemp04
    lda #$EF
    sta <zTemp06
    jsr RichterObjectAtPlayer
    lda #$01
    CALL SetVelocityXFromTable
    CALL NegateVelocityXIfFacingLeft
    lda #$09
    sta OBJ_WORK_N,x
    lda #$09
    jmp RichterObjectStartAnimation

; @original RichterKind3Rise 6E:C68F
; WHAT IT DOES: Kind 3's second state: its count up; emptied while the player is hurt; animated, moved with
; the scroll, held $11 above his Y; the next state when the count reaches 2.
; HOW: RichterObjectAnimationTick, RichterObjectScrollAndMove, RichterObjectNextState; ClearObject.
; HOW (words): 16-bit: OBJ_Y of the slot = OBJ_Y of slot 0 + $FFEF, one add (flags dead).
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind3Rise:
.a8
.i8
    ldx <zRichterObject
    inc OBJ_WORK_E,x
    lda OBJ_STATE
    cmp #$09
    bne RichterKind3Rise_at0
    JUMP VecClearObject
RichterKind3Rise_at0:
    jsr RichterObjectAnimationTick
    jsr RichterObjectScrollAndMove
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_Y
    clc
    adc #$FFEF
    sta OBJ_Y,y
    sep #$20
.a8
    lda OBJ_WORK_E,x
    cmp #$02
    beq RichterKind3Rise_at1
    rts
RichterKind3Rise_at1:
    jmp RichterObjectNextState

; @original RichterKind3Out 6E:C6C0
; WHAT IT DOES: Kind 3's first leg: deflected (OBJ_WORK_P 2), its count to $30, timer $40, X speed the byte at
; $C7C7 by facing (both bytes), sound $11; then the count, and as RichterKind3Move.
; HOW: SoundCommand; RichterKind3Count; runs on into RichterKind3Move.
; HOW (words): 16-bit: the table byte made into the word of two equal bytes in B:A and stored to OBJ_VX at once.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index or call leaves it; no caller
; reads more.
RichterKind3Out:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_WORK_P,x
    cmp #$02
    bne RichterKind3Out_at0
    lda #$30
    sta OBJ_WORK_E,x
    lda #$40
    sta OBJ_ANIM_TIMER,x
    ldy OBJ_FACING_LEFT,x
    lda RichterKind3DeflectSpeeds,y
    xba
    lda RichterKind3DeflectSpeeds,y
    pha
    txa
    asl a
    tay
    pla
    rep #$20
.a16
    sta OBJ_VX,y
    sep #$20
.a8
    stz OBJ_WORK_P,x
    lda #$11
    CALL VecSoundCommand
RichterKind3Out_at0:
    jsr RichterKind3Count

; @original RichterKind3Move 6E:C6EA
; WHAT IT DOES: Kind 3 on its way: the trail, the animation, the hitbox, moved with the scroll; its X speed
; eased by the word at $C80F by facing until it is the byte at $C813, and the next state when the speed's
; sign turns.
; HOW: RichterKind3Trail, RichterObjectAnimationTick, RichterObjectHitboxOn, RichterObjectScrollAndMove.
; HOW (words): 16-bit: OBJ_VX plus the ease word; the sign turn is bit 15 of the old word XOR the new, left in C by ASL (no flag read after). The speed high byte alone is compared with the byte table.
; Entry: the slot (X). Exit: X kept; Y its last table index, or as its calls leave it; no caller reads more.
RichterKind3Move:
.a8
.i8
    jsr RichterKind3Trail
    jsr RichterObjectAnimationTick
    jsr RichterObjectHitboxOn
    jsr RichterObjectScrollAndMove
    lda OBJ_FACING_LEFT,x
    tay
    phx
    txa
    asl a
    tax
    lda OBJ_VX+1,x
    plx
    cmp RichterKind3TopSpeeds,y
    bne Skip_richter_objects_1577
    jmp RichterKind3Move_at0
Skip_richter_objects_1577:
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
    pha
    clc
    adc RichterKind3Eases,y
    sta OBJ_VX,x
    eor 1,s
    asl a
    pla
    sep #$20
.a8
    plx
    bcc RichterKind3Move_at0
    inc OBJ_STATE,x
RichterKind3Move_at0:
    rts

; @original RichterKind3Back 6E:C729
; WHAT IT DOES: Kind 3 coming back: deflected when its timer is out, the bounce (X speed by the facing turned,
; Y entry 2), timer $60, animation $0A, hitbox off, sound $11, the next state; otherwise the count, and
; emptied when it meets the player or reaches the screen's edge it was thrown from; else as
; RichterKind3Move.
; HOW: The words at $C98D; SetVelocityYFromTable; SoundCommand; RichterObjectNextState; RichterKind3Count;
; ObjectTouchesPlayerBox; the X high bytes at $C7FD; ClearObject.
; HOW (words): 16-bit: OBJ_VX loaded from the bounce word. The X high byte alone is compared with the edge byte.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index or call leaves it; no caller
; reads more.
RichterKind3Back:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_ANIM_TIMER,x
    beq RichterKind3Back_at0
    dec OBJ_ANIM_TIMER,x
    bne RichterKind3Back_at1
RichterKind3Back_at0:
    lda OBJ_WORK_P,x
    cmp #$02
    bne RichterKind3Back_at1
    lda OBJ_FACING_LEFT,x
    inc a
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterBounceSpeedsX,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    lda #$02
    CALL SetVelocityYFromTable
    lda #$60
    sta OBJ_ANIM_TIMER,x
    lda #$0A
    sta OBJ_ANIMATION,x
    stz OBJ_HITBOX_ON,x
    lda #$11
    CALL VecSoundCommand
    jmp RichterObjectNextState
RichterKind3Back_at1:
    stz OBJ_WORK_P,x
    jsr RichterKind3Count
    CALL ObjectTouchesPlayerBox
    beq RichterKind3Back_at2
    ldy OBJ_FACING_LEFT,x
    phx
    txa
    asl a
    tax
    lda OBJ_X+1,x
    plx
    cmp RichterKind3EdgeScreens,y
    beq RichterKind3Back_at2
    jmp RichterKind3Move
RichterKind3Back_at2:
    JUMP VecClearObject

; @original RichterKind3Drop 6E:C786
; WHAT IT DOES: Kind 3 after a deflection: falls as RichterObjectFall38, emptied when its timer runs out.
; HOW: RichterObjectFall38; ClearObject.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind3Drop:
.a8
.i8
    jsr RichterObjectFall38
    lda OBJ_ANIM_TIMER,x
    beq RichterKind3Back_at2
    dec OBJ_ANIM_TIMER,x
    beq RichterKind3Back_at2
    rts

; @original RichterKind3Count 6E:C794
; WHAT IT DOES: Counts kind 3's OBJ_WORK_E up (emptied at $FF), its animation the byte at $C7FF by the count's
; high nibble; sound 7 every sixteenth count, or with animation $0B sound 8 every fourth.
; HOW: Tail jumps to SoundCommand; ClearObject at $FF.
; Entry: the slot (X). Exit: X kept; Y the count's table index, or as its sound leaves it; no caller reads
; more.
RichterKind3Count:
.a8
.i8
    lda OBJ_WORK_E,x
    cmp #$FF
    beq RichterKind3Back_at2
    inc OBJ_WORK_E,x
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda RichterKind3Animations,y
    sta OBJ_ANIMATION,x
    cmp #$0B
    beq RichterKind3Count_at0
    lda OBJ_WORK_E,x
    and #$0F
    beq RichterKind3Count_at1
    rts
RichterKind3Count_at1:
    lda #$07
    JUMP VecSoundCommand
RichterKind3Count_at0:
    lda OBJ_WORK_E,x
    and #$03
    beq RichterKind3Count_at2
    rts
RichterKind3Count_at2:
    lda #$08
    JUMP VecSoundCommand

; @original RichterKind3Trail 6E:C815
; WHAT IT DOES: Every eighth frame by OBJ_WORK_F, a kind 9 object at this one's place in the first free of
; the next two slots.
; HOW: ClearObjectInYAndCopyPlace.
; Entry: the slot (X). Exit: X kept; Y the slot it looked at last, which a later sound call pushes; no
; caller reads more.
RichterKind3Trail:
.a8
.i8
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    cmp #$08
    beq RichterKind3Trail_at0
    rts
RichterKind3Trail_at0:
    stz OBJ_WORK_F,x
    txa
    tay
    iny
    lda OBJ_KIND,y
    beq RichterKind3Trail_at1
    iny
    lda OBJ_KIND,y
    beq RichterKind3Trail_at1
    rts
RichterKind3Trail_at1:
    CALL ClearObjectInYAndCopyPlace
    lda #$09
    sta OBJ_KIND,y
    rts

; @original RichterKind9Frame 6E:C83B
; WHAT IT DOES: Kind 9, kind 3's trail: state 0 takes the player's facing, Y speed entry 3, animation $0C
; started; then moved with the scroll until its animation ends, and emptied.
; HOW: RichterObjectFromPlayer, SetVelocityYFromTable, RichterObjectStartAnimation;
; RichterObjectScrollAndMove, RichterObjectAnimationWait; ClearObject.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind9Frame:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne RichterKind9Frame_at0
    jsr RichterObjectFromPlayer
    lda #$03
    CALL SetVelocityYFromTable
    lda #$0C
    jmp RichterObjectStartAnimation
RichterKind9Frame_at0:
    jsr RichterObjectScrollAndMove
    jsr RichterObjectAnimationWait
    JUMP VecClearObject

; @original RichterKind5Frame 6E:C858
; WHAT IT DOES: Kind 5: runs its state's handler.
; HOW: RichterStateDoubled; the four words at $C85E.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind5Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind5States,x)

; @original RichterKind5Spread 6E:C878
; WHAT IT DOES: The first of a kind 5 throw (slot 5, 8 or $0B) makes the next two slots kind 5 too, then aims
; and throws as RichterKind5Start.
; HOW: OBJ_KIND; RichterKind5Start's aim from $C8A6.
; Entry: the slot (X). Exit: X kept; Y as the throw leaves it; no caller reads more.
RichterKind5Spread:
.a8
.i8
    inx
    lda #$05
    sta OBJ_KIND,x
    inx
    sta OBJ_KIND,x
    dex
    dex
    bra RichterKind5Start_at0

; @original RichterKind5Start 6E:C886
; WHAT IT DOES: Kind 5's state 0: emptied while the player is hurt; once RichterFlagsAgainstFour lets it, the
; first of three (slots 5, 8, $0B) spreads to the next two; each is aimed by its place and thrown.
; HOW: RichterFlagsAgainstFour; RichterKind5Spread; the words at $C866; runs on into RichterKind5Throw.
; HOW (words): 16-bit: OBJ_VY loaded from the speed word.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind5Start:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    bne RichterKind5Start_at1
    JUMP VecClearObject
RichterKind5Start_at1:
    CALL RichterFlagsAgainstFour
    beq RichterKind5Start_at2
    rts
RichterKind5Start_at2:
    cpx #$05
    beq RichterKind5Spread
    cpx #$08
    beq RichterKind5Spread
    cpx #$0B
    beq RichterKind5Spread
RichterKind5Start_at0:
    txa
    sec
    sbc #$05
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterKind5SpeedsY,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx

; @original RichterKind5Throw 6E:C8B6
; WHAT IT DOES: Throws a kind 5: sound 7, the player's facing, his place offset ($0A, $F5), X speed entry 2
; by facing, hit timer 6, animation 6 started, frame $49.
; HOW: SoundCommand, RichterObjectFromPlayer, RichterObjectAtPlayer, SetVelocityXFromTable,
; NegateVelocityXIfFacingLeft, RichterObjectStartAnimation.
; Entry: the slot (X). Exit: X kept; Y as its calls leave it (its sound pushes X and Y); no caller reads
; more.
RichterKind5Throw:
.a8
.i8
    lda #$07
    CALL VecSoundCommand
    jsr RichterObjectFromPlayer
    lda #$0A
    sta <zTemp04
    lda #$F5
    sta <zTemp06
    jsr RichterObjectAtPlayer
    lda #$02
    CALL SetVelocityXFromTable
    CALL NegateVelocityXIfFacingLeft
    lda #$06
    sta OBJ_WORK_N,x
    jsr RichterObjectStartAnimation
    lda #$49
    sta OBJ_FRAME,x
    rts

; @original RichterKind5Fly 6E:C8DF
; WHAT IT DOES: Kind 5 (and kind 12) in flight: emptied off range; while the object that tested it is not
; striking (OBJ_HITBOX_ON 2) or nothing hit it, moved with the scroll, hitbox on, OBJ_WORK_P cleared. Hit
; (OBJ_WORK_P 1): stopped, frame $3D for 6 frames, the next state, hitbox off, or for 4 frames with it on
; when the hitter's is. Deflected (2): hitbox off, the bounce's X speed by facing, animation $0D, Y entry 2,
; sound $11, state 3.
; HOW: ClearObjectIfOffRange; OBJ_HIT_BY_SLOT; RichterObjectScrollAndMove, RichterObjectHitboxOn,
; RichterObjectStopX; the words at $C98D; RichterObjectSetAnimation, SetVelocityYFromTable, SoundCommand.
; HOW (words): 16-bit: OBJ_VX loaded from the bounce word.
; Entry: zRichterObject the slot. Exit: X the slot; Y its last table index or as its calls leave it; no
; caller reads more.
RichterKind5Fly:
.a8
.i8
    ldx <zRichterObject
    CALL ClearObjectIfOffRange
    ldy OBJ_HIT_BY_SLOT,x
    lda OBJ_HITBOX_ON,y
    cmp #$02
    bne RichterKind5Fly_at0
    lda OBJ_WORK_P,x
    cmp #$01
    beq RichterKind5Fly_at1
    cmp #$02
    beq RichterKind5Fly_at2
RichterKind5Fly_at0:
    jsr RichterObjectScrollAndMove
    jsr RichterObjectHitboxOn
    stz OBJ_WORK_P,x
    rts
RichterKind5Fly_at1:
    jsr RichterObjectStopX
    lda #$3D
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_HURT_TIMER,x
    inc OBJ_STATE,x
    stz OBJ_HITBOX_ON,x
    ldy OBJ_HIT_BY_SLOT,x
    lda OBJ_HITBOX_ON,y
    beq RichterKind5Fly_at3
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$04
    sta OBJ_HURT_TIMER,x
RichterKind5Fly_at3:
    rts
RichterKind5Fly_at2:
    stz OBJ_HITBOX_ON,x
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterBounceSpeedsX,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    lda #$0D
    jsr RichterObjectSetAnimation
    lda #$02
    CALL SetVelocityYFromTable
    lda #$11
    CALL VecSoundCommand
    lda #$03
    sta OBJ_STATE,x
    rts

; @original RichterKind5Stuck 6E:C952
; WHAT IT DOES: Kind 5 after a hit: moved with the scroll, emptied when its timer runs out.
; HOW: RichterObjectScrollAndMove; ClearObjectIfOffRange's jump to ClearObject ($C98A).
; Entry: zRichterObject the slot. Exit: X the slot; no caller reads more.
RichterKind5Stuck:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectScrollAndMove
    dec OBJ_HURT_TIMER,x
    beq RichterKind5Stuck_at0
    rts
RichterKind5Stuck_at0:
    JUMP VecClearObject

; @original RichterObjectFall38 6E:C960
; WHAT IT DOES: An object falls: emptied off range, moved with the scroll, $38 more Y speed, animated.
; HOW: ClearObjectIfOffRange, RichterObjectScrollAndMove, RichterObjectSetFall, a tail jump to
; RichterObjectAnimationTick.
; HOW (words): 16-bit: through RichterObjectSetFall.
; Entry: zRichterObject the slot. Exit: X the slot; A, N, Z, C and Y as RichterObjectAnimationTick leaves
; them.
RichterObjectFall38:
.a8
.i8
    ldx <zRichterObject
    CALL ClearObjectIfOffRange
    jsr RichterObjectScrollAndMove
    lda #$38
    jsr RichterObjectSetFall
    jmp RichterObjectAnimationTick

; @original RichterKind6Frame 6E:C991
; WHAT IT DOES: Kind 6: runs its state's handler.
; HOW: RichterStateDoubled; the seven words at $C997.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind6Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind6States,x)

; @original RichterKind6Start 6E:C9A5
; WHAT IT DOES: Kind 6's state 0: the first (slot 4) sounds $5F, sets TimeSlowMode, zFadeCount and
; zFadeActive, and makes slots 4 to 15 kind 6; each takes its place from the four bytes at $CA87 by four
; times its slot less 4 (the first from its own), animation $16, sprite set 1, its circling start, the next
; state.
; HOW: SoundCommand; RichterObjectSetAnimation; RichterKind6CircleStart; a jump to RichterObjectNextState.
; HOW (words): 16-bit: OBJ_X and OBJ_Y loaded from the place words.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it (the sound pushes X and Y); no
; caller reads more.
RichterKind6Start:
.a8
.i8
    ldx <zRichterObject
    txa
    sec
    sbc #$04
    asl a
    asl a
    cmp #$04
    bne RichterKind6Start_at0
    lda #$5F
    CALL VecSoundCommand
    lda #$01
    sta TimeSlowMode
    sta <zFadeCount
    sta <zFadeActive
    ldy #$04
    lda #$06
RichterKind6Start_at1:
    sta OBJ_KIND,y
    iny
    cpy #$10
    bne RichterKind6Start_at1
    lda #$04
RichterKind6Start_at0:
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterKind6Places,y
    sta OBJ_X,x
    lda RichterKind6Places+2,y
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    lda #$16
    jsr RichterObjectSetAnimation
    lda #$01
    sta OBJ_SPRITE_SET,x
    jsr RichterKind6CircleStart
    jmp RichterObjectNextState

; @original RichterKind6Circle 6E:C9F6
; WHAT IT DOES: Kind 6 circling: a step of the circle, the animation; when the step count reaches $73,
; animation $0E and the next state.
; HOW: RichterKind6CircleStep, RichterObjectAnimationTick; RichterKind6Count's RTS ($CA36) before then.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind6Circle:
.a8
.i8
    ldx <zRichterObject
    jsr RichterKind6CircleStep
    jsr RichterObjectAnimationTick
    lda OBJ_ANIM_TIMER,x
    cmp #$73
    bne RichterKind6Count_at0
    lda #$0E
    sta OBJ_ANIMATION,x
    jmp RichterObjectNextState

; @original RichterKind6Hold 6E:CA0D
; WHAT IT DOES: Kind 6, once its animation ends: the two timers by its slot (the words at $CAB7), the next
; state.
; HOW: RichterObjectAnimationWait; a jump to RichterObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot; Y the timers' index once they are loaded; no caller
; reads more. While the animation runs, RichterObjectAnimationWait drops this routine's return address.
RichterKind6Hold:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectAnimationWait
    txa
    sec
    sbc #$04
    asl a
    tay
    lda RichterKind6Timers,y
    sta OBJ_HURT_TIMER,x
    lda RichterKind6Timers+1,y
    sta OBJ_ANIM_TIMER,x
    jmp RichterObjectNextState

; @original RichterKind6Count 6E:CA27
; WHAT IT DOES: Kind 6 waiting out its two timers, the second counted down each time the first runs out;
; then animation $0F and the next state.
; HOW: OBJ_HURT_TIMER and OBJ_ANIM_TIMER; RichterObjectSetAnimation, RichterObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind6Count:
.a8
.i8
    ldx <zRichterObject
    dec OBJ_HURT_TIMER,x
    bne RichterKind6Count_at0
    lda OBJ_ANIM_TIMER,x
    beq RichterKind6Count_at1
    dec OBJ_ANIM_TIMER,x
RichterKind6Count_at0:
    rts
RichterKind6Count_at1:
    lda #$0F
    jsr RichterObjectSetAnimation
    jmp RichterObjectNextState

; @original RichterKind6Wait 6E:CA3F
; WHAT IT DOES: Kind 6: the next state once its animation ends.
; HOW: RichterObjectAnimationWait, a jump to RichterObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot; no caller reads more. While the animation runs,
; RichterObjectAnimationWait drops this routine's return address.
RichterKind6Wait:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectAnimationWait
    jmp RichterObjectNextState

; @original RichterKind6Gather 6E:CA47
; WHAT IT DOES: Kind 6's state 5: the last (slot $0F), once slots 4 to 15 have all reached state 5, puts them
; all in state 6 with animation $10 and sprite set 3.
; HOW: OBJ_STATE of each; RichterObjectSetAnimation with X pushed.
; Entry: zRichterObject the slot. Exit: X the slot; Y the slot looked at last, or as the last animation's
; start leaves it; no caller reads more.
RichterKind6Gather:
.a8
.i8
    ldx <zRichterObject
    cpx #$0F
    bne RichterKind6Gather_at0
    ldy #$03
RichterKind6Gather_at2:
    iny
    cpy #$10
    beq RichterKind6Gather_at1
    lda OBJ_STATE,y
    cmp #$05
    beq RichterKind6Gather_at2
RichterKind6Gather_at0:
    rts
RichterKind6Gather_at1:
    phx
    ldx #$04
RichterKind6Gather_at3:
    lda #$06
    sta OBJ_STATE,x
    lda #$10
    jsr RichterObjectSetAnimation
    lda #$03
    sta OBJ_SPRITE_SET,x
    inx
    cpx #$10
    bne RichterKind6Gather_at3
    plx
    rts

; @original RichterKind6Fade 6E:CA75
; WHAT IT DOES: Kind 6's last state: rises a pixel a frame until its animation ends; then zFadeCount 2,
; TimeSlowMode off, emptied.
; HOW: RichterObjectAnimationWait; ClearObject.
; HOW (words): Byte data kept: the original decrements the Y low byte alone (no borrow into the high byte).
; Entry: zRichterObject the slot. Exit: X the slot; no caller reads more. While the animation runs,
; RichterObjectAnimationWait drops this routine's return address.
RichterKind6Fade:
.a8
.i8
    ldx <zRichterObject
    phx
    txa
    asl a
    tax
    dec OBJ_Y,x
    plx
    jsr RichterObjectAnimationWait
    lda #$02
    sta <zFadeCount
    stz TimeSlowMode
    JUMP VecClearObject

; @original RichterKind7End 6E:CACF
; WHAT IT DOES: Kind 7 ends: if a stage object caught it (PlayerKind7Caught), that is cleared with the item in
; hand; else, unless it struck (OBJ_WORK_D), a kind 3 companion is made sure of; if it struck, the flag is
; cleared and a kind 3 companion in slot 1 or 2 is emptied. Then it is emptied.
; HOW: RichterClaimKind3Slot; ClearObjectInY (through its kernel vector); ClearObject.
; Entry: the slot (X). Exit: X kept; Y the companion slot looked at; no caller reads more.
RichterKind7End:
.a8
.i8
    lda PlayerKind7Caught
    bne RichterKind7End_at0
    lda OBJ_WORK_D,x
    bne RichterKind7End_at1
    jsr RichterClaimKind3Slot
    bra RichterKind7End_at2
RichterKind7End_at1:
    stz PlayerKind7Caught
    ldy #$01
    lda OBJ_KIND,y
    cmp #$03
    beq RichterKind7End_at3
    iny
    lda OBJ_KIND,y
    cmp #$03
    beq RichterKind7End_at3
    bra RichterKind7End_at2
RichterKind7End_at3:
    CALL VecClearObjectInY
    bra RichterKind7End_at2
RichterKind7End_at0:
    stz PlayerKind7Caught
    stz <zField93
RichterKind7End_at2:
    JUMP VecClearObject

; @original RichterKind7Frame 6E:CB01
; WHAT IT DOES: Kind 7, held by the player while he attacks: emptied while he is hurt; ended when his step
; is not 1; at state 0, once his animation reaches step 5, the frame for his state (the bytes at $CB5F),
; sprite set 1, his facing, hitbox on, hit timer $0D, his place, the next state; then the frame and his place
; each frame, and OBJ_WORK_D set the first time an enemy (slot $10 up) with OBJ_HITBOX_ON 2 or more tested it.
; HOW: RichterKind7End; RichterObjectFromPlayer, RichterObjectHitboxOn, RichterObjectAtPlayerPlace,
; RichterObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot; Y its last table index or as its calls leave it; no
; caller reads more.
RichterKind7Frame:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    beq RichterKind7End_at2
    lda OBJ_SUBSTATE
    cmp #$01
    bne RichterKind7End
    lda OBJ_STATE,x
    bne RichterKind7Frame_at0
    lda OBJ_ANIMATION_AT
    cmp #$05
    beq RichterKind7Frame_at1
    rts
RichterKind7Frame_at1:
    ldy OBJ_STATE
    lda RichterKind7Frames,y
    sta OBJ_FRAME,x
    lda #$01
    sta OBJ_SPRITE_SET,x
    jsr RichterObjectFromPlayer
    jsr RichterObjectHitboxOn
    lda #$0D
    sta OBJ_WORK_N,x
    jsr RichterObjectAtPlayerPlace
    jmp RichterObjectNextState
RichterKind7Frame_at0:
    ldy OBJ_STATE
    lda RichterKind7Frames,y
    sta OBJ_FRAME,x
    lda OBJ_WORK_D,x
    bne RichterKind7Frame_at2
    ldy OBJ_HIT_BY_SLOT,x
    cpy #$10
    bcc RichterKind7Frame_at2
    lda OBJ_HITBOX_ON,y
    cmp #$02
    bcc RichterKind7Frame_at2
    inc OBJ_WORK_D,x
RichterKind7Frame_at2:
    jmp RichterObjectAtPlayerPlace

; @original RichterKind4Frame 6E:CB6C
; WHAT IT DOES: Kind 4: runs its state's handler.
; HOW: RichterStateDoubled; the six words at $CB72.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind4Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind4States,x)

; @original RichterKind4Start 6E:CB7E
; WHAT IT DOES: Kind 4's state 0: emptied while the player is hurt; once RichterFlagsAgainstFour lets it, his
; facing, his place offset ($0C, $EE), the throw's speeds (X entry 3 by facing, Y entry 4), hit timer 7,
; sprite set 1, frame $55, the next state.
; HOW: RichterFlagsAgainstFour, RichterObjectFromPlayer, RichterObjectAtPlayer, SetVelocityXFromTable,
; NegateVelocityXIfFacingLeft, SetVelocityYFromTable.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind4Start:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    bne RichterKind4Start_at0
    JUMP VecClearObject
RichterKind4Start_at0:
    CALL RichterFlagsAgainstFour
    beq RichterKind4Start_at1
    rts
RichterKind4Start_at1:
    jsr RichterObjectFromPlayer
    lda #$0C
    sta <zTemp04
    lda #$EE
    sta <zTemp06
    jsr RichterObjectAtPlayer
    lda #$03
    CALL SetVelocityXFromTable
    CALL NegateVelocityXIfFacingLeft
    lda #$04
    CALL SetVelocityYFromTable
    lda #$07
    sta OBJ_WORK_N,x
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$55
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    rts

; @original RichterObjectProbeBelow 6E:CBBE
; WHAT IT DOES: RichterObjectProbe straight below an object by A; its answer's bits 0, 4 and 5.
; HOW: zTemp06 A, zTemp04, 05 and 07 zero; AND #$31.
; HOW (words): 16-bit: zTemp06-07 = the offset zero-extended, zTemp04-05 = 0.
; Entry: the slot and the pixels below it (X, A). Exit: the tile's attribute masked with $31 (A, N and Z
; from it); X kept.
RichterObjectProbeBelow:
.a8
.i8
    rep #$20
.a16
    and #$00FF
    sta <zTemp06
    stz <zTemp04
    sep #$20
.a8
    jsr RichterObjectProbe
    and #$31
    rts

; @original RichterObjectProbe 6E:CBCC
; WHAT IT DOES: Reads the stage's terrain at a point offset from an object (zTemp04-05 across, zTemp06-07
; down); a point past the bottom of the first screen down reads as nothing.
; HOW: The point to zTemp00-03 (Y first: a byte add of the low bytes whose carry out is past the bottom, then the
; two points as 16-bit adds of OBJ_Y and OBJ_X, by the slot doubled in Y); a tail jump to the
; stage overlay's read at $8006 (StageTileRead).
; Entry: the slot (X); zTemp04-07 the point's offset. Exit: the attribute of the tile there (A), 0 off the
; map; X kept; Y as the tile read leaves it; the callers mask A.
RichterObjectProbe:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y,y
    clc
    adc <zTemp06
    sta <zTemp02
    bcs RichterObjectProbe_at0
    rep #$20
.a16
    lda OBJ_Y,y
    clc
    adc <zTemp06
    sta <zTemp02
    lda OBJ_X,y
    clc
    adc <zTemp04
    sta <zTemp00
    sep #$20
.a8
    JUMP StageVecTerrainTileRead
RichterObjectProbe_at0:
    CLA_KEEP
    rts

; @original RichterKind4Fall 6E:CBF1
; WHAT IT DOES: Kind 4 in the air: emptied below the map; falling on the first screen, a floor 8 below lands
; it (marked when the read has bit 5); else a floor at its feet or $10 below lands it; rising or above, a
; marked floor at its feet lands it; otherwise hitbox on and moved.
; HOW: RichterObjectProbeBelow; RichterKind4LandMarked and the landing; RichterObjectHitAndMove.
; HOW (words): 16-bit: the sign test of OBJ_VY (N from the word, Z not read). The Y high byte alone is compared with 1 and $FF.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind4Fall:
.a8
.i8
    ldx <zRichterObject
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    bne RichterKind4Fall_at0
    JUMP VecClearObject
RichterKind4Fall_at0:
    cmp #$FF
    beq RichterKind4Fall_at1
    rep #$20
.a16
    lda OBJ_VY,y
    sep #$20
.a8
    bmi RichterKind4Fall_at1
    lda #$08
    jsr RichterObjectProbeBelow
    beq RichterKind4Fall_at1
    and #$20
    bne RichterKind4LandMarked
    lda #$00
    jsr RichterObjectProbeBelow
    beq RichterKind4LandMarked_at0
    lda #$10
    jsr RichterObjectProbeBelow
    bne RichterKind4LandMarked
RichterKind4Fall_at1:
    lda #$00
    jsr RichterObjectProbeBelow
    and #$20
    bne RichterKind4LandMarked

; @original RichterObjectHitAndMove 6E:CC28
; WHAT IT DOES: An object's hitbox on, then moved with the scroll.
; HOW: RichterObjectHitboxOn, RichterObjectScrollAndMove.
; Entry: the slot (X). Exit: X kept; the rest as the scroll and move leave it.
RichterObjectHitAndMove:
.a8
.i8
    jsr RichterObjectHitboxOn
    jsr RichterObjectScrollAndMove
    rts

; @original RichterKind4LandMarked 6E:CC2F
; WHAT IT DOES: Kind 4 lands on a marked floor: OBJ_WORK_D 1, then the landing.
; HOW: The landing's stores from $CC33.
; HOW (words): Byte data kept: the original subtracts into the Y low byte alone.
; Entry: the slot (X). Exit: X kept; Y as the sound leaves it; no caller reads more.
RichterKind4LandMarked:
.a8
.i8
    lda #$01
    sta OBJ_WORK_D,x
RichterKind4LandMarked_at0:
    lda #$05
    CALL VecSoundCommand
    txa
    asl a
    tay
    lda OBJ_Y,y
    sec
    sbc <zTemp02
    sta OBJ_Y,y
    jsr RichterObjectStop
    stz OBJ_Y_FRAC,x
    lda #$56
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_HURT_TIMER,x
    jmp RichterObjectNextState

; @original RichterKind4Landed 6E:CC55
; WHAT IT DOES: Kind 4 on the floor: hitbox and move; when its timer runs out, landed plain: animation $12, X
; speed entry 6 by facing, its place kept in OBJ_WORK_F to H, state 4; landed marked: animation $13, the
; next state.
; HOW: RichterObjectHitAndMove; RichterObjectSetAnimation, SetVelocityXFromTable,
; NegateVelocityXIfFacingLeft, RichterObjectNextState.
; HOW (words): 16-bit: OBJ_X read as a word and split into OBJ_WORK_F and OBJ_WORK_G.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind4Landed:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectHitAndMove
    dec OBJ_HURT_TIMER,x
    beq RichterKind4Landed_at0
    rts
RichterKind4Landed_at0:
    lda OBJ_WORK_D,x
    bne RichterKind4Landed_at1
    lda #$12
    jsr RichterObjectSetAnimation
    lda #$06
    CALL SetVelocityXFromTable
    CALL NegateVelocityXIfFacingLeft
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    sep #$20
.a8
    sta OBJ_WORK_F,x
    xba
    sta OBJ_WORK_G,x
    lda OBJ_X_FRAC,x
    sta OBJ_WORK_H,x
    lda #$04
    sta OBJ_STATE,x
    rts
RichterKind4Landed_at1:
    lda #$13
    jsr RichterObjectSetAnimation
    jmp RichterObjectNextState

; @original RichterKind4Splash 6E:CC92
; WHAT IT DOES: Kind 4 after a marked landing: hitbox and move until the animation ends, then emptied.
; HOW: RichterObjectHitAndMove, RichterObjectAnimationWait, ClearObject.
; Entry: zRichterObject the slot. Exit: X the slot; no caller reads more. While the animation runs,
; RichterObjectAnimationWait drops this routine's return address.
RichterKind4Splash:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectHitAndMove
    jsr RichterObjectAnimationWait
    JUMP VecClearObject

; @original RichterKind4Burn 6E:CC9D
; WHAT IT DOES: Kind 4 (and the flames, kind $0A) burning along the floor: emptied when its animation ends;
; the flames spread; hitbox and move; its angle nudged; a floor 8 below with bit 4 sets Y speed entry 8,
; otherwise it is raised; a wall at the side by facing (the words at $CE0F, bits 1 and 5) stops it; no floor
; 8 below, the next state.
; HOW: RichterObjectAnimationRunning; RichterKind4Spawn; RichterObjectHitAndMove;
; NudgeAngleByVelocityAndScroll; RichterObjectProbeBelow, SetVelocityYFromTable, MoveObjectUpBySigned;
; RichterObjectProbe; tail jumps to RichterObjectStopX and RichterObjectNextState; ClearObject.
; HOW (words): 16-bit: zTemp04-05 loaded from the wall-reach word, zTemp06-07 cleared.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index or call leaves it; no caller
; reads more.
RichterKind4Burn:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectAnimationRunning
    bne RichterKind4Burn_at0
    JUMP VecClearObject
RichterKind4Burn_at0:
    jsr RichterKind4Spawn
    jsr RichterObjectHitAndMove
    CALL NudgeAngleByVelocityAndScroll
    lda #$08
    jsr RichterObjectProbeBelow
    beq RichterKind4Burn_at1
    and #$10
    beq RichterKind4Burn_at2
    lda #$08
    CALL SetVelocityYFromTable
    bra RichterKind4Burn_at3
RichterKind4Burn_at2:
    CALL MoveObjectUpBySigned
RichterKind4Burn_at3:
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    rep #$20
.a16
    lda RichterKind4WallReach,y
    sta <zTemp04
    stz <zTemp06
    sep #$20
.a8
    jsr RichterObjectProbe
    and #$22
    bne RichterKind4Burn_at4
    rts
RichterKind4Burn_at4:
    jmp RichterObjectStopX
RichterKind4Burn_at1:
    jmp RichterObjectNextState

; @original RichterKind4Drop 6E:CD31
; WHAT IT DOES: A burning kind 4 or flame off the floor's edge: emptied when its animation ends; spread,
; hitbox and move, angle nudged; a floor 8 below raises it, stops it falling and goes back a state; else it
; falls at $28 a frame to $0700.
; HOW: RichterObjectAnimationRunning, RichterKind4Spawn, RichterObjectHitAndMove,
; NudgeAngleByVelocityAndScroll, RichterObjectProbe, MoveObjectUpBySigned, RichterObjectStopY; a jump to
; RichterObjectFallCapped; ClearObject.
; HOW (words): 16-bit: zTemp06-07 = 8, zTemp04-05 = 0.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it; no caller reads more.
RichterKind4Drop:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectAnimationRunning
    bne RichterKind4Drop_at0
    JUMP VecClearObject
RichterKind4Drop_at0:
    jsr RichterKind4Spawn
    jsr RichterObjectHitAndMove
    CALL NudgeAngleByVelocityAndScroll
    rep #$20
.a16
    lda #$0008
    sta <zTemp06
    stz <zTemp04
    sep #$20
.a8
    jsr RichterObjectProbe
    and #$31
    beq RichterKind4Drop_at1
    CALL MoveObjectUpBySigned
    stz OBJ_Y_FRAC,x
    jsr RichterObjectStopY
    dec OBJ_STATE,x
    rts
RichterKind4Drop_at1:
    lda #$28
    jmp RichterObjectFallCapped

; @original RichterKind4Spawn 6E:CD8F
; WHAT IT DOES: At its animation's step $0B, the next slot copies this one as a flame (kind $0A, state 0,
; animation $12, its count one more), up to two after the first.
; HOW: The copy of the fields; RichterObjectSetAnimation on the new slot with X pushed.
; HOW (words): 16-bit: the new slot (this one + 1: element + 2 bytes) takes OBJ_X (from OBJ_WORK_G:F), OBJ_Y, OBJ_VX and OBJ_VY as words in one run.
; Entry: the slot (X). Exit: X kept; Y the next slot, or as the new flame's animation leaves it; no caller
; reads more.
RichterKind4Spawn:
.a8
.i8
    txa
    tay
    iny
    lda OBJ_ANIMATION_AT,x
    cmp #$0B
    beq RichterKind4Spawn_at0
    rts
RichterKind4Spawn_at0:
    lda OBJ_WORK_E,x
    cmp #$02
    bne RichterKind4Spawn_at1
    rts
RichterKind4Spawn_at1:
    inc a
    sta OBJ_WORK_E,y
    lda OBJ_SPRITE_FLIP,x
    sta OBJ_SPRITE_FLIP,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_WORK_F,x
    sta OBJ_WORK_F,y
    lda OBJ_WORK_G,x
    sta OBJ_WORK_G,y
    lda OBJ_X_FRAC,x
    sta OBJ_X_FRAC,y
    sta OBJ_WORK_H,y
    lda OBJ_WORK_G,x
    xba
    lda OBJ_WORK_F,x
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
.a16
    sta OBJ_X+2,x
    lda OBJ_Y,x
    sta OBJ_Y+2,x
    lda OBJ_VX,x
    sta OBJ_VX+2,x
    lda OBJ_VY,x
    sta OBJ_VY+2,x
    sep #$20
.a8
    plx
    lda OBJ_SPRITE_SET,x
    sta OBJ_SPRITE_SET,y
    lda OBJ_WORK_N,x
    sta OBJ_WORK_N,y
    phx
    tya
    tax
    lda #$12
    jsr RichterObjectSetAnimation
    lda #$0A
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    plx
    rts

; @original RichterKind10Frame 6E:CE13
; WHAT IT DOES: Kind $0A, a flame of kind 4: runs its state's handler, kind 4's burning and dropping.
; HOW: RichterStateDoubled; the two words at $CE19.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind10Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind10States,x)

; @original RichterAngleToObject 6E:CEE7
; WHAT IT DOES: The angle from object X to object Y: the deltas of their positions into zTemp00-03.
; HOW: Two 16-bit subtracts; a tail jump to AngleFromDelta (through its kernel vector).
; HOW (words): 16-bit: the two position differences as words (flags dead: AngleFromDelta reads zTemp00-03 only).
; Entry: the two objects (X, Y). Exit: X kept; A, N, Z, C, V and Y as AngleFromDelta leaves them.
RichterAngleToObject:
.a8
.i8
    phx
    phy
    txa
    asl a
    tax
    tya
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    sec
    sbc OBJ_X,x
    sta <zTemp00
    lda OBJ_Y,y
    sec
    sbc OBJ_Y,x
    sta <zTemp02
    sep #$20
.a8
    ply
    plx
    JUMP VecAngleFromDelta

; @original RichterKind11Frame 6E:CF0C
; WHAT IT DOES: Kind $0B: runs its state's handler.
; HOW: RichterStateDoubled; the two words at $CF12.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind11Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind11States,x)

; @original RichterKind11Start 6E:CF16
; WHAT IT DOES: Kind $0B's state 0: once the player's animation reaches step 2, marked, his facing, his place
; offset (0, $F8), its angle count up, its angle the byte at $CFFF by slot, hit timer 8, the wobble $40,
; animation 8 started; sound $3D unless it is kind $0D, then sound $3E.
; HOW: RichterObjectMarkThenFromPlayer, RichterObjectAtPlayer, RichterObjectStartAnimation, SoundCommand.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its calls leave it (its sounds push X and Y); no
; caller reads more.
RichterKind11Start:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_ANIMATION_AT
    cmp #$02
    beq RichterKind11Start_at0
    rts
RichterKind11Start_at0:
    jsr RichterObjectMarkThenFromPlayer
    lda #$00
    sta <zTemp04
    lda #$F8
    sta <zTemp06
    jsr RichterObjectAtPlayer
    inc OBJ_WORK_G,x
    lda RichterKind11Angles,x
    sta OBJ_WORK_D,x
    lda #$08
    sta OBJ_WORK_N,x
    lda #$40
    sta OBJ_WORK_I,x
    lda #$08
    jsr RichterObjectStartAnimation
    lda OBJ_KIND,x
    cmp #$0D
    beq RichterKind11Start_at1
    lda #$3D
    CALL VecSoundCommand
RichterKind11Start_at1:
    lda #$3E
    JUMP VecSoundCommand

; @original RichterKind11Fly 6E:CF6F
; WHAT IT DOES: Kind $0B in flight: its angle wobbles by the byte at $CF57 (facing plus OBJ_WORK_J); while the
; wobble count runs it is unmarked, and every sixteenth frame of it script 1 (3 for kind $0C) on slot 3; at
; its end the speed grows by $70 (held at $0F00), OBJ_WORK_J the byte at $CF5F by it; emptied below the
; map's second screen or off the screen's sides; else as RichterKind11Move.
; HOW: RichterObjectMarkOff; StartSoleScriptSlot with X pushed; ClearObject; runs on into RichterKind11Move.
; HOW (words): Byte data kept: the high bytes of OBJ_Y and OBJ_X are tested alone, the X low byte against constants. OBJ_WORK_F-G, the speed, is two separate byte arrays, not a word.
; Entry: zRichterObject the slot. Exit: X the slot; Y its last table index or as its calls leave it; no
; caller reads more.
RichterKind11Fly:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_FACING_LEFT,x
    clc
    adc OBJ_WORK_J,x
    tay
    lda OBJ_WORK_D,x
    clc
    adc RichterKind11Wobble,y
    sta OBJ_WORK_D,x
    lda OBJ_WORK_I,x
    beq RichterKind11Fly_at0
    dec OBJ_WORK_I,x
    bne RichterKind11Fly_at1
    jsr RichterObjectMarkOff
    lda OBJ_WORK_I,x
    and #$0F
    bne RichterKind11Fly_at0
    phx
    ldy #$01
    lda OBJ_KIND,x
    cmp #$0C
    bne RichterKind11Fly_at2
    ldy #$03
RichterKind11Fly_at2:
    tya
    ldx #$03
    CALL VecStartSoleScriptSlot
    plx
RichterKind11Fly_at0:
    lda #$70
    clc
    adc OBJ_WORK_F,x
    sta OBJ_WORK_F,x
    lda #$00
    adc OBJ_WORK_G,x
    sta OBJ_WORK_G,x
    cmp #$0F
    bne RichterKind11Fly_at3
    stz OBJ_WORK_F,x
RichterKind11Fly_at3:
    tay
    lda RichterKind11WobbleSteps,y
    sta OBJ_WORK_J,x
RichterKind11Fly_at1:
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq RichterKind11Fly_at4
    bmi RichterKind11Fly_at4
    cmp #$02
    beq RichterKind11Fly_at5
RichterKind11Fly_at4:
    lda OBJ_X+1,y
    beq RichterKind11Move
    lda OBJ_X,y
    cmp #$20
    bcc RichterKind11Move
    cmp #$E0
    bcs RichterKind11Move
RichterKind11Fly_at5:
    JUMP VecClearObject

; @original RichterKind11Move 6E:CFE6
; WHAT IT DOES: Kind $0B on its way: animated, hitbox on, moved with the scroll, then its velocity from its
; angle (OBJ_WORK_D) at the speed in OBJ_WORK_F and G.
; HOW: RichterObjectAnimationTick, RichterObjectHitboxOn, RichterObjectScrollAndMove; zTemp00-01; a tail jump
; to SetVelocityFromAngle (through its kernel vector).
; Entry: the slot (X). Exit: X kept; Y as the velocity from the angle leaves it; no caller reads more.
RichterKind11Move:
.a8
.i8
    jsr RichterObjectAnimationTick
    jsr RichterObjectHitboxOn
    jsr RichterObjectScrollAndMove
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_G,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    JUMP VecSetVelocityFromAngle

; @original RichterKind6CircleStart 6E:D00F
; WHAT IT DOES: Starts kind 6's circle: speed $04E0, its angle the byte at $D025 by slot, the count $46.
; HOW: Stores.
; Entry: the slot (X). Exit: X and Y kept; A $46, N and Z from it.
RichterKind6CircleStart:
.a8
.i8
    lda #$E0
    sta OBJ_WORK_F,x
    lda #$04
    sta OBJ_WORK_G,x
    lda RichterKind6Angles,x
    sta OBJ_WORK_D,x
    lda #$46
    sta OBJ_ANIM_TIMER,x
    rts

; @original RichterKind6CircleStep 6E:D035
; WHAT IT DOES: A step of kind 6's circle until the count reaches $73: moved, its angle 2 on, its velocity from
; the angle at its speed, the count up.
; HOW: RichterObjectApplyVelocity; zWaveCounter read; SetVelocityFromAngle (through its kernel vector).
; Entry: the slot (X). Exit: X kept; Y 0 after the velocity from the angle; no caller reads more.
RichterKind6CircleStep:
.a8
.i8
    lda OBJ_ANIM_TIMER,x
    cmp #$73
    bne RichterKind6CircleStep_at0
    rts
RichterKind6CircleStep_at0:
    jsr RichterObjectApplyVelocity
    lda <zWaveCounter
    lda OBJ_WORK_D,x
    clc
    adc #$02
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_G,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    inc OBJ_ANIM_TIMER,x
    rts

; @original RichterKind12Frame 6E:D05F
; WHAT IT DOES: Kind $0C: runs its state's handler: its start, then kind 5's flight, stuck and fall.
; HOW: RichterStateDoubled; the four words at $D065.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind12Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind12States,x)

; @original RichterKind12Start 6E:D06D
; WHAT IT DOES: Kind $0C's state 0: thrown as kind 5, then moved down by the word at $D0A4 by its place among
; three, his facing, and across by the word at $D0A0 by his facing.
; HOW: RichterKind5Throw; RichterObjectFromPlayer; the two words added to OBJ_Y and OBJ_X of the slot as 16-bit adds
; (one run each, by the slot doubled in X; no flag read after).
; HOW (words): 16-bit: OBJ_Y and OBJ_X of the slot plus the table words, one add each.
; Entry: zRichterObject the slot. Exit: X the slot; Y the facing's index; no caller reads more.
RichterKind12Start:
.a8
.i8
    ldx <zRichterObject
    jsr RichterKind5Throw
    txa
    sec
    sbc #$05
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterKind12Drops,y
    clc
    adc OBJ_Y,x
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    jsr RichterObjectFromPlayer
    lda OBJ_FACING_LEFT
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterKind12Across,y
    clc
    adc OBJ_X,x
    sta OBJ_X,x
    sep #$20
.a8
    plx
    rts

; @original RichterKind8Frame 6E:D0BA
; WHAT IT DOES: Kind 8: in flight, as RichterKind8Fly. At state 0: emptied while the player is hurt; once
; RichterFlagsAgainstFour lets it, the lead (slot 5) makes slots 6 to 15 kind 8; each takes his facing, his
; place offset (0, $E8), speed $0100 at angle $A4, hit timer $0A, its delay and count the byte at $D133 by
; slot, marked, animation 6 started, hitbox on; the lead then unmarked, sound 9, sprite set 3, animation $19.
; HOW: RichterFlagsAgainstFour; RichterObjectFromPlayer, RichterObjectAtPlayer, RichterObjectMarkOn,
; RichterObjectStartAnimation, RichterObjectHitboxOn; RichterObjectMarkOff, SoundCommand, a tail jump to
; RichterObjectSetAnimation.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last loop, table index or call leaves it; no
; caller reads more.
RichterKind8Frame:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    beq RichterKind8Frame_at0
    jmp RichterKind8Fly
RichterKind8Frame_at0:
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    bne RichterKind8Frame_at1
    JUMP VecClearObject
RichterKind8Frame_at1:
    CALL RichterFlagsAgainstFour
    beq RichterKind8Frame_at2
    rts
RichterKind8Frame_at2:
    cpx #$05
    bne RichterKind8Frame_at3
    ldy #$06
    lda #$08
RichterKind8Frame_at4:
    sta OBJ_KIND,y
    iny
    cpy #$10
    bne RichterKind8Frame_at4
RichterKind8Frame_at3:
    jsr RichterObjectFromPlayer
    lda #$00
    sta <zTemp04
    lda #$E8
    sta <zTemp06
    jsr RichterObjectAtPlayer
    lda #$00
    sta OBJ_WORK_F,x
    lda #$01
    sta OBJ_WORK_G,x
    lda #$A4
    sta OBJ_WORK_D,x
    lda #$0A
    sta OBJ_WORK_N,x
    lda RichterKind8Delays,x
    sta OBJ_WORK_I,x
    sta OBJ_WORK_J,x
    jsr RichterObjectMarkOn
    lda #$06
    jsr RichterObjectStartAnimation
    jsr RichterObjectHitboxOn
    cpx #$05
    beq RichterKind8Frame_at5
    rts
RichterKind8Frame_at5:
    jsr RichterObjectMarkOff
    lda #$09
    CALL VecSoundCommand
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$19
    jmp RichterObjectSetAnimation

; @original RichterKind8Fly 6E:D143
; WHAT IT DOES: Kind 8, a chain led by slot 5: each waits out its delay moving with the scroll; the lead
; wobbles its angle (the byte at $CF57 by facing), grows its speed by $18, moves as kind $0B, and records its
; velocity in the path at $D1DE by its count; emptied below the map's second screen or off $60-$9F of a
; side screen. A tail link, while the one before it is out, takes the lead's velocity from the path its own
; delay back and moves with the scroll; else it is emptied.
; HOW: OBJ_WORK_I the delay, OBJ_WORK_J the count; RichterKind11Move; RichterObjectScrollAndMove; ClearObject.
; HOW (words): 16-bit: OBJ_VX and OBJ_VY stored to / loaded from the path (long address) as words. High and low bytes of OBJ_X and OBJ_Y alone are compared with constants.
; Entry: the slot (X). Exit: X kept; Y its last path index or as its calls leave it; no caller reads more.
RichterKind8Fly:
.a8
.i8
    lda OBJ_WORK_I,x
    beq RichterKind8Fly_at0
    dec OBJ_WORK_I,x
    jmp RichterObjectScrollAndMove
RichterKind8Fly_at0:
    cpx #$05
    beq Skip_richter_objects_2842
    jmp RichterKind8Fly_at1
Skip_richter_objects_2842:
    ldy OBJ_FACING_LEFT,x
    lda OBJ_WORK_D,x
    clc
    adc RichterKind11Wobble,y
    sta OBJ_WORK_D,x
    lda #$18
    clc
    adc OBJ_WORK_F,x
    sta OBJ_WORK_F,x
    lda #$00
    adc OBJ_WORK_G,x
    sta OBJ_WORK_G,x
    jsr RichterKind11Move
    lda OBJ_WORK_J,x
    asl a
    asl a
    tay
    txa
    asl a
    phx
    tyx
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    sta f:RichterKind8Path,x
    lda OBJ_VY,y
    sta f:RichterKind8Path+2,x
    sep #$20
.a8
    plx
    inc OBJ_WORK_J,x
    lda OBJ_Y+1,y
    cmp #$02
    beq RichterKind8Fly_at2
    lda OBJ_X+1,y
    beq RichterKind8Fly_at3
    lda OBJ_X,y
    cmp #$60
    bcc RichterKind8Fly_at3
    cmp #$A0
    bcs RichterKind8Fly_at3
    beq RichterKind8Fly_at2
RichterKind8Fly_at2:
    JUMP VecClearObject
RichterKind8Fly_at3:
    rts
RichterKind8Fly_at1:
    lda OBJ_KIND-1,x
    bne RichterKind8Fly_at4
    JUMP VecClearObject
RichterKind8Fly_at4:
    lda OBJ_WORK_J+5
    sec
    sbc OBJ_WORK_J,x
    asl a
    asl a
    tay
    txa
    asl a
    phx
    tyx
    tay
    rep #$20
.a16
    lda f:RichterKind8Path,x
    sta OBJ_VX,y
    lda f:RichterKind8Path+2,x
    sta OBJ_VY,y
    sep #$20
.a8
    plx
    jsr RichterObjectScrollAndMove
    rts

; @original RichterKind13Frame 6E:D2DE
; WHAT IT DOES: Kind $0D: runs its state's handler.
; HOW: RichterStateDoubled; the four words at $D2E4.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind13Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind13States,x)

; @original RichterKind13Start 6E:D2EC
; WHAT IT DOES: Kind $0D's state 0 as kind $0B's; once started, speed $0160, the wobble $3C, animation $17.
; HOW: RichterKind11Start; a tail jump to RichterObjectSetAnimation.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind13Start:
.a8
.i8
    jsr RichterKind11Start
    lda OBJ_STATE,x
    bne RichterKind13Start_at0
    rts
RichterKind13Start_at0:
    lda #$60
    sta OBJ_WORK_F,x
    lda #$01
    sta OBJ_WORK_G,x
    lda #$3C
    sta OBJ_WORK_I,x
    lda #$17
    jmp RichterObjectSetAnimation

; @original RichterKind13Fly 6E:D309
; WHAT IT DOES: Kind $0D in flight as kind $0B; when its wobble runs out, the next state, and all but the lead
; (slot 5) are emptied.
; HOW: RichterKind11Fly; ClearObject.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind13Fly:
.a8
.i8
    jsr RichterKind11Fly
    lda OBJ_WORK_I,x
    bne RichterKind13Fly_at0
    inc OBJ_STATE,x
    cpx #$05
    beq RichterKind13Fly_at0
    JUMP VecClearObject
RichterKind13Fly_at0:
    rts

; @original RichterKind13Hold 6E:D31C
; WHAT IT DOES: Kind $0D held by the player while he attacks (step 1): hit timer $0D, sprite set 1, his facing,
; animation $15, the next state, at his place, its pieces placed.
; HOW: RichterObjectFromPlayer, RichterObjectSetAnimation, RichterKind13AtPlayer; a jump to RichterKind13Place.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind13Hold:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_SUBSTATE
    cmp #$01
    beq RichterKind13Hold_at0
    rts
RichterKind13Hold_at0:
    lda #$0D
    sta OBJ_WORK_N,x
    lda #$01
    sta OBJ_SPRITE_SET,x
    jsr RichterObjectFromPlayer
    ldy OBJ_STATE
    lda #$15
    jsr RichterObjectSetAnimation
    inc OBJ_STATE,x
    jsr RichterKind13AtPlayer
    jmp RichterKind13Place

; @original RichterKind13AtPlayer 6E:D344
; WHAT IT DOES: Kind $0D at the player's place, moved further across by facing in his states $0B and $0C
; (the words at $D392 and $D396).
; HOW: RichterObjectAtPlayerPlace; the word of the table added to OBJ_X of the slot as one 16-bit add (slot doubled in X).
; Entry: the slot (X). Exit: X kept; Y the facing's index in the player's states $0B and $0C; no caller
; reads more.
RichterKind13AtPlayer:
.a8
.i8
    jsr RichterObjectAtPlayerPlace
    lda OBJ_STATE
    cmp #$0B
    beq RichterKind13AtPlayer_at0
    cmp #$0C
    beq RichterKind13AtPlayer_at1
    rts
RichterKind13AtPlayer_at0:
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterKind13ReachA,y
    clc
    adc OBJ_X,x
    sta OBJ_X,x
    sep #$20
.a8
    plx
    rts
RichterKind13AtPlayer_at1:
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterKind13ReachB,y
    clc
    adc OBJ_X,x
    sta OBJ_X,x
    sep #$20
.a8
    plx
    rts

; @original RichterKind13Swing 6E:D377
; WHAT IT DOES: Kind $0D swinging: his facing, at his place; its pieces placed while the animation runs; at its
; end slots from this one to $0E are emptied.
; HOW: RichterObjectFromPlayer, RichterKind13AtPlayer, RichterObjectAnimationRunning, RichterKind13Place;
; ClearObject with X pushed.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind13Swing:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectFromPlayer
    jsr RichterKind13AtPlayer
    jsr RichterObjectAnimationRunning
    beq RichterKind13Swing_at0
    jmp RichterKind13Place
RichterKind13Swing_at0:
    phx
RichterKind13Swing_at1:
    CALL VecClearObject
    inx
    cpx #$0F
    bne RichterKind13Swing_at1
    plx
    rts

; @original RichterKind13Place 6E:D39A
; WHAT IT DOES: Places kind $0D's pieces by its frame: the list at $DD48 by twice the frame less $6E.
; HOW: zTemp00-01; RichterKind13Pieces with X pushed.
; HOW (words): 16-bit: the list pointer loaded as a word into zTemp00-01.
; Entry: the slot (X). Exit: X kept; Y as the pieces leave it; no caller reads more.
RichterKind13Place:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$6E
    asl a
    tay
    rep #$20
.a16
    lda RichterKind13Lists,y
    sta <zTemp00
    sep #$20
.a8
    phx
    jsr RichterKind13Pieces
    plx
    rts

; @original RichterKind13Pieces 6E:D3B2
; WHAT IT DOES: Places kind $0D's six pieces (slots 6 to 11) round slot 5 by the list at zTemp00-01: a count,
; then for each its Y offset, its X offset (taken from the lead's X when he faces left), and its hitbox;
; each with hit timer $0D and its hitbox on.
; HOW: Reads through the zero page pointer; RichterObjectHitboxFrom with Y pushed. The Z it takes is that of the INY
; after the hitbox byte, never set here, so a byte of 0 takes the table's first hitbox, not none.
; HOW (words): 16-bit: the list words (through the pointer, two bytes a read) added to or subtracted from the lead's OBJ_X and OBJ_Y into the piece's; the left-facing offset also in zTemp04-05. Y advances two per word; the INY before RichterObjectHitboxFrom is kept (its Z is read there).
; Entry: zTemp00-01 the list of pieces. Exit: X one past the last piece, Y past the list; no caller reads
; more.
RichterKind13Pieces:
.a8
.i8
    ldx #$06
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp03
    iny
RichterKind13Pieces_at2:
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda (<zTemp00),y
    iny
    iny
    clc
    adc OBJ_Y+10
    sta OBJ_Y,x
    sep #$20
.a8
    lda OBJ_FACING_LEFT+5
    bne RichterKind13Pieces_at0
    rep #$20
.a16
    lda (<zTemp00),y
    iny
    iny
    clc
    adc OBJ_X+10
    sta OBJ_X,x
    sep #$20
.a8
    bra RichterKind13Pieces_at1
RichterKind13Pieces_at0:
    rep #$20
.a16
    lda (<zTemp00),y
    sta <zTemp04
    iny
    iny
    lda OBJ_X+10
    sec
    sbc <zTemp04
    sta OBJ_X,x
    sep #$20
.a8
RichterKind13Pieces_at1:
    plx
    lda (<zTemp00),y
    iny
    phy
    jsr RichterObjectHitboxFrom
    ply
    lda #$0D
    sta OBJ_WORK_N,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    inx
    dec <zTemp03
    beq Skip_richter_objects_3138
    jmp RichterKind13Pieces_at2
Skip_richter_objects_3138:
    rts

; @original RichterKind14Frame 6E:D41A
; WHAT IT DOES: Kind $0E: at state 0, script 2 on slot 3 until the player's animation reaches step 2; then
; $A0 frames, sound $33, the raster stage kept (PlayerKeptRasterStage) and set to 2, the next state. Then,
; when its frames run out, the raster stage given back and it is emptied; on even wave counts, a drop (kind
; $0F) in the slot 6 plus its count when free: its place from the four bytes at $D56D by its other count
; (X wobbling by the wave counter's low bits), sprite set 1, frame $61, the speeds (X entry 4 by facing, Y
; entry 5), hit timer $0B, hitbox on; the counts move on (the second in BCD, both kept below $10).
; HOW: StartSoleScriptSlot with X pushed; SoundCommand; zRasterStage; SetVelocityXFromTable,
; NegateVelocityXIfFacingLeft, SetVelocityYFromTable, RichterObjectHitboxOn with X pushed and swapped;
; ClearObject.
; HOW (words): 16-bit: the drop table's words into zTemp00-01 and zTemp02-03; the drop's OBJ_Y from zTemp00-01 and OBJ_X from zTemp03 over the low sum, one store each.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind14Frame:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne RichterKind14Frame_at0
    lda OBJ_ANIMATION_AT
    cmp #$02
    beq RichterKind14Frame_at1
    phx
    ldx #$03
    lda #$02
    CALL VecStartSoleScriptSlot
    plx
    rts
RichterKind14Frame_at1:
    lda #$A0
    sta OBJ_HURT_TIMER,x
    lda #$33
    CALL VecSoundCommand
    lda <zRasterStage
    sta PlayerKeptRasterStage
    lda #$02
    sta <zRasterStage
    jmp RichterObjectNextState
RichterKind14Frame_at0:
    dec OBJ_HURT_TIMER,x
    bne RichterKind14Frame_at2
    lda PlayerKeptRasterStage
    sta <zRasterStage
    JUMP VecClearObject
RichterKind14Frame_at2:
    lda <zWaveCounter
    and #$01
    beq RichterKind14Frame_at3
    rts
RichterKind14Frame_at3:
    lda OBJ_WORK_D,x
    clc
    adc #$06
    tay
    lda OBJ_KIND,y
    beq RichterKind14Frame_at4
    rts
RichterKind14Frame_at4:
    lda #$0F
    sta OBJ_KIND,y
    lda OBJ_WORK_E,x
    phx
    SXY_KEEP
    asl a
    asl a
    tay
    rep #$20
.a16
    lda RichterKind14Drops,y
    sta <zTemp00
    lda RichterKind14Drops+2,y
    sta <zTemp02
    sep #$20
.a8
    lda <zTemp03
    xba
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp02
    pha
    txa
    asl a
    tay
    pla
    rep #$20
.a16
    sta OBJ_X,y
    lda <zTemp00
    sta OBJ_Y,y
    sep #$20
.a8
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$61
    sta OBJ_FRAME,x
    lda #$04
    CALL SetVelocityXFromTable
    CALL NegateVelocityXIfFacingLeft
    lda #$05
    CALL SetVelocityYFromTable
    lda #$0B
    sta OBJ_WORK_N,x
    jsr RichterObjectHitboxOn
    plx
    lda OBJ_WORK_E,x
    inc a
    and #$0F
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sed
    clc
    adc #$01
    cld
    and #$0F
    sta OBJ_WORK_D,x
    rts

; @original RichterKind15Frame 6E:D4DA
; WHAT IT DOES: Kind $0F, a drop of kind $0E: its frame by its slot's bit 0 and the wave counter (the four
; bytes at $D569), marked, moved with the scroll; struck, a shot; emptied below the map; its hitbox on only
; on every eighth wave count.
; HOW: RichterObjectMarkOn, RichterObjectScrollAndMove, RichterKind15Shot; ClearObject.
; HOW (words): Byte data kept: the Y high byte alone is compared with 1.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind15Frame:
.a8
.i8
    ldx <zRichterObject
    txa
    and #$01
    eor <zWaveCounter
    and #$03
    tay
    lda RichterKind15Frames,y
    sta OBJ_FRAME,x
    jsr RichterObjectMarkOn
    jsr RichterObjectScrollAndMove
    lda OBJ_HIT_BY_SLOT,x
    beq RichterKind15Frame_at0
    jsr RichterKind15Shot
RichterKind15Frame_at0:
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    beq RichterKind15Frame_at1
    stz OBJ_HIT_BY_SLOT,x
    stz OBJ_HITBOX_ON,x
    TST_KEEP $07, <zWaveCounter
    bne RichterKind15Frame_at2
    inc OBJ_HITBOX_ON,x
RichterKind15Frame_at2:
    rts
RichterKind15Frame_at1:
    JUMP VecClearObject

; @original RichterKind15Shot 6E:D511
; WHAT IT DOES: When a drop is struck by an object whose OBJ_HITBOX_ON is 2 or more, a kind $9C object in the
; first free slot from $30 to $3F at that object's place, $10 up and wobbling across by the wave counter.
; HOW: The point in zTemp00-03 (16-bit: OBJ_X plus the sign-extended wobble, OBJ_Y plus $FFF0); ClearObject,
; RichterObjectToPoint; X pushed. zTemp04, the original's scratch for the wobble's sign, is not written.
; Entry: the shot's slot and the slot that hit it (X, A). Exit: X kept; no caller reads more.
RichterKind15Shot:
.a8
.i8
    phx
    tax
    lda OBJ_HITBOX_ON,x
    cmp #$02
    bcc RichterKind15Shot_at0
    txa
    asl a
    tay
    lda <zWaveCounter
    lsr a
    lsr a
    lsr a
    and #$1F
    sec
    sbc #$10
    rep #$20
.a16
    SEXT8
    clc
    adc OBJ_X,y
    sta <zTemp00
    lda OBJ_Y,y
    clc
    adc #$FFF0
    sta <zTemp02
    sep #$20
.a8
    ldx #$30
RichterKind15Shot_at3:
    lda OBJ_KIND,x
    beq RichterKind15Shot_at2
    inx
    cpx #$40
    bne RichterKind15Shot_at3
RichterKind15Shot_at0:
    plx
    rts
RichterKind15Shot_at2:
    CALL VecClearObject
    lda #$9C
    sta OBJ_KIND,x
    jsr RichterObjectToPoint
    plx
    rts

; @original RichterKind16Frame 6E:D5AD
; WHAT IT DOES: Kind $10: runs its state's handler, some of them kind 6's.
; HOW: RichterStateDoubled; the seven words at $D5B3.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind16Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind16States,x)

; @original RichterKind16Start 6E:D5C1
; WHAT IT DOES: Kind $10's state 0: the first (slot 4) sounds $5F, sets TimeSlowMode 2 and zFadeCount 1, and
; makes slots 4 to 15 kind $10; each takes its place as kind 6's does, sprite attribute $85, its circling
; start, animation $16 started.
; HOW: SoundCommand; RichterKind6Places; RichterKind6CircleStart; a jump to RichterObjectStartAnimation.
; HOW (words): 16-bit: OBJ_X and OBJ_Y loaded from the place words.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind16Start:
.a8
.i8
    ldx <zRichterObject
    txa
    sec
    sbc #$04
    asl a
    asl a
    cmp #$04
    bne RichterKind16Start_at0
    lda #$5F
    CALL VecSoundCommand
    lda #$02
    sta TimeSlowMode
    lda #$01
    sta <zFadeCount
    ldy #$04
    lda #$10
RichterKind16Start_at1:
    sta OBJ_KIND,y
    iny
    cpy #$10
    bne RichterKind16Start_at1
    lda #$04
RichterKind16Start_at0:
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterKind6Places,y
    sta OBJ_X,x
    lda RichterKind6Places+2,y
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    lda #$85
    sta OBJ_SPRITE_ATTR,x
    jsr RichterKind6CircleStart
    lda #$16
    jmp RichterObjectStartAnimation

; @original RichterKind16Aim 6E:D60F
; WHAT IT DOES: Kind $10 waiting out its two timers as kind 6; then animation $16 and, with a target, flies at
; it (speed $0380 at the angle to it), $70 frames, hit timer $0C, hitbox on; with none, animation $0F and the
; timer cleared; the next state.
; HOW: RichterObjectSetAnimation, RichterFindTarget, RichterAngleToObject, SetVelocityFromAngle with A pushed,
; RichterObjectHitboxOn, RichterObjectNextState.
; HOW (words): 16-bit: zTemp00-01 = $0380.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind16Aim:
.a8
.i8
    ldx <zRichterObject
    dec OBJ_HURT_TIMER,x
    beq RichterKind16Aim_at0
    rts
RichterKind16Aim_at0:
    lda OBJ_ANIM_TIMER,x
    beq RichterKind16Aim_at1
    dec OBJ_ANIM_TIMER,x
    rts
RichterKind16Aim_at1:
    lda #$16
    jsr RichterObjectSetAnimation
    jsr RichterFindTarget
    bcc RichterKind16Aim_at2
    jsr RichterAngleToObject
    pha
    rep #$20
.a16
    lda #$0380
    sta <zTemp00
    sep #$20
.a8
    pla
    CALL VecSetVelocityFromAngle
    lda #$70
    sta OBJ_ANIM_TIMER,x
    lda #$0C
    sta OBJ_WORK_N,x
    jsr RichterObjectHitboxOn
    jmp RichterObjectNextState
RichterKind16Aim_at2:
    lda #$0F
    jsr RichterObjectSetAnimation
    stz OBJ_ANIM_TIMER,x
    jmp RichterObjectNextState

; @original RichterKind16Fly 6E:D655
; WHAT IT DOES: Kind $10 flying at its target: when its animation ends, hitbox and attribute off, the next
; state; while its timer runs, moved, turned back both ways at $38; at its end stopped, hitbox off, animation
; $0F.
; HOW: RichterObjectAnimationRunning; NegateVelocityX ($D869) and RichterObjectNegateVelocityY; a jump to
; RichterObjectApplyVelocity; RichterObjectStop.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind16Fly:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectAnimationRunning
    beq RichterKind16Fly_at0
    lda OBJ_ANIM_TIMER,x
    beq RichterKind16Fly_at1
    cmp #$38
    bne RichterKind16Fly_at2
    CALL VecNegateVelocityX
    jsr RichterObjectNegateVelocityY
RichterKind16Fly_at2:
    dec OBJ_ANIM_TIMER,x
    jmp RichterObjectApplyVelocity
RichterKind16Fly_at1:
    jsr RichterObjectStop
    stz OBJ_HITBOX_ON,x
    lda #$0F
    sta OBJ_ANIMATION,x
    rts
RichterKind16Fly_at0:
    stz OBJ_HITBOX_ON,x
    stz OBJ_SPRITE_ATTR,x
    jmp RichterObjectNextState

; @original RichterFindTarget 6E:D686
; WHAT IT DOES: Finds the first enemy (slots $10 to $57) to aim at: OBJ_HITBOX_ON 2, its health's bit 7
; clear, on the first screen across and down.
; HOW: A scan by Y.
; HOW (words): Byte data kept: the high bytes of OBJ_X and OBJ_Y are ORed (Z made again by ORA #0 after the pull; C kept).
; Entry: nothing. Exit: true (C set) with the target's slot in Y, or false (C clear) with Y past the last
; slot.
RichterFindTarget:
.a8
.i8
    ldy #$10
RichterFindTarget_at1:
    lda OBJ_HITBOX_ON,y
    cmp #$02
    bne RichterFindTarget_at0
    lda OBJ_HEALTH,y
    bmi RichterFindTarget_at0
    phx
    tya
    asl a
    tax
    lda OBJ_X+1,x
    ora OBJ_Y+1,x
    plx
    ora #$00
    bne RichterFindTarget_at0
    sec
    rts
RichterFindTarget_at0:
    iny
    cpy #$58
    bne RichterFindTarget_at1
    clc
    rts

; @original RichterKind17Frame 6E:D6A5
; WHAT IT DOES: Kind $11, held by the player at his steps 2 and 3: otherwise a kind 3 companion is made sure
; of and it is emptied. At state 0, once his animation reaches step 2, frame $7A, sprite set 1, his facing and
; place, the next state; then at his place, its sprite attribute by bit 0 of the wave counter (the two bytes
; at $D6EA).
; HOW: RichterClaimKind3Slot, ClearObject; RichterObjectFromPlayer, RichterObjectAtPlayerPlace,
; RichterObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind17Frame:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_SUBSTATE
    cmp #$02
    beq RichterKind17Frame_at0
    lda OBJ_SUBSTATE
    cmp #$03
    beq RichterKind17Frame_at0
    jsr RichterClaimKind3Slot
    JUMP VecClearObject
RichterKind17Frame_at0:
    lda OBJ_STATE,x
    bne RichterKind17Frame_at1
    lda OBJ_ANIMATION_AT
    cmp #$02
    beq RichterKind17Frame_at2
    rts
RichterKind17Frame_at2:
    lda #$7A
    sta OBJ_FRAME,x
    lda #$01
    sta OBJ_SPRITE_SET,x
    jsr RichterObjectFromPlayer
    jsr RichterObjectAtPlayerPlace
    jmp RichterObjectNextState
RichterKind17Frame_at1:
    jsr RichterObjectAtPlayerPlace
    lda <zWaveCounter
    and #$01
    tay
    lda RichterKind17Attributes,y
    sta OBJ_SPRITE_ATTR,x
    rts

; @original RichterKind18Frame 6E:D6EC
; WHAT IT DOES: Kind $12: runs its state's handler.
; HOW: RichterStateDoubled; the seven words at $D6F2.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind18Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind18States,x)

; @original RichterKind18Start 6E:D700
; WHAT IT DOES: Kind $12's state 0: once the player's animation reaches step 2, his facing and place, then
; flies at the screen's point ($80, $50) at speed $0400, animation $18 started.
; HOW: RichterObjectFromPlayer, RichterObjectAtPlayerPlace; the delta to zTemp00-03; AngleFromDelta,
; SetVelocityFromAngle with A pushed; a jump to RichterObjectStartAnimation.
; HOW (words): 16-bit: zTemp00-01 = $0080 - OBJ_X and zTemp02-03 = $0050 - OBJ_Y as words; zTemp00-01 = $0400.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind18Start:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_ANIMATION_AT
    cmp #$02
    beq RichterKind18Start_at0
    rts
RichterKind18Start_at0:
    jsr RichterObjectFromPlayer
    jsr RichterObjectAtPlayerPlace
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0080
    sec
    sbc OBJ_X,y
    sta <zTemp00
    lda #$0050
    sec
    sbc OBJ_Y,y
    sta <zTemp02
    sep #$20
.a8
    CALL VecAngleFromDelta
    pha
    rep #$20
.a16
    lda #$0400
    sta <zTemp00
    sep #$20
.a8
    pla
    CALL VecSetVelocityFromAngle
    lda #$18
    jmp RichterObjectStartAnimation

; @original RichterKind18Fly 6E:D741
; WHAT IT DOES: Kind $12 flying to the screen's middle: moved; there ($7C-$83 across, $48-$57 down), stopped;
; once its animation ends, script 2 on slot 3, both halves get a hitbox $38 by $18 (crossed), on, hit timer
; $0E, $10 frames, the next state; the second half at its place.
; HOW: RichterObjectApplyVelocity; RichterObjectStop, RichterObjectAnimationWait; StartSoleScriptSlot with X pushed;
; runs on into RichterKind18Pair.
; HOW (words): Byte data kept: the low bytes of OBJ_X and OBJ_Y are compared with constants.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more. While the animation runs, RichterObjectAnimationWait drops this routine's return
; address.
RichterKind18Fly:
.a8
.i8
    ldx <zRichterObject
    jsr RichterObjectApplyVelocity
    txa
    asl a
    tay
    lda OBJ_X,y
    cmp #$7C
    bcc RichterKind18Fly_at0
    cmp #$84
    bcs RichterKind18Fly_at0
    lda OBJ_Y,y
    cmp #$48
    bcc RichterKind18Fly_at0
    cmp #$58
    bcs RichterKind18Fly_at0
    jsr RichterObjectStop
RichterKind18Fly_at0:
    jsr RichterObjectAnimationWait
    phx
    ldx #$03
    lda #$02
    CALL VecStartSoleScriptSlot
    plx
    lda #$38
    sta OBJ_HITBOX_HALF_W,x
    sta OBJ_HITBOX_HALF_H+1,x
    lda #$18
    sta OBJ_HITBOX_HALF_H,x
    sta OBJ_HITBOX_HALF_W+1,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    sta OBJ_HITBOX_ON+1,x
    lda #$0E
    sta OBJ_WORK_N,x
    sta OBJ_WORK_N+1,x
    lda #$10
    sta OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x

; @original RichterKind18Pair 6E:D793
; WHAT IT DOES: The second half of kind $12 (the next slot) at its place.
; HOW: OBJ_X_LO and OBJ_Y_LO copied.
; HOW (words): Byte data kept: only the low bytes are copied to the next slot.
; Entry: the slot (X). Exit: X kept; no caller reads more.
RichterKind18Pair:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_X,y
    sta OBJ_X+2,y
    lda OBJ_Y,y
    sta OBJ_Y+2,y
    rts

; @original RichterKind18Hold 6E:D7A0
; WHAT IT DOES: Kind $12 holding in the middle, marked; when its frames run out, Y speed entry 6, $FF frames,
; the next state.
; HOW: RichterKind18Mark, SetVelocityYFromTable, RichterObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind18Hold:
.a8
.i8
    ldx <zRichterObject
    jsr RichterKind18Mark
    dec OBJ_ANIM_TIMER,x
    beq RichterKind18Hold_at0
    rts
RichterKind18Hold_at0:
    lda #$06
    CALL SetVelocityYFromTable
    lda #$FF
    sta OBJ_ANIM_TIMER,x
    jmp RichterObjectNextState

; @original RichterKind18Rise 6E:D7B8
; WHAT IT DOES: Kind $12 rising: when its frames run out, as RichterKind18End; moved, its half paired; past $80
; frames left, its Y speed $10 less a frame; off the first screen, back on it with a step of $40 across and
; sound $35 or $36 by bit 7 of the step's sum, paired again; marked.
; HOW: RichterObjectApplyVelocity, RichterKind18Pair, RichterObjectAddXLow, SoundCommand; runs on into
; RichterKind18Mark.
; HOW (words): 16-bit: OBJ_VY plus $FFF0. Byte data kept: the Y high byte tested and cleared alone; the X low byte add by RichterObjectAddXLow (no carry into the high byte).
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind18Rise:
.a8
.i8
    ldx <zRichterObject
    dec OBJ_ANIM_TIMER,x
    bne Skip_richter_objects_3675
    jmp RichterKind18End
Skip_richter_objects_3675:
    jsr RichterObjectApplyVelocity
    jsr RichterKind18Pair
    lda OBJ_ANIM_TIMER,x
    cmp #$80
    bcc RichterKind18Rise_at0
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$FFF0
    sta OBJ_VY,y
    sep #$20
.a8
RichterKind18Rise_at0:
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq RichterKind18Mark
    lda #$00
    sta OBJ_Y+1,y
    lda #$40
    jsr RichterObjectAddXLow
    asl a
    rol a
    and #$01
    tay
    lda RichterKind18Sounds,y
    CALL VecSoundCommand
    jsr RichterKind18Pair

; @original RichterKind18Mark 6E:D7F8
; WHAT IT DOES: Marks kind $12 on.
; HOW: RichterObjectMarkOn.
; Entry: the slot (X). Exit: X kept; no caller reads more.
RichterKind18Mark:
.a8
.i8
    jsr RichterObjectMarkOn
    rts

; @original RichterKind18End 6E:D7FC
; WHAT IT DOES: Kind $12's rise ends: $24 frames, the next state.
; HOW: A jump to RichterObjectNextState.
; Entry: the slot (X). Exit: X kept; no caller reads more.
RichterKind18End:
.a8
.i8
    lda #$24
    sta OBJ_ANIM_TIMER,x
    jmp RichterObjectNextState

; @original RichterKind18Fade 6E:D804
; WHAT IT DOES: Kind $12's end begins: $40 rows of points, the count cleared, unmarked, the next state.
; HOW: RichterObjectMarkOff; a jump to RichterObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind18Fade:
.a8
.i8
    ldx <zRichterObject
    lda #$40
    sta OBJ_WORK_D,x
    stz OBJ_WORK_E,x
    jsr RichterObjectMarkOff
    jmp RichterObjectNextState

; @original RichterKind18Points 6E:D814
; WHAT IT DOES: Kind $12's end: eleven points from $6C00 to the stage overlay's entry at $8009 each frame, its
; OBJ_WORK_E in zTemp0F for each and what the stage's code leaves there kept; when its rows run out, both
; halves emptied.
; HOW: RichterDeathPointStep; ClearObject.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind18Points:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_WORK_E,x
    sta <zTemp10
    lda #$6C
    sta <zTemp09
    lda #$00
    sta <zTemp08
    ldx #$0B
RichterKind18Points_at0:
    lda <zTemp10
    sta <zTemp0F
    jsr RichterDeathPointStep
    bne RichterKind18Points_at0
    lda <zTemp0F
    ldx <zRichterObject
    sta OBJ_WORK_E,x
    dec OBJ_WORK_D,x
    beq RichterKind18Points_at1
    rts
RichterKind18Points_at1:
    inx
    CALL VecClearObject
    dex
    JUMP VecClearObject

; @original RichterClaimKind3Slot 6E:D845
; WHAT IT DOES: MariaClaimKind3Slot in Richter's overlay, the same bytes at his address: a companion of kind
; 3 in slot 1 when it is empty; nothing when slot 1 holds kind 3; else slot 2 when it is empty.
; HOW: MariaClaimKind3Slot's body with his JSR's return.
; Entry, exit: as MariaClaimKind3Slot.
RichterClaimKind3Slot:
.a8
.i8
    phx
    ldx #$01
    lda OBJ_KIND,x
    bne RichterClaimKind3Slot_at0
    bra RichterClaimKind3Slot_at1
RichterClaimKind3Slot_at0:
    cmp #$03
    beq RichterClaimKind3Slot_at2
    inx
    lda OBJ_KIND,x
    bne RichterClaimKind3Slot_at2
RichterClaimKind3Slot_at1:
    CALL VecClearObject
    lda #$03
    sta OBJ_KIND,x
RichterClaimKind3Slot_at2:
    plx
    rts

; @original RichterObjectNegateVelocityY 6E:D86C
; WHAT IT DOES: Turns an object's vertical velocity round.
; HOW: A tail jump to NegateVelocityY (through its kernel vector).
; Entry: the slot (X). Exit: A, N, Z, C and V as NegateVelocityY leaves them.
RichterObjectNegateVelocityY:
.a8
.i8
    JUMP VecNegateVelocityY

; @original RichterKind19Frame 6E:D86F
; WHAT IT DOES: Kind $13: runs its state's handler.
; HOW: RichterStateDoubled; the three words at $D875.
; Entry: zRichterObject the slot. Exit: as the state's handler leaves X and Y.
RichterKind19Frame:
.a8
.i8
    CALL RichterStateDoubled
    jmp (RichterKind19States,x)

; @original RichterKind19Start 6E:D87B
; WHAT IT DOES: Kind $13's state 0: once the player's animation reaches step 2, frame $12, sprite set 3, his
; facing, the next state, at him.
; HOW: RichterObjectFromPlayer, RichterObjectNextState; runs on into RichterKind19AtPlayer.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind19Start:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_ANIMATION_AT
    cmp #$02
    bne RichterKind19AtPlayer_at0
    lda #$12
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_SPRITE_SET,x
    jsr RichterObjectFromPlayer
    jsr RichterObjectNextState

; @original RichterKind19AtPlayer 6E:D894
; WHAT IT DOES: Kind $13 at the player, offset ($F2, $FB).
; HOW: RichterObjectAtPlayer.
; Entry: the slot (X). Exit: X kept; no caller reads more.
RichterKind19AtPlayer:
.a8
.i8
    lda #$F2
    sta <zTemp04
    lda #$FB
    sta <zTemp06
    jsr RichterObjectAtPlayer
RichterKind19AtPlayer_at0:
    rts

; @original RichterKind19Hold 6E:D8A0
; WHAT IT DOES: Kind $13 at the player; once his step is 0, X speed entry 5 by facing, frame 0, the next
; state, and slots 6 to 13 copy its place as links (kind $14) with its facing and sprite flip.
; HOW: RichterKind19AtPlayer, SetVelocityXFromTable, NegateVelocityXIfFacingLeft, RichterObjectNextState,
; ClearObjectInYAndCopyPlace.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind19Hold:
.a8
.i8
    ldx <zRichterObject
    jsr RichterKind19AtPlayer
    lda OBJ_SUBSTATE
    bne RichterKind19Hold_at0
    lda #$05
    CALL SetVelocityXFromTable
    CALL NegateVelocityXIfFacingLeft
    stz OBJ_FRAME,x
    jsr RichterObjectNextState
    ldy #$06
RichterKind19Hold_at1:
    CALL ClearObjectInYAndCopyPlace
    lda #$14
    sta OBJ_KIND,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_SPRITE_FLIP,x
    sta OBJ_SPRITE_FLIP,y
    iny
    cpy #$0E
    bne RichterKind19Hold_at1
RichterKind19Hold_at0:
    rts

; @original RichterKind19Fly 6E:D8D8
; WHAT IT DOES: Kind $13 flying: up to 8 times, a stop (OBJ_WORK_L) takes its X speed away; moved with the
; scroll; its X speed grows by the word at $D8D4 by facing; emptied once it is $20 into a screen beside.
; HOW: OBJ_WORK_M the stops; RichterObjectScrollAndMove; ClearObject.
; HOW (words): 16-bit: OBJ_VX cleared as a word and increased by the pull word. Byte data kept: the X high and low bytes alone are tested.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind19Fly:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_WORK_M,x
    cmp #$08
    bcs RichterKind19Fly_at0
    lda OBJ_WORK_L,x
    beq RichterKind19Fly_at0
    stz OBJ_WORK_L,x
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    stz OBJ_VX,x
    sep #$20
.a8
    plx
    inc OBJ_WORK_M,x
RichterKind19Fly_at0:
    jsr RichterObjectScrollAndMove
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterKind19Pulls,y
    clc
    adc OBJ_VX,x
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    txa
    asl a
    tay
    lda OBJ_X+1,y
    beq RichterKind19Fly_at1
    bmi RichterKind19Fly_at2
    lda OBJ_X,y
    cmp #$20
    bcc RichterKind19Fly_at1
    JUMP VecClearObject
RichterKind19Fly_at2:
    lda OBJ_X,y
    cmp #$E0
    bcs RichterKind19Fly_at1
    JUMP VecClearObject
RichterKind19Fly_at1:
    rts

; @original RichterKind20Frame 6E:D945
; WHAT IT DOES: Kind $14, a link swinging round slot 5: emptied once slot 5 is empty; at state 0 its angle the
; byte at $DA2F by slot, frame $2C, sprite set 1, the next state, the head (slot 6) frame $12, sprite set 3
; and sound 9; hit timer $0A, hitbox on. Then as RichterKind20Swing.
; HOW: RichterObjectNextState, SoundCommand, a tail jump to RichterObjectHitboxOn; RichterKind20Swing.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last table index, loop or call leaves it; no
; caller reads more.
RichterKind20Frame:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_KIND+5
    bne RichterKind20Frame_at0
    JUMP VecClearObject
RichterKind20Frame_at0:
    lda OBJ_STATE,x
    bne RichterKind20Swing
    lda RichterKind20Angles,x
    sta OBJ_WORK_E,x
    lda #$2C
    sta OBJ_FRAME,x
    lda #$01
    sta OBJ_SPRITE_SET,x
    jsr RichterObjectNextState
    cpx #$06
    bne RichterKind20Frame_at1
    lda #$12
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$09
    CALL VecSoundCommand
RichterKind20Frame_at1:
    lda #$0A
    sta OBJ_WORK_N,x
    jmp RichterObjectHitboxOn

; @original RichterKind20Struck 6E:D982
; WHAT IT DOES: Notes on slot 5's OBJ_WORK_L whether the object that tested this link is striking
; (OBJ_HITBOX_ON 2 or more), clearing OBJ_HIT_BY_SLOT then.
; HOW: Stores.
; Entry: the slot (X). Exit: X kept; Y the slot that hit it; no caller reads more.
RichterKind20Struck:
.a8
.i8
    stz OBJ_WORK_L+5
    ldy OBJ_HIT_BY_SLOT,x
    lda OBJ_HITBOX_ON,y
    cmp #$02
    bcc RichterKind20Struck_at0
    lda #$01
    sta OBJ_WORK_L+5
    stz OBJ_HIT_BY_SLOT,x
RichterKind20Struck_at0:
    rts

; @original RichterKind20Swing 6E:D998
; WHAT IT DOES: A link of kind $14 swinging round slot 5: the strike noted; its reach (OBJ_WORK_F-G) grows by
; $0100 to $6000, its width (OBJ_WORK_H-I) by $40 to $1800; its angle (OBJ_WORK_E) 4 on; placed at slot 5
; plus the reach by the angle's cosine across and the width by its sine down.
; HOW: RichterKind20Struck; ScaleByCosine and ScaleBySine (through their kernel vectors), the product's high
; byte with its sign.
; HOW (words): 16-bit: OBJ_X and OBJ_Y of the slot = slot 5's plus the sign-extended product byte, one add each. OBJ_WORK_F-G and H-I are separate byte arrays, not words; zTemp00/zTemp04 (the sign byte scratch) are not written.
; Entry: the slot (X). Exit: X kept; Y 0 after the scales; no caller reads more.
RichterKind20Swing:
.a8
.i8
    jsr RichterKind20Struck
    lda OBJ_WORK_G,x
    cmp #$60
    bcs RichterKind20Swing_at0
    lda #$00
    clc
    adc OBJ_WORK_F,x
    sta OBJ_WORK_F,x
    lda #$01
    adc OBJ_WORK_G,x
    sta OBJ_WORK_G,x
RichterKind20Swing_at0:
    lda OBJ_WORK_I,x
    cmp #$18
    bcs RichterKind20Swing_at1
    lda #$40
    clc
    adc OBJ_WORK_H,x
    sta OBJ_WORK_H,x
    lda #$00
    adc OBJ_WORK_I,x
    sta OBJ_WORK_I,x
RichterKind20Swing_at1:
    lda #$00
    clc
    adc OBJ_WORK_D,x
    sta OBJ_WORK_D,x
    lda #$04
    clc
    adc OBJ_WORK_E,x
    sta OBJ_WORK_E,x
    lda OBJ_WORK_H,x
    sta <zTemp00
    lda OBJ_WORK_I,x
    sta <zTemp01
    lda OBJ_WORK_E,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct2
    SEXT8
    clc
    adc OBJ_X+10
    sta OBJ_X,y
    sep #$20
.a8
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_G,x
    sta <zTemp01
    lda OBJ_WORK_E,x
    CALL VecScaleBySine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct2
    SEXT8
    clc
    adc OBJ_Y+10
    sta OBJ_Y,y
    sep #$20
.a8
    rts

; @original RichterObjectSlotLast 6E:DA3D
; WHAT IT DOES: RichterObjectSlot again, kind $15's handler: the same bytes at this address.
; HOW: RichterObjectSlot's body.
; Entry, exit: as RichterObjectSlot.
RichterObjectSlotLast:
.a8
.i8
    ldx <zRichterObject
    rts

; @original RichterObjectAnimationWait 6E:DA40
; WHAT IT DOES: Steps an object's animation and, unless it has ended or shows frame 0, returns to
; its caller's caller, so the caller's own work waits for the end.
; HOW: RichterObjectAnimationTick; Z from it; the assembly drops the return address with two pulls.
; Entry: X object. Exit, Z set: as the tick. Otherwise the caller's return address is gone, A its
; high byte, N and Z from it; its caller then ends at once.
RichterObjectAnimationWait:
.a8
.i8
    jsr RichterObjectAnimationTick
    beq RichterObjectAnimationWait_at0
    pla
    pla
RichterObjectAnimationWait_at0:
    rts

; @original MariaClaimSlotsB 6D:AC8B
; WHAT IT DOES: Takes every free one of object slots $0B to $0E for an object of kind $18.
; HOW: OBJ_KIND zero is free: ClearObject (through its kernel vector), then the kind.
; Untraced: a slot already in use ($AC90 taken); no script had one taken when she jumped.
; Entry: nothing. Exit: X $0F; A the last kind read or $18; N clear, Z and C set from the CPX. Y and V kept.
MariaClaimSlotsB:
.a8
.i8
    ldx #$0B
MariaClaimSlotsB_at1:
    lda OBJ_KIND,x
    bne MariaClaimSlotsB_at0
    CALL VecClearObject
    lda #$18
    sta OBJ_KIND,x
MariaClaimSlotsB_at0:
    inx
    cpx #$0F
    bne MariaClaimSlotsB_at1
    rts

; @original MariaReplaceSlotsOneTwo 6D:AFBA
; WHAT IT DOES: Clears object slots 1 and 2 as kind 4, each unless it holds kind 1 or 2.
; HOW: OBJ_KIND compared with 1 and 2; MariaClearSlotAsKind for slot 1, then a run on into it for slot 2.
; Untraced: a slot of kind 1 or 2 ($AFC3, $AFC7, $AFD1 and $AFD5 taken); no script had one there.
; Entry: nothing. Exit: Y 4, X 2; slot 2 kept, A its kind, N, Z and C from comparing it with 1 or 2; else A 4, N
; and Z from it, C from comparing the kind with 2. V kept.
MariaReplaceSlotsOneTwo:
.a8
.i8
    ldy #$04
    ldx #$01
    lda OBJ_KIND,x
    cmp #$01
    beq MariaReplaceSlotsOneTwo_at0
    cmp #$02
    beq MariaReplaceSlotsOneTwo_at0
    jsr MariaClearSlotAsKind
MariaReplaceSlotsOneTwo_at0:
    inx
    lda OBJ_KIND,x
    cmp #$01
    beq MariaClearSlotAsKind_at0
    cmp #$02
    beq MariaClearSlotAsKind_at0

; @original MariaClearSlotAsKind 6D:AFD7
; WHAT IT DOES: Clears an object slot and gives it a kind.
; HOW: ClearObject (through its kernel vector), then Y into OBJ_KIND.
; Entry: X object, Y the kind. Exit: A the kind, N and Z from it. X, Y, C and V kept.
MariaClearSlotAsKind:
.a8
.i8
    CALL VecClearObject
    tya
    sta OBJ_KIND,x
MariaClearSlotAsKind_at0:
    rts

; @original MariaObjectAddXLow 6E:C27C
; WHAT IT DOES: RichterObjectAddXLow in Maria's player overlay (01DD), the same instructions at her address.
; HOW: RichterObjectAddXLow's body.
; HOW (words): Kept as the low half of a carry pair across two calls.
; Entry, exit: as RichterObjectAddXLow.
MariaObjectAddXLow:
.a8
.i8
    phy
    pha
    txa
    asl a
    tay
    pla
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    ply
    ora #$00
    rts

; @original MariaObjectAddXHigh 6E:C284
; WHAT IT DOES: RichterObjectAddXHigh in Maria's player overlay (01DD), the same instructions at her address.
; HOW: RichterObjectAddXHigh's body.
; HOW (words): Kept as the high half of a carry pair across two calls.
; Entry, exit: as RichterObjectAddXHigh.
MariaObjectAddXHigh:
.a8
.i8
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    adc OBJ_X+1,y
    sta OBJ_X+1,y
    ply
    ora #$00
    rts

; @original MariaObjectFallCapped 6E:C2CB
; WHAT IT DOES: Adds an object's own pull (OBJ_WORK_H and OBJ_WORK_I) to its Y speed, held at $0700.
; HOW: A word add into OBJ_VY_LO and OBJ_VY_HI; at 7 and up the speed is set to $0700.
; Untraced: the hold at $0700 ($C2E4); no script let one of her objects fall that fast.
; HOW (words): 16-bit: OBJ_VY plus the pull (OBJ_WORK_I:H as B:A), then the hold $0700. Flags reproduced: A = the high byte with N and Z from it (XBA), C and V from the add; at the hold A 7, N Z from it, C kept.
; Entry: X object. Exit: A the speed's high byte, V from its add; rising, N, Z and C from the add; falling slower
; than 7, N, Z and C from comparing it with 7; held, A 7, N and Z from it, C set. X and Y kept.
MariaObjectFallCapped:
.a8
.i8
    lda OBJ_WORK_I,x
    xba
    lda OBJ_WORK_H,x
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
.a16
    clc
    adc OBJ_VY,x
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    xba
    bmi MariaObjectFallCapped_at0
    cmp #$07
    bcc MariaObjectFallCapped_at0
    php
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$0700
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    plp
    lda #$07
MariaObjectFallCapped_at0:
    rts

; @original MariaObjectAgainstScroll 6E:C328
; WHAT IT DOES: Moves an object by the negative of the frame's scroll on both axes, so it stays put on the map
; while the screen moves.
; HOW: ScrollSpeedX and ScrollSpeedY negated, signed into zTemp10; X through MariaObjectAddXLow and
; MariaObjectAddXHigh, Y by a word add of its own.
; Untraced: the sign byte of a negative scroll, $C332 and $C346 (the scroll's negative was never below zero).
; HOW (words): 16-bit: each scroll speed negated as a byte, sign-extended and added to OBJ_X and OBJ_Y as words; A = the Y high byte with N and Z by XBA; C and V from the add; zTemp10 is not written.
; Entry: X object. Exit: A the Y position's high byte, N, Z, C and V from its add. X and Y kept. Clobbers zTemp10.
MariaObjectAgainstScroll:
.a8
.i8
    phy
    txa
    asl a
    tay
    lda ScrollSpeedX
    eor #$FF
    inc a
    rep #$20
.a16
    SEXT8
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    sep #$20
.a8
    lda ScrollSpeedY
    eor #$FF
    inc a
    rep #$20
.a16
    SEXT8
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
.a8
    ply
    xba
    rts

; @original MariaObjectMove 6E:C358
; WHAT IT DOES: Moves an object by its velocity, and against the scroll unless the camera holds still (mode $17).
; HOW: CameraMode, MariaObjectAgainstScroll, then on into MariaObjectApplyVelocity.
; Untraced: the camera's mode $17, which skips the scroll ($C35D taken).
; Entry: X object. Exit: as MariaObjectApplyVelocity. Clobbers zTemp10.
MariaObjectMove:
.a8
.i8
    lda CameraMode
    cmp #$17
    beq MariaObjectApplyVelocity
    jsr MariaObjectAgainstScroll

; @original MariaObjectApplyVelocity 6E:C361
; WHAT IT DOES: Moves an object by its velocity, Y then X.
; HOW: ApplyVelocityY, then a tail jump into ApplyVelocityX (through their kernel vectors).
; Entry: X object. Exit: as ApplyVelocityX. Clobbers zTemp10.
MariaObjectApplyVelocity:
.a8
.i8
    CALL VecApplyVelocityY
    JUMP VecApplyVelocityX

; @original MariaObjectFacingVelocity 6E:C369
; WHAT IT DOES: Turns an object's X velocity round when it faces left.
; HOW: OBJ_FACING_LEFT, then NegateVelocityX (through its kernel vector).
; Entry: X object. Exit: facing right, A 0, Z set; else as NegateVelocityX. X and Y kept.
MariaObjectFacingVelocity:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    beq MariaObjectFacingVelocity_at0
    CALL VecNegateVelocityX
MariaObjectFacingVelocity_at0:
    rts

; @original MariaObjectMarkOn 6E:C37C
; WHAT IT DOES: RichterObjectMarkOn in Maria's player overlay (01DD), the same instructions at her address.
; HOW: RichterObjectMarkOn's body.
; Entry, exit: as RichterObjectMarkOn.
MariaObjectMarkOn:
.a8
.i8
    lda #$10
    ora OBJ_SPRITE_ATTR,x
    sta OBJ_SPRITE_ATTR,x
    rts

; @original MariaObjectFromPlayer 6E:C387
; WHAT IT DOES: Gives an object Maria's OBJ_SPRITE_FLIP, doubled, and her facing; the doubled byte is written twice.
; HOW: The doubling once inline, then on into the copy of RichterObjectFromPlayer at $C38E, which calls
; MariaObjectTake2FE8 and copies the facing.
; Entry: X object. Exit: as RichterObjectFromPlayer.
MariaObjectFromPlayer:
.a8
.i8
    lda OBJ_SPRITE_FLIP
    asl a
    sta OBJ_SPRITE_FLIP,x
    jsr MariaObjectTake2FE8
    lda OBJ_FACING_LEFT
    sta OBJ_FACING_LEFT,x
    rts

; @original MariaObjectTake2FE8 6E:C397
; WHAT IT DOES: RichterObjectTake2FE8 in Maria's player overlay (01DD), the same bytes.
; HOW: RichterObjectTake2FE8's body.
; Entry, exit: as RichterObjectTake2FE8.
MariaObjectTake2FE8:
.a8
.i8
    lda OBJ_SPRITE_FLIP
    asl a
    sta OBJ_SPRITE_FLIP,x
    rts

; @original MariaObjectAtPlayer 6E:C4EC
; WHAT IT DOES: RichterObjectAtPlayer in Maria's player overlay (01DD), the same bytes.
; HOW: RichterObjectAtPlayer's body.
; HOW (words): 16-bit: as RichterObjectAtPlayer.
; Entry, exit: as RichterObjectAtPlayer.
MariaObjectAtPlayer:
.a8
.i8
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zTemp04
    SEXT8
    sta <zTemp04
    lda <zTemp06
    SEXT8
    sta <zTemp06
    sep #$20
.a8
    lda OBJ_FACING_LEFT,x
    beq MariaObjectAtPlayer_at2
    rep #$20
.a16
    sec
    lda #$0000
    sbc <zTemp04
    sta <zTemp04
    sep #$20
.a8
MariaObjectAtPlayer_at2:
    rep #$20
.a16
    lda OBJ_X
    clc
    adc <zTemp04
    sta OBJ_X,y
    lda OBJ_Y
    clc
    adc <zTemp06
    sta OBJ_Y,y
    sep #$20
.a8
    ply
    xba
    rts

; @original MariaObjectNextState 6E:C589
; WHAT IT DOES: RichterObjectNextState in Maria's player overlay (01DD), the same instructions at her address.
; HOW: RichterObjectNextState's body.
; Entry, exit: as RichterObjectNextState.
MariaObjectNextState:
.a8
.i8
    inc OBJ_STATE,x
    rts

; @original MariaObjectClear 6E:C677
; WHAT IT DOES: Clears an object: the end her object handlers branch to.
; HOW: A tail jump into ClearObject (through its kernel vector).
; Entry: X object. Exit: every register and flag kept.
MariaObjectClear:
.a8
.i8
    JUMP VecClearObject

; @original MariaObjectSlot 6E:C703
; WHAT IT DOES: RichterObjectSlot in Maria's player overlay (01DD), the same instructions at her address.
; HOW: RichterObjectSlot's body.
; Entry, exit: as RichterObjectSlot.
MariaObjectSlot:
.a8
.i8
    ldx <zRichterObject
    rts

; @original MariaObjectAccelerate 6E:C880
; WHAT IT DOES: Adds to an object's X speed the step for the way it faces, and says whether the speed's sign
; changed.
; HOW: The word from her table at $C8A2 by OBJ_FACING_LEFT, added into OBJ_VX_LO and OBJ_VX_HI; the old high byte kept in
; zTemp00 and its bit 7 compared.
; HOW (words): 16-bit: OBJ_VX plus the step word; the old high byte is kept in zTemp00 as before; A = new high byte (XBA) XOR it, AND $80: N, Z from it, C and V from the add.
; Entry: X object. Exit: A $80 if the sign changed, else 0, N and Z from it; C and V from the high byte's add; Y
; twice the facing. X kept.
MariaObjectAccelerate:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    lda OBJ_VX+1,x
    sta <zTemp00
    rep #$20
.a16
    lda MariaObjectAccelSteps,y
    clc
    adc OBJ_VX,x
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    xba
    eor <zTemp00
    and #$80
    rts

; @original MariaObjectNearPlayer 6E:C8A6
; WHAT IT DOES: Says whether an object is at Maria: within 4 across and $12 down of her point (her Y plus her
; OBJ_HITBOX_DY), on the first screen; on the second screen down it counts as near at once.
; HOW: OBJ_Y_HI against 1, OBJ_X_HI, the X difference plus 4 against 8, the Y difference plus $12 against $24.
; Untraced: the second screen ($C8AB taken) and an object below the first screen ($C8CC taken).
; HOW (words): Byte data kept: high bytes tested alone, low byte differences against constants; Y kept by SLOT2/YKEEP (flags kept).
; Entry: X object. Exit: C set if near; A the last value tested, N and Z from its test; V from the last add. X and
; Y kept. Clobbers zTemp00.
MariaObjectNearPlayer:
.a8
.i8
    SLOT2
    lda OBJ_Y+1,y
    cmp #$01
    beq MariaObjectNearPlayer_at0
    lda OBJ_Y
    clc
    adc OBJ_HITBOX_DY
    sta <zTemp00
    lda OBJ_X+1,y
    bne MariaObjectNearPlayer_at1
    lda OBJ_X,y
    sec
    sbc OBJ_X
    clc
    adc #$04
    cmp #$08
    bcs MariaObjectNearPlayer_at1
    lda OBJ_Y+1,y
    bne MariaObjectNearPlayer_at1
    lda OBJ_Y,y
    sec
    sbc <zTemp00
    clc
    adc #$12
    cmp #$24
    bcs MariaObjectNearPlayer_at1
MariaObjectNearPlayer_at0:
    sec
    YKEEP
    rts
MariaObjectNearPlayer_at1:
    clc
    YKEEP
    rts

; @original MariaObjectAnimationRunning 6E:DD8C
; WHAT IT DOES: RichterObjectAnimationRunning in Maria's player overlay (01DD).
; HOW: The same instructions with her tick, MariaObjectAnimationTick at $DD95.
; Entry, exit: as RichterObjectAnimationRunning.
MariaObjectAnimationRunning:
.a8
.i8
    jsr MariaObjectAnimationTick
    lda OBJ_HURT_TIMER,x
    cmp #$FF
    rts

; @original MariaObjectAnimationTick 6E:DD95
; WHAT IT DOES: RichterObjectAnimationTick in Maria's player overlay (01DD), the same bytes.
; HOW: RichterObjectAnimationTick's body with her layout: its calls go to MariaObjectAnimationList
; at $DDC8, where his C would read his list.
; Entry, exit: as RichterObjectAnimationTick.
MariaObjectAnimationTick:
.a8
.i8
    lda OBJ_HURT_TIMER,x
    cmp #$FF
    bne MariaObjectAnimationTick_at0
    rts
MariaObjectAnimationTick_at0:
    dec OBJ_HURT_TIMER,x
    bne MariaObjectSetAnimation_at0
    inc OBJ_SCROLL_BAND,x
    bra MariaObjectSetAnimation_at1

; @original MariaObjectSetAnimation 6E:DDA7
; WHAT IT DOES: RichterObjectSetAnimation in Maria's player overlay (01DD), the same bytes.
; HOW: RichterObjectSetAnimation's body with her layout: its calls go to MariaObjectAnimationList.
; Entry, exit: as RichterObjectSetAnimation.
MariaObjectSetAnimation:
.a8
.i8
    sta OBJ_WORK_A,x
MariaObjectSetAnimation_at3:
    stz OBJ_SCROLL_BAND,x
MariaObjectSetAnimation_at1:
    jsr MariaObjectAnimationList
    lda (<zTemp00),y
    sta OBJ_HURT_TIMER,x
    cmp #$FF
    bne MariaObjectSetAnimation_at2
    rts
MariaObjectSetAnimation_at2:
    cmp #$FE
    beq MariaObjectSetAnimation_at3
MariaObjectSetAnimation_at4:
    iny
    lda (<zTemp00),y
    sta OBJ_FRAME,x
    rts
MariaObjectSetAnimation_at0:
    jsr MariaObjectAnimationList
    bra MariaObjectSetAnimation_at4

; @original MariaObjectAnimationList 6E:DDC8
; WHAT IT DOES: RichterObjectAnimationList in Maria's player overlay (01DD).
; HOW: The same instructions with her table of object animations at $DDDD, $344 above his.
; Entry, exit: as RichterObjectAnimationList.
MariaObjectAnimationList:
.a8
.i8
    lda OBJ_WORK_A,x
    asl a
    tay
    lda MariaObjectAnimations,y
    sta <zTemp00
    lda MariaObjectAnimations+1,y
    sta <zTemp01
    lda OBJ_SCROLL_BAND,x
    asl a
    tay
    rts
