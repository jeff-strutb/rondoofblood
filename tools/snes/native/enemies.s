; enemies.s -- set B (ANALYSIS-NATIVE.md: objects and enemies), stage 0's enemy routines that read and write only
; game RAM, hand-ported to 65816 for the SA-1 from the decompilation's assembly (asm/rondo/object/enemies_*.s). Each
; is the original's step for step: the same game RAM in the same order, the same exit registers. Routines not yet
; ported by native.py's R_ names under the banks these run with. A branch the decompilation names after another
; overlay's label at the same address goes where the original's goes (L_<address>).

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_MoveXUntilPastLeftEdge, Native_CountDownThenClearAndAdvanceSlot10
.export Native_SoundWhenHurtInStatesOneToThree, Native_LoadRecordAimAtPlayer, Native_NearObject19
.export Native_StartRiseAndSpawnRing, Native_SpawnRingOfSeven, Native_FallThenTurnAtTimerEnd
.export Native_StartScriptByWaveBit, Native_LoadRecordWithSound1C, Native_SpawnType30EveryFourthFrame

.export Native_LoadRecordOrCapPlayerX, Native_StartAtX120OrApplyVelocity, Native_SetBossFixedFields, Native_StartBossWhenStageC0OrLoad
.export Native_CountdownThenNextState, Native_SetTimerThenNextState, Native_SpawnPiece21Mask1F, Native_SpawnPiece21UnlessMasked
.export Native_CountdownThenSpawnPieces, Native_HoldScrollStepThenNextState, Native_CountdownThenStartScript80, Native_LoadRecordAtPlayerPlace
.export Native_LoadRecordThenSinkByF3520, Native_DriftRecordThenMoveWithJitter, Native_SwingByCosineFromState0B, Native_PushPlayerWhenFlagged
.export Native_HitSoundThenSpawnPieces, Native_EnterState0BWhenFlagged, Native_StartPieceAtTopLeft, Native_CountDownThenStartScripts
.export Native_CountDownWithSound77, Native_SpinOnCircle, Native_StartChannel81OnceThenStepScrollTable, Native_NextStateThenStepScrollTable
.export Native_StageScrollTableVector, Native_StageGateWaitRoom, Native_StageGateAdvance, Native_StageObjectRemove
.export Native_StageObjectBecomeScore, Native_StageFlashStart, Native_StagePickupPotion, Native_StagePickupExtraLife
.export Native_StageFlashEnd, Native_StageDropStart, Native_StageDropPickup, Native_StageObjectRiseToTop

.export Native_StagePickupExtraLife_A6EC
.export Native_CountDownThenStand, Native_RichterStateDoubled, Native_RichterFlagsAgainstFour, Native_ClearObjectIfOffRange
.export Native_MoveObjectUpBySigned, Native_NegateVelocityXIfFacingLeft, Native_ClearObjectInYAndCopyPlace, Native_EmptyHandler823B
.segment "GAME"
.a8
.i8

