; @routine 0F6D:164 LeapFromPlayer0F6D
; @run 71:C164
; @stop C222
; WHAT IT DOES: Leaps from the player, lands, then slides to a stop and hops.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LeapFromPlayer0F6DDrag = $C222 ; vx change by facing
MaskColumnByRandom0F6D = $C2E4 ; a routine of this overlay
EffectFadeTail10BDLow = $A3F7 ; in the resident effect fade, as mapped here
EffectFadeTail10BD = $A41D ; in the resident effect fade
StageBankPair13EE = $AD57 ; the stage's bank pair
StageEntry13EE = $A000 ; the stage's entry
LevelStreams13EE = $9F7E ; stream position, axis and flag by zField83
FlightBeyond18DC = $BC07 ; a routine of this overlay
ListBeyond18DC = $BD76 ; a routine of this overlay
LeapFromPlayer0F6D:
    lda a:OBJ_SUBSTATE,x
    bne LeapFromPlayer0F6D_at0
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$05
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    lda #$C0
    sta a:OBJ_VY_LO,x
    lda #$FD
    sta a:OBJ_VY_HI,x
    lda #$40
    sta a:OBJ_VX_LO,x
    lda #$01
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq LeapFromPlayer0F6D_at1
    jsr VecNegateVelocityX
LeapFromPlayer0F6D_at1:
    inc a:OBJ_SUBSTATE,x
    rts
LeapFromPlayer0F6D_at0:
    dec a
    bne LeapFromPlayer0F6D_at2
    jsr StepListByNumberTableC585
    jsr StepSideOffsetProbe0F6D
    bcc LeapFromPlayer0F6D_at3
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
LeapFromPlayer0F6D_at3:
    jsr MoveFallLand0F6D
    bcc LeapFromPlayer0F6D_at4
    lda #$06
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    lda #$40
    sta a:OBJ_VX_LO,x
    lda #$01
    sta a:OBJ_VX_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq LeapFromPlayer0F6D_at5
    jsr VecNegateVelocityX
LeapFromPlayer0F6D_at5:
    inc a:OBJ_SUBSTATE,x
LeapFromPlayer0F6D_at4:
    rts
LeapFromPlayer0F6D_at2:
    jsr StepListByNumberTableC585
    beq LeapFromPlayer0F6D_at6
    jsr VecApplyVelocityX
    jsr StepSideOffsetProbe0F6D
    bcc LeapFromPlayer0F6D_at7
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
LeapFromPlayer0F6D_at7:
    lda a:OBJ_VX_LO,x
    ora a:OBJ_VX_HI,x
    beq LeapFromPlayer0F6D_at8
    lda a:OBJ_VX_HI,x
    sta z:zTemp00
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:LeapFromPlayer0F6DDrag,y
    clc
    adc a:OBJ_VX_LO,x
    sta a:OBJ_VX_LO,x
    lda a:LeapFromPlayer0F6DDrag+1,y
    adc a:OBJ_VX_HI,x
    sta a:OBJ_VX_HI,x
    eor z:zTemp00
    and #$80
    beq LeapFromPlayer0F6D_at8
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
LeapFromPlayer0F6D_at8:
    rts
LeapFromPlayer0F6D_at6:
    stz a:OBJ_SPRITE_ATTR,x
    lda #$60
    sta a:OBJ_INVULN_TIMER,x
    jmp FaceHopStateTen0F6C

; @routine 0F6D:226 ShedAndBurst0F6D
; @run 71:C226
; @stop C2E4
; WHAT IT DOES: Leaps, sheds pieces while its list plays, then dissolves into a kind $22 in slot $16.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ShedAndBurst0F6D:
    lda a:OBJ_SUBSTATE,x
    bne ShedAndBurst0F6D_at0
    jmp LeapFromPlayer0F6D+5
