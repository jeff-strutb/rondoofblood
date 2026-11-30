; richterobj.s -- set A (ANALYSIS-NATIVE.md: Richter), his objects: richter_objects.s (01BC-01C0;
; src/rondo/object/richter_objects.c), hand-ported to 65816 for the SA-1 from the decompilation's C and assembly.
; Each routine is the original's step for step: the same game RAM written in the same order, the same exit registers
; where the callers read them. Routines not yet ported are called by native.py's R_ names (bank state 6A6B6D6E);
; where the original branches or runs on into the middle of one, its E_<disc>_<run> name. The jumps through the
; game's tables (JMP (table,X)) go through NJ_<table>, the same entries in this bank, A and the flags kept.
; Kept in address order: a routine that runs on into the next one does so here too.
; The HuC6280's CLA, CLX: LDA #0 and LDX #0 where the flags are set again before they are read (or, CLA keeping
; them, between PHP and PLP).

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_RichterObjectStopX, Native_RichterObjectStop, Native_RichterObjectStopY, Native_RichterObjectAddXLow
.export Native_RichterObjectAddXHigh, Native_RichterDeathObjects, Native_RichterDeathFrame, Native_RichterDeathPointRow
.export Native_RichterDeathPointStep, Native_RichterDeathPieceFrame, Native_RichterDeathPieceMove
.export Native_RichterDeathPieceFall, Native_RichterDeathPieceEnd, Native_RichterObjectFall, Native_RichterObjectSetFall
.export Native_RichterObjectFallSlow, Native_RichterObjectMarkOn, Native_RichterCompanionKind3, Native_RichterCompanions
.export Native_RichterCompanionByKind, Native_RichterCompanionKind4, Native_RichterObjects, Native_RichterObjectByKind
.export Native_RichterObjectMarkOff, Native_RichterObjectMarkThenFromPlayer, Native_RichterObjectFromPlayer
.export Native_RichterObjectTake2FE8, Native_RichterObjectSlot, Native_RichterObjectQuicken, Native_RichterWhipStrike
.export Native_RichterWhipSpark, Native_RichterKind22Frame, Native_RichterKind2Frame, Native_RichterObjectStartAnimation
.export Native_RichterObjectNextState, Native_RichterKind2Fly, Native_RichterObjectFallCapped, Native_RichterKind3Frame
.export Native_RichterKind3Start, Native_RichterKind3Rise, Native_RichterKind3Drop, Native_RichterKind3Trail
.export Native_RichterKind5Frame, Native_RichterKind5Spread, Native_RichterKind5Throw, Native_RichterKind5Stuck
.export Native_RichterObjectFall38, Native_RichterKind6Frame, Native_RichterKind6Circle, Native_RichterKind6Count
.export Native_RichterKind6Gather, Native_RichterKind7End, Native_RichterKind4Frame, Native_RichterKind4Start
.export Native_RichterObjectProbeBelow, Native_RichterObjectProbe, Native_RichterKind4Fall, Native_RichterObjectHitAndMove
.export Native_RichterKind4LandMarked, Native_RichterKind4Landed, Native_RichterKind4Drop, Native_RichterKind4Spawn
.export Native_RichterKind10Frame, Native_RichterObjectScrollAndMove, Native_RichterObjectApplyVelocity
.export Native_RichterObjectAtPlayer, Native_RichterObjectAtPlayerPlace, Native_RichterObjectToPoint
.export Native_RichterAngleToObject, Native_RichterKind11Frame, Native_RichterKind11Move, Native_RichterKind6CircleStep
.export Native_RichterKind12Frame, Native_RichterKind13Frame, Native_RichterKind13Start, Native_RichterKind13Fly
.export Native_RichterKind13Hold, Native_RichterKind13Swing, Native_RichterKind15Shot, Native_RichterKind16Frame
.export Native_RichterKind16Aim, Native_RichterKind16Fly, Native_RichterFindTarget, Native_RichterKind18Frame
.export Native_RichterKind18Start, Native_RichterKind18Pair, Native_RichterKind18Hold, Native_RichterKind18Mark
.export Native_RichterKind18End, Native_RichterKind18Fade, Native_RichterKind18Points, Native_RichterClaimKind3Slot
.export Native_RichterObjectNegateVelocityY, Native_RichterKind19Frame, Native_RichterKind19Start
.export Native_RichterKind19AtPlayer, Native_RichterKind19Hold, Native_RichterKind20Struck, Native_RichterKind20Swing
.export Native_RichterObjectSlotLast, Native_RichterObjectAnimationWait, Native_RichterObjectAnimationRunning
.export Native_RichterObjectAnimationTick, Native_RichterObjectHitboxOff, Native_RichterObjectHitboxOn
.export Native_RichterKind7End_CAFE
.import NJ_RichterDeathPieceStates, NJ_RichterCompanionKinds, NJ_RichterObjectKinds, NJ_RichterKind3States
.import NJ_RichterKind5States, NJ_RichterKind6States, NJ_RichterKind4States, NJ_RichterKind10States
.import NJ_RichterKind11States, NJ_RichterKind12States, NJ_RichterKind13States, NJ_RichterKind16States
.import NJ_RichterKind18States, NJ_RichterKind19States

.segment "GAME"
.a8
.i8

; ---- 01BC:7FC-01BD:014: stops and moves.
Native_RichterObjectStopX:                  ; 01BC:7FC
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
    rts
Native_RichterObjectStop:                   ; 01BD:003, on into RichterObjectStopY
    jsr Native_RichterObjectStopX
Native_RichterObjectStopY:                  ; 01BD:005
    stz a:OBJ_VY_LO,x
    stz a:OBJ_VY_HI,x
    rts
Native_RichterObjectAddXLow:                ; 01BD:00C: A added to the object's X
    clc
    adc a:OBJ_X_LO,x
    sta a:OBJ_X_LO,x
    rts
Native_RichterObjectAddXHigh:               ; 01BD:014: A and the carry to its X high byte
    adc a:OBJ_X_HI,x
    sta a:OBJ_X_HI,x
    rts

; ---- the death: RichterDeathObjects (01BD:076) and its pieces.
Native_RichterDeathObjects:
    ldx #$00                    ; CLX
    jsr Native_RichterDeathFrame
    stz a:ScrollStepXHi
    stz a:ScrollStepXLo
    stz a:ScrollStepYLo
    stz a:ScrollStepYHi
    inx
RDO_at0:
    jsr Native_RichterDeathPieceFrame
    inx
    cpx #$10
    bne RDO_at0
    rts

; RichterDeathFrame (01BD:090): the player's body: down the screen while its animation runs, then the pieces
; started; then the points rows cleared away. On into RichterDeathPointRow.
Native_RichterDeathFrame:
    lda a:OBJ_KIND,x
    bne RDF_at0
    rts
RDF_at0:
    lda a:OBJ_STATE
    bne RDF_at1
    jsr Native_RichterObjectScrollAndMove
    lda a:OBJ_X_LO
    cmp #$10
    bcs RDF_at2
    lda #$10
    sta a:OBJ_X_LO
    bra RDF_at3
