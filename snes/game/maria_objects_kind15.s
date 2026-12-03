; Maria's kinds 15 and 16: asm/rondo/object/maria_objects_kind15.s converted for the SA-1 (19 routines). Conventions: snes/game/player_input.s's head.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are two bytes a slot: 16-bit accesses by the slot doubled in a free
; index register, single bytes (the original's _LO or _HI array alone) with the same index.

.p816
.include "state.inc"
.include "slot.inc"

.export MariaKind16, MariaKind16Clear, MariaKind16Start, MariaKind16Fly
.export MariaKind16Wait, MariaKind16Drift, MariaObjectFlyReset, MariaObjectFlyAlong
.export MariaKind16Circle, MariaKind22, MariaKind15, MariaKind15Clear
.export MariaKind15Start, MariaKind15Fly, MariaKind15Swoop, MariaKind15Ride
.export MariaObjectSteerByPad, MariaKind15Spawn, MariaKind15Rain

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaKind16States 6E:D603 5
; @disc code MariaKind15States 6E:D783 6
; @disc bytes MariaKind15StartPlaces 6E:D9E5 4
; @disc bytes MariaKind15RideSpeedsHi 6E:D9E9 4
; @disc bytes MariaKind15StartPlacesLeft 6E:D9ED 8
; @disc bytes MariaKind15StartSpeedsX 6E:D9F5 8
; @disc bytes MariaKind15StartSpeedsY 6E:D9FD 8
; @disc bytes MariaKind15RainPlaces 6E:DA05 32

; @original MariaKind16 6E:D5FD
; WHAT IT DOES: The handler of kind 16: its state's routine from MariaKind16States (start, fly, wait, drift, circle).
; HOW: MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaKind16:
.a8
.i8
    CALL MariaStateDoubled
    jmp (MariaKind16States,x)

; @original MariaKind16Clear 6E:D60D
; WHAT IT DOES: Clears kind 16's object when she is hit before it starts.
; HOW: The tail JMP to ClearObject through the kernel's vector.
; Entry: X the object. Exit: X kept.
MariaKind16Clear:
.a8
.i8
    JUMP VecClearObject

; @original MariaKind16Start 6E:D610
; WHAT IT DOES: Kind 16's state 0: cleared when she is hit; at her frame $51 it takes a hitbox $80 square, live,
; OBJ_WORK_N $0E, the place $FFC4, $A3 (left of the screen), sprite set 1, frame $28, its mark, speed $0300 at angle
; $24, timer $44, and its next state.
; HOW: Her OBJ_STATE and OBJ_FRAME; the stores, MariaObjectMarkOn; the tail JMP to MariaObjectNextState. OBJ_X = $FFC4 is one 16-bit store, OBJ_Y's low byte alone is stored (byte data).
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind16Start:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    beq MariaKind16Clear
    lda OBJ_FRAME
    cmp #$51
    beq @r103
    jmp MariaKind16Start_at0
@r103:
    lda #$40
    sta OBJ_HITBOX_HALF_H,x
    sta OBJ_HITBOX_HALF_W,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$0E
    sta OBJ_WORK_N,x
    txa
    asl a
    tay
    lda #$A3
    sta OBJ_Y,y
    rep #$20
    .a16
    lda #$FFC4
    sta OBJ_X,y
    sep #$20
    .a8
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$28
    sta OBJ_FRAME,x
    CALL MariaObjectMarkOn
    lda #$00
    sta OBJ_SWOOP_SPEED_LO,x
    lda #$03
    sta OBJ_SWOOP_SPEED_HI,x
    lda #$24
    sta OBJ_FLY_ANGLE,x
    lda #$44
    sta OBJ_HURT_TIMER,x
    JUMP MariaObjectNextState
MariaKind16Start_at0:
    rts

; @original MariaKind16Fly 6E:D666
; WHAT IT DOES: Kind 16's state 1: flies along its angle, turning by two a frame; when its timer runs out it stops,
; the timer $10, and its next state.
; HOW: MariaObjectFlyAlong, two DECs of OBJ_FLY_ANGLE, DEC of the timer; MariaObjectStop, MariaObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind16Fly:
.a8
.i8
    ldx <zRichterObject
    jsr MariaObjectFlyAlong
    dec OBJ_FLY_ANGLE,x
    dec OBJ_FLY_ANGLE,x
    dec OBJ_HURT_TIMER,x
    bne MariaKind16Fly_at0
    lda #$10
    sta OBJ_HURT_TIMER,x
    CALL MariaObjectStop
    CALL MariaObjectNextState
MariaKind16Fly_at0:
MariaKind16Fly_done:
    rts

; @original MariaKind16Wait 6E:D682
; WHAT IT DOES: Kind 16's state 2: waits out its timer; then the Y and X speeds of entries $0D and $0E, turned the
; way it faces, the timer 8, and its next state.
; HOW: DEC of the timer; MariaSetVelocityYFromTable, MariaSetVelocityXFromTable, MariaObjectFacingVelocity; the tail
; JMP to MariaObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind16Wait:
.a8
.i8
    ldx <zRichterObject
    dec OBJ_HURT_TIMER,x
    bne MariaKind16Fly_done
    lda #$0D
    CALL MariaSetVelocityYFromTable
    lda #$0E
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$08
    sta OBJ_HURT_TIMER,x
    JUMP MariaObjectNextState

; @original MariaKind16Drift 6E:D69E
; WHAT IT DOES: Kind 16's state 3: moves by its velocity; when its timer runs out, slot 6's kind becomes $16, its
; timer $D0, and it flies again slowly (MariaObjectFlyReset).
; HOW: MariaObjectApplyVelocity, DEC of the timer, the stores; on into MariaObjectFlyReset.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind16Drift:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectApplyVelocity
    dec OBJ_HURT_TIMER,x
    beq MariaKind16Drift_at0
    rts
MariaKind16Drift_at0:
    lda #$16
    sta OBJ_KIND+6
    lda #$D0
    sta OBJ_HURT_TIMER,x

; @original MariaObjectFlyReset 6E:D6B3
; WHAT IT DOES: Stops an object and sets it flying slowly at angle 0 (speed $0040), then its next state.
; HOW: MariaObjectStop, the stores, the tail JMP to MariaObjectNextState.
; Entry: X the object. Exit: X kept; its callers read only X after it.
MariaObjectFlyReset:
.a8
.i8
    CALL MariaObjectStop
    lda #$40
    sta OBJ_SWOOP_SPEED_LO,x
    lda #$00
    sta OBJ_SWOOP_SPEED_HI,x
    stz OBJ_FLY_ANGLE,x
    JUMP MariaObjectNextState

; @original MariaObjectFlyAlong 6E:D6C6
; WHAT IT DOES: Moves an object along its angle at its speed: OBJ_SWOOP_SPEED_LO and _HI to zTemp00-01, OBJ_FLY_ANGLE
; to SetVelocityFromAngle, then its velocity applied.
; HOW: The loads and stores; SetVelocityFromAngle through the kernel's vector at $4048; the tail JMP to
; MariaObjectApplyVelocity.
; Entry: X the object. Exit: X kept; its callers read only X after it.
MariaObjectFlyAlong:
.a8
.i8
    lda OBJ_SWOOP_SPEED_LO,x
    sta <zTemp00
    lda OBJ_SWOOP_SPEED_HI,x
    sta <zTemp01
    lda OBJ_FLY_ANGLE,x
    CALL VecSetVelocityFromAngle
    JUMP MariaObjectApplyVelocity

; @original MariaKind16Circle 6E:D6D9
; WHAT IT DOES: Kind 16's state 4: flies along its angle, turning the other way by two a frame; at timer $30 its speed
; becomes $0340 at angle $38; every $20 frames script 2; when the timer runs out the object and the next slot are
; cleared.
; HOW: MariaObjectFlyAlong, INCs of OBJ_FLY_ANGLE, DEC of the timer, MariaStartScriptSlot3; ClearObject (the second by
; the tail JMP) through the kernel's vector.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind16Circle:
.a8
.i8
    ldx <zRichterObject
    jsr MariaObjectFlyAlong
    lda OBJ_HURT_TIMER,x
    cmp #$30
    bne MariaKind16Circle_at0
    lda #$40
    sta OBJ_SWOOP_SPEED_LO,x
    lda #$03
    sta OBJ_SWOOP_SPEED_HI,x
    lda #$38
    sta OBJ_FLY_ANGLE,x
MariaKind16Circle_at0:
    inc OBJ_FLY_ANGLE,x
    inc OBJ_FLY_ANGLE,x
    dec OBJ_HURT_TIMER,x
    lda OBJ_HURT_TIMER,x
    and #$1F
    cmp #$01
    bne MariaKind16Circle_at1
    lda #$02
    CALL MariaStartScriptSlot3
MariaKind16Circle_at1:
    lda OBJ_HURT_TIMER,x
    beq MariaKind16Circle_at2
    jmp MariaKind16Fly_done
MariaKind16Circle_at2:
    inx
    CALL VecClearObject
    dex
    JUMP VecClearObject

; @original MariaKind22 6E:D71B
; WHAT IT DOES: The handler of kind 22. State 0: a hitbox $C0 square, live, OBJ_WORK_N $0D, sprite set 1, frame $29,
; its mark, the Y and X speeds of entries $0D and $0E turned the way it faces, and its next state. After: it moves,
; and its Y speed grows by $0018 a frame and is its X speed too; once off the screen sideways (X high not zero) sound
; $37 and its X and Y high bytes cleared.
; HOW: OBJ_STATE; the stores, MariaObjectMarkOn, the velocity tables, MariaObjectFacingVelocity, MariaObjectNextState;
; MariaObjectApplyVelocity, the 16-bit add (CLA and ADC for the high byte), SoundCommand. OBJ_VY gets $0018 added as one 16-bit add and is copied to OBJ_VX as one word; the high bytes of OBJ_X and OBJ_Y are cleared alone (byte data).
; Entry: zRichterObject the slot (the Y its sound pushes is not game state). Exit: X the slot (the result);
; MariaRunObjects reads nothing else.
MariaKind22:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    bne MariaKind22_at0
    ldx <zRichterObject
    lda #$60
    sta OBJ_HITBOX_HALF_H,x
    sta OBJ_HITBOX_HALF_W,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$0D
    sta OBJ_WORK_N,x
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$29
    sta OBJ_FRAME,x
    CALL MariaObjectMarkOn
    lda #$0D
    CALL MariaSetVelocityYFromTable
    lda #$0E
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    JUMP MariaObjectNextState
MariaKind22_at0:
    CALL MariaObjectApplyVelocity
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0018
    sta OBJ_VY,y
    sta OBJ_VX,y
    sep #$20
    .a8
    lda OBJ_X+1,y
    beq MariaKind22_at1
    lda #$37
    CALL VecSoundCommand
    txa
    asl a
    tay
    lda #$00
    sta OBJ_X+1,y
    sta OBJ_Y+1,y
MariaKind22_at1:
    rts

; @original MariaKind15 6E:D77D
; WHAT IT DOES: The handler of kind 15: its state's routine from MariaKind15States (start, fly, swoop, ride, spawn,
; rain).
; HOW: MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaKind15:
.a8
.i8
    CALL MariaStateDoubled
    jmp (MariaKind15States,x)

