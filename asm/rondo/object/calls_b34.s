; @routine 09EB:32B CircleOnWater09EB
; @run 70:B32B
; WHAT IT DOES: Sweeps across the water by one of four swings, splashing; at each swing's end sound $A3 and the next from the right.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CircleOnWater09EBSwings = $B3B4 ; amplitude and rate, four of four bytes
CircleOnWater09EB:
    lda #$1C
    sta z:zTemp10
    lda #$B3
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$A4
    sta a:OBJ_Y_LO,x
    lda #$20
    sta z:zTemp08
    lda #$2C
    sta z:zTemp09
    jsr ContactWithPlayer
    lda z:zPlayerPush
    and #$F9
    sta z:zPlayerPush
    jsr SpawnEveryFew09EB_3C4
    lda a:OBJ_WORK_K,x
    asl a
    asl a
    tay
    phy
    lda a:CircleOnWater09EBSwings,y
    sta z:zTemp00
    lda a:CircleOnWater09EBSwings+1,y
    sta z:zTemp01
    lda a:OBJ_WORK_I,x
    jsr VecScaleByCosine
    lda z:zProduct2
    sta a:OBJ_VX_HI,x
    lda z:zProduct1
    sta a:OBJ_VX_LO,x
    jsr VecApplyVelocityX
    ply
    lda a:OBJ_WORK_J,x
    clc
    adc a:CircleOnWater09EBSwings+2,y
    sta a:OBJ_WORK_J,x
    lda a:OBJ_WORK_I,x
    adc a:CircleOnWater09EBSwings+3,y
    sta a:OBJ_WORK_I,x
    php
    jsr SoundAtCount09EB
    plp
    bcc CircleOnWater09EB_at0
    lda #$40
    sta a:OBJ_WORK_L,x
    lda #$A3
    jsr VecSoundCommand
    stz a:OBJ_WORK_I,x
    stz a:OBJ_WORK_J,x
    stz a:OBJ_X_HI,x
    lda #$C0
    sec
    sbc a:ScrollXLo
    sta a:OBJ_X_LO,x
    lda a:OBJ_WORK_K,x
    inc a
    and #$03
    sta a:OBJ_WORK_K,x
CircleOnWater09EB_at0:
    rts

; @routine 0EBD:5E9 FlyThenDive0EBD
; @run 71:C5E9
; WHAT IT DOES: Flies until near (or, with a start argument, inside the right edge), then goes on with a timer.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyThenDive0EBD:
    jsr ArcAndSpin0EBD
    lda a:OBJ_START_ARG,x
    beq FlyThenDive0EBD_at0
    lda a:OBJ_X_HI,x
    bne FlyThenDive0EBD_at1
    lda a:OBJ_X_LO,x
    cmp #$C8
    bcs FlyThenDive0EBD_at1
    bra FlyThenDive0EBD_at2
FlyThenDive0EBD_at0:
    jsr VecDistanceXToPlayer
    cmp #$30
    bcs FlyThenDive0EBD_at1
FlyThenDive0EBD_at2:
    inc a:OBJ_STATE,x
    lda #$E0
    sta a:OBJ_WORK_D,x
    lda a:OBJ_START_ARG,x
    beq FlyThenDive0EBD_at1
    lda #$80
    sta a:OBJ_WORK_D,x
FlyThenDive0EBD_at1:
    rts

; @routine 0EC0:1B4 HopFall0EC0
; @run 71:D9B4
; WHAT IT DOES: Hops, with debris on the row at Y $D0, and goes on to $D78E.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HopFall0EC0Then = $D78E ; a routine of this overlay
HopFall0EC0:
    lda a:OBJ_SUBSTATE,x
    bne HopFall0EC0_at0
    lda #$FC
    sta a:OBJ_VY_HI,x
    lda #$00
    sta a:OBJ_VY_LO,x
    inc a:OBJ_SUBSTATE,x
    rts
HopFall0EC0_at0:
    lda a:OBJ_Y_LO,x
    and #$F0
    cmp #$D0
    bne HopFall0EC0_at1
    jsr Sound23ThenDebris0EBF
HopFall0EC0_at1:
    jsr VecApplyGravityUnlimited
    jsr VecApplyVelocity
    jmp HopFall0EC0Then