RDF_at2:
    cmp #$F0
    bcc RDF_at3
    lda #$F0
    sta a:OBJ_X_LO
RDF_at3:
    jsr Native_RichterObjectFall
    jsr R_RichterAnimationRunning__6A6B6D6E
    beq RDF_at4
    rts
RDF_at4:
    ldy #$01
RDF_at5:
    lda #$01
    sta a:OBJ_KIND,y
    tya
    asl a
    asl a
    sta a:OBJ_ANIM_TIMER,y
    iny
    cpy #$10
    bne RDF_at5
    lda #$60
    sta a:OBJ_WORK_J
    stz a:OBJ_WORK_K
    jsr Native_RichterDeathSound
    inc a:OBJ_STATE
    rts
RDF_at1:
    lda z:zFrameTick
    and #$01
    bne RDF_at6
    jsr Native_RichterObjectScrollAndMove
    jsr Native_RichterObjectFall
RDF_at6:
    lda a:OBJ_WORK_J
    cmp #$41
    bcc RDF_at7
    dec a:OBJ_WORK_J
    rts
RDF_at7:
    lda #$60
    sta z:zTemp09
    lda #$80
    sta z:zTemp08
    ldx #$06
Native_RichterDeathPointRow:                ; 01BD:100
    lda a:OBJ_WORK_K
    sta z:zTemp0F
    jsr Native_RichterDeathPointStep
    bne Native_RichterDeathPointRow
    lda z:zTemp0F
    sta a:OBJ_WORK_K
    dec a:OBJ_WORK_J
    beq RDPR_at0
    rts
RDPR_at0:
    stz a:OBJ_FRAME
    stz a:OBJ_KIND
    rts

Native_RichterDeathPointStep:               ; 01BD:11C: the bit rows cleared at zTemp08-09, then $40 on
    jsr E_126809_8009__6A6B6D6E ; StageVecClearBitRows
    lda z:zTemp08
    clc
    adc #$40
    sta z:zTemp08
    lda #$00                    ; CLA (C kept for the ADC)
    adc z:zTemp09
    sta z:zTemp09
    dex
    rts

Native_RichterDeathPieceFrame:              ; 01BD:12D: piece X by its state (RichterDeathPieceStates)
    lda a:OBJ_KIND,x
    bne RDPF_at0
    rts
RDPF_at0:
    stx z:zRichterObject
    lda a:OBJ_STATE,x
    asl a
    tax
    jmp (NJ_RichterDeathPieceStates,x)

Native_RichterDeathPieceMove:               ; 01BD:17C
    ldx z:zRichterObject
    jsr Native_RichterObjectScrollAndMove
    jsr Native_RichterObjectFallSlow
    cpx #$0F
RDPM_at0:
    rts
Native_RichterDeathPieceFall:               ; 01BD:190
    jsr Native_RichterDeathPieceMove
    bne RDPM_at0
    lda a:OBJ_WORK_J
    bne RDPM_at0
    lda #$40
    sta a:OBJ_WORK_J
    stz a:OBJ_WORK_K
    jmp Native_RichterObjectNextState
Native_RichterDeathPieceEnd:                ; 01BD:1A5
    jsr Native_RichterDeathPieceMove
    bne RDPM_at0
    lda #$6C
    sta z:zTemp09
    lda #$00
    sta z:zTemp08
    ldx #$06
    jsr Native_RichterDeathPointRow
    ldx z:zRichterObject
    lda a:OBJ_WORK_J
    bne RDPM_at0
    ldx #$01
RDPE_at0:
    jsr R_ClearObject__6A6B6D6E
    inx
    cpx #$10
    bne RDPE_at0
    lda #$01
    sta z:zField89
    ldx z:zRichterObject
    rts

; ---- falls (01BD:1CF-1E0).
Native_RichterObjectFall:                   ; $06 more Y speed, on into RichterObjectSetFall
    lda a:OBJ_VY_LO,x
    clc
    adc #$06
Native_RichterObjectSetFall:                ; A the Y speed's low byte, the carry to its high byte
    sta a:OBJ_VY_LO,x
    lda #$00                    ; CLA (C kept for the ADC)
    adc a:OBJ_VY_HI,x
    sta a:OBJ_VY_HI,x
    rts
Native_RichterObjectFallSlow:               ; $03 more
    lda a:OBJ_VY_LO,x
    clc
    adc #$03
    bra Native_RichterObjectSetFall

Native_RichterObjectMarkOn:                 ; 01BD:238: OBJ_SPRITE_ATTR bit 4 set
    lda #$10
    ora a:OBJ_SPRITE_ATTR,x
    sta a:OBJ_SPRITE_ATTR,x
    rts

; ---- companions, slots 1 and 2 (01BD:2F7-34A).
Native_RichterCompanionKind3:
    ldx z:zRichterObject
    lda a:OBJ_STATE
    cmp #$09
    beq RCK3_at0
    lda a:OBJ_STATE,x
    bne RCK3_at1
    jsr Native_RichterObjectTake2FE8
    jsr Native_RichterObjectAtPlayerPlace
    lda #$03
    sta a:OBJ_SPRITE_SET,x
    lda #$14
    sta a:OBJ_FRAME,x
    lda #$80
    sta a:OBJ_ANIM_TIMER,x
    jmp Native_RichterObjectNextState
RCK3_at1:
    jsr Native_RichterObjectAtPlayerPlace
    jsr Native_RichterObjectMarkOn
    dec a:OBJ_ANIM_TIMER,x
    beq RCK3_at0
    rts
RCK3_at0:
    jmp R_ClearObject__6A6B6D6E
Native_RichterCompanions:
    ldx #$01
RCOM_at0:
    stx z:zRichterObject
    jsr Native_RichterCompanionByKind
    inx
    cpx #$03
    bne RCOM_at0
    rts
Native_RichterCompanionByKind:
    lda a:OBJ_KIND,x
    asl a
    tax
    jmp (NJ_RichterCompanionKinds,x)
Native_RichterCompanionKind4:
    ldx z:zRichterObject
    lda a:OBJ_STATE,x
    bne RCK4_at0
    jsr Native_RichterObjectFromPlayer
    jsr Native_RichterObjectMarkOn
    jsr R_RichterCompanionAtPlayer__6A6B6D6E
    lda #$03
    sta a:OBJ_SPRITE_SET,x
    lda #$1B
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    jmp Native_RichterObjectNextState
RCK4_at0:
    jsr Native_RichterObjectScrollAndMove
    jsr Native_RichterObjectAnimationRunning
    beq RCK3_at0
    jmp R_RichterCompanionAtPlayer__6A6B6D6E

; ---- the objects of slots 3 to 15 (01BD:3A7-409).
Native_RichterObjects:
    jsr Native_RichterCompanions
    ldx #$03
ROBJ_at0:
    jsr Native_RichterObjectByKind
    inx
    cpx #$10
    bne ROBJ_at0
    rts
Native_RichterObjectByKind:
    stx z:zRichterObject
    lda a:OBJ_KIND,x
    asl a
    tax
    jmp (NJ_RichterObjectKinds,x)
