; Object calls, calls_b34: asm/rondo/object/calls_b34.s converted for the SA-1 (26 routines).
.p816
.include "state.inc"
.export CircleOnWater09EB, FlyThenDive0EBD, HopFall0EC0, PlatformUnlessCaught0EC0, StalkNear101E, StalkNearOrbit101E
.export RetreatFar101E, SwoopOrbWhenWounded10CB, ArmOfSlot10_10CC, WeaveThenDive117C, ListSpitState4_117C, GuardThenRush117E
.export OrbitingSkull117F, HomingBit12DC, StalkNear12DC, RetreatFar12DC, OrbitTurn12DD, LaunchAtListEnd12DD
.export ChaseTillNear12DE, ChannelByFrameBoss13FB, DropMarkerAtPlayer13FC, HomingHead161B, HitCheckByState161C, CountDownThenSpreadStates161E
.export ConveyorLift161F, ListSpitThenStart18DB, GuardThenRush117E_01A

.segment "CODE"
.a8
.i8


; @original CircleOnWater09EB 70:B32B
; WHAT IT DOES: Sweeps across the water by one of four swings, splashing; at each swing's end sound $A3 and the next from the right.
; HOW: The calls in turn. 16-bit: the list pointer, the swing size (zTemp00-01), OBJ_VX from the product (zProduct1-2) and OBJ_X (high byte 0, low byte $C0 less the scroll's low byte) are word stores (the slot doubled in X or Y). OBJ_Y's low byte alone and the OBJ_WORK pairs (separate byte arrays) stay byte accesses. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 37 39
; @disc bytes CircleOnWater09EBSwings 70:B3B4 16
; @disc bytes Frames09EB_31C 70:B31C 16
CircleOnWater09EB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames09EB_31C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    lda #$A4
    sta OBJ_Y,y                 ; the low byte alone (byte data)
    lda #$20
    sta <zTemp08
    lda #$2C
    sta <zTemp09
    CALL ContactWithPlayer
    lda <zPlayerPush
    and #$F9
    sta <zPlayerPush
    CALL SpawnEveryFew09EB_3C4
    lda OBJ_WORK_K,x
    asl a
    asl a
    tay
    phy
    rep #$20
    .a16
    lda CircleOnWater09EBSwings,y
    sta <zTemp00                ; the swing's size, one word
    sep #$20
    .a8
    lda OBJ_WORK_I,x
    CALL VecScaleByCosine
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VX,x                ; the product's two bytes, one word
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityX
    ply
    lda OBJ_WORK_J,x
    clc
    adc CircleOnWater09EBSwings+2,y
    sta OBJ_WORK_J,x
    lda OBJ_WORK_I,x
    adc CircleOnWater09EBSwings+3,y
    sta OBJ_WORK_I,x
    php
    CALL SoundAtCount09EB
    plp
    bcc @at0
    lda #$40
    sta OBJ_WORK_L,x
    lda #$A3
    CALL VecSoundCommand
    stz OBJ_WORK_I,x
    stz OBJ_WORK_J,x
    txa
    asl a
    tay
    lda #$C0
    sec
    sbc ScrollX+0
    rep #$20
    .a16
    and #$00FF
    sta OBJ_X,y                 ; the position word: high byte 0, low byte $C0 less the scroll's low byte
    sep #$20
    .a8
    lda OBJ_WORK_K,x
    inc a
    and #$03
    sta OBJ_WORK_K,x
@at0:
    rts

; @original FlyThenDive0EBD 71:C5E9
; WHAT IT DOES: Flies until near (or, with a start argument, inside the right edge), then goes on with a timer.
; HOW: The calls in turn. 16-bit: the position's high byte nonzero or low byte $C8 and over is one word compare against $00C8 (C identical; the other flags dead). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
FlyThenDive0EBD:
    .a8
    .i8
    CALL ArcAndSpin0EBD
    lda OBJ_START_ARG,x
    beq @at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    cmp #$00C8                  ; the original: high byte not 0, or low byte $C8 or more
    sep #$20
    .a8
    bcs @at1
    bra @at2
@at0:
    CALL VecDistanceXToPlayer
    cmp #$30
    bcs @at1
@at2:
    inc OBJ_STATE,x
    lda #$E0
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    beq @at1
    lda #$80
    sta OBJ_WORK_D,x
@at1:
    rts

; @original HopFall0EC0 71:D9B4
; WHAT IT DOES: Hops, with debris on the row at Y $D0, and goes on to $D78E.
; HOW: The calls in turn. 16-bit: OBJ_VY set to $FC00 by one word store (the slot doubled in Y). The position's low byte alone is tested as a byte. Flags at exit: dead (the object loop ignores them).
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
HopFall0EC0:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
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
@at0:
    txa
    asl a
    tay
    lda OBJ_Y,y                 ; the position's low byte alone (byte data)
    and #$F0
    cmp #$D0
    bne @at1
    CALL Sound23ThenDebris0EBF
@at1:
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocity
    JUMP LandAnimateByRise0EBF_02E

; @original PlatformUnlessCaught0EC0 71:DDF6
; WHAT IT DOES: A platform (carrying unless OBJ_WORK_E counts); any column hit by Richter sends it to state 4.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
PlatformUnlessCaught0EC0:
    .a8
    .i8
    lda #$BC
    CALL FloatToLine0EC0
    lda OBJ_WORK_E,x
    beq @at0
    dec OBJ_WORK_E,x
    bra @at1
@at0:
    CALL PlatformCarry0EC0
@at1:
    lda OBJ_LOOP_FLAGS,x
    and #$FE
    sta OBJ_LOOP_FLAGS,x
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    and #$01
    beq @at2
    lda #$04
    sta OBJ_STATE,x
@at2:
    rts

; @original StalkNear101E 71:C924
; WHAT IT DOES: Walks (WalkByTable101E), then goes on as StalkNearOrbit101E.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
StalkNear101E:
    .a8
    .i8
    CALL WalkByTable101E

; @original StalkNearOrbit101E 71:C927
; WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player nearer than $50 across: state 3.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
StalkNearOrbit101E:
    .a8
    .i8
    CALL SteerAndBob101E
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_I,x
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    CALL CountToState4_101E
    bcs @at1
    CALL VecDistanceXToPlayer
    cmp #$50
    bcs @at1
    lda #$03
    sta OBJ_STATE,x
@at1:
    rts

; @original RetreatFar101E 71:CA07
; WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player at least $60 across: state 2.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RetreatFar101E:
    .a8
    .i8
    CALL WalkByTable101E
    CALL SteerAndBob101E
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_I,x
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    CALL CountToState4_101E
    bcs @at1
    CALL VecDistanceXToPlayer
    cmp #$60
    bcc @at1
    lda #$02
    sta OBJ_STATE,x
@at1:
    rts

; @original SwoopOrbWhenWounded10CB 70:B5CF
; WHAT IT DOES: Swoops away from the player at a slowing speed, shedding kind $28; too wounded it stops hitting and the state goes on.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes Frames10CB_64F 70:B64F 16
SwoopOrbWhenWounded10CB:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda OBJ_HEALTH,x
    cmp #$28
    bcc @at1
    lda #$E9
    CALL VecSoundCommand
    CALL VecAngleToPlayer
    clc
    adc #$80
    sta OBJ_WORK_G,x
    lda #$04
    sta OBJ_WORK_H,x
    stz OBJ_WORK_I,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(Frames10CB_64F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at2
    lda OBJ_WORK_D,x
    and #$03
    bne @at3
    CALL VecFindFreeSlotFrom30
    bcc @at3
    lda #$28
    CALL VecStartObjectAtPlace
@at3:
    lda OBJ_WORK_I,x
    sta <zTemp00
    lda OBJ_WORK_H,x
    sta <zTemp01
    lda OBJ_WORK_G,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_I,x
    sec
    sbc #$10
    sta OBJ_WORK_I,x
    lda OBJ_WORK_H,x
    sbc #$00
    sta OBJ_WORK_H,x
    rts
@at2:
    dec OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at1:
    stz OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original ArmOfSlot10_10CC 70:BEAD
; WHAT IT DOES: An arm of slot $10: its place and facing, and the box and damage for its frame.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes ArmOfSlot10_10CCBoxes 70:BF2F 32
ArmOfSlot10_10CC:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$82
    sta OBJ_HITBOX_ON,x
    lda OBJ_START_ARG,x
    beq @at1
    lda #$01
    sta OBJ_HITBOX_ON,x
    stz OBJ_WORK_C,x
    stz OBJ_WORK_B,x
    lda #$30
    sta OBJ_HITBOX_HALF_W,x
    lda #$18
    sta OBJ_HITBOX_HALF_H,x
    rts
@at0:
    ldy #$10
    CALL VecCopyObjectPlaceBack
    lda OBJ_FACING_LEFT+$10
    sta OBJ_FACING_LEFT,x
    lda OBJ_START_ARG,x
    bne @at1
    lda OBJ_FRAME+$10
    sec
    sbc #$A6
    cmp #$08
    bcs @at2
    asl a
    asl a
    tay
    lda ArmOfSlot10_10CCBoxes,y
    sta OBJ_HITBOX_DX,x
    lda ArmOfSlot10_10CCBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda ArmOfSlot10_10CCBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda ArmOfSlot10_10CCBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    lda #$02
    sta OBJ_WORK_C,x
    lda OBJ_FRAME+$10
    cmp #$A7
    bne @at1
    lda #$03
    sta OBJ_WORK_C,x
    rts
@at2:
    stz OBJ_HITBOX_DX,x
    lda #$CC
    sta OBJ_HITBOX_DY,x
    lda #$10
    sta OBJ_HITBOX_HALF_W,x
    lda #$0A
    sta OBJ_HITBOX_HALF_H,x
@at1:
    rts

; @original WeaveThenDive117C 70:BAF6
; WHAT IT DOES: Weaves for OBJ_WORK_G counts; unless the player is near then, leaps (sound $E3) and goes on.
; HOW: The calls in turn. 16-bit: the list pointer, the sway sizes (zTemp00-01), OBJ_VY and OBJ_VX from the products (zProduct1-2) and OBJ_VY set to $F680 are word stores (the slot doubled in Y). OBJ_WORK pairs are separate byte arrays: byte accesses. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 11
; @disc bytes WeaveThenDive117CWaits 70:BB73 25
; @disc bytes Frames117C_383 70:BB83 10
WeaveThenDive117C:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames117C_383)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    rep #$20
    .a16
    lda #$0080
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_I,x
    CALL VecScaleBySine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #$00A0
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_J,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecApplyVelocityX
    inc OBJ_WORK_I,x
    inc OBJ_WORK_J,x
    dec OBJ_WORK_G,x
    beq @at0
    CALL VecDistanceXToPlayer
    cmp #$38
    bcc @at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$F680
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$40
    sta OBJ_WORK_H,x
    CALL VecNextRandom
    and #$0E
    tay
    lda WeaveThenDive117CWaits+1,y
    sta OBJ_WORK_F,x
    lda WeaveThenDive117CWaits,y
    sta OBJ_WORK_G,x
    lda #$E3
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original ListSpitState4_117C 70:BD13
; WHAT IT DOES: At the list's end spits kind $27 and goes to state 4; then $BC50.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc bytes Frames117C_53B 70:BD3B 14
ListSpitState4_117C:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames117C_53B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$27
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at1:
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    JUMP ToState3WhenOffFloor117C

; @original GuardThenRush117E 71:CB40
; WHAT IT DOES: Nearer than $64 state 5; walks; at a height difference of $40 state 3.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
GuardThenRush117E:
    .a8
    .i8
    CALL VecDistanceXToPlayer
    cmp #$64
    bcs GuardThenRush117E_at0
    lda #$05
    sta OBJ_STATE,x
GuardThenRush117E_at0:
    lda #$01
    CALL ListByAThenCheck117E
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_H,x
    CALL ChooseState117E
GuardThenRush117E_01A:
    CALL VecDistanceYToPlayer
    cmp #$40
    bcc GuardThenRush117E_at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
GuardThenRush117E_at1:
    rts

; @original OrbitingSkull117F 71:D180
; WHAT IT DOES: An orbiting piece at its leader's attribute, speeding up and weaving; goes (sound $10) after OBJ_WORK_N.
; HOW: The calls in turn. 16-bit: the sway size (zTemp00-01) is one word store. The OBJ_WORK pairs are separate byte arrays: byte arithmetic. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes OrbitingSkull117FRates 71:D203 8
OrbitingSkull117F:
    .a8
    .i8
    ldy OBJ_WORK_L,x
    lda OBJ_SPRITE_ATTR,y
    sta OBJ_SPRITE_ATTR,x
    CALL OrbitPrevious117F
    lda OBJ_WORK_N,x
    beq @at0
    dec OBJ_WORK_N,x
    bne @at0
    lda #$10
    CALL VecSoundCommand
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at0:
    lda OBJ_WORK_J,x
    cmp #$06
    bcs @at1
    lda OBJ_WORK_K,x
    clc
    adc #$08
    sta OBJ_WORK_K,x
    lda OBJ_WORK_J,x
    adc #$00
    sta OBJ_WORK_J,x
@at1:
    rep #$20
    .a16
    lda #$0400
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_G,x
    CALL VecScaleByCosine
    lda OBJ_WORK_F,x
    clc
    adc <zProduct1
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc <zProduct2
    sta OBJ_WORK_E,x
    lda OBJ_WORK_I,x
    and #$03
    asl a
    tay
    lda OBJ_WORK_H,x
    clc
    adc OrbitingSkull117FRates,y
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    adc OrbitingSkull117FRates+1,y
    sta OBJ_WORK_G,x
    bcc @at2
    lda #$40
    sta OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    inc OBJ_WORK_I,x
@at2:
    rts

; @original HomingBit12DC 70:B83E
; WHAT IT DOES: A homing bit of slot $10's, turning while slow; becomes kind $9C when its owner is gone or in state 4.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 12
; @disc bytes Frames12DC_0BF 70:B8BF 10
HomingBit12DC:
    .a8
    .i8
    inc OBJ_WORK_E,x
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecAngleToPlayer
    sta OBJ_WORK_D,x
    lda #$04
    sta OBJ_WORK_F,x
    rts
@at0:
    lda OBJ_KIND+$10
    cmp #$28
    bne @at1
    lda OBJ_STATE+$10
    cmp #$04
    bne @at2
@at1:
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at2:
    rep #$20
    .a16
    lda #.loword(Frames12DC_0BF)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    cmp #$02
    bcs @at3
    lda OBJ_WORK_G,x
    cmp #$80
    bcs @at3
    CALL VecAngleToPlayer
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    rts
@at3:
    lda OBJ_WORK_G,x
    sec
    sbc #$20
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc #$00
    sta OBJ_WORK_F,x
    rts

; @original StalkNear12DC 70:BC13
; WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player nearer than $50 across: state 3.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
StalkNear12DC:
    .a8
    .i8
    CALL WalkByTable12DC
    CALL SteerAndBob12DC
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_I,x
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    CALL CountToState4_12DC
    bcs @at1
    CALL VecDistanceXToPlayer
    cmp #$50
    bcs @at1
    lda #$03
    sta OBJ_STATE,x
@at1:
    rts

; @original RetreatFar12DC 70:BCF7
; WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player at least $70 across: state 2; from its facing test on it is FaceIfThenAttack12DC's code.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RetreatFar12DC:
    .a8
    .i8
    CALL WalkByTable12DC
    CALL SteerAndBob12DC
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_I,x
    lda OBJ_WORK_H,x
    and #$03

; @original OrbitTurn12DD 71:C110
; WHAT IT DOES: Turns toward slot $10's angle and flies round; after OBJ_WORK_H counts the state goes back.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
OrbitTurn12DD:
    .a8
    .i8
    CALL FollowSlot16Piece12DD_14D
    lda OBJ_WORK_D+$10
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$F8
    sta OBJ_WORK_E,x
    stz <zTemp00
    lda OBJ_WORK_I,x
    sta <zTemp01
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda #$0E
    sta <zTemp00
    lda #$02
    sta <zTemp01
    CALL AddWhileNotAt12DD
    dec OBJ_WORK_H,x
    bne @at0
    dec OBJ_STATE,x
@at0:
    rts

; @original LaunchAtListEnd12DD 71:C1B1
; WHAT IT DOES: At the list's end steps out by the facing and flies, hit-tested.
; HOW: The calls in turn. 16-bit: the list pointer and OBJ_VX from the speed table (one word copy, the slot doubled in X, X pushed and pulled). The first speed bytes set alone are byte stores. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes LaunchAtListEnd12DDSteps 71:C1F5 6
; @disc bytes LaunchAtListEnd12DDSpeeds 71:C1F7 4
; @disc bytes Frames12DD_1EE 71:C1EE 8
LaunchAtListEnd12DD:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames12DD_1EE)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    ldy OBJ_FACING_LEFT,x
    lda LaunchAtListEnd12DDSteps,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y              ; the high bytes alone (byte data)
    lda #$F0
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LaunchAtListEnd12DDSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$36
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original ChaseTillNear12DE 71:CC1A
; WHAT IT DOES: Walks toward the player until nearer than $30 or OBJ_WORK_G runs out; substate on.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames12DE_44B 71:CC4B 14
ChaseTillNear12DE:
    .a8
    .i8
    dec OBJ_WORK_G,x
    beq @at0
    rep #$20
    .a16
    lda #.loword(Frames12DE_44B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at1
    CALL MoveBounceByTable12DE
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$30
    bcs @at1
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original ChannelByFrameBoss13FB 70:B2CA
; WHAT IT DOES: Counts, runs its checks; while kind $BC and not held, starts the list channel for the frame.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
ChannelByFrameBoss13FB:
    .a8
    .i8
    inc OBJ_WORK_D,x
    CALL HitToState5_13FB
    CALL DecideWhenNearOrHit13FB
    CALL JumpByStateTable13FB366
    phx
    lda OBJ_KIND,x
    cmp #$BC
    bne @at0
    lda OBJ_WORK_M,x
    bne @at0
    lda OBJ_FRAME,x
    beq @at0
    sec
    sbc #$01
    clc
    adc #$86
    ldx #$05
    CALL VecStartListChannelKind2
