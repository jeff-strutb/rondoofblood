; kernel.s -- set D (ANALYSIS-NATIVE.md: modes, kernel) and the small game-logic routines left over from the other
; sets: angles, debris, the hit handlers, script slots, the mode dispatch, scores, the pause, the tile-row blends.
; Hand-ported to 65816 for the SA-1 from the decompilation's assembly, the targets as the decoded original's; each
; routine the original's step for step: the same game RAM in the same order. Routines not yet ported by native.py's
; R_/E_ names under the banks each runs with (given per routine). Where a routine runs on into one still translated,
; A and the flags go on as the original leaves them.

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_AngleToPlayer, Native_TurnAngleToward, Native_StartDebrisBurst, Native_RichterStartDebrisBurst
.export Native_SpawnRowsWhenScrollAtZero, Native_BossFrameRoutines, Native_HitStoreHandler, Native_StageHitReportLow
.export Native_HitReportHandler, Native_StageHitReportHigh, Native_StageHitReportTop, Native_ObjectTouchesPlayerBox
.export Native_HoldByWorkD025B, Native_StartScriptSlot0Kind2, Native_StartScriptSlot0Kind3
.export Native_StartScriptSlotKind3, Native_StartScriptSlotKind6, Native_FrameModeDispatch, Native_AddScoreByte
.export Native_StageWaitTimerStep, Native_StagePausedIdle, Native_StagePausedStep, Native_RunScriptSlotsByPause
.export Native_RunScriptSlotIfUsed, Native_RunScriptSlot3Flash, Native_RunAllScriptSlots
.export Native_BlendStageRowChanges, Native_BlendStageRowPair
.export Native_HitReportHandler_9580
.import NJ_GameModeHandlers

.segment "GAME"
.a8
.i8

; ---- trig.s (0046, banks 6A787979)
Native_AngleToPlayer:                       ; 0046:02D: zTemp00-03 the player less the object; on into AngleFromDelta
    lda a:OBJ_X_LO
    sec
    sbc a:OBJ_X_LO,x
    sta z:zTemp00
    lda a:OBJ_X_HI
    sbc a:OBJ_X_HI,x
    sta z:zTemp01
    lda a:OBJ_Y_LO
    sec
    sbc a:OBJ_Y_LO,x
    sta z:zTemp02
    lda a:OBJ_Y_HI
    sbc a:OBJ_Y_HI,x
    sta z:zTemp03
    jmp E_02304F_584F__6A787979 ; AngleFromDelta
Native_TurnAngleToward:                     ; 0046:2D2: angle zTemp01 a step zTemp00 toward zTemp02, the short way
    lda z:zTemp01
    cmp z:zTemp02
    beq TAT_at0
    lda z:zTemp01
    bmi TAT_at1
    cmp z:zTemp02
    bcs TAT_at2
    clc
    adc #$80
    cmp z:zTemp02
    bcc TAT_at2
    bra TAT_at3
TAT_at1:
    cmp z:zTemp02
    bcc TAT_at3
    sec
    sbc #$80
    cmp z:zTemp02
    bcs TAT_at3
    bra TAT_at2
TAT_at0:
    rts
TAT_at2:
    lda z:zTemp01
    sec
    sbc z:zTemp00
    rts
TAT_at3:
    lda z:zTemp01
    clc
    adc z:zTemp00
    rts

; ---- debris_burst.s: six pieces $9A from slots $30 on, A their kind (025A:10B 6A6B7071; 01BA:6D0 6A6B6D6E)
.macro DEBRIS
    .local loop, done
    sta z:zTemp00
    phy
    ldy #$00                    ; CLY (the STY next)
loop:
    sty z:zHitSlot
    jsr R_VecFindFreeSlotFrom30__6A6B6D6E
    bcc done
    lda z:zTemp00
    sta a:OBJ_WORK_D,y
    lda #$9A
    jsr R_VecStartObjectAtPlace__6A6B6D6E
    lda z:zHitSlot
    sta a:OBJ_WORK_E,y
    ldy z:zHitSlot
    iny
    cpy #$06
    bcc loop
done:
    ply
    rts
.endmacro
Native_StartDebrisBurst:
    DEBRIS
Native_RichterStartDebrisBurst:
    DEBRIS

