; Richter's own objects (the whip, its two pieces, the strike's spark): asm/rondo/object/richter_objects.s
; converted for the SA-1 (the routines Stage 0 runs, and the ones they run on into). Conventions:
; snes/game/player_input.s's head. An object's word fields (OBJ_X, OBJ_Y) by slot are reached with the slot
; doubled in Y; where the original keeps Y (or a caller could read it), Y is pushed meanwhile, and N and Z,
; which the pull takes, are made again from A where the original's last operation left them from A.

.p816
.include "state.inc"
.include "huc.inc"

.export RichterObjectAddXLow, RichterObjectAddXHigh, RichterObjectMarkOn, RichterCompanions
.export RichterCompanionByKind, RichterCompanionKind3, RichterCompanionKind4, RichterCompanionAtPlayer
.export RichterObjects, RichterObjectByKind, RichterObjectMarkOff, RichterObjectFromPlayer, RichterObjectTake2FE8
.export RichterObjectSlot, RichterWhipFrame, RichterObjectQuicken, RichterObjectFlash, RichterObjectCharge
.export RichterWhipStrike, RichterWhipSpark, RichterKind22Frame, RichterObjectStartAnimation
.export RichterObjectNextState, RichterObjectScrollAndMove, RichterObjectApplyVelocity, RichterObjectAtPlayer
.export RichterObjectAtPlayerPlace, RichterObjectToPoint, RichterObjectAnimationRunning
.export RichterObjectAnimationTick, RichterObjectSetAnimation, RichterObjectAnimationList
.export RichterObjectHitboxOff, RichterObjectHitboxOn, RichterObjectHitboxByFrame, RichterObjectHitboxFrom

.import VecClearObject, VecApplyVelocityX, VecApplyVelocityY
.import RichterCompanionKind1, RichterKind2Frame, RichterKind3Frame, RichterKind4Frame, RichterKind5Frame
.import RichterKind6Frame, RichterKind7Frame, RichterKind8Frame, RichterKind9Frame, RichterKind10Frame
.import RichterKind11Frame, RichterKind12Frame, RichterKind13Frame, RichterKind14Frame, RichterKind15Frame
.import RichterKind16Frame, RichterKind17Frame, RichterKind18Frame, RichterKind19Frame, RichterKind20Frame
.import RichterObjectSlotLast
.import RichterCompanionPlaces, RichterCompanionPlaceByState, RichterChargePads, RichterFlashFlags
.import RichterWhipAnimations, RichterFrameHitboxes, RichterObjectHitboxes, RichterObjectAnimations

.segment "CODE"
.a8
.i8

; @original RichterObjectAddXLow 6E:C00C
; WHAT IT DOES: Adds to an object's X low byte. HOW: OBJ_X's low byte by the slot doubled.
; Entry: A the amount, X object. Exit: A the low byte, N, Z, C and V from the add. X and Y kept.
RichterObjectAddXLow:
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
    jmp VecClearObject

; @original RichterCompanions 6E:C32C
; WHAT IT DOES: Runs the whip's two pieces, slots 1 and 2. HOW: RichterCompanionByKind with zRichterObject the slot.
; Entry: nothing. Exit: X 3; Y as the last handler left it; no caller reads more.
RichterCompanions:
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
    lda OBJ_KIND,x
    asl a
    tax
    jmp (RichterCompanionKinds,x)

; The pieces' handlers by kind, as the disc's table at $C340 holds them (gamedata.py checks its words).
RichterCompanionKinds:
    .addr RichterObjectSlot, RichterCompanionKind1, RichterCompanionKind1, RichterCompanionKind3
    .addr RichterCompanionKind4

; @original RichterCompanionKind4 6E:C34A
; WHAT IT DOES: A whip piece of kind 4: first, his facing and flip, marked, at its place by him, sprite set 3,
; animation $1B; then moved with the scroll and its speed, and cleared at the animation's end; else kept at
; its place (runs on into RichterCompanionAtPlayer).
; HOW: RichterObjectFromPlayer, RichterObjectMarkOn, RichterObjectSetAnimation, RichterObjectScrollAndMove,
; RichterObjectAnimationRunning.
; Entry: zRichterObject the slot. Exit: X the slot; Y as its last call leaves it; no caller reads more.
RichterCompanionKind4:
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
    stx <zRichterObject
    lda OBJ_KIND,x
    asl a
    tax
    jmp (RichterObjectKinds,x)