Native_RichterObjectMarkOff:                ; 01BD:3EC: OBJ_SPRITE_ATTR bit 4 cleared
    lda #$EF
    and a:OBJ_SPRITE_ATTR,x
    sta a:OBJ_SPRITE_ATTR,x
    rts
Native_RichterObjectMarkThenFromPlayer:     ; 01BD:3F5, on into RichterObjectFromPlayer
    jsr Native_RichterObjectMarkOn
Native_RichterObjectFromPlayer:             ; 01BD:3F8: the player's flip (doubled) and facing
    jsr Native_RichterObjectTake2FE8
    lda a:OBJ_FACING_LEFT
    sta a:OBJ_FACING_LEFT,x
    rts
Native_RichterObjectTake2FE8:               ; 01BD:401
    lda a:OBJ_SPRITE_FLIP
    asl a
    sta a:OBJ_SPRITE_FLIP,x
    rts
Native_RichterObjectSlot:                   ; 01BD:409
    ldx z:zRichterObject
    rts

; RichterObjectQuicken (01BD:47C): once, at its animation's step 6 with PlayerWhipStruck set, four frames more.
Native_RichterObjectQuicken:
    lda a:OBJ_WORK_G,x
    bne ROQ_at0
    lda a:OBJ_ANIMATION_AT,x
    cmp #$06
    bne ROQ_at0
    lda a:PlayerWhipStruck
    beq ROQ_at0
    lda #$04
    clc
    adc a:OBJ_HURT_TIMER,x
    sta a:OBJ_HURT_TIMER,x
    dec a
    sta a:OBJ_HURT_TIMER
    inc a:OBJ_WORK_G,x
    rts
ROQ_at0:
    rts

; ---- the whip's strike and spark (01BD:512, 52B).
Native_RichterWhipStrike:
    ldy a:OBJ_HIT_BY_SLOT,x
    cpy #$10
    bcc RWST_at0
    lda a:OBJ_HITBOX_ON,y
    cmp #$02
    bcc RWST_at0
    jsr Native_RichterWhipSpark
    lda #$01
    sta a:PlayerWhipStruck
RWST_at0:
    stz a:OBJ_HIT_BY_SLOT,x
    rts
Native_RichterWhipSpark:
    lda a:StageHitReport+2
    clc
    adc a:StageHitReport
    ror a
    clc
    adc a:StageHitReport
    ror a
    sta z:zTemp00
    lda a:StageHitReport+3
    clc
    adc a:StageHitReport+1
    ror a
    sta z:zTemp01
    lda a:OBJ_KIND+4
    beq RWSP_at0
    rts
RWSP_at0:
    inx
    jsr R_ClearObject__6A6B6D6E
    lda #$16
    sta a:OBJ_KIND,x
    lda z:zTemp00
    sta a:OBJ_X_LO,x
    lda z:zTemp01
    sta a:OBJ_Y_LO,x
    lda #$7D
    sta a:OBJ_FRAME,x
    lda #$01
    sta a:OBJ_SPRITE_SET,x
    lda #$1A
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    dex
    rts

Native_RichterKind22Frame:                  ; 01BD:56E
    ldx z:zRichterObject
    jsr Native_RichterObjectScrollAndMove
    jsr Native_RichterObjectAnimationRunning
    beq RK22_at0
    rts
RK22_at0:
    jmp R_ClearObject__6A6B6D6E

; RichterKind2Frame (01BD:57C): kind 2 (the axe): thrown from the player, then on into RichterObjectStartAnimation
; and RichterObjectNextState.
Native_RichterKind2Frame:
    ldx z:zRichterObject
    lda a:OBJ_STATE,x
    beq RK2F_at0
    jmp Native_RichterKind2Fly
RK2F_at0:
    ldx z:zRichterObject
    lda a:OBJ_STATE
    cmp #$09
    bne RK2F_at1
    jmp R_ClearObject__6A6B6D6E
RK2F_at1:
    jsr R_RichterFlagsAgainstFour__6A6B6D6E
    beq RK2F_at2
    rts
RK2F_at2:
    jsr Native_RichterObjectFromPlayer
    lda #$14
    sta z:zTemp04
    lda #$E8
    sta z:zTemp06
    jsr Native_RichterObjectAtPlayer
    lda #$00
    jsr R_SetVelocityXFromTable__6A6B6D6E
    jsr R_NegateVelocityXIfFacingLeft__6A6B6D6E
    lda #$01
    jsr R_SetVelocityYFromTable__6A6B6D6E
    lda #$08
    sta a:OBJ_WORK_N,x
    inc a:OBJ_HITBOX_ON,x
    lda #$07
Native_RichterObjectStartAnimation:         ; 01BD:5BD: animation A, sprite set 1, the next state
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    lda #$01
    sta a:OBJ_SPRITE_SET,x
Native_RichterObjectNextState:              ; 01BD:5C5
    inc a:OBJ_STATE,x
    rts

; RichterKind2Fly (01BD:5C9): the axe in flight, on into RichterObjectFallCapped with $44.
Native_RichterKind2Fly:
    lda a:OBJ_HITBOX_ON,x
    beq RK2Y_at0
    lda z:zWaveCounter
    and #$07
    bne RK2Y_at0
    lda #$06
    jsr R_VecSoundCommand__6A6B6D6E
RK2Y_at0:
    lda a:OBJ_WORK_P,x
    cmp #$02
    bne RK2Y_at1
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_WORK_P,x
    lda #$07
    jsr R_SetVelocityXFromTable__6A6B6D6E
    jsr R_NegateVelocityXIfFacingLeft__6A6B6D6E
    lda #$02
    jsr R_SetVelocityYFromTable__6A6B6D6E
    lda #$1C
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    lda #$11
    jsr R_VecSoundCommand__6A6B6D6E
RK2Y_at1:
    jsr Native_RichterObjectAnimationRunning
    bne RK2Y_at2
    lda #$08
    jsr R_RichterObjectSetAnimation__6A6B6D6E
RK2Y_at2:
    jsr R_RichterObjectHitboxByFrame__6A6B6D6E
    lda a:OBJ_Y_HI,x
    cmp #$01
    beq RK2Y_at3
    lda a:OBJ_Y_HI,x
    cmp #$FF
    beq RK2Y_at4
    lda a:OBJ_Y_LO,x
    cmp #$F0
    bcs RK2Y_at3
RK2Y_at4:
    lda a:OBJ_X_HI,x
    beq RK2Y_at5
    lda a:OBJ_X_LO,x
    cmp #$10
    bcc RK2Y_at5
    cmp #$F0
    bcs RK2Y_at5
RK2Y_at3:
    jmp R_ClearObject__6A6B6D6E
RK2Y_at5:
    jsr Native_RichterObjectScrollAndMove
    lda #$44
Native_RichterObjectFallCapped:             ; 01BD:637: A more Y speed, held at $0700
    clc
    adc a:OBJ_VY_LO,x
    jsr Native_RichterObjectSetFall
    bmi ROFC_at0
    cmp #$07
    bcc ROFC_at0
    lda #$07
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
ROFC_at0:
    rts