; @original MariaKind15Clear 6E:D78F
; WHAT IT DOES: Clears kind 15's object when she is hit before it starts.
; HOW: The tail JMP to ClearObject through the kernel's vector.
; Entry: X the object. Exit: X kept.
MariaKind15Clear:
.a8
.i8
    JUMP VecClearObject

; @original MariaKind15Start 6E:D792
; WHAT IT DOES: Kind 15's state 0: cleared when she is hit; at her frame $51, from slot 5 slots 6 to 8 become kind 15
; too; each takes her facing, a hitbox $40 square, live, OBJ_WORK_N $0E, its place by slot (MariaKind15StartPlaces,
; or ...Left when it faces left) and speeds (MariaKind15StartSpeedsX and Y) turned the way it faces, sprite set 1,
; frame $26, timer $7F, and its next state.
; HOW: Her OBJ_STATE and OBJ_FRAME; the stores; the tables by slot less 5 doubled; MariaObjectFacingVelocity; the
; tail JMP to MariaObjectNextState. OBJ_X, OBJ_Y low bytes alone are stored (byte data); the speeds are 16-bit copies from the tables (X holds the doubled slot, restored).
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind15Start:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    beq MariaKind15Clear
    lda OBJ_FRAME
    cmp #$51
    beq MariaKind15Start_at0
    rts
