; @routine 0441:29F EffectStep0441
; @run 6C:829F
; @unreachable 6C:829F-6C:82CA no read the game makes loads disc sector 0441, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $829F runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep0441:
    bbr0 zPaused,EffectStep0441_at0
    ldx #$02
    bsr EffectStep0441_at1
    ldx #$0B
EffectStep0441_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch0441
    rts
EffectStep0441_at4:
    ldx #$03
    jmp EffectFlash0441
EffectStep0441_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep0441_at4
    ldx #$0B
EffectStep0441_at3:
    lda a:ScriptSlotKind,x
    beq EffectStep0441_at2
    stx z:zRichterObject
    bsr EffectDispatch0441
    ldx z:zRichterObject
EffectStep0441_at2:
    dex
    bpl EffectStep0441_at3
    rts

; @routine 0441:2CB EffectDispatch0441
; @run 6C:82CB
; @stop 82DB
; @unreachable 6C:82CB-6C:82DA no read the game makes loads disc sector 0441, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82CB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes0441 = $82DB ; 0441's palette effect handlers by kind
EffectDispatch0441:
    dec a
    asl a
    tay
    lda a:EffectTypes0441,y
    sta z:zTemp00
    lda a:EffectTypes0441+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0441:2E5 EffectList0441
; @run 6C:82E5
; @unreachable 6C:82E5-6C:8344 no read the game makes loads disc sector 0441, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82E5 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $8998); each palette loaded by the packed palette loader at $84BB, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists0441 = $8998 ; 0441's lists for a negative list number
LoadPackedPaletteBAt84BB = $84BB ; LoadPackedPaletteB's bytes (00C5:580) at this address
EffectList0441:
    lda a:ScriptSlotTimer,x
    beq EffectList0441_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList0441_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList0441_at1
    asl a
    tay
    lda a:EffectLists0441,y
    sta z:zTemp00
    lda a:EffectLists0441+1,y
    sta z:zTemp01
    bra EffectList0441_at2
EffectList0441_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList0441_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList0441_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList0441_at3
    jsr LoadPackedPaletteBAt84BB
    inc a:ScriptSlotField18,x
    bra EffectList0441
EffectList0441_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList0441_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList0441_at4

; @routine 0441:345 ClearEffectSlot0441
; @run 6C:8345
; @unreachable 6C:8345-6C:835D no read the game makes loads disc sector 0441, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8345 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot0441:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 0441:35E EffectFade0441
; @run 6C:835E
; @unreachable 6C:835E-6C:8406 no read the game makes loads disc sector 0441, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $835E runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89BC; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists0441 = $89BC ; 0441's fade lists for a negative list number
EffectFade0441:
    lda a:ScriptSlotTimer,x
    beq EffectFade0441_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade0441_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade0441_at1
    jmp ClearEffectSlot0441
EffectFade0441_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade0441_at2
    lda a:EffectFadeLists0441,y
    sta z:zTemp00
    lda a:EffectFadeLists0441+1,y
    sta z:zTemp01
    bra EffectFade0441_at3
EffectFade0441_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade0441_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade0441_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade0441_at4
    rts
EffectFade0441_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade0441_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade0441_at5
    dec a
EffectFade0441_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade0441_at6
    sec
    sbc #$08
EffectFade0441_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade0441_at7
    sec
    sbc #$20
EffectFade0441_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade0441_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade0441_at9

; @routine 0441:407 EffectShade0441
; @run 6C:8407
; @stop 84BB
; @unreachable 6C:8407-6C:84BA no read the game makes loads disc sector 0441, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8407 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade0441:
    lda a:ScriptSlotTimer,x
    beq EffectShade0441_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade0441_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade0441_at1
    jmp ClearEffectSlot0441
EffectShade0441_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade0441_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade0441_at2
    rts
EffectShade0441_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade0441_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade0441_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade0441_at3
    cla
EffectShade0441_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade0441_at4
    cla
EffectShade0441_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade0441_at5
    cla
EffectShade0441_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade0441_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade0441_at7
    inc z:zTemp03
EffectShade0441_at7:
    dec z:zTemp05
    bpl EffectShade0441_at8
    ldy z:zHitSlot
    jmp EffectShade0441_at9

; @routine 0441:4FB EffectColour0441
; @run 6C:84FB
; @unreachable 6C:84FB-6C:8534 no read the game makes loads disc sector 0441, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $84FB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89BC; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour0441:
    lda a:ScriptSlotScript,x
    bmi EffectColour0441_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour0441_at1
EffectColour0441_at0:
    asl a
    asl a
    adc #$BC
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour0441_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot0441

; @routine 0441:535 EffectFlash0441
; @run 6C:8535
; @stop 05C0
; @unreachable 6C:8535-6C:85BF no read the game makes loads disc sector 0441, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8535 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8667 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $8698, $8898 and $3C60;
; the colour table at $85E7 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground0441 = $8698 ; where 0441's flash keeps the background colours
SavedSprites0441 = $8898 ; where 0441's flash keeps the sprite colours
FlashColours0441 = $85E7 ; 0441's flash colours
FlashPalettes0441 = $8667 ; 0441's flash palette addresses
EffectFlash0441:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash0441_at5
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground0441,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites0441,$0100
EffectFlash0441_at5:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash0441_at0
    jmp EffectFlashEnd0441
EffectFlash0441_at0:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours0441,y
    sta z:zTemp02
    lda a:FlashColours0441+1,y
    sta z:zTemp03
    cly
EffectFlash0441_at2:
    lda a:FlashPalettes0441,y
    cmp #$FF
    bne EffectFlash0441_at4
    rts
EffectFlash0441_at4:
    sta z:zTemp08
    iny
    lda a:FlashPalettes0441,y
    sta z:zTemp09
    iny
    clx
EffectFlash0441_at1:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash0441_at1
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash0441_at2

; @routine 0441:5C0 EffectFlashEnd0441
; @run 6C:85C0
; @unreachable 6C:85C0-6C:85E6 no read the game makes loads disc sector 0441, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85C0 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $8698 (256 colours) and $8898 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd0441:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground0441,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites0441,VCE_DATA_LO,$0100
    jmp ClearEffectSlot0441

; @routine 0651:29F EffectStep0651
; @run 6C:829F
; @unreachable 6C:829F-6C:82CA no read the game makes loads disc sector 0651, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $829F runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep0651:
    bbr0 zPaused,EffectStep0651_at0
    ldx #$02
    bsr EffectStep0651_at1
    ldx #$0B
EffectStep0651_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch0651
    rts
EffectStep0651_at4:
    ldx #$03
    jmp EffectFlash0651
EffectStep0651_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep0651_at4
    ldx #$0B
EffectStep0651_at3:
    lda a:ScriptSlotKind,x
    beq EffectStep0651_at2
    stx z:zRichterObject
    bsr EffectDispatch0651
    ldx z:zRichterObject
EffectStep0651_at2:
    dex
    bpl EffectStep0651_at3
    rts

; @routine 0651:2CB EffectDispatch0651
; @run 6C:82CB
; @stop 82DB
; @unreachable 6C:82CB-6C:82DA no read the game makes loads disc sector 0651, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82CB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes0651 = $82DB ; 0651's palette effect handlers by kind
EffectDispatch0651:
    dec a
    asl a
    tay
    lda a:EffectTypes0651,y
    sta z:zTemp00
    lda a:EffectTypes0651+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0651:2E5 EffectList0651
; @run 6C:82E5
; @unreachable 6C:82E5-6C:8344 no read the game makes loads disc sector 0651, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82E5 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $8998); each palette loaded by the packed palette loader at $84BB, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists0651 = $8998 ; 0651's lists for a negative list number
EffectList0651:
    lda a:ScriptSlotTimer,x
    beq EffectList0651_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList0651_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList0651_at1
    asl a
    tay
    lda a:EffectLists0651,y
    sta z:zTemp00
    lda a:EffectLists0651+1,y
    sta z:zTemp01
    bra EffectList0651_at2
EffectList0651_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList0651_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList0651_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList0651_at3
    jsr LoadPackedPaletteBAt84BB
    inc a:ScriptSlotField18,x
    bra EffectList0651
EffectList0651_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList0651_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList0651_at4

; @routine 0651:345 ClearEffectSlot0651
; @run 6C:8345
; @unreachable 6C:8345-6C:835D no read the game makes loads disc sector 0651, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8345 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot0651:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 0651:35E EffectFade0651
; @run 6C:835E
; @unreachable 6C:835E-6C:8406 no read the game makes loads disc sector 0651, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $835E runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89AC; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists0651 = $89AC ; 0651's fade lists for a negative list number
EffectFade0651:
    lda a:ScriptSlotTimer,x
    beq EffectFade0651_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade0651_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade0651_at1
    jmp ClearEffectSlot0651
EffectFade0651_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade0651_at2
    lda a:EffectFadeLists0651,y
    sta z:zTemp00
    lda a:EffectFadeLists0651+1,y
    sta z:zTemp01
    bra EffectFade0651_at3
EffectFade0651_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade0651_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade0651_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade0651_at4
    rts
EffectFade0651_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade0651_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade0651_at5
    dec a
EffectFade0651_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade0651_at6
    sec
    sbc #$08
EffectFade0651_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade0651_at7
    sec
    sbc #$20
EffectFade0651_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade0651_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade0651_at9

; @routine 0651:407 EffectShade0651
; @run 6C:8407
; @stop 84BB
; @unreachable 6C:8407-6C:84BA no read the game makes loads disc sector 0651, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8407 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade0651:
    lda a:ScriptSlotTimer,x
    beq EffectShade0651_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade0651_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade0651_at1
    jmp ClearEffectSlot0651
EffectShade0651_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade0651_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade0651_at2
    rts
EffectShade0651_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade0651_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade0651_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade0651_at3
    cla
EffectShade0651_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade0651_at4
    cla
EffectShade0651_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade0651_at5
    cla
EffectShade0651_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade0651_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade0651_at7
    inc z:zTemp03
EffectShade0651_at7:
    dec z:zTemp05
    bpl EffectShade0651_at8
    ldy z:zHitSlot
    jmp EffectShade0651_at9

; @routine 0651:4FB EffectColour0651
; @run 6C:84FB
; @unreachable 6C:84FB-6C:8534 no read the game makes loads disc sector 0651, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $84FB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89AC; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour0651:
    lda a:ScriptSlotScript,x
    bmi EffectColour0651_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour0651_at1
EffectColour0651_at0:
    asl a
    asl a
    adc #$AC
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour0651_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot0651

; @routine 0651:535 EffectFlash0651
; @run 6C:8535
; @stop 05C0
; @unreachable 6C:8535-6C:85BF no read the game makes loads disc sector 0651, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8535 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8667 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $8698, $8898 and $3C60;
; the colour table at $85E7 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground0651 = $8698 ; where 0651's flash keeps the background colours
SavedSprites0651 = $8898 ; where 0651's flash keeps the sprite colours
FlashColours0651 = $85E7 ; 0651's flash colours
FlashPalettes0651 = $8667 ; 0651's flash palette addresses
EffectFlash0651:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash0651_at5
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground0651,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites0651,$0100
EffectFlash0651_at5:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash0651_at0
    jmp EffectFlashEnd0651
EffectFlash0651_at0:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours0651,y
    sta z:zTemp02
    lda a:FlashColours0651+1,y
    sta z:zTemp03
    cly
EffectFlash0651_at2:
    lda a:FlashPalettes0651,y
    cmp #$FF
    bne EffectFlash0651_at4
    rts
EffectFlash0651_at4:
    sta z:zTemp08
    iny
    lda a:FlashPalettes0651,y
    sta z:zTemp09
    iny
    clx
EffectFlash0651_at1:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash0651_at1
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash0651_at2

; @routine 0651:5C0 EffectFlashEnd0651
; @run 6C:85C0
; @unreachable 6C:85C0-6C:85E6 no read the game makes loads disc sector 0651, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85C0 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $8698 (256 colours) and $8898 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd0651:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground0651,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites0651,VCE_DATA_LO,$0100
    jmp ClearEffectSlot0651

; @routine 1231:29F EffectStep1231
; @run 6C:829F
; @unreachable 6C:829F-6C:82CA no read the game makes loads disc sector 1231, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $829F runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1231:
    bbr0 zPaused,EffectStep1231_at0
    ldx #$02
    bsr EffectStep1231_at1
    ldx #$0B
EffectStep1231_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1231
    rts
EffectStep1231_at4:
    ldx #$03
    jmp EffectFlash1231
EffectStep1231_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep1231_at4
    ldx #$0B
EffectStep1231_at3:
    lda a:ScriptSlotKind,x
    beq EffectStep1231_at2
    stx z:zRichterObject
    bsr EffectDispatch1231
    ldx z:zRichterObject
EffectStep1231_at2:
    dex
    bpl EffectStep1231_at3
    rts

; @routine 1231:2CB EffectDispatch1231
; @run 6C:82CB
; @stop 82DB
; @unreachable 6C:82CB-6C:82DA no read the game makes loads disc sector 1231, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82CB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes1231 = $82DB ; 1231's palette effect handlers by kind
EffectDispatch1231:
    dec a
    asl a
    tay
    lda a:EffectTypes1231,y
    sta z:zTemp00
    lda a:EffectTypes1231+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1231:2E5 EffectList1231
; @run 6C:82E5
; @unreachable 6C:82E5-6C:8344 no read the game makes loads disc sector 1231, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82E5 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $8998); each palette loaded by the packed palette loader at $84BB, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists1231 = $8998 ; 1231's lists for a negative list number
EffectList1231:
    lda a:ScriptSlotTimer,x
    beq EffectList1231_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList1231_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList1231_at1
    asl a
    tay
    lda a:EffectLists1231,y
    sta z:zTemp00
    lda a:EffectLists1231+1,y
    sta z:zTemp01
    bra EffectList1231_at2