; ---- kind 3 (the cross).
Native_RichterKind3Frame:                   ; 01BD:64D
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind3States,x)
Native_RichterKind3Start:                   ; 01BD:65D
    ldx z:zRichterObject
    lda a:OBJ_STATE
    cmp #$09
    bne RK3S_at0
    jmp R_ClearObject__6A6B6D6E
RK3S_at0:
    jsr R_RichterFlagsAgainstFour__6A6B6D6E
    beq RK3S_at1
    rts
RK3S_at1:
    jsr Native_RichterObjectFromPlayer
    lda #$0A
    sta z:zTemp04
    lda #$EF
    sta z:zTemp06
    jsr Native_RichterObjectAtPlayer
    lda #$01
    jsr R_SetVelocityXFromTable__6A6B6D6E
    jsr R_NegateVelocityXIfFacingLeft__6A6B6D6E
    lda #$09
    sta a:OBJ_WORK_N,x
    lda #$09
    jmp Native_RichterObjectStartAnimation
Native_RichterKind3Rise:                    ; 01BD:68F
    ldx z:zRichterObject
    inc a:OBJ_WORK_E,x
    lda a:OBJ_STATE
    cmp #$09
    bne RK3R_at0
    jmp R_ClearObject__6A6B6D6E
RK3R_at0:
    jsr Native_RichterObjectAnimationTick
    jsr Native_RichterObjectScrollAndMove
    lda a:OBJ_Y_LO
    clc
    adc #$EF
    sta a:OBJ_Y_LO,x
    lda a:OBJ_Y_HI
    adc #$FF
    sta a:OBJ_Y_HI,x
    lda a:OBJ_WORK_E,x
    cmp #$02
    beq RK3R_at1
    rts
RK3R_at1:
    jmp Native_RichterObjectNextState
Native_RichterKind3Drop:                    ; 01BD:786
    jsr Native_RichterObjectFall38
    lda a:OBJ_ANIM_TIMER,x
    beq RK3D_clear
    dec a:OBJ_ANIM_TIMER,x
    beq RK3D_clear
    rts
RK3D_clear:                                 ; (RichterKind3Back_at2: JMP VecClearObject)
    jmp R_ClearObject__6A6B6D6E
Native_RichterKind3Trail:                   ; 01BD:815: every eighth frame a trail in the next free of the two slots
    inc a:OBJ_WORK_F,x
    lda a:OBJ_WORK_F,x
    cmp #$08
    beq RK3T_at0
    rts
RK3T_at0:
    stz a:OBJ_WORK_F,x
    txa
    tay
    iny
    lda a:OBJ_KIND,y
    beq RK3T_at1
    iny
    lda a:OBJ_KIND,y
    beq RK3T_at1
    rts
RK3T_at1:
    jsr R_ClearObjectInYAndCopyPlace__6A6B6D6E
    lda #$09
    sta a:OBJ_KIND,y
    rts

; ---- kind 5 (the dagger).
Native_RichterKind5Frame:                   ; 01BE:058
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind5States,x)
Native_RichterKind5Spread:                  ; 01BE:078: the next two slots kind 5 too
    inx
    lda #$05
    sta a:OBJ_KIND,x
    inx
    sta a:OBJ_KIND,x
    dex
    dex
    jmp E_0DF0A4_C8A4__6A6B6D6E ; RichterKind5Start_at0
Native_RichterKind5Throw:                   ; 01BE:0B6
    lda #$07
    jsr R_VecSoundCommand__6A6B6D6E
    jsr Native_RichterObjectFromPlayer
    lda #$0A
    sta z:zTemp04
    lda #$F5
    sta z:zTemp06
    jsr Native_RichterObjectAtPlayer
    lda #$02
    jsr R_SetVelocityXFromTable__6A6B6D6E
    jsr R_NegateVelocityXIfFacingLeft__6A6B6D6E
    lda #$06
    sta a:OBJ_WORK_N,x
    jsr Native_RichterObjectStartAnimation
    lda #$49
    sta a:OBJ_FRAME,x
    rts
Native_RichterKind5Stuck:                   ; 01BE:152
    ldx z:zRichterObject
    jsr Native_RichterObjectScrollAndMove
    dec a:OBJ_HURT_TIMER,x
    beq RK5S_at0
    rts
RK5S_at0:                                   ; (ClearObjectIfOffRange_at0: JMP VecClearObject)
    jmp R_ClearObject__6A6B6D6E
Native_RichterObjectFall38:                 ; 01BE:160
    ldx z:zRichterObject
    jsr R_ClearObjectIfOffRange__6A6B6D6E
    jsr Native_RichterObjectScrollAndMove
    lda a:OBJ_VY_LO,x
    clc
    adc #$38
    jsr Native_RichterObjectSetFall
    jmp Native_RichterObjectAnimationTick

; ---- kind 6.
Native_RichterKind6Frame:                   ; 01BE:191
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind6States,x)
Native_RichterKind6Circle:                  ; 01BE:1F6
    ldx z:zRichterObject
    jsr Native_RichterKind6CircleStep
    jsr Native_RichterObjectAnimationTick
    lda a:OBJ_ANIM_TIMER,x
    cmp #$73
    bne RK6C_rts
    lda #$0E
    sta a:OBJ_ANIMATION,x
    jmp Native_RichterObjectNextState
Native_RichterKind6Count:                   ; 01BE:227
    ldx z:zRichterObject
    dec a:OBJ_HURT_TIMER,x
    bne RK6C_rts
    lda a:OBJ_ANIM_TIMER,x
    beq RK6C_at1
    dec a:OBJ_ANIM_TIMER,x
RK6C_rts:                                   ; (RichterKind6Count_at0)
    rts
RK6C_at1:
    lda #$0F
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    jmp Native_RichterObjectNextState
Native_RichterKind6Gather:                  ; 01BE:247: the last (slot $0F), once no slot from 4 is in state 5
    ldx z:zRichterObject
    cpx #$0F
    bne RK6G_at0
    ldy #$03
RK6G_at2:
    iny
    cpy #$10
    beq RK6G_at1
    lda a:OBJ_STATE,y
    cmp #$05
    beq RK6G_at2
RK6G_at0:
    rts
RK6G_at1:
    phx
    ldx #$04
RK6G_at3:
    lda #$06
    sta a:OBJ_STATE,x
    lda #$10
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    lda #$03
    sta a:OBJ_SPRITE_SET,x
    inx
    cpx #$10
    bne RK6G_at3
    plx
    rts

Native_RichterKind7End:                     ; 01BE:2CF
    lda a:PlayerKind7Caught
    bne RK7E_at0
    lda a:OBJ_WORK_D,x
    bne RK7E_at1
    jsr Native_RichterClaimKind3Slot
    bra RK7E_at2
RK7E_at1:
    stz a:PlayerKind7Caught
    ldy #$01
    lda a:OBJ_KIND,y
    cmp #$03
    beq RK7E_at3
    iny
    lda a:OBJ_KIND,y
    cmp #$03
    beq RK7E_at3
    bra RK7E_at2
RK7E_at3:
    jsr R_VecClearObjectInY__6A6B6D6E
    bra RK7E_at2
RK7E_at0:
    stz a:PlayerKind7Caught
    stz z:zField93
