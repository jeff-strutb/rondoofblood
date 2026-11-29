; @routine 05CB:47F StepListThenTurnAround05CB
; @run 70:B47F
; WHAT IT DOES: StepListThenTurnAround's code in secret stage 02's overlay: steps the list at $B411 and, when it
; ends, takes frame 5, turns round and goes to the next substate.
; HOW: StepObjectFrames, EOR, INC.
; WAITS: no.
; Entry: X the object. Exit: as the step, or A the new facing and N, Z from the substate.
StepListThenTurnAround05CB:
    lda #$11
    sta z:zTemp10
    lda #$B4
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne StepListThenTurnAround05CB_at0
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_FACING_LEFT,x
    inc a:OBJ_SUBSTATE,x
StepListThenTurnAround05CB_at0:
    rts

; @routine 072D:0C0 StartFrameByArgSet6_072D
; @run 71:C0C0
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 03's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; WAITS: no.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_072D:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_072D_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_072D_at0:
    rts

; @routine 088C:592 StartFrameByArgSet6_088C
; @run 70:BD92
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 04's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; WAITS: no.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_088C:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_088C_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_088C_at0:
    rts

; @routine 09EC:7A8 StartFrameByArgSet6_09EC
; @run 70:BFA8
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 05's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; WAITS: no.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_09EC:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_09EC_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_09EC_at0:
    rts

; @routine 0B4A:38B StartFrameByArgSet6_0B4A
; @run 70:AB8B
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 06's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; WAITS: no.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_0B4A:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_0B4A_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_0B4A_at0:
    rts

; @routine 0E0A:3D4 StartFrameByArgSet6_0E0A
; @run 70:ABD4
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 08's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; WAITS: no.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_0E0A:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_0E0A_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_0E0A_at0:
    rts

; @routine 0EBE:4E7 NextSubstateOnLanding0EBE
; @run 71:CCE7
; WHAT IT DOES: NextSubstateOnLanding07DB's code in Stage 09's overlay: once landed, the next substate.
; HOW: StopOnLanding, INC.
; WAITS: no.
; Entry: X the object. Exit: as StopOnLanding, N and Z from the substate after a landing.
NextSubstateOnLanding0EBE:
    lda #$04
    jsr VecStopOnLanding
    bcc NextSubstateOnLanding0EBE_at0
    inc a:OBJ_SUBSTATE,x
NextSubstateOnLanding0EBE_at0:
    rts

; @routine 0EBF:3A8 SoundEveryFourthFrame0EBF
; @run 71:D3A8
; WHAT IT DOES: SoundEveryFourthFrame's code in Stage 09's overlay: sound $22 while OBJ_WORK_H's low two bits are
; 0.
; HOW: AND, SoundCommand.
; WAITS: no.
; Entry: X the object. Exit: A the two bits, or as SoundCommand.
SoundEveryFourthFrame0EBF:
    lda a:OBJ_WORK_H,x
    and #$03
    bne SoundEveryFourthFrame0EBF_at0
    lda #$22
    jsr VecSoundCommand
SoundEveryFourthFrame0EBF_at0:
    rts

; @routine 0EBF:49C LoadRecordStartAngle40_0EBF
; @run 71:D49C
; WHAT IT DOES: LoadRecordStartAngle40's code in Stage 09's overlay: loads the record, moves once and starts the
; angle in OBJ_WORK_F at $40.
; HOW: LoadObjectRecord, ApplyVelocity, STA.
; WAITS: no.
; Entry: X the object. Exit: A $40, N and Z from it.
LoadRecordStartAngle40_0EBF:
    jsr VecLoadObjectRecord
    jsr VecApplyVelocity
    lda #$40
    sta a:OBJ_WORK_F,x
    rts

; @routine 0EBF:4B1 OrbitStepBack0EBF
; @run 71:D4B1
; WHAT IT DOES: OrbitStepBack's code in Stage 09's overlay: moves along the angle in OBJ_WORK_F (speed $0100),
; turns the angle back 4, and at $E0 restarts it at $40 and goes on a state.
; HOW: SetVelocityFromAngle, ApplyVelocity, an add and a compare.
; WAITS: no.
; Entry: X the object. Exit: as the compare, or A $40 and N, Z from the state.
OrbitStepBack0EBF:
    stz z:zTemp00
    lda #$01
    sta z:zTemp01
    lda a:OBJ_WORK_F,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_F,x
    sec
    sbc #$04
    sta a:OBJ_WORK_F,x
    cmp #$E0
    bne OrbitStepBack0EBF_at0
    lda #$40
    sta a:OBJ_WORK_F,x
    inc a:OBJ_STATE,x
OrbitStepBack0EBF_at0:
    rts

