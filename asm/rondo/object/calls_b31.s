; @routine 0EC0:436 StepThenCarry0EC0
; @run 71:DC36
; WHAT IT DOES: Runs the platform's steps; unless OBJ_WORK_E counts, then carries the player (PlatformCarry0EC0).
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StepThenCarry0EC0StepDC93 = $DC93 ; a routine of this overlay
StepThenCarry0EC0StepDD30 = $DD30 ; a routine of this overlay
StepThenCarry0EC0:
    jsr StepThenCarry0EC0StepDD30
    lda #$BC
    jsr StepThenCarry0EC0StepDC93
    jsr StepOffThenWake0EC0
    lda a:OBJ_WORK_E,x
    beq PlatformCarry0EC0
    dec a:OBJ_WORK_E,x
    rts

; @routine 101E:4F5 OrbitUntilLanding101E
; @run 71:CCF5
; WHAT IT DOES: Turns toward slot $10's angle and flies round it, probing for ground at the bottom (sound $19); until $10 stops, then two states back.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
OrbitUntilLanding101ETurns = $CD51 ; angle step by the leader's facing
OrbitUntilLanding101E:
    jsr FollowPreviousWithSlot16_101E
    lda a:OBJ_WORK_E,x
    and #$F8
    cmp a:OBJ_WORK_D+$10
    bne OrbitUntilLanding101E_at0
    lda a:OBJ_WORK_D,x
    cmp #$0E
    bne OrbitUntilLanding101E_at1
    lda a:OBJ_WORK_J,x
    bne OrbitUntilLanding101E_at1
    inc a:OBJ_WORK_J,x
    lda #$00
    sta z:zProduct1
    lda #$03
    jsr VecProbeTerrain
    and #$03
    beq OrbitUntilLanding101E_at1
    lda #$19
    jsr VecSoundCommand
    jsr StartSix9A_101E
    bra OrbitUntilLanding101E_at1
OrbitUntilLanding101E_at0:
    ldy a:OBJ_FACING_LEFT+$10
    lda a:OBJ_WORK_E,x
    clc
    adc a:OrbitUntilLanding101ETurns,y
    sta a:OBJ_WORK_E,x
OrbitUntilLanding101E_at1:
    stz z:zTemp00
    lda a:OBJ_WORK_I,x
    sta z:zTemp01
    lda a:OBJ_WORK_E,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_M+$10
    bne OrbitUntilLanding101E_at2
    dec a:OBJ_STATE,x
    dec a:OBJ_STATE,x
OrbitUntilLanding101E_at2:
    rts

; @routine 1020:190 StartSixDrifting1020
; @run 71:D990
; WHAT IT DOES: Starts eight kind $B1 pieces in the eight slots from this one, placed by a table and the scroll, then runs the first.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StartSixDrifting1020Places = $D9D2 ; X by piece
StartSixDrifting1020:
    lda a:OBJ_START_ARG,x
    sta z:zTemp00
    ldy #$0E
    txa
    clc
    adc #$07
    tax
StartSixDrifting1020_at0:
    jsr VecClearObject
    lda #$B1
    sta a:OBJ_KIND,x
    lda #$80
    sta a:OBJ_Y_LO,x
    lda a:StartSixDrifting1020Places,y
    sta a:OBJ_X_LO,x
    lda a:StartSixDrifting1020Places+1,y
    sta a:OBJ_X_HI,x
    lda z:zTemp00
    sta a:OBJ_START_ARG,x
    lda a:ScrollXLo
    and #$0F
    eor #$FF
    inc a
    clc
    adc a:OBJ_X_LO,x
    sta a:OBJ_X_LO,x
    dex
    dey
    dey
    bpl StartSixDrifting1020_at0
    inx
    jmp DriftingBackground1020

; @routine 10CD:358 OpenVerticalShaft10CD
; @run 71:C358
; WHAT IT DOES: Pushes the player up until the scroll reaches the top; then the level turns horizontal with its object stream at $B229.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
OpenVerticalShaft10CD:
    lda a:ScrollYLo
    beq OpenVerticalShaft10CD_at0
    lda #$FF
    sta z:zPushYHi
    lda #$09
    sta z:zPlayerPush
    rts