@at0:
    plx
    rts

; @original DropMarkerAtPlayer13FC 70:B80E
; WHAT IT DOES: Starts a kind $42 marker above slot 0 and holds still; substate on.
; HOW: The calls in turn. 16-bit: the new marker's OBJ_X is slot 0's word and its OBJ_Y is $0030 (word stores, the slot doubled in X, X pushed and pulled); OBJ_VX and OBJ_VY cleared by word stores (the slot doubled in Y). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
DropMarkerAtPlayer13FC:
    .a8
    .i8
    ldy #$13
    CALL VecClearObjectInY
    lda #$42
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    phx
    tya
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X                   ; slot 0's position word
    sta OBJ_X,x
    lda #$0030
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    stz OBJ_HITBOX_ON,x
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
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @original HomingHead161B 70:B68D
; WHAT IT DOES: Homes on the player every other count, speeding to $A0; cleared off the top or bottom.
; HOW: The calls in turn. 16-bit: the list pointer is one word store. The position's high byte (0, or its sign) and low byte (against $E0, $20) are tested one at a time, as the original does: byte accesses (the slot doubled in Y). The OBJ_WORK pairs are separate byte arrays. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 14
; @disc bytes Frames161B_70D 70:B70D 18
HomingHead161B:
    .a8
    .i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y               ; the position's halves tested one at a time (byte data)
    beq @at0
    bpl @at1
    lda OBJ_Y,y
    cmp #$E0
    bcs @at2
    JUMP VecClearObject