MariaKind15Start_at0:
    cpx #$05
    bne MariaKind15Start_at1
    lda #$0F
    sta OBJ_KIND+6
    sta OBJ_KIND+7
    sta OBJ_KIND+8
MariaKind15Start_at1:
    lda OBJ_FACING_LEFT  ; the tail of MariaObjectFromPlayer the original calls into
    sta OBJ_FACING_LEFT,x
    lda #$20
    sta OBJ_HITBOX_HALF_H,x
    sta OBJ_HITBOX_HALF_W,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$0E
    sta OBJ_WORK_N,x
    txa
    sec
    sbc #$05
    asl a
    tay
    lda OBJ_FACING_LEFT,x
    beq MariaKind15Start_at3
    phx
    txa
    asl a
    tax
    lda MariaKind15StartPlacesLeft,y
    sta OBJ_X,x
    lda MariaKind15StartPlacesLeft+1,y
    sta OBJ_Y,x
    bra MariaKind15Start_at2
MariaKind15Start_at3:
    phx
    txa
    asl a
    tax
    lda MariaKind15StartPlaces,y
    sta OBJ_X,x
    lda MariaKind15StartPlaces+1,y
    sta OBJ_Y,x
MariaKind15Start_at2:
    rep #$20
    .a16
    lda MariaKind15StartSpeedsX,y
    sta OBJ_VX,x
    lda MariaKind15StartSpeedsY,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL MariaObjectFacingVelocity
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$26
    sta OBJ_FRAME,x
    lda #$7F
    sta OBJ_HURT_TIMER,x
    JUMP MariaObjectNextState

