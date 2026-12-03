; Secret-stage and stage overlay routines: asm/rondo/object/stage_loose_t_c.s converted for the SA-1. Conventions:
; snes/game/CONVENTIONS.md. ClearBannerArea0ECC only writes the video chip and is not converted (hw/stage_loose_t_c.txt).
; The frame list StepListThenTurnAround05CB hands StepObjectFrames is read from the disc (secret stage 02 is stage 19 of the
; loader's table); the pointer in zTemp10-11 is its address here, read by the callee in this file's data bank.

.p816
.include "state.inc"
.include "huc.inc"

.export StepListThenTurnAround05CB, StartFrameByArgSet6_072D, StartFrameByArgSet6_088C, StartFrameByArgSet6_09EC, StartFrameByArgSet6_0B4A, StartFrameByArgSet6_0E0A
.export NextSubstateOnLanding0EBE, SoundEveryFourthFrame0EBF, LoadRecordStartAngle40_0EBF, OrbitStepBack0EBF, OrbitStepForward0EBF, FloatToLine0EC0
.export StartFrameByArgSet6_0F6B, DeathPointStep0F6D, StartFrameByArgSet6_10CD, StartFrameByArgSet6_13FD, StartFrameByArgSet6_16CC
.export FlungObjectWait18DB, StartFrameByArgSet6_18DD

; @disc load stage 19
; @disc bytes StepListThenTurnAround05CBList 70:B411 11

.segment "CODE"
.a8
.i8

; @original StepListThenTurnAround05CB 70:B47F
; WHAT IT DOES: StepListThenTurnAround's code in secret stage 02's overlay: steps the list at $B411 and, when it
; ends, takes frame 5, turns round and goes to the next substate.
; HOW: the list pointer zTemp10-11 stored as one 16-bit word; StepObjectFrames, EOR, INC.
; Entry: X the object. Exit: as the step, or A the new facing and N, Z from the substate.
StepListThenTurnAround05CB:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StepListThenTurnAround05CBList)   ; the list at $B411 of the overlay, here the same bytes: the pointer in one store
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne StepListThenTurnAround05CB_at0
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    inc OBJ_SUBSTATE,x
StepListThenTurnAround05CB_at0:
    rts

; @original StartFrameByArgSet6_072D 71:C0C0
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 03's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_072D:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_072D_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_072D_at0:
    rts

; @original StartFrameByArgSet6_088C 70:BD92
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 04's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_088C:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_088C_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_088C_at0:
    rts

; @original StartFrameByArgSet6_09EC 70:BFA8
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 05's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_09EC:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_09EC_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_09EC_at0:
    rts

; @original StartFrameByArgSet6_0B4A 70:AB8B
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 06's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_0B4A:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_0B4A_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_0B4A_at0:
    rts

; @original StartFrameByArgSet6_0E0A 70:ABD4
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 08's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_0E0A:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_0E0A_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_0E0A_at0:
    rts

; @original NextSubstateOnLanding0EBE 71:CCE7
; WHAT IT DOES: NextSubstateOnLanding07DB's code in Stage 09's overlay: once landed, the next substate.
; HOW: StopOnLanding, INC.
; Entry: X the object. Exit: as StopOnLanding, N and Z from the substate after a landing.
NextSubstateOnLanding0EBE:
.a8
.i8
    lda #$04
    CALL VecStopOnLanding
    bcc NextSubstateOnLanding0EBE_at0
    inc OBJ_SUBSTATE,x
NextSubstateOnLanding0EBE_at0:
    rts

; @original SoundEveryFourthFrame0EBF 71:D3A8
; WHAT IT DOES: SoundEveryFourthFrame's code in Stage 09's overlay: sound $22 while OBJ_WORK_H's low two bits are
; 0.
; HOW: AND, SoundCommand.
; Entry: X the object. Exit: A the two bits, or as SoundCommand.
SoundEveryFourthFrame0EBF:
.a8
.i8
    lda OBJ_WORK_H,x
    and #$03
    bne SoundEveryFourthFrame0EBF_at0
    lda #$22
    CALL VecSoundCommand
SoundEveryFourthFrame0EBF_at0:
    rts

; @original LoadRecordStartAngle40_0EBF 71:D49C
; WHAT IT DOES: LoadRecordStartAngle40's code in Stage 09's overlay: loads the record, moves once and starts the
; angle in OBJ_WORK_F at $40.
; HOW: LoadObjectRecord, ApplyVelocity, STA.
; Entry: X the object. Exit: A $40, N and Z from it.
LoadRecordStartAngle40_0EBF:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecApplyVelocity
    lda #$40
    sta OBJ_WORK_F,x
    rts

; @original OrbitStepBack0EBF 71:D4B1
; WHAT IT DOES: OrbitStepBack's code in Stage 09's overlay: moves along the angle in OBJ_WORK_F (speed $0100),
; turns the angle back 4, and at $E0 restarts it at $40 and goes on a state.
; HOW: SetVelocityFromAngle (speed zTemp00-01 stored as one 16-bit word $0100), ApplyVelocity, an add and a compare.
; Entry: X the object. Exit: as the compare, or A $40 and N, Z from the state.
OrbitStepBack0EBF:
.a8
.i8
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    sec
    sbc #$04
    sta OBJ_WORK_F,x
    cmp #$E0
    bne OrbitStepBack0EBF_at0
    lda #$40
    sta OBJ_WORK_F,x
    inc OBJ_STATE,x