RK7E_at2:
Native_RichterKind7End_CAFE:            ; (joined from elsewhere)
    jmp R_ClearObject__6A6B6D6E

; ---- kind 4 (holy water).
Native_RichterKind4Frame:                   ; 01BE:36C
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind4States,x)
Native_RichterKind4Start:                   ; 01BE:37E
    ldx z:zRichterObject
    lda a:OBJ_STATE
    cmp #$09
    bne RK4S_at0
    jmp R_ClearObject__6A6B6D6E
RK4S_at0:
    jsr R_RichterFlagsAgainstFour__6A6B6D6E
    beq RK4S_at1
    rts
RK4S_at1:
    jsr Native_RichterObjectFromPlayer
    lda #$0C
    sta z:zTemp04
    lda #$EE
    sta z:zTemp06
    jsr Native_RichterObjectAtPlayer
    lda #$03
    jsr R_SetVelocityXFromTable__6A6B6D6E
    jsr R_NegateVelocityXIfFacingLeft__6A6B6D6E
    lda #$04
    jsr R_SetVelocityYFromTable__6A6B6D6E
    lda #$07
    sta a:OBJ_WORK_N,x
    lda #$01
    sta a:OBJ_SPRITE_SET,x
    lda #$55
    sta a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
    rts
Native_RichterObjectProbeBelow:             ; 01BE:3BE: the terrain A below the object, bits $31
    sta z:zTemp06
    stz z:zTemp07
    stz z:zTemp04
    stz z:zTemp05
    jsr Native_RichterObjectProbe
    and #$31
    rts
Native_RichterObjectProbe:                  ; 01BE:3CC: the terrain at the object plus zTemp04-07
    lda a:OBJ_Y_LO,x
    clc
    adc z:zTemp06
    sta z:zTemp02
    bcs ROP_at0
    lda a:OBJ_Y_HI,x
    adc z:zTemp07
    sta z:zTemp03
    lda a:OBJ_X_LO,x
    clc
    adc z:zTemp04
    sta z:zTemp00
    lda a:OBJ_X_HI,x
    adc z:zTemp05
    sta z:zTemp01
    jmp E_126806_8006__6A6B6D6E ; StageVecTerrainTileRead
ROP_at0:
    php
    lda #$00                    ; CLA, the flags kept
    plp
    rts
Native_RichterKind4Fall:                    ; 01BE:3F1, on into RichterObjectHitAndMove
    ldx z:zRichterObject
    lda a:OBJ_Y_HI,x
    cmp #$01
    bne RK4F_at0
    jmp R_ClearObject__6A6B6D6E
RK4F_at0:
    cmp #$FF
    beq RK4F_at1
    lda a:OBJ_VY_HI,x
    bmi RK4F_at1
    lda #$08
    jsr Native_RichterObjectProbeBelow
    beq RK4F_at1
    and #$20
    bne Native_RichterKind4LandMarked
    lda #$00
    jsr Native_RichterObjectProbeBelow
    beq RK4L_at0
    lda #$10
    jsr Native_RichterObjectProbeBelow
    bne Native_RichterKind4LandMarked
RK4F_at1:
    lda #$00
    jsr Native_RichterObjectProbeBelow
    and #$20
    bne Native_RichterKind4LandMarked
Native_RichterObjectHitAndMove:             ; 01BE:428
    jsr Native_RichterObjectHitboxOn
    jsr Native_RichterObjectScrollAndMove
    rts
Native_RichterKind4LandMarked:              ; 01BE:42F
    lda #$01
    sta a:OBJ_WORK_D,x
RK4L_at0:
    lda #$05
    jsr R_VecSoundCommand__6A6B6D6E
    lda a:OBJ_Y_LO,x
    sec
    sbc z:zTemp02
    sta a:OBJ_Y_LO,x
    jsr Native_RichterObjectStop
    stz a:OBJ_Y_FRAC,x
    lda #$56
    sta a:OBJ_FRAME,x
    lda #$03
    sta a:OBJ_HURT_TIMER,x
    jmp Native_RichterObjectNextState
Native_RichterKind4Landed:                  ; 01BE:455
    ldx z:zRichterObject
    jsr Native_RichterObjectHitAndMove
    dec a:OBJ_HURT_TIMER,x
    beq RK4D_at0
    rts
RK4D_at0:
    lda a:OBJ_WORK_D,x
    bne RK4D_at1
    lda #$12
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    lda #$06
    jsr R_SetVelocityXFromTable__6A6B6D6E
    jsr R_NegateVelocityXIfFacingLeft__6A6B6D6E
    lda a:OBJ_X_LO,x
    sta a:OBJ_WORK_F,x
    lda a:OBJ_X_HI,x
    sta a:OBJ_WORK_G,x
    lda a:OBJ_X_FRAC,x
    sta a:OBJ_WORK_H,x
    lda #$04
    sta a:OBJ_STATE,x
    rts
RK4D_at1:
    lda #$13
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    jmp Native_RichterObjectNextState
Native_RichterKind4Drop:                    ; 01BE:531
    ldx z:zRichterObject
    jsr Native_RichterObjectAnimationRunning
    bne RK4P_at0
    jmp R_ClearObject__6A6B6D6E
RK4P_at0:
    jsr Native_RichterKind4Spawn
    jsr Native_RichterObjectHitAndMove
    jsr R_NudgeAngleByVelocityAndScroll__6A6B6D6E
    lda #$08
    sta z:zTemp06
    stz z:zTemp07
    stz z:zTemp04
    stz z:zTemp05
    jsr Native_RichterObjectProbe
    and #$31
    beq RK4P_at1
    jsr R_MoveObjectUpBySigned__6A6B6D6E
    stz a:OBJ_Y_FRAC,x
    jsr Native_RichterObjectStopY
    dec a:OBJ_STATE,x
    rts
RK4P_at1:
    lda #$28
    jmp Native_RichterObjectFallCapped
Native_RichterKind4Spawn:                   ; 01BE:58F: at step $0B, a copy in the next slot (up to two)
    txa
    tay
    iny
    lda a:OBJ_ANIMATION_AT,x
    cmp #$0B
    beq RK4N_at0
    rts
RK4N_at0:
    lda a:OBJ_WORK_E,x
    cmp #$02
    bne RK4N_at1
    rts
RK4N_at1:
    inc a
    sta a:OBJ_WORK_E,y
    lda a:OBJ_SPRITE_FLIP,x
    sta a:OBJ_SPRITE_FLIP,y
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
    lda a:OBJ_WORK_F,x
    sta a:OBJ_X_LO,y
    sta a:OBJ_WORK_F,y
    lda a:OBJ_WORK_G,x
    sta a:OBJ_X_HI,y
    sta a:OBJ_WORK_G,y
    lda a:OBJ_X_FRAC,x
    sta a:OBJ_X_FRAC,y
    sta a:OBJ_WORK_H,y
    lda a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,y
    lda a:OBJ_Y_HI,x
    sta a:OBJ_Y_HI,y
    lda a:OBJ_VX_HI,x
    sta a:OBJ_VX_HI,y
    lda a:OBJ_VX_LO,x
    sta a:OBJ_VX_LO,y
    lda a:OBJ_VY_HI,x
    sta a:OBJ_VY_HI,y
    lda a:OBJ_VY_LO,x
    sta a:OBJ_VY_LO,y
    lda a:OBJ_SPRITE_SET,x
    sta a:OBJ_SPRITE_SET,y
    lda a:OBJ_WORK_N,x
    sta a:OBJ_WORK_N,y
    phx
    tya
    tax
    lda #$12
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    lda #$0A
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    plx
    rts

