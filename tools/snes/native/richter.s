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