; ---- enemies_l8_st13.s (025C)
Native_MoveXUntilPastLeftEdge:              ; 025C:2A7 (the decompilation's RichterFloorOddScreen: its RTS, $BABC)
    jsr R_VecApplyVelocityX__6A6B6D6E
    lda a:OBJ_X_HI,x
    beq L_BABC
    lda a:OBJ_X_LO,x
    bpl L_BABC
    lda #$20
    sta a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
L_BABC:
    rts

Native_CountDownThenClearAndAdvanceSlot10:  ; 025C:2BD
    dec a:OBJ_WORK_E,x
    bne CDCA_at0
    inc a:OBJ_STATE+16
    jsr R_VecClearObject__6A6B6D6E
CDCA_at0:
    rts

Native_SoundWhenHurtInStatesOneToThree:     ; 025C:2EA
    lda a:OBJ_STATE,x
    beq SWH_at0
    cmp #$04
    bcs SWH_at0
    lda a:OBJ_WORK_F,x
    cmp #$01
    beq SWH_at1
    cmp #$02
    beq SWH_at2
    lda a:OBJ_HIT_STATUS,x
    and #$80
    beq SWH_at0
SWH_at1:
    lda #$43
    jsr R_VecSoundCommand__6A6Bxxxx
    lda #$04
    sta a:OBJ_STATE,x
SWH_at0:
    rts
SWH_at2:
    lda #$43
    jsr R_VecSoundCommand__6A6Bxxxx
    lda #$05
    sta a:OBJ_STATE,x
    rts

Native_LoadRecordAimAtPlayer:               ; 025C:31B
    jsr R_VecLoadObjectRecord__6A6B7071
    lda #$E0
    sta a:OBJ_VX_HI,x
    jsr R_VecApplyVelocityX__6A6B6D6E
    stz z:zTemp08
    stz z:zTemp09
    lda #$F0
    sta z:zTemp0A
    lda #$FF
    sta z:zTemp0B
    jsr R_VecAngleToPlayerOffset__6A6B7071
    pha
    lda #$80
    sta z:zTemp00
    lda #$02
    sta z:zTemp01
    pla
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    lda #$40
    sta a:OBJ_WORK_E,x
    rts

Native_NearObject19:                        ; 025C:3E9: C set within 8 of object $19 both ways
    lda a:OBJ_X_LO,x
    sec
    sbc a:OBJ_X_LO+25
    bcs NO19_at0
    eor #$FF
    inc a
NO19_at0:
    cmp #$08
    bcs NO19_at1
    lda a:OBJ_Y_LO,x
    sec
    sbc a:OBJ_Y_LO+25
    bcs NO19_at2
    eor #$FF
    inc a
NO19_at2:
    cmp #$08
    bcs NO19_at1
    sec
    rts
NO19_at1:
    clc
    rts

Native_StartRiseAndSpawnRing:               ; 025C:425
    jsr Native_SpawnRingOfSeven
    lda #$01
    sta a:OBJ_KNOCK_FORWARD+25
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    lda #$FC
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    inc a:OBJ_SUBSTATE,x
    rts

Native_SpawnRingOfSeven:                    ; 025C:448: objects $2A in slots $20-$26, each its place in the ring
    stz z:zTemp00
    ldy #$20
SRS_at0:
    jsr R_VecClearObjectInY__6A6B6D6E
    lda #$2A
    jsr R_VecStartObjectAtPlace__6A6B6D6E
    lda z:zTemp00
    sta a:OBJ_WORK_D,y
    inc z:zTemp00
    iny
    cpy #$27
    bcc SRS_at0
    rts

Native_FallThenTurnAtTimerEnd:              ; 025C:58E
    jsr R_VecApplyGravityUnlimited__6A6B7071
    jsr R_VecApplyVelocity__6A6B7071
    dec a:OBJ_WORK_E,x
    bne FTT_at0
    lda #$03
    sta a:OBJ_SPRITE_SET,x
    stz a:OBJ_FRAME,x
    lda #$FC
    sta a:OBJ_VX_HI,x
    lda #$FF
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_STATE,x
FTT_at0:
    rts

Native_StartScriptByWaveBit:                ; 025C:6D6: script $8F or $90 by the wave counter's bit 0, on slot 4
    phx
    lda z:zWaveCounter
    and #$01
    clc
    adc #$8F
    ldx #$04
    jsr R_VecStartScriptSlotKind1__6A6Bxxxx
    plx
    rts

Native_LoadRecordWithSound1C:               ; 025C:6E5
    jsr R_VecLoadObjectRecord__6A6B7071
    lda #$1C
    jsr R_VecSoundCommand__6A6Bxxxx
    rts

Native_SpawnType30EveryFourthFrame:         ; 025C:797
    lda z:zWaveCounter
    and #$03
    bne ST30_at0
    jsr R_VecFindFreeSlotFrom20__6A6B7071
    bcc ST30_at0
    lda #$30
    jsr R_VecStartObjectAtPlace__6A6B6D6E
ST30_at0:
    rts

; ---- enemies_l8_st11.s (025A: stage 0's boss and its pieces)
Native_LoadRecordOrCapPlayerX:              ; 025A:6BA
    lda a:OBJ_STATE,x
    bne LRCP_at0
    jmp R_VecLoadObjectRecord__6A6B7071
LRCP_at0:
    lda a:OBJ_X_LO
    cmp #$C0
    bcc LRCP_at1
    lda #$BF
    sta a:OBJ_X_LO
LRCP_at1:
    rts
Native_StartAtX120OrApplyVelocity:          ; 025A:6CF
    lda a:OBJ_STATE,x
    beq SX12_at0
    jmp R_VecApplyVelocity__6A6B7071
SX12_at0:
    jsr R_VecLoadObjectRecord__6A6B7071
    lda #$6F
    sta a:OBJ_FRAME,x
    lda #$01
    sta a:OBJ_X_HI,x
    lda #$20
    sta a:OBJ_X_LO,x
    stz a:OBJ_Y_HI,x
    lda #$38
    sta a:OBJ_Y_LO,x
    lda #$FF
    sta a:OBJ_VX_HI,x
    lda #$E0
    sta a:OBJ_VX_LO,x
    rts
Native_SetBossFixedFields:                  ; 025A:722
    lda #$10
    sta a:OBJ_WORK_E
    stz a:OBJ_FRAME
    lda #$40
    sta a:OBJ_WORK_F
    rts
Native_StartBossWhenStageC0OrLoad:          ; 025A:730
    jsr Native_SetBossFixedFields
    lda z:zStageRequested
    cmp #$C0
    bne SBC0_at0
    phx
    ldx #$00                    ; CLX
    lda #$84
    jsr R_VecStartListChannelKind2__6A6Bxxxx
    ldx #$05
    lda #$8E
    jsr R_VecStartScriptSlotKind1__6A6Bxxxx
    jsr R_VecClearEnemySlots__6A6B6D6E
    stz a:OBJ_FRAME+86
    stz a:OBJ_FRAME+87
    ldx #$00                    ; CLX
SBC0_at1:
    jsr R_VecFindFreeSlotFrom30__6A6B6D6E
    lda #$2B
    jsr R_VecStartObjectAtPlace__6A6B6D6E
    txa
    sta a:OBJ_START_ARG,y
    inx
    cpx #$05
    bne SBC0_at1
    plx
    inc a:ScrollXHi+1
    jsr R_VecCdPlayAgain__6A6B7071
    rts
SBC0_at0:
    jsr R_VecLoadObjectRecord__6A6B7071
    lda #$80
    sta a:OBJ_WORK_D,x
    inc a:ScrollXHi+1
    rts
Native_CountdownThenNextState:              ; 025A:776, on into SetTimerThenNextState
    jsr Native_SetBossFixedFields
    dec a:OBJ_WORK_D,x
    bne Native_SpawnPiece21Mask1F
    lda #$00                    ; CLA (the flags: the INC after the store sets them)
Native_SetTimerThenNextState:               ; 025A:77F
    sta a:OBJ_WORK_D,x
    inc a:OBJ_STATE,x
    rts
Native_SpawnPiece21Mask1F:                  ; 025A:786, on into SpawnPiece21UnlessMasked
    lda #$1F
Native_SpawnPiece21UnlessMasked:            ; 025A:788
    and a:ScrollXLo+5
    bne HSS_rts
    jsr R_VecFindFreeSlotFrom30__6A6B6D6E
    lda #$21
    jmp R_VecStartObjectAtPlace__6A6B6D6E
Native_CountdownThenSpawnPieces:            ; 025A:795
    jsr Native_SetBossFixedFields
    dec a:OBJ_WORK_D,x
    bne CTSP_at0
    bra Native_SetTimerThenNextState
CTSP_at0:
    lda #$7F
    jsr Native_SpawnPiece21UnlessMasked
    lda a:ScrollXLo+5
    and #$7F
    cmp #$40
    bne HSS_rts
    jsr R_VecNextRandom__6A6B7071
    and #$03
    bne HSS_rts
    jsr R_VecFindFreeSlotFrom30__6A6B6D6E
    lda #$21
    jsr R_VecStartObjectAtPlace__6A6B6D6E
    lda #$01
    sta a:OBJ_START_ARG,y
    rts
Native_HoldScrollStepThenNextState:         ; 025A:7C1
    jsr Native_SetBossFixedFields
    jsr R_StepVerticalScrollTable__6A6B7071
    stz a:ScrollStepXHi+1
    lda a:ScrollXHi+1
    inc a
    bne HSS_at0
    lda a:ScrollXLo+1
    cmp #$80
    beq Native_SetTimerThenNextState
HSS_at0:
    dec a:ScrollStepXHi+1
    dec a:ScrollStepXHi+1
HSS_rts:                                    ; (HoldScrollStepThenNextState_scroll)
    rts

; ---- enemies_l8_st12.s (025B)
Native_CountdownThenStartScript80:          ; 025B:068
    lda #$10
    sta a:OBJ_WORK_E
    lda #$02
    sta a:PlayerStartPose
    stz a:OBJ_WORK_F
    stz a:OBJ_FRAME
    stz a:ScrollXLo+1
    lda #$01
    sta a:ScrollXHi+1
    dec a:OBJ_WORK_D,x
    beq CTS80_at0
    lda a:OBJ_WORK_D,x
    cmp #$3F
    bne CTS80_at1
    phx
    lda #$80
    ldx #$05
    jsr R_VecStartScriptSlotKind2__6A6B7071
    plx
CTS80_at1:
    rts
CTS80_at0:
    lda #$03
    sta z:zSubStep
    lda #$83
    sta z:zField8C
    rts
Native_LoadRecordAtPlayerPlace:             ; 025B:182
    lda a:OBJ_STATE,x
    bne LRAP_at0
    jsr R_VecLoadObjectRecord__6A6B7071
    lda a:OBJ_X_LO
    sta a:OBJ_X_LO,x
    lda a:OBJ_Y_LO
    sta a:OBJ_Y_LO,x
    lda a:OBJ_SCROLL_BAND,x
    and #$F0
    ora #$01
    sta a:OBJ_SCROLL_BAND,x
LRAP_at0:
    rts
Native_LoadRecordThenSinkByF3520:           ; 025B:1A1 (the decompilation's JumpByStateTable072B1B1: $B1B1)
    lda a:OBJ_STATE,x
    bne L_B1B1
    jsr R_VecLoadObjectRecord__6A6B7071
    lda #$06
    sta a:OBJ_FRAME,x
    dec a:OBJ_X_HI,x
L_B1B1:
    lda a:OBJ_FLING_WAIT+16
    clc
    adc a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,x
    rts
Native_DriftRecordThenMoveWithJitter:       ; 025B:308 (the decompilation's StartOnFirstState: $B31B)
    lda a:OBJ_STATE,x
    bne L_B31B
    jsr R_VecLoadObjectRecord__6A6B7071
    lda #$E8
    sta a:OBJ_VX_HI,x
    lda #$0C
    sta a:OBJ_VY_HI,x
    rts
L_B31B:
    lda a:OBJ_STATE+16
    cmp #$04
    bcc DRMJ_at0
    lda a:OBJ_START_ARG,x
    bne DRMJ_at0
    lda a:OBJ_WORK_D,x
    bne DRMJ_at1
    inc a:OBJ_WORK_D,x
    lda #$1D
    sta a:OBJ_FRAME,x
    rts
DRMJ_at1:
    jsr R_VecApplyVelocity__6A6B7071
    lda a:OBJ_X_LO,x
    bpl DRMJ_at2
    lda a:OBJ_X_HI,x
    bpl DRMJ_at2
    inc a:OBJ_X_HI,x
    jsr R_VecNextRandom__6A6B7071
    and #$0F
    clc
    adc a:OBJ_X_LO,x
    sta a:OBJ_X_LO,x
DRMJ_at2:
    lda a:OBJ_Y_LO,x
    bmi DRMJ_at0
    lda a:OBJ_Y_HI,x
    beq DRMJ_at0
    dec a:OBJ_Y_HI,x
    jsr R_VecNextRandom__6A6B7071
    and #$0F
    sta z:zTemp00
    lda a:OBJ_Y_LO,x
    sec
    sbc z:zTemp00
    sta a:OBJ_Y_LO,x
DRMJ_at0:
    rts
Native_SwingByCosineFromState0B:            ; 025B:487
    lda a:OBJ_STATE,x
    cmp #$0B
    bcc SBC_at0
    lda #$40
    sta z:zTemp00
    lda #$00
    sta z:zTemp01
    lda a:OBJ_WORK_H,x
    jsr R_VecScaleByCosine__6A6B6D6E
    lda z:zProduct2
    sta a:OBJ_VY_HI,x
    lda z:zProduct1
    sta a:OBJ_VY_LO,x
    jsr R_VecApplyVelocityY__6A6B6D6E
    lda a:OBJ_WORK_H,x
    clc
    adc #$02
    sta a:OBJ_WORK_H,x
SBC_at0:
    rts
Native_PushPlayerWhenFlagged:               ; 025B:4ED
    lda a:OBJ_WORK_L,x
    beq PPWF_at0
    lda #$10
    sta z:zPlayerPush
    lda #$FF
    sta z:zPushXHi
    lda #$60
    sta z:zPushXLo
PPWF_at0:
    rts
Native_HitSoundThenSpawnPieces:             ; 025B:4FF
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bne HSSP_at0
    lda #$75
    jsr R_VecSoundCommand__6A6Bxxxx
    lda #$10
    sta a:OBJ_WORK_N,x
HSSP_at0:
    lda a:OBJ_WORK_N,x
    beq HSSP_at1
    dec a:OBJ_WORK_N,x
    lda z:zWaveCounter
    and #$07
    bne HSSP_at1
    jsr R_VecFindFreeSlotFrom20__6A6B7071
    bcc HSSP_at1
    lda #$2F
    jsr R_VecStartObjectAtPlace__6A6B6D6E
    lda #$01
    sta a:OBJ_WORK_D,y
HSSP_at1:
    rts
Native_EnterState0BWhenFlagged:             ; 025B:52E
    lda a:OBJ_HIT_STATUS,x
    and #$80
    beq ES0B_at0
    lda a:OBJ_STATE,x
    cmp #$0B
    bcs ES0B_at0
    lda #$0B
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
ES0B_at0:
    rts
Native_StartPieceAtTopLeft:                 ; 025B:56F
    jsr R_VecLoadObjectRecord__6A6B7071
    ldy #$18
    jsr R_VecClearObjectInY__6A6B6D6E
    lda #$28
    jsr R_VecStartObjectAtPlace__6A6B6D6E
    stz a:OBJ_X_HI,x
    lda #$3C
    sta a:OBJ_X_LO,x
    stz a:OBJ_Y_HI,x
    lda #$30
    sta a:OBJ_Y_LO,x
    lda #$80
    sta a:OBJ_VX_LO,x
    lda #$04
    sta a:OBJ_WORK_D,x
    lda #$01
    sta a:OBJ_WORK_K,x
    rts
Native_CountDownThenStartScripts:           ; 025B:59C (the decompilation's StartPieceAtNextSlot: its RTS, $B5CD)
    lda a:OBJ_WORK_E,x
    sec
    sbc #$01
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    sbc #$00
    sta a:OBJ_WORK_D,x
    ora a:OBJ_WORK_E,x
    bne L_B5CD
    phx
    lda #$84
    ldx #$05
    jsr R_VecStartScriptSlotKind1__6A6Bxxxx
    lda #$86
    ldx #$04
    jsr R_VecStartScriptSlotKind1__6A6Bxxxx
    plx
    stz a:OBJ_WORK_K,x
    lda #$60
    sta a:OBJ_WORK_E,x
    inc a:OBJ_STATE,x
L_B5CD:
    rts
Native_CountDownWithSound77:                ; 025B:5CE (the decompilation's StepListB5FEToState4: its RTS, $B5E8)
    dec a:OBJ_WORK_E,x
    beq CDS77_at0
    lda a:OBJ_WORK_E,x
    cmp #$35
    bne L_B5E8
    lda #$77
    jsr R_VecSoundCommand__6A6Bxxxx
    rts
CDS77_at0:
    lda #$80
    sta a:OBJ_WORK_E,x
    inc a:OBJ_STATE,x
L_B5E8:
    rts
Native_SpinOnCircle:                        ; 025B:6E7
    lda #$80
    sta z:zTemp00
    lda #$01
    sta z:zTemp01
    lda a:OBJ_WORK_G,x
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    jsr R_VecApplyVelocity__6A6B7071
    lda a:OBJ_WORK_G,x
    clc
    adc #$02
    sta a:OBJ_WORK_G,x
    bne SOC_at0
    lda #$D5
    sta a:OBJ_X_LO,x
    lda #$4C
    sta a:OBJ_X_FRAC,x
    lda #$2F
    sta a:OBJ_Y_LO,x
    lda #$83
    sta a:OBJ_Y_FRAC,x
SOC_at0:
    rts

; ---- enemies_l8_st24.s (025B:0CA, 0E7)
Native_StartChannel81OnceThenStepScrollTable:   ; 025B:0CA
    lda a:OBJ_WORK_I,x
    bne SC81_at0
    lda z:zGameSubMode
    cmp #$05
    beq SC81_at0
    inc a:OBJ_WORK_I,x
    phx
    ldx #$05
    lda #$81
    jsr R_VecStartListChannelKind2__6A6Bxxxx
    plx
SC81_at0:
    jsr Native_SetBossFixedFields
    jmp R_StepVerticalScrollTable__6A6B7071
Native_NextStateThenStepScrollTable:        ; 025B:0E7
    inc a:OBJ_STATE,x
    jmp R_StepVerticalScrollTable__6A6B7071
Native_StageScrollTableVector:              ; 025B:0ED (stage_pickups.s)
    jmp R_StepVerticalScrollTable__6A6B7071

; ---- stage_pickups.s (0250-025C): the gates, the pickups, the flash, the drops.
Native_StageGateWaitRoom:                   ; 0250:255
    lda z:zField85
    cmp #$02
    bne SGA_at0
    inc a:OBJ_STATE,x
    rts
Native_StageGateAdvance:                    ; 0250:29D
    lda z:zField8C
    bmi SGA_at0
    inc a:OBJ_STATE,x
    lda #$04
    sta a:OBJ_GATE_WAIT,x
    lda a:OBJ_START_ARG,x
    and #$0F
    cmp #$02
    bcc SGA_at1
    cmp #$06
    bcc SGA_at2
    cmp #$0A
    beq SGA_at2
    cmp #$0B
    beq SGA_at2
SGA_at1:
    bra SGA_at0
SGA_at2:
    inc a:OBJ_STATE,x
SGA_at0:
    rts
Native_StageObjectRemove:                   ; 0259:36A
    jmp R_VecClearObject__6A6B6D6E
Native_StageObjectBecomeScore:              ; 0259:5DA: Y the score marker's value
    phy
    jsr R_BlendStageScoreAddRows__6A6B7071
    pla
    sta a:OBJ_MARKER_VALUE,x
    lda #$9F
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
Native_StageFlashStart:                     ; 0259:675
    lda a:StageFlashActive
    beq SFS_at0
    jmp R_VecClearObject__6A6B6D6E
SFS_at0:
    lda #$01
    sta a:StageFlashActive
    lda #$50
    jsr R_VecSoundCommand__6A6Bxxxx
    phx
    lda #$00                    ; CLA (the LDX next sets the flags)
    ldx #$03
    jsr R_VecStartSoleScriptSlot__6A6B6D6E
    plx
    lda #$12
    sta a:OBJ_FLASH_FRAMES,x
    lda a:HitAttackFlags
    ora #$02
    sta a:HitAttackFlags
    stz a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
    rts
Native_StagePickupPotion:                   ; 0259:6A3
    lda #$0B
    jsr R_VecSoundCommand__6A6Bxxxx
    lda #$80
    sta a:PlayerInvincibleTimer
    jmp R_VecClearObject__6A6B6D6E
Native_StagePickupExtraLife:                ; 0259:6DB: a life, the stock in decimal held at 99
    lda #$9F
    sta a:OBJ_KIND,x
    lda #$04
    sta a:OBJ_MARKER_VALUE,x
    stz a:OBJ_STATE,x
    lda #$01
    sta z:zField90
Native_StagePickupExtraLife_A6EC:       ; (joined from elsewhere: the sound on)
    lda #$52
    jsr R_VecSoundCommand__6A6Bxxxx
    sed
    lda z:zStock
    clc
    adc #$01
    sta z:zStock
    cld
    bcc SPXL_at0
    lda #$99
    sta z:zStock
SPXL_at0:
    jmp R_BlendStageStockRows__6A6B7071
Native_StageFlashEnd:                       ; 025A:009
    lda a:HitAttackFlags
    and #$FD
    sta a:HitAttackFlags
    dec a:OBJ_FLASH_FRAMES,x
    bne SFE_at0
    stz a:StageFlashActive
    jmp R_VecClearObject__6A6B6D6E
SFE_at0:
    rts
Native_StageDropStart:                      ; 025C:092
    jsr Native_StageDropPickup
    phx
    lda #$83
    ldx #$05
    jsr R_VecStartListChannelKind2__6A6Bxxxx
    plx
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$03
    sta a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_FLY_PHASE,x
    inc a:OBJ_SUBSTATE,x
    rts
Native_StageDropPickup:                     ; 025C:0B6
    ldy #$50
    lda a:OBJ_KIND+80
    cmp #$29
    beq SDP_at0
    lda a:OBJ_SPAWN_HELD,x
    bne SDP_at1
    jsr R_VecClearObjectInY__6A6B6D6E
    lda #$29
    jsr R_VecStartObjectAtPlace__6A6B6D6E
    lda #$01
    sta a:OBJ_CHILD_ORDER,y
SDP_at1:
    rts
SDP_at0:
    lda #$02
    sta a:OBJ_CHILD_ORDER,y
    rts
Native_StageObjectRiseToTop:                ; 025C:126
    lda a:OBJ_Y_LO,x
    cmp #$30
    bcc SORT_at0
    dec a:OBJ_Y_LO,x
SORT_at0:
    rts

; ---- player_leaves.s (01BB-01C0, 024D): object helpers.
Native_CountDownThenStand:                  ; 01BB:1AA
    dec a:OBJ_HURT_TIMER
    beq :+
    rts
:   jmp Native_RichterStand
Native_RichterStateDoubled:                 ; 01BC:7B4: the Richter object's state doubled, in A and X
    ldx z:zRichterObject
    lda a:OBJ_STATE,x
    asl a
    tax
    rts
Native_RichterFlagsAgainstFour:             ; 01BD:01B: Z/C his animation's step against 4; X the object
    ldx z:zRichterObject
    lda a:OBJ_ANIMATION_AT
    cmp #$04
    rts
Native_ClearObjectIfOffRange:               ; 01BE:174: cleared when off the screen's band
    lda a:OBJ_Y_HI,x
    bne COOR_at0
    lda a:OBJ_X_HI,x
    beq COOR_at1
    lda a:OBJ_X_LO,x
    cmp #$40
    bcc COOR_at1
    cmp #$C0
    bcc COOR_at0
COOR_at1:
    rts
COOR_at0:
    jmp R_VecClearObject__6A6B6D6E
Native_MoveObjectUpBySigned:                ; 01BE:567: Y less zTemp02 (signed)
    lda z:zTemp02
    bmi MOUS_at0
    lda a:OBJ_Y_LO,x
    sec
    sbc z:zTemp02
    sta a:OBJ_Y_LO,x
    lda a:OBJ_Y_HI,x
    sbc #$00
    sta a:OBJ_Y_HI,x
    rts
MOUS_at0:
    lda a:OBJ_Y_LO,x
    sec
    sbc z:zTemp02
    sta a:OBJ_Y_LO,x
    lda a:OBJ_Y_HI,x
    sbc #$FF
    sta a:OBJ_Y_HI,x
    rts
Native_NegateVelocityXIfFacingLeft:         ; 01C0:063
    lda a:OBJ_FACING_LEFT,x
    bne :+
    rts
:   jmp R_VecNegateVelocityX__6A6B6D6E
Native_ClearObjectInYAndCopyPlace:          ; 01C0:129: object Y cleared and put at object X's place
    jsr R_VecClearObjectInY__6A6B6D6E
    lda a:OBJ_X_LO,x
    sta a:OBJ_X_LO,y
    lda a:OBJ_X_HI,x
    sta a:OBJ_X_HI,y
    lda a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,y
    lda a:OBJ_Y_HI,x
    sta a:OBJ_Y_HI,y
    rts
Native_EmptyHandler823B:                    ; 024D:23B
    rts