Native_RichterKind10Frame:                  ; 01BE:613
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind10States,x)

; RichterObjectScrollAndMove (01BE:63D): the object moved against the scroll (none in camera mode $17), then on
; into RichterObjectApplyVelocity.
Native_RichterObjectScrollAndMove:
    lda a:CameraMode
    cmp #$17
    beq Native_RichterObjectApplyVelocity
    stz z:zTemp10
    lda a:ScrollSpeedX
    eor #$FF
    inc a
    bpl ROSM_at0
    dec z:zTemp10
ROSM_at0:
    jsr Native_RichterObjectAddXLow
    lda z:zTemp10
    jsr Native_RichterObjectAddXHigh
    stz z:zTemp10
    lda a:ScrollSpeedY
    eor #$FF
    inc a
    bpl ROSM_at1
    dec z:zTemp10
ROSM_at1:
    clc
    adc a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,x
    lda z:zTemp10
    adc a:OBJ_Y_HI,x
    sta a:OBJ_Y_HI,x
Native_RichterObjectApplyVelocity:          ; 01BE:673
    jsr R_VecApplyVelocityY__6A6B6D6E
    jmp R_VecApplyVelocityX__6A6B6D6E

; RichterObjectAtPlayer (01BE:67B): the object at the player plus zTemp04 (X, negated facing left) and zTemp06 (Y),
; both signed; on to RichterObjectAtPlayerPlace (6BE) and RichterObjectToPoint (6D2) after it.
Native_RichterObjectAtPlayer:
    stz z:zTemp05
    stz z:zTemp07
    lda z:zTemp04
    bpl ROAP_at0
    dec z:zTemp05
ROAP_at0:
    lda z:zTemp06
    bpl ROAP_at1
    dec z:zTemp07
ROAP_at1:
    lda a:OBJ_FACING_LEFT,x
    beq ROAP_at2
    lda #$00                    ; CLA
    sec
    sbc z:zTemp04
    sta z:zTemp04
    lda #$00                    ; CLA (C kept for the SBC)
    sbc z:zTemp05
    sta z:zTemp05
ROAP_at2:
    lda a:OBJ_X_LO
    clc
    adc z:zTemp04
    sta a:OBJ_X_LO,x
    lda a:OBJ_X_HI
    adc z:zTemp05
    sta a:OBJ_X_HI,x
    lda a:OBJ_Y_LO
    clc
    adc z:zTemp06
    sta a:OBJ_Y_LO,x
    lda a:OBJ_Y_HI
    adc z:zTemp07
    sta a:OBJ_Y_HI,x
    rts
Native_RichterObjectAtPlayerPlace:          ; the player's place to zTemp00-03, on into RichterObjectToPoint
    lda a:OBJ_X_LO
    sta z:zTemp00
    lda a:OBJ_X_HI
    sta z:zTemp01
    lda a:OBJ_Y_LO
    sta z:zTemp02
    lda a:OBJ_Y_HI
    sta z:zTemp03
Native_RichterObjectToPoint:                ; the object at zTemp00-03
    lda z:zTemp00
    sta a:OBJ_X_LO,x
    lda z:zTemp01
    sta a:OBJ_X_HI,x
    lda z:zTemp02
    sta a:OBJ_Y_LO,x
    lda z:zTemp03
    sta a:OBJ_Y_HI,x
    rts
Native_RichterAngleToObject:                ; 01BE:6E7: the angle from object X to object Y
    lda a:OBJ_X_LO,y
    sec
    sbc a:OBJ_X_LO,x
    sta z:zTemp00
    lda a:OBJ_X_HI,y
    sbc a:OBJ_X_HI,x
    sta z:zTemp01
    lda a:OBJ_Y_LO,y
    sec
    sbc a:OBJ_Y_LO,x
    sta z:zTemp02
    lda a:OBJ_Y_HI,y
    sbc a:OBJ_Y_HI,x
    sta z:zTemp03
    jmp R_VecAngleFromDelta__6A6B6D6E

; ---- kind $0B.
Native_RichterKind11Frame:                  ; 01BE:70C
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind11States,x)
Native_RichterKind11Move:                   ; 01BE:7E6
    jsr Native_RichterObjectAnimationTick
    jsr Native_RichterObjectHitboxOn
    jsr Native_RichterObjectScrollAndMove
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_G,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jmp R_VecSetVelocityFromAngle__6A6B6D6E

Native_RichterKind6CircleStep:              ; 01BF:035: round the circle two angle steps a frame, $73 frames
    lda a:OBJ_ANIM_TIMER,x
    cmp #$73
    bne RK6S_at0
    rts
RK6S_at0:
    jsr Native_RichterObjectApplyVelocity
    lda z:zWaveCounter
    lda a:OBJ_WORK_D,x
    clc
    adc #$02
    sta a:OBJ_WORK_D,x
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_G,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    inc a:OBJ_ANIM_TIMER,x
    rts

Native_RichterKind12Frame:                  ; 01BF:05F
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind12States,x)

; ---- kind $0D.
Native_RichterKind13Frame:                  ; 01BF:2DE
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind13States,x)
Native_RichterKind13Start:                  ; 01BF:2EC
    jsr R_RichterKind11Start__6A6B6D6E
    lda a:OBJ_STATE,x
    bne RK13S_at0
    rts
RK13S_at0:
    lda #$60
    sta a:OBJ_WORK_F,x
    lda #$01
    sta a:OBJ_WORK_G,x
    lda #$3C
    sta a:OBJ_WORK_I,x
    lda #$17
    jmp R_RichterObjectSetAnimation__6A6B6D6E
Native_RichterKind13Fly:                    ; 01BF:309
    jsr R_RichterKind11Fly__6A6B6D6E
    lda a:OBJ_WORK_I,x
    bne RK13F_at0
    inc a:OBJ_STATE,x
    cpx #$05
    beq RK13F_at0
    jmp R_ClearObject__6A6B6D6E
RK13F_at0:
    rts
Native_RichterKind13Hold:                   ; 01BF:31C
    ldx z:zRichterObject
    lda a:OBJ_SUBSTATE
    cmp #$01
    beq RK13H_at0
    rts
RK13H_at0:
    lda #$0D
    sta a:OBJ_WORK_N,x
    lda #$01
    sta a:OBJ_SPRITE_SET,x
    jsr Native_RichterObjectFromPlayer
    ldy a:OBJ_STATE
    lda #$15
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    inc a:OBJ_STATE,x
    jsr R_RichterKind13AtPlayer__6A6B6D6E
    jmp R_RichterKind13Place__6A6B6D6E