; @original MariaKind15Fly 6E:D817
; WHAT IT DOES: Kind 15's state 1: moves and keeps its mark; every $20 frames script 1 and sound $46; when its timer
; runs out, its animation timer $40, animation $12, and it flies again slowly; outside slot 5 it then shows nothing and
; its hitbox is off. Its hitbox is $20 high, $30 wide.
; HOW: MariaObjectApplyVelocity, MariaObjectMarkOn, MariaStartScriptSlot3, SoundCommand; DEC of the timer;
; MariaObjectSetAnimation, MariaObjectFlyReset.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind15Fly:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectApplyVelocity
    CALL MariaObjectMarkOn
    lda OBJ_HURT_TIMER,x
    and #$1F
    cmp #$01
    bne MariaKind15Fly_at0
    lda #$01
    CALL MariaStartScriptSlot3
    lda #$46
    CALL VecSoundCommand
MariaKind15Fly_at0:
    dec OBJ_HURT_TIMER,x
    bne MariaKind15Fly_at1
    lda #$40
    sta OBJ_ANIM_TIMER,x
    lda #$12
    CALL MariaObjectSetAnimation
    jsr MariaObjectFlyReset
    cpx #$05
    beq MariaKind15Fly_at1
    stz OBJ_FRAME,x
    stz OBJ_HITBOX_ON,x
MariaKind15Fly_at1:
    lda #$10
    sta OBJ_HITBOX_HALF_H,x
    lda #$18
    sta OBJ_HITBOX_HALF_W,x
    rts