; @routine 0EC0:5F6 PlatformUnlessCaught0EC0
; @run 71:DDF6
; WHAT IT DOES: A platform (carrying unless OBJ_WORK_E counts); any column hit by Richter sends it to state 4.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PlatformUnlessCaught0EC0StepDC93 = $DC93 ; a routine of this overlay
PlatformUnlessCaught0EC0:
    lda #$BC
    jsr PlatformUnlessCaught0EC0StepDC93
    lda a:OBJ_WORK_E,x
    beq PlatformUnlessCaught0EC0_at0
    dec a:OBJ_WORK_E,x
    bra PlatformUnlessCaught0EC0_at1
PlatformUnlessCaught0EC0_at0:
    jsr PlatformCarry0EC0
PlatformUnlessCaught0EC0_at1:
    lda a:OBJ_LOOP_FLAGS,x
    and #$FE
    sta a:OBJ_LOOP_FLAGS,x
    lda a:RichterColumnHit
    ora a:RichterColumnHit+1
    ora a:RichterColumnHit+2
    and #$01
    beq PlatformUnlessCaught0EC0_at2
    lda #$04
    sta a:OBJ_STATE,x
PlatformUnlessCaught0EC0_at2:
    rts

; @routine 101E:124 StalkNear101E
; @run 71:C924
; WHAT IT DOES: Walks (WalkByTable101E), then goes on as StalkNearOrbit101E.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StalkNear101E:
    jsr WalkByTable101E

; @routine 101E:127 StalkNearOrbit101E
; @run 71:C927
; WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player nearer than $50 across: state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StalkNearOrbit101E:
    jsr SteerAndBob101E
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_I,x
    lda a:OBJ_WORK_H,x
    and #$03
    bne StalkNearOrbit101E_at0
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
StalkNearOrbit101E_at0:
    jsr CountToState4_101E
    bcs StalkNearOrbit101E_at1
    jsr VecDistanceXToPlayer
    cmp #$50
    bcs StalkNearOrbit101E_at1
    lda #$03
    sta a:OBJ_STATE,x
StalkNearOrbit101E_at1:
    rts

; @routine 101E:207 RetreatFar101E
; @run 71:CA07
; WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player at least $60 across: state 2.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RetreatFar101E:
    jsr WalkByTable101E
    jsr SteerAndBob101E
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_WORK_I,x
    lda a:OBJ_WORK_H,x
    and #$03
    bne RetreatFar101E_at0
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
RetreatFar101E_at0:
    jsr CountToState4_101E
    bcs RetreatFar101E_at1
    jsr VecDistanceXToPlayer
    cmp #$60
    bcc RetreatFar101E_at1
    lda #$02
    sta a:OBJ_STATE,x
RetreatFar101E_at1:
    rts

; @routine 10CB:5CF SwoopOrbWhenWounded10CB
; @run 70:B5CF
; WHAT IT DOES: Swoops away from the player at a slowing speed, shedding kind $28; too wounded it stops hitting and the state goes on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SwoopOrbWhenWounded10CB:
    lda a:OBJ_SUBSTATE,x
    bne SwoopOrbWhenWounded10CB_at0
    lda a:OBJ_HEALTH,x
    cmp #$28
    bcc SwoopOrbWhenWounded10CB_at1
    lda #$E9
    jsr VecSoundCommand
    jsr VecAngleToPlayer
    clc
    adc #$80
    sta a:OBJ_WORK_G,x
    lda #$04
    sta a:OBJ_WORK_H,x
    stz a:OBJ_WORK_I,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
    rts
SwoopOrbWhenWounded10CB_at0:
    lda #$4F
    sta z:zTemp10
    lda #$B6
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq SwoopOrbWhenWounded10CB_at2
    lda a:OBJ_WORK_D,x
    and #$03
    bne SwoopOrbWhenWounded10CB_at3
    jsr VecFindFreeSlotFrom30
    bcc SwoopOrbWhenWounded10CB_at3
    lda #$28
    jsr VecStartObjectAtPlace
SwoopOrbWhenWounded10CB_at3:
    lda a:OBJ_WORK_I,x
    sta z:zTemp00
    lda a:OBJ_WORK_H,x
    sta z:zTemp01
    lda a:OBJ_WORK_G,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_I,x
    sec
    sbc #$10
    sta a:OBJ_WORK_I,x
    lda a:OBJ_WORK_H,x
    sbc #$00
    sta a:OBJ_WORK_H,x
    rts