EffectList1231_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList1231_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList1231_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList1231_at3
    jsr LoadPackedPaletteBAt84BB
    inc a:ScriptSlotField18,x
    bra EffectList1231
EffectList1231_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList1231_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList1231_at4

; @routine 1231:345 ClearEffectSlot1231
; @run 6C:8345
; @unreachable 6C:8345-6C:835D no read the game makes loads disc sector 1231, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8345 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1231:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 1231:35E EffectFade1231
; @run 6C:835E
; @unreachable 6C:835E-6C:8406 no read the game makes loads disc sector 1231, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $835E runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89B2; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists1231 = $89B2 ; 1231's fade lists for a negative list number
EffectFade1231:
    lda a:ScriptSlotTimer,x
    beq EffectFade1231_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade1231_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade1231_at1
    jmp ClearEffectSlot1231
EffectFade1231_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade1231_at2
    lda a:EffectFadeLists1231,y
    sta z:zTemp00
    lda a:EffectFadeLists1231+1,y
    sta z:zTemp01
    bra EffectFade1231_at3
EffectFade1231_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade1231_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade1231_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade1231_at4
    rts
EffectFade1231_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade1231_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade1231_at5
    dec a
EffectFade1231_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade1231_at6
    sec
    sbc #$08
EffectFade1231_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade1231_at7
    sec
    sbc #$20
EffectFade1231_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade1231_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade1231_at9

; @routine 1231:407 EffectShade1231
; @run 6C:8407
; @stop 84BB
; @unreachable 6C:8407-6C:84BA no read the game makes loads disc sector 1231, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8407 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1231:
    lda a:ScriptSlotTimer,x
    beq EffectShade1231_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade1231_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade1231_at1
    jmp ClearEffectSlot1231
EffectShade1231_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade1231_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade1231_at2
    rts
EffectShade1231_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade1231_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade1231_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade1231_at3
    cla
EffectShade1231_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade1231_at4
    cla
EffectShade1231_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade1231_at5
    cla
EffectShade1231_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade1231_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade1231_at7
    inc z:zTemp03
EffectShade1231_at7:
    dec z:zTemp05
    bpl EffectShade1231_at8
    ldy z:zHitSlot
    jmp EffectShade1231_at9

; @routine 1231:4FB EffectColour1231
; @run 6C:84FB
; @unreachable 6C:84FB-6C:8534 no read the game makes loads disc sector 1231, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $84FB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89B2; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1231:
    lda a:ScriptSlotScript,x
    bmi EffectColour1231_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour1231_at1
EffectColour1231_at0:
    asl a
    asl a
    adc #$B2
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour1231_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot1231

; @routine 1231:535 EffectFlash1231
; @run 6C:8535
; @stop 05C0
; @unreachable 6C:8535-6C:85BF no read the game makes loads disc sector 1231, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8535 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8667 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $8698, $8898 and $3C60;
; the colour table at $85E7 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground1231 = $8698 ; where 1231's flash keeps the background colours
SavedSprites1231 = $8898 ; where 1231's flash keeps the sprite colours
FlashColours1231 = $85E7 ; 1231's flash colours
FlashPalettes1231 = $8667 ; 1231's flash palette addresses
EffectFlash1231:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash1231_at5
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground1231,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites1231,$0100
EffectFlash1231_at5:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash1231_at0
    jmp EffectFlashEnd1231
EffectFlash1231_at0:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours1231,y
    sta z:zTemp02
    lda a:FlashColours1231+1,y
    sta z:zTemp03
    cly
EffectFlash1231_at2:
    lda a:FlashPalettes1231,y
    cmp #$FF
    bne EffectFlash1231_at4
    rts
EffectFlash1231_at4:
    sta z:zTemp08
    iny
    lda a:FlashPalettes1231,y
    sta z:zTemp09
    iny
    clx
EffectFlash1231_at1:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash1231_at1
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash1231_at2

; @routine 1231:5C0 EffectFlashEnd1231
; @run 6C:85C0
; @unreachable 6C:85C0-6C:85E6 no read the game makes loads disc sector 1231, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85C0 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $8698 (256 colours) and $8898 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1231:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground1231,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites1231,VCE_DATA_LO,$0100
    jmp ClearEffectSlot1231

; @routine 1845:2AE EffectStep1845
; @run 6C:82AE
; @unreachable 6C:82AE-6C:82D9 no read the game makes loads disc sector 1845, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82AE runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1845:
    bbr0 zPaused,EffectStep1845_at0
    ldx #$02
    bsr EffectStep1845_at1
    ldx #$0B
EffectStep1845_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1845
    rts
EffectStep1845_at2:
    ldx #$03
    jmp EffectFlash1845
EffectStep1845_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep1845_at2
    ldx #$0B
EffectStep1845_at4:
    lda a:ScriptSlotKind,x
    beq EffectStep1845_at3
    stx z:zRichterObject
    bsr EffectDispatch1845
    ldx z:zRichterObject
EffectStep1845_at3:
    dex
    bpl EffectStep1845_at4
    rts

; @routine 1845:2DA EffectDispatch1845
; @run 6C:82DA
; @stop 82EA
; @unreachable 6C:82DA-6C:82E9 no read the game makes loads disc sector 1845, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82DA runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82EA holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes1845 = $82EA ; 1845's palette effect handlers by kind
EffectDispatch1845:
    dec a
    asl a
    tay
    lda a:EffectTypes1845,y
    sta z:zTemp00
    lda a:EffectTypes1845+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1845:2F4 EffectList1845
; @run 6C:82F4
; @unreachable 6C:82F4-6C:8353 no read the game makes loads disc sector 1845, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82F4 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89A7); each palette loaded by the packed palette loader at $84CA, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists1845 = $89A7 ; 1845's lists for a negative list number
LoadPackedPaletteBAt84CA = $84CA ; LoadPackedPaletteB's bytes (00C5:580) at this address
EffectList1845:
    lda a:ScriptSlotTimer,x
    beq EffectList1845_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList1845_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList1845_at1
    asl a
    tay
    lda a:EffectLists1845,y
    sta z:zTemp00
    lda a:EffectLists1845+1,y
    sta z:zTemp01
    bra EffectList1845_at2
EffectList1845_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList1845_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList1845_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList1845_at3
    jsr LoadPackedPaletteBAt84CA
    inc a:ScriptSlotField18,x
    bra EffectList1845
EffectList1845_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList1845_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList1845_at4

; @routine 1845:354 ClearEffectSlot1845
; @run 6C:8354
; @unreachable 6C:8354-6C:836C no read the game makes loads disc sector 1845, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8354 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1845:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 1845:36D EffectFade1845
; @run 6C:836D
; @unreachable 6C:836D-6C:8415 no read the game makes loads disc sector 1845, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $836D runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $9412; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists1845 = $9412 ; 1845's fade lists for a negative list number
EffectFade1845:
    lda a:ScriptSlotTimer,x
    beq EffectFade1845_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade1845_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade1845_at1
    jmp ClearEffectSlot1845
EffectFade1845_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade1845_at2
    lda a:EffectFadeLists1845,y
    sta z:zTemp00
    lda a:EffectFadeLists1845+1,y
    sta z:zTemp01
    bra EffectFade1845_at3
EffectFade1845_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade1845_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade1845_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade1845_at4
    rts
EffectFade1845_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade1845_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade1845_at5
    dec a
EffectFade1845_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade1845_at6
    sec
    sbc #$08
EffectFade1845_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade1845_at7
    sec
    sbc #$20
EffectFade1845_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade1845_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade1845_at9

; @routine 1845:416 EffectShade1845
; @run 6C:8416
; @stop 84CA
; @unreachable 6C:8416-6C:84C9 no read the game makes loads disc sector 1845, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8416 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1845:
    lda a:ScriptSlotTimer,x
    beq EffectShade1845_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade1845_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade1845_at1
    jmp ClearEffectSlot1845
EffectShade1845_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade1845_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade1845_at2
    rts
EffectShade1845_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade1845_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade1845_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade1845_at3
    cla
EffectShade1845_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade1845_at4
    cla
EffectShade1845_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade1845_at5
    cla
EffectShade1845_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade1845_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade1845_at7
    inc z:zTemp03
EffectShade1845_at7:
    dec z:zTemp05
    bpl EffectShade1845_at8
    ldy z:zHitSlot
    jmp EffectShade1845_at9

; @routine 1845:50A EffectColour1845
; @run 6C:850A
; @unreachable 6C:850A-6C:8543 no read the game makes loads disc sector 1845, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $850A runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89A7; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1845:
    lda a:ScriptSlotScript,x
    bmi EffectColour1845_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour1845_at1
EffectColour1845_at0:
    asl a
    asl a
    adc #$A7
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour1845_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot1845

; @routine 1845:544 EffectFlash1845
; @run 6C:8544
; @stop 05CF
; @unreachable 6C:8544-6C:85CE no read the game makes loads disc sector 1845, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8544 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8676 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86A7, $88A7 and $3C60;
; the colour table at $85F6 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground1845 = $86A7 ; where 1845's flash keeps the background colours
SavedSprites1845 = $88A7 ; where 1845's flash keeps the sprite colours
FlashColours1845 = $85F6 ; 1845's flash colours
FlashPalettes1845 = $8676 ; 1845's flash palette addresses
EffectFlash1845:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash1845_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground1845,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites1845,$0100
EffectFlash1845_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash1845_at1
    jmp EffectFlashEnd1845
EffectFlash1845_at1:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours1845,y
    sta z:zTemp02
    lda a:FlashColours1845+1,y
    sta z:zTemp03
    cly
EffectFlash1845_at4:
    lda a:FlashPalettes1845,y
    cmp #$FF
    bne EffectFlash1845_at2
    rts
EffectFlash1845_at2:
    sta z:zTemp08
    iny
    lda a:FlashPalettes1845,y
    sta z:zTemp09
    iny
    clx
EffectFlash1845_at3:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash1845_at3
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash1845_at4

; @routine 1845:5CF EffectFlashEnd1845
; @run 6C:85CF
; @unreachable 6C:85CF-6C:85F5 no read the game makes loads disc sector 1845, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85CF runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86A7 (256 colours) and $88A7 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1845:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground1845,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites1845,VCE_DATA_LO,$0100
    jmp ClearEffectSlot1845

; @routine 1A31:29F EffectStep1A31
; @run 6C:829F
; @unreachable 6C:829F-6C:82CA no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $829F runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1A31:
    bbr0 zPaused,EffectStep1A31_at0
    ldx #$02
    bsr EffectStep1A31_at1
    ldx #$0B
EffectStep1A31_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1A31
    rts
EffectStep1A31_at4:
    ldx #$03
    jmp EffectFlash1A31
EffectStep1A31_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep1A31_at4
    ldx #$0B
EffectStep1A31_at3:
    lda a:ScriptSlotKind,x
    beq EffectStep1A31_at2
    stx z:zRichterObject
    bsr EffectDispatch1A31
    ldx z:zRichterObject
EffectStep1A31_at2:
    dex
    bpl EffectStep1A31_at3
    rts

; @routine 1A31:2CB EffectDispatch1A31
; @run 6C:82CB
; @stop 82DB
; @unreachable 6C:82CB-6C:82DA no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82CB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes1A31 = $82DB ; 1A31's palette effect handlers by kind
EffectDispatch1A31:
    dec a
    asl a
    tay
    lda a:EffectTypes1A31,y
    sta z:zTemp00
    lda a:EffectTypes1A31+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1A31:2E9 EffectList1A31
; @run 6C:82E9
; @unreachable 6C:82E9-6C:8348 no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82E9 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89C3); each palette loaded by the packed palette loader at $84BF, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists1A31 = $89C3 ; 1A31's lists for a negative list number
EffectList1A31:
    lda a:ScriptSlotTimer,x
    beq EffectList1A31_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList1A31_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList1A31_at1
    asl a
    tay
    lda a:EffectLists1A31,y
    sta z:zTemp00
    lda a:EffectLists1A31+1,y
    sta z:zTemp01
    bra EffectList1A31_at2
EffectList1A31_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList1A31_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList1A31_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList1A31_at3
    jsr LoadPackedPalette
    inc a:ScriptSlotField18,x
    bra EffectList1A31
EffectList1A31_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList1A31_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList1A31_at4

; @routine 1A31:349 ClearEffectSlot1A31
; @run 6C:8349
; @unreachable 6C:8349-6C:8361 no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8349 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1A31:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 1A31:362 EffectFade1A31
; @run 6C:8362
; @unreachable 6C:8362-6C:840A no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8362 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89D9; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists1A31 = $89D9 ; 1A31's fade lists for a negative list number
EffectFade1A31:
    lda a:ScriptSlotTimer,x
    beq EffectFade1A31_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade1A31_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade1A31_at1
    jmp ClearEffectSlot1A31
EffectFade1A31_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade1A31_at2
    lda a:EffectFadeLists1A31,y
    sta z:zTemp00
    lda a:EffectFadeLists1A31+1,y
    sta z:zTemp01
    bra EffectFade1A31_at3
EffectFade1A31_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade1A31_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade1A31_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade1A31_at4
    rts
EffectFade1A31_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade1A31_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade1A31_at5
    dec a
EffectFade1A31_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade1A31_at6
    sec
    sbc #$08
EffectFade1A31_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade1A31_at7
    sec
    sbc #$20
EffectFade1A31_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade1A31_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade1A31_at9

; @routine 1A31:40B EffectShade1A31
; @run 6C:840B
; @stop 84BF
; @unreachable 6C:840B-6C:84BE no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $840B runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1A31:
    lda a:ScriptSlotTimer,x
    beq EffectShade1A31_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade1A31_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade1A31_at1
    jmp ClearEffectSlot1A31
EffectShade1A31_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade1A31_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade1A31_at2
    rts
EffectShade1A31_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade1A31_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade1A31_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade1A31_at3
    cla
