; objlists.s -- the objects' frame lists on native SNES addressing (ANALYSIS-NATIVE.md 2b): StepObjectFrames
; (spawn.s, 0047:18A) and the 36 stage-0 routines that call it (enemies_l8_st12, st13, st14, st24, stage_pickups and
; three unfiled handlers of sector 0259), hand-ported to 65816 for the SA-1 from the decompilation's assembly (the
; unfiled three from the original's decoded instructions). The list's address is a 24-bit SNES pointer in
; zTemp10-12 (the multiply's scratch byte zTemp12 is the bank: no caller holds anything there across the call), set
; from the list's SNES place at build time: PCE(bank, addr) for a constant, POINTER_TABLES' NP_/NPB_ for a table.
; Each routine is the original's step for step otherwise: the same game RAM written in the same order. Routines not
; yet ported by native.py's R_ names, under the bank state these run with (6A6B7071).
; The decompilation names some of these routines' branch targets after other overlays' labels at the same
; address (SwingAndPick, SoundReadCommand, RichterReadPad, OrbitStepBack, ...): the targets here are the addresses
; the original's branches go to (labels L_<address>).

.p816
.smart -

.include "native.inc"
.include "ram.inc"
.include "ovl.inc"

.export Native_StepObjectFrames, Native_VecStepObjectFrames, Native_StepObjectFrames_61AB
.export Native_LoadRecordThenStepListByKind, Native_LoadRecordSinkThenStepListByKind
.export Native_StateMachineWithSoundAndList, Native_SpinOutThenLeave, Native_StepListThenBurstAtFrame18
.export Native_HomeOnPointThenRingAndSound, Native_StepListThenStartChannel85, Native_StepListThenStopAnimation
.export Native_StepListB995ThenWait, Native_StepListThenStartType2D, Native_StepListThenClearAnimation
.export Native_StepListThenStartType2E, Native_StepListThenSoundAndStartChannel86, Native_SpiralOutWhileStepping
.export Native_StepListThenCountdownNextState, Native_StepListThenSound43AtZero, Native_SeekObject19ThenHitAndClear
.export Native_FallAlongListUntilGround, Native_StepListCCThenMoveOrClear, Native_StepListCBThenMoveOrClear
.export Native_FollowObject19ThenStepListByMode, Native_FollowObject19ThenLaunch, Native_StepListThenSpawnUntilHurt
.export Native_StepListSlowSideways, Native_LoadRecordFlashByNumberThenMoveOrClear
.export Native_LoadRecordRandomLiftThenMoveOrClear, Native_StepListMarksThenSound74AtC8
.export Native_SpinThenCountDownToState, Native_SpinThenCountDownToPhase80, Native_SpinThenCountPhaseDown
.export Native_SpinThenCountWordDown, Native_StageDropFly, Native_StageFlyerSlow
.export Native_loose_0259_329, Native_loose_0259_36D, Native_loose_0259_72C
.import NP_ListsB1F5, NPB_ListsB1F5, NP_ListsB250, NPB_ListsB250, NP_ListsBE3C, NPB_ListsBE3C
.import NP_ListsA3B9, NPB_ListsA3B9

; zTemp10-12 the list at (bank, addr): its SNES place.
.macro LIST bank, addr
    lda #^PCE(bank, addr)
    sta z:zTemp12
    lda #<PCE(bank, addr)
    sta z:zTemp10
    lda #>PCE(bank, addr)
    sta z:zTemp11
.endmacro

; zTemp10-12 the list from a POINTER_TABLES table by Y (the original's doubled index); X, Y kept.
.macro LIST_BY_Y name
    phx
    tyx
    lda f:.ident(.concat("NP_", name)),x
    sta z:zTemp10
    lda f:.ident(.concat("NP_", name))+1,x
    sta z:zTemp11
    lda f:.ident(.concat("NPB_", name)),x
    sta z:zTemp12
    plx
.endmacro

.segment "GAME"
.a8
.i8

; StepObjectFrames (0047:18A, spawn.c): one frame of the object's list (pairs of frames to hold, 0 ending it, and a
; graphic). Entry: X object, zTemp10-12 the list. Exit: changed, A $FF, C 1, N 1, Z 0, Y the graphic's index; held,
; A $FF, C 0, N 1, Z 0, Y kept; ended, A 0, C 0, N 0, Z 1, Y the pair's index. X and V kept.
Native_VecStepObjectFrames:
Native_StepObjectFrames:
    lda a:OBJ_ANIM_TIMER,x
    bne SOF_held
    lda a:OBJ_ANIM_STEP,x
    asl a
    tay
    lda [zTemp10],y
    bne SOF_next
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    clc
    lda #$00
    rts
SOF_next:
    sta a:OBJ_ANIM_TIMER,x
    iny
    lda [zTemp10],y
    sta a:OBJ_FRAME,x
Native_StepObjectFrames_61AB:            ; (joined from elsewhere: the step taken, the graphic stored)
    inc a:OBJ_ANIM_STEP,x
    dec a:OBJ_ANIM_TIMER,x
    sec
    lda #$FF
    rts
SOF_held:
    dec a:OBJ_ANIM_TIMER,x
    clc
    lda #$FF
    rts

; ---- enemies_l8_st12.s
Native_LoadRecordThenStepListByKind:        ; 025B:1BC
    lda a:OBJ_STATE,x
    bne L_B1C7
    jsr R_VecLoadObjectRecord__6A6B7071
    dec a:OBJ_X_HI,x
L_B1C7:
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda a:OBJ_WORK_D,x
    bne L_B1E8
    lda a:OBJ_STATE+16
    cmp #$04
    bcc L_B1E3
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_WORK_D,x
    bra L_B1E8
L_B1E3:
    tya
    clc
    adc #$04
    tay
L_B1E8:
    LIST_BY_Y "ListsB1F5"
    jmp Native_StepObjectFrames

Native_LoadRecordSinkThenStepListByKind:    ; 025B:229
    lda a:OBJ_STATE,x
    bne L_B231
    jsr R_VecLoadObjectRecord__6A6B7071
    dec a:OBJ_X_HI,x
L_B231:
    lda a:OBJ_FLING_WAIT+16
    clc
    adc a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,x
    lda a:OBJ_START_ARG,x
    asl a
    tay
    LIST_BY_Y "ListsB250"
    jmp Native_StepObjectFrames

Native_StateMachineWithSoundAndList:        ; 025B:266
    lda a:OBJ_STATE,x
    bne SMSL_at0
    jsr R_VecLoadObjectRecord__6A6B7071
    dec a:OBJ_X_HI,x
    rts
SMSL_at0:
    dec a
    bne SMSL_at1
    lda a:OBJ_STATE+16
    cmp #$03
    bne SMSL_at2
    lda a:OBJ_WORK_D,x
    bne SMSL_at3
    lda a:ScrollXLo+1
    and #$7F
    beq SMSL_at4
    bra SMSL_at5
SMSL_at2:
    cmp #$06
    beq SMSL_at6
    lda a:OBJ_WORK_D,x
    bne SMSL_at3
SMSL_at5:
    LIST $70, $B2FA
    jmp Native_StepObjectFrames
SMSL_at4:
    lda #$72
    jsr R_VecSoundCommand__6A6Bxxxx
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_WORK_D,x
SMSL_at3:
    LIST $70, $B2FF
    jsr Native_StepObjectFrames
    bne SMSL_at7
    stz a:OBJ_WORK_D,x
SMSL_at7:
    rts
SMSL_at1:
    dec a
    bne SMSL_at8
    dec a:OBJ_WORK_E,x
    bne SMSL_at7
    lda a:OBJ_SCROLL_BAND,x
    and #$F0
    ora #$05
    sta a:OBJ_SCROLL_BAND,x
    inc a:OBJ_STATE,x
    rts
SMSL_at6:
    lda #$1C
    sta a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
    lda #$0A
    sta a:OBJ_WORK_E,x
    rts
SMSL_at8:
    inc a:OBJ_Y_LO,x
    lda a:OBJ_X_LO,x
    bmi SMSL_at7
    lda a:OBJ_X_HI,x
    bpl SMSL_at7
    phx
    ldx #$05
    lda #$82
    jsr R_VecStartListChannelKind2__6A6Bxxxx
    plx
    jmp R_VecClearObject__6A6B6D6E

Native_SpinOutThenLeave:                    ; 025B:652
    stz z:zTemp00
    lda #$02
    sta z:zTemp01
    lda a:OBJ_WORK_G,x
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    jsr R_VecApplyVelocity__6A6B7071
    lda a:OBJ_WORK_G,x
    clc
    adc #$04
    sta a:OBJ_WORK_G,x
    LIST $70, $B6A4
    jsr Native_StepObjectFrames
    bne L_B6A3
    inc a:OBJ_STATE+16
    lda #$01
    sta a:OBJ_WORK_L,x
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    lda #$02
    sta a:OBJ_WORK_E
    lda #$02
    sta a:PlayerStartPose
    stz a:OBJ_WORK_F
    lda #$C0
    sta a:OBJ_WORK_G,x
    lda #$20
    sta a:OBJ_WORK_E,x
    lda #$01
    sta a:OBJ_WORK_I,x
    inc a:OBJ_STATE,x
L_B6A3:
    rts

Native_StepListThenBurstAtFrame18:          ; 025B:761
    LIST $70, $B79A
    jsr Native_StepObjectFrames
    beq SLBF_at0
    bcc SLBF_at1
    lda a:OBJ_FRAME,x
    cmp #$18
    bne SLBF_at1
    lda #$42
    jsr R_VecSoundCommand__6A6Bxxxx
    ldy #$50
    jsr R_VecClearObjectInY__6A6B6D6E
    lda #$29
    jsr R_VecStartObjectAtPlace__6A6B6D6E
SLBF_at1:
    rts
SLBF_at0:
    lda #$01
    sta a:OBJ_WORK_D,x
    lda #$80
    sta a:OBJ_WORK_E,x
    lda #$03
    sta a:OBJ_WORK_I,x
    inc a:OBJ_STATE,x
    rts

Native_HomeOnPointThenRingAndSound:         ; 025B:7F5
    LIST $70, $B6DA
    jsr Native_StepObjectFrames
    stz z:zTemp09
    lda #$E0
    sta z:zTemp08
    stz z:zTemp0B
    lda #$30
    sta z:zTemp0A
    jsr R_VecAngleToPoint__6A6B7071
    pha
    stz z:zTemp00
    lda #$01
    sta z:zTemp01
    pla
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    jsr R_VecApplyVelocity__6A6B7071
    lda a:OBJ_X_HI,x
    ora a:OBJ_Y_HI,x
    bne HOPR_at0
    lda a:OBJ_X_LO,x
    sec
    sbc #$E0
    clc
    adc #$04
    cmp #$08
    bcs HOPR_at0
    lda a:OBJ_Y_LO,x
    sec
    sbc #$30
    clc
    adc #$04
    cmp #$08
    bcs HOPR_at0
    lda #$73
    jsr R_VecSoundCommand__6A6Bxxxx
    lda #$04
    sta a:OBJ_WORK_I,x
    lda #$B0
    sta a:OBJ_WORK_E,x
    phx
    lda #$83
    ldx #$05
    jsr R_VecStartListChannelKind2__6A6Bxxxx
    plx
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$0B
    sta a:OBJ_STATE,x
    lda #$02
    sta a:OBJ_SUBSTATE,x
HOPR_at0:
    rts

; ---- enemies_l8_st13.s
Native_StepListThenStartChannel85:          ; 025C:131
    LIST $70, $B6DA
    jsr Native_StepObjectFrames
    dec a:OBJ_WORK_E,x
    bne SLC85_at0
    phx
    lda #$85
    ldx #$05
    jsr R_VecStartListChannelKind2__6A6Bxxxx
    plx
    lda #$05
    sta a:OBJ_WORK_I,x
    lda #$7B
    sta a:OBJ_WORK_E,x
    lda #$2F
    sta a:OBJ_SPRITE_SET+87,x
    inc a:OBJ_SUBSTATE,x
SLC85_at0:
    rts

Native_StepListThenStopAnimation:           ; 025C:15D
    LIST $70, $B6DA
    jsr Native_StepObjectFrames
    dec a:OBJ_WORK_E,x
    bne SLSA_at0
    stz a:OBJ_WORK_I,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
SLSA_at0:
    rts

Native_StepListB995ThenWait:                ; 025C:17A
    LIST $70, $B995
    jsr Native_StepObjectFrames
    bne SLB9_at0
    lda #$06
    sta a:OBJ_WORK_I,x
    lda #$3A
    sta a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
SLB9_at0:
    rts

Native_StepListThenStartType2D:             ; 025C:19C
    LIST $70, $B6DA
    jsr Native_StepObjectFrames
    dec a:OBJ_WORK_E,x
    bne SL2D_at0
    ldy #$50
    jsr R_VecClearObjectInY__6A6B6D6E
    lda #$2D
    jsr R_VecStartObjectAtPlace__6A6B6D6E
    lda #$07
    sta a:OBJ_WORK_I,x
    lda #$83
    sta a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
SL2D_at0:
    rts

Native_StepListThenClearAnimation:          ; 025C:1C4
    LIST $70, $B6DA
    jsr Native_StepObjectFrames
    dec a:OBJ_WORK_E,x
    bne SLCA_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_WORK_I,x
    inc a:OBJ_SUBSTATE,x
SLCA_at0:
    rts

Native_StepListThenStartType2E:             ; 025C:1E1
    LIST $70, $BA0E
    jsr Native_StepObjectFrames
    bne L_BA0D
    stz a:OBJ_WORK_K,x
    lda #$08
    sta a:OBJ_WORK_I,x
    lda #$01
    sta a:OBJ_WORK_D,x
    lda #$80
    sta a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
    ldy #$30
    jsr R_VecClearObjectInY__6A6B6D6E
    lda #$2E
    jsr R_VecStartObjectAtPlace__6A6B6D6E
L_BA0D:
    rts

Native_StepListThenSoundAndStartChannel86:  ; 025C:215
    LIST $70, $B6DA
    jsr Native_StepObjectFrames
    lda a:OBJ_WORK_E,x
    sec
    sbc #$01
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    sbc #$00
    sta a:OBJ_WORK_D,x
    ora a:OBJ_WORK_E,x
    bne SLC86_at0
    phx
    lda #$86
    ldx #$05
    jsr R_VecStartListChannelKind2__6A6Bxxxx
    plx
    lda #$76
    jsr R_VecSoundCommand__6A6Bxxxx
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_WORK_G,x
    lda #$02
    sta a:OBJ_WORK_O,x
    stz a:OBJ_WORK_P,x
    stz a:OBJ_WORK_I,x
    inc a:OBJ_SUBSTATE,x
SLC86_at0:
    rts

Native_SpiralOutWhileStepping:              ; 025C:25C
    LIST $70, $BA9A
    jsr Native_StepObjectFrames
    lda a:OBJ_WORK_P,x
    sta z:zTemp00
    lda a:OBJ_WORK_O,x
    sta z:zTemp01
    lda a:OBJ_WORK_G,x
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    jsr R_VecApplyVelocity__6A6B7071
    lda a:OBJ_WORK_P,x
    sec
    sbc #$01
    sta a:OBJ_WORK_P,x
    lda a:OBJ_WORK_O,x
    sbc #$00
    sta a:OBJ_WORK_O,x
    lda a:OBJ_WORK_G,x
    clc
    adc #$04
    sta a:OBJ_WORK_G,x
    bcc SOWS_at0
    inc a:OBJ_SUBSTATE,x
SOWS_at0:
    rts

Native_StepListThenCountdownNextState:      ; 025C:348
    LIST $70, $BB69
    jsr Native_StepObjectFrames
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    jsr R_VecApplyVelocity__6A6B7071
    dec a:OBJ_WORK_E,x
    bne SLCN_at0
    lda #$40
    sta a:OBJ_WORK_E,x
    inc a:OBJ_STATE,x
SLCN_at0:
    rts

Native_StepListThenSound43AtZero:           ; 025C:376
    LIST $70, $BB69
    jsr Native_StepObjectFrames
    dec a:OBJ_WORK_E,x
    bne SL43_at0
    lda #$43
    jsr R_VecSoundCommand__6A6Bxxxx
    inc a:OBJ_STATE,x
SL43_at0:
    rts

Native_SeekObject19ThenHitAndClear:         ; 025C:38F
    LIST $70, $BB69
    jsr Native_StepObjectFrames
    stz z:zTemp09
    lda a:OBJ_X_LO+25
    sta z:zTemp08
    stz z:zTemp0B
    lda a:OBJ_Y_LO+25
    sta z:zTemp0A
    jsr R_VecAngleToPoint__6A6B7071
    pha
    lda #$80
    sta z:zTemp00
    lda #$02
    sta z:zTemp01
    pla
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    jsr R_VecApplyVelocity__6A6B7071
    jsr R_NearObject19__6A6B7071
    bcc SO19_at0
    lda #$07
    sta a:OBJ_STATE+25
    lda #$02
    sta a:OBJ_FALL_HI+25
    lda #$01
    sta a:OBJ_FRAME+24
    stz a:OBJ_ANIM_STEP+24
    stz a:OBJ_ANIM_TIMER+24
    jsr R_VecNextRandom__6A6B7071
    and #$03
    tay
    phx
    tyx
    lda f:0+PCE($70, $BBE5),x      ; SeekObject19ThenHitAndClearTables
    plx
    sta a:OBJ_DISSOLVE_CLOCK_J+25
    jsr R_VecClearObject__6A6B6D6E
SO19_at0:
    rts

Native_FallAlongListUntilGround:            ; 025C:461
    LIST $70, $BC98
    jsr Native_StepObjectFrames
    jsr R_VecApplyGravityUnlimited__6A6B7071
    jsr R_VecApplyVelocityY__6A6B6D6E
    lda a:OBJ_Y_LO,x
    cmp #$B8
    bcc FALG_at0
    lda #$03
    sta a:OBJ_SPRITE_SET,x
    stz a:OBJ_FRAME,x
    lda #$FC
    sta a:OBJ_VX_HI,x
    lda #$FE
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
FALG_at0:
    rts

Native_StepListCCThenMoveOrClear:           ; 025C:4B9
    LIST $70, $BCCC
    jsr Native_StepObjectFrames
    bne SLCC_at0
    jmp R_VecClearObject__6A6B6D6E
SLCC_at0:
    jmp R_VecApplyVelocity__6A6B7071

Native_StepListCBThenMoveOrClear:           ; 025C:5B8
    LIST $70, $BDCB
    jsr Native_StepObjectFrames
    bne SLCB_at0
    jmp R_VecClearObject__6A6B6D6E
SLCB_at0:
    jmp R_VecApplyVelocity__6A6B7071

Native_FollowObject19ThenStepListByMode:    ; 025C:5F8
    lda a:OBJ_STATE,x
    bne FO19M_at0
    jmp R_VecLoadObjectRecord__6A6B7071
FO19M_at0:
    ldy #$19
    jsr R_VecCopyObjectPlaceBack__6A6B7071
    lda a:OBJ_FALL_HI+25
    cmp a:OBJ_WORK_D,x
    beq FO19M_at1
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
FO19M_at1:
    sta a:OBJ_WORK_D,x
    ldy a:OBJ_FALL_HI+25
    phx
    tyx
    lda f:0+PCE($70, $BE33),x      ; FollowObject19ThenStepListByModeFrames
    plx
    ora #$00                    ; (N and Z from the byte, as the original's LDA gives them)
    bmi FO19M_at2
    sta a:OBJ_FRAME,x
    rts
FO19M_at2:
    and #$0F
    asl a
    tay
    LIST_BY_Y "ListsBE3C"
    jmp Native_StepObjectFrames

Native_FollowObject19ThenLaunch:            ; 025C:6EE
    ldy #$19
    jsr R_VecCopyObjectPlaceBack__6A6B7071
    LIST $70, $BF16
    jsr Native_StepObjectFrames
    bne FO19L_at0
    lda #$00
    sta z:zTemp00
    lda #$04
    sta z:zTemp01
    lda #$68
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    inc a:OBJ_STATE,x
FO19L_at0:
    rts

Native_StepListThenSpawnUntilHurt:          ; 025C:757
    LIST $70, $BF8E
    jsr Native_StepObjectFrames
    jsr R_VecApplyVelocity__6A6B7071
    jsr R_SpawnType30EveryFourthFrame__6A6B7071
    lda a:OBJ_HIT_STATUS,x
    and #$80
    beq SLSH_at0
    lda #$00
    sta a:OBJ_VX_HI,x
    lda #$C0
    sta a:OBJ_VX_LO,x
    lda #$FD
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_STATE,x
SLSH_at0:
    rts

Native_StepListSlowSideways:                ; 025C:7A8
    LIST $70, $BFDC
    jsr Native_StepObjectFrames
    lda a:OBJ_VX_LO,x
    sec
    sbc #$08
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    sbc #$00
    sta a:OBJ_VX_HI,x
    lda a:OBJ_VY_LO,x
    clc
    adc #$20
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr R_VecApplyVelocity__6A6B7071
    jsr R_SpawnType2FAtWaveMarks__6A6B7071
    rts

; ---- enemies_l8_st14.s (the lists in bank $71, its window at $C000)
Native_LoadRecordFlashByNumberThenMoveOrClear:  ; 025D:040
    lda a:OBJ_STATE,x
    bne LRFN_at0
    jsr R_VecLoadObjectRecord__6A6B7071
    lda #$FE
    sta a:OBJ_VY_HI,x
    lda #$80
    sta a:OBJ_VY_LO,x
    lda #$FC
    sta a:OBJ_VX_HI,x
    ldy a:OBJ_WORK_D,x
    phx
    tyx
    lda f:0+PCE($71, $C061),x      ; LoadRecordFlashByNumberThenMoveOrClearSpriteAttrs
    plx
    ora #$00                    ; (N and Z from the byte)
    sta a:OBJ_SPRITE_ATTR,x
    rts
LRFN_at0:
    LIST $71, $C076
    jsr Native_StepObjectFrames
    bne LRFN_at1
    jmp R_VecClearObject__6A6B6D6E
LRFN_at1:
    jmp R_VecApplyVelocity__6A6B7071

Native_LoadRecordRandomLiftThenMoveOrClear: ; 025D:0C0
    lda a:OBJ_STATE,x
    bne LRRL_at0
    jsr R_VecLoadObjectRecord__6A6B7071
    jsr R_VecNextRandom__6A6B7071
    and #$1F
    sec
    sbc #$10
    sta a:OBJ_VY_HI,x
    lda #$18
    sta a:OBJ_VX_HI,x
    jsr R_VecApplyVelocity__6A6B7071
    lda #$00
    sta z:zTemp00
    lda #$01
    sta z:zTemp01
    lda #$68
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    rts
LRRL_at0:
    LIST $71, $C0FC
    jsr Native_StepObjectFrames
    bne LRRL_at1
    jmp R_VecClearObject__6A6B6D6E
LRRL_at1:
    jmp R_VecApplyVelocity__6A6B7071

; ---- enemies_l8_st24.s
Native_StepListMarksThenSound74AtC8:        ; 025B:5E9
    LIST $70, $B612
    jsr Native_StepObjectFrames
    jsr R_VecApplyVelocity__6A6B7071
    jsr R_StartScriptAtTimerMarks__6A6B7071
    lda a:OBJ_X_LO,x
    cmp #$C8
    bcc L_B611
    bne L_B611
    lda #$74
    jsr R_VecSoundCommand__6A6Bxxxx
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_STATE,x
L_B611:
    rts

Native_SpinThenCountDownToState:            ; 025B:6B1
    LIST $70, $B6DA
    jsr Native_StepObjectFrames
    lda #$02
    sta a:OBJ_WORK_E
    stz a:OBJ_WORK_F
    jsr R_SpinOnCircle__6A6B7071
    dec a:OBJ_WORK_E,x
    bne STCS_at0
    lda #$40
    sta a:OBJ_WORK_E,x
    lda #$02
    sta a:OBJ_WORK_I,x
    inc a:OBJ_STATE,x
STCS_at0:
    rts

Native_SpinThenCountDownToPhase80:          ; 025B:718
    LIST $70, $B6DA
    jsr Native_StepObjectFrames
    lda #$02
    sta a:OBJ_WORK_E
    stz a:OBJ_WORK_F
    jsr R_SpinOnCircle__6A6B7071
    dec a:OBJ_WORK_E,x
    bne L_B73B
    lda #$80
    sta a:OBJ_WORK_J,x
    inc a:OBJ_STATE,x
L_B73B:
    rts

Native_SpinThenCountPhaseDown:              ; 025B:73C
    LIST $70, $B6DA
    jsr Native_StepObjectFrames
    jsr R_SpinOnCircle__6A6B7071
    lda #$02
    sta a:OBJ_WORK_I,x
    dec a:OBJ_WORK_J,x
    bne L_B760
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_WORK_I,x
    inc a:OBJ_STATE,x
L_B760:
    rts

Native_SpinThenCountWordDown:               ; 025B:7C7
    LIST $70, $B6DA
    jsr Native_StepObjectFrames
    jsr R_SpinOnCircle__6A6B7071
    lda a:OBJ_WORK_E,x
    sec
    sbc #$01
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    sbc #$00
    sta a:OBJ_WORK_D,x
    ora a:OBJ_WORK_E,x
    bne STCW_at0
    stz a:OBJ_HITBOX_ON,x
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
STCW_at0:
    rts

; ---- stage_pickups.s
Native_StageDropFly:                        ; 025C:0D8
    LIST $70, $B921
    jsr Native_StepObjectFrames
    jsr R_VecApplyVelocityX__6A6B6D6E
    jsr R_StageObjectRiseToTop__6A6B7071
    lda a:OBJ_VX_LO,x
    sec
    sbc #$18
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    sbc #$00
    sta a:OBJ_VX_HI,x
    bpl SDF_at0
    lda a:OBJ_X_HI,x
    bne SDF_at0
    lda a:OBJ_X_LO,x
    cmp #$E0
    bcs SDF_at0
    lda #$73
    jsr R_VecSoundCommand__6A6Bxxxx
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$04
    sta a:OBJ_FLY_PHASE,x
    lda #$B0
    sta a:OBJ_FLYER_WAIT,x
    inc a:OBJ_SUBSTATE,x
SDF_at0:
    rts

Native_StageFlyerSlow:                      ; 025C:4FD
    LIST $70, $BB69
    jsr Native_StepObjectFrames
    lda a:OBJ_VX_LO,x
    sec
    sbc #$30
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    sbc #$00
    sta a:OBJ_VX_HI,x
    jmp R_VecApplyVelocity__6A6B7071

; ---- sector 0259's unfiled handlers (by DispatchByKind0259), from the original's decoded instructions
Native_loose_0259_329:                      ; 0259:329 (70:A329)
    lda a:OBJ_STATE,x
    bne L_A337
    jsr R_VecLoadObjectRecord__6A6B7071
    lda #$01
    sta a:OBJ_FRAME,x
    rts
L_A337:
    LIST $70, $A365
    jsr Native_StepObjectFrames
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc L_A364
    jsr R_VecRecordObjectEvent__6A6B7071
    lda a:OBJ_START_ARG,x
    sta a:OBJ_KIND,x
    lda #$10
    sta a:OBJ_INVULN_TIMER,x
    stz a:OBJ_STATE,x
    jsr R_VecFindFreeSlotFrom50__6A6B7071
    bcc L_A364
    lda #$9B
    jmp R_VecStartObjectAtPlace__6A6B6D6E
L_A364:
    rts

Native_loose_0259_36D:                      ; 0259:36D (70:A36D)
    lda a:OBJ_STATE,x
    bne L_A390
    jsr R_VecLoadObjectRecord__6A6B7071
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda a:OBJ_KIND,x
    sec
    sbc #$9B
    asl a
    tay
    phx
    tyx
    lda f:0+PCE($70, $A3B2),x      ; the Y speeds by kind (low byte first in the table)
    plx
    sta a:OBJ_VY_HI,x
    phx
    tyx
    lda f:0+PCE($70, $A3B1),x
    plx
    ora #$00                    ; (N and Z from the byte, as the original's LDA gives them)
    sta a:OBJ_VY_LO,x
    rts
L_A390:
    jsr R_VecApplyVelocityY__6A6B6D6E
    stz a:OBJ_SPRITE_ATTR,x
    lda a:OBJ_KIND,x
    sec
    sbc #$9B
    asl a
    tay
    LIST_BY_Y "ListsA3B9"
    jsr Native_StepObjectFrames
    bne L_A3B0
    jmp R_VecClearObject__6A6B6D6E
L_A3B0:
    rts

Native_loose_0259_72C:                      ; 0259:72C (70:A72C)
    lda a:OBJ_KIND,x
    cmp #$88
    bne L_A744
    LIST $70, $A745
    jsr Native_StepObjectFrames
    lda a:OBJ_FRAME,x
    sta a:OBJ_WORK_E,x          ; ($3510)
L_A744:
    rts
