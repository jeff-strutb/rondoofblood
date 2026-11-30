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