SwoopOrbWhenWounded10CB_at2:
    dec a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
SwoopOrbWhenWounded10CB_at1:
    stz a:OBJ_HITBOX_ON,x
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 10CC:6AD ArmOfSlot10_10CC
; @run 70:BEAD
; WHAT IT DOES: An arm of slot $10: its place and facing, and the box and damage for its frame.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ArmOfSlot10_10CCBoxes = $BF2F ; hit box by the leader's frame
ArmOfSlot10_10CC:
    lda a:OBJ_STATE,x
    bne ArmOfSlot10_10CC_at0
    jsr VecLoadObjectRecord
    lda #$82
    sta a:OBJ_HITBOX_ON,x
    lda a:OBJ_START_ARG,x
    beq ArmOfSlot10_10CC_at1
    lda #$01
    sta a:OBJ_HITBOX_ON,x
    stz a:OBJ_WORK_C,x
    stz a:OBJ_WORK_B,x
    lda #$30
    sta a:OBJ_HITBOX_HALF_W,x
    lda #$18
    sta a:OBJ_HITBOX_HALF_H,x
    rts
ArmOfSlot10_10CC_at0:
    ldy #$10
    jsr VecCopyObjectPlaceBack
    lda a:OBJ_FACING_LEFT+$10
    sta a:OBJ_FACING_LEFT,x
    lda a:OBJ_START_ARG,x
    bne ArmOfSlot10_10CC_at1
    lda a:OBJ_FRAME+$10
    sec
    sbc #$A6
    cmp #$08
    bcs ArmOfSlot10_10CC_at2
    asl a
    asl a
    tay
    lda a:ArmOfSlot10_10CCBoxes,y
    sta a:OBJ_HITBOX_DX,x
    lda a:ArmOfSlot10_10CCBoxes+1,y
    sta a:OBJ_HITBOX_DY,x
    lda a:ArmOfSlot10_10CCBoxes+2,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:ArmOfSlot10_10CCBoxes+3,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda #$02
    sta a:OBJ_WORK_C,x
    lda a:OBJ_FRAME+$10
    cmp #$A7
    bne ArmOfSlot10_10CC_at1
    lda #$03
    sta a:OBJ_WORK_C,x
    rts
ArmOfSlot10_10CC_at2:
    stz a:OBJ_HITBOX_DX,x
    lda #$CC
    sta a:OBJ_HITBOX_DY,x
    lda #$10
    sta a:OBJ_HITBOX_HALF_W,x
    lda #$0A
    sta a:OBJ_HITBOX_HALF_H,x
ArmOfSlot10_10CC_at1:
    rts

; @routine 117C:2F6 WeaveThenDive117C
; @run 70:BAF6
; WHAT IT DOES: Weaves for OBJ_WORK_G counts; unless the player is near then, leaps (sound $E3) and goes on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
WeaveThenDive117CWaits = $BB73 ; pairs of waits
WeaveThenDive117C:
    lda #$83
    sta z:zTemp10
    lda #$BB
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$80
    sta z:zTemp00
    lda #$00
    sta z:zTemp01
    lda a:OBJ_WORK_I,x
    jsr VecScaleBySine
    lda z:zProduct2
    sta a:OBJ_VY_HI,x
    lda z:zProduct1
    sta a:OBJ_VY_LO,x
    jsr VecApplyVelocityY
    lda #$A0
    sta z:zTemp00
    lda #$00
    sta z:zTemp01
    lda a:OBJ_WORK_J,x
    jsr VecScaleByCosine
    lda z:zProduct2
    sta a:OBJ_VX_HI,x
    lda z:zProduct1
    sta a:OBJ_VX_LO,x
    jsr VecApplyVelocityX
    inc a:OBJ_WORK_I,x
    inc a:OBJ_WORK_J,x
    dec a:OBJ_WORK_G,x
    beq WeaveThenDive117C_at0
    jsr VecDistanceXToPlayer
    cmp #$38
    bcc WeaveThenDive117C_at0
    lda #$F6
    sta a:OBJ_VY_HI,x
    lda #$80
    sta a:OBJ_VY_LO,x
    lda #$40
    sta a:OBJ_WORK_H,x
    jsr VecNextRandom
    and #$0E
    tay
    lda a:WeaveThenDive117CWaits+1,y
    sta a:OBJ_WORK_F,x
    lda a:WeaveThenDive117CWaits,y
    sta a:OBJ_WORK_G,x
    lda #$E3
    jsr VecSoundCommand
    inc a:OBJ_STATE,x