ShedAndBurst0F6D_at0:
    dec a
    bne ShedAndBurst0F6D_at1
    jsr StepListByNumberTableC585
    jsr StepSideOffsetProbe0F6D
    bcc ShedAndBurst0F6D_at2
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
ShedAndBurst0F6D_at2:
    jsr MoveFallLand0F6D
    bcc ShedAndBurst0F6D_at3
    lda #$07
    sta a:OBJ_WORK_D,x
    jsr ClearAnimationThenStepListC585
    inc a:OBJ_SUBSTATE,x
    lda #$D5
    jsr VecSoundCommand
ShedAndBurst0F6D_at3:
    rts
ShedAndBurst0F6D_at1:
    dec a
    bne ShedAndBurst0F6D_at4
    jsr StepListByNumberTableC585
    beq ShedAndBurst0F6D_at5
    tst #$03,z:zWaveCounter
    bne ShedAndBurst0F6D_at6
    jsr VecFindFreeSlotFrom20
    bcc ShedAndBurst0F6D_at6
    lda #$9B
    jsr VecStartObjectAtPlace
    sxy
    jsr VecNextRandom
    and #$0F
    sec
    sbc #$07
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    jsr VecNextRandom
    and #$0F
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    sxy
    jsr VecFindFreeSlotFrom30
    bcc ShedAndBurst0F6D_at6
    lda #$AF
    jsr VecStartObjectAtPlace
ShedAndBurst0F6D_at6:
    rts
ShedAndBurst0F6D_at5:
    cla
    sta a:OBJ_WORK_P+80
    lda #$40
    sta a:OBJ_WORK_O+80
    inc a:OBJ_SUBSTATE,x
    rts
ShedAndBurst0F6D_at4:
    lda a:OBJ_WORK_O+80
    cmp #$10
    bcc ShedAndBurst0F6D_at7
    tst #$0F,z:zWaveCounter
    bne ShedAndBurst0F6D_at7
    jsr VecFindFreeSlotFrom20
    bcc ShedAndBurst0F6D_at7
    lda #$AF
    jsr VecStartObjectAtPlace
ShedAndBurst0F6D_at7:
    phx
    lda #$3C
    sta z:zTemp09
    lda #$00
    sta z:zTemp08
    ldx #$03
ShedAndBurst0F6D_at8:
    lda a:OBJ_WORK_P+80
    sta z:zTemp0F
    jsr MaskColumnByRandom0F6D
    bne ShedAndBurst0F6D_at8
    lda z:zTemp0F
    sta a:OBJ_WORK_P+80
    dec a:OBJ_WORK_O+80
    bne ShedAndBurst0F6D_at9
    plx
    ldy #$16
    jsr VecClearObjectInY
    lda #$22
    jsr VecStartObjectAtPlace
    jmp VecClearObject
ShedAndBurst0F6D_at9:
    plx
    rts

; @routine 10BD:0BF MapThenFadeB10BD
; @run 6B:80BF
; @stop 80C5
; WHAT IT DOES: The routine at $80B7, then on into the effect fade at $A41D.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
MapThenFadeB10BD:
    jsr MapOverlayBank7
    jmp EffectFadeTail10BD

; @routine 10BD:0C5 MapThenFade10BD
; @run 6B:80C5
; @stop 80CB
; WHAT IT DOES: The routine at $80B7, then on into the effect fade at $A3F7.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
MapThenFade10BD:
    jsr MapOverlayBank7
    jmp EffectFadeTail10BDLow

; @routine 13EE:236 ScrollStepInBanks13EE
; @run 6B:8A36
; @stop 8A4F
; WHAT IT DOES: Maps bank 8's pair then the stage's own and steps the object stream.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
ScrollStepInBanks13EE:
    lda #$08
    clc
    adc z:zRamBaseBank
    tam #$20
    inc a
    tam #$40
    lda a:StageBankPair13EE
    clc
    adc z:zRamBaseBank
    tam #$20
    inc a
    tam #$40
    jsr VecStreamScrollStep
    rts