; @original MariaKind15Swoop 6E:D859
; WHAT IT DOES: Kind 15's state 2: slot 5 drops its mark and runs its animation; it flies along its angle, turning by
; two a frame; when its animation timer runs out, that timer is set by slot (slot less 5), it stops, X speed $08xx the
; way it faces, script 1, frame $27, no hitter, sound $1E, and its next state.
; HOW: MariaObjectMarkOff, MariaObjectAnimationTick, MariaObjectFlyAlong, DECs; MariaObjectStop,
; MariaObjectFacingVelocity, MariaStartScriptSlot3, SoundCommand, the tail JMP to MariaObjectNextState. OBJ_VX's high byte alone is stored (byte data).
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind15Swoop:
.a8
.i8
    ldx <zRichterObject
    cpx #$05
    bne MariaKind15Swoop_at0
    CALL MariaObjectMarkOff
    CALL MariaObjectAnimationTick
MariaKind15Swoop_at0:
    jsr MariaObjectFlyAlong
    dec OBJ_FLY_ANGLE,x
    dec OBJ_FLY_ANGLE,x
    dec OBJ_ANIM_TIMER,x
    beq MariaKind15Swoop_at1
    rts
MariaKind15Swoop_at1:
    txa
    sec
    sbc #$05
    sta OBJ_ANIM_TIMER,x
    CALL MariaObjectStop
    txa
    asl a
    tay
    lda #$08
    sta OBJ_VX+1,y
    CALL MariaObjectFacingVelocity
    lda #$01
    CALL MariaStartScriptSlot3
    lda #$27
    sta OBJ_FRAME,x
    stz OBJ_HIT_BY_SLOT,x
    lda #$1E
    CALL VecSoundCommand
    JUMP MariaObjectNextState

; @original MariaKind15Ride 6E:D89B
; WHAT IT DOES: Kind 15's state 3: slot 5, once the object its hit found has a live hitbox (2 or more) and health not
; negative, waits 4 frames, stops, and goes to its next state. Else while its animation timer runs nothing; then it
; rides: moves, X speed up by $80 and the way it faces (MariaKind15RideSpeedsHi), steered by the pad, and cleared once
; past $40 on the right or under $C0 on the left of the next screen.
; HOW: OBJ_HIT_BY_SLOT, that object's OBJ_HITBOX_ON and OBJ_HEALTH; MariaObjectStop, MariaObjectNextState; DEC of the
; timer; MariaObjectMove, the 16-bit add, MariaObjectSteerByPad, ClearObject by the tail JMP. OBJ_VX gets the word (ride speed high byte in the high half, $80 low) added as one 16-bit add; the halves of OBJ_X are tested one at a time (byte data).
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind15Ride:
.a8
.i8
    ldx <zRichterObject
    cpx #$05
    bne MariaKind15Ride_at0
    ldy OBJ_HIT_BY_SLOT,x
    lda OBJ_HITBOX_ON,y
    cmp #$02
    bcc MariaKind15Ride_at0
    lda OBJ_HEALTH,y
    bmi MariaKind15Ride_at0
    lda #$04
    sta OBJ_ANIM_TIMER,x
    CALL MariaObjectStop
    JUMP MariaObjectNextState
MariaKind15Ride_at0:
    lda OBJ_ANIM_TIMER,x
    beq MariaKind15Ride_at1
    dec OBJ_ANIM_TIMER,x
    rts
MariaKind15Ride_at1:
    CALL MariaObjectMove
    ldy OBJ_FACING_LEFT,x
    phx
    txa
    asl a
    tax
    lda MariaKind15RideSpeedsHi,y
    xba
    lda #$80
    rep #$20
    .a16
    clc
    adc OBJ_VX,x
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    jsr MariaObjectSteerByPad
    txa
    asl a
    tay
    lda OBJ_X+1,y
    beq MariaKind15Ride_at2
    lda OBJ_VX+1,y
    bmi MariaKind15Ride_at3
    lda OBJ_X,y
    cmp #$40
    bcc MariaKind15Ride_at2
MariaKind15Ride_at4:
    JUMP VecClearObject
MariaKind15Ride_at3:
    lda OBJ_X,y
    cmp #$C0
    bcc MariaKind15Ride_at4