Native_RichterKind13Swing:                  ; 01BF:377
    ldx z:zRichterObject
    jsr Native_RichterObjectFromPlayer
    jsr R_RichterKind13AtPlayer__6A6B6D6E
    jsr Native_RichterObjectAnimationRunning
    beq RK13W_at0
    jmp R_RichterKind13Place__6A6B6D6E
RK13W_at0:
    phx
RK13W_at1:
    jsr R_ClearObject__6A6B6D6E
    inx
    cpx #$0F
    bne RK13W_at1
    plx
    rts

; RichterKind15Shot (01BF:511): from object A, when it is an enemy's hitbox, a shot ($9C) in the first free slot of
; $30-$3F, around its X by the wave counter, $10 above it.
Native_RichterKind15Shot:
    phx
    tax
    lda a:OBJ_HITBOX_ON,x
    cmp #$02
    bcc RK15_at0
    lda a:OBJ_X_LO,x
    sta z:zTemp00
    lda a:OBJ_X_HI,x
    sta z:zTemp01
    stz z:zTemp04
    lda z:zWaveCounter
    lsr a
    lsr a
    lsr a
    and #$1F
    sec
    sbc #$10
    bpl RK15_at1
    dec z:zTemp04
RK15_at1:
    clc
    adc z:zTemp00
    sta z:zTemp00
    lda z:zTemp01
    adc z:zTemp04
    sta z:zTemp01
    lda a:OBJ_Y_LO,x
    clc
    adc #$F0
    sta z:zTemp02
    lda a:OBJ_Y_HI,x
    adc #$FF
    sta z:zTemp03
    ldx #$30
RK15_at3:
    lda a:OBJ_KIND,x
    beq RK15_at2
    inx
    cpx #$40
    bne RK15_at3
RK15_at0:
    plx
    rts
RK15_at2:
    jsr R_ClearObject__6A6B6D6E
    lda #$9C
    sta a:OBJ_KIND,x
    jsr Native_RichterObjectToPoint
    plx
    rts

; ---- kind $10.
Native_RichterKind16Frame:                  ; 01BF:5AD
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind16States,x)
Native_RichterKind16Aim:                    ; 01BF:60F
    ldx z:zRichterObject
    dec a:OBJ_HURT_TIMER,x
    beq RK16A_at0
    rts
RK16A_at0:
    lda a:OBJ_ANIM_TIMER,x
    beq RK16A_at1
    dec a:OBJ_ANIM_TIMER,x
    rts
RK16A_at1:
    lda #$16
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    jsr Native_RichterFindTarget
    bcc RK16A_at2
    jsr Native_RichterAngleToObject
    pha
    lda #$80
    sta z:zTemp00
    lda #$03
    sta z:zTemp01
    pla
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    lda #$70
    sta a:OBJ_ANIM_TIMER,x
    lda #$0C
    sta a:OBJ_WORK_N,x
    jsr Native_RichterObjectHitboxOn
    jmp Native_RichterObjectNextState
RK16A_at2:
    lda #$0F
    jsr R_RichterObjectSetAnimation__6A6B6D6E
    stz a:OBJ_ANIM_TIMER,x
    jmp Native_RichterObjectNextState
Native_RichterKind16Fly:                    ; 01BF:655
    ldx z:zRichterObject
    jsr Native_RichterObjectAnimationRunning
    beq RK16F_at0
    lda a:OBJ_ANIM_TIMER,x
    beq RK16F_at1
    cmp #$38
    bne RK16F_at2
    jsr R_VecNegateVelocityX__6A6B6D6E ; (NegateVelocityXIfFacingLeft_at0: JMP VecNegateVelocityX)
    jsr Native_RichterObjectNegateVelocityY
RK16F_at2:
    dec a:OBJ_ANIM_TIMER,x
    jmp Native_RichterObjectApplyVelocity
RK16F_at1:
    jsr Native_RichterObjectStop
    stz a:OBJ_HITBOX_ON,x
    lda #$0F
    sta a:OBJ_ANIMATION,x
    rts
RK16F_at0:
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_SPRITE_ATTR,x
    jmp Native_RichterObjectNextState
Native_RichterFindTarget:                   ; 01BF:686: the first enemy hitbox on the first screen, $10-$57
    ldy #$10
RFT_at1:
    lda a:OBJ_HITBOX_ON,y
    cmp #$02
    bne RFT_at0
    lda a:OBJ_HEALTH,y
    bmi RFT_at0
    lda a:OBJ_X_HI,y
    ora a:OBJ_Y_HI,y
    bne RFT_at0
    sec
    rts
RFT_at0:
    iny
    cpy #$58
    bne RFT_at1
    clc
    rts

; ---- kind $12.
Native_RichterKind18Frame:                  ; 01BF:6EC
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind18States,x)
Native_RichterKind18Start:                  ; 01BF:700
    ldx z:zRichterObject
    lda a:OBJ_ANIMATION_AT
    cmp #$02
    beq RK18S_at0
    rts
RK18S_at0:
    jsr Native_RichterObjectFromPlayer
    jsr Native_RichterObjectAtPlayerPlace
    lda #$80
    sec
    sbc a:OBJ_X_LO,x
    sta z:zTemp00
    lda #$00                    ; CLA (C kept for the SBC)
    sbc a:OBJ_X_HI,x
    sta z:zTemp01
    lda #$50
    sec
    sbc a:OBJ_Y_LO,x
    sta z:zTemp02
    lda #$00                    ; CLA (C kept for the SBC)
    sbc a:OBJ_Y_HI,x
    sta z:zTemp03
    jsr R_VecAngleFromDelta__6A6B6D6E
    pha
    lda #$00
    sta z:zTemp00
    lda #$04
    sta z:zTemp01
    pla
    jsr R_VecSetVelocityFromAngle__6A6B6D6E
    lda #$18
    jmp Native_RichterObjectStartAnimation
Native_RichterKind18Pair:                   ; 01BF:793
    lda a:OBJ_X_LO,x
    sta a:OBJ_X_LO+1,x
    lda a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO+1,x
    rts
Native_RichterKind18Hold:                   ; 01BF:7A0
    ldx z:zRichterObject
    jsr Native_RichterKind18Mark
    dec a:OBJ_ANIM_TIMER,x
    beq RK18H_at0
    rts
RK18H_at0:
    lda #$06
    jsr R_SetVelocityYFromTable__6A6B6D6E
    lda #$FF
    sta a:OBJ_ANIM_TIMER,x
    jmp Native_RichterObjectNextState
Native_RichterKind18Mark:                   ; 01BF:7F8
    jsr Native_RichterObjectMarkOn
    rts
Native_RichterKind18End:                    ; 01BF:7FC
    lda #$24
    sta a:OBJ_ANIM_TIMER,x
    jmp Native_RichterObjectNextState
Native_RichterKind18Fade:                   ; 01BF:804
    ldx z:zRichterObject
    lda #$40
    sta a:OBJ_WORK_D,x
    stz a:OBJ_WORK_E,x
    jsr Native_RichterObjectMarkOff
    jmp Native_RichterObjectNextState
Native_RichterKind18Points:                 ; 01BF:814
    ldx z:zRichterObject
    lda a:OBJ_WORK_E,x
    sta z:zTemp10
    lda #$6C
    sta z:zTemp09
    lda #$00
    sta z:zTemp08
    ldx #$0B