EffectShade1A31_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade1A31_at4
    cla
EffectShade1A31_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade1A31_at5
    cla
EffectShade1A31_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade1A31_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade1A31_at7
    inc z:zTemp03
EffectShade1A31_at7:
    dec z:zTemp05
    bpl EffectShade1A31_at8
    ldy z:zHitSlot
    jmp EffectShade1A31_at9

; @routine 1A31:4FF EffectColour1A31
; @run 6C:84FF
; @unreachable 6C:84FF-6C:8538 no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $84FF runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89D9; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1A31:
    lda a:ScriptSlotScript,x
    bmi EffectColour1A31_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour1A31_at1
EffectColour1A31_at0:
    asl a
    asl a
    adc #$D9
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour1A31_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot1A31

; @routine 1A31:539 EffectVceSave1A31
; @run 6C:8539
; @unreachable 6C:8539-6C:8542 no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8539 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 6: all 512 colours of the VCE saved in the Super RAM bank mapped at $A000, at $B000.
; HOW: SelectSavedBank, then a TAI of $400 bytes from the VCE's data port.
; WAITS: no.
; Entry: X the slot, Y kept for the block move. Exit: as SelectSavedBank.
EffectVceSave1A31:
    bsr SelectSavedBank1A31
    tai VCE_DATA_LO,VceSaveArea,$0400
    rts

; @routine 1A31:543 EffectVceRestore1A31
; @run 6C:8543
; @unreachable 6C:8543-6C:854C no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8543 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 7: the 512 colours written back to the VCE from the Super RAM bank mapped at $A000, at $B000.
; HOW: SelectSavedBank, then a TIA of $400 bytes to the VCE's data port.
; WAITS: no.
; Entry: X the slot, Y kept for the block move. Exit: as SelectSavedBank.
EffectVceRestore1A31:
    bsr SelectSavedBank1A31
    tia VceSaveArea,VCE_DATA_LO,$0400
    rts

; @routine 1A31:54D SelectSavedBank1A31
; @run 6C:854D
; @unreachable 6C:854D-6C:855F no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $854D runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Maps the Super RAM bank of the saved palette at $A000 and sets the VCE's colour address to 0.
; HOW: The bank is the base bank plus $12, or plus $30 when bit 0 of zIdleFlag is set; TAM for MPR5.
; WAITS: no.
; Entry: nothing. Exit: A the bank, N and Z from it, C and V from the add; X and Y kept.
SelectSavedBank1A31:
    lda #$12
    bbr0 zIdleFlag,SelectSavedBank1A31_at0
    lda #$30
SelectSavedBank1A31_at0:
    clc
    adc z:zRamBaseBank
    tam #$20
    stz a:VCE_ADDR_LO
    stz a:VCE_ADDR_HI
    rts

; @routine 1A31:560 EffectFlash1A31
; @run 6C:8560
; @stop 05EB
; @unreachable 6C:8560-6C:85EA no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8560 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8692 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86C3, $88C3 and $3C60;
; the colour table at $8612 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground1A31 = $86C3 ; where 1A31's flash keeps the background colours
SavedSprites1A31 = $88C3 ; where 1A31's flash keeps the sprite colours
FlashColours1A31 = $8612 ; 1A31's flash colours
FlashPalettes1A31 = $8692 ; 1A31's flash palette addresses
EffectFlash1A31:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash1A31_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground1A31,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites1A31,$0100
EffectFlash1A31_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash1A31_at4
    jmp EffectFlashEnd1A31
EffectFlash1A31_at4:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours1A31,y
    sta z:zTemp02
    lda a:FlashColours1A31+1,y
    sta z:zTemp03
    cly
EffectFlash1A31_at3:
    lda a:FlashPalettes1A31,y
    cmp #$FF
    bne EffectFlash1A31_at1
    rts
EffectFlash1A31_at1:
    sta z:zTemp08
    iny
    lda a:FlashPalettes1A31,y
    sta z:zTemp09
    iny
    clx
EffectFlash1A31_at2:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash1A31_at2
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash1A31_at3

; @routine 1A31:5EB EffectFlashEnd1A31
; @run 6C:85EB
; @unreachable 6C:85EB-6C:8611 no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85EB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86C3 (256 colours) and $88C3 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1A31:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground1A31,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites1A31,VCE_DATA_LO,$0100
    jmp ClearEffectSlot1A31

; @routine 1AA0:2AE EffectStep1AA0
; @run 6C:82AE
; @unreachable 6C:82AE-6C:82D9 no read the game makes loads disc sector 1AA0, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82AE runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1AA0:
    bbr0 zPaused,EffectStep1AA0_at0
    ldx #$02
    bsr EffectStep1AA0_at1
    ldx #$0B
EffectStep1AA0_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1AA0
    rts
EffectStep1AA0_at2:
    ldx #$03
    jmp EffectFlash1AA0
EffectStep1AA0_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep1AA0_at2
    ldx #$0B
EffectStep1AA0_at4:
    lda a:ScriptSlotKind,x
    beq EffectStep1AA0_at3
    stx z:zRichterObject
    bsr EffectDispatch1AA0
    ldx z:zRichterObject
EffectStep1AA0_at3:
    dex
    bpl EffectStep1AA0_at4
    rts

; @routine 1AA0:2DA EffectDispatch1AA0
; @run 6C:82DA
; @stop 82EA
; @unreachable 6C:82DA-6C:82E9 no read the game makes loads disc sector 1AA0, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82DA runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82EA holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes1AA0 = $82EA ; 1AA0's palette effect handlers by kind
EffectDispatch1AA0:
    dec a
    asl a
    tay
    lda a:EffectTypes1AA0,y
    sta z:zTemp00
    lda a:EffectTypes1AA0+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1AA0:2F4 EffectList1AA0
; @run 6C:82F4
; @unreachable 6C:82F4-6C:8353 no read the game makes loads disc sector 1AA0, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82F4 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89A7); each palette loaded by the packed palette loader at $84CA, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists1AA0 = $89A7 ; 1AA0's lists for a negative list number
EffectList1AA0:
    lda a:ScriptSlotTimer,x
    beq EffectList1AA0_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList1AA0_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList1AA0_at1
    asl a
    tay
    lda a:EffectLists1AA0,y
    sta z:zTemp00
    lda a:EffectLists1AA0+1,y
    sta z:zTemp01
    bra EffectList1AA0_at2
EffectList1AA0_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList1AA0_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList1AA0_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList1AA0_at3
    jsr LoadPackedPaletteBAt84CA
    inc a:ScriptSlotField18,x
    bra EffectList1AA0
EffectList1AA0_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList1AA0_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList1AA0_at4

; @routine 1AA0:354 ClearEffectSlot1AA0
; @run 6C:8354
; @unreachable 6C:8354-6C:836C no read the game makes loads disc sector 1AA0, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8354 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1AA0:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 1AA0:36D EffectFade1AA0
; @run 6C:836D
; @unreachable 6C:836D-6C:8415 no read the game makes loads disc sector 1AA0, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $836D runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $940E; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists1AA0 = $940E ; 1AA0's fade lists for a negative list number
EffectFade1AA0:
    lda a:ScriptSlotTimer,x
    beq EffectFade1AA0_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade1AA0_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade1AA0_at1
    jmp ClearEffectSlot1AA0
EffectFade1AA0_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade1AA0_at2
    lda a:EffectFadeLists1AA0,y
    sta z:zTemp00
    lda a:EffectFadeLists1AA0+1,y
    sta z:zTemp01
    bra EffectFade1AA0_at3
EffectFade1AA0_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade1AA0_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade1AA0_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade1AA0_at4
    rts
EffectFade1AA0_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade1AA0_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade1AA0_at5
    dec a
EffectFade1AA0_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade1AA0_at6
    sec
    sbc #$08
EffectFade1AA0_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade1AA0_at7
    sec
    sbc #$20
EffectFade1AA0_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade1AA0_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade1AA0_at9

; @routine 1AA0:416 EffectShade1AA0
; @run 6C:8416
; @stop 84CA
; @unreachable 6C:8416-6C:84C9 no read the game makes loads disc sector 1AA0, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8416 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1AA0:
    lda a:ScriptSlotTimer,x
    beq EffectShade1AA0_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade1AA0_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade1AA0_at1
    jmp ClearEffectSlot1AA0
EffectShade1AA0_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade1AA0_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade1AA0_at2
    rts
EffectShade1AA0_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade1AA0_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade1AA0_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade1AA0_at3
    cla
EffectShade1AA0_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade1AA0_at4
    cla
EffectShade1AA0_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade1AA0_at5
    cla
EffectShade1AA0_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade1AA0_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade1AA0_at7
    inc z:zTemp03
EffectShade1AA0_at7:
    dec z:zTemp05
    bpl EffectShade1AA0_at8
    ldy z:zHitSlot
    jmp EffectShade1AA0_at9

; @routine 1AA0:50A EffectColour1AA0
; @run 6C:850A
; @unreachable 6C:850A-6C:8543 no read the game makes loads disc sector 1AA0, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $850A runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89A7; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1AA0:
    lda a:ScriptSlotScript,x
    bmi EffectColour1AA0_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour1AA0_at1
EffectColour1AA0_at0:
    asl a
    asl a
    adc #$A7
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour1AA0_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot1AA0

; @routine 1AA0:544 EffectFlash1AA0
; @run 6C:8544
; @stop 05CF
; @unreachable 6C:8544-6C:85CE no read the game makes loads disc sector 1AA0, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8544 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8676 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86A7, $88A7 and $3C60;
; the colour table at $85F6 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground1AA0 = $86A7 ; where 1AA0's flash keeps the background colours
SavedSprites1AA0 = $88A7 ; where 1AA0's flash keeps the sprite colours
FlashColours1AA0 = $85F6 ; 1AA0's flash colours
FlashPalettes1AA0 = $8676 ; 1AA0's flash palette addresses
EffectFlash1AA0:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash1AA0_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground1AA0,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites1AA0,$0100
EffectFlash1AA0_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash1AA0_at1
    jmp EffectFlashEnd1AA0
EffectFlash1AA0_at1:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours1AA0,y
    sta z:zTemp02
    lda a:FlashColours1AA0+1,y
    sta z:zTemp03
    cly
EffectFlash1AA0_at4:
    lda a:FlashPalettes1AA0,y
    cmp #$FF
    bne EffectFlash1AA0_at2
    rts
EffectFlash1AA0_at2:
    sta z:zTemp08
    iny
    lda a:FlashPalettes1AA0,y
    sta z:zTemp09
    iny
    clx
EffectFlash1AA0_at3:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash1AA0_at3
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash1AA0_at4

; @routine 1AA0:5CF EffectFlashEnd1AA0
; @run 6C:85CF
; @unreachable 6C:85CF-6C:85F5 no read the game makes loads disc sector 1AA0, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85CF runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86A7 (256 colours) and $88A7 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1AA0:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground1AA0,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites1AA0,VCE_DATA_LO,$0100
    jmp ClearEffectSlot1AA0

; @routine 1B91:29F EffectStep1B91
; @run 6C:829F
; @unreachable 6C:829F-6C:82CA no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $829F runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1B91:
    bbr0 zPaused,EffectStep1B91_at0
    ldx #$02
    bsr EffectStep1B91_at1
    ldx #$0B
EffectStep1B91_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1B91
    rts
EffectStep1B91_at4:
    ldx #$03
    jmp EffectFlash1B91
EffectStep1B91_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep1B91_at4
    ldx #$0B
EffectStep1B91_at3:
    lda a:ScriptSlotKind,x
    beq EffectStep1B91_at2
    stx z:zRichterObject
    bsr EffectDispatch1B91
    ldx z:zRichterObject
EffectStep1B91_at2:
    dex
    bpl EffectStep1B91_at3
    rts

; @routine 1B91:2CB EffectDispatch1B91
; @run 6C:82CB
; @stop 82DB
; @unreachable 6C:82CB-6C:82DA no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82CB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes1B91 = $82DB ; 1B91's palette effect handlers by kind
EffectDispatch1B91:
    dec a
    asl a
    tay
    lda a:EffectTypes1B91,y
    sta z:zTemp00
    lda a:EffectTypes1B91+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1B91:2E9 EffectList1B91
; @run 6C:82E9
; @unreachable 6C:82E9-6C:8348 no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82E9 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89C3); each palette loaded by the packed palette loader at $84BF, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists1B91 = $89C3 ; 1B91's lists for a negative list number
EffectList1B91:
    lda a:ScriptSlotTimer,x
    beq EffectList1B91_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList1B91_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList1B91_at1
    asl a
    tay
    lda a:EffectLists1B91,y
    sta z:zTemp00
    lda a:EffectLists1B91+1,y
    sta z:zTemp01
    bra EffectList1B91_at2
EffectList1B91_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList1B91_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList1B91_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList1B91_at3
    jsr LoadPackedPalette
    inc a:ScriptSlotField18,x
    bra EffectList1B91
EffectList1B91_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList1B91_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList1B91_at4

; @routine 1B91:349 ClearEffectSlot1B91
; @run 6C:8349
; @unreachable 6C:8349-6C:8361 no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8349 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1B91:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 1B91:362 EffectFade1B91
; @run 6C:8362
; @unreachable 6C:8362-6C:840A no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8362 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89CF; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists1B91 = $89CF ; 1B91's fade lists for a negative list number
EffectFade1B91:
    lda a:ScriptSlotTimer,x
    beq EffectFade1B91_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade1B91_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade1B91_at1
    jmp ClearEffectSlot1B91
EffectFade1B91_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade1B91_at2
    lda a:EffectFadeLists1B91,y
    sta z:zTemp00
    lda a:EffectFadeLists1B91+1,y
    sta z:zTemp01
    bra EffectFade1B91_at3
EffectFade1B91_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade1B91_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade1B91_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade1B91_at4
    rts
EffectFade1B91_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade1B91_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade1B91_at5
    dec a
