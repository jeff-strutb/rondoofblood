; Made by tools/snes/engine/obj2_build.py: the tables and entries of the run-time-edited sprite patterns (snes/engine/obj2_NOTES.txt). Not edited by hand.
.p816
.export DissolveStep0E0B7ED, DissolveStep10CC5E1, DissolveStep12DE65E, DissolveStep13FC0EA, DissolveStep16CB6A4, DissolveWords093F, DissolveWords0E0A260, DissolveWords10CA29D, DissolveWords12DA365, DissolveWords13FA365, DissolveWords16CA260, ErodePattern05CA41B, ErodePattern05CC058, ErodePattern072A423, ErodePattern072C520, ErodePattern088C53B, ErodePattern09ED12F, ErodePattern0B4A334, ErodePattern0B4D19E, ErodePattern0CAA346, ErodePattern0E0A37D, ErodePattern0F6D679, ErodePattern10CA2F3, ErodePattern13FD5F4, ErodePattern16CA2B6, ErodePattern18DA27E, ErodeVramWords05CA43C, ErodeVramWords05CC09F, ErodeVramWords072A444, ErodeVramWords072C541, ErodeVramWords088C55C, ErodeVramWords09ED150, ErodeVramWords0B4A355, ErodeVramWords0B4D1BD, ErodeVramWords0CAA367, ErodeVramWords0E0A39E, ErodeVramWords0F6D69A, ErodeVramWords10CA314, ErodeVramWords13FD615, ErodeVramWords16CA2D7, ErodeVramWords18DA29F, MaskVramWords0AA0, MaskVramWords0D6C
.segment "CODE"
.a8
.i8

.include "state.inc"

DissolveWords093F:                                          ; And
.a8
.i8
    JUMP Obj2WordsAnd
DissolveWords0E0A260:                                          ; And
.a8
.i8
    JUMP Obj2WordsAnd
DissolveWords10CA29D:                                          ; And
.a8
.i8
    JUMP Obj2WordsAnd
DissolveWords12DA365:                                          ; And
.a8
.i8
    JUMP Obj2WordsAnd
DissolveWords13FA365:                                          ; And
.a8
.i8
    JUMP Obj2WordsAnd
DissolveWords16CA260:                                          ; And
.a8
.i8
    JUMP Obj2WordsAnd
ErodeVramWords05CA43C:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords05CC09F:                                          ; And
.a8
.i8
    JUMP Obj2WordsAnd
ErodeVramWords072A444:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords072C541:                                          ; And
.a8
.i8
    JUMP Obj2WordsAnd
ErodeVramWords088C55C:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords09ED150:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords0B4A355:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords0B4D1BD:                                          ; And
.a8
.i8
    JUMP Obj2WordsAnd
ErodeVramWords0CAA367:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords0E0A39E:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords0F6D69A:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords10CA314:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords13FD615:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords16CA2D7:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
ErodeVramWords18DA29F:                                          ; Shift
.a8
.i8
    JUMP Obj2WordsShift
MaskVramWords0AA0:                                          ; And
.a8
.i8
    JUMP Obj2WordsAnd

Obj2T_ErodePattern05CA41B:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern05CA41B:                                         ; X the pattern (0 to 7); ErodeVramWords05CA43C is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern05CA41B,y
    sta <zBiosCl
    lda Obj2T_ErodePattern05CA41B+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern05CC058:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0, $5200, $5240, $5280, $52C0, $5300, $5340, $5380, $53C0, $5400, $5440, $5480, $54C0, $5500, $5540, $5580, $55C0, $5600, $5640, $5680
ErodePattern05CC058:                                         ; X the pattern (0 to 26); ErodeVramWords05CC09F is And
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern05CC058,y
    sta <zBiosCl
    lda Obj2T_ErodePattern05CC058+1,y
    sta <zBiosCh
    JUMP Obj2WordsAnd

Obj2T_ErodePattern072A423:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern072A423:                                         ; X the pattern (0 to 7); ErodeVramWords072A444 is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern072A423,y
    sta <zBiosCl
    lda Obj2T_ErodePattern072A423+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern072C520:
    .word $2600, $2640, $2680, $26C0, $2700, $2740, $2780, $27C0
ErodePattern072C520:                                         ; X the pattern (0 to 7); ErodeVramWords072C541 is And
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern072C520,y
    sta <zBiosCl
    lda Obj2T_ErodePattern072C520+1,y
    sta <zBiosCh
    JUMP Obj2WordsAnd

