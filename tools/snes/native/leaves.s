; leaves.s -- set D (ANALYSIS-NATIVE.md: the kernel), the kernel's leaf routines that run under several PC Engine
; bank states but read only game RAM (lifecycle.s, motion.s, trig.s, spawn.s, progress.s): one native routine each
; for every state (ANALYSIS-NATIVE.md 2b: a routine under several states takes nothing from them here). Hand-ported to
; 65816 for the SA-1 from the decompilation's assembly; the same game RAM in the same order, the same exits. Where
; one runs on into a routine still translated whose tables are in the kernel's bank $69 (the same under every state),
; it goes on to that routine's copy under one of them.

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_ScaleByCosine, Native_MultiplyBySineWord, Native_AngleToPoint, Native_AngleToPlayerOffset
.export Native_NextRandom, Native_ClearObjectInY, Native_ClearObject, Native_ClearObjectExceptPlace
.export Native_ClearEnemySlots, Native_ApplyVelocity, Native_ApplyVelocityY, Native_ApplyVelocityX
.export Native_NegateVelocityX, Native_NegateVelocityY, Native_StartObjectAtPlace, Native_CopyObjectPlace
.export Native_CopyObjectPlaceBack, Native_FindFreeSlotFrom30, Native_FindFreeSlotFrom20, Native_FindFreeSlotFrom50
.export Native_AddScoreWord_55B2
.export Native_AddScoreWord, Native_BitOfIndex, Native_RecordObjectEvent, Native_RecordEvent

.export Native_ClearListChannels, Native_StartListChannelKind1, Native_StartListChannel0Kind2, Native_StartListChannelKind2
.export Native_StartListChannelKind3, Native_StartScriptSlot0Kind1, Native_StartScriptSlotKind1, Native_SetScriptSlotKindAndScript
.export Native_StartScriptSlotKind2, Native_StartScriptSlotKind4, Native_StartSoleScriptSlot, Native_StartScriptSlotKind7
.export Native_ClearScriptSlot, Native_SetVelocityFromAngle, Native_AngleFromDelta
.segment "GAME"
.a8
.i8

; ---- trig.s
Native_ScaleByCosine:                       ; 0045:65D: the angle a quarter on; on into ScaleBySine
    clc
    adc #$40
    jmp R_ScaleBySine__6A6B6D6E
Native_MultiplyBySineWord:                  ; 0045:69A: zProduct0-2 = zTemp00-01 x the multiplier's low nine bits
    stz z:zProduct0
    stz z:zProduct1
    stz z:zProduct2
    lda z:zTemp00
    sta z:zTemp10
    lda z:zTemp01
    sta z:zTemp11
    stz z:zTemp12
    ldy #$09
MBSW_at1:
    lsr z:zMultiplierHi
    ror z:zMultiplierLo
    bcc MBSW_at0
    lda z:zProduct0
    clc
    adc z:zTemp10
    sta z:zProduct0
    lda z:zProduct1
    adc z:zTemp11
    sta z:zProduct1
    lda z:zProduct2
    adc z:zTemp12
    sta z:zProduct2
MBSW_at0:
    asl z:zTemp10
    rol z:zTemp11
    rol z:zTemp12
    dey
    bne MBSW_at1
    rts
Native_AngleToPoint:                        ; 0045:7CF: the angle from the object to zTemp08-0B
    lda z:zTemp08
    sec
    sbc a:OBJ_X_LO,x
    sta z:zTemp00
    lda z:zTemp09
    sbc a:OBJ_X_HI,x
    sta z:zTemp01
    lda z:zTemp0A
    sec
    sbc a:OBJ_Y_LO,x
    sta z:zTemp02
    lda z:zTemp0B
    sbc a:OBJ_Y_HI,x
    sta z:zTemp03
    jmp Native_AngleFromDelta
Native_AngleToPlayerOffset:                 ; 0045:7EF: the angle from the object to the player plus zTemp08-0B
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
    lda z:zTemp00
    clc
    adc z:zTemp08
    sta z:zTemp00
    lda z:zTemp01
    adc z:zTemp09
    sta z:zTemp01
    lda z:zTemp02
    clc
    adc z:zTemp0A
    sta z:zTemp02
    lda z:zTemp03
    adc z:zTemp0B
    sta z:zTemp03
    jmp Native_AngleFromDelta