; ---- enemies_l8_st27.s (025B, 6A6B7071)
Native_SpawnRowsWhenScrollAtZero:           ; 025B:09F
    jsr Native_SetBossFixedFields
    jsr R_StepVerticalScrollTable__6A6B7071
    stz a:ScrollStepXHi+1
    lda a:ScrollXHi+1
    ora a:ScrollXLo+1
    bne SRSZ_at0
    lda #$05
    sta z:zGameSubMode
    dec a:OBJ_WORK_E
    lda #$01
    sta a:PlayerStartPose
    php                         ; RMB0 zField8E, A and the flags kept
    pha
    lda #$01
    trb z:zField8E
    pla
    plp
    phx
    jsr R_SpawnStageObjectsRows34__6A6B6D6E
    plx
    jmp Native_SetTimerThenNextState
SRSZ_at0:
    inc a:ScrollStepXHi+1
    rts
Native_BossFrameRoutines:                   ; 025B:471
    inc a:OBJ_WORK_F,x
    jsr Native_SwingByCosineFromState0B
    jsr Native_EnterState0BWhenFlagged
    jsr R_StartRandomScriptWhenFlagged__6A6B7071
    jsr Native_PushPlayerWhenFlagged
    jsr Native_HitSoundThenSpawnPieces
    jsr Native_JumpByStateTable025B545
    rts

; ---- the hit handlers (hit_test.s, stage_attack.s: 024F:543-593, 6A6B7071), HitTestObjectHandlers' entries; Y the
; other slot, X the object
Native_HitStoreHandler:                     ; 9543
    lda a:OBJ_WORK_N,y
    sta a:OBJ_HIT_TAKEN,x
    lda a:OBJ_HIT_TAKEN
    bne HSH_rts
    lda a:OBJ_WORK_C,x
    sta a:OBJ_HIT_TAKEN
    lda a:OBJ_WORK_B,x
    sta a:OBJ_HEALTH
HSH_rts:
    rts
Native_StageHitReportLow:                   ; 955B: the side by pace bit 0; on into HitReportHandler
    lda a:OBJ_PACE,x
    and #$01
    inc a
    sta a:OBJ_ATTACK_SIDE,y
SHRL_at0:
    cmp #$02
    beq HRH_rts
Native_HitReportHandler:                    ; 9568: the hit's place reported (StageHitReport), the hit taken
    lda a:WorkByteA
    sta a:StageHitReport
    lda a:WorkByteB
    sta a:StageHitReport+1
    lda a:HitboxXLo+3
    sta a:StageHitReport+2
    lda a:HitboxYLo+3
    sta a:StageHitReport+3