MariaKind15Ride_at2:
    rts

; @original MariaObjectSteerByPad 6E:D8FB
; WHAT IT DOES: With up or down held, the object's Y speed's high byte goes one less (up) or one more (down).
; HOW: zPadHeld's bits 4 and 6; the ADC. OBJ_VY's high byte alone gets the step (byte data).
; Entry: X the object. Exit: X kept; its one caller reads nothing else.
MariaObjectSteerByPad:
.a8
.i8
    lda <zPadHeld
    and #$50
    beq MariaObjectSteerByPad_at0
    and #$10
    bne MariaObjectSteerByPad_at1
    lda #$01
    bra MariaObjectSteerByPad_at2
MariaObjectSteerByPad_at1:
    lda #$FF
MariaObjectSteerByPad_at2:
    pha
    txa
    asl a
    tay
    pla
    clc
    adc OBJ_VY+1,y
    sta OBJ_VY+1,y
MariaObjectSteerByPad_at0:
    rts

; @original MariaKind15Spawn 6E:D913
; WHAT IT DOES: Kind 15's state 4: rides until its animation timer runs out; then slots 6 to 8 are emptied, the timer
; $80, its mark, it stops, and its next state.
; HOW: DEC of the timer, the JMP into MariaKind15Ride's ride; ClearObjectInY three times through the kernel's vector;
; MariaObjectMarkOn, MariaObjectStop, the tail JMP to MariaObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind15Spawn:
.a8
.i8
    ldx <zRichterObject
    dec OBJ_ANIM_TIMER,x
    beq MariaKind15Spawn_at0
    jmp MariaKind15Ride_at1
MariaKind15Spawn_at0:
    ldy #$06
    CALL VecClearObjectInY
    iny
    CALL VecClearObjectInY
    iny
    CALL VecClearObjectInY
    lda #$80
    sta OBJ_ANIM_TIMER,x
    CALL MariaObjectMarkOn
    CALL MariaObjectStop
    JUMP MariaObjectNextState

; @original MariaKind15Rain 6E:D938
; WHAT IT DOES: Kind 15's state 5: moves; every eighth frame, in the first empty slot of 6 to 15, a piece of kind 11 at
; its place plus MariaKind15RainPlaces by OBJ_RAIN_COUNT, with sound $15, and the count on; when its timer runs out it
; is cleared.
; HOW: MariaObjectMove; OBJ_KIND by Y; ClearObjectInY through the kernel's vector; the 16-bit adds of the place with X
; on the stack; SoundCommand; DEC of the timer, ClearObject by the tail JMP. The new rain object's place is the table's two words (16-bit copies) plus this object's place as two 16-bit adds.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaKind15Rain:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectMove
    lda OBJ_ANIM_TIMER,x
    and #$07
    bne MariaKind15Rain_at0
    ldy #$06
MariaKind15Rain_at2:
    lda OBJ_KIND,y
    beq MariaKind15Rain_at1
    iny
    cpy #$10
    bne MariaKind15Rain_at2
MariaKind15Rain_at0:
    dec OBJ_ANIM_TIMER,x
    bne MariaKind15Rain_at3
    JUMP VecClearObject
MariaKind15Rain_at3:
    rts
MariaKind15Rain_at1:
    CALL VecClearObjectInY
    lda #$0B
    sta OBJ_KIND,y
    phx
    lda OBJ_RAIN_COUNT,x
    and #$07
    asl a
    asl a
    tax
    tya
    asl a
    tay
    rep #$20
    .a16
    lda MariaKind15RainPlaces,x
    sta OBJ_X,y
    lda MariaKind15RainPlaces+2,x
    sta OBJ_Y,y
    sep #$20
    .a8
    plx
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    clc
    lda OBJ_X,x
    adc OBJ_X,y
    sta OBJ_X,y
    clc
    lda OBJ_Y,x
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
    .a8
    plx
    lda #$15
    CALL VecSoundCommand
    inc OBJ_RAIN_COUNT,x
    jmp MariaKind15Rain_at0