Native_NextRandom:                          ; 0046:29A
    lda z:zRandom3
    clc
    adc z:zRandom2
    sta z:zRandom3
    lda z:zRandom2
    clc
    adc z:zRandom1
    sta z:zRandom2
    lda z:zRandom3
    adc z:zRandom1
    sta z:zRandom3
    lda z:zRandom1
    clc
    adc z:zRandom0
    sta z:zRandom1
    lda z:zRandom2
    adc z:zRandom0
    sta z:zRandom2
    lda z:zRandom3
    adc z:zRandom0
    sta z:zRandom3
    inc z:zRandom0
    bne NR_at0
    inc z:zRandom1
    bne NR_at0
    inc z:zRandom2
    bne NR_at0
    inc z:zRandom3
NR_at0:
    lda z:zRandom3
    rts

; ---- lifecycle.s
Native_ClearObjectInY:                      ; 0046:1E7: object Y cleared (X and Y kept)
    phx                                     ; (SXY, the call, SXY)
    tyx
    jsr Native_ClearObject
    txy
    plx
    rts
Native_ClearObject:                         ; 0046:1ED, on into ClearObjectExceptPlace
    stz a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_SPRITE_SET,x
    stz a:OBJ_FRAME,x
    stz a:OBJ_X_HI,x
    stz a:OBJ_X_LO,x
    stz a:OBJ_X_FRAC,x
    stz a:OBJ_Y_HI,x
    stz a:OBJ_Y_LO,x
    stz a:OBJ_Y_FRAC,x
Native_ClearObjectExceptPlace:              ; 0046:20B
    stz a:OBJ_FACING_LEFT,x
    stz a:OBJ_SPRITE_ATTR,x
    stz a:OBJ_SUBSTATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    stz a:OBJ_WORK_A,x
    stz a:OBJ_SCROLL_BAND,x
    stz a:OBJ_HURT_TIMER,x
    stz a:OBJ_SPRITE_FLIP,x
    stz a:OBJ_START_ARG,x
    stz a:OBJ_EVENT_ID,x
    stz a:OBJ_LOOP_FLAGS,x
    stz a:OBJ_PACE,x
    stz a:OBJ_HIT_STATUS,x
    stz a:OBJ_HIT_REACTION,x
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_HEALTH,x
    stz a:OBJ_WORK_B,x
    stz a:OBJ_WORK_C,x
    stz a:OBJ_HIT_TAKEN,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_WORK_D,x
    stz a:OBJ_WORK_E,x
    stz a:OBJ_WORK_F,x
    stz a:OBJ_WORK_G,x
    stz a:OBJ_WORK_H,x
    stz a:OBJ_WORK_I,x
    stz a:OBJ_WORK_J,x
    stz a:OBJ_WORK_K,x
    stz a:OBJ_WORK_L,x
    stz a:OBJ_WORK_M,x
    stz a:OBJ_WORK_N,x
    stz a:OBJ_WORK_O,x
    stz a:OBJ_WORK_P,x
    stz a:OBJ_HITBOX_DX,x
    stz a:OBJ_HITBOX_HALF_W,x
    stz a:OBJ_HITBOX_DY,x
    stz a:OBJ_HITBOX_HALF_H,x
    stz a:OBJ_INVULN_TIMER,x
    stz a:OBJ_SAVED_ATTR,x
    rts
Native_ClearEnemySlots:                     ; 0046:28D: objects $10-$53
    phx
    ldx #$10
:   jsr Native_ClearObject
    inx
    cpx #$54
    bcc :-
    plx
    rts

; ---- motion.s
Native_ApplyVelocity:                       ; 0045:5D2: X by its speed, then on into ApplyVelocityY
    stz z:zTemp10
    lda a:OBJ_VX_HI,x
    bpl :+
    dec z:zTemp10
:   lda a:OBJ_VX_LO,x
    clc
    adc a:OBJ_X_FRAC,x
    sta a:OBJ_X_FRAC,x
    lda a:OBJ_VX_HI,x
    adc a:OBJ_X_LO,x
    sta a:OBJ_X_LO,x
    lda z:zTemp10
    adc a:OBJ_X_HI,x
    sta a:OBJ_X_HI,x
Native_ApplyVelocityY:                      ; 0045:5F6
    stz z:zTemp10
    lda a:OBJ_VY_HI,x
    bpl :+
    dec z:zTemp10
:   lda a:OBJ_VY_LO,x
    clc
    adc a:OBJ_Y_FRAC,x
    sta a:OBJ_Y_FRAC,x
    lda a:OBJ_VY_HI,x
    adc a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,x
    lda z:zTemp10
    adc a:OBJ_Y_HI,x
    sta a:OBJ_Y_HI,x
    rts
Native_ApplyVelocityX:                      ; 0045:61B
    stz z:zTemp10
    lda a:OBJ_VX_HI,x
    bpl :+
    dec z:zTemp10
