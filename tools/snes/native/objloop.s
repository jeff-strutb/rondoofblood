; objloop.s -- set B (ANALYSIS-NATIVE.md: objects), the object loop and the hits on native SNES addressing: RunObjects
; (object_loop.s, 0259:000), ObjectHit (hit_handling.s, 0259:186), HitTestObject (hit_test.s, 024F:466), and
; AdvanceScrollX (layers.s, 0255:6F4), hand-ported to 65816 for the SA-1 from the decompilation's C and assembly.
; Their tables are the game's data at its SNES places (PCE(bank, addr), ovl.inc), read with the 65816's long X
; index (LDA_Y keeps X and gives A, N and Z as the original's LDA table,Y); HitTestObject's handlers are
; NATIVE_TABLES' (NW_ the words the game stores in zTemp00-01, NT_ the native or translated entries). Each routine is
; the original's step for step: the same game RAM written in the same order, the same exit registers.
; The decompilation names two of RunObjects' targets after other routines at the same address (RichterVecStart:
; the loop's head, $A003; ScrollSpeedsFromBands: the clear, $A073): the targets here are the original's.

.p816
.smart -

.include "native.inc"
.include "ram.inc"
.include "ovl.inc"

.export Native_RunObjects, Native_ObjectHit, Native_HitTestObject, Native_AdvanceScrollX
.import NW_HitTestObjectHandlers, NT_HitTestObjectHandlers

; A the byte at (bank, addr) + Y; N and Z from it; X, Y, C and V kept.
.macro LDA_Y bank, addr
    phx
    tyx
    lda f:0+PCE(bank, addr),x
    plx
    ora #$00
.endmacro

.segment "GAME"
.a8
.i8

; RunObjects (0259:000, object_loop.c): each object from $10 to $57: moved against the scroll of its band, cleared
; off the screen, its hit taken, held while hurt, slowed by the time-slow mode, then run by its kind; every fourth
; frame the next object cue's script. X kept.
Native_RunObjects:
    phx
    ldx #$10
L_A003:
    lda a:OBJ_KIND,x
    bne RO_at0
    jmp L_A115
RO_at0:
    lda a:OBJ_STATE,x
    bne RO_at2
    jmp L_A112
RO_at2:
    lda a:OBJ_LOOP_FLAGS,x
    and #$01
    bne RO_at4
    lda a:OBJ_SCROLL_BAND,x
    and #$7F
    tay
    stz z:zTemp00
    lda a:ScrollSpeedX,y
    bpl RO_at5
    dec z:zTemp00
RO_at5:
    lda a:OBJ_X_LO,x
    sec
    sbc a:ScrollSpeedX,y
    sta a:OBJ_X_LO,x
    lda a:OBJ_X_HI,x
    sbc z:zTemp00
    sta a:OBJ_X_HI,x
    stz z:zTemp00
    lda a:ScrollSpeedY,y
    bpl RO_at6
    dec z:zTemp00
RO_at6:
    lda a:OBJ_Y_LO,x
    sec
    sbc a:ScrollSpeedY,y
    sta a:OBJ_Y_LO,x
    lda a:OBJ_Y_HI,x
    sbc z:zTemp00
    sta a:OBJ_Y_HI,x
RO_at4:
    lda a:OBJ_STATE,x
    bne RO_at7
    jmp L_A112
RO_at7:
    lda a:OBJ_LOOP_FLAGS,x
    and #$02
    bne RO_at8
    lda a:OBJ_X_HI,x
    beq RO_at9
    bpl RO_at10
    lda a:OBJ_X_LO,x
    cmp #$80
    bcs RO_at9
L_A073:
    jsr R_VecClearObject__6A6B6D6E
    jmp L_A115
RO_at10:
    lda a:OBJ_X_LO,x
    cmp #$80
    bcs L_A073
RO_at9:
    lda a:OBJ_Y_HI,x
    beq RO_at8
    bpl RO_at11
    lda a:OBJ_Y_LO,x
    cmp #$80
    bcs RO_at8
    bra L_A073
RO_at11:
    lda a:OBJ_Y_LO,x
    cmp #$80
    bcs L_A073
RO_at8:
    jsr Native_ObjectHit
    lda a:OBJ_LOOP_FLAGS,x
    and #$04
    beq RO_at12
    lda a:OBJ_X_HI,x
    beq RO_at12
    bpl RO_at13
    cmp #$FF
    bne L_A115
    lda a:OBJ_X_LO,x
    cmp #$C0
    bcc L_A115
    bra RO_at12
RO_at13:
    cmp #$01
    bne L_A115
    lda a:OBJ_X_LO,x
    cmp #$40
    bcs L_A115
RO_at12:
    lda a:OBJ_HURT_TIMER,x
    beq RO_at14
    dec a:OBJ_HURT_TIMER,x
    lda a:OBJ_PACE,x
    and #$04
    bne RO_at14
    bra L_A115
RO_at14:
    lda a:TimeSlowMode
    beq L_A112
    cmp #$03
    bne RO_at15
    lda z:zWaveCounter
    and #$03
    bne L_A115
    bra L_A112
RO_at15:
    cmp #$02
    bne RO_at16
    lda a:OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta z:zTemp00
    lda z:zWaveCounter
    and #$07
    clc
    adc z:zTemp00
    tay
    LDA_Y $70, $A166            ; SlowModeSteps2
    bne L_A115
    bra L_A112
RO_at16:
    lda a:OBJ_PACE,x
    and #$18
    sta z:zTemp00
    lda z:zWaveCounter
    and #$07
    clc
    adc z:zTemp00
    tay
    LDA_Y $70, $A146            ; SlowModeSteps1
    bne L_A115
L_A112:
    jsr Native_DispatchByKind0259
L_A115:
    inx
    cpx #$58
    bcs RO_at17
    jmp L_A003
RO_at17:
    lda z:zWaveCounter
    and #$03
    bne RO_at18
    ldy a:ObjectCueIndex
    LDA_Y $70, $A13C            ; ObjectCueScripts
    ldx #$00                    ; CLX (StartScriptSlotKind4 reads A and X, not the flags)
    jsr R_VecStartScriptSlotKind4__6A6Bxxxx
    inc a:ObjectCueIndex
    lda a:ObjectCueIndex
    cmp #$0A
    bcc RO_at18
    stz a:ObjectCueIndex
RO_at18:
    plx
    rts

; ObjectHit (0259:186, hit_handling.c): the hit an object has taken this frame: its reaction's flash counted down,
; the attack's flags, then the damage: its invulnerable and hurt times, the flash; at no health its event, score,
; drop, sound, and the kind it turns into (or cleared); else the hit's sound.
Native_ObjectHit:
    lda a:OBJ_HIT_STATUS,x
    and #$9F
    sta a:OBJ_HIT_STATUS,x
    lda a:OBJ_HIT_REACTION,x
    and #$03
    beq OH_at0
    dec a:OBJ_HIT_REACTION,x
    lda a:OBJ_HIT_REACTION,x
    and #$03
    bne OH_at0
    lda a:OBJ_SAVED_ATTR,x
    sta a:OBJ_SPRITE_ATTR,x
OH_at0:
    lda a:OBJ_HIT_STATUS,x
    and #$80
    beq OH_at1
    jmp OH_at2
OH_at1:
    lda a:HitAttackFlags
    and #$01
    beq OH_at3
    lda a:OBJ_HIT_STATUS,x
    ora #$20
    sta a:OBJ_HIT_STATUS,x
    lda a:OBJ_LOOP_FLAGS,x
    and #$20
    bne OH_at4
OH_at3:
    lda a:HitAttackFlags
    and #$02
    beq OH_at5
    lda a:OBJ_HIT_STATUS,x
    ora #$40
    sta a:OBJ_HIT_STATUS,x
    lda a:OBJ_LOOP_FLAGS,x
    and #$40
    bne OH_at4
OH_at5:
    lda a:OBJ_HEALTH,x
    bmi OH_at2
    lda a:OBJ_HIT_TAKEN,x
    beq OH_at2
    jsr R_HitDamage__6A6B7071
    lda z:zTemp00
    bne OH_at6
    rts
OH_at6:
    ldy a:OBJ_HIT_TAKEN,x
    LDA_Y $70, $A26D            ; InvulnTimeByHit
    sta a:OBJ_INVULN_TIMER,x
    LDA_Y $70, $A27D            ; HurtTimeByHit
    sta a:OBJ_HURT_TIMER,x
    lda a:OBJ_SPRITE_ATTR,x
    sta a:OBJ_SAVED_ATTR,x
    lda #$86
    sta a:OBJ_SPRITE_ATTR,x
    lda a:OBJ_HIT_REACTION,x
    ora #$03
    sta a:OBJ_HIT_REACTION,x
    lda a:OBJ_HEALTH,x
    sec
    sbc z:zTemp00
    sta a:OBJ_HEALTH,x
    bcc OH_at4
    lda a:OBJ_HIT_STATUS,x
    lsr a
    lsr a
    lsr a
    and #$03
    tay
    LDA_Y $70, $A269            ; HitSoundByStrength
    jmp R_VecSoundIfOnFirstScreen__6A6B7071
OH_at4:
    jsr R_VecRecordObjectEvent__6A6B7071
    jsr R_ScoreForKind__6A6B7071
    jsr R_DropItemWhenHitF__6A6B7071
    jsr R_PlayHitSoundA__6A6B7071
    lda a:OBJ_HIT_STATUS,x
    and #$07
    beq OH_at7
    cmp #$07
    bne OH_at8
    jmp R_VecClearObject__6A6B6D6E
OH_at8:
    dec a
    clc
    adc #$9B
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
OH_at2:
    rts
OH_at7:
    lda a:OBJ_LOOP_FLAGS,x
    and #$FB
    sta a:OBJ_LOOP_FLAGS,x
    lda a:OBJ_PACE,x
    and #$87
    ora #$04
    sta a:OBJ_PACE,x
    lda a:OBJ_HIT_STATUS,x
    ora #$80
    sta a:OBJ_HIT_STATUS,x
    rts

; The active player-side boxes (objects.s HitListBuild): their count, the slots in the original's order ($0F down).
HitN     = .loword(NativeScratch+$A0)
HitL     = .loword(NativeScratch+$A1)  ; 16
HitStale = .loword(NativeScratch+$B1)  ; 1: a hit handler has run since the list was made
HitI     = .loword(NativeScratch+$B2)
.export HitN, HitL, HitStale

; HitTestObject (024F:466, hit_test.c): object X's hitbox (placed by its offset, on the first screen) against the
; first sixteen's (the player's side, slot 0, for an enemy's: bit 7 of OBJ_HITBOX_ON), the active ones from the list
; HitTestAllObjects makes (exactly the slots the original's loop compares, in its order); on an overlap the slot to
; OBJ_WORK_O of the other and zHitSlot, then the handler OBJ_WORK_N of the other names (HitTestObjectHandlers, its
; address in zTemp00-01 as the original's JMP (zTemp00) reads it; Y zHitSlot).
Native_HitTestObject:
    stz a:OBJ_HIT_TAKEN,x
    lda a:OBJ_HITBOX_ON,x
    bne HTO_at0
    jmp HTO_at1
HTO_at0:
    lda a:OBJ_HITBOX_HALF_W,x
    ora a:OBJ_HITBOX_HALF_H,x
    bne HTO_at2
    jmp HTO_at1
HTO_at2:
    lda a:OBJ_HITBOX_DX,x
    sta z:zTemp01
    lda a:OBJ_FACING_LEFT,x
    beq HTO_at3
    lda z:zTemp01
    eor #$FF
    inc a
    sta z:zTemp01
HTO_at3:
    stz z:zTemp00
    lda z:zTemp01
    bpl HTO_at4
    dec z:zTemp00
HTO_at4:
    clc
    adc a:OBJ_X_LO,x
    sta a:WorkByteA
    lda a:OBJ_X_HI,x
    adc z:zTemp00
    bne HTO_at1
    stz z:zTemp00
    lda a:OBJ_HITBOX_DY,x
    bpl HTO_at5
    dec z:zTemp00
HTO_at5:
    clc
    adc a:OBJ_Y_LO,x
    sta a:WorkByteB
    lda a:OBJ_Y_HI,x
    adc z:zTemp00
    bne HTO_at1
    stz a:HitI
    lda a:OBJ_HITBOX_ON,x
    bpl HTO_next
    ldy a:HitN                  ; an enemy's side tests slot 0 alone: when it is active, the list's last entry
    beq HTO_at1
    lda a:HitL-1,y
    bne HTO_at1
    dey
    sty a:HitI
HTO_next:
    ldy a:HitI                  ; the next active box of slots $0F down to 0 (HitListBuild: the original's slots
    cpy a:HitN                  ; with OBJ_HITBOX_ON set and HitboxHi 0, in its order; the others it passes by)
    bcs HTO_at1
    inc a:HitI
    lda a:HitL,y
    tay
    lda a:OBJ_HITBOX_HALF_W,x
    clc
    adc a:OBJ_HITBOX_HALF_W,y
    sta a:StreamStepLo
    lda a:OBJ_HITBOX_HALF_H,x
    clc
    adc a:OBJ_HITBOX_HALF_H,y
    sta a:StreamStepHi
    lda a:WorkByteA
    sec
    sbc a:HitboxXLo,y
    bcs HTO_at9
    eor #$FF
    inc a
HTO_at9:
    cmp a:StreamStepLo
    bcs HTO_at8
    lda a:WorkByteB
    sec
    sbc a:HitboxYLo,y
    bcs HTO_at10
    eor #$FF
    inc a
HTO_at10:
    cmp a:StreamStepHi
    bcc HTO_at11
HTO_at8:
    bra HTO_next
HTO_at1:
    rts
HTO_at11:
    lda #$01                    ; a handler runs: the list is made again after it (HitTestAllObjects)
    sta a:HitStale
    txa
    sta a:OBJ_WORK_O,y
    sty z:zHitSlot
    lda a:OBJ_WORK_N,y
    beq HTO_none                ; (to HitStoreHandler's RTS)
    dec a
    asl a                       ; C: bit 7 of the index
    tay
    phx
    tyx
    rep #$20
    .a16
    lda f:NW_HitTestObjectHandlers,x
    sta z:zTemp00               ; the handler's address, as the original's JMP (zTemp00) reads it
    lda f:NT_HitTestObjectHandlers,x
    plx
    pha                         ; its entry less one
    sep #$20
    .a8
    lda z:zTemp01               ; A the address's high byte (the original's last LDA)
    ldy z:zHitSlot              ; Y the slot, N and Z from it
    rts
HTO_none:
    rts

; AdvanceScrollX (0255:6F4, layers.c): layer X's scroll moved by its step (a signed 8.8 with a fraction), the screen
; byte kept to $0F. Exit: A the screen, N and Z from it, C and V from its add; X kept; Y the step's sign.
Native_AdvanceScrollX:
    lda a:ScrollStepXHi,x
    rol a
    rol a
    and #$01
    tay
    lda a:ScrollStepXLo,x
    clc
    adc a:ScrollXFrac,x
    sta a:ScrollXFrac,x
    lda a:ScrollStepXHi,x
    adc a:ScrollXLo,x
    sta a:ScrollXLo,x
    lda #$00
    phx
    tyx
    adc f:0+PCE($6F, $A727),x   ; AdvanceScrollXScrollXHiAdds: 0, or $FF for a step back
    plx
    pha
    clc
    adc a:ScrollXHi,x
    sta a:ScrollXHi,x
    pla
    clc
    adc a:ScrollXHiScreen,x
    and #$0F
    sta a:ScrollXHiScreen,x
    rts