WeaveThenDive117C_at0:
    rts

; @routine 117C:513 ListSpitState4_117C
; @run 70:BD13
; WHAT IT DOES: At the list's end spits kind $27 and goes to state 4; then $BC50.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSpitState4_117CThen = $BC50 ; a routine of this overlay
ListSpitState4_117C:
    lda #$3B
    sta z:zTemp10
    lda #$BD
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne ListSpitState4_117C_at0
    jsr VecFindFreeSlotFrom30
    bcc ListSpitState4_117C_at1
    lda #$27
    jsr VecStartObjectAtPlace
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
ListSpitState4_117C_at1:
    lda #$04
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
ListSpitState4_117C_at0:
    jmp ListSpitState4_117CThen

; @routine 117E:340 GuardThenRush117E
; @run 71:CB40
; WHAT IT DOES: Nearer than $64 state 5; walks; at a height difference of $40 state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
GuardThenRush117E:
    jsr VecDistanceXToPlayer
    cmp #$64
    bcs GuardThenRush117E_at0
    lda #$05
    sta a:OBJ_STATE,x
GuardThenRush117E_at0:
    lda #$01
    jsr ListByAThenCheck117E
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_H,x
    jsr ChooseState117E
    jsr VecDistanceYToPlayer
    cmp #$40
    bcc GuardThenRush117E_at1
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$03
    sta a:OBJ_STATE,x
GuardThenRush117E_at1:
    rts

; @routine 117F:180 OrbitingSkull117F
; @run 71:D180
; WHAT IT DOES: An orbiting piece at its leader's attribute, speeding up and weaving; goes (sound $10) after OBJ_WORK_N.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
OrbitingSkull117FRates = $D203 ; phase step, four
OrbitingSkull117F:
    ldy a:OBJ_WORK_L,x
    lda a:OBJ_SPRITE_ATTR,y
    sta a:OBJ_SPRITE_ATTR,x
    jsr OrbitPrevious117F
    lda a:OBJ_WORK_N,x
    beq OrbitingSkull117F_at0
    dec a:OBJ_WORK_N,x
    bne OrbitingSkull117F_at0
    lda #$10
    jsr VecSoundCommand
    lda #$9B
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
OrbitingSkull117F_at0:
    lda a:OBJ_WORK_J,x
    cmp #$06
    bcs OrbitingSkull117F_at1
    lda a:OBJ_WORK_K,x
    clc
    adc #$08
    sta a:OBJ_WORK_K,x
    lda a:OBJ_WORK_J,x
    adc #$00
    sta a:OBJ_WORK_J,x
OrbitingSkull117F_at1:
    lda #$04
    sta z:zTemp01
    lda #$00
    sta z:zTemp00
    lda a:OBJ_WORK_G,x
    jsr VecScaleByCosine
    lda a:OBJ_WORK_F,x
    clc
    adc z:zProduct1
    sta a:OBJ_WORK_F,x
    lda a:OBJ_WORK_E,x
    adc z:zProduct2
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_I,x
    and #$03
    asl a
    tay
    lda a:OBJ_WORK_H,x
    clc
    adc a:OrbitingSkull117FRates,y
    sta a:OBJ_WORK_H,x
    lda a:OBJ_WORK_G,x
    adc a:OrbitingSkull117FRates+1,y
    sta a:OBJ_WORK_G,x
    bcc OrbitingSkull117F_at2
    lda #$40
    sta a:OBJ_WORK_E,x
    stz a:OBJ_WORK_F,x
    inc a:OBJ_WORK_I,x
OrbitingSkull117F_at2:
    rts

; @routine 12DC:03E HomingBit12DC
; @run 70:B83E
; WHAT IT DOES: A homing bit of slot $10's, turning while slow; becomes kind $9C when its owner is gone or in state 4.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HomingBit12DC:
    inc a:OBJ_WORK_E,x
    lda a:OBJ_STATE,x
    bne HomingBit12DC_at0
    jsr VecLoadObjectRecord
    jsr VecAngleToPlayer
    sta a:OBJ_WORK_D,x
    lda #$04
    sta a:OBJ_WORK_F,x
    rts