; @routine 13EE:24F StepThenBank8_13EE
; @run 6B:8A4F
; @stop 8A5F
; WHAT IT DOES: Steps the stream, maps bank 8's pair and goes to $A000.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
StepThenBank8_13EE:
    jsr ScrollStepInBanks13EE
    lda #$08
    clc
    adc z:zRamBaseBank
    tam #$20
    inc a
    tam #$40
    jmp StageEntry13EE

; @routine 13EE:25F LoadLevelStream13EE
; @run 6B:8A5F
; @stop 8AA4
; WHAT IT DOES: Clears the enemies, takes the level's stream by zField83 (clearing the events if asked), walks it and steps.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
LoadLevelStream13EE:
    jsr VecClearEnemySlots
    jsr MapOverlayBank7
    lda z:zField83
    asl a
    asl a
    tay
    lda a:LevelStreams13EE,y
    sta a:LevelStreamLo
    lda a:LevelStreams13EE+1,y
    sta a:LevelStreamHi
    lda a:LevelStreams13EE+2,y
    sta a:LevelAxis
    lda a:LevelStreams13EE+3,y
    beq LoadLevelStream13EE_at0
    ldx #$1F
LoadLevelStream13EE_at1:
    stz a:EventFlags,x
    dex
    bpl LoadLevelStream13EE_at1
LoadLevelStream13EE_at0:
    lda #$08
    clc
    adc z:zRamBaseBank
    tam #$20
    inc a
    tam #$40
    lda a:StageBankPair13EE
    clc
    adc z:zRamBaseBank
    tam #$20
    inc a
    tam #$40
    jsr VecStreamFullWalk
    jmp StepThenBank8_13EE

; @routine 13FC:586 HomeBesidePlayer13FC
; @run 70:BD86
; @stop BE18
; WHAT IT DOES: Flies toward a point beside the player as its list plays; after OBJ_WORK_I rounds goes to state 2.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HomeBesidePlayer13FCSides = $BE18 ; x offset word by side
HomeBesidePlayer13FC:
    lda #$1C
    sta z:zTemp10
    lda #$BE
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne HomeBesidePlayer13FC_at0
    dec a:OBJ_WORK_I,x
    bne HomeBesidePlayer13FC_at0
    stz z:zRasterEffect
    stz z:zRasterArg
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$02
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
HomeBesidePlayer13FC_at0:
    lda a:OBJ_FRAME,x
    cmp #$43
    bne HomeBesidePlayer13FC_at1
    lda #$49
    jsr VecSoundCommand
HomeBesidePlayer13FC_at1:
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda #$03
    sta a:WorkByteA
    lda #$0C
    sta a:WorkByteB
    lda #$0E
    sta a:StreamStepLo
    lda a:OBJ_WORK_K,x
    rol a
    rol a
    and #$01
    asl a
    tay
    lda a:OBJ_X_LO
    clc
    adc a:HomeBesidePlayer13FCSides,y
    sta z:zTemp08
    lda a:OBJ_X_HI
    adc a:HomeBesidePlayer13FCSides+1,y
    sta z:zTemp09
    lda #$48
    sta z:zTemp0A
    lda #$00
    sta z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$08
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$F8
    sta a:OBJ_WORK_D,x
    jsr HomeAroundSlot16_13FC+$51
    rts

; @routine 18DC:3C2 LoadScatterByArg18DC
; @run 70:BBC2
; @stop BC05
; WHAT IT DOES: Loads, steps by facing, then moves once at random, more for a non-zero argument.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadScatterByArg18DCSteps = $BC05 ; first vx_hi by facing
LoadScatterByArg18DC:
    lda a:OBJ_STATE,x
    bne FlightBeyond18DC
    jsr VecLoadObjectRecord
    ldy a:OBJ_FACING_LEFT,x
    lda a:LoadScatterByArg18DCSteps,y
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    jsr VecNextRandom
    and #$0F
    sec
    sbc #$08
    sta a:OBJ_VX_HI,x
    lda a:OBJ_START_ARG,x
    beq LoadScatterByArg18DC_at0
    jsr VecNextRandom
    and #$3F
    sec
    sbc #$20
    sta a:OBJ_VY_HI,x
    bra LoadScatterByArg18DC_at1
