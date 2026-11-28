; @routine 0046:40C KernelAdpcmRead
; @run 69:5C0C
; WHAT IT DOES: Reads _AX bytes of ADPCM memory from address _CX: to memory at _BX if _DH is 0, or
; to banks from _BL on, mapped through the MPR numbered _DH (1 to 6; $87 to $FE pass the same
; test, with no MPR). _DH of 7 to $86 gives $22. On a card past 1.00 that is the card's ad_read.
; On 1.00 the kernel reads through the ports itself, and a _DH of $FF, the card's read to VRAM,
; only latches the address and returns. Nothing is known to reach it.
; HOW: CardIsVersionOne; on 1.00 waits until ADPCM is not playing (asking the version again each
; time round), latches the address, drops the byte the unit had fetched, then reads byte after
; byte. Banks are mapped by a TMA or TAM stub it writes in RAM, the MPR put back at the end.
; WAITS: yes, on KernelAdpcmStat saying playing, with the stack as the caller's; and on each byte's
; fetch, in KernelAdpcmReadByte two bytes of return address deeper.
; Entry: _AX, _BX, _CX, _DH, and _BL for banks. Exit, past 1.00: as ad_read, after X the major
; version less one and Y the minor. 1.00: X as KernelAdpcmStat's busy, Y 0, V bit 6 of the ADPCM
; control as the latch read it. To memory: A 0, N 0, Z 1, C kept. _DH $FF: A $FF, N 0, Z 1, C 1.
; Refused: A $22, N 0, Z 0, C 1. Banks: A 0, N and Z from the bank put back, C bit 3 of _DH, X the
; pages and Y the bytes left of the last bank.
KernelAdpcmRead:
    jsr CardIsVersionOne
    beq KernelAdpcmRead_at0
    jmp BiosAdRead
KernelAdpcmRead_at0:
    jsr KernelAdpcmStat
    bne KernelAdpcmRead
    lda z:zBiosCl
    sta a:AdpcmAddressLo
    lda z:zBiosCh
    sta a:AdpcmAddressHi
    jsr KernelAdpcmLatchWrite
    jsr KernelAdpcmReadByte
    lda z:zBiosDh
    beq KernelAdpcmRead_at1
    cmp #$FF
    beq KernelAdpcmRead_at4
    jmp KernelAdpcmRead_at5
KernelAdpcmRead_at1:
    jsr KernelAdpcmReadByte
    sta (zBiosBl)
    inc z:zBiosBl
    bne KernelAdpcmRead_at2
    inc z:zBiosBh
KernelAdpcmRead_at2:
    lda z:zBiosAl
    bne KernelAdpcmRead_at3
    dec z:zBiosAh
KernelAdpcmRead_at3:
    dec z:zBiosAl
    lda z:zBiosAl
    ora z:zBiosAh
    bne KernelAdpcmRead_at1
    cla
    rts
KernelAdpcmRead_at4:
    rts
KernelAdpcmRead_at5:
    cmp #$07
    bmi KernelAdpcmRead_at6
    lda #$22
    rts
KernelAdpcmRead_at6:
    tax
    lda #$01
KernelAdpcmRead_at7:
    asl a
    dex
    bne KernelAdpcmRead_at7
    sta a:AdpcmReadStub+1
    lda #$43
    sta a:AdpcmReadStub
    lda #$60
    sta a:AdpcmReadStub+2
    jsr AdpcmReadStub
    sta a:AdpcmReadSavedBank
    lda z:zBiosBl
    sta z:zBiosDl
KernelAdpcmRead_at8:
    lda z:zBiosDh
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zBiosBh
    stz z:zBiosBl
    lda #$53
    sta a:AdpcmReadStub
    lda z:zBiosDl
    jsr AdpcmReadStub
    ldx #$20
    cly
KernelAdpcmRead_at9:
    jsr KernelAdpcmReadByte
    sta (zBiosBl)
    inc z:zBiosBl
    bne KernelAdpcmRead_at10
    inc z:zBiosBh
KernelAdpcmRead_at10:
    lda z:zBiosAl
    bne KernelAdpcmRead_at11
    dec z:zBiosAh
KernelAdpcmRead_at11:
    dec z:zBiosAl
    lda z:zBiosAl
    ora z:zBiosAh
    beq KernelAdpcmRead_at12
    dey
    bne KernelAdpcmRead_at9
    dex
    bne KernelAdpcmRead_at9
    inc z:zBiosDl
    bra KernelAdpcmRead_at8
KernelAdpcmRead_at12:
    lda #$53
    sta a:AdpcmReadStub
    lda a:AdpcmReadSavedBank
    jsr AdpcmReadStub
    cla
    rts

; @routine 0046:4BD KernelAdpcmReadByte
; @run 69:5CBD
; WHAT IT DOES: Reads the next byte of ADPCM memory.
; HOW: Waits while the status's bit 7 says the unit is fetching, then its data port.
; WAITS: yes, on that bit, with the stack as the caller's.
; Entry: nothing. Exit: A the byte, N and Z from it. X, Y, C and V kept.
KernelAdpcmReadByte:
    lda a:AdpcmStatus
    bmi KernelAdpcmReadByte
    lda a:AdpcmData
    rts