OrbitStepBack0EBF_at0:
    rts

; @original OrbitStepForward0EBF 71:D4D6
; WHAT IT DOES: OrbitStepForward's code in Stage 09's overlay: moves along the angle in OBJ_WORK_F (speed $0100),
; turns the angle on 4, and at $A0 restarts it at $40 and goes back a state.
; HOW: SetVelocityFromAngle (speed zTemp00-01 stored as one 16-bit word $0100), ApplyVelocity, an add and a compare.
; Entry: X the object. Exit: as the compare, or A $40 and N, Z from the state.
OrbitStepForward0EBF:
.a8
.i8
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    clc
    adc #$04
    sta OBJ_WORK_F,x
    cmp #$A0
    bne OrbitStepForward0EBF_at0
    lda #$40
    sta OBJ_WORK_F,x
    dec OBJ_STATE,x
OrbitStepForward0EBF_at0:
    rts

; @original FloatToLine0EC0 71:DC93
; WHAT IT DOES: FloatToLine0940's code in Stage 09's overlay: moves along Y; below the line in A (a larger Y) takes
; $40/256 off the Y speed, else stands on the line.
; HOW: ApplyVelocityY, a compare of Y's low byte (byte data), a 16-bit subtract of $40 from OBJ_VY and a 16-bit clear. A, Z and N at exit are no longer the original's (the callers read no register after it); X is kept.
; Entry: X the object, A the line. Exit: A the new speed high byte or the line.
FloatToLine0EC0:
.a8
.i8
    sta <zTemp00
    CALL VecApplyVelocityY
    phx
    txa
    asl a
    tax                         ; X the slot doubled
    lda OBJ_Y,x                 ; the low byte alone: byte data
    cmp <zTemp00
    beq FloatToLine0EC0_at0
    bcc FloatToLine0EC0_at0
    rep #$20
    .a16
    sec
    lda OBJ_VY,x
    sbc #$0040
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts
FloatToLine0EC0_at0:
    lda <zTemp00
    sta OBJ_Y,x
    rep #$20
    .a16
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; (not converted, hardware) @original ClearBannerArea0ECC 74:DAA5
; WHAT IT DOES: ClearBannerArea093A's code in Stage 09's overlay: writes $400 zero words from VRAM $0C00.
; HOW: SelectVramWriteAddress, SelectVramData and a loop of ST1 and ST2.
; Entry: nothing. Exit: Y 0; X kept, N and Z from it.


; @original StartFrameByArgSet6_0F6B 70:B1DF
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 09's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_0F6B:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_0F6B_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_0F6B_at0:
    rts

; @original DeathPointStep0F6D 71:C2E4
; WHAT IT DOES: RichterDeathPointStep's code in secret stage 09's overlay: clears the stage's bit rows ($8009),
; steps zTemp08-09 on $40 and counts X down.
; HOW: JSR $8009, a 16-bit add of $40 to zTemp08-09 (A at exit is not the high byte any more: the caller reads Z from the DEX only), DEX.
; Entry: X the count. Exit: A the high byte, X one less, N and Z from it.
DeathPointStep0F6D:
.a8
.i8
    CALL StageVec8009_024D          ; the stage's vector at $8009 (every overlay jumps to ClearStageBitRowsFour)
    rep #$20
    .a16
    clc
    lda <zTemp08
    adc #$0040
    sta <zTemp08
    sep #$20
    .a8
    dex
    rts

; @original StartFrameByArgSet6_10CD 71:C4FD
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 0A's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_10CD:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_10CD_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_10CD_at0:
    rts

; @original StartFrameByArgSet6_13FD 71:C444
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 0C's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_13FD:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_13FD_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_13FD_at0:
    rts

; @original StartFrameByArgSet6_16CC 70:BD95
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in secret stage 0E's overlay: in state 0 loads the record, takes
; the frame the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_16CC:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_16CC_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_16CC_at0:
    rts

; @original FlungObjectWait18DB 70:B129
; WHAT IT DOES: FlungObjectWait's code in Stage 10's overlay: counts OBJ_WORK_E down and goes on a state at 0.
; HOW: DEC, INC.
; Entry: X the object. Exit: N and Z from the count or the state.
FlungObjectWait18DB:
.a8
.i8
    dec OBJ_WORK_E,x
    bne FlungObjectWait18DB_at0
    inc OBJ_STATE,x
FlungObjectWait18DB_at0:
    rts

; @original StartFrameByArgSet6_18DD 71:C271
; WHAT IT DOES: StartFrameByArgSet6_12DF's code in Stage 10's overlay: in state 0 loads the record, takes the frame
; the start argument names and sprite set 6.
; HOW: frame_by_arg_at.
; Entry: X the object. Exit: A the state (not 0), or 6 after the load.
StartFrameByArgSet6_18DD:
.a8
.i8
    lda OBJ_STATE,x
    bne StartFrameByArgSet6_18DD_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
StartFrameByArgSet6_18DD_at0:
    rts