:   lda a:OBJ_VX_LO,x
    clc
    adc a:OBJ_X_FRAC,x
    sta a:OBJ_X_FRAC,x
    lda a:OBJ_VX_HI,x
    adc a:OBJ_X_LO,x
    sta a:OBJ_X_LO,x
    lda z:zTemp10
    adc a:OBJ_X_HI,x
    sta a:OBJ_X_HI,x
    rts
Native_NegateVelocityX:                     ; 0046:32D
    lda a:OBJ_VX_LO,x
    eor #$FF
    clc
    adc #$01
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    eor #$FF
    adc #$00
    sta a:OBJ_VX_HI,x
    rts
Native_NegateVelocityY:                     ; 0046:343
    lda a:OBJ_VY_LO,x
    eor #$FF
    clc
    adc #$01
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    eor #$FF
    adc #$00
    sta a:OBJ_VY_HI,x
    rts

; ---- spawn.s
Native_StartObjectAtPlace:                  ; 0047:15C: object Y kind A at object X's place; on into CopyObjectPlace
    sta a:OBJ_KIND,y
Native_CopyObjectPlace:                     ; 0047:15F
    lda a:OBJ_X_HI,x
    sta a:OBJ_X_HI,y
    lda a:OBJ_X_LO,x
    sta a:OBJ_X_LO,y
    lda a:OBJ_X_FRAC,x
    sta a:OBJ_X_FRAC,y
    lda a:OBJ_Y_HI,x
    sta a:OBJ_Y_HI,y
    lda a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,y
    lda a:OBJ_Y_FRAC,x
    sta a:OBJ_Y_FRAC,y
    rts
Native_CopyObjectPlaceBack:                 ; 0047:184: object X at object Y's place (X and Y kept)
    phx                                     ; (SXY, the call, SXY)
    phy
    plx
    ply
    jsr Native_CopyObjectPlace
    phx
    phy
    plx
    ply
    rts
Native_FindFreeSlotFrom30:                  ; 0047:3C8: the first empty slot of $30-$3F, cleared (C set, Y it)
    ldy #$30
FFS30_at1:
    lda a:OBJ_KIND,y
    beq FFS_found
    iny
    cpy #$40
    bcc FFS30_at1
    clc
    rts
FFS_found:
    jsr Native_ClearObjectInY
    sec
    rts
Native_FindFreeSlotFrom20:                  ; 0047:3DB: from $20
    ldy #$20
    bra FFS30_at1
Native_FindFreeSlotFrom50:                  ; 0047:3DF: $50-$53
    ldy #$50
:   lda a:OBJ_KIND,y
    beq FFS_found
    iny
    cpy #$54
    bcc :-
    clc
    rts

; ---- progress.s
Native_AddScoreWord:                        ; 0045:5A4: zTemp00-01 points (BCD) to the score, held at 999999; C set
    sed                                     ; when the 20,000s digit's odd/even bits changed
    lda z:zTemp00
    clc
    adc z:zScore0
    sta z:zScore0
    lda z:zScore1
    sta z:zTemp00
    lda z:zTemp01
ASW_at0:
Native_AddScoreWord_55B2:                ; (AddScoreByte runs on into here)
    adc z:zScore1
    sta z:zScore1
    lda #$00                    ; CLA (C kept for the ADC)
    adc z:zScore2
    sta z:zScore2
    bcc ASW_at1
    lda #$99
    sta z:zScore0
    sta z:zScore1
    sta z:zScore2
ASW_at1:
    cld
    lda z:zTemp00
    eor z:zScore1
    and #$A0
    beq :+
    sec
    rts
:   clc
    rts
Native_BitOfIndex:                          ; 0046:303: A an index: Y its byte, A its bit
    phx
    pha
    lsr a
    lsr a
    lsr a
    tay
    pla
    and #$07
    tax
    lda #$01
    cpx #$00
    beq BOI_at0
:   asl a
    dex
    bne :-
BOI_at0:
    plx
    rts
Native_RecordObjectEvent:                   ; 0046:319: the object's event, when it has one; on into RecordEvent
    lda a:OBJ_SCROLL_BAND,x
    and #$80
    beq RE_rts
    lda a:OBJ_EVENT_ID,x
Native_RecordEvent:                         ; 0046:323: event A's bit set in EventFlags
    jsr Native_BitOfIndex
    ora a:EventFlags,y
    sta a:EventFlags,y
RE_rts:
    rts

; ---- channels.s (0045:506-56E): the list channels and the script slots
Native_ClearListChannels:                   ; 0045:506: the list channels' $7F bytes cleared (TAI from KernelZeros)
    phx
    ldx #$00
:   stz a:ListChannelKind,x
    inx
    cpx #$7F
    bne :-
    plx
    rts