Obj2T_ErodePattern088C53B:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern088C53B:                                         ; X the pattern (0 to 7); ErodeVramWords088C55C is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern088C53B,y
    sta <zBiosCl
    lda Obj2T_ErodePattern088C53B+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern09ED12F:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern09ED12F:                                         ; X the pattern (0 to 7); ErodeVramWords09ED150 is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern09ED12F,y
    sta <zBiosCl
    lda Obj2T_ErodePattern09ED12F+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern0B4A334:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern0B4A334:                                         ; X the pattern (0 to 7); ErodeVramWords0B4A355 is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern0B4A334,y
    sta <zBiosCl
    lda Obj2T_ErodePattern0B4A334+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern0B4D19E:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180
ErodePattern0B4D19E:                                         ; X the pattern (0 to 6); ErodeVramWords0B4D1BD is And
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern0B4D19E,y
    sta <zBiosCl
    lda Obj2T_ErodePattern0B4D19E+1,y
    sta <zBiosCh
    JUMP Obj2WordsAnd

Obj2T_ErodePattern0CAA346:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern0CAA346:                                         ; X the pattern (0 to 7); ErodeVramWords0CAA367 is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern0CAA346,y
    sta <zBiosCl
    lda Obj2T_ErodePattern0CAA346+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern0E0A37D:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern0E0A37D:                                         ; X the pattern (0 to 7); ErodeVramWords0E0A39E is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern0E0A37D,y
    sta <zBiosCl
    lda Obj2T_ErodePattern0E0A37D+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern0F6D679:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern0F6D679:                                         ; X the pattern (0 to 7); ErodeVramWords0F6D69A is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern0F6D679,y
    sta <zBiosCl
    lda Obj2T_ErodePattern0F6D679+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern10CA2F3:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern10CA2F3:                                         ; X the pattern (0 to 7); ErodeVramWords10CA314 is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern10CA2F3,y
    sta <zBiosCl
    lda Obj2T_ErodePattern10CA2F3+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern13FD5F4:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern13FD5F4:                                         ; X the pattern (0 to 7); ErodeVramWords13FD615 is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern13FD5F4,y
    sta <zBiosCl
    lda Obj2T_ErodePattern13FD5F4+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern16CA2B6:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern16CA2B6:                                         ; X the pattern (0 to 7); ErodeVramWords16CA2D7 is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern16CA2B6,y
    sta <zBiosCl
    lda Obj2T_ErodePattern16CA2B6+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_ErodePattern18DA27E:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0
ErodePattern18DA27E:                                         ; X the pattern (0 to 7); ErodeVramWords18DA29F is Shift
.a8
.i8
    txa
    asl a
    tay
    lda Obj2T_ErodePattern18DA27E,y
    sta <zBiosCl
    lda Obj2T_ErodePattern18DA27E+1,y
    sta <zBiosCh
    JUMP Obj2WordsShift

Obj2T_DissolveStep0E0B7ED:
    .word $2C80, $2CC0, $2D00, $2D40, $2B00, $2B40, $2B80, $3400, $3440, $3480, $34C0, $3500, $3540, $3580, $35C0, $3240, $3280, $32C0
DissolveStep0E0B7ED:                                         ; one step of a dissolve over WorkByteA..WorkByteB-1
.a8
.i8
    lda OBJ_DISSOLVE_CLOCK_F,x
    and #$01
    beq :+
    rts
:
    phx
    lda OBJ_DISSOLVE_PHASE_K,x
    CALL DissolveMask
    ldx WorkByteA
@l:
    txa
    asl a
    tay
    lda Obj2T_DissolveStep0E0B7ED,y
    sta <zBiosCl
    lda Obj2T_DissolveStep0E0B7ED+1,y
    sta <zBiosCh
    CALL Obj2WordsAnd
    inx
    cpx WorkByteB
    bcc @l
    plx
    lda OBJ_DISSOLVE_PHASE_K,x
    clc
    adc #$13
    and #$3F
    sta OBJ_DISSOLVE_PHASE_K,x
    rts

Obj2T_DissolveStep10CC5E1:
    .word $5000, $5040, $5080, $50C0, $5100, $5140, $5180, $51C0, $5200, $5240, $5280, $52C0, $5300, $5340
DissolveStep10CC5E1:                                         ; one step of a dissolve over WorkByteA..WorkByteB-1
.a8
.i8
    lda OBJ_DISSOLVE_CLOCK_D,x
    and #$01
    beq :+
    rts
:
    phx
    lda OBJ_DISSOLVE_PHASE_P,x
    CALL DissolveMask10CA272
    ldx WorkByteA