OpenVerticalShaft10CD_at0:
    stz a:ScrollYFrac
    lda #$01
    sta a:OBJ_WORK_E
    lda #$0C
    sta a:CameraMode
    lda #$1C
    sta z:zRasterEffect
    lda #$01
    sta a:ScrollXMinHi
    lda #$06
    sta a:ScrollXMaxHi
    lda #$00
    sta a:LevelAxis
    lda #$29
    sta a:LevelStreamLo
    lda #$B2
    sta a:LevelStreamHi
    smb4 z:zField8E
    lda #$FE
    jsr VecSoundCommand
    jsr VecRecordObjectEvent
    jmp VecClearObject

; @routine 117C:3EB StopOffscreenThenTurn117C
; @run 70:BBEB
; WHAT IT DOES: Stops (gone if far off screen), then after $20 counts faces the player and goes on; then $BC50.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StopOffscreenThenTurn117CThen = $BC50 ; a routine of this overlay
StopOffscreenThenTurn117C:
    lda a:OBJ_SUBSTATE,x
    bne StopOffscreenThenTurn117C_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    lda #$20
    sta a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
    lda a:OBJ_X_HI,x
    beq StopOffscreenThenTurn117C_at1
    bmi StopOffscreenThenTurn117C_at2
    lda a:OBJ_X_LO,x
    cmp #$40
    bcc StopOffscreenThenTurn117C_at3
    jmp VecClearObject
StopOffscreenThenTurn117C_at3:
    rts
StopOffscreenThenTurn117C_at2:
    lda a:OBJ_X_LO,x
    cmp #$C0
    bcs StopOffscreenThenTurn117C_at1
    jmp VecClearObject
StopOffscreenThenTurn117C_at1:
    rts
StopOffscreenThenTurn117C_at0:
    lda #$47
    sta z:zTemp10
    lda #$BC
    sta z:zTemp11
    jsr VecStepObjectFrames
    dec a:OBJ_WORK_E,x
    bne StopOffscreenThenTurn117C_at4
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda #$40
    sta a:OBJ_WORK_E,x
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
StopOffscreenThenTurn117C_at4:
    jmp StopOffscreenThenTurn117CThen

; @routine 13FB:4D9 PaceTowardUnlessLeader13FB
; @run 70:B4D9
; WHAT IT DOES: Nearer than $60 (or at the far limit, turned round) walks; unless slot $11 is in state 3, after $40 counts state 4.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PaceTowardUnlessLeader13FB:
    lda #$01
    sta a:OBJ_WORK_L,x
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_J,x
    jsr VecDistanceXToPlayer
    cmp #$FF
    bcs PaceTowardUnlessLeader13FB_at0
    cmp #$60
    bcs PaceTowardUnlessLeader13FB_at1
    bra PaceTowardUnlessLeader13FB_at2
PaceTowardUnlessLeader13FB_at0:
    lda a:OBJ_WORK_J,x
    eor #$01
    sta a:OBJ_WORK_J,x
PaceTowardUnlessLeader13FB_at2:
    jsr WalkByTable13FB
PaceTowardUnlessLeader13FB_at1:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    lda a:OBJ_STATE+$11
    cmp #$03
    beq PaceTowardUnlessLeader13FB_at3
    lda a:OBJ_WORK_G,x
    bne PaceTowardUnlessLeader13FB_at4
    stz a:OBJ_WORK_L,x
    lda #$40
    sta a:OBJ_WORK_G,x
    lda #$04
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
PaceTowardUnlessLeader13FB_at4:
    dec a:OBJ_WORK_G,x
PaceTowardUnlessLeader13FB_at3:
    rts

; @routine 161C:55B SpitNumbered161C
; @run 70:BD5B
; WHAT IT DOES: While the list runs, every fourth count spits a numbered kind $49 object; at its end state 5.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SpitNumbered161C:
    lda #$9E
    sta z:zTemp10
    lda #$BD
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq SpitNumbered161C_at0
    lda a:OBJ_WORK_H,x
    and #$03
    bne SpitNumbered161C_at1
    jsr VecFindFreeSlotFrom30
    bcc SpitNumbered161C_at1
    lda #$11
    jsr VecSoundCommand
    lda #$49
    jsr VecStartObjectAtPlace
    lda a:OBJ_WORK_I,x
    and #$07
    sta a:OBJ_WORK_D,y
    inc a:OBJ_WORK_I,x
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
    rts
SpitNumbered161C_at0:
    lda #$20
    sta a:OBJ_WORK_D,x
    lda #$05
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
SpitNumbered161C_at1:
    rts