@at2:
    bra @at0
@at1:
    lda OBJ_Y,y
    cmp #$20
    bcc @at0
    JUMP VecClearObject
@at0:
    rep #$20
    .a16
    lda #.loword(Frames161B_70D)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_WORK_I,x
    and #$01
    bne @at3
    CALL VecAngleToPlayer
    pha
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    pla
    sta <zTemp02
    CALL VecTurnAngleToward
    sta OBJ_WORK_E,x
@at3:
    lda OBJ_WORK_F,x
    cmp #$00
    bcc @at4
    lda OBJ_WORK_G,x
    cmp #$A0
    bcs @at5
@at4:
    lda OBJ_WORK_G,x
    clc
    adc #$02
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    adc #$00
    sta OBJ_WORK_F,x
@at5:
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original HitCheckByState161C 70:BFA7
; WHAT IT DOES: In the states a table allows, on screen: when $BFDA says so, state 4.
; HOW: The calls in turn. No 16-bit quantity: the test ORs the two position high bytes, each alone (byte accesses, the slot doubled in Y). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes HitCheckByState161CAllowed 70:BFD2 8
HitCheckByState161C:
    .a8
    .i8
    ldy OBJ_STATE,x
    lda HitCheckByState161CAllowed,y
    beq @at0
    txa
    asl a
    tay
    lda OBJ_X+1,y               ; the two high bytes alone, ORed (byte data)
    ora OBJ_Y+1,y
    bne @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcs @at1