; His objects' handlers by kind, as the disc's table at $C3BE holds them (gamedata.py checks its words).
RichterObjectKinds:
    .addr RichterObjectSlot, RichterWhipFrame, RichterKind2Frame, RichterKind3Frame, RichterKind4Frame
    .addr RichterKind5Frame, RichterKind6Frame, RichterKind7Frame, RichterKind8Frame, RichterKind9Frame
    .addr RichterKind10Frame, RichterKind11Frame, RichterKind12Frame, RichterKind13Frame, RichterKind14Frame
    .addr RichterKind15Frame, RichterKind16Frame, RichterKind17Frame, RichterKind18Frame, RichterKind19Frame
    .addr RichterKind20Frame, RichterObjectSlotLast, RichterKind22Frame

; @original RichterObjectMarkOff 6E:C3EC
; WHAT IT DOES: Clears bit 4 of an object's sprite attribute. HOW: AND.
; Entry: X object. Exit: A the new OBJ_SPRITE_ATTR, N and Z from it. X, Y, C and V kept.
RichterObjectMarkOff:
    lda #$EF
    and OBJ_SPRITE_ATTR,x
    sta OBJ_SPRITE_ATTR,x
    rts

; @original RichterObjectFromPlayer 6E:C3F8
; WHAT IT DOES: An object takes his flip (doubled) and his facing. HOW: RichterObjectTake2FE8.
; Entry: X object. Exit: A the facing, N and Z from it, C as RichterObjectTake2FE8. X, Y and V kept.
RichterObjectFromPlayer:
    jsr RichterObjectTake2FE8
    lda OBJ_FACING_LEFT
    sta OBJ_FACING_LEFT,x
    rts

; @original RichterObjectTake2FE8 6E:C401
; WHAT IT DOES: An object takes his sprite flip, shifted left. HOW: OBJ_SPRITE_FLIP of slot 0, ASL.
; Entry: X object. Exit: A the value, N and Z from it, C Richter's bit 7. X, Y and V kept.
RichterObjectTake2FE8:
    lda OBJ_SPRITE_FLIP
    asl a
    sta OBJ_SPRITE_FLIP,x
    rts

; @original RichterObjectSlot 6E:C409
; WHAT IT DOES: The slot being run, into X (kind 0's handler: nothing to do). HOW: zRichterObject.
; Entry: nothing. Exit: X the slot, N and Z from it. A, Y, C and V kept.
RichterObjectSlot:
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
    jmp VecClearObject

; @original RichterObjectQuicken 6E:C47C
; WHAT IT DOES: Once a swing, at step 6 after a strike: the whip's frame and his held four frames longer (his
; one less).
; HOW: OBJ_WORK_G marks it done; OBJ_HURT_TIMER of the whip and of slot 0.
; Entry: X object. Exit: X and Y kept. Stopped, A what was read last, N and Z from it, or from comparing the
; step with 6; quickened, A the whip's timer less 1, N and Z from the mark's increment, C clear, V from the add.
RichterObjectQuicken:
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
    jsr VecClearObject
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
    ldx <zRichterObject
    jsr RichterObjectScrollAndMove
    jsr RichterObjectAnimationRunning
    beq @clear
    rts
@clear:
    jmp VecClearObject

; @original RichterObjectStartAnimation 6E:C5BD
; WHAT IT DOES: Starts an object's animation, sprite set 1, and its next state (runs on into
; RichterObjectNextState).
; HOW: RichterObjectSetAnimation.
; Entry: the object and the animation (X, A). Exit: X kept; Y, C and V as RichterObjectSetAnimation left them.
RichterObjectStartAnimation:
    jsr RichterObjectSetAnimation
    lda #$01
    sta OBJ_SPRITE_SET,x

; @original RichterObjectNextState 6E:C5C5
; WHAT IT DOES: An object's next state. HOW: INC.
; Entry: X object. Exit: N and Z from the new state. A, X, Y, C and V kept.
RichterObjectNextState:
    inc OBJ_STATE,x
    rts

; @original RichterObjectScrollAndMove 6E:CE3D
; WHAT IT DOES: Moves an object with the scroll (both ways, against the scroll's speed; not in camera mode
; $17), then by its own speed (runs on into RichterObjectApplyVelocity).
; HOW: ScrollSpeedX negated into its X (RichterObjectAddXLow and RichterObjectAddXHigh, the sign through
; zTemp10); ScrollSpeedY negated into its Y by the slot doubled (Y kept).
; Entry: the object (X). Exit: as RichterObjectApplyVelocity.
RichterObjectScrollAndMove:
    lda CameraMode
    cmp #$17
    beq RichterObjectApplyVelocity
    stz <zTemp10
    lda ScrollSpeedX
    eor #$FF
    inc a
    bpl @x_positive
    dec <zTemp10
@x_positive:
    jsr RichterObjectAddXLow
    lda <zTemp10
    jsr RichterObjectAddXHigh
    stz <zTemp10
    lda ScrollSpeedY
    eor #$FF
    inc a
    bpl @y_positive
    dec <zTemp10
