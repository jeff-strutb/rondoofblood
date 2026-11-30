; richter.s -- set A (ANALYSIS-NATIVE.md: Richter: his states, terrain, his objects, input, and the hitboxes),
; hand-ported to 65816 for the SA-1 from the decompilation (src/rondo/object/*.c first, asm/rondo/object/*.s for the
; bytes). Each routine is the original's step for step: the same game RAM written in the same order, the same exit
; registers where the callers read them; translated routines it calls by native.py's R_/E_ names.
; The HuC6280's own instructions: CLX is LDX #0; CLA, which keeps the flags, is LDA #0 between PHP and PLP; TST
; #imm,zp is LDA #imm / BIT zp (Z from imm AND the byte, N and V from the byte), with A kept on the stack where a
; caller could read it; RMBn zp is a TRB of the bit (A kept the same way).

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_ComputeHitboxPositions, Native_RichterReadColumns, Native_RichterReadBelow
.export Native_RichterFloorCheck, Native_RichterLiftByColumn, Native_RichterSolidUnderColumn
.export Native_RichterReadBelow_B6E3, Native_RichterReadBelow_B6E8, Native_RichterFloorCheck_BAE1
.export Native_RichterVecFrame, Native_RichterVecStart, Native_RichterVecApplyMove, Native_RichterVecC3A7, Native_RichterVecC023
.export Native_RichterVecC076, Native_RichterVecAnimationSound, Native_RichterVecCE1D, Native_RichterVecSetAnimation, Native_RichterVecAnimationTick
.export Native_RichterVecApplyVelocity, Native_RichterVecWall, Native_RichterVecFloor, Native_RichterApplyMoveAndPushGoTo, Native_RichterApplyMoveAndPush
.export Native_RichterHitWhilePushed, Native_RichterStart, Native_RichterClearWork, Native_RichterClearKeepPlace, Native_RichterStartNew
.export Native_RichterStartHealth, Native_RichterStartClear, Native_RichterStartStand, Native_RichterDyingStep, Native_RichterDie
.export Native_RichterDeathSound, Native_RichterStateFrame, Native_RichterOutOfHealth, Native_RichterStartHitScript, Native_RichterTurnOnPress
.export Native_RichterClearWhip, Native_RichterStandStep2, Native_RichterStandStep2Timer, Native_RichterStepIndex, Native_RichterStateStand
.export Native_RichterStandStep0, Native_RichterStartWalk, Native_RichterCrouch, Native_RichterStopMoving, Native_RichterStopX
.export Native_RichterAttackWithAnimation, Native_RichterToFall, Native_RichterPadOverridesOff, Native_RichterLedgeHurtA, Native_RichterLedgeHurtB
.export Native_RichterNudgeBJump, Native_RichterToHurtAir, Native_RichterReactFillD, Native_RichterReactFillB, Native_RichterItemCrashFive
.export Native_RichterReactE, Native_RichterReact11, Native_RichterReact10, Native_RichterReact12, Native_RichterReact13
.export Native_RichterToAir, Native_RichterJumpSpeed, Native_RichterLiftThree, Native_RichterStateWalk, Native_RichterStand
.export Native_RichterClimbStart, Native_RichterStateCrouch, Native_RichterCrouchStep0, Native_RichterCrouchAttack, Native_RichterOnMarkedFloor
.export Native_RichterFallGravity, Native_RichterMoveStopped, Native_RichterClearOthersKeepWhip
.export Native_RichterCrouchStep0_A8AA, Native_RichterOnMarkedFloor_ABA0, Native_RichterOnMarkedFloor_ABA2
.import NJ_PlayerStartHandlers, NJ_PlayerStateHandlers, NJ_PlayerStandHandlers
.import NJ_HitReactionHandlers, NJ_RichterCrouchHandlers, NJ_RichterHurtSteps, NJ_RichterHurtByState
.import NJ_RichterAirSteps, NJ_RichterClimbLowSteps, NJ_RichterClimbHighSteps
.export Native_RichterAirTurnStill, Native_RichterAirTurnFacingLeft, Native_RichterAirControl, Native_RichterOnMarkedUnderFeet, Native_RichterStateAir
.export Native_RichterAirStep0, Native_RichterLandOnColumn, Native_RichterLand, Native_RichterLandHard, Native_RichterLandOnMarkedFeet
.export Native_RichterDebrisOnMarkedColumns, Native_RichterStateClimbLow, Native_RichterClimbStandTimer, Native_RichterStateClimbHigh, Native_RichterClimbHighStep0
.export Native_RichterReadUnderFeet, Native_RichterReadAbove, Native_RichterReadOnScreen, Native_RichterReadIfOnPage, Native_RichterUpHeld
.export Native_RichterJumpOrClimb, Native_RichterJumpPressed, Native_RichterHasNoFooting, Native_RichterLadderCheck, Native_RichterLadderPoint
.export Native_RichterLedgeCheck, Native_RichterLedgeLow, Native_RichterLedgeHigh, Native_RichterLandOnFloor, Native_RichterColumnsBlocked
.export Native_RichterFloorOddScreen, Native_RichterLowColumnsBlocked, Native_RichterWallPushed, Native_RichterFloor, Native_RichterReadPad
.export Native_RichterClearPadOverrides, Native_RichterAnimationWait, Native_RichterAnimationRunning, Native_RichterAnimationTick, Native_RichterFaceByPad
.export Native_RichterNoteItemPress, Native_RichterLatchButtons, Native_RichterLatchBits, Native_RichterUseItemOrUpPress, Native_RichterUseItem
.export Native_RichterUseItemSix, Native_RichterUseItemSeven, Native_RichterFindItemOut, Native_RichterUseItemEight
.export Native_RichterReplaceSlotsOneTwo, Native_RichterClearSlotKindFour, Native_RichterStateHurt, Native_RichterHurtStart, Native_RichterHurtFromStand
.export Native_RichterHurtKnockUp, Native_RichterHurtDown, Native_RichterHurtFromCrouch, Native_RichterHurtInAir, Native_RichterHurtClimbKindFive
.export Native_RichterHitSoundAndEffects, Native_RichterHitEffects, Native_RichterHurtKindFour, Native_RichterHurtKnocked, Native_RichterHurtLandSound
.export Native_RichterHurtLandOnMarked, Native_RichterHurtLandOnMarkedFeet, Native_RichterKnockSpeedXFromHit, Native_RichterHurtSlideStart, Native_RichterHurtSlide
.export Native_RichterHurtToCrouch, Native_RichterHurtHoldFrame, Native_RichterHurtDownStep

; TST #imm,op with A kept: Z from imm AND the byte, N and V from the byte, A and C as on entry (the flags computed
; into a slot under A, A taken back, then the flags).
.macro TSTK imm, op
    php                         ; the slot
    pha
    lda #imm
    bit op
    php
    pla
    sta 2,s
    pla
    plp
.endmacro
; TST #imm,op where A is loaded again before it is read.
.macro TST imm, op
    lda #imm
    bit op
.endmacro

.segment "GAME"
.a8
.i8

; ComputeHitboxPositions (024F:413, hitbox_position.c): each of the first sixteen objects with a hitbox: its centre,
; its position plus the offset (X's negated when it faces left), to HitboxXLo, HitboxYLo and HitboxHi. Exit: A the
; last value, X $10, N 0, Z 1, C 1; Y kept.
Native_ComputeHitboxPositions:
    ldx #$00
@obj:
    lda a:OBJ_HITBOX_ON,x
    beq @next
    lda a:OBJ_HITBOX_DX,x
    sta z:zTemp01
    lda a:OBJ_FACING_LEFT,x
    beq :+
    lda z:zTemp01
    eor #$FF
    inc a
    sta z:zTemp01
:   stz z:zTemp00
    lda z:zTemp01
    bpl :+
    dec z:zTemp00
:   clc
    adc a:OBJ_X_LO,x
    sta a:HitboxXLo,x
    lda a:OBJ_X_HI,x
    adc z:zTemp00
    sta a:HitboxHi,x
    stz z:zTemp00
    lda a:OBJ_HITBOX_DY,x
    bpl :+
    dec z:zTemp00
:   lda a:OBJ_Y_LO,x
    clc
    adc a:OBJ_HITBOX_DY,x
    sta a:HitboxYLo,x
    lda a:OBJ_Y_HI,x
    adc z:zTemp00
    ora a:HitboxHi,x
    sta a:HitboxHi,x
@next:
    inx
    cpx #$10
    bcc @obj
    rts

; RichterReadColumns (01BC:323, player_terrain.c): the five columns of terrain $16 below Richter, each column's
; answer, row and X to RichterColumnHit, RichterColumnRow, RichterColumnX. Exit: X 5, the rest as the last read.
Native_RichterReadColumns:
    lda #$16
    sta z:zTemp10
    ldx #$00
@col:
    jsr R_RichterColumnOffset__6A6B6D6E
    clc
    adc a:OBJ_X_LO
    sta z:zTemp00
    lda a:OBJ_Y_LO
    clc
    adc z:zTemp10
    jsr Native_RichterReadBelow
    sta a:RichterColumnHit,x
    lda z:zTemp02
    sta a:RichterColumnRow,x
    lda z:zTemp00
    sta a:RichterColumnX,x
    inx
    cpx #$05
    bne @col
    rts

; RichterReadBelow (01BB:6DD): the terrain at row A (C its add's carry) on the first screen down, zTemp00 X; a row
; past the screen reads as nothing. Exit: as the stage's terrain read, or A 0 with the flags kept.
Native_RichterReadBelow:
    sta z:zTemp02
    bcs Native_RichterReadBelow_B6E8
    stz z:zTemp03
Native_RichterReadBelow_B6E3:           ; (RichterReadBelow_at1: other routines' reads join here)
    stz z:zTemp01
    jmp E_126806_8006__6A6B6D6E ; StageVecTerrainTileRead
Native_RichterReadBelow_B6E8:           ; (RichterReadBelow_at0: nothing, flags kept; joined from elsewhere too)
    php
    lda #$00                    ; CLA
    plp
    rts

; RichterFloorCheck (01BC:2C2): whether the columns read have a floor under him, and at which (C, X); on odd screens
; across, RichterFloorOddScreen. Bits $81 of the first three columns, bit 7 alone only for the first; a push already
; carrying him (zPlayerPush bit 0) counts, its depth zFieldCA. zPlayerPush bits 0 and 5 cleared as the original
; clears them. Exit: C the answer, X the column; A as the path leaves it.
Native_RichterFloorCheck:
    lda a:OBJ_X_HI
    and #$01
    beq :+
    jmp R_RichterFloorOddScreen__6A6B6D6E
:   ldx #$00
RFC_col:
    lda a:RichterColumnHit,x
    and #$81
    bne RFC_hit
RFC_next:
    inx
    cpx #$03
    bne RFC_col
    pha
    lda #$01
    bit z:zPlayerPush           ; TST #$01,zPlayerPush
    bne RFC_carried
    lda #$21
    trb z:zPlayerPush           ; RMB0, RMB5
    pla
    clc
    rts
RFC_carried:
    pla
    ldx #$00
    lda z:zFieldCA
    sta a:RichterColumnRow,x
    sec
    rts
RFC_hit:
Native_RichterFloorCheck_BAE1:          ; (RichterFloorCheck_at0: RichterFloorOddScreen ends here, A and N its own)
    bpl RFC_found
    cpx #$00
    bne RFC_next
RFC_found:
    lda #$01
    trb z:zPlayerPush           ; RMB0
    lda z:zFieldCA
    bpl RFC_pushy
RFC_clear5:
    pha
    lda #$20
    trb z:zPlayerPush           ; RMB5
    pla
    sec
    rts
RFC_pushy:
    lda z:zPushYHi
    bpl RFC_clear5
    sec
    rts

; RichterLiftByColumn (01BC:280): Y lifted out of the floor by column X's depth (RichterColumnRow, signed, then
; cleared), not above the map's top (Y 2). Exit: A his Y high byte or 2; N and Z from it; C, V from the subtract.
Native_RichterLiftByColumn:
    stz z:zTemp10
    lda a:RichterColumnRow,x
    bpl :+
    dec z:zTemp10
:   lda a:OBJ_Y_LO
    sec
    sbc a:RichterColumnRow,x
    sta a:OBJ_Y_LO
    lda a:OBJ_Y_HI
    sbc z:zTemp10
    sta a:OBJ_Y_HI
    bmi @top
    stz a:RichterColumnRow,x
    rts
@top:
    lda #$02
    sta a:OBJ_Y_LO
    stz a:OBJ_Y_HI
    stz a:RichterColumnRow,x
    rts

; RichterSolidUnderColumn (01BA:22F): whether column X, $0E below him, is solid to stand on (bit 0 of the read; bit 7
; set does not count). Exit: A the answer, N and Z from it; X kept.
Native_RichterSolidUnderColumn:
    jsr R_RichterColumnOffset__6A6B6D6E
    clc
    adc a:OBJ_X_LO
    sta z:zTemp00
    lda a:OBJ_Y_LO
    clc
    adc #$0E
    jsr Native_RichterReadBelow
    and #$81
    bpl :+
    lda #$00
:   rts

; ---- richter_state.s (01B9-01BE; src/rondo/object/richter_state.c): Richter's start, states and transitions.
; Calls to routines not yet ported go by their R_ names (bank state 6A6B6D6E, the player's). The jumps through the
; game's tables (JMP (table,X)) go through NJ_<table>, the same entries in this bank, A and the flags as they were.

; The vector stubs (01B9:000-027): each goes on to its routine.
Native_RichterVecFrame:
    jmp R_RichterFrame__6A6B6D6E
Native_RichterVecStart:
    jmp Native_RichterStart
Native_RichterVecApplyMove:
    jmp Native_RichterReadColumns
Native_RichterVecC3A7:
    jmp R_RichterObjects__6A6B6D6E
Native_RichterVecC023:
    jmp R_RichterLeapClearingOthers__6A6B6D6E
Native_RichterVecC076:
    jmp R_RichterDeathObjects__6A6B6D6E
Native_RichterVecAnimationSound:
    jmp R_RichterAnimationSound__6A6B6D6E
Native_RichterVecCE1D:
    jmp Native_RichterClearOthersKeepWhip
Native_RichterVecSetAnimation:
    jmp R_RichterSetAnimation__6A6B6D6E
Native_RichterVecAnimationTick:
    jmp R_RichterAnimationTick__6A6B6D6E
Native_RichterVecApplyVelocity:
    jmp R_RichterObjectApplyVelocity__6A6B6D6E
Native_RichterVecWall:
    jmp R_RichterWall__6A6B6D6E
Native_RichterVecFloor:
    jmp R_RichterFloor__6A6B6D6E
Native_RichterApplyMoveAndPushGoTo:
    jmp Native_RichterApplyMoveAndPush

; RichterApplyMoveAndPush (01B9:02A): the columns read after his move; with none of the first three hit ($81) and a
; push carrying him (zPlayerPush bit 0), lifted by its depth zFieldCA (then cleared).
Native_RichterApplyMoveAndPush:
    jsr Native_RichterReadColumns
    ldx #$00                    ; CLX
RAMP_col:
    lda a:RichterColumnHit,x
    and #$81
    bne RAMP_done
    inx
    cpx #$03
    bne RAMP_col
    TSTK $01, z:zPlayerPush
    beq RAMP_done
    lda z:zFieldCA
    sta a:RichterColumnRow
    ldx #$00                    ; CLX
    jsr Native_RichterLiftByColumn
    stz z:zFieldCA
RAMP_done:
    rts

; RichterHitWhilePushed (01B9:0AE): pushed into spikes outside camera mode $18, with no hit timer: hit $06 for $10.
Native_RichterHitWhilePushed:
    lda a:CameraMode
    cmp #$18
    beq RHWP_done
    TSTK $01, z:zPlayerPush
    beq RHWP_done
    lda a:OBJ_ANIM_TIMER
    ora a:PlayerMayLeaveTop
    bne RHWP_done
    jsr R_RichterSpikeBelow__6A6B6D6E
    beq RHWP_done
    lda #$06
    sta a:OBJ_HIT_TAKEN
    lda #$10
    sta a:OBJ_HEALTH
    stz a:OBJ_STATE
RHWP_done:
    rts

; RichterStart (01B9:10F): the start zField8A names (PlayerStartHandlers).
Native_RichterStart:
    lda z:zField8A
    asl a
    tax
    jmp (NJ_PlayerStartHandlers,x)

; RichterClearWork (01B9:11E): the player's globals PlayerVarsBlock ($40 bytes) and the zero page from zPadHeld ($19)
; cleared (the original's TAI from KernelZeros). All registers and flags kept.
Native_RichterClearWork:
    php
    pha
    phx
    ldx #$00
:   stz a:PlayerVarsBlock,x
    inx
    cpx #$40
    bne :-
    ldx #$00
:   stz z:zPadHeld,x
    inx
    cpx #$19
    bne :-
    plx
    pla
    plp
    rts

; RichterClearKeepPlace (01B9:12D): object 0 cleared, its X, Y and facing kept.
Native_RichterClearKeepPlace:
    lda a:OBJ_X_LO
    pha
    lda a:OBJ_Y_LO
    pha
    lda a:OBJ_FACING_LEFT
    pha
    ldx #$00                    ; CLX
    jsr R_ClearObject__6A6B6D6E
    pla
    sta a:OBJ_FACING_LEFT
    pla
    sta a:OBJ_Y_LO
    pla
    sta a:OBJ_X_LO
    rts

; RichterStartNew, RichterStartHealth, RichterStartClear, RichterStartStand (01B9:14A-167): each runs on into the
; next, the last into RichterAnimationSound.
Native_RichterStartNew:
    stz z:zField93
    lda #$10
    sta z:zField94
Native_RichterStartHealth:
    lda #$5C
    sta z:zPlayerHealth
Native_RichterStartClear:
    jsr Native_RichterClearWork
    jsr Native_RichterClearKeepPlace
    lda #$01
    sta a:OBJ_HITBOX_ON
    sta a:OBJ_WORK_N
    lda #$01
    sta a:OBJ_ANIM_TIMER
Native_RichterStartStand:
    lda #$01
    sta a:PlayerItemFirstUse
    jsr Native_RichterStand
    jmp R_RichterAnimationSound__6A6B6D6E

; RichterDyingStep (01B9:17A): the death's wait; at its end, with slots 1 on empty up to the first in use cleared,
; step 5 and the hit script 9.
Native_RichterDyingStep:
    jsr Native_RichterStopX
    stz a:OBJ_FRAME
    dec a:PlayerDyingTimer
    bne RDS_done
    ldx #$01
RDS_obj:
    lda a:OBJ_KIND,x
    bne RDS_done
    jsr R_ClearObject__6A6B6D6E
    inx
    cpx #$10
    bne RDS_obj
    lda #$05
    sta z:zSubStep
    stz a:PlayerDoorReady
    stz a:PlayerDying
    lda #$09
    jsr Native_RichterStartHitScript
RDS_done:
    rts

; RichterDie (01B9:1A4), on into RichterDeathSound (01B9:1B6).
Native_RichterDie:
    stz z:zPlayerHealth
    inc a:PlayerDying
    lda #$60
    sta a:PlayerDyingTimer
    jsr Native_RichterStopX
    lda #$09
    sta a:OBJ_STATE
Native_RichterDeathSound:
    jsr R_FadeAndStopSound__6A6B6D6E
    lda #$60
    jmp R_VecSoundCommand__6A6B6D6E

; RichterStateFrame (01B9:1BE): the death, the fall off the map, the hit timer, a hit taken, being held, then the
; state's handler (PlayerStateHandlers).
Native_RichterStateFrame:
    lda a:PlayerDying
    bne Native_RichterDyingStep
    lda a:OBJ_Y_HI
    bmi RSF_at0
    dec a
    beq Native_RichterDie
    lda a:OBJ_Y_LO
    cmp #$FF
    bcs Native_RichterDie
RSF_at0:
    jsr R_RichterInvincibleTick__6A6B6D6E
    lda a:OBJ_ANIM_TIMER
    beq RSF_at1
    stz a:OBJ_HIT_TAKEN
    dec a:OBJ_ANIM_TIMER
    bne RSF_at2
    lda a:PlayerHeld
    ora a:PlayerSlowTimerLo
    ora a:PlayerSlowTimerHi
    bne RSF_at1
    lda #$09
    jsr Native_RichterStartHitScript
RSF_at1:
    lda a:OBJ_HIT_TAKEN
    beq RSF_at2
    lda a:OBJ_HIT_TAKEN
    and #$07
    cmp #$05
    bne RSF_at3
    lda a:PlayerMayLeaveTop
    bne RSF_at3
    stz a:OBJ_HIT_TAKEN
    jmp RSF_at2
RSF_at3:
    lda z:zPlayerHealth
    sec
    sbc a:OBJ_HEALTH
    sta z:zPlayerHealth
    bcs RSF_at4
    jmp Native_RichterOutOfHealth
RSF_at4:
    bne RSF_at5
    jmp Native_RichterOutOfHealth
RSF_at5:
    lda #$30
    sta a:OBJ_ANIM_TIMER
    lda a:PlayerHeld
    beq RSF_at6
    lda #$01
    jsr Native_RichterStartHitScript
    stz a:OBJ_HIT_TAKEN
    bra RSF_at2
RSF_at6:
    jsr R_RichterHitReact__6A6B6D6E
RSF_at2:
    lda a:PlayerHeld
    beq RSF_at7
    lda a:OBJ_STATE
    cmp #$09
    beq RSF_at7
    lda a:PlayerHeldCount
    bne RSF_at8
    lda #$00                    ; CLA (the flags: RichterStartHitScript's LDX sets them)
    jsr Native_RichterStartHitScript
    inc a:PlayerHeldCount
RSF_at8:
    lda z:zPadPressed
    beq RSF_at9
    inc a:PlayerHeldCount
    lda a:PlayerHeldCount
    cmp #$08
    beq RSF_at10
RSF_at9:
    rts
RSF_at10:
    stz a:PlayerHeld
    lda #$09
    jsr Native_RichterStartHitScript
RSF_at7:
    lda a:OBJ_Y_HI
    cmp #$FF
    bne RSF_at11
    lda z:zPadHeld
    and #$F0
    sta z:zPadHeld
    lda z:zPadPressed
    and #$F0
    sta z:zPadPressed
RSF_at11:
    lda a:OBJ_STATE
    asl a
    tax
    jmp (NJ_PlayerStateHandlers,x)

; RichterOutOfHealth (01B9:298): with PlayerKeepsLastPoint 1, one point kept and the hit goes on; else step 4 and
; the sound $64.
Native_RichterOutOfHealth:
    stz z:zPlayerHealth
    lda a:PlayerKeepsLastPoint
    cmp #$01
    bne ROOH_at0
    inc z:zPlayerHealth
    jmp RSF_at5
ROOH_at0:
    lda #$04
    sta z:zSubStep
    stz a:PlayerDoorReady
    lda #$64
    jmp R_VecSoundCommand__6A6B6D6E

; RichterStartHitScript (01B9:2D7): script A on slot 7.
Native_RichterStartHitScript:
    ldx #$07
    jmp R_StartScriptSlotKind1__6A6B6D6E

; RichterTurnOnPress (01B9:2E4): faces the way just pressed.
Native_RichterTurnOnPress:
    lda a:OBJ_FACING_LEFT
    bne RTOP_at0
    TSTK $80, z:zPadPressed
    beq RTOP_at1
    lda #$01
    sta a:OBJ_FACING_LEFT
    rts
RTOP_at0:
    TSTK $20, z:zPadPressed
    beq RTOP_at1
    stz a:OBJ_FACING_LEFT
RTOP_at1:
    rts

; RichterClearWhip (01B9:34C): object 3 cleared.
Native_RichterClearWhip:
    ldx #$03
    jmp R_ClearObject__6A6B6D6E

; RichterStandStep2 (01B9:358): turns with the pad, then on into RichterStandStep2Timer (01B9:371).
Native_RichterStandStep2:
    lda a:OBJ_FACING_LEFT
    bne RSS2_at0
    TST $80, z:zPadHeld
    beq Native_RichterStandStep2Timer
    lda #$01
    sta a:OBJ_FACING_LEFT
    bra Native_RichterStandStep2Timer
RSS2_at0:
    TST $20, z:zPadHeld
    beq Native_RichterStandStep2Timer
    stz a:OBJ_FACING_LEFT
Native_RichterStandStep2Timer:
    lda a:OBJ_LOOP_FLAGS
    beq RSST_at0
    dec a:OBJ_LOOP_FLAGS
    lda a:OBJ_STATE
    cmp #$00
    bne RSST_at1
    jsr Native_RichterReadColumns
    jsr R_RichterHasNoFooting__6A6B6D6E
    bcs RSST_at2
RSST_at1:
    jsr R_RichterJumpPressed__6A6B6D6E
    bcs RSST_at3
    jsr R_RichterAnimationTick__6A6B6D6E
    ldy #$05
RSST_at5:
    lda a:OBJ_KIND,y
    beq RSST_at4
    iny
    cpy #$10
    bne RSST_at5
    rts
RSST_at4:
    lda #$0C
    sta a:OBJ_KIND,y
    rts
RSST_at0:
    inc a:PlayerItemFirstUse
    lda a:OBJ_STATE
    cmp #$00
    bne RSST_at6
    jmp Native_RichterStand
RSST_at6:
    jmp R_RichterEndItemCrash__6A6B6D6E
RSST_at2:
    inc a:PlayerItemFirstUse
    jmp Native_RichterToFall
RSST_at3:
    inc a:PlayerItemFirstUse
    lda a:OBJ_STATE
    cmp #$00
    bne RSST_at7
    jmp Native_RichterToAir
RSST_at7:
    cmp #$07
    bcs RSST_at8
    jmp R_RichterUpWhipLeft__6A6B6D6E
RSST_at8:
    jmp R_RichterUpWhipRight__6A6B6D6E

; RichterStepIndex (01B9:3D0): the state's step doubled, in A and X.
Native_RichterStepIndex:
    lda a:OBJ_SUBSTATE
    asl a
    tax
    rts

; RichterStateStand (01B9:3D6): the step's handler (PlayerStandHandlers).
Native_RichterStateStand:
    jsr Native_RichterStepIndex
    jmp (NJ_PlayerStandHandlers,x)

; RichterStandStep0 (01B9:3E1): standing: the first transition that applies, else the pose, and a walk with the pad.
Native_RichterStandStep0:
    jsr Native_RichterReadColumns
    jsr R_RichterHasNoFooting__6A6B6D6E
    bcc RSS0_at0
    jmp Native_RichterToFall
RSS0_at0:
    jsr R_RichterJumpPressed__6A6B6D6E
    bcc RSS0_at1
    jmp Native_RichterToAir
RSS0_at1:
    jsr R_RichterLandOnFloor__6A6B6D6E
    jsr R_RichterTryItemCrash__6A6B6D6E
    bcc RSS0_at2
    jmp Native_RichterToHurtAir
RSS0_at2:
    jsr R_RichterUseItem__6A6B6D6E
    bcc RSS0_at3
    jmp R_RichterAttack__6A6B6D6E
RSS0_at3:
    jsr R_RichterLedgeCheck__6A6B6D6E
    bcc RSS0_at4
    jmp Native_RichterClimbStart
RSS0_at4:
    jsr R_RichterUpHeld__6A6B6D6E
    bcc RSS0_at5
    jmp Native_RichterCrouch
RSS0_at5:
    TST $10, z:zPadHeld
    beq RSS0_at6
    lda #$47
    sta a:OBJ_FRAME
    bra RSS0_at7
RSS0_at6:
    lda a:PlayerStartPose
    beq RSS0_at8
    lda #$47
    sta a:OBJ_FRAME
    bra RSS0_at7
RSS0_at8:
    jsr R_RichterAnimationTick__6A6B6D6E
RSS0_at7:
    ldy #$00                    ; CLY (the flags: the TST next sets them)
    TSTK $20, z:zPadHeld
    bne RSS0_at9
    iny
    TSTK $80, z:zPadHeld
    bne RSS0_at9
    rts
RSS0_at9:
    jmp Native_RichterStartWalk

; RichterStartWalk (01B9:442): Y the facing; walks the way the pad says unless button 1 is held; button 2, backstep.
Native_RichterStartWalk:
    jsr Native_RichterPadOverridesOff
    TSTK $02, z:zPadHeld
    bne RSW_at0
    sty a:OBJ_FACING_LEFT
RSW_at0:
    TSTK $01, z:zPadHeld
    beq RSW_at1
    rts
RSW_at1:
    lda #$01
    sta a:OBJ_STATE
    lda #$00
    sta a:OBJ_SUBSTATE
    TST $02, z:zPadHeld
    bne RSW_at2
    lda #$00
    jmp R_RichterSetAnimation__6A6B6D6E
RSW_at2:
    lda #$32
    jmp R_RichterSetAnimation__6A6B6D6E

; RichterCrouch (01B9:4AE), on into RichterStopMoving (4C0) and RichterStopX (4C6).
Native_RichterCrouch:
    jsr Native_RichterPadOverridesOff
    lda #$02
    sta a:OBJ_STATE
    lda #$03
    sta a:OBJ_SUBSTATE
    lda #$0C
    jsr R_RichterSetAnimation__6A6B6D6E
Native_RichterStopMoving:
    stz a:OBJ_VY_LO
    stz a:OBJ_VY_HI
Native_RichterStopX:
    stz a:OBJ_VX_LO
    stz a:OBJ_VX_HI
    rts

; RichterAttackWithAnimation (01B9:4E4): A the animation; step 1; the whip (slot 3, sound 3), or the item zField93 in
; the first free of slots 5, 8, $0B.
Native_RichterAttackWithAnimation:
    jsr R_RichterSetAnimation__6A6B6D6E
    lda #$01
    sta a:OBJ_SUBSTATE
    lda a:PlayerAttackKind
    bne RAWA_at0
    jsr Native_RichterClearWhip
    lda #$01
    sta a:OBJ_KIND+3
    lda #$03
    jmp R_VecSoundCommand__6A6B6D6E
RAWA_at0:
    lda z:zField93
    TSTK $FF, a:OBJ_KIND+5
    bne RAWA_at1
    ldx #$05
RAWA_at3:
    jsr R_ClearObject__6A6B6D6E
    sta a:OBJ_KIND,x
    rts
RAWA_at1:
    TSTK $FF, a:OBJ_KIND+8
    bne RAWA_at2
    ldx #$08
    bra RAWA_at3
RAWA_at2:
    ldx #$0B
    bra RAWA_at3

; RichterToFall (01B9:521), on into RichterPadOverridesOff (542).
Native_RichterToFall:
    lda #$04
    sta a:OBJ_STATE
    lda #$00
    sta a:OBJ_SUBSTATE
    lda #$10
    jsr R_RichterSetAnimation__6A6B6D6E
    lda #$00
    sta a:OBJ_VY_LO
    lda #$03
    sta a:OBJ_VY_HI
    lda #$04
    sta a:OBJ_WORK_D
    jsr Native_RichterStopX
Native_RichterPadOverridesOff:
    stz a:PadForcedPress
    stz a:PadForcedPressB
    stz z:zFieldD3
    rts

; RichterLedgeHurtA (01B9:54B), RichterLedgeHurtB (01B9:55A): a hurt jump off a ledge, or item 5's crash.
Native_RichterLedgeHurtA:
    jsr Native_RichterPadOverridesOff
    lda z:zField93
    cmp #$05
    beq RLHB_at0
    jsr R_RichterNudgeA__6A6B6D6E
    jmp Native_RichterToHurtAir
Native_RichterLedgeHurtB:
    jsr Native_RichterPadOverridesOff
    lda z:zField93
    cmp #$05
    beq RLHB_at1
    jsr R_RichterNudgeB__6A6B6D6E
    jmp Native_RichterToHurtAir
RLHB_at0:
    lda #$2B
RLHB_at2:
    jsr R_RichterSetAnimation__6A6B6D6E
    jsr Native_RichterStopMoving
    lda #$05
    sta a:OBJ_SUBSTATE
    lda #$60
    sta a:OBJ_LOOP_FLAGS
    rts
RLHB_at1:
    lda #$2C
    bra RLHB_at2

; RichterNudgeBJump (01B9:5C4): the second nudge, then RichterUpWhipLeft's jump (its _at2: to the air, Y speed
; $FAC0).
Native_RichterNudgeBJump:
    jsr R_RichterNudgeB__6A6B6D6E
    jsr Native_RichterToAir
    lda #$C0
    sta a:OBJ_VY_LO
    lda #$FA
    sta a:OBJ_VY_HI
    rts

; RichterToHurtAir (01B9:5F2): the hurt jump, then the reaction zField93 names (HitReactionHandlers); item 5,
; RichterItemCrashFive.
Native_RichterToHurtAir:
    jsr Native_RichterPadOverridesOff
    lda z:zField93
    cmp #$05
    beq Native_RichterItemCrashFive
    lda #$03
    sta a:OBJ_STATE
    lda #$02
    sta a:OBJ_SUBSTATE
    jsr Native_RichterJumpSpeed
    lda #$FF
    sta a:OBJ_ANIM_TIMER
    stz a:OBJ_HITBOX_ON
    lda #$23
    jsr R_RichterSetAnimation__6A6B6D6E
    lda #$65
    jsr R_VecSoundCommand__6A6B6D6E
    lda z:zField93
    asl a
    tax
    jmp (NJ_HitReactionHandlers,x)

; RichterReactFillD (01B9:633), RichterReactFillB (640): slots 5 to $0F given object $0D or $0B.
Native_RichterReactFillD:
    lda #$0D
RRFD_at1:
    ldy #$05
RRFD_at0:
    sta a:OBJ_KIND,y
    iny
    cpy #$10
    bne RRFD_at0
    rts
Native_RichterReactFillB:
    lda #$0B
    bra RRFD_at1

; RichterItemCrashFive (01B9:644).
Native_RichterItemCrashFive:
    jsr Native_RichterStopMoving
    lda #$2A
    jsr R_RichterSetAnimation__6A6B6D6E
    lda #$65
    jsr R_VecSoundCommand__6A6B6D6E
    lda #$00
    sta a:OBJ_STATE
    lda #$02
    sta a:OBJ_SUBSTATE
    lda #$60
    sta a:OBJ_LOOP_FLAGS
    rts

; RichterReactE, 11, 10, 12, 13 (01B9:661-67F): the reaction's object in slot 5.
Native_RichterReactE:
    lda #$0E
RRE_at0:
    sta a:OBJ_KIND+5
    rts
Native_RichterReact11:
    lda #$11
    sta a:OBJ_KIND+5
    lda #$01
    sta a:OBJ_HITBOX_ON
    lda #$60
    sta a:OBJ_ANIM_TIMER
    rts
Native_RichterReact10:
    lda #$10
    bra RRE_at0
Native_RichterReact12:
    lda #$12
    bra RRE_at0
Native_RichterReact13:
    lda #$13
    bra RRE_at0

; RichterToAir (01B9:6C5): state 3, the jump's speed; with right or left held, a jump that way (or a turn's).
Native_RichterToAir:
    stz a:PlayerMayLeaveTop
    stz a:PadForcedPressB
    stz z:zFieldC6
    lda #$03
    sta a:OBJ_STATE
    lda #$00
    sta a:OBJ_SUBSTATE
    jsr Native_RichterJumpSpeed
    ldy #$00                    ; CLY
    lda z:zPadHeld              ; BBS5 (A and N, Z loaded again on every path before they are read)
    and #$20
    bne RTA_at0
    iny
    lda z:zPadHeld              ; BBS7
    and #$80
    bne RTA_at0
    lda #$0A
    jmp R_RichterSetAnimation__6A6B6D6E
RTA_at0:
    lda a:OBJ_FACING_LEFT
    pha
    sty a:OBJ_FACING_LEFT
    lda #$02
    jsr R_RichterSetAnimation__6A6B6D6E
    jsr R_RichterSpeedJump__6A6B6D6E
    pla
    cmp a:OBJ_FACING_LEFT
    bne RTA_at1
    sta a:OBJ_FACING_LEFT
    lda #$80
    sta a:PlayerJumpKind
    rts
RTA_at1:
    sta a:OBJ_FACING_LEFT
    lda #$0A
    jmp R_RichterSetAnimation__6A6B6D6E

; RichterJumpSpeed (01B9:70C), on into RichterLiftThree (71C).
Native_RichterJumpSpeed:
    stz a:PlayerJumpKind
    jsr Native_RichterStopMoving
    lda #$50
    sta a:OBJ_VY_LO
    lda #$FB
    sta a:OBJ_VY_HI
Native_RichterLiftThree:
    lda a:OBJ_Y_LO
    sec
    sbc #$03
    sta a:OBJ_Y_LO
    lda a:OBJ_Y_HI
    sbc #$00
    sta a:OBJ_Y_HI
    cmp #$FF
    beq RLT_at0
    rts
RLT_at0:
    stz a:OBJ_Y_LO
    stz a:OBJ_Y_HI
    rts

; RichterStateWalk (01B9:739): walking: a floor under him or a pixel lower, else a fall; then the first transition
; that applies; then on with the pad, back with button 2, or he stands.
Native_RichterStateWalk:
    jsr Native_RichterReadColumns
    jsr Native_RichterFloorCheck
    bcs RSW2_at0
    inc a:OBJ_Y_LO
    jsr Native_RichterReadColumns
    jsr Native_RichterFloorCheck
    bcs RSW2_at0
    jmp Native_RichterToFall
RSW2_at0:
    jsr R_RichterJumpPressed__6A6B6D6E
    bcc RSW2_at1
    jmp Native_RichterToAir
RSW2_at1:
    jsr R_RichterLandOnFloor__6A6B6D6E
    jsr R_RichterTryItemCrash__6A6B6D6E
    bcc RSW2_at2
    jmp Native_RichterToHurtAir
RSW2_at2:
    jsr R_RichterUseItem__6A6B6D6E
    bcc RSW2_at3
    jmp R_RichterAttack__6A6B6D6E
RSW2_at3:
    jsr R_RichterLedgeCheck__6A6B6D6E
    bcc RSW2_at4
    jmp Native_RichterClimbStart
RSW2_at4:
    jsr R_RichterUpHeld__6A6B6D6E
    bcc RSW2_at5
    jmp Native_RichterCrouch
RSW2_at5:
    jsr R_RichterAnimationTick__6A6B6D6E
    lda a:OBJ_FACING_LEFT
    bne RSW2_at6
    lda z:zPadHeld              ; BBR5 (A, N and Z loaded again on every path before they are read; C, V kept)
    and #$20
    beq RSW2_at7
    bra RSW2_at8
RSW2_at6:
    lda z:zPadHeld              ; BBR7
    and #$80
    beq RSW2_at7
RSW2_at8:
    lda #$00
    sta a:OBJ_ANIMATION
    jmp R_RichterSpeedWalk__6A6B6D6E
RSW2_at7:
    TST $02, z:zPadHeld
    beq Native_RichterStand
    lda a:OBJ_FACING_LEFT
    beq RSW2_at9
    lda z:zPadHeld              ; BBR5
    and #$20
    beq Native_RichterStand
    bra RSW2_at10
RSW2_at9:
    lda z:zPadHeld              ; BBR7
    and #$80
    beq Native_RichterStand
RSW2_at10:
    lda #$32
    sta a:OBJ_ANIMATION
    jmp R_RichterSpeedBackstep__6A6B6D6E

; RichterStand (01B9:7AC): state 0, step 0, animation 1, no speed.
Native_RichterStand:
    stz a:PlayerMayLeaveTop
    stz a:PlayerAttackKind
    lda #$00
    sta a:OBJ_STATE
    lda #$00
    sta a:OBJ_SUBSTATE
    lda #$01
    jsr R_RichterSetAnimation__6A6B6D6E
    jmp Native_RichterStopMoving

; RichterClimbStart (01B9:7C4): takes hold of the ledge RichterLedgeCheck found (X the column, zTemp00 the low
; ledge's X, zTemp01 low or high): state 5 to 8 by the ledge and the terrain, the reach to PlayerClimbReach.
Native_RichterClimbStart:
    jsr Native_RichterPadOverridesOff
    stz z:zFieldC4
    lda #$01
    sta a:PlayerMayLeaveTop
    lda z:zTemp01
    bne RCS_at0
    lda z:zTemp00
    pha
    jsr R_RichterColumnOffset__6A6B6D6E
    clc
    adc a:OBJ_X_LO
    clc
    adc #$08
    sta z:zTemp00
    lda a:OBJ_Y_LO
    clc
    adc #$0A
    jsr Native_RichterReadBelow
    and #$04
    beq RCS_at1
    pla
    sta z:zTemp00
    jsr R_RichterColumnOffset__6A6B6D6E
    sec
    sbc z:zTemp00
    sec
    sbc #$08
    ldx #$05
RCS_at3:
    sta a:PlayerClimbReach
    lda a:OBJ_STATE
    cmp #$01
    beq RCS_at2
    lda #$00
    jsr R_RichterSetAnimation__6A6B6D6E
RCS_at2:
    lda #$02
    sta a:OBJ_SUBSTATE
    stx a:OBJ_STATE
    jmp Native_RichterStopMoving
RCS_at1:
    pla
    sta z:zTemp00
    jsr R_RichterColumnOffset__6A6B6D6E
    sec
    sbc z:zTemp00
    clc
    adc #$07
    clc
    adc #$08
    ldx #$06
    bra RCS_at3
RCS_at0:
    jsr R_RichterColumnOffset__6A6B6D6E
    clc
    adc a:OBJ_X_LO
    clc
    adc #$08
    sta z:zTemp00
    lda a:OBJ_Y_LO
    clc
    adc #$1E
    jsr Native_RichterReadBelow
    and #$04
    beq RCS_at4
    jsr R_RichterColumnOffset__6A6B6D6E
    sec
    sbc a:RichterColumnX,x
    sec
    sbc #$01
    ldx #$07
    bra RCS_at3
RCS_at4:
    jsr R_RichterColumnOffset__6A6B6D6E
    sec
    sbc a:RichterColumnX,x
    clc
    adc #$08
    ldx #$08
    bra RCS_at3

; RichterStateCrouch (01B9:85E): the step's handler (RichterCrouchHandlers).
Native_RichterStateCrouch:
    jsr Native_RichterStepIndex
    jmp (NJ_RichterCrouchHandlers,x)

; RichterCrouchStep0 (01B9:86E): crouched: a fall, a jump, the item crash, an attack, turning with the pad; rising
; when down is let go.
Native_RichterCrouchStep0:
    jsr Native_RichterReadColumns
    jsr R_RichterHasNoFooting__6A6B6D6E
    bcc RCS0_at0
    jmp Native_RichterToFall
RCS0_at0:
    jsr R_RichterLandOnFloor__6A6B6D6E
    jsr R_RichterJumpPressed__6A6B6D6E
    bcc RCS0_at1
    jmp Native_RichterToAir
RCS0_at1:
    jsr R_RichterTryItemCrash__6A6B6D6E
    bcc RCS0_at2
    jmp Native_RichterToHurtAir
RCS0_at2:
    jsr R_RichterUseItem__6A6B6D6E
    bcs Native_RichterCrouchAttack
    jsr R_RichterUpHeld__6A6B6D6E
    bcc RCS0_at3
    lda z:zPadPressed
    and #$A0
    beq RCS0_at4
    cmp #$A0
    beq RCS0_at4
    stz a:OBJ_FACING_LEFT
    cmp #$20
    beq RCS0_at4
    inc a:OBJ_FACING_LEFT
RCS0_at4:
Native_RichterCrouchStep0_A8AA:         ; (the RTS: RichterCrouchHandlers' step 2)
    rts
RCS0_at3:
    lda #$0D
    jsr R_RichterSetAnimation__6A6B6D6E
    lda #$04
    sta a:OBJ_SUBSTATE
    rts

; RichterCrouchAttack (01B9:8B6).
Native_RichterCrouchAttack:
    jsr Native_RichterPadOverridesOff
    stz a:PlayerWhipStruck
    jsr R_RichterFaceByPad__6A6B6D6E
    jsr Native_RichterStopMoving
    lda #$06
    jmp Native_RichterAttackWithAnimation

; RichterOnMarkedFloor (01BA:389): C set when, $10 or more down, the columns read marked ($24), bit 5, or bit 2
; with down held.
Native_RichterOnMarkedFloor:
    lda a:OBJ_Y_LO
    cmp #$10
    bcc ROMF_at0
    lda a:RichterColumnHit
    and #$24
    beq ROMF_at0
    and #$20
    bne ROMF_at1
    TSTK $10, z:zPadHeld
    beq ROMF_at0
ROMF_at1:
Native_RichterOnMarkedFloor_ABA0:       ; (its exits, joined from other routines)
    sec
    rts
ROMF_at0:
Native_RichterOnMarkedFloor_ABA2:
    clc
    rts

; RichterFallGravity (01BA:3CB): $38 more Y speed, falling held at $0700.
Native_RichterFallGravity:
    lda a:OBJ_VY_LO
    clc
    adc #$38
    sta a:OBJ_VY_LO
    lda a:OBJ_VY_HI
    adc #$00
    sta a:OBJ_VY_HI
    bmi RFG_at0
    cmp #$07
    bcc RFG_at0
    stz a:OBJ_VY_LO
RFG_at0:
    rts

; RichterMoveStopped (01BA:62F): A added to his X, the animation stopped, step 0; X the facing.
Native_RichterMoveStopped:
    clc
    adc a:OBJ_X_LO
    sta a:OBJ_X_LO
    lda #$FF
    sta a:OBJ_HURT_TIMER
    stz a:OBJ_SUBSTATE
    ldx a:OBJ_FACING_LEFT
    rts

; RichterClearOthersKeepWhip (01BE:61D): objects 1 to $0F cleared but the whip when its kind is 1; the slow time and
; the pad's overrides off.
Native_RichterClearOthersKeepWhip:
    ldx #$01
RCOKW_at1:
    cpx #$03
    bne RCOKW_at0
    lda a:OBJ_KIND,x
    cmp #$01
    bne RCOKW_at0
    inx
RCOKW_at0:
    jsr R_ClearObject__6A6B6D6E
    inx
    cpx #$10
    bne RCOKW_at1
    stz a:TimeSlowMode
    stz a:PadForcedPress
    stz a:PadForcedPressB
    rts

; ---- richter_hurt.s (01BA:6F3-01BB:5ED; src/rondo/object/richter_hurt.c): the hit reaction, state 9.
Native_RichterReplaceSlotsOneTwo:           ; 01BA:6F3: slots 1 and 2 kind 4 unless kind 1 or 2 (the last on into
    ldx #$01                                ; RichterClearSlotKindFour)
    lda a:OBJ_KIND,x
    cmp #$01
    beq RRS12_at0
    cmp #$02
    beq RRS12_at0
    jsr Native_RichterClearSlotKindFour
RRS12_at0:
    inx
    lda a:OBJ_KIND,x
    cmp #$01
    beq RCSK4_at0
    cmp #$02
    beq RCSK4_at0
Native_RichterClearSlotKindFour:            ; 01BA:70E
    jsr R_ClearObject__6A6B6D6E
    lda #$04
    sta a:OBJ_KIND,x
RCSK4_at0:
    rts

Native_RichterStateHurt:                    ; 01BB:227: the step's handler (RichterHurtSteps)
    jsr Native_RichterStepIndex
    jmp (NJ_RichterHurtSteps,x)

; RichterHurtStart (01BB:245): the hit's start: on the floor if there is one, the pad's overrides and holds off, the
; knock's side, kinds 3 and 4 apart, else stopped and the start by the state he was hit in (RichterHurtByState).
Native_RichterHurtStart:
    jsr Native_RichterReadColumns
    jsr Native_RichterFloorCheck
    bcs RHS_at0
    inc a:OBJ_Y_LO
    jsr Native_RichterReadColumns
    jsr Native_RichterFloorCheck
    bcc RHS_at1
RHS_at0:
    jsr R_RichterLandOnFloor__6A6B6D6E
RHS_at1:
    jsr Native_RichterPadOverridesOff
    stz a:PlayerAttackKind
    stz a:PlayerHeld
    stz a:PlayerHeldCount
    stz a:PlayerSlowTimerLo
    stz a:PlayerSlowTimerHi
    stz a:PlayerJumpKind
    lda a:OBJ_FACING_LEFT
    sta a:OBJ_WORK_L
    lda a:OBJ_HIT_TAKEN
    and #$07
    cmp #$06
    bne RHS_at2
    lda #$02
    sta a:OBJ_HIT_TAKEN
    bra RHS_at3
RHS_at2:
    stz a:OBJ_WORK_L
    ldx a:OBJ_WORK_O
    lda a:OBJ_X_HI,x
    beq RHS_at4
    bpl RHS_at3
    inc a:OBJ_WORK_L
    bra RHS_at3
RHS_at4:
    lda a:OBJ_X_LO,x
    cmp a:OBJ_X_LO
    bcs RHS_at3
    inc a:OBJ_WORK_L
RHS_at3:
    lda a:OBJ_HIT_TAKEN
    and #$07
    cmp #$03
    bne RHS_at5
    jmp R_RichterHurtKindThree__6A6B6D6E
RHS_at5:
    cmp #$04
    bne RHS_at6
    jmp Native_RichterHurtKindFour
RHS_at6:
    jsr Native_RichterStopMoving
    lda a:OBJ_WORK_G
    asl a
    tax
    jmp (NJ_RichterHurtByState,x)

Native_RichterHurtFromStand:                ; 01BB:2DB, on into RichterHurtKnockUp
    lda a:OBJ_WORK_H
    cmp #$01
    beq Native_RichterHurtKnockUp
    lda a:OBJ_HIT_TAKEN
    and #$03
    cmp #$01
    beq Native_RichterHurtDown
Native_RichterHurtKnockUp:                  ; 01BB:2EB
    lda #$00
    sta a:OBJ_VY_LO
    lda #$FC
    sta a:OBJ_VY_HI
    lda #$02
    sta a:OBJ_SUBSTATE
    lda #$46
    sta a:OBJ_FRAME
    jmp Native_RichterHitSoundAndEffects
Native_RichterHurtDown:                     ; 01BB:302
    lda #$06
    sta a:OBJ_SUBSTATE
    lda #$1E
    jsr R_RichterSetAnimation__6A6B6D6E
    jmp Native_RichterHitSoundAndEffects
Native_RichterHurtFromCrouch:               ; 01BB:30F
    lda a:OBJ_WORK_H
    bne Native_RichterHurtKnockUp
    lda a:OBJ_HIT_TAKEN
    and #$03
    cmp #$01
    bne RHFC_at0
    lda #$0B
    bra RHFC_at1
RHFC_at0:
    lda #$01
RHFC_at1:
    sta a:OBJ_SUBSTATE
    lda #$72
    sta a:OBJ_FRAME
    lda #$08
    sta a:OBJ_WORK_I
    jmp Native_RichterHitSoundAndEffects
Native_RichterHurtInAir:                    ; 01BB:333
    jsr Native_RichterHurtKnockUp
    lda #$00
    sta a:OBJ_VY_LO
    lda #$FD
    sta a:OBJ_VY_HI
    rts
Native_RichterHurtClimbKindFive:            ; 01BB:341
    TSTK $01, a:OBJ_WORK_G
    bne RHCK5_at0
    jsr R_RichterNudgeB__6A6B6D6E
    bra RHCK5_at1
RHCK5_at0:
    jsr R_RichterNudgeA__6A6B6D6E
RHCK5_at1:
    jsr Native_RichterHurtKnockUp
    lda #$00
    sta a:OBJ_VY_LO
    lda #$FB
    sta a:OBJ_VY_HI
    rts

; RichterHitSoundAndEffects (01BB:383): with no effect bit ($60), the hit's sound; on into RichterHitEffects (38E):
; the first of bits 4, 5, 6 of OBJ_HIT_TAKEN: the companions, being held, the slow time; their hit scripts.
Native_RichterHitSoundAndEffects:
    TSTK $60, a:OBJ_HIT_TAKEN
    bne Native_RichterHitEffects
    lda #$62
    jsr R_VecSoundCommand__6A6B6D6E
Native_RichterHitEffects:
    TSTK $10, a:OBJ_HIT_TAKEN
    bne RHE_at0
    TSTK $20, a:OBJ_HIT_TAKEN
    bne RHE_at1
    TSTK $40, a:OBJ_HIT_TAKEN
    bne RHE_at2
    stz a:OBJ_HIT_TAKEN
    rts
RHE_at0:
    ldx #$01
    jsr R_ClearObject__6A6B6D6E
    inx
    jsr R_ClearObject__6A6B6D6E
    lda #$01
    sta a:OBJ_KIND+1
    sta a:OBJ_KIND+2
    lda #$0A
    sta a:OBJ_ANIM_TIMER+1
    lda #$0A
RHE_at3:
    stz a:OBJ_HIT_TAKEN
    jmp Native_RichterStartHitScript
RHE_at1:
    lda #$12
    jsr R_VecSoundCommand__6A6B6D6E
    inc a:PlayerHeld
    lda #$01
    bra RHE_at3
RHE_at2:
    lda #$24
    jsr R_VecSoundCommand__6A6B6D6E
    lda #$FF
    sta a:PlayerSlowTimerLo
    lda #$01
    sta a:PlayerSlowTimerHi
    lda #$17
    bra RHE_at3

Native_RichterHurtKindFour:                 ; 01BB:439: thrown up and back, then as RichterHurtKindThree's end
    ldx a:OBJ_WORK_G
    lda #$80
    sta a:OBJ_VY_LO
    lda #$F9
    sta a:OBJ_VY_HI
    jsr Native_RichterLiftThree
    lda #$80
    sta a:OBJ_VX_LO
    lda #$03
    sta a:OBJ_VX_HI
    lda #$09
    jmp E_0DDC15_B415__6A6B6D6E ; RichterHurtKindThree_at2

; RichterHurtKnocked (01BB:4ED): knocked back: falling, the floor or the marked floor under him; on into
; RichterHurtLandSound (52C).
Native_RichterHurtKnocked:
    jsr Native_RichterKnockSpeedXFromHit
    lda a:OBJ_VY_HI
    bmi RHK_at0
    jsr Native_RichterReadColumns
    jsr Native_RichterFloorCheck
    bcc RHK_at1
    jsr Native_RichterSolidUnderColumn
    bne RHK_at1
    lda a:PlayerHeld
    bne RHK_at2
    lda #$07
    sta a:OBJ_VY_HI
    jmp R_RichterLandOnColumn__6A6B6D6E
RHK_at1:
    jsr Native_RichterOnMarkedFloor
    bcc RHK_at3
    jmp Native_RichterHurtLandOnMarked
RHK_at3:
    jsr R_RichterOnMarkedUnderFeet__6A6B6D6E
    bcc RHK_at4
    jmp Native_RichterHurtLandOnMarkedFeet
RHK_at4:
    jsr R_RichterDebrisOnMarkedColumns__6A6B6D6E
RHK_at0:
    jmp Native_RichterFallGravity
RHK_at2:
    lda #$02
    sta a:OBJ_VY_HI
    jsr R_RichterLandOnColumn__6A6B6D6E
Native_RichterHurtLandSound:                ; 01BB:52C
    jsr Native_RichterReplaceSlotsOneTwo
    lda #$4A
    jmp R_VecSoundCommand__6A6B6D6E
Native_RichterHurtLandOnMarked:             ; 01BB:534
    lda a:PlayerHeld
    bne RHLMF_at0
    lda #$07
    sta a:OBJ_VY_HI
    jmp R_RichterLandOnMarked__6A6B6D6E
Native_RichterHurtLandOnMarkedFeet:         ; 01BB:541
    lda a:PlayerHeld
    bne RHLMF_at1
    lda #$07
    sta a:OBJ_VY_HI
    jmp R_RichterLandOnMarkedFeet__6A6B6D6E
RHLMF_at0:                                  ; (held: the landing's sound twice, as the original)
    lda #$02
    sta a:OBJ_VY_HI
    jsr Native_RichterHurtLandSound
    bra Native_RichterHurtLandSound
RHLMF_at1:
    lda #$02
    sta a:OBJ_VY_HI
    jsr Native_RichterHurtLandSound
    bra Native_RichterHurtLandSound
Native_RichterKnockSpeedXFromHit:           ; 01BB:562, on into RichterKnockSpeedX (565)
    lda a:OBJ_WORK_L
    jmp R_RichterKnockSpeedX__6A6B6D6E
Native_RichterHurtSlideStart:               ; 01BB:574, on into RichterHurtSlide
    jsr Native_RichterKnockSpeedXFromHit
Native_RichterHurtSlide:                    ; 01BB:576
    jsr Native_RichterFloorCheck
    bcs RHSL_at0
    inc a:OBJ_Y_LO
    jsr Native_RichterReadColumns
    jsr Native_RichterFloorCheck
    bcs RHSL_at0
    jmp Native_RichterToFall
RHSL_at0:
    jsr R_RichterLandOnFloor__6A6B6D6E
    dec a:OBJ_WORK_I
    beq Native_RichterHurtToCrouch
    rts
Native_RichterHurtToCrouch:                 ; 01BB:592
    lda #$0E
    sta a:OBJ_FRAME
    lda #$FF
    sta a:OBJ_HURT_TIMER
    jsr Native_RichterStopMoving
    lda #$02
    sta a:OBJ_STATE
    lda #$00
    sta a:OBJ_SUBSTATE
    rts
Native_RichterHurtHoldFrame:                ; 01BB:5D7: held: the frame kept while the animation runs, then he stands
    lda a:OBJ_FRAME
    pha
    jsr R_RichterAnimationTick__6A6B6D6E
    pla
    sta a:OBJ_FRAME
    lda a:OBJ_HURT_TIMER
    cmp #$FF
    beq RHHF_at0
    rts
RHHF_at0:
    jmp Native_RichterStand
Native_RichterHurtDownStep:                 ; 01BB:5ED
    jsr Native_RichterFloorCheck
    bcs RHDS_at0
    inc a:OBJ_Y_LO
    jsr Native_RichterReadColumns
    jsr Native_RichterFloorCheck
    bcs RHDS_at0
    jmp Native_RichterToFall
RHDS_at0:
    jsr R_RichterLandOnFloor__6A6B6D6E
    lda a:PlayerHeld
    bne Native_RichterHurtHoldFrame
    jsr R_RichterAnimationRunning__6A6B6D6E
    beq RHDS_at1
    rts
RHDS_at1:
    jmp Native_RichterStand

; BBS / BBR (the HuC6280's branch on a zero-page bit) with A and every flag kept: the bit tested, A and the flags
; taken back, then the branch.
.macro BBSK mask, zp, target
    .local no
    php
    pha
    lda z:zp
    and #mask
    beq no
    pla
    plp
    jmp target
no:
    pla
    plp
.endmacro
.macro BBRK mask, zp, target
    .local no
    php
    pha
    lda z:zp
    and #mask
    bne no
    pla
    plp
    jmp target
no:
    pla
    plp
.endmacro

; ---- player_terrain.s (01BA:248-01BC:3C1; src/rondo/object/player_terrain.c): his terrain reads and ledges.
Native_RichterReadUnderFeet:                ; 01BA:248: the terrain $1E below him
    lda a:OBJ_X_LO
    sta z:zTemp00
    lda a:OBJ_Y_LO
    clc
    adc #$1E
    jmp Native_RichterReadBelow
Native_RichterReadAbove:                    ; 01BB:6D2: row A on the screen above (C set: still on the map)
    sta z:zTemp02
    lda #$00                    ; CLA (C kept for the ADC)
    adc #$FF
    sta z:zTemp03
    beq :+
    jmp Native_RichterReadBelow_B6E8
:   jmp Native_RichterReadBelow_B6E3
Native_RichterReadOnScreen:                 ; 01BB:6EA: row A on his screen
    sta z:zTemp02
    lda #$00                    ; CLA (C kept for the ADC)
    adc a:OBJ_Y_HI
    sta z:zTemp03
    jmp Native_RichterReadBelow_B6E3
Native_RichterReadIfOnPage:                 ; 01BB:6F4
    beq :+
    jmp Native_RichterReadBelow_B6E8
:   jmp E_126806_8006__6A6B6D6E ; StageVecTerrainTileRead
Native_RichterUpHeld:                       ; 01BC:068: C up held (bit 6); the C's bool: C alone passes on
    lda z:zPadHeld
    and #$40
    bne RUH_at0
    clc
    rts
RUH_at0:
    sec
    rts
Native_RichterJumpOrClimb:                  ; 01BC:06F: a jump pressed; with up held, the ladder; on into
    jsr Native_RichterJumpPressed           ; RichterJumpPressed
    bcc RJP_at0
    stz a:PadForcedPressB
    TSTK $40, z:zPadHeld
    beq RJP_at1
    jmp Native_RichterLadderCheck
Native_RichterJumpPressed:                  ; 01BC:07E: C button 1 just pressed (bit 0); the C's bool: C alone
    lda z:zPadPressed                       ; passes on
    and #$01
    bne RJP_at1
RJP_at0:
    clc
    rts
RJP_at1:
    sec
    rts
Native_RichterHasNoFooting:                 ; 01BC:085
    jsr Native_RichterFloorCheck
    bcc RHNF_at0
    jsr Native_RichterSolidUnderColumn
    beq RHNF_at1
RHNF_at0:
    sec
    rts
RHNF_at1:
    clc
    rts

; RichterLadderCheck (01BC:093): a ladder under him: from $18 below, eight pixels at a time, the first cell without
; terrain bit 0, then the cell above it with bits 0 and 2 clear.
Native_RichterLadderCheck:
    lda a:CameraMode
    cmp #$01
    beq RLC_at0
    lda a:CameraMode
    cmp #$18
    beq RLC_at1
    lda a:OBJ_Y_HI
    bne RLC_at0
    lda a:OBJ_Y_LO
    cmp #$B0
    bcs RLC_at0
    lda #$18
    sta z:zTemp10
    stz z:zTemp11
    jsr Native_RichterLadderPoint
    bne RLC_at0
    jsr E_126806_8006__6A6B6D6E ; StageVecTerrainTileRead
    and #$01
    bne RLC_at0
    bra RLC_at2
RLC_at4:
    jsr Native_RichterLadderPoint
    bne RLC_at0
    jsr E_126806_8006__6A6B6D6E
    and #$01
    bne RLC_at3
RLC_at2:
    lda #$08
    clc
    adc z:zTemp10
    sta z:zTemp10
    bcs RLC_at0
    bra RLC_at4
RLC_at3:
    lda #$F8
    clc
    adc z:zTemp10
    sta z:zTemp10
    lda #$FF
    adc z:zTemp11
    sta z:zTemp11
    jsr Native_RichterLadderPoint
    jsr E_126806_8006__6A6B6D6E
    and #$05
    beq RLC_at1
    bra RLC_at0
RLC_at1:
    sec
    rts
RLC_at0:
    clc
    rts
Native_RichterLadderPoint:                  ; 01BC:0F2: zTemp00-03 his X and his Y plus zTemp10-11
    lda a:OBJ_X_LO
    sta z:zTemp00
    stz z:zTemp01
    lda a:OBJ_Y_LO
    clc
    adc z:zTemp10
    sta z:zTemp02
    lda a:OBJ_Y_HI
    adc z:zTemp11
    sta z:zTemp03
    rts

; RichterLedgeCheck (01BC:241), RichterLedgeLow (250), RichterLedgeHigh (264): a ledge to climb, low then high.
Native_RichterLedgeCheck:
    TSTK $01, z:zPlayerPush
    bne RLGC_at0
    jsr Native_RichterLedgeLow
    bcs RLGH_at0
    jsr Native_RichterLedgeHigh
    bcs RLGH_at0
RLGC_at0:
    clc
    rts
Native_RichterLedgeLow:
    jsr Native_RichterLowColumnsBlocked
    beq RLGC_at0
    and #$20
    beq RLGL_at0
    cpx #$02
    bne RLGL_at1
RLGL_at0:
    BBRK $10, zPadHeld, RLGC_at0
RLGL_at1:
    stz z:zTemp01
    sec
    rts
Native_RichterLedgeHigh:
    jsr Native_RichterColumnsBlocked
    beq RLGC_at0
    and #$20
    beq RLGH_at1
    cpx #$02
    bne RLGH_at2
RLGH_at1:
    BBRK $40, zPadHeld, RLGC_at0
RLGH_at2:
    lda #$01
    sta z:zTemp01
RLGH_at0:
    sec
    rts
Native_RichterLandOnFloor:                  ; 01BC:27A
    jsr Native_RichterFloorCheck
    bcc :+
    jmp Native_RichterLiftByColumn
:   rts
Native_RichterColumnsBlocked:               ; 01BC:2AD: the first of the first two columns read with bits $24
    ldx #$00                    ; CLX (the LDA next sets the flags)
RCB_at1:
    lda a:RichterColumnHit,x
    and #$24
    beq RCB_at0
    rts
RCB_at0:
    inx
    cpx #$02
    bne RCB_at1
    rts
Native_RichterFloorOddScreen:               ; 01BC:2BC: on an odd screen, column 0 at depth 0, then RichterFloorCheck's
    php                                     ; end with the flags as they came
    ldx #$00                    ; CLX
    plp
    stz a:RichterColumnRow,x
    jmp Native_RichterFloorCheck_BAE1
Native_RichterLowColumnsBlocked:            ; 01BC:2FF: the two low columns, $12 below him
    php
    ldx #$00                    ; CLX
    plp
RLCB_at1:
    jsr R_RichterColumnOffset__6A6B6D6E
    clc
    adc a:OBJ_X_LO
    sta z:zTemp00
    lda a:OBJ_Y_LO
    clc
    adc #$12
    jsr Native_RichterReadBelow
    and #$24
    beq RLCB_at0
    rts
RLCB_at0:
    inx
    cpx #$02
    bne RLCB_at1
    rts
Native_RichterWallPushed:                   ; 01BC:367
    lda z:zPlayerPushDepth
    sta z:zTemp00
    lda #$02
    rts

; RichterFloor (01BC:3C1): the floor under him found and stood on (lifted out by the column's depth, not above the
; map's top); A 1 on a floor, 0 when none or a push carries him.
Native_RichterFloor:
    lda a:PlayerMayLeaveTop
    bne RFL_at0
    jsr Native_RichterReadColumns
    jsr Native_RichterFloorCheck
    bcc RFL_at0
    jsr R_RichterColumnOffset__6A6B6D6E
    clc
    adc a:OBJ_X_LO
    sta z:zTemp00
    lda a:OBJ_Y_LO
    clc
    adc #$0E
    jsr Native_RichterReadBelow
    and #$81
    beq RFL_at1
    bmi RFL_at1
    bra RFL_at0
RFL_at1:
    stz z:zTemp10
    lda a:RichterColumnRow,x
    bpl RFL_at2
    dec z:zTemp10
RFL_at2:
    lda a:OBJ_Y_LO
    sec
    sbc a:RichterColumnRow,x
    sta a:OBJ_Y_LO
    lda a:OBJ_Y_HI
    sbc z:zTemp10
    sta a:OBJ_Y_HI
    bmi RFL_at3
    TST $20, z:zPlayerPush
    bne RFL_at0
    lda #$01
    rts
RFL_at0:
    lda #$00
    rts
RFL_at3:
    lda #$02
    sta a:OBJ_Y_LO
    stz a:OBJ_Y_HI
    lda #$01
    rts

; ---- player_input.s (01BB:611-01BC:1EC; src/rondo/object/player_input.c): the pad, the animation tick, items.
Native_RichterReadPad:                      ; 01BB:611: held, the four-frame history, pressed (bit 0 only after
    lda z:zPadHeld                          ; four frames held off)
    sta z:zPadPrevious
    lda a:PadHistory+2
    sta a:PadHistory+3
    lda a:PadHistory+1
    sta a:PadHistory+2
    lda a:PadHistory
    sta a:PadHistory+1
    lda a:BiosPadState
    sta a:PadHistory
    sta z:zPadHeld
    eor a:PadHistory+3
    and a:PadHistory+2
    and a:PadHistory+1
    and a:PadHistory
    and #$01
    sta z:zTemp00
    lda z:zPadHeld
    eor z:zPadPrevious
    and z:zPadHeld
    and #$FE
    ora z:zTemp00
    sta z:zPadPressed
    rts
Native_RichterClearPadOverrides:            ; 01BB:64C
    stz a:PadOverrides
    stz a:PadOverrides+1
    stz a:PadOverrides+2
    stz a:PadOverrides+3
    rts
Native_RichterAnimationWait:                ; 01BB:659: while his animation runs, the caller's caller resumes
    jsr Native_RichterAnimationRunning
    beq RAW_at0
    pla
    pla
RAW_at0:
    rts
Native_RichterAnimationRunning:             ; 01BB:660
    jsr Native_RichterAnimationTick
    lda a:OBJ_HURT_TIMER
    cmp #$FF
    rts
Native_RichterAnimationTick:                ; 01BB:669
    lda a:OBJ_HURT_TIMER
    cmp #$FF
    bne RAT_at0
    rts
RAT_at0:
    dec a:OBJ_HURT_TIMER
    beq :+
    jmp E_0DDE93_B693__6A6B6D6E ; RichterSetAnimation_at0
:   inc a:OBJ_ANIMATION_AT
    jmp E_0DDE81_B681__6A6B6D6E ; RichterSetAnimation_at1
Native_RichterFaceByPad:                    ; 01BB:7CA
    lda z:zPadHeld
    and #$A0
    bne RFBP_at0
    rts
RFBP_at0:
    stz a:OBJ_FACING_LEFT
    and #$20
    beq RFBP_at1
    rts
RFBP_at1:
    inc a:OBJ_FACING_LEFT
    rts
Native_RichterNoteItemPress:                ; 01BB:7DD
    TSTK $04, z:zPadPressed
    bne RNIP_at0
    rts
RNIP_at0:
    lda #$04
    sta a:PadForcedPress
    rts
Native_RichterLatchButtons:                 ; 01BC:109, on into RichterLatchBits
    lda z:zPadPressed
    and #$02
    jsr Native_RichterLatchBits
    lda z:zPadPressed
    and #$01
Native_RichterLatchBits:                    ; 01BC:113
    ora a:PadForcedPressB
    sta a:PadForcedPressB
    rts
Native_RichterUseItemOrUpPress:             ; 01BC:11A, on into RichterUseItem
    jsr Native_RichterUseItem
    bcc RUIU_at0
    rts
RUIU_at0:
    BBRK $02, zPadHeld, RUI_at0
    TSTK $10, z:zPadPressed
    beq RUI_at0
    jmp R_RichterUseItemPaid__6A6B6D6E
Native_RichterUseItem:                      ; 01BC:129, on into RichterUseItemPaid (134)
    BBSK $02, zPadPressed, RUI_at1
RUI_at0:
    clc
    rts
RUI_at1:
    lda z:zPadHeld
    and #$10
    bne :+
    jmp E_0DE13D_B93D__6A6B6D6E ; RichterUseItemPaid_at0
:   jmp R_RichterUseItemPaid__6A6B6D6E
Native_RichterUseItemSix:                   ; 01BC:1B1, on into RichterUseItemSeven
    jsr Native_RichterFindItemOut
    beq :+
    jmp E_0DE13D_B93D__6A6B6D6E ; RichterUseItemPaid_at0
:   lda a:PlayerItemFirstUse
    beq RUI6_at0
    lda #$54
    ldx #$06
    jsr R_VecStartListChannelKind2__6A6B6D6E
    lda #$07
    ldx #$06
    jsr R_VecStartScriptSlotKind1__6A6B6D6E
    stz a:PlayerItemFirstUse
RUI6_at0:
    jmp E_0DE19D_B99D__6A6B6D6E ; RichterUseThrownItem_at1
Native_RichterUseItemSeven:                 ; 01BC:1CD, on into RichterFindItemOut
    lda a:OBJ_KIND+5
    beq RUI7_out
    lda a:OBJ_KIND+8
    beq RUI7_out
    lda a:OBJ_KIND+11
    beq RUI7_out
    jmp E_0DE13D_B93D__6A6B6D6E ; RichterUseItemPaid_at0
RUI7_out:
    jmp E_0DE19D_B99D__6A6B6D6E ; RichterUseThrownItem_at1
Native_RichterFindItemOut:                  ; 01BC:1DF: the first of slots 5 to $0F in use (Y; Z clear), or Y $10
    ldy #$05
RFIO_at1:
    lda a:OBJ_KIND,y
    bne RFIO_at0
    iny
    cpy #$10
    bne RFIO_at1
RFIO_at0:
    rts
Native_RichterUseItemEight:                 ; 01BC:1EC
    jsr Native_RichterFindItemOut
    beq RUI8_at0
    jmp E_0DE13D_B93D__6A6B6D6E ; RichterUseItemPaid_at0
RUI8_at0:
    lda a:PlayerItemFirstUse
    beq RUI6_at0
    lda #$53
    ldx #$06
    jsr R_VecStartListChannelKind2__6A6B6D6E
    lda #$15
    ldx #$06
    jsr R_VecStartScriptSlotKind1__6A6B6D6E
    stz a:PlayerItemFirstUse
    bra RUI6_at0

; ---- richter_fall.s (01BA:308-68B; src/rondo/object/richter_fall.c): in the air, landing.
Native_RichterAirTurnStill:                 ; 01BA:308: still in the air: a turn with the pad; on into
    lda a:OBJ_FACING_LEFT                   ; RichterAirTurnSpeed (31F)
    bne Native_RichterAirTurnFacingLeft
    TSTK $20, z:zPadHeld
    beq :+
    jmp R_RichterAirTurnSpeed__6A6B6D6E
:   TSTK $80, z:zPadHeld
    bne RATS_at0
    rts
RATS_at0:
    inc z:zFieldC6
    lda #$01
    sta a:OBJ_FACING_LEFT
    jmp R_RichterAirTurnSpeed__6A6B6D6E
Native_RichterAirTurnFacingLeft:            ; 01BA:338
    TSTK $80, z:zPadHeld
    beq :+
    jmp R_RichterAirTurnSpeed__6A6B6D6E
:   TSTK $20, z:zPadHeld
    bne RATF_at0
    rts
RATF_at0:
    inc z:zFieldC6
    stz a:OBJ_FACING_LEFT
    jmp R_RichterAirTurnSpeed__6A6B6D6E
Native_RichterAirControl:                   ; 01BA:34B: moving: a turn against the way he goes, once
    lda a:OBJ_VX_HI
    ora a:OBJ_VX_LO
    beq Native_RichterAirTurnStill
    lda a:OBJ_VX_HI
    bmi RAC_at0
    lda a:OBJ_FACING_LEFT
    beq RAC_at1
    rts
RAC_at1:
    TSTK $80, z:zPadHeld
    bne RAC_at2
    rts
RAC_at2:
    lda #$01
    sta a:OBJ_FACING_LEFT
    bra RAC_at3
RAC_at0:
    lda a:OBJ_FACING_LEFT
    bne RAC_at4
    rts
RAC_at4:
    TSTK $20, z:zPadHeld
    bne RAC_at5
    rts
RAC_at5:
    stz a:OBJ_FACING_LEFT
RAC_at3:
    inc z:zFieldC6
    TSTK $01, z:zPadHeld
    bne RAC_at6
    rts
RAC_at6:
    jmp R_RichterAirTurnSpeed__6A6B6D6E
Native_RichterOnMarkedUnderFeet:            ; 01BA:3A4: as RichterOnMarkedFloor, for the cell under his feet
    lda a:OBJ_Y_LO
    cmp #$10
    bcs :+
    jmp Native_RichterOnMarkedFloor_ABA2
:   jsr Native_RichterReadUnderFeet
    and #$24
    bne :+
    jmp Native_RichterOnMarkedFloor_ABA2
:   and #$20
    bne ROMUF_at0
    TSTK $10, z:zPadHeld
    bne ROMUF_at0
    jmp Native_RichterOnMarkedFloor_ABA2
ROMUF_at0:
    jmp Native_RichterOnMarkedFloor_ABA0
Native_RichterStateAir:                     ; 01BA:3BD: the step's handler (RichterAirSteps)
    jsr Native_RichterStepIndex
    jmp (NJ_RichterAirSteps,x)

; RichterAirStep0 (01BA:3E6): in the air: a knock-back from a jump's first steps, the air turn, then down onto a
; floor, a marked floor or the mark under his feet, or on falling; the item, the attack.
Native_RichterAirStep0:
    lda a:PlayerJumpKind
    bne RAS0_at0
    lda a:OBJ_VX_HI
    beq RAS0_at1
    lsr a
    ror a
    eor a:OBJ_FACING_LEFT
    and #$01
    beq RAS0_at0
RAS0_at1:
    lda a:OBJ_ANIMATION_AT
    cmp #$02
    bcs RAS0_at0
    dec a
    beq RAS0_at2
    lda a:OBJ_HURT_TIMER,x
    cmp #$08
    bcs RAS0_at0
RAS0_at2:
    lda z:zPadPressed
    and #$01
    beq RAS0_at0
    jmp R_RichterKnockBack__6A6B6D6E
RAS0_at0:
    lda z:zFieldC6
    bne RAS0_at3
    jsr Native_RichterAirControl
RAS0_at3:
    lda a:OBJ_VY_HI
    bmi RAS0_at4
    jsr Native_RichterReadColumns
    jsr Native_RichterFloorCheck
    bcc RAS0_at5
    jsr Native_RichterSolidUnderColumn
    bne RAS0_at5
    jmp Native_RichterLandOnColumn
RAS0_at5:
    jsr Native_RichterOnMarkedFloor
    bcc RAS0_at6
    jmp R_RichterLandOnMarked__6A6B6D6E
RAS0_at6:
    jsr Native_RichterOnMarkedUnderFeet
    bcc RAS0_at7
    jmp Native_RichterLandOnMarkedFeet
RAS0_at7:
    jsr Native_RichterDebrisOnMarkedColumns
RAS0_at4:
    jsr Native_RichterFallGravity
    jsr Native_RichterAnimationTick
    jsr Native_RichterNoteItemPress
    jsr Native_RichterUseItem
    bcc :+
    jmp R_RichterAirAttack__6A6B6D6E
:   rts
Native_RichterLandOnColumn:                 ; 01BA:451, on into RichterLand (457)
    jsr Native_RichterLiftByColumn
    stz a:PlayerWhipStruck
Native_RichterLand:
    lda a:OBJ_VY_HI
    cmp #$07
    beq Native_RichterLandHard
    lda a:OBJ_SUBSTATE
    cmp #$01
    bne RLD_at0
    jmp R_RichterLandAttacking__6A6B6D6E
RLD_at0:
    lda a:PlayerJumpKind
    bpl RLD_at1
    jmp Native_RichterStand
RLD_at1:
    bne Native_RichterLandHard
    jmp Native_RichterStand
Native_RichterLandHard:                     ; 01BA:485: a hard landing: the crouch's state $0A, or a knock
    jsr Native_RichterPadOverridesOff
    jsr Native_RichterReplaceSlotsOneTwo
    lda a:PlayerAttackKind
    beq :+
    jmp R_RichterLandAttacking__6A6B6D6E
:   lda #$02
    jsr R_VecSoundCommand__6A6Bxxxx
    lda a:OBJ_SUBSTATE
    cmp #$01
    beq RLH_at0
RLH_at3:
    lda #$0A
    sta a:OBJ_STATE
    lda #$00
    sta a:OBJ_SUBSTATE
    lda #$07
    jsr R_RichterSetAnimation__6A6B6D6E
    lda a:PlayerJumpKind
    stz a:PlayerJumpKind
    and #$01
    bne RLH_at1
    jmp Native_RichterStopMoving
RLH_at1:
    TSTK $01, z:zPlayerPush
    beq RLH_at2
    jmp Native_RichterStopMoving
RLH_at2:
    stz a:OBJ_VY_LO
    stz a:OBJ_VY_HI
    lda a:OBJ_FACING_LEFT
    jmp R_RichterKnockSpeedX__6A6B6D6E
RLH_at0:
    lda #$06
    sta a:OBJ_ANIMATION
    jsr Native_RichterAnimationRunning
    beq RLH_at3
    lda #$02
    sta a:OBJ_STATE
    jsr Native_RichterStopMoving
    lda #$10
    sta a:OBJ_WORK_E
    lda #$40
    sta a:OBJ_WORK_F
    rts
Native_RichterLandOnMarkedFeet:             ; 01BA:514: his Y 8 below where the read met the mark, then as
    lda a:OBJ_Y_LO                          ; RichterLandOnMarked (its _at0, $AD2C)
    clc
    adc #$08
    sec
    sbc z:zTemp02
    sta a:OBJ_Y_LO
    jmp E_0DD52C_AD2C__6A6B6D6E
Native_RichterDebrisOnMarkedColumns:        ; 01BA:68B: a column read with bit 3: the sound, slot 1's kind-1
    lda a:RichterColumnHit                  ; companions cleared (hit script 8), debris $10 below him
    ora a:RichterColumnHit+1
    ora a:RichterColumnHit+2
    and #$08
    bne RDMC_at0
    rts
RDMC_at0:
    lda #$23
    jsr R_VecSoundCommand__6A6Bxxxx
    ldx #$02
RDMC_at2:
    lda a:OBJ_KIND,x
    dec a
    bne RDMC_at1
    jsr R_ClearObject__6A6B6D6E
    lda #$08
    jsr Native_RichterStartHitScript
RDMC_at1:
    dex
    bne RDMC_at2
    lda a:OBJ_Y_LO
    pha
    clc
    adc #$10
    sta a:OBJ_Y_LO
    lda a:OBJ_Y_HI
    pha
    adc #$00
    sta a:OBJ_Y_HI
    php
    lda #$00                    ; CLA, the flags kept
    plp
    jsr R_RichterStartDebrisBurst__6A6B6D6E
    pla
    sta a:OBJ_Y_HI
    pla
    sta a:OBJ_Y_LO
    rts

; ---- richter_climb.s (01BA:754, 01BB:1B3-1C8): the ledge climb's states.
Native_RichterStateClimbLow:                ; 01BA:754 (RichterClimbLowSteps)
    jsr Native_RichterStepIndex
    jmp (NJ_RichterClimbLowSteps,x)
Native_RichterClimbStandTimer:              ; 01BB:1B3
    jmp Native_RichterStandStep2Timer
Native_RichterStateClimbHigh:               ; 01BB:1B6 (RichterClimbHighSteps)
    jsr Native_RichterStepIndex
    jmp (NJ_RichterClimbHighSteps,x)
Native_RichterClimbHighStep0:               ; 01BB:1C8
    jsr R_RichterClimbStepSpeed__6A6B6D6E
    jsr Native_RichterLatchButtons
    jsr Native_RichterJumpOrClimb
    bcc RCHS_at0
    jmp R_RichterUpWhipRight__6A6B6D6E
RCHS_at0:
    lda a:OBJ_HURT_TIMER
    cmp #$FF
    beq RCHS_at1
    rts
RCHS_at1:
    lda #$33
    sta a:OBJ_FRAME
    lda a:OBJ_STATE
    sec
    sbc #$07
    tay
    lda #$01
    sta a:PadOverrides+2,y
    jsr R_RichterTryItemCrash__6A6B6D6E
    bcc RCHS_at2
    jmp Native_RichterLedgeHurtB
RCHS_at2:
    jsr Native_RichterUseItemOrUpPress
    bcc RCHS_at3
    jmp R_RichterClimbAttack__6A6B6D6E
RCHS_at3:
    lda a:OBJ_STATE
    sec
    sbc #$07
    asl a
    clc
    adc #$04
    tay
    jsr R_RichterReadAtOffset__6A6B6D6E
    and #$04
    beq RCHS_at4
    jmp R_RichterClimbPad__6A6B6D6E
RCHS_at4:
    jsr R_RichterSpeedWalk__6A6B6D6E
    lda #$04
    sta a:OBJ_SUBSTATE
    lda #$05
    sta a:OBJ_FRAME
    lda #$02
    sta a:OBJ_HURT_TIMER
    rts