HomingBit12DC_at0:
    lda a:OBJ_KIND+$10
    cmp #$28
    bne HomingBit12DC_at1
    lda a:OBJ_STATE+$10
    cmp #$04
    bne HomingBit12DC_at2
HomingBit12DC_at1:
    lda #$9C
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
HomingBit12DC_at2:
    lda #$BF
    sta z:zTemp10
    lda #$B8
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_F,x
    sta z:zTemp01
    lda a:OBJ_WORK_G,x
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_F,x
    cmp #$02
    bcs HomingBit12DC_at3
    lda a:OBJ_WORK_G,x
    cmp #$80
    bcs HomingBit12DC_at3
    jsr VecAngleToPlayer
    sta z:zTemp02
    lda #$01
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    sta a:OBJ_WORK_D,x
    rts
HomingBit12DC_at3:
    lda a:OBJ_WORK_G,x
    sec
    sbc #$20
    sta a:OBJ_WORK_G,x
    lda a:OBJ_WORK_F,x
    sbc #$00
    sta a:OBJ_WORK_F,x
    rts

; @routine 12DC:413 StalkNear12DC
; @run 70:BC13
; WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player nearer than $50 across: state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StalkNear12DC:
    jsr WalkByTable12DC
    jsr SteerAndBob12DC
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_I,x
    lda a:OBJ_WORK_H,x
    and #$03
    bne StalkNear12DC_at0
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
StalkNear12DC_at0:
    jsr CountToState4_12DC
    bcs StalkNear12DC_at1
    jsr VecDistanceXToPlayer
    cmp #$50
    bcs StalkNear12DC_at1
    lda #$03
    sta a:OBJ_STATE,x
StalkNear12DC_at1:
    rts

; @routine 12DC:4F7 RetreatFar12DC
; @run 70:BCF7
; WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player at least $70 across: state 2; from its facing test on it is FaceIfThenAttack12DC's code.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RetreatFar12DC:
    jsr WalkByTable12DC
    jsr SteerAndBob12DC
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_WORK_I,x
    lda a:OBJ_WORK_H,x
    and #$03

; @routine 12DD:110 OrbitTurn12DD
; @run 71:C110
; WHAT IT DOES: Turns toward slot $10's angle and flies round; after OBJ_WORK_H counts the state goes back.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
OrbitTurn12DD:
    jsr FollowSlot16Piece12DD_14D
    lda a:OBJ_WORK_D+$10
    sta z:zTemp02
    lda #$08
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$F8
    sta a:OBJ_WORK_E,x
    stz z:zTemp00
    lda a:OBJ_WORK_I,x
    sta z:zTemp01
    lda a:OBJ_WORK_E,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda #$0E
    sta z:zTemp00
    lda #$02
    sta z:zTemp01
    jsr AddWhileNotAt12DD
    dec a:OBJ_WORK_H,x
    bne OrbitTurn12DD_at0
    dec a:OBJ_STATE,x
OrbitTurn12DD_at0:
    rts

; @routine 12DD:1B1 LaunchAtListEnd12DD
; @run 71:C1B1
; WHAT IT DOES: At the list's end steps out by the facing and flies, hit-tested.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LaunchAtListEnd12DDSteps = $C1F5 ; first step
LaunchAtListEnd12DDSpeeds = $C1F7 ; vx by facing
LaunchAtListEnd12DD:
    lda #$EE
    sta z:zTemp10
    lda #$C1
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne LaunchAtListEnd12DD_at0
    ldy a:OBJ_FACING_LEFT,x
    lda a:LaunchAtListEnd12DDSteps,y
    sta a:OBJ_VX_HI,x
    lda #$F0
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:LaunchAtListEnd12DDSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LaunchAtListEnd12DDSpeeds,y
    sta a:OBJ_VX_LO,x
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    lda #$36
    sta a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
LaunchAtListEnd12DD_at0:
    rts

; @routine 12DE:41A ChaseTillNear12DE
; @run 71:CC1A
; WHAT IT DOES: Walks toward the player until nearer than $30 or OBJ_WORK_G runs out; substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ChaseTillNear12DE:
    dec a:OBJ_WORK_G,x
    beq ChaseTillNear12DE_at0
    lda #$4B
    sta z:zTemp10
    lda #$CC
    sta z:zTemp11
    jsr VecStepObjectFrames
    bcc ChaseTillNear12DE_at1
    jsr MoveBounceByTable12DE
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$30
    bcs ChaseTillNear12DE_at1