RK18P_at0:
    lda z:zTemp10
    sta z:zTemp0F
    jsr Native_RichterDeathPointStep
    bne RK18P_at0
    lda z:zTemp0F
    ldx z:zRichterObject
    sta a:OBJ_WORK_E,x
    dec a:OBJ_WORK_D,x
    beq RK18P_at1
    rts
RK18P_at1:
    inx
    jsr R_ClearObject__6A6B6D6E
    dex
    jmp R_ClearObject__6A6B6D6E

Native_RichterClaimKind3Slot:               ; 01C0:045: slot 1, or 2, given kind 3 unless one already has it
    phx
    ldx #$01
    lda a:OBJ_KIND,x
    bne RCK3S_at0
    bra RCK3S_at1
RCK3S_at0:
    cmp #$03
    beq RCK3S_at2
    inx
    lda a:OBJ_KIND,x
    bne RCK3S_at2
RCK3S_at1:
    jsr R_ClearObject__6A6B6D6E
    lda #$03
    sta a:OBJ_KIND,x
RCK3S_at2:
    plx
    rts
Native_RichterObjectNegateVelocityY:        ; 01C0:06C
    jmp R_VecNegateVelocityY__6A6B6D6E

; ---- kind $13.
Native_RichterKind19Frame:                  ; 01C0:06F
    jsr R_RichterStateDoubled__6A6B6D6E
    jmp (NJ_RichterKind19States,x)
Native_RichterKind19Start:                  ; 01C0:07B, on into RichterKind19AtPlayer
    ldx z:zRichterObject
    lda a:OBJ_ANIMATION_AT
    cmp #$02
    bne RK19A_at0
    lda #$12
    sta a:OBJ_FRAME,x
    lda #$03
    sta a:OBJ_SPRITE_SET,x
    jsr Native_RichterObjectFromPlayer
    jsr Native_RichterObjectNextState
Native_RichterKind19AtPlayer:               ; 01C0:094
    lda #$F2
    sta z:zTemp04
    lda #$FB
    sta z:zTemp06
    jsr Native_RichterObjectAtPlayer
RK19A_at0:
    rts
Native_RichterKind19Hold:                   ; 01C0:0A0
    ldx z:zRichterObject
    jsr Native_RichterKind19AtPlayer
    lda a:OBJ_SUBSTATE
    bne RK19H_at0
    lda #$05
    jsr R_SetVelocityXFromTable__6A6B6D6E
    jsr R_NegateVelocityXIfFacingLeft__6A6B6D6E
    stz a:OBJ_FRAME,x
    jsr Native_RichterObjectNextState
    ldy #$06
RK19H_at1:
    jsr R_ClearObjectInYAndCopyPlace__6A6B6D6E
    lda #$14
    sta a:OBJ_KIND,y
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
    lda a:OBJ_SPRITE_FLIP,x
    sta a:OBJ_SPRITE_FLIP,y
    iny
    cpy #$0E
    bne RK19H_at1
RK19H_at0:
    rts

; ---- kind $14 (01C0:182, 198).
Native_RichterKind20Struck:
    stz a:OBJ_WORK_L+5
    ldy a:OBJ_HIT_BY_SLOT,x
    lda a:OBJ_HITBOX_ON,y
    cmp #$02
    bcc RK20S_at0
    lda #$01
    sta a:OBJ_WORK_L+5
    stz a:OBJ_HIT_BY_SLOT,x
RK20S_at0:
    rts
Native_RichterKind20Swing:                  ; round slot 5 by the angle and radii in its work bytes
    jsr Native_RichterKind20Struck
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcs RK20W_at0
    lda #$00
    clc
    adc a:OBJ_WORK_F,x
    sta a:OBJ_WORK_F,x
    lda #$01
    adc a:OBJ_WORK_G,x
    sta a:OBJ_WORK_G,x
RK20W_at0:
    lda a:OBJ_WORK_I,x
    cmp #$18
    bcs RK20W_at1
    lda #$40
    clc
    adc a:OBJ_WORK_H,x
    sta a:OBJ_WORK_H,x
    lda #$00
    adc a:OBJ_WORK_I,x
    sta a:OBJ_WORK_I,x
RK20W_at1:
    lda #$00
    clc
    adc a:OBJ_WORK_D,x
    sta a:OBJ_WORK_D,x
    lda #$04
    clc
    adc a:OBJ_WORK_E,x
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_H,x
    sta z:zTemp00
    lda a:OBJ_WORK_I,x
    sta z:zTemp01
    lda a:OBJ_WORK_E,x
    jsr R_VecScaleByCosine__6A6B6D6E
    stz z:zTemp00
    lda z:zProduct2
    bpl RK20W_at2
    dec z:zTemp00
RK20W_at2:
    lda a:OBJ_X_LO+5
    clc
    adc z:zProduct2
    sta a:OBJ_X_LO,x
    lda a:OBJ_X_HI+5
    adc z:zTemp00
    sta a:OBJ_X_HI,x
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_G,x
    sta z:zTemp01
    lda a:OBJ_WORK_E,x
    jsr R_VecScaleBySine__6A6B6D6E
    stz z:zTemp00
    lda z:zProduct2
    bpl RK20W_at3
    dec z:zTemp00
RK20W_at3:
    lda a:OBJ_Y_LO+5
    clc
    adc z:zProduct2
    sta a:OBJ_Y_LO,x
    lda a:OBJ_Y_HI+5
    adc z:zTemp00
    sta a:OBJ_Y_HI,x
    rts

; ---- 01C0:23D-251: the slot, and the animation's wait, running and tick.
Native_RichterObjectSlotLast:
    ldx z:zRichterObject
    rts
Native_RichterObjectAnimationWait:          ; 01C0:240: while the animation runs, the caller's caller resumes
    jsr Native_RichterObjectAnimationTick
    beq ROAW_at0
    pla
    pla
ROAW_at0:
    rts
Native_RichterObjectAnimationRunning:       ; 01C0:248: Z set when it has ended ($FF)
    jsr Native_RichterObjectAnimationTick
    lda a:OBJ_HURT_TIMER,x
    cmp #$FF
    rts
Native_RichterObjectAnimationTick:          ; 01C0:251
    lda a:OBJ_HURT_TIMER,x
    cmp #$FF
    bne ROAT_at0
    rts
ROAT_at0:
    dec a:OBJ_HURT_TIMER,x
    beq ROAT_next
    jmp E_0E0280_DA80__6A6B6D6E ; RichterObjectSetAnimation_at0 (the BNE)
ROAT_next:
    inc a:OBJ_ANIMATION_AT,x
    jmp E_0E0269_DA69__6A6B6D6E ; RichterObjectSetAnimation_at1

Native_RichterObjectHitboxOff:              ; 01C0:51B
    stz a:OBJ_HITBOX_ON,x
    rts
Native_RichterObjectHitboxOn:               ; 01C0:51F, on into RichterObjectHitboxByFrame
    lda #$01
    sta a:OBJ_HITBOX_ON,x
    jmp R_RichterObjectHitboxByFrame__6A6B6D6E