EffectFade1B91_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade1B91_at6
    sec
    sbc #$08
EffectFade1B91_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade1B91_at7
    sec
    sbc #$20
EffectFade1B91_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade1B91_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade1B91_at9

; @routine 1B91:40B EffectShade1B91
; @run 6C:840B
; @stop 84BF
; @unreachable 6C:840B-6C:84BE no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $840B runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1B91:
    lda a:ScriptSlotTimer,x
    beq EffectShade1B91_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade1B91_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade1B91_at1
    jmp ClearEffectSlot1B91
EffectShade1B91_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade1B91_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade1B91_at2
    rts
EffectShade1B91_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade1B91_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade1B91_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade1B91_at3
    cla
EffectShade1B91_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade1B91_at4
    cla
EffectShade1B91_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade1B91_at5
    cla
EffectShade1B91_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade1B91_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade1B91_at7
    inc z:zTemp03
EffectShade1B91_at7:
    dec z:zTemp05
    bpl EffectShade1B91_at8
    ldy z:zHitSlot
    jmp EffectShade1B91_at9

; @routine 1B91:4FF EffectColour1B91
; @run 6C:84FF
; @unreachable 6C:84FF-6C:8538 no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $84FF runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89CF; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1B91:
    lda a:ScriptSlotScript,x
    bmi EffectColour1B91_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour1B91_at1
EffectColour1B91_at0:
    asl a
    asl a
    adc #$CF
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour1B91_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot1B91

; @routine 1B91:539 EffectVceSave1B91
; @run 6C:8539
; @unreachable 6C:8539-6C:8542 no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8539 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 6: all 512 colours of the VCE saved in the Super RAM bank mapped at $A000, at $B000.
; HOW: SelectSavedBank, then a TAI of $400 bytes from the VCE's data port.
; WAITS: no.
; Entry: X the slot, Y kept for the block move. Exit: as SelectSavedBank.
EffectVceSave1B91:
    bsr SelectSavedBank1B91
    tai VCE_DATA_LO,VceSaveArea,$0400
    rts

; @routine 1B91:543 EffectVceRestore1B91
; @run 6C:8543
; @unreachable 6C:8543-6C:854C no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8543 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 7: the 512 colours written back to the VCE from the Super RAM bank mapped at $A000, at $B000.
; HOW: SelectSavedBank, then a TIA of $400 bytes to the VCE's data port.
; WAITS: no.
; Entry: X the slot, Y kept for the block move. Exit: as SelectSavedBank.
EffectVceRestore1B91:
    bsr SelectSavedBank1B91
    tia VceSaveArea,VCE_DATA_LO,$0400
    rts

; @routine 1B91:54D SelectSavedBank1B91
; @run 6C:854D
; @unreachable 6C:854D-6C:855F no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $854D runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Maps the Super RAM bank of the saved palette at $A000 and sets the VCE's colour address to 0.
; HOW: The bank is the base bank plus $12, or plus $30 when bit 0 of zIdleFlag is set; TAM for MPR5.
; WAITS: no.
; Entry: nothing. Exit: A the bank, N and Z from it, C and V from the add; X and Y kept.
SelectSavedBank1B91:
    lda #$12
    bbr0 zIdleFlag,SelectSavedBank1B91_at0
    lda #$30
SelectSavedBank1B91_at0:
    clc
    adc z:zRamBaseBank
    tam #$20
    stz a:VCE_ADDR_LO
    stz a:VCE_ADDR_HI
    rts

; @routine 1B91:560 EffectFlash1B91
; @run 6C:8560
; @stop 05EB
; @unreachable 6C:8560-6C:85EA no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8560 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8692 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86C3, $88C3 and $3C60;
; the colour table at $8612 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground1B91 = $86C3 ; where 1B91's flash keeps the background colours
SavedSprites1B91 = $88C3 ; where 1B91's flash keeps the sprite colours
FlashColours1B91 = $8612 ; 1B91's flash colours
FlashPalettes1B91 = $8692 ; 1B91's flash palette addresses
EffectFlash1B91:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash1B91_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground1B91,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites1B91,$0100
EffectFlash1B91_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash1B91_at4
    jmp EffectFlashEnd1B91
EffectFlash1B91_at4:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours1B91,y
    sta z:zTemp02
    lda a:FlashColours1B91+1,y
    sta z:zTemp03
    cly
EffectFlash1B91_at3:
    lda a:FlashPalettes1B91,y
    cmp #$FF
    bne EffectFlash1B91_at1
    rts
EffectFlash1B91_at1:
    sta z:zTemp08
    iny
    lda a:FlashPalettes1B91,y
    sta z:zTemp09
    iny
    clx
EffectFlash1B91_at2:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash1B91_at2
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash1B91_at3

; @routine 1B91:5EB EffectFlashEnd1B91
; @run 6C:85EB
; @unreachable 6C:85EB-6C:8611 no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85EB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86C3 (256 colours) and $88C3 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1B91:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground1B91,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites1B91,VCE_DATA_LO,$0100
    jmp ClearEffectSlot1B91

; @routine 1C2F:2AE EffectStep1C2F
; @run 6C:82AE
; @unreachable 6C:82AE-6C:82D9 no read the game makes loads disc sector 1C2F, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82AE runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1C2F:
    bbr0 zPaused,EffectStep1C2F_at0
    ldx #$02
    bsr EffectStep1C2F_at1
    ldx #$0B
EffectStep1C2F_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1C2F
    rts
EffectStep1C2F_at2:
    ldx #$03
    jmp EffectFlash1C2F
EffectStep1C2F_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep1C2F_at2
    ldx #$0B
EffectStep1C2F_at4:
    lda a:ScriptSlotKind,x
    beq EffectStep1C2F_at3
    stx z:zRichterObject
    bsr EffectDispatch1C2F
    ldx z:zRichterObject
EffectStep1C2F_at3:
    dex
    bpl EffectStep1C2F_at4
    rts

; @routine 1C2F:2DA EffectDispatch1C2F
; @run 6C:82DA
; @stop 82EA
; @unreachable 6C:82DA-6C:82E9 no read the game makes loads disc sector 1C2F, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82DA runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82EA holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes1C2F = $82EA ; 1C2F's palette effect handlers by kind
EffectDispatch1C2F:
    dec a
    asl a
    tay
    lda a:EffectTypes1C2F,y
    sta z:zTemp00
    lda a:EffectTypes1C2F+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1C2F:2F4 EffectList1C2F
; @run 6C:82F4
; @unreachable 6C:82F4-6C:8353 no read the game makes loads disc sector 1C2F, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82F4 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89A7); each palette loaded by the packed palette loader at $84CA, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists1C2F = $89A7 ; 1C2F's lists for a negative list number
EffectList1C2F:
    lda a:ScriptSlotTimer,x
    beq EffectList1C2F_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList1C2F_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList1C2F_at1
    asl a
    tay
    lda a:EffectLists1C2F,y
    sta z:zTemp00
    lda a:EffectLists1C2F+1,y
    sta z:zTemp01
    bra EffectList1C2F_at2
EffectList1C2F_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList1C2F_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList1C2F_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList1C2F_at3
    jsr LoadPackedPaletteBAt84CA
    inc a:ScriptSlotField18,x
    bra EffectList1C2F
EffectList1C2F_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList1C2F_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList1C2F_at4

; @routine 1C2F:354 ClearEffectSlot1C2F
; @run 6C:8354
; @unreachable 6C:8354-6C:836C no read the game makes loads disc sector 1C2F, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8354 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1C2F:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 1C2F:36D EffectFade1C2F
; @run 6C:836D
; @unreachable 6C:836D-6C:8415 no read the game makes loads disc sector 1C2F, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $836D runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $9410; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists1C2F = $9410 ; 1C2F's fade lists for a negative list number
EffectFade1C2F:
    lda a:ScriptSlotTimer,x
    beq EffectFade1C2F_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade1C2F_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade1C2F_at1
    jmp ClearEffectSlot1C2F
EffectFade1C2F_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade1C2F_at2
    lda a:EffectFadeLists1C2F,y
    sta z:zTemp00
    lda a:EffectFadeLists1C2F+1,y
    sta z:zTemp01
    bra EffectFade1C2F_at3
EffectFade1C2F_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade1C2F_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade1C2F_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade1C2F_at4
    rts
EffectFade1C2F_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade1C2F_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade1C2F_at5
    dec a
EffectFade1C2F_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade1C2F_at6
    sec
    sbc #$08
EffectFade1C2F_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade1C2F_at7
    sec
    sbc #$20
EffectFade1C2F_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade1C2F_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade1C2F_at9

; @routine 1C2F:416 EffectShade1C2F
; @run 6C:8416
; @stop 84CA
; @unreachable 6C:8416-6C:84C9 no read the game makes loads disc sector 1C2F, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8416 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1C2F:
    lda a:ScriptSlotTimer,x
    beq EffectShade1C2F_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade1C2F_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade1C2F_at1
    jmp ClearEffectSlot1C2F
EffectShade1C2F_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade1C2F_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade1C2F_at2
    rts
EffectShade1C2F_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade1C2F_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade1C2F_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade1C2F_at3
    cla
EffectShade1C2F_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade1C2F_at4
    cla
EffectShade1C2F_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade1C2F_at5
    cla
EffectShade1C2F_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade1C2F_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade1C2F_at7
    inc z:zTemp03
EffectShade1C2F_at7:
    dec z:zTemp05
    bpl EffectShade1C2F_at8
    ldy z:zHitSlot
    jmp EffectShade1C2F_at9

; @routine 1C2F:50A EffectColour1C2F
; @run 6C:850A
; @unreachable 6C:850A-6C:8543 no read the game makes loads disc sector 1C2F, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $850A runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89A7; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1C2F:
    lda a:ScriptSlotScript,x
    bmi EffectColour1C2F_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour1C2F_at1
EffectColour1C2F_at0:
    asl a
    asl a
    adc #$A7
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour1C2F_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot1C2F

; @routine 1C2F:544 EffectFlash1C2F
; @run 6C:8544
; @stop 05CF
; @unreachable 6C:8544-6C:85CE no read the game makes loads disc sector 1C2F, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8544 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8676 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86A7, $88A7 and $3C60;
; the colour table at $85F6 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground1C2F = $86A7 ; where 1C2F's flash keeps the background colours
SavedSprites1C2F = $88A7 ; where 1C2F's flash keeps the sprite colours
FlashColours1C2F = $85F6 ; 1C2F's flash colours
FlashPalettes1C2F = $8676 ; 1C2F's flash palette addresses
EffectFlash1C2F:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash1C2F_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground1C2F,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites1C2F,$0100
EffectFlash1C2F_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash1C2F_at1
    jmp EffectFlashEnd1C2F
EffectFlash1C2F_at1:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours1C2F,y
    sta z:zTemp02
    lda a:FlashColours1C2F+1,y
    sta z:zTemp03
    cly
EffectFlash1C2F_at4:
    lda a:FlashPalettes1C2F,y
    cmp #$FF
    bne EffectFlash1C2F_at2
    rts
EffectFlash1C2F_at2:
    sta z:zTemp08
    iny
    lda a:FlashPalettes1C2F,y
    sta z:zTemp09
    iny
    clx
EffectFlash1C2F_at3:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash1C2F_at3
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash1C2F_at4

; @routine 1C2F:5CF EffectFlashEnd1C2F
; @run 6C:85CF
; @unreachable 6C:85CF-6C:85F5 no read the game makes loads disc sector 1C2F, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85CF runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86A7 (256 colours) and $88A7 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1C2F:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground1C2F,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites1C2F,VCE_DATA_LO,$0100
    jmp ClearEffectSlot1C2F

; @routine 1CF1:29F EffectStep1CF1
; @run 6C:829F
; @unreachable 6C:829F-6C:82CA no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $829F runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1CF1:
    bbr0 zPaused,EffectStep1CF1_at0
    ldx #$02
    bsr EffectStep1CF1_at1
    ldx #$0B
EffectStep1CF1_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1CF1
    rts
EffectStep1CF1_at4:
    ldx #$03
    jmp EffectFlash1CF1
EffectStep1CF1_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep1CF1_at4
    ldx #$0B
EffectStep1CF1_at3:
    lda a:ScriptSlotKind,x
    beq EffectStep1CF1_at2
    stx z:zRichterObject
    bsr EffectDispatch1CF1
    ldx z:zRichterObject
EffectStep1CF1_at2:
    dex
    bpl EffectStep1CF1_at3
    rts

; @routine 1CF1:2CB EffectDispatch1CF1
; @run 6C:82CB
; @stop 82DB
; @unreachable 6C:82CB-6C:82DA no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82CB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes1CF1 = $82DB ; 1CF1's palette effect handlers by kind
EffectDispatch1CF1:
    dec a
    asl a
    tay
    lda a:EffectTypes1CF1,y
    sta z:zTemp00
    lda a:EffectTypes1CF1+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1CF1:2E9 EffectList1CF1
; @run 6C:82E9
; @unreachable 6C:82E9-6C:8348 no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82E9 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89C3); each palette loaded by the packed palette loader at $84BF, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists1CF1 = $89C3 ; 1CF1's lists for a negative list number
EffectList1CF1:
    lda a:ScriptSlotTimer,x
    beq EffectList1CF1_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList1CF1_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList1CF1_at1
    asl a
    tay
    lda a:EffectLists1CF1,y
    sta z:zTemp00
    lda a:EffectLists1CF1+1,y
    sta z:zTemp01
    bra EffectList1CF1_at2
EffectList1CF1_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList1CF1_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList1CF1_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList1CF1_at3
    jsr LoadPackedPalette
    inc a:ScriptSlotField18,x
    bra EffectList1CF1
EffectList1CF1_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList1CF1_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList1CF1_at4