Native_StartListChannelKind1:               ; 0045:50F: list A on channel X, kind 1
    sta a:ListChannelList,x
    lda #$01
SLCK1_at0:
    sta a:ListChannelKind,x
    stz a:ListChannelPlace,x
    stz a:ListChannelHold,x
    rts
Native_StartListChannel0Kind2:              ; 0045:51E: channel 0; on into StartListChannelKind2
    ldx #$00                    ; CLX (the store next reads no flags)
Native_StartListChannelKind2:               ; 0045:51F
    sta a:ListChannelList,x
    lda #$02
    bra SLCK1_at0
Native_StartListChannelKind3:               ; 0045:526
    sta a:ListChannelList,x
    lda #$03
    bra SLCK1_at0
Native_StartScriptSlot0Kind1:               ; 0045:52D: slot 0; on into StartScriptSlotKind1
    ldx #$00                    ; CLX (the TAY next sets the flags)
Native_StartScriptSlotKind1:                ; 0045:52E: script A on slot X, kind 1; on into SetScriptSlotKindAndScript
    tay
    jsr Native_ClearScriptSlot
    lda #$01
Native_SetScriptSlotKindAndScript:          ; 0045:533: kind A, script Y
    sta a:ScriptSlotKind,x
    tya
    sta a:ScriptSlotScript,x
    rts
Native_StartScriptSlotKind2:                ; 0045:53C
    tay
    jsr Native_ClearScriptSlot
    lda #$02
    bra Native_SetScriptSlotKindAndScript
Native_StartScriptSlotKind4:                ; 0045:54B
    tay
    jsr Native_ClearScriptSlot
    lda #$04
    bra Native_SetScriptSlotKindAndScript
Native_StartSoleScriptSlot:                 ; 0045:552: slot 3 kind 5 when free (C set), else C clear
    tay
    lda a:ScriptSlotKind+3
    bne :+
    jsr Native_ClearScriptSlot
    lda #$05
    jsr Native_SetScriptSlotKindAndScript
    sec
    rts
:   clc
    rts
Native_StartScriptSlotKind7:                ; 0045:568
    jsr Native_ClearScriptSlot
    lda #$07
    bra Native_SetScriptSlotKindAndScript
Native_ClearScriptSlot:                     ; 0045:56E
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; ---- trig.s: SetVelocityFromAngle (0045:640), AngleFromDelta (0046:04F); AngleOfFirstQuadrant and ScaleBySine's
; tables are the kernel's ($69, every state alike)
Native_SetVelocityFromAngle:                ; the speed zTemp00-01 at angle A into the object's velocity
    pha
    jsr Native_ScaleByCosine
    lda z:zProduct2
    sta a:OBJ_VX_HI,x
    lda z:zProduct1
    sta a:OBJ_VX_LO,x
    pla
    jsr R_ScaleBySine__6A6B6D6E
    lda z:zProduct2
    sta a:OBJ_VY_HI,x
    lda z:zProduct1
    sta a:OBJ_VY_LO,x
    rts
Native_AngleFromDelta:                      ; the angle of the vector zTemp00-03 (X, Y), by quadrant
    lda z:zTemp03
    bmi AFD_at0
    lda z:zTemp01
    bmi AFD_at1
    jmp R_AngleOfFirstQuadrant__6A6B6D6E
AFD_at1:
    lda z:zTemp00
    eor #$FF
    clc
    adc #$01
    sta z:zTemp00
    lda z:zTemp01
    eor #$FF
    adc #$00
    sta z:zTemp01
    jsr R_AngleOfFirstQuadrant__6A6B6D6E
    sec
    sbc #$80
    eor #$FF
    inc a
    inc a
    rts
AFD_at0:
    lda z:zTemp01
    bpl AFD_at2
    lda z:zTemp00
    eor #$FF
    clc
    adc #$01
    sta z:zTemp00
    lda z:zTemp01
    eor #$FF
    adc #$00
    sta z:zTemp01
    lda z:zTemp02
    eor #$FF
    clc
    adc #$01
    sta z:zTemp02
    lda z:zTemp03
    eor #$FF
    adc #$00
    sta z:zTemp03
    jsr R_AngleOfFirstQuadrant__6A6B6D6E
    clc
    adc #$80
    rts
AFD_at2:
    lda z:zTemp02
    eor #$FF
    clc
    adc #$01
    sta z:zTemp02
    lda z:zTemp03
    eor #$FF
    adc #$00
    sta z:zTemp03
    jsr R_AngleOfFirstQuadrant__6A6B6D6E
    eor #$FF
    inc a
    inc a
    rts