Native_HitReportHandler_9580:               ; (HitTestObjectHandlers' entry here: the hit taken alone)
    lda a:OBJ_WORK_N,y
    sta a:OBJ_HIT_TAKEN,x
HRH_rts:
    rts
Native_StageHitReportHigh:                  ; 9587: the side by pace bit 1
    lda a:OBJ_PACE,x
    and #$02
    lsr a
    inc a
    sta a:OBJ_ATTACK_SIDE,y
    bra SHRL_at0
Native_StageHitReportTop:                   ; 9593: the side by pace bit 7; side 2 is power 5
    lda a:OBJ_PACE,x
    and #$80
    rol a
    rol a
    and #$01
    inc a
    sta a:OBJ_ATTACK_SIDE,y
    cmp #$02
    bne Native_HitReportHandler
    lda #$05
    sta a:OBJ_ATTACK_POWER,y
    bra Native_HitReportHandler

; ---- player_states.s (01BD:7C9, 6A6B6D6E)
Native_ObjectTouchesPlayerBox:              ; A 0 when the object is within the player's box, else 1
    lda a:OBJ_Y_LO
    clc
    adc a:OBJ_HITBOX_DY
    sta z:zTemp00
    lda a:OBJ_X_HI,x
    bne OTPB_at0
    lda a:OBJ_X_LO,x
    sec
    sbc a:OBJ_X_LO
    clc
    adc #$08
    cmp #$10
    bcs OTPB_at0
    lda a:OBJ_Y_HI,x
    bne OTPB_at0
    lda a:OBJ_Y_LO,x
    sec
    sbc z:zTemp00
    clc
    adc #$14
    cmp #$28
    bcs OTPB_at0
    lda #$00
    rts
OTPB_at0:
    lda #$01
    rts

; ---- stage00_objects_a.s (025B:446, 6A6B7071)
Native_HoldByWorkD025B:                     ; the count down; until 0 the caller's caller resumes
    dec a:OBJ_PIECE_NEXT,x
    beq :+
    pla
    pla
:   rts

; ---- channels.s (0045, 6A787979; StartScriptSlotKind6 6A75xxxx)
Native_StartScriptSlot0Kind2:               ; 0045:53B: slot 0; on into StartScriptSlotKind2 (53C)
    php
    ldx #$00                    ; CLX, the flags kept
    plp
    jmp E_022D3C_553C__6A787979
Native_StartScriptSlot0Kind3:               ; 0045:543: slot 0; on into StartScriptSlotKind3
    ldx #$00                    ; CLX (the TAY next sets the flags)
Native_StartScriptSlotKind3:                ; 0045:544: script A on slot X, kind 3
    tay
    jsr R_ClearScriptSlot__6A6Bxxxx
    lda #$03
    jmp R_SetScriptSlotKindAndScript__6A6Bxxxx
Native_StartScriptSlotKind6:                ; 0045:562: kind 6
    jsr R_ClearScriptSlot__6A6Bxxxx
    lda #$06
    jmp R_SetScriptSlotKindAndScript__6A6Bxxxx

; ---- game_mode.s (0045:105, 6A6Bxxxx)
Native_FrameModeDispatch:                   ; the frame's tick, then the mode's handler (GameModeHandlers)
    inc z:zFrameTick
    lda z:zGameMode
    asl a
    tax
    jmp (NJ_GameModeHandlers,x)

; ---- progress.s (0045:597, 6A787979)
Native_AddScoreByte:                        ; A to the score in decimal; on into AddScoreWord_at0 ($55B2)
    sed
    clc
    adc z:zScore0
    sta z:zScore0
    lda z:zScore1
    sta z:zTemp00
    php
    lda #$00                    ; CLA, the flags kept (D and C for the add after)
    plp
    jmp Native_AddScoreWord_55B2

; ---- stage_mode.s, stage_play.s (024E, 6A6B6D6E / 6A6Bxxxx)
Native_StageWaitTimerStep:                  ; 024E:023
    dec z:zWaitTimer3
    beq :+
    rts
:   inc z:zField80
    rts
Native_StagePausedIdle:                     ; 024E:6AE
    rts
Native_StagePausedStep:                     ; 024E:6EA: paused by the sequence (bit 1): on into StepStageSequence
    php
    pha
    lda z:zPaused
    and #$02
    bne :+
    pla
    plp
    rts
:   pla
    plp
    jmp E_1276ED_8EED__6A6Bxxxx

; ---- stage_script_slots.s (0251:29F-2B3, 6A6C6F74)
Native_RunScriptSlotsByPause:               ; paused: slots 2 and $0B alone; else all
    lda z:zPaused               ; BBR0 (A and N, Z loaded again on both paths)
    and #$01
    beq Native_RunAllScriptSlots
    ldx #$02
    jsr Native_RunScriptSlotIfUsed
    ldx #$0B
Native_RunScriptSlotIfUsed:                 ; 0251:2A8
    lda a:ScriptSlotKind,x
    beq :+
    jmp Native_RunScriptSlotByKind
:   rts
Native_RunScriptSlot3Flash:                 ; 0251:2AE
    ldx #$03
    jmp Native_loose_0251_539_8560
Native_RunAllScriptSlots:                   ; 0251:2B3: slot 3's flash alone while it runs; else slots $0B down to 0
    lda a:ScriptSlotKind+3
    cmp #$05
    beq Native_RunScriptSlot3Flash
    ldx #$0B
RASS_at0:
    lda a:ScriptSlotKind,x
    beq RASS_at1
    stx z:zClimbStepBefore
    jsr Native_RunScriptSlotByKind
    ldx z:zClimbStepBefore
RASS_at1:
    dex
    bpl RASS_at0
    rts

; ---- stage_tile_rows.s (024F:236, 266; 6A6B7879)
Native_BlendStageRowChanges:                ; A the new pair of blends, zBiosAl the old: each half that changed
    phx
    sta z:zBiosBl
    lda z:zBiosAl
    and #$0F
    sta z:zBiosAh
    lda z:zBiosBl
    and #$0F
    cmp z:zBiosAh
    beq :+
    ldy z:zBiosAh
    jsr Native_BlendStageTileRows
:   lda z:zBiosAl
    lsr a
    lsr a
    lsr a
    lsr a
    sta z:zBiosAh
    lda z:zBiosBl
    lsr a
    lsr a
    lsr a
    lsr a
    plx
    inx
    cmp z:zBiosAh
    beq :+
    ldy z:zBiosAh
    jsr Native_BlendStageTileRows
:   rts
Native_BlendStageRowPair:                   ; A a pair of blends: rows X and X + 1
    phx
    pha
    and #$0F
    jsr Native_BlendStageTileRows
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    plx
    inx
    jmp Native_BlendStageTileRows