; @routine 1CF1:349 ClearEffectSlot1CF1
; @run 6C:8349
; @unreachable 6C:8349-6C:8361 no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8349 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1CF1:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 1CF1:362 EffectFade1CF1
; @run 6C:8362
; @unreachable 6C:8362-6C:840A no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8362 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89D1; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists1CF1 = $89D1 ; 1CF1's fade lists for a negative list number
EffectFade1CF1:
    lda a:ScriptSlotTimer,x
    beq EffectFade1CF1_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade1CF1_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade1CF1_at1
    jmp ClearEffectSlot1CF1
EffectFade1CF1_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade1CF1_at2
    lda a:EffectFadeLists1CF1,y
    sta z:zTemp00
    lda a:EffectFadeLists1CF1+1,y
    sta z:zTemp01
    bra EffectFade1CF1_at3
EffectFade1CF1_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade1CF1_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade1CF1_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade1CF1_at4
    rts
EffectFade1CF1_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade1CF1_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade1CF1_at5
    dec a
EffectFade1CF1_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade1CF1_at6
    sec
    sbc #$08
EffectFade1CF1_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade1CF1_at7
    sec
    sbc #$20
EffectFade1CF1_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade1CF1_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade1CF1_at9

; @routine 1CF1:40B EffectShade1CF1
; @run 6C:840B
; @stop 84BF
; @unreachable 6C:840B-6C:84BE no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $840B runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1CF1:
    lda a:ScriptSlotTimer,x
    beq EffectShade1CF1_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade1CF1_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade1CF1_at1
    jmp ClearEffectSlot1CF1
EffectShade1CF1_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade1CF1_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade1CF1_at2
    rts
EffectShade1CF1_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade1CF1_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade1CF1_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade1CF1_at3
    cla
EffectShade1CF1_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade1CF1_at4
    cla
EffectShade1CF1_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade1CF1_at5
    cla
EffectShade1CF1_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade1CF1_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade1CF1_at7
    inc z:zTemp03
EffectShade1CF1_at7:
    dec z:zTemp05
    bpl EffectShade1CF1_at8
    ldy z:zHitSlot
    jmp EffectShade1CF1_at9

; @routine 1CF1:4FF EffectColour1CF1
; @run 6C:84FF
; @unreachable 6C:84FF-6C:8538 no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $84FF runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89D1; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1CF1:
    lda a:ScriptSlotScript,x
    bmi EffectColour1CF1_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour1CF1_at1
EffectColour1CF1_at0:
    asl a
    asl a
    adc #$D1
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour1CF1_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot1CF1

; @routine 1CF1:539 EffectVceSave1CF1
; @run 6C:8539
; @unreachable 6C:8539-6C:8542 no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8539 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 6: all 512 colours of the VCE saved in the Super RAM bank mapped at $A000, at $B000.
; HOW: SelectSavedBank, then a TAI of $400 bytes from the VCE's data port.
; WAITS: no.
; Entry: X the slot, Y kept for the block move. Exit: as SelectSavedBank.
EffectVceSave1CF1:
    bsr SelectSavedBank1CF1
    tai VCE_DATA_LO,VceSaveArea,$0400
    rts

; @routine 1CF1:543 EffectVceRestore1CF1
; @run 6C:8543
; @unreachable 6C:8543-6C:854C no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8543 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 7: the 512 colours written back to the VCE from the Super RAM bank mapped at $A000, at $B000.
; HOW: SelectSavedBank, then a TIA of $400 bytes to the VCE's data port.
; WAITS: no.
; Entry: X the slot, Y kept for the block move. Exit: as SelectSavedBank.
EffectVceRestore1CF1:
    bsr SelectSavedBank1CF1
    tia VceSaveArea,VCE_DATA_LO,$0400
    rts

; @routine 1CF1:54D SelectSavedBank1CF1
; @run 6C:854D
; @unreachable 6C:854D-6C:855F no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $854D runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Maps the Super RAM bank of the saved palette at $A000 and sets the VCE's colour address to 0.
; HOW: The bank is the base bank plus $12, or plus $30 when bit 0 of zIdleFlag is set; TAM for MPR5.
; WAITS: no.
; Entry: nothing. Exit: A the bank, N and Z from it, C and V from the add; X and Y kept.
SelectSavedBank1CF1:
    lda #$12
    bbr0 zIdleFlag,SelectSavedBank1CF1_at0
    lda #$30
SelectSavedBank1CF1_at0:
    clc
    adc z:zRamBaseBank
    tam #$20
    stz a:VCE_ADDR_LO
    stz a:VCE_ADDR_HI
    rts

; @routine 1CF1:560 EffectFlash1CF1
; @run 6C:8560
; @stop 05EB
; @unreachable 6C:8560-6C:85EA no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8560 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8692 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86C3, $88C3 and $3C60;
; the colour table at $8612 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground1CF1 = $86C3 ; where 1CF1's flash keeps the background colours
SavedSprites1CF1 = $88C3 ; where 1CF1's flash keeps the sprite colours
FlashColours1CF1 = $8612 ; 1CF1's flash colours
FlashPalettes1CF1 = $8692 ; 1CF1's flash palette addresses
EffectFlash1CF1:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash1CF1_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground1CF1,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites1CF1,$0100
EffectFlash1CF1_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash1CF1_at4
    jmp EffectFlashEnd1CF1
EffectFlash1CF1_at4:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours1CF1,y
    sta z:zTemp02
    lda a:FlashColours1CF1+1,y
    sta z:zTemp03
    cly
EffectFlash1CF1_at3:
    lda a:FlashPalettes1CF1,y
    cmp #$FF
    bne EffectFlash1CF1_at1
    rts
EffectFlash1CF1_at1:
    sta z:zTemp08
    iny
    lda a:FlashPalettes1CF1,y
    sta z:zTemp09
    iny
    clx
EffectFlash1CF1_at2:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash1CF1_at2
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash1CF1_at3

; @routine 1CF1:5EB EffectFlashEnd1CF1
; @run 6C:85EB
; @unreachable 6C:85EB-6C:8611 no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85EB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86C3 (256 colours) and $88C3 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1CF1:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground1CF1,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites1CF1,VCE_DATA_LO,$0100
    jmp ClearEffectSlot1CF1

; @routine 1DDA:2AE EffectStep1DDA
; @run 6C:82AE
; @unreachable 6C:82AE-6C:82D9 no read the game makes loads disc sector 1DDA, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82AE runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1DDA:
    bbr0 zPaused,EffectStep1DDA_at0
    ldx #$02
    bsr EffectStep1DDA_at1
    ldx #$0B
EffectStep1DDA_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1DDA
    rts
EffectStep1DDA_at2:
    ldx #$03
    jmp EffectFlash1DDA
EffectStep1DDA_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep1DDA_at2
    ldx #$0B
EffectStep1DDA_at4:
    lda a:ScriptSlotKind,x
    beq EffectStep1DDA_at3
    stx z:zRichterObject
    bsr EffectDispatch1DDA
    ldx z:zRichterObject
EffectStep1DDA_at3:
    dex
    bpl EffectStep1DDA_at4
    rts

; @routine 1DDA:2DA EffectDispatch1DDA
; @run 6C:82DA
; @stop 82EA
; @unreachable 6C:82DA-6C:82E9 no read the game makes loads disc sector 1DDA, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82DA runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82EA holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes1DDA = $82EA ; 1DDA's palette effect handlers by kind
EffectDispatch1DDA:
    dec a
    asl a
    tay
    lda a:EffectTypes1DDA,y
    sta z:zTemp00
    lda a:EffectTypes1DDA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1DDA:2F4 EffectList1DDA
; @run 6C:82F4
; @unreachable 6C:82F4-6C:8353 no read the game makes loads disc sector 1DDA, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82F4 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89A7); each palette loaded by the packed palette loader at $84CA, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists1DDA = $89A7 ; 1DDA's lists for a negative list number
EffectList1DDA:
    lda a:ScriptSlotTimer,x
    beq EffectList1DDA_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList1DDA_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList1DDA_at1
    asl a
    tay
    lda a:EffectLists1DDA,y
    sta z:zTemp00
    lda a:EffectLists1DDA+1,y
    sta z:zTemp01
    bra EffectList1DDA_at2
EffectList1DDA_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList1DDA_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList1DDA_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList1DDA_at3
    jsr LoadPackedPaletteBAt84CA
    inc a:ScriptSlotField18,x
    bra EffectList1DDA
EffectList1DDA_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList1DDA_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList1DDA_at4

; @routine 1DDA:354 ClearEffectSlot1DDA
; @run 6C:8354
; @unreachable 6C:8354-6C:836C no read the game makes loads disc sector 1DDA, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8354 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1DDA:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 1DDA:36D EffectFade1DDA
; @run 6C:836D
; @unreachable 6C:836D-6C:8415 no read the game makes loads disc sector 1DDA, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $836D runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $9416; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists1DDA = $9416 ; 1DDA's fade lists for a negative list number
EffectFade1DDA:
    lda a:ScriptSlotTimer,x
    beq EffectFade1DDA_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade1DDA_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade1DDA_at1
    jmp ClearEffectSlot1DDA
EffectFade1DDA_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade1DDA_at2
    lda a:EffectFadeLists1DDA,y
    sta z:zTemp00
    lda a:EffectFadeLists1DDA+1,y
    sta z:zTemp01
    bra EffectFade1DDA_at3
EffectFade1DDA_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade1DDA_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade1DDA_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade1DDA_at4
    rts
EffectFade1DDA_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade1DDA_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade1DDA_at5
    dec a
EffectFade1DDA_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade1DDA_at6
    sec
    sbc #$08
EffectFade1DDA_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade1DDA_at7
    sec
    sbc #$20
EffectFade1DDA_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade1DDA_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade1DDA_at9

; @routine 1DDA:416 EffectShade1DDA
; @run 6C:8416
; @stop 84CA
; @unreachable 6C:8416-6C:84C9 no read the game makes loads disc sector 1DDA, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8416 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1DDA:
    lda a:ScriptSlotTimer,x
    beq EffectShade1DDA_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade1DDA_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade1DDA_at1
    jmp ClearEffectSlot1DDA
EffectShade1DDA_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade1DDA_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade1DDA_at2
    rts
EffectShade1DDA_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade1DDA_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade1DDA_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade1DDA_at3
    cla
EffectShade1DDA_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade1DDA_at4
    cla
EffectShade1DDA_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade1DDA_at5
    cla
EffectShade1DDA_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade1DDA_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade1DDA_at7
    inc z:zTemp03
EffectShade1DDA_at7:
    dec z:zTemp05
    bpl EffectShade1DDA_at8
    ldy z:zHitSlot
    jmp EffectShade1DDA_at9

; @routine 1DDA:50A EffectColour1DDA
; @run 6C:850A
; @unreachable 6C:850A-6C:8543 no read the game makes loads disc sector 1DDA, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $850A runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89A7; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1DDA:
    lda a:ScriptSlotScript,x
    bmi EffectColour1DDA_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour1DDA_at1
EffectColour1DDA_at0:
    asl a
    asl a
    adc #$A7
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour1DDA_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot1DDA

; @routine 1DDA:544 EffectFlash1DDA
; @run 6C:8544
; @stop 05CF
; @unreachable 6C:8544-6C:85CE no read the game makes loads disc sector 1DDA, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8544 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8676 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86A7, $88A7 and $3C60;
; the colour table at $85F6 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground1DDA = $86A7 ; where 1DDA's flash keeps the background colours
SavedSprites1DDA = $88A7 ; where 1DDA's flash keeps the sprite colours
FlashColours1DDA = $85F6 ; 1DDA's flash colours
FlashPalettes1DDA = $8676 ; 1DDA's flash palette addresses
EffectFlash1DDA:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash1DDA_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground1DDA,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites1DDA,$0100
EffectFlash1DDA_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash1DDA_at1
    jmp EffectFlashEnd1DDA
EffectFlash1DDA_at1:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours1DDA,y
    sta z:zTemp02
    lda a:FlashColours1DDA+1,y
    sta z:zTemp03
    cly
EffectFlash1DDA_at4:
    lda a:FlashPalettes1DDA,y
    cmp #$FF
    bne EffectFlash1DDA_at2
    rts
EffectFlash1DDA_at2:
    sta z:zTemp08
    iny
    lda a:FlashPalettes1DDA,y
    sta z:zTemp09
    iny
    clx
EffectFlash1DDA_at3:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash1DDA_at3
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash1DDA_at4

; @routine 1DDA:5CF EffectFlashEnd1DDA
; @run 6C:85CF
; @unreachable 6C:85CF-6C:85F5 no read the game makes loads disc sector 1DDA, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85CF runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86A7 (256 colours) and $88A7 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1DDA:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground1DDA,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites1DDA,VCE_DATA_LO,$0100
    jmp ClearEffectSlot1DDA

; @routine 25F7:29F EffectStep25F7
; @run 6C:829F
; @unreachable 6C:829F-6C:82CA no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $829F runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep25F7:
    bbr0 zPaused,EffectStep25F7_at0
    ldx #$02
    bsr EffectStep25F7_at1
    ldx #$0B
EffectStep25F7_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch25F7
    rts
EffectStep25F7_at4:
    ldx #$03
    jmp EffectFlash25F7
EffectStep25F7_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep25F7_at4
    ldx #$0B
EffectStep25F7_at3:
    lda a:ScriptSlotKind,x
    beq EffectStep25F7_at2
    stx z:zRichterObject
    bsr EffectDispatch25F7
    ldx z:zRichterObject
EffectStep25F7_at2:
    dex
    bpl EffectStep25F7_at3
    rts

; @routine 25F7:2CB EffectDispatch25F7
; @run 6C:82CB
; @stop 82DB
; @unreachable 6C:82CB-6C:82DA no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82CB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectTypes25F7 = $82DB ; 25F7's palette effect handlers by kind
EffectDispatch25F7:
    dec a
    asl a
    tay
    lda a:EffectTypes25F7,y
    sta z:zTemp00
    lda a:EffectTypes25F7+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 25F7:2E9 EffectList25F7