ChaseTillNear12DE_at0:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
ChaseTillNear12DE_at1:
    rts

; @routine 13FB:2CA ChannelByFrameBoss13FB
; @run 70:B2CA
; WHAT IT DOES: Counts, runs its checks; while kind $BC and not held, starts the list channel for the frame.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ChannelByFrameBoss13FB:
    inc a:OBJ_WORK_D,x
    jsr HitToState5_13FB
    jsr DecideWhenNearOrHit13FB
    jsr JumpByStateTable13FB366
    phx
    lda a:OBJ_KIND,x
    cmp #$BC
    bne ChannelByFrameBoss13FB_at0
    lda a:OBJ_WORK_M,x
    bne ChannelByFrameBoss13FB_at0
    lda a:OBJ_FRAME,x
    beq ChannelByFrameBoss13FB_at0
    sec
    sbc #$01
    clc
    adc #$86
    ldx #$05
    jsr VecStartListChannelKind2
ChannelByFrameBoss13FB_at0:
    plx
    rts

; @routine 13FC:00E DropMarkerAtPlayer13FC
; @run 70:B80E
; WHAT IT DOES: Starts a kind $42 marker above slot 0 and holds still; substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
DropMarkerAtPlayer13FC:
    ldy #$13
    jsr VecClearObjectInY
    lda #$42
    jsr VecStartObjectAtPlace
    lda a:OBJ_X_HI
    sta a:OBJ_X_HI,y
    lda a:OBJ_X_LO
    sta a:OBJ_X_LO,y
    cla
    sta a:OBJ_Y_HI,y
    lda #$30
    sta a:OBJ_Y_LO,y
    lda #$01
    sta a:OBJ_START_ARG,y
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 161B:68D HomingHead161B
; @run 70:B68D
; WHAT IT DOES: Homes on the player every other count, speeding to $A0; cleared off the top or bottom.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HomingHead161B:
    lda a:OBJ_Y_HI,x
    beq HomingHead161B_at0
    bpl HomingHead161B_at1
    lda a:OBJ_Y_LO,x
    cmp #$E0
    bcs HomingHead161B_at2
    jmp VecClearObject
HomingHead161B_at2:
    bra HomingHead161B_at0
HomingHead161B_at1:
    lda a:OBJ_Y_LO,x
    cmp #$20
    bcc HomingHead161B_at0
    jmp VecClearObject
HomingHead161B_at0:
    lda #$0D
    sta z:zTemp10
    lda #$B7
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda a:OBJ_WORK_I,x
    and #$01
    bne HomingHead161B_at3
    jsr VecAngleToPlayer
    pha
    lda #$01
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    pla
    sta z:zTemp02
    jsr VecTurnAngleToward
    sta a:OBJ_WORK_E,x
HomingHead161B_at3:
    lda a:OBJ_WORK_F,x
    cmp #$00
    bcc HomingHead161B_at4
    lda a:OBJ_WORK_G,x
    cmp #$A0
    bcs HomingHead161B_at5
HomingHead161B_at4:
    lda a:OBJ_WORK_G,x
    clc
    adc #$02
    sta a:OBJ_WORK_G,x
    lda a:OBJ_WORK_F,x
    adc #$00
    sta a:OBJ_WORK_F,x
HomingHead161B_at5:
    lda a:OBJ_WORK_F,x
    sta z:zTemp01
    lda a:OBJ_WORK_G,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    rts

; @routine 161C:7A7 HitCheckByState161C
; @run 70:BFA7
; WHAT IT DOES: In the states a table allows, on screen: when $BFDA says so, state 4.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HitCheckByState161CAllowed = $BFD2 ; states checked
HitCheckByState161CStepBFDA = $BFDA ; a routine of this overlay
HitCheckByState161C:
    ldy a:OBJ_STATE,x
    lda a:HitCheckByState161CAllowed,y
    beq HitCheckByState161C_at0
    lda a:OBJ_X_HI,x
    ora a:OBJ_Y_HI,x
    bne HitCheckByState161C_at0
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcs HitCheckByState161C_at1
HitCheckByState161C_at1:
    jsr HitCheckByState161CStepBFDA
    bcc HitCheckByState161C_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$04
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
HitCheckByState161C_at0:
    rts