LoadScatterByArg18DC_at0:
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$10
    sta a:OBJ_VY_HI,x
LoadScatterByArg18DC_at1:
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    rts

; @routine 18DC:54D LoadThenList18DC_54D
; @run 70:BD4D
; @stop BD6B
; WHAT IT DOES: Once loaded with argument 0 plays the list at $BD6B and is cleared; else on to $BD76.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadThenList18DC_54D:
    lda a:OBJ_STATE,x
    bne LoadThenList18DC_54D_at0
    jmp VecLoadObjectRecord
LoadThenList18DC_54D_at0:
    lda a:OBJ_START_ARG,x
    bne ListBeyond18DC
    lda #$6B
    sta z:zTemp10
    lda #$BD
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne LoadThenList18DC_54D_at1
    jmp VecClearObject
LoadThenList18DC_54D_at1:
    rts

; @routine 18DD:1EA ShadeToGauge18DD
; @run 71:C1EA
; @stop C260
; WHAT IT DOES: Moves the 28 marked bytes at $3F90 down, or up while the boss's health is under the gauge, more toward the middle.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ShadeToGauge18DDShades = $3F90 ; 28 marked bytes
ShadeToGauge18DD:
    lda z:zWaveCounter
    and #$01
    sta a:OBJ_WORK_D,x
    lda a:OBJ_HEALTH+16
    bmi ShadeToGauge18DD_at0
    cmp a:BossGaugeShown
    beq ShadeToGauge18DD_at0
    bcc ShadeToGauge18DD_at1
ShadeToGauge18DD_at0:
    ldy #$1B
ShadeToGauge18DD_at5:
    lda a:ShadeToGauge18DDShades,y
    bpl ShadeToGauge18DD_at2
    tya
    cmp #$0E
    bcc ShadeToGauge18DD_at3
    sta z:zTemp00
    lda #$1B
    sec
    sbc z:zTemp00
ShadeToGauge18DD_at3:
    lsr a
    inc a
    sta z:zTemp00
    bcc ShadeToGauge18DD_at4
    lda a:OBJ_WORK_D,x
    clc
    adc z:zTemp00
    sta z:zTemp00
ShadeToGauge18DD_at4:
    lda a:ShadeToGauge18DDShades,y
    sec
    sbc z:zTemp00
    and #$7F
    ora #$80
    sta a:ShadeToGauge18DDShades,y
ShadeToGauge18DD_at2:
    dey
    bpl ShadeToGauge18DD_at5
    rts
ShadeToGauge18DD_at1:
    ldy #$1B
ShadeToGauge18DD_at9:
    lda a:ShadeToGauge18DDShades,y
    bpl ShadeToGauge18DD_at6
    tya
    cmp #$0E
    bcc ShadeToGauge18DD_at7
    sta z:zTemp00
    lda #$1B
    sec
    sbc z:zTemp00
ShadeToGauge18DD_at7:
    inc a
    sta z:zTemp00
    bcc ShadeToGauge18DD_at8
    lda a:OBJ_WORK_D,x
    clc
    adc z:zTemp00
    sta z:zTemp00
ShadeToGauge18DD_at8:
    lda a:ShadeToGauge18DDShades,y
    clc
    adc z:zTemp00
    and #$7F
    ora #$80
    sta a:ShadeToGauge18DDShades,y
ShadeToGauge18DD_at6:
    dey
    bpl ShadeToGauge18DD_at9
    rts