; @routine 0EBF:4D6 OrbitStepForward0EBF
; @run 71:D4D6
; WHAT IT DOES: OrbitStepForward's code in Stage 09's overlay: moves along the angle in OBJ_WORK_F (speed $0100),
; turns the angle on 4, and at $A0 restarts it at $40 and goes back a state.
; HOW: SetVelocityFromAngle, ApplyVelocity, an add and a compare.
; WAITS: no.
; Entry: X the object. Exit: as the compare, or A $40 and N, Z from the state.
OrbitStepForward0EBF:
    stz z:zTemp00
    lda #$01
    sta z:zTemp01
    lda a:OBJ_WORK_F,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_F,x
    clc
    adc #$04
    sta a:OBJ_WORK_F,x
    cmp #$A0
    bne OrbitStepForward0EBF_at0
    lda #$40
    sta a:OBJ_WORK_F,x
    dec a:OBJ_STATE,x
OrbitStepForward0EBF_at0:
    rts

; @routine 0EC0:493 FloatToLine0EC0
; @run 71:DC93
; WHAT IT DOES: FloatToLine0940's code in Stage 09's overlay: moves along Y; below the line in A (a larger Y) takes
; $40/256 off the Y speed, else stands on the line.
; HOW: ApplyVelocityY, a compare, a 16-bit subtract.
; WAITS: no.
; Entry: X the object, A the line. Exit: A the new speed high byte or the line.
FloatToLine0EC0:
    sta z:zTemp00
    jsr VecApplyVelocityY
    lda a:OBJ_Y_LO,x
    cmp z:zTemp00
    beq FloatToLine0EC0_at0
    bcc FloatToLine0EC0_at0
    lda a:OBJ_VY_LO,x
    sec
    sbc #$40
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    sbc #$00
    sta a:OBJ_VY_HI,x
    rts
FloatToLine0EC0_at0:
    lda z:zTemp00
    sta a:OBJ_Y_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    rts

; @routine 0ECC:2A5 ClearBannerArea0ECC
; @run 74:DAA5
; WHAT IT DOES: ClearBannerArea093A's code in Stage 09's overlay: writes $400 zero words from VRAM $0C00.
; HOW: SelectVramWriteAddress, SelectVramData and a loop of ST1 and ST2.
; WAITS: no.
; Entry: nothing. Exit: Y 0; X kept, N and Z from it.
ClearBannerArea0ECC:
    jsr VecSelectVramWriteAddress
    lda #$00
    sta a:VDC_DATA_LO
    lda #$0C
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    phx
    ldy #$10
ClearBannerArea0ECC_at1:
    ldx #$40
ClearBannerArea0ECC_at0:
    st1 #$00
    st2 #$00
    dex
    bne ClearBannerArea0ECC_at0
    dey
    bne ClearBannerArea0ECC_at1
    plx
    rts

; @routine 0F6B:1DF StartFrameByArgSet6_0F6B
; @run 70:B1DF
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 09's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; WAITS: no.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_0F6B:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_0F6B_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_0F6B_at0:
    rts

; @routine 0F6D:2E4 DeathPointStep0F6D
; @run 71:C2E4
; WHAT IT DOES: RichterDeathPointStep's code in secret stage 09's overlay: clears the stage's bit rows ($8009),
; steps zTemp08-09 on $40 and counts X down.
; HOW: JSR $8009, a 16-bit add, DEX.
; WAITS: no.
; Entry: X the count. Exit: A the high byte, X one less, N and Z from it.
DeathPointStep0F6DVec = $8009 ; the stage's vector that clears its bit rows
DeathPointStep0F6D:
    jsr DeathPointStep0F6DVec
    lda z:zTemp08
    clc
    adc #$40
    sta z:zTemp08
    cla
    adc z:zTemp09
    sta z:zTemp09
    dex
    rts

; @routine 10CD:4FD StartFrameByArgSet6_10CD
; @run 71:C4FD
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 0A's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; WAITS: no.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_10CD:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_10CD_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_10CD_at0:
    rts

; @routine 13FD:444 StartFrameByArgSet6_13FD
; @run 71:C444
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 0C's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; WAITS: no.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_13FD:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_13FD_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_13FD_at0:
    rts

; @routine 16CC:595 StartFrameByArgSet6_16CC
; @run 70:BD95
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 0E's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; WAITS: no.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_16CC:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_16CC_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_16CC_at0:
    rts

; @routine 18DB:129 FlungObjectWait18DB
; @run 70:B129
; WHAT IT DOES: FlungObjectWait's code in Stage 10's overlay: counts OBJ_WORK_E down and goes on a state at 0.
; HOW: DEC, INC.
; WAITS: no.
; Entry: X the object. Exit: N and Z from the count or the state.
FlungObjectWait18DB:
    dec a:OBJ_WORK_E,x
    bne FlungObjectWait18DB_at0
    inc a:OBJ_STATE,x
FlungObjectWait18DB_at0:
    rts

; @routine 18DD:271 StartFrameByArgSet6_18DD
; @run 71:C271
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in Stage 10's overlay: in state 0 loads the record, takes the frame
; the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; WAITS: no.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_18DD:
    lda a:OBJ_STATE,x
    bne StartFrameByArgSet6_18DD_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
StartFrameByArgSet6_18DD_at0:
    rts