@l:
    txa
    asl a
    tay
    lda Obj2T_DissolveStep10CC5E1,y
    sta <zBiosCl
    lda Obj2T_DissolveStep10CC5E1+1,y
    sta <zBiosCh
    CALL Obj2WordsAnd
    inx
    cpx WorkByteB
    bcc @l
    plx
    lda OBJ_DISSOLVE_PHASE_P,x
    clc
    adc #$13
    and #$3F
    sta OBJ_DISSOLVE_PHASE_P,x
    rts

Obj2T_DissolveStep12DE65E:
    .word $5800, $5840, $5880, $58C0, $4240, $4300, $4340, $56C0, $5780, $57C0, $5900, $5940, $5A80, $5AC0, $5E00, $5E40, $5E80, $5EC0
DissolveStep12DE65E:                                         ; one step of a dissolve over WorkByteA..WorkByteB-1
.a8
.i8
    lda OBJ_DISSOLVE_CLOCK_D,x
    and #$01
    beq :+
    rts
:
    phx
    lda OBJ_DISSOLVE_PHASE_L,x
    CALL DissolveMask12DA33A
    ldx WorkByteA
@l:
    txa
    asl a
    tay
    lda Obj2T_DissolveStep12DE65E,y
    sta <zBiosCl
    lda Obj2T_DissolveStep12DE65E+1,y
    sta <zBiosCh
    CALL Obj2WordsAnd
    inx
    cpx WorkByteB
    bcc @l
    plx
    lda OBJ_DISSOLVE_PHASE_L,x
    clc
    adc #$11
    and #$3F
    sta OBJ_DISSOLVE_PHASE_L,x
    rts

Obj2T_DissolveStep13FC0EA:
    .word $5C40, $5C00, $5C80, $5CC0, $5D00, $5D40
DissolveStep13FC0EA:                                         ; one step of a dissolve over WorkByteA..WorkByteB-1
.a8
.i8
    lda OBJ_DISSOLVE_CLOCK_D,x
    and #$03
    beq :+
    rts
:
    phx
    lda OBJ_DISSOLVE_PHASE_N,x
    CALL DissolveMask13FA33A
    ldx WorkByteA
@l:
    txa
    asl a
    tay
    lda Obj2T_DissolveStep13FC0EA,y
    sta <zBiosCl
    lda Obj2T_DissolveStep13FC0EA+1,y
    sta <zBiosCh
    CALL Obj2WordsAnd
    inx
    cpx WorkByteB
    bcc @l
    plx
    lda OBJ_DISSOLVE_PHASE_N,x
    clc
    adc #$13
    and #$3F
    sta OBJ_DISSOLVE_PHASE_N,x
    rts

Obj2T_DissolveStep16CB6A4:
    .word $3040, $30C0, $3400, $3440, $3480, $34C0, $3500, $3540, $3580, $35C0
DissolveStep16CB6A4:                                         ; one step of a dissolve over WorkByteA..WorkByteB-1
.a8
.i8
    lda OBJ_DISSOLVE_CLOCK_J,x
    and #$01
    beq :+
    rts
:
    phx
    lda OBJ_DISSOLVE_PHASE_N,x
    CALL DissolveMask
    ldx WorkByteA
@l:
    txa
    asl a
    tay
    lda Obj2T_DissolveStep16CB6A4,y
    sta <zBiosCl
    lda Obj2T_DissolveStep16CB6A4+1,y
    sta <zBiosCh
    CALL Obj2WordsAnd
    inx
    cpx WorkByteB
    bcc @l
    plx
    lda OBJ_DISSOLVE_PHASE_N,x
    clc
    adc #$13
    and #$3F
    sta OBJ_DISSOLVE_PHASE_N,x
    rts

Obj2M0D6CLo:
    .byte $7F, $BF, $DF, $EF, $F7, $FB, $FD, $FE
Obj2M0D6CHi:
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
MaskVramWords0D6C:                                ; zTemp08-09 the place, zTemp0F the offset (high nibble) and the mask (low nibble); four words $10 apart
.a8
.i8
    phx
    lda <zTemp0F
    and #$0F
    tay
    lda <zTemp0F
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc <zTemp08
    sta <zTemp0A
    lda <zTemp09
    sta <zTemp0B
    lda #$04
    sta <zTemp0E
@l:
    lda <zTemp0A
    sta <zBiosCl
    lda <zTemp0B
    sta <zBiosCh
    CALL ObjVramReadWord
    and Obj2M0D6CLo,y
    pha
    txa
    and Obj2M0D6CHi,y
    tax
    pla
    CALL ObjVramWriteWord
    lda <zTemp0A
    clc
    adc #$10
    sta <zTemp0A
    dec <zTemp0E
    bne @l
    plx
    rts