; @run 6C:82E9
; @unreachable 6C:82E9-6C:8348 no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $82E9 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89C3); each palette loaded by the packed palette loader at $84BF, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectLists25F7 = $89C3 ; 25F7's lists for a negative list number
EffectList25F7:
    lda a:ScriptSlotTimer,x
    beq EffectList25F7_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList25F7_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList25F7_at1
    asl a
    tay
    lda a:EffectLists25F7,y
    sta z:zTemp00
    lda a:EffectLists25F7+1,y
    sta z:zTemp01
    bra EffectList25F7_at2
EffectList25F7_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList25F7_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList25F7_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList25F7_at3
    jsr LoadPackedPalette
    inc a:ScriptSlotField18,x
    bra EffectList25F7
EffectList25F7_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList25F7_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList25F7_at4

; @routine 25F7:349 ClearEffectSlot25F7
; @run 6C:8349
; @unreachable 6C:8349-6C:8361 no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8349 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot25F7:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 25F7:362 EffectFade25F7
; @run 6C:8362
; @unreachable 6C:8362-6C:840A no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8362 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $9410; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFadeLists25F7 = $9410 ; 25F7's fade lists for a negative list number
EffectFade25F7:
    lda a:ScriptSlotTimer,x
    beq EffectFade25F7_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade25F7_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade25F7_at1
    jmp ClearEffectSlot25F7
EffectFade25F7_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade25F7_at2
    lda a:EffectFadeLists25F7,y
    sta z:zTemp00
    lda a:EffectFadeLists25F7+1,y
    sta z:zTemp01
    bra EffectFade25F7_at3
EffectFade25F7_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade25F7_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade25F7_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade25F7_at4
    rts
EffectFade25F7_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade25F7_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade25F7_at5
    dec a
EffectFade25F7_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade25F7_at6
    sec
    sbc #$08
EffectFade25F7_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade25F7_at7
    sec
    sbc #$20
EffectFade25F7_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade25F7_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade25F7_at9

; @routine 25F7:40B EffectShade25F7
; @run 6C:840B
; @stop 84BF
; @unreachable 6C:840B-6C:84BE no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $840B runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade25F7:
    lda a:ScriptSlotTimer,x
    beq EffectShade25F7_at0
    dec a:ScriptSlotTimer,x
    rts
EffectShade25F7_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade25F7_at1
    jmp ClearEffectSlot25F7
EffectShade25F7_at1:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade25F7_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade25F7_at2
    rts
EffectShade25F7_at2:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade25F7_at8:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade25F7_at6:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade25F7_at3
    cla
EffectShade25F7_at3:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade25F7_at4
    cla
EffectShade25F7_at4:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade25F7_at5
    cla
EffectShade25F7_at5:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade25F7_at6
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade25F7_at7
    inc z:zTemp03
EffectShade25F7_at7:
    dec z:zTemp05
    bpl EffectShade25F7_at8
    ldy z:zHitSlot
    jmp EffectShade25F7_at9

; @routine 25F7:4FF EffectColour25F7
; @run 6C:84FF
; @unreachable 6C:84FF-6C:8538 no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $84FF runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89C3; the four bytes go to the VCE ports.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour25F7:
    lda a:ScriptSlotScript,x
    bmi EffectColour25F7_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour25F7_at1
EffectColour25F7_at0:
    asl a
    asl a
    adc #$C3
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour25F7_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot25F7

; @routine 25F7:539 EffectVceSave25F7
; @run 6C:8539
; @unreachable 6C:8539-6C:8542 no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8539 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 6: all 512 colours of the VCE saved in the Super RAM bank mapped at $A000, at $B000.
; HOW: SelectSavedBank, then a TAI of $400 bytes from the VCE's data port.
; WAITS: no.
; Entry: X the slot, Y kept for the block move. Exit: as SelectSavedBank.
EffectVceSave25F7:
    bsr SelectSavedBank25F7
    tai VCE_DATA_LO,VceSaveArea,$0400
    rts

; @routine 25F7:543 EffectVceRestore25F7
; @run 6C:8543
; @unreachable 6C:8543-6C:854C no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8543 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 7: the 512 colours written back to the VCE from the Super RAM bank mapped at $A000, at $B000.
; HOW: SelectSavedBank, then a TIA of $400 bytes to the VCE's data port.
; WAITS: no.
; Entry: X the slot, Y kept for the block move. Exit: as SelectSavedBank.
EffectVceRestore25F7:
    bsr SelectSavedBank25F7
    tia VceSaveArea,VCE_DATA_LO,$0400
    rts

; @routine 25F7:54D SelectSavedBank25F7
; @run 6C:854D
; @unreachable 6C:854D-6C:855F no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $854D runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Maps the Super RAM bank of the saved palette at $A000 and sets the VCE's colour address to 0.
; HOW: The bank is the base bank plus $12, or plus $30 when bit 0 of zIdleFlag is set; TAM for MPR5.
; WAITS: no.
; Entry: nothing. Exit: A the bank, N and Z from it, C and V from the add; X and Y kept.
SelectSavedBank25F7:
    lda #$12
    bbr0 zIdleFlag,SelectSavedBank25F7_at0
    lda #$30
SelectSavedBank25F7_at0:
    clc
    adc z:zRamBaseBank
    tam #$20
    stz a:VCE_ADDR_LO
    stz a:VCE_ADDR_HI
    rts

; @routine 25F7:560 EffectFlash25F7
; @run 6C:8560
; @stop 05EB
; @unreachable 6C:8560-6C:85EA no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8560 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8692 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86C3, $88C3 and $3C60;
; the colour table at $8612 indexed by the list number times 32 and the count times 2.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
SavedBackground25F7 = $86C3 ; where 25F7's flash keeps the background colours
SavedSprites25F7 = $88C3 ; where 25F7's flash keeps the sprite colours
FlashColours25F7 = $8612 ; 25F7's flash colours
FlashPalettes25F7 = $8692 ; 25F7's flash palette addresses
EffectFlash25F7:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash25F7_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground25F7,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites25F7,$0100
EffectFlash25F7_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash25F7_at4
    jmp EffectFlashEnd25F7
EffectFlash25F7_at4:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours25F7,y
    sta z:zTemp02
    lda a:FlashColours25F7+1,y
    sta z:zTemp03
    cly
EffectFlash25F7_at3:
    lda a:FlashPalettes25F7,y
    cmp #$FF
    bne EffectFlash25F7_at1
    rts
EffectFlash25F7_at1:
    sta z:zTemp08
    iny
    lda a:FlashPalettes25F7,y
    sta z:zTemp09
    iny
    clx
EffectFlash25F7_at2:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash25F7_at2
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash25F7_at3

; @routine 25F7:5EB EffectFlashEnd25F7
; @run 6C:85EB
; @unreachable 6C:85EB-6C:8611 no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $85EB runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86C3 (256 colours) and $88C3 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd25F7:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground25F7,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites25F7,VCE_DATA_LO,$0100
    jmp ClearEffectSlot25F7

; @routine 00C5:000 VecRunListChannels00C5
; @run 6C:8000
; WHAT IT DOES: Goes to the overlay's routine at $8009.
; HOW: One jump.
; WAITS: no.
; Entry, exit: as the routine it goes to.
EffectTypes00C5 = $839C ; 00C5's palette effect handlers by kind
EffectLists00C5 = $8A84 ; 00C5's lists for a negative list number
EffectFadeLists00C5 = $9444 ; 00C5's fade lists for a negative list number
FlashColours00C5 = $86D3 ; 00C5's flash colours
FlashPalettes00C5 = $8753 ; 00C5's flash palette addresses
SavedBackground00C5 = $8784 ; where 00C5's flash keeps the background colours
SavedSprites00C5 = $8984 ; where 00C5's flash keeps the sprite colours
FlashColours0111 = $8621 ; 0111's flash colours
FlashPalettes0111 = $86A1 ; 0111's flash palette addresses
SavedBackground0111 = $86D2 ; where 0111's flash keeps the background colours
SavedSprites0111 = $88D2 ; where 0111's flash keeps the sprite colours
VceSaveArea = $B000 ; the super RAM the 1024 bytes of colours are saved in
VecRunListChannels00C5:
    jmp RunListChannels00C5

; @routine 00C5:003 VecEffectStep00C5
; @run 6C:8003
; WHAT IT DOES: Goes to the overlay's routine at $8360.
; HOW: One jump.
; WAITS: no.
; Entry, exit: as the routine it goes to.
VecEffectStep00C5:
    jmp EffectStep00C5

; @routine 00C5:009 RunListChannels00C5
; @run 6C:8009
; WHAT IT DOES: Runs every list channel that has a kind, from channel 7 down to 0.
; HOW: A loop with PHX, BSR to RunListChannel at $8018 and PLX.
; WAITS: no.
; Entry: nothing. Exit: X $FF, N set, Z clear; A the last kind read or what the last channel left; Y, C, V as the last channel left them.
RunListChannels00C5:
    ldx #$07
RunListChannels00C5_t800B:
    lda a:ListChannelKind,x
    beq RunListChannels00C5_t8014
    phx
    bsr RunListChannel00C5
    plx
RunListChannels00C5_t8014:
    dex
    bpl RunListChannels00C5_t800B
    rts

; @routine 00C5:360 EffectStep00C5
; @run 6C:8360
; WHAT IT DOES: As EffectStep1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectStep1A31.
EffectStep00C5:
    bbr0 zPaused,EffectStep00C5_at0
    ldx #$02
    bsr EffectStep00C5_at1
    ldx #$0B
EffectStep00C5_at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch00C5
    rts
EffectStep00C5_at2:
    ldx #$03
    jmp EffectFlash00C5
EffectStep00C5_at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep00C5_at2
    ldx #$0B
EffectStep00C5_at4:
    lda a:ScriptSlotKind,x
    beq EffectStep00C5_at3
    stx z:zRichterObject
    bsr EffectDispatch00C5
    ldx z:zRichterObject
EffectStep00C5_at3:
    dex
    bpl EffectStep00C5_at4
    rts

; @routine 00C5:38C EffectDispatch00C5
; @run 6C:838C
; @stop 839C
; WHAT IT DOES: As EffectDispatch1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectDispatch1A31.
EffectDispatch00C5:
    dec a
    asl a
    tay
    lda a:EffectTypes00C5,y
    sta z:zTemp00
    lda a:EffectTypes00C5+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 00C5:3AA EffectList00C5
; @run 6C:83AA
; WHAT IT DOES: As EffectList1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectList1A31.
EffectList00C5:
    lda a:ScriptSlotTimer,x
    beq EffectList00C5_at0
    dec a:ScriptSlotTimer,x
    rts
EffectList00C5_at0:
    lda a:ScriptSlotScript,x
    bpl EffectList00C5_at1
    asl a
    tay
    lda a:EffectLists00C5,y
    sta z:zTemp00
    lda a:EffectLists00C5+1,y
    sta z:zTemp01
    bra EffectList00C5_at2
EffectList00C5_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList00C5_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
EffectList00C5_at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList00C5_at3
    jsr LoadPackedPaletteB
    inc a:ScriptSlotField18,x
    bra EffectList00C5
EffectList00C5_at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList00C5_at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs EffectList00C5_at4

; @routine 00C5:40A ClearEffectSlot00C5
; @run 6C:840A
; WHAT IT DOES: As ClearEffectSlot1A31, whose bytes these are.
; HOW: Eight STZ of the slot's columns.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot00C5:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @routine 00C5:423 EffectFade00C5
; @run 6C:8423
; WHAT IT DOES: As EffectFade1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectFade1A31.
EffectFade00C5:
    lda a:ScriptSlotTimer,x
    beq EffectFade00C5_at0
    dec a:ScriptSlotTimer,x
    rts
EffectFade00C5_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectFade00C5_at1
    jmp ClearEffectSlot00C5
EffectFade00C5_at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc EffectFade00C5_at2
    lda a:EffectFadeLists00C5,y
    sta z:zTemp00
    lda a:EffectFadeLists00C5+1,y
    sta z:zTemp01
    bra EffectFade00C5_at3
EffectFade00C5_at2:
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectFade00C5_at3:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectFade00C5_at9:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade00C5_at4
    rts
EffectFade00C5_at4:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,SavedColoursLo,$0020
    clx
EffectFade00C5_at8:
    lda a:SavedColoursLo,x
    and #$07
    beq EffectFade00C5_at5
    dec a
EffectFade00C5_at5:
    sta z:zTemp02
    lda a:SavedColoursLo,x
    and #$38
    beq EffectFade00C5_at6
    sec
    sbc #$08
EffectFade00C5_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:SavedColoursLo,x
    lsr a:SavedColoursLo+1,x
    ror a
    and #$E0
    beq EffectFade00C5_at7
    sec
    sbc #$20
EffectFade00C5_at7:
    asl a
    rol a:SavedColoursLo+1,x
    ora z:zTemp02
    sta a:SavedColoursLo,x
    inx
    inx
    cpx #$20
    bcc EffectFade00C5_at8
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFade00C5_at9

; @routine 00C5:4CC EffectShade00C5
; @run 6C:84CC
; WHAT IT DOES: As EffectShade1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectShade1A31.
EffectShade00C5:
    lda a:ScriptSlotTimer,x
    beq EffectShade00C5_t84D5
    dec a:ScriptSlotTimer,x
    rts
EffectShade00C5_t84D5:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade00C5_at0
    jmp ClearEffectSlot00C5
EffectShade00C5_at0:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade00C5_t850E:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade00C5_at1
    rts
EffectShade00C5_at1:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade00C5_at6:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade00C5_t8535:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade00C5_at2
    cla
EffectShade00C5_at2:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade00C5_at3
    cla
EffectShade00C5_at3:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade00C5_at4
    cla
EffectShade00C5_at4:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade00C5_t8535
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade00C5_at5
    inc z:zTemp03