@at1:
    CALL FindObjectNear161C
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original CountDownThenSpreadStates161E 71:CBA6
; WHAT IT DOES: Every eighth count runs $CA89; at the end sets the states of the four slots around.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
CountDownThenSpreadStates161E:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bmi @at0
    lda OBJ_WORK_E,x
    and #$07
    bne @rts1
    JUMP StartKindA2AtCountHeight161E
@at0:
    lda #$03
    sta OBJ_STATE,x
    sta OBJ_STATE-2,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_E-2,x
    inc a
    sta OBJ_STATE-1,x
    stz OBJ_WORK_E-1,x
    inc a
    sta OBJ_STATE+1,x
    lda #$40
    sta OBJ_WORK_E+1,x
    rts
@rts1:
    rts

; @original ConveyorLift161F 71:D06A
; WHAT IT DOES: A moving walkway on a slope: carries the player along and down its height table.
; HOW: The calls in turn. 16-bit: the push (zPushXLo-Hi) and the list pointer (zTemp10-11) are word copies from their tables. Flags at exit: those of the call it jumps to.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes ConveyorLift161FPushes 71:D0EF 206
; @disc bytes Frames161F_0FB 71:D0FB 66
; @disc bytes Frames161F_13C 71:D13C 66
; @disc bytes ConveyorLift161FHeights 71:D17D 64
ConveyorLift161F:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$0D
    sta OBJ_FRAME,x
    rts