@y_positive:
    phy
    pha
    txa
    asl a
    tay
    pla
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    lda <zTemp10
    adc OBJ_Y+1,y
    sta OBJ_Y+1,y
    ply

; @original RichterObjectApplyVelocity 6E:CE73
; WHAT IT DOES: Moves an object by its speeds. HOW: VecApplyVelocityY, then VecApplyVelocityX.
; Entry: the object (X). Exit: X and Y kept; A, N, Z, C and V as ApplyVelocityX leaves them.
RichterObjectApplyVelocity:
    jsr VecApplyVelocityY
    jmp VecApplyVelocityX

; @original RichterObjectAtPlayer 6E:CE7B
; WHAT IT DOES: Puts an object at his place plus an offset (zTemp04 across, mirrored when the object faces
; left; zTemp06 down), both sign-extended through zTemp05 and zTemp07.
; HOW: His OBJ_X and OBJ_Y plus the offsets a byte at a time into the object's by its slot doubled (Y kept).
; Entry: X object, zTemp04 and zTemp06. Exit: A the Y position's high byte, N, Z, C and V from its add. X and Y
; kept.
RichterObjectAtPlayer:
    stz <zTemp05
    stz <zTemp07
    lda <zTemp04
    bpl @across
    dec <zTemp05
@across:
    lda <zTemp06
    bpl @down
    dec <zTemp07
@down:
    lda OBJ_FACING_LEFT,x
    beq @place
    lda #$00
    sec
    sbc <zTemp04
    sta <zTemp04
    lda #$00
    sbc <zTemp05
    sta <zTemp05
@place:
    phy
    txa
    asl a
    tay
    lda OBJ_X
    clc
    adc <zTemp04
    sta OBJ_X,y
    lda OBJ_X+1
    adc <zTemp05
    sta OBJ_X+1,y
    lda OBJ_Y
    clc
    adc <zTemp06
    sta OBJ_Y,y
    lda OBJ_Y+1
    adc <zTemp07
    sta OBJ_Y+1,y
    ply
    ora #$00
    rts

; @original RichterObjectAtPlayerPlace 6E:CEBE
; WHAT IT DOES: Puts an object at his place (runs on into RichterObjectToPoint with his X and Y).
; HOW: His OBJ_X and OBJ_Y as words into zTemp00-01 and zTemp02-03.
; Entry: X object. Exit: as RichterObjectToPoint.
RichterObjectAtPlayerPlace:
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
; Entry: X object. Exit: A the Y position's high byte, N and Z from it. X, Y, C and V kept.
RichterObjectToPoint:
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
    jsr RichterObjectAnimationTick
    lda OBJ_HURT_TIMER,x
    cmp #$FF
    rts

; @original RichterObjectAnimationTick 6E:DA51
; WHAT IT DOES: An object's RichterAnimationTick: counts down the frame on show, at zero the next step.
; HOW: OBJ_HURT_TIMER, OBJ_ANIMATION_AT and OBJ_FRAME by slot.
; Entry: X object. Exit: as RichterAnimationTick.
RichterObjectAnimationTick:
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
; Entry: X object. Exit: A and Y twice the step, N and Z from it, C the step's bit 7. X and V kept.
RichterObjectAnimationList:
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
    stz OBJ_HITBOX_ON,x
    rts

; @original RichterObjectHitboxOn 6E:DD1F
; WHAT IT DOES: An object's hitbox on, by its frame (runs on into RichterObjectHitboxByFrame).
; HOW: OBJ_HITBOX_ON 1.
; Entry: X object. Exit: as RichterObjectHitboxByFrame.
RichterObjectHitboxOn:
    lda #$01
    sta OBJ_HITBOX_ON,x

; @original RichterObjectHitboxByFrame 6E:DD24
; WHAT IT DOES: An object's hitbox by its frame (runs on into RichterObjectHitboxFrom).
; HOW: RichterFrameHitboxes by OBJ_FRAME.
; Entry: X object. Exit: none, A 0, Z set, N clear, Y the frame. Otherwise as RichterObjectHitboxFrom.
RichterObjectHitboxByFrame:
    ldy OBJ_FRAME,x
    lda RichterFrameHitboxes,y

; @original RichterObjectHitboxFrom 6E:DD2A
; WHAT IT DOES: An object's hitbox from the table; none clears it.
; HOW: RichterObjectHitboxes by the hitbox times four.
; Entry: A the hitbox, Z set for none, X object. Exit: none, as RichterObjectHitboxOff. Otherwise A the half
; height, N and Z from it, Y four times the hitbox, C from the shifts. X and V kept.
RichterObjectHitboxFrom:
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