EffectShade00C5_at5:
    dec z:zTemp05
    bpl EffectShade00C5_at6
    ldy z:zHitSlot
    jmp EffectShade00C5_t850E

; @routine 00C5:5C0 EffectColour00C5
; @run 6C:85C0
; WHAT IT DOES: As EffectColour1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectColour1A31.
EffectColour00C5:
    lda a:ScriptSlotScript,x
    bmi EffectColour00C5_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour00C5_at1
EffectColour00C5_at0:
    asl a
    asl a
    adc #$84
    sta z:zTemp00
    cla
    adc #$8A
    sta z:zTemp01
EffectColour00C5_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot00C5

; @routine 00C5:5FA EffectVceSave00C5
; @run 6C:85FA
; WHAT IT DOES: As EffectVceSave1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectVceSave1A31.
EffectVceSave00C5:
    bsr SelectSavedBank00C5
    tai VCE_DATA_LO,VceSaveArea,$0400
    rts

; @routine 00C5:604 EffectVceRestore00C5
; @run 6C:8604
; WHAT IT DOES: As EffectVceRestore1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectVceRestore1A31.
EffectVceRestore00C5:
    bsr SelectSavedBank00C5
    tia VceSaveArea,VCE_DATA_LO,$0400
    rts

; @routine 00C5:60E SelectSavedBank00C5
; @run 6C:860E
; WHAT IT DOES: As SelectSavedBank1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as SelectSavedBank1A31.
SelectSavedBank00C5:
    lda #$12
    bbr0 zIdleFlag,SelectSavedBank00C5_at0
    lda #$30
SelectSavedBank00C5_at0:
    clc
    adc z:zRamBaseBank
    tam #$20
    stz a:VCE_ADDR_LO
    stz a:VCE_ADDR_HI
    rts

; @routine 00C5:621 EffectFlash00C5
; @run 6C:8621
; WHAT IT DOES: As EffectFlash1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectFlash1A31.
EffectFlash00C5:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash00C5_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground00C5,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites00C5,$0100
EffectFlash00C5_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash00C5_at1
    jmp EffectFlashEnd00C5
EffectFlash00C5_at1:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours00C5,y
    sta z:zTemp02
    lda a:FlashColours00C5+1,y
    sta z:zTemp03
    cly
EffectFlash00C5_at4:
    lda a:FlashPalettes00C5,y
    cmp #$FF
    bne EffectFlash00C5_at2
    rts
EffectFlash00C5_at2:
    sta z:zTemp08
    iny
    lda a:FlashPalettes00C5,y
    sta z:zTemp09
    iny
    clx
EffectFlash00C5_at3:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash00C5_at3
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash00C5_at4

; @routine 00C5:6AC EffectFlashEnd00C5
; @run 6C:86AC
; WHAT IT DOES: As EffectFlashEnd1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectFlashEnd1A31.
EffectFlashEnd00C5:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground00C5,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites00C5,VCE_DATA_LO,$0100
    jmp ClearEffectSlot00C5

; @routine 0111:009 RunListChannels0111
; @run 6C:8009
; WHAT IT DOES: Runs every list channel that has a kind, from channel 7 down to 0. The same bytes as 00C5:009.
; HOW: A loop with PHX, BSR to RunListChannel at $8018 and PLX.
; WAITS: no.
; Entry: nothing. Exit: X $FF, N set, Z clear; A the last kind read or what the last channel left; Y, C, V as the last channel left them.
RunListChannels0111:
    ldx #$07
RunListChannels0111_t800B:
    lda a:ListChannelKind,x
    beq RunListChannels0111_t8014
    phx
    bsr RunListChannel0111
    plx
RunListChannels0111_t8014:
    dex
    bpl RunListChannels0111_t800B
    rts

; @routine 0111:41A EffectShade0111
; @run 6C:841A
; WHAT IT DOES: As EffectShade1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectShade1A31.
EffectShade0111:
    lda a:ScriptSlotTimer,x
    beq EffectShade0111_t8423
    dec a:ScriptSlotTimer,x
    rts
EffectShade0111_t8423:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc EffectShade0111_at0
    jmp EndingEffectList+96
EffectShade0111_at0:
    eor #$07
    sta z:zTemp08
    asl a
    asl a
    asl a
    sta z:zTemp09
    asl a
    asl a
    sta z:zTemp0A
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
EffectShade0111_at8:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade0111_at1
    rts
EffectShade0111_at1:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade0111_at7:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade0111_at5:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade0111_at2
    cla
EffectShade0111_at2:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade0111_at3
    cla
EffectShade0111_at3:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade0111_at4
    cla
EffectShade0111_at4:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade0111_at5
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade0111_at6
    inc z:zTemp03
EffectShade0111_at6:
    dec z:zTemp05
    bpl EffectShade0111_at7
    ldy z:zHitSlot
    jmp EffectShade0111_at8

; @routine 0111:50E EffectColour0111
; @run 6C:850E
; WHAT IT DOES: As EffectColour1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectColour1A31.
EffectColour0111:
    lda a:ScriptSlotScript,x
    bmi EffectColour0111_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour0111_at1
EffectColour0111_at0:
    asl a
    asl a
    adc #$D2
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour0111_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp EndingEffectList+96

; @routine 0111:548 EffectVceSave0111
; @run 6C:8548
; WHAT IT DOES: As EffectVceSave1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectVceSave1A31.
EffectVceSave0111:
    bsr SelectSavedBank0111
    tai VCE_DATA_LO,VceSaveArea,$0400
    rts

; @routine 0111:552 EffectVceRestore0111
; @run 6C:8552
; WHAT IT DOES: As EffectVceRestore1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectVceRestore1A31.
EffectVceRestore0111:
    bsr SelectSavedBank0111
    tia VceSaveArea,VCE_DATA_LO,$0400
    rts

; @routine 0111:55C SelectSavedBank0111
; @run 6C:855C
; WHAT IT DOES: As SelectSavedBank1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as SelectSavedBank1A31.
SelectSavedBank0111:
    lda #$12
    bbr0 zIdleFlag,SelectSavedBank0111_at0
    lda #$30
SelectSavedBank0111_at0:
    clc
    adc z:zRamBaseBank
    tam #$20
    stz a:VCE_ADDR_LO
    stz a:VCE_ADDR_HI
    rts

; @routine 0111:56F EffectFlash0111
; @run 6C:856F
; WHAT IT DOES: As EffectFlash1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectFlash1A31.
EffectFlash0111:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotField24,x
    bne EffectFlash0111_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground0111,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,EffectSecondSetUp+4,$0100
EffectFlash0111_at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc EffectFlash0111_at1
    jmp EffectFlashEnd0111
EffectFlash0111_at1:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours0111,y
    sta z:zTemp02
    lda a:FlashColours0111+1,y
    sta z:zTemp03
    cly
EffectFlash0111_t85C4:
    lda a:FlashPalettes0111,y
    cmp #$FF
    bne EffectFlash0111_at2
    rts
EffectFlash0111_at2:
    sta z:zTemp08
    iny
    lda a:FlashPalettes0111,y
    sta z:zTemp09
    iny
    clx
EffectFlash0111_at3:
    lda z:zTemp02
    sta a:SavedColoursLo,x
    lda z:zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc EffectFlash0111_at3
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia SavedColoursLo,VCE_DATA_LO,$0020
    jmp EffectFlash0111_t85C4

; @routine 0111:5FA EffectFlashEnd0111
; @run 6C:85FA
; WHAT IT DOES: As EffectFlashEnd1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectFlashEnd1A31.
EffectFlashEnd0111:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground0111,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia EffectSecondSetUp+4,VCE_DATA_LO,$0100
    jmp EndingEffectList+96

; @routine 14E1:260 EffectStep14E1
; @run 6C:8260
; WHAT IT DOES: One frame of the palette effects of the list program at sector 14E1, which has 8 slots: while
; zPaused is not zero only slots 2 and 3 are run; otherwise slot 3 alone when it holds kind 5, else every slot from
; 7 down to 0 that has a kind.
; HOW: EffectStep's body with this program's shape and tables.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectStep14E1:
    lda z:zPaused
    beq EffectStep14E1_at2
    ldx #$02
    bsr EffectStep14E1_at0
    ldx #$03
EffectStep14E1_at0:
    lda a:ScriptSlotKind,x
    bne EffectDispatch14E1
    rts
EffectStep14E1_at1:
    ldx #$03
    jmp EffectFlash14E1
EffectStep14E1_at2:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep14E1_at1
    ldx #$07
EffectStep14E1_at3:
    lda a:ScriptSlotKind,x
    beq EffectStep14E1_at4
    stx z:zRichterObject
    bsr EffectDispatch14E1
    ldx z:zRichterObject
EffectStep14E1_at4:
    dex
    bpl EffectStep14E1_at3
    rts

; @routine 14E1:28D EffectDispatch14E1
; @run 6C:828D
; WHAT IT DOES: Jumps to the handler of the effect kind in A (1 to 5) for the slot in X, in the list program at
; sector 14E1.
; HOW: The kind less one, doubled, indexes the program's table of handlers; JMP through zTemp00.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectTypes14E1 = $829D
EffectDispatch14E1:
    dec a
    asl a
    tay
    lda a:EffectTypes14E1,y
    sta z:zTemp00
    lda a:EffectTypes14E1+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 14E1:2A7 EffectList14E1
; @run 6C:82A7
; WHAT IT DOES: Effect kind 1 of the list program at sector 14E1: plays a list of packed palettes, one each time its
; timer runs out, for the rounds the list names.
; HOW: The list kind's body with this program's shape, tables and loader.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
LoadPackedPalette14E1 = $8462
EffectLists14E1 = $893D
EffectList14E1:
    lda a:ScriptSlotKind+32,x
    beq EffectList14E1_at0
    dec a:ScriptSlotKind+32,x
    rts
EffectList14E1_at0:
    lda a:ScriptSlotKind+8,x
    bpl EffectList14E1_at1
    asl a
    tay
    lda a:EffectLists14E1,y
    sta z:zTemp00
    lda a:EffectLists14E1+1,y
    sta z:zTemp01
    bra EffectList14E1_at2
EffectList14E1_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList14E1_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotKind+32,x
EffectList14E1_at3:
    lda a:ScriptSlotKind+16,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList14E1_at4
    jsr LoadPackedPalette14E1
    inc a:ScriptSlotKind+16,x
    bra EffectList14E1
EffectList14E1_at4:
    inc a:ScriptSlotKind+24,x
    stz a:ScriptSlotKind+16,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList14E1_at3
    and #$7F
    cmp a:ScriptSlotKind+24,x
    bcs EffectList14E1_at3

; @routine 14E1:320 EffectFade14E1
; @run 6C:8320
; WHAT IT DOES: Effect kind 2 of the list program at sector 14E1: darkens the list's palettes by one step in each
; component, up to eight rounds. A list number's top bit is shifted out: every list comes through the pointer at
; $9402.
; HOW: The fade kind's body with this program's shape.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
ClearEffectSlot14E1 = $8307
EffectFade14E1:
    lda a:ScriptSlotKind+32,x
    beq EffectFade14E1_at0
    dec a:ScriptSlotKind+32,x
    rts
EffectFade14E1_at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$08
    bcc EffectFade14E1_at1
    jmp ClearEffectSlot14E1
EffectFade14E1_at1:
    lda a:ScriptSlotKind+8,x
    asl a
    tay
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotKind+32,x
    iny
EffectFade14E1_at2:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade14E1_at3
    rts
EffectFade14E1_at3:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,ScriptSlotKind+64,$0020
    clx
EffectFade14E1_at4:
    lda a:ScriptSlotKind+64,x
    and #$07
    beq EffectFade14E1_at5
    dec a
EffectFade14E1_at5:
    sta z:zTemp02
    lda a:ScriptSlotKind+64,x
    and #$38
    beq EffectFade14E1_at6
    sec
    sbc #$08
EffectFade14E1_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:ScriptSlotKind+64,x
    lsr a:ScriptSlotKind+65,x
    ror a
    and #$E0
    beq EffectFade14E1_at7
    sec
    sbc #$20
EffectFade14E1_at7:
    asl a
    rol a:ScriptSlotKind+65,x
    ora z:zTemp02
    sta a:ScriptSlotKind+64,x
    inx
    inx
    cpx #$20
    bcc EffectFade14E1_at4
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia ScriptSlotKind+64,VCE_DATA_LO,$0020
    jmp EffectFade14E1_at2

; @routine 14E1:3BB EffectShade14E1
; @run 6C:83BB
; WHAT IT DOES: Effect kind 3 of the list program at sector 14E1: writes the list's palettes with each component
; taken down by what zTemp08, zTemp09 and zTemp0A hold. This build does not set them.
; HOW: The shade kind's body with this program's shape, which has no step setup.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectShade14E1:
    lda a:ScriptSlotKind+32,x
    beq EffectShade14E1_at0
    dec a:ScriptSlotKind+32,x
    rts
EffectShade14E1_at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$08
    bcc EffectShade14E1_at1
    jmp ClearEffectSlot14E1
EffectShade14E1_at1:
    lda a:ScriptSlotKind+8,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotKind+32,x
    iny
EffectShade14E1_at2:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade14E1_at3
    rts
EffectShade14E1_at3:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade14E1_at4:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade14E1_at5:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade14E1_at6
    cla
EffectShade14E1_at6:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade14E1_at7
    cla
EffectShade14E1_at7:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade14E1_at8
    cla
EffectShade14E1_at8:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade14E1_at5
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade14E1_at9
    inc z:zTemp03
EffectShade14E1_at9:
    dec z:zTemp05
    bpl EffectShade14E1_at4
    ldy z:zHitSlot
    jmp EffectShade14E1_at2

; @routine 14E1:4A2 EffectColour14E1
; @run 6C:84A2
; WHAT IT DOES: Effect kind 4 of the list program at sector 14E1: writes one colour from a table of four bytes and
; gives the slot back.
; HOW: The colour kind's body with this program's shape and table.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectColour14E1:
    lda a:ScriptSlotKind+8,x
    bmi EffectColour14E1_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour14E1_at1
