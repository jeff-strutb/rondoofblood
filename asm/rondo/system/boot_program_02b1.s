; @routine 02B1:000 BootStart02B1
; @run F8:3000
; WHAT IT DOES: BootStart of another build: writes zeros to VRAM $1100 to $110F and the VDC's control register's high
; byte, fills VRAM from 0 with 4096 words of $0110, asks the card's version. Below 3.0, or when ex_memopen has no RAM
; to give, it maps the CD RAM banks from $FFF5, reads 8 sectors from $03 to $4000 until cd_read answers zero and jumps
; there. Otherwise the card's bank goes to zRamBaseBank, LoadBootBlocks02B1 reads the first record of the load table,
; the bank above goes to MPR2 and the next to MPR3, and it jumps to $4000.
; HOW: BootStartAt.
; WAITS: yes, in the card's entries (cd_read until it answers zero).
; Entry: from a boot block; nothing is known to reach it. Exit: never: a jump to $4000.
ProgramEntry02B1 = $4000 ; where it jumps
BootStart02B1:
    st0 #$00
    st1 #$00
    st2 #$11
    st0 #$02
    lda #$10
BootStart02B1_at0:
    st1 #$00
    st2 #$00
    dec a
    bne BootStart02B1_at0
    st0 #$05
    st2 #$00
    st0 #$00
    st1 #$00
    st2 #$00
    st0 #$02
    clx
    ldy #$0F
BootStart02B1_at1:
    st1 #$10
    st2 #$01
    inx
    bne BootStart02B1_at1
    dey
    bpl BootStart02B1_at1
    jsr BiosExGetver
    cpx #$03
    bcs BootStart02B1_at2
BootStart02B1_at5:
    lda a:CardRamBase
    sta z:zRamBaseBank
    tam #$04
    inc a
    tam #$08
    inc a
    tam #$10
    inc a
    tam #$20
BootStart02B1_at3:
    lda #$00
    sta z:zBiosCl
    lda #$00
    sta z:zBiosCh
    lda #$03
    sta z:zBiosDl
    lda #$01
    sta z:zBiosDh
    lda #$00
    sta z:zBiosBl
    lda #$40
    sta z:zBiosBh
    lda #$08
    sta z:zBiosAl
    jsr BiosCdRead
    tax
    bne BootStart02B1_at3
    jmp BootStart02B1_at4
BootStart02B1_at2:
    jsr BiosExMemopen
    bcs BootStart02B1_at5
    sta z:zRamBaseBank
    cla
    jsr LoadBootBlocks02B1
    lda z:zRamBaseBank
    clc
    adc #$01
    tam #$04
    inc a
    tam #$08
BootStart02B1_at4:
    jmp ProgramEntry02B1

; @routine 02B1:07E LoadBootBlocks02B1
; @run F8:307E
; WHAT IT DOES: LoadBootBlocks with the load table at $3111 and the record's sector less $0E06.
; HOW: LoadBootBlocksAt.
; WAITS: yes, in the card's cd_read.
; Entry: A the record. Exit: as LoadBootBlocks.
LoadBootBlocks02B1:
    sta z:zBiosAl
    lda #$05
    sta z:zBiosBl
    jsr BiosMaMul8u
    lda #$11
    clc
    adc z:zBiosCl
    sta z:zTemp00
    lda #$31
    adc z:zBiosCh
    sta z:zTemp01
    ldy #$03
    lda (zTemp00),y
    sta z:zTemp08
    iny
    lda (zTemp00),y
    sta z:zTemp09
LoadBootBlocks02B1_at2:
    lda (zTemp08)
    bmi LoadBootBlocks02B1_at0
    bne LoadBootBlocks02B1_at1
    ldy #$01
    lda (zTemp08),y
    clc
    adc z:zRamBaseBank
    tam #$10
    iny
    lda (zTemp08),y
    clc
    adc z:zRamBaseBank
    tam #$20
    iny
    lda (zTemp08),y
    clc
    adc z:zRamBaseBank
    tam #$40
    lda #$04
LoadBootBlocks02B1_at3:
    clc
    adc z:zTemp08
    sta z:zTemp08
    cla
    adc z:zTemp09
    sta z:zTemp09
    bra LoadBootBlocks02B1_at2
LoadBootBlocks02B1_at0:
    rts
LoadBootBlocks02B1_at1:
    cly
    lda (zTemp00),y
    sec
    sbc #$06
    sta z:zBiosDl
    iny
    lda (zTemp00),y
    sbc #$0E
    sta z:zBiosCh
    iny
    lda (zTemp00),y
    sbc #$00
    sta z:zBiosCl
    lda #$01
    sta z:zBiosDh
    lda #$00
    sta z:zBiosBl
    lda #$80
    sta z:zBiosBh
    ldy #$01
    lda (zTemp08),y
    clc
    adc z:zBiosDl
    sta z:zBiosDl
    cla
    adc z:zBiosCh
    sta z:zBiosCh
    cla
    adc z:zBiosCl
    sta z:zBiosCl
    iny
    lda (zTemp08),y
    sta z:zBiosAl
    jsr BiosCdRead
    tax
    bne LoadBootBlocks02B1_at1
    lda #$03
    bra LoadBootBlocks02B1_at3