; @routine 161E:3A6 CountDownThenSpreadStates161E
; @run 71:CBA6
; WHAT IT DOES: Every eighth count runs $CA89; at the end sets the states of the four slots around.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CountDownThenSpreadStates161EThen = $CA89 ; a routine of this overlay
CountDownThenSpreadStates161E:
    dec a:OBJ_WORK_E,x
    bmi CountDownThenSpreadStates161E_at0
    lda a:OBJ_WORK_E,x
    and #$07
    bne LoadColumnOfFour161E+$50
    jmp CountDownThenSpreadStates161EThen
CountDownThenSpreadStates161E_at0:
    lda #$03
    sta a:OBJ_STATE,x
    sta a:OBJ_STATE-2,x
    stz a:OBJ_WORK_E,x
    stz a:StageVar350E,x
    inc a
    sta a:OBJ_STATE-1,x
    stz a:StageVar350E+1,x
    inc a
    sta a:OBJ_STATE+1,x
    lda #$40
    sta a:OBJ_WORK_E+1,x
    rts

; @routine 161F:06A ConveyorLift161F
; @run 71:D06A
; WHAT IT DOES: A moving walkway on a slope: carries the player along and down its height table.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ConveyorLift161FPushes = $D0EF ; push X by argument and half
ConveyorLift161FLists = $D0F7 ; frame lists by argument
ConveyorLift161FHeights = $D17D ; surface height by distance
ConveyorLift161F:
    lda a:OBJ_STATE,x
    bne ConveyorLift161F_at0
    jsr VecLoadObjectRecord
    lda #$06
    sta a:OBJ_SPRITE_SET,x
    lda #$0D
    sta a:OBJ_FRAME,x
    rts
ConveyorLift161F_at0:
    jsr VecSideOfPlayer
    and #$02
    bne ConveyorLift161F_at1
    jsr VecDistanceXToPlayer
    cmp #$3B
    bcs ConveyorLift161F_at1
    sta z:zBiosAl
    tay
    lda a:ConveyorLift161FHeights,y
    sta z:zTemp09
    lda #$40
    sta z:zTemp08
    jsr ContactWithPlayer
    bcc ConveyorLift161F_at1
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda z:zBiosAl
    cmp #$28
    bcc ConveyorLift161F_at2
    iny
    iny
    iny
    iny
ConveyorLift161F_at2:
    lda a:ConveyorLift161FPushes,y
    sta z:zPushXLo
    lda a:ConveyorLift161FPushes+1,y
    sta z:zPushXHi
    lda z:zPlayerPush
    ora #$10
    sta z:zPlayerPush
    lda a:OBJ_WORK_E,x
    beq ConveyorLift161F_at3
    lda z:zPlayerPush
    ora #$20
    sta z:zPlayerPush
    lda a:OBJ_WORK_D,x
    sec
    sbc z:zTemp09
    sta z:zPushYHi
ConveyorLift161F_at3:
    lda z:zTemp09
    sta a:OBJ_WORK_D,x
    lda #$01
    sta a:OBJ_WORK_E,x
    bra ConveyorLift161F_at4
ConveyorLift161F_at1:
    stz a:OBJ_WORK_E,x
ConveyorLift161F_at4:
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda a:ConveyorLift161FLists,y
    sta z:zTemp10
    lda a:ConveyorLift161FLists+1,y
    sta z:zTemp11
    jmp VecStepObjectFrames

; @routine 18DB:34E ListSpitThenStart18DB
; @run 70:B34E
; WHAT IT DOES: Runs the list and its steps; at its end starts a kind $26 object in slot $18.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSpitThenStart18DB:
    lda #$77
    sta z:zTemp10
    lda #$B3
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq ListSpitThenStart18DB_at0
    bcc ListSpitThenStart18DB_at1
    jsr HitBoxByAnimationStep18DB
    jsr SpitByStep18DB
    rts
ListSpitThenStart18DB_at0:
    ldy #$18
    jsr VecClearObjectInY
    lda #$26
    jsr VecStartObjectAtPlace
    lda #$01
    sta a:OBJ_START_ARG,y
    inc a:OBJ_SUBSTATE,x
ListSpitThenStart18DB_at1:
    rts