@at0:
    CALL VecSideOfPlayer
    and #$02
    bne @at1
    CALL VecDistanceXToPlayer
    cmp #$3B
    bcs @at1
    sta <zBiosAl
    tay
    lda ConveyorLift161FHeights,y
    sta <zTemp09
    lda #$40
    sta <zTemp08
    CALL ContactWithPlayer
    bcc @at1
    lda OBJ_START_ARG,x
    asl a
    tay
    lda <zBiosAl
    cmp #$28
    bcc @at2
    iny
    iny
    iny
    iny
@at2:
    rep #$20
    .a16
    lda ConveyorLift161FPushes,y
    sta <zPushXLo               ; the push's two bytes, one word
    sep #$20
    .a8
    lda <zPlayerPush
    ora #$10
    sta <zPlayerPush
    lda OBJ_WORK_E,x
    beq @at3
    lda <zPlayerPush
    ora #$20
    sta <zPlayerPush
    lda OBJ_WORK_D,x
    sec
    sbc <zTemp09
    sta <zPushYHi
@at3:
    lda <zTemp09
    sta OBJ_WORK_D,x
    lda #$01
    sta OBJ_WORK_E,x
    bra @at4
@at1:
    stz OBJ_WORK_E,x
@at4:
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda ConveyorLift161FLists,y
    sta <zTemp10                ; the list pointer, one word
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original ListSpitThenStart18DB 70:B34E
; WHAT IT DOES: Runs the list and its steps; at its end starts a kind $26 object in slot $18.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes Frames18DB_377 70:B377 30
ListSpitThenStart18DB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames18DB_377)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    CALL HitBoxByAnimationStep18DB
    CALL SpitByStep18DB
    rts
@at0:
    ldy #$18
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    inc OBJ_SUBSTATE,x
@at1:
    rts

; Tables written from the disc (pointers to routines and lists of this file).
ConveyorLift161FLists:                    ; 71:D0F7, 2 pointers, written from the disc
    .addr Frames161F_0FB
    .addr Frames161F_13C