EffectColour14E1_at0:
    asl a
    asl a
    adc #$63
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour14E1_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot14E1

; @routine 14E1:4DC EffectFlash14E1
; @run 6C:84DC
; WHAT IT DOES: Effect kind 5 of the list program at sector 14E1: saves the VCE's colours the first round, writes
; one colour over the listed palettes each round, and ends after the sixteenth.
; HOW: The flash kind's body with this program's shape and tables.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
FlashColours14E1 = $858E
FlashPalettes14E1 = $860E
SavedBackground14E1 = $863D
SavedSprites14E1 = $883D
EffectFlash14E1:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotKind+24,x
    bne EffectFlash14E1_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedBackground14E1,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,SavedSprites14E1,$0100
EffectFlash14E1_at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$10
    bcc EffectFlash14E1_at1
    jmp EffectFlashEnd14E1
EffectFlash14E1_at1:
    lda a:ScriptSlotKind+8,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotKind+24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours14E1,y
    sta z:zTemp02
    lda a:FlashColours14E1+1,y
    sta z:zTemp03
    cly
EffectFlash14E1_at2:
    lda a:FlashPalettes14E1,y
    cmp #$FF
    bne EffectFlash14E1_at3
    rts
EffectFlash14E1_at3:
    sta z:zTemp08
    iny
    lda a:FlashPalettes14E1,y
    sta z:zTemp09
    iny
    clx
EffectFlash14E1_at4:
    lda z:zTemp02
    sta a:ScriptSlotKind+64,x
    lda z:zTemp03
    sta a:ScriptSlotKind+65,x
    inx
    inx
    cpx #$20
    bcc EffectFlash14E1_at4
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia ScriptSlotKind+64,VCE_DATA_LO,$0020
    jmp EffectFlash14E1_at2

; @routine 14E1:567 EffectFlashEnd14E1
; @run 6C:8567
; WHAT IT DOES: The end of kind 5 in the list program at sector 14E1: clears zFadeActive, writes the saved colours
; back and empties the slot.
; HOW: The flash kind's end with this program's shape and buffers.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectFlashEnd14E1:
    stz z:zFadeActive
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tia SavedBackground14E1,VCE_DATA_LO,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tia SavedSprites14E1,VCE_DATA_LO,$0100
    jmp ClearEffectSlot14E1

; @routine 1531:255 EffectStep1531
; @run 6C:8255
; WHAT IT DOES: One frame of the palette effects of the list program at sector 1531, which has 8 slots: while
; zPaused is not zero only slots 2 and 3 are run; otherwise slot 3 alone when it holds kind 5, else every slot from
; 7 down to 0 that has a kind.
; HOW: EffectStep's body with this program's shape and tables.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectStep1531:
    lda z:zPaused
    beq EffectStep1531_at2
    ldx #$02
    bsr EffectStep1531_at0
    ldx #$03
EffectStep1531_at0:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1531
    rts
EffectStep1531_at1:
    ldx #$03
    jmp EffectFlash1531
EffectStep1531_at2:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq EffectStep1531_at1
    ldx #$07
EffectStep1531_at3:
    lda a:ScriptSlotKind,x
    beq EffectStep1531_at4
    stx z:zRichterObject
    bsr EffectDispatch1531
    ldx z:zRichterObject
EffectStep1531_at4:
    dex
    bpl EffectStep1531_at3
    rts

; @routine 1531:282 EffectDispatch1531
; @run 6C:8282
; WHAT IT DOES: Jumps to the handler of the effect kind in A (1 to 5) for the slot in X, in the list program at
; sector 1531.
; HOW: The kind less one, doubled, indexes the program's table of handlers; JMP through zTemp00.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectTypes1531 = $8292
EffectDispatch1531:
    dec a
    asl a
    tay
    lda a:EffectTypes1531,y
    sta z:zTemp00
    lda a:EffectTypes1531+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1531:29C EffectList1531
; @run 6C:829C
; WHAT IT DOES: Effect kind 1 of the list program at sector 1531: plays a list of packed palettes, one each time its
; timer runs out, for the rounds the list names.
; HOW: The list kind's body with this program's shape, tables and loader.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
LoadPackedPalette1531 = $8457
EffectLists1531 = $8932
EffectList1531:
    lda a:ScriptSlotKind+32,x
    beq EffectList1531_at0
    dec a:ScriptSlotKind+32,x
    rts
EffectList1531_at0:
    lda a:ScriptSlotKind+8,x
    bpl EffectList1531_at1
    asl a
    tay
    lda a:EffectLists1531,y
    sta z:zTemp00
    lda a:EffectLists1531+1,y
    sta z:zTemp01
    bra EffectList1531_at2
EffectList1531_at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta z:zBiosAl
    lda a:OverlayEffectLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
EffectList1531_at2:
    cly
    lda (zTemp00),y
    sta a:ScriptSlotKind+32,x
EffectList1531_at3:
    lda a:ScriptSlotKind+16,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EffectList1531_at4
    jsr LoadPackedPalette1531
    inc a:ScriptSlotKind+16,x
    bra EffectList1531
EffectList1531_at4:
    inc a:ScriptSlotKind+24,x
    stz a:ScriptSlotKind+16,x
    ldy #$01
    lda (zTemp00),y
    bmi EffectList1531_at3
    and #$7F
    cmp a:ScriptSlotKind+24,x
    bcs EffectList1531_at3

; @routine 1531:315 EffectFade1531
; @run 6C:8315
; WHAT IT DOES: Effect kind 2 of the list program at sector 1531: darkens the list's palettes by one step in each
; component, up to eight rounds. A list number's top bit is shifted out: every list comes through the pointer at
; $9402.
; HOW: The fade kind's body with this program's shape.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectFade1531:
    lda a:ScriptSlotKind+32,x
    beq EffectFade1531_at0
    dec a:ScriptSlotKind+32,x
    rts
EffectFade1531_at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$08
    bcc EffectFade1531_at1
    jmp ClearEffectSlot1531
EffectFade1531_at1:
    lda a:ScriptSlotKind+8,x
    asl a
    tay
    lda a:OverlayEffectFadeLists
    sta z:zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotKind+32,x
    iny
EffectFade1531_at2:
    lda (zTemp00),y
    cmp #$FF
    bne EffectFade1531_at3
    rts
EffectFade1531_at3:
    sta z:zTemp08
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta z:zTemp09
    sta a:VCE_ADDR_HI
    iny
    tai VCE_DATA_LO,ScriptSlotKind+64,$0020
    clx
EffectFade1531_at4:
    lda a:ScriptSlotKind+64,x
    and #$07
    beq EffectFade1531_at5
    dec a
EffectFade1531_at5:
    sta z:zTemp02
    lda a:ScriptSlotKind+64,x
    and #$38
    beq EffectFade1531_at6
    sec
    sbc #$08
EffectFade1531_at6:
    ora z:zTemp02
    sta z:zTemp02
    lda a:ScriptSlotKind+64,x
    lsr a:ScriptSlotKind+65,x
    ror a
    and #$E0
    beq EffectFade1531_at7
    sec
    sbc #$20
EffectFade1531_at7:
    asl a
    rol a:ScriptSlotKind+65,x
    ora z:zTemp02
    sta a:ScriptSlotKind+64,x
    inx
    inx
    cpx #$20
    bcc EffectFade1531_at4
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia ScriptSlotKind+64,VCE_DATA_LO,$0020
    jmp EffectFade1531_at2

; @routine 1531:3B0 EffectShade1531
; @run 6C:83B0
; WHAT IT DOES: Effect kind 3 of the list program at sector 1531: writes the list's palettes with each component
; taken down by what zTemp08, zTemp09 and zTemp0A hold. This build does not set them.
; HOW: The shade kind's body with this program's shape, which has no step setup.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectShade1531:
    lda a:ScriptSlotKind+32,x
    beq EffectShade1531_at0
    dec a:ScriptSlotKind+32,x
    rts
EffectShade1531_at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$08
    bcc EffectShade1531_at1
    jmp ClearEffectSlot1531
EffectShade1531_at1:
    lda a:ScriptSlotKind+8,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta z:zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    cly
    lda (zTemp00),y
    sta a:ScriptSlotKind+32,x
    iny
EffectShade1531_at2:
    lda (zTemp00),y
    cmp #$FF
    bne EffectShade1531_at3
    rts
EffectShade1531_at3:
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta z:zTemp02
    iny
    lda (zTemp00),y
    sta z:zTemp03
    iny
    sty z:zHitSlot
    lda (zTemp02)
    sta z:zTemp05
EffectShade1531_at4:
    ldy #$01
    lda (zTemp02),y
    sta z:zTemp04
EffectShade1531_at5:
    iny
    lda (zTemp02),y
    and #$07
    sec
    sbc z:zTemp08
    bcs EffectShade1531_at6
    cla
EffectShade1531_at6:
    sta z:zTemp0B
    lda (zTemp02),y
    and #$38
    sec
    sbc z:zTemp09
    bcs EffectShade1531_at7
    cla
EffectShade1531_at7:
    ora z:zTemp0B
    sta z:zTemp0B
    lda (zTemp02),y
    asl z:zTemp04
    ror a
    and #$E0
    sec
    sbc z:zTemp0A
    bcs EffectShade1531_at8
    cla
EffectShade1531_at8:
    asl a
    ora z:zTemp0B
    sta a:VCE_DATA_LO
    cla
    rol a
    sta a:VCE_DATA_HI
    cpy #$09
    bcc EffectShade1531_at5
    lda z:zTemp02
    clc
    adc #$09
    sta z:zTemp02
    bcc EffectShade1531_at9
    inc z:zTemp03
EffectShade1531_at9:
    dec z:zTemp05
    bpl EffectShade1531_at4
    ldy z:zHitSlot
    jmp EffectShade1531_at2

; @routine 1531:497 EffectColour1531
; @run 6C:8497
; WHAT IT DOES: Effect kind 4 of the list program at sector 1531: writes one colour from a table of four bytes and
; gives the slot back.
; HOW: The colour kind's body with this program's shape and table.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectColour1531:
    lda a:ScriptSlotKind+8,x
    bmi EffectColour1531_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour1531_at1
EffectColour1531_at0:
    asl a
    asl a
    adc #$4A
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour1531_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot1531

; @routine 1531:4D1 EffectFlash1531
; @run 6C:84D1
; WHAT IT DOES: Effect kind 5 of the list program at sector 1531: saves the VCE's colours the first round, writes
; one colour over the listed palettes each round, and ends after the sixteenth.
; HOW: The flash kind's body with this program's shape and tables.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
FlashColours1531 = $8583
FlashPalettes1531 = $8603
EffectFlash1531:
    lda #$01
    sta z:zFadeActive
    lda a:ScriptSlotKind+24,x
    bne EffectFlash1531_at0
    lda #$00
    sta a:VCE_ADDR_HI
    lda #$00
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,EffectColours1531,$0200
    lda #$01
    sta a:VCE_ADDR_HI
    lda #$80
    sta a:VCE_ADDR_LO
    tai VCE_DATA_LO,EffectSpriteColours1531,$0100
EffectFlash1531_at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$10
    bcc EffectFlash1531_at1
    jmp EffectRestoreColours1531
EffectFlash1531_at1:
    lda a:ScriptSlotKind+8,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp04
    lda a:ScriptSlotKind+24,x
    asl a
    clc
    adc z:zTemp04
    tay
    lda a:FlashColours1531,y
    sta z:zTemp02
    lda a:FlashColours1531+1,y
    sta z:zTemp03
    cly
EffectFlash1531_at2:
    lda a:FlashPalettes1531,y
    cmp #$FF
    bne EffectFlash1531_at3
    rts
EffectFlash1531_at3:
    sta z:zTemp08
    iny
    lda a:FlashPalettes1531,y
    sta z:zTemp09
    iny
    clx
EffectFlash1531_at4:
    lda z:zTemp02
    sta a:ScriptSlotKind+64,x
    lda z:zTemp03
    sta a:ScriptSlotKind+65,x
    inx
    inx
    cpx #$20
    bcc EffectFlash1531_at4
    lda z:zTemp08
    sta a:VCE_ADDR_LO
    lda z:zTemp09
    sta a:VCE_ADDR_HI
    tia ScriptSlotKind+64,VCE_DATA_LO,$0020
    jmp EffectFlash1531_at2

; @routine 1551:4A2 EffectColour1551
; @run 6C:84A2
; WHAT IT DOES: Effect kind 4 of the list program at sector 1551: writes one colour from a table of four bytes and
; gives the slot back.
; HOW: The colour kind's body with this program's shape and table.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectColour1551:
    lda a:ScriptSlotKind+8,x
    bmi EffectColour1551_at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta z:zTemp00
    cla
    adc a:OverlayEffectColourLists+1
    sta z:zTemp01
    bra EffectColour1551_at1
EffectColour1551_at0:
    asl a
    asl a
    adc #$5D
    sta z:zTemp00
    cla
    adc #$89
    sta z:zTemp01
EffectColour1551_at1:
    cly
    lda (zTemp00),y
    sta a:VCE_ADDR_LO
    iny
    lda (zTemp00),y
    sta a:VCE_ADDR_HI
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VCE_DATA_HI
    jmp ClearEffectSlot14E1

; @routine 14E1:003 VecEffectStep14E1
; @run 6C:8003
; WHAT IT DOES: The program's entry at $8003: goes to EffectStep14E1. The programs at 1551 and 1781 hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; WAITS: no.
; Entry, exit: as EffectStep14E1.
VecEffectStep14E1:
    jmp EffectStep14E1

; @routine 1531:003 VecEffectStep1531
; @run 6C:8003
; WHAT IT DOES: The program's entry at $8003: goes to EffectStep1531. Nothing found calls it.
; HOW: One jump, no frame of its own.
; WAITS: no.
; Entry, exit: as EffectStep1531.
VecEffectStep1531:
    jmp EffectStep1531
