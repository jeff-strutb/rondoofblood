; @routine 0441:018 RunListChannel0441
; @run 6C:8018
; @stop 8133
; @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 0441, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $8E6A), any other runs one VRAM list and frees the channel.
; HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
; from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
; the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
; a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
; a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
; WAITS: no.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
; liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
; census_list_channels_0441.txt, every path); every lifted line reached. The draft's line for $80FA is reported
; unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
ListChannelCopySource0441 = $9800 ; the word the VRAM copy lists take as source
ListChannelCopyLists0441 = $8E6A ; the VRAM copy lists, a word by list number
RunListChannel0441:
    dec a
    beq TitleSteps
    dec a
    dec a
    beq RunListChannel0441_at0
    lda a:ListChannelList,x
    phx
    jsr VramListFromIndex
    plx
    jmp EmitObjectSprites
RunListChannel0441_at1:
    dec a:ListChannelHold,x
    rts
    lda a:ListChannelHold,x
    bne RunListChannel0441_at1
    lda a:ListChannelCopySource0441
    sta z:zBiosAl
    lda a:ListChannelCopySource0441+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EmitObjectSprites
    cmp #$FE
    beq RunListChannel0441_at2
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    lda (zTemp00),y
    jmp VramListFromIndex
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
RunListChannel0441_at3:
    rts
RunListChannel0441_at2:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra RunListChannel0441
RunListChannel0441_at0:
    bbs0 zPaused,RunListChannel0441_at3
    lda a:ListChannelPlace,x
    bne RunListChannel0441_at4
    inc a:ListChannelPlace,x
RunListChannel0441_at7:
    lda a:ListChannelList,x
    asl a
    tay
    lda a:ListChannelCopyLists0441,y
    sta a:ListWordLo,x
    lda a:ListChannelCopyLists0441+1,y
    sta a:ListWordHi,x
    bra TitleBlink
RunListChannel0441_at4:
    lda a:ListChannelHold,x
    bne RunListChannel0441_at1
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    lda (zTemp00)
    bmi EmitObjectSprites
    beq RunListChannel0441_at5
    dec a
    beq RunListChannel0441_at6
    dec a
    beq RunListChannel0441_at7
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    iny
    phx
    ldx #$06
    bra TitleCycle
RunListChannel0441_at6:
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$03
    lda (zTemp00),y
    pha
    and #$F0
    sta a:VDC_DATA_LO
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    phx
    ldx #$05
    ldy #$04
    lda (zTemp00),y
    tay
RunListChannel0441_at8:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    dey
    bne RunListChannel0441_at8
    txa
    plx
    bsr AddToListWord
    jmp TitleBlink
RunListChannel0441_at5:
    ldy #$01
    lda (zTemp00),y
    sta a:ListChannelHold,x
    lda #$02

; @routine 0651:018 RunListChannel0651
; @run 6C:8018
; @stop 8133
; @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 0651, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $8DC1), any other runs one VRAM list and frees the channel.
; HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
; from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
; the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
; a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
; a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
; WAITS: no.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
; liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
; census_list_channels_0651.txt, every path); every lifted line reached. The draft's line for $80FA is reported
; unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
ListChannelCopySource0651 = $9800 ; the word the VRAM copy lists take as source
ListChannelCopyLists0651 = $8DC1 ; the VRAM copy lists, a word by list number
RunListChannel0651:
    dec a
    beq TitleSteps
    dec a
    dec a
    beq RunListChannel0651_at0
    lda a:ListChannelList,x
    phx
    jsr VramListFromIndex
    plx
    jmp EmitObjectSprites
RunListChannel0651_at1:
    dec a:ListChannelHold,x
    rts
    lda a:ListChannelHold,x
    bne RunListChannel0651_at1
    lda a:ListChannelCopySource0651
    sta z:zBiosAl
    lda a:ListChannelCopySource0651+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EmitObjectSprites
    cmp #$FE
    beq RunListChannel0651_at2
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    lda (zTemp00),y
    jmp VramListFromIndex
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
RunListChannel0651_at3:
    rts
RunListChannel0651_at2:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra RunListChannel0651
RunListChannel0651_at0:
    bbs0 zPaused,RunListChannel0651_at3
    lda a:ListChannelPlace,x
    bne RunListChannel0651_at4
    inc a:ListChannelPlace,x
RunListChannel0651_at7:
    lda a:ListChannelList,x
    asl a
    tay
    lda a:ListChannelCopyLists0651,y
    sta a:ListWordLo,x
    lda a:ListChannelCopyLists0651+1,y
    sta a:ListWordHi,x
    bra TitleBlink
RunListChannel0651_at4:
    lda a:ListChannelHold,x
    bne RunListChannel0651_at1
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    lda (zTemp00)
    bmi EmitObjectSprites
    beq RunListChannel0651_at5
    dec a
    beq RunListChannel0651_at6
    dec a
    beq RunListChannel0651_at7
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    iny
    phx
    ldx #$06
    bra TitleCycle
RunListChannel0651_at6:
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$03
    lda (zTemp00),y
    pha
    and #$F0
    sta a:VDC_DATA_LO
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    phx
    ldx #$05
    ldy #$04
    lda (zTemp00),y
    tay
RunListChannel0651_at8:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    dey
    bne RunListChannel0651_at8
    txa
    plx
    bsr AddToListWord
    jmp TitleBlink
RunListChannel0651_at5:
    ldy #$01
    lda (zTemp00),y
    sta a:ListChannelHold,x
    lda #$02

; @routine 1231:018 RunListChannel1231
; @run 6C:8018
; @stop 8133
; @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 1231, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $8EA0), any other runs one VRAM list and frees the channel.
; HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
; from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
; the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
; a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
; a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
; WAITS: no.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
; liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
; census_list_channels_1231.txt, every path); every lifted line reached. The draft's line for $80FA is reported
; unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
ListChannelCopySource1231 = $9800 ; the word the VRAM copy lists take as source
ListChannelCopyLists1231 = $8EA0 ; the VRAM copy lists, a word by list number
RunListChannel1231:
    dec a
    beq TitleSteps
    dec a
    dec a
    beq RunListChannel1231_at0
    lda a:ListChannelList,x
    phx
    jsr VramListFromIndex
    plx
    jmp EmitObjectSprites
RunListChannel1231_at1:
    dec a:ListChannelHold,x
    rts
    lda a:ListChannelHold,x
    bne RunListChannel1231_at1
    lda a:ListChannelCopySource1231
    sta z:zBiosAl
    lda a:ListChannelCopySource1231+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EmitObjectSprites
    cmp #$FE
    beq RunListChannel1231_at2
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    lda (zTemp00),y
    jmp VramListFromIndex
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
RunListChannel1231_at3:
    rts
RunListChannel1231_at2:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra RunListChannel1231
RunListChannel1231_at0:
    bbs0 zPaused,RunListChannel1231_at3
    lda a:ListChannelPlace,x
    bne RunListChannel1231_at4
    inc a:ListChannelPlace,x
RunListChannel1231_at7:
    lda a:ListChannelList,x
    asl a
    tay
    lda a:ListChannelCopyLists1231,y
    sta a:ListWordLo,x
    lda a:ListChannelCopyLists1231+1,y
    sta a:ListWordHi,x
    bra TitleBlink
RunListChannel1231_at4:
    lda a:ListChannelHold,x
    bne RunListChannel1231_at1
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    lda (zTemp00)
    bmi EmitObjectSprites
    beq RunListChannel1231_at5
    dec a
    beq RunListChannel1231_at6
    dec a
    beq RunListChannel1231_at7
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    iny
    phx
    ldx #$06
    bra TitleCycle
RunListChannel1231_at6:
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$03
    lda (zTemp00),y
    pha
    and #$F0
    sta a:VDC_DATA_LO
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    phx
    ldx #$05
    ldy #$04
    lda (zTemp00),y
    tay
RunListChannel1231_at8:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    dey
    bne RunListChannel1231_at8
    txa
    plx
    bsr AddToListWord
    jmp TitleBlink
RunListChannel1231_at5:
    ldy #$01
    lda (zTemp00),y
    sta a:ListChannelHold,x
    lda #$02

; @routine 1A31:018 RunListChannel1A31
; @run 6C:8018
; @stop 8133
; @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 1A31, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $8E9A), any other runs one VRAM list and frees the channel.
; HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
; from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
; the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
; a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
; a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
; WAITS: no.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
; liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
; census_list_channels_1A31.txt, every path); every lifted line reached. The draft's line for $80FA is reported
; unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
ListChannelCopySource1A31 = $9800 ; the word the VRAM copy lists take as source
RunListChannel1A31:
    dec a
    beq TitleSteps
    dec a
    dec a
    beq RunListChannel1A31_at0
    lda a:ListChannelList,x
    phx
    jsr VramListFromIndex
    plx
    jmp EmitObjectSprites
RunListChannel1A31_at1:
    dec a:ListChannelHold,x
    rts
    lda a:ListChannelHold,x
    bne RunListChannel1A31_at1
    lda a:ListChannelCopySource1A31
    sta z:zBiosAl
    lda a:ListChannelCopySource1A31+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EmitObjectSprites
    cmp #$FE
    beq RunListChannel1A31_at2
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    lda (zTemp00),y
    jmp VramListFromIndex
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
RunListChannel1A31_at3:
    rts
RunListChannel1A31_at2:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra RunListChannel1A31
RunListChannel1A31_at0:
    bbs0 zPaused,RunListChannel1A31_at3
    lda a:ListChannelPlace,x
    bne RunListChannel1A31_at4
    inc a:ListChannelPlace,x
RunListChannel1A31_at7:
    lda a:ListChannelList,x
    asl a
    tay
    lda a:StageTileVramAddress+4,y
    sta a:ListWordLo,x
    lda a:StageTileVramAddress+5,y
    sta a:ListWordHi,x
    bra TitleBlink
RunListChannel1A31_at4:
    lda a:ListChannelHold,x
    bne RunListChannel1A31_at1
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    lda (zTemp00)
    bmi EmitObjectSprites
    beq RunListChannel1A31_at5
    dec a
    beq RunListChannel1A31_at6
    dec a
    beq RunListChannel1A31_at7
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    iny
    phx
    ldx #$06
    bra TitleCycle
RunListChannel1A31_at6:
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$03
    lda (zTemp00),y
    pha
    and #$F0
    sta a:VDC_DATA_LO
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    phx
    ldx #$05
    ldy #$04
    lda (zTemp00),y
    tay
RunListChannel1A31_at8:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    dey
    bne RunListChannel1A31_at8
    txa
    plx
    bsr AddToListWord
    jmp TitleBlink
RunListChannel1A31_at5:
    ldy #$01
    lda (zTemp00),y
    sta a:ListChannelHold,x
    lda #$02

; @routine 1B91:018 RunListChannel1B91
; @run 6C:8018
; @stop 8133
; @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 1B91, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $8CF2), any other runs one VRAM list and frees the channel.
; HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
; from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
; the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
; a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
; a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
; WAITS: no.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
; liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
; census_list_channels_1B91.txt, every path); every lifted line reached. The draft's line for $80FA is reported
; unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
ListChannelCopySource1B91 = $9800 ; the word the VRAM copy lists take as source
ListChannelCopyLists1B91 = $8CF2 ; the VRAM copy lists, a word by list number
RunListChannel1B91:
    dec a
    beq TitleSteps
    dec a
    dec a
    beq RunListChannel1B91_at0
    lda a:ListChannelList,x
    phx
    jsr VramListFromIndex
    plx
    jmp EmitObjectSprites
RunListChannel1B91_at1:
    dec a:ListChannelHold,x
    rts
    lda a:ListChannelHold,x
    bne RunListChannel1B91_at1
    lda a:ListChannelCopySource1B91
    sta z:zBiosAl
    lda a:ListChannelCopySource1B91+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EmitObjectSprites
    cmp #$FE
    beq RunListChannel1B91_at2
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    lda (zTemp00),y
    jmp VramListFromIndex
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
RunListChannel1B91_at3:
    rts
RunListChannel1B91_at2:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra RunListChannel1B91
RunListChannel1B91_at0:
    bbs0 zPaused,RunListChannel1B91_at3
    lda a:ListChannelPlace,x
    bne RunListChannel1B91_at4
    inc a:ListChannelPlace,x
RunListChannel1B91_at7:
    lda a:ListChannelList,x
    asl a
    tay
    lda a:ListChannelCopyLists1B91,y
    sta a:ListWordLo,x
    lda a:ListChannelCopyLists1B91+1,y
    sta a:ListWordHi,x
    bra TitleBlink
RunListChannel1B91_at4:
    lda a:ListChannelHold,x
    bne RunListChannel1B91_at1
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    lda (zTemp00)
    bmi EmitObjectSprites
    beq RunListChannel1B91_at5
    dec a
    beq RunListChannel1B91_at6
    dec a
    beq RunListChannel1B91_at7
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    iny
    phx
    ldx #$06
    bra TitleCycle
RunListChannel1B91_at6:
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$03
    lda (zTemp00),y
    pha
    and #$F0
    sta a:VDC_DATA_LO
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    phx
    ldx #$05
    ldy #$04
    lda (zTemp00),y
    tay
RunListChannel1B91_at8:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    dey
    bne RunListChannel1B91_at8
    txa
    plx
    bsr AddToListWord
    jmp TitleBlink
RunListChannel1B91_at5:
    ldy #$01
    lda (zTemp00),y
    sta a:ListChannelHold,x
    lda #$02

; @routine 1CF1:018 RunListChannel1CF1
; @run 6C:8018
; @stop 8133
; @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 1CF1, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $9049), any other runs one VRAM list and frees the channel.
; HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
; from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
; the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
; a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
; a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
; WAITS: no.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
ListChannelCopySource1CF1 = $9800 ; the word the VRAM copy lists take as source
ListChannelCopyLists1CF1 = $9049 ; the VRAM copy lists, a word by list number
RunListChannel1CF1:
    dec a
    beq TitleSteps
    dec a
    dec a
    beq RunListChannel1CF1_at0
    lda a:ListChannelList,x
    phx
    jsr VramListFromIndex
    plx
    jmp EmitObjectSprites
RunListChannel1CF1_at1:
    dec a:ListChannelHold,x
    rts
    lda a:ListChannelHold,x
    bne RunListChannel1CF1_at1
    lda a:ListChannelCopySource1CF1
    sta z:zBiosAl
    lda a:ListChannelCopySource1CF1+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EmitObjectSprites
    cmp #$FE
    beq RunListChannel1CF1_at2
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    lda (zTemp00),y
    jmp VramListFromIndex
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
RunListChannel1CF1_at3:
    rts
RunListChannel1CF1_at2:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra RunListChannel1CF1
RunListChannel1CF1_at0:
    bbs0 zPaused,RunListChannel1CF1_at3
    lda a:ListChannelPlace,x
    bne RunListChannel1CF1_at4
    inc a:ListChannelPlace,x
RunListChannel1CF1_at7:
    lda a:ListChannelList,x
    asl a
    tay
    lda a:ListChannelCopyLists1CF1,y
    sta a:ListWordLo,x
    lda a:ListChannelCopyLists1CF1+1,y
    sta a:ListWordHi,x
    bra TitleBlink
RunListChannel1CF1_at4:
    lda a:ListChannelHold,x
    bne RunListChannel1CF1_at1
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    lda (zTemp00)
    bmi EmitObjectSprites
    beq RunListChannel1CF1_at5
    dec a
    beq RunListChannel1CF1_at6
    dec a
    beq RunListChannel1CF1_at7
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    iny
    phx
    ldx #$06
    bra TitleCycle
RunListChannel1CF1_at6:
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$03
    lda (zTemp00),y
    pha
    and #$F0
    sta a:VDC_DATA_LO
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    phx
    ldx #$05
    ldy #$04
    lda (zTemp00),y
    tay
RunListChannel1CF1_at8:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    dey
    bne RunListChannel1CF1_at8
    txa
    plx
    bsr AddToListWord
    jmp TitleBlink
RunListChannel1CF1_at5:
    ldy #$01
    lda (zTemp00),y
    sta a:ListChannelHold,x
    lda #$02

; @routine 25F7:018 RunListChannel25F7
; @run 6C:8018
; @stop 8133
; @unreachable 6C:8018-6C:8132 no read the game makes loads disc sector 25F7, so these bytes are never in memory.
; Read in full: the 95 scene records at $74D1 and every op of their lists, the reads a later op overwrites included;
; the boot block's three reads; the card's reads of sectors 0 to 2; the old-card program's 20 sectors from $23; the
; five cd_read calls no script runs; LoadSceneScript for every value of A (the records past scene $5E name no sector
; on the disc); SceneReadSectors, entered only from the op loop at $7001; the ADPCM loads, to memory the CPU cannot
; run. No input or poke of work RAM can load the sector, and a unit call at $8018 runs whatever overlay another scene
; left there, not these bytes.
;
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $829F), any other runs one VRAM list and frees the channel.
; HOW: The kind counted down to pick the path. Kind 1 reads the overlay's table of channel lists at $9800, the hold
; from the list and the VRAM list after it (VramListFromIndex, a tail jump); $FF ends it, $FE starts it again and runs
; the routine from its top with A $FE. Kind 3 waits while the game is paused; each entry of its list is a hold (0),
; a restart (2), or a VRAM copy (words read from the read port and written back, from a plain address pair or, for 1,
; a pair packed in a byte); AddToListWord steps the list word on. Other kinds: VramListFromIndex, then the channel freed.
; WAITS: no.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
ListChannelCopySource25F7 = $9800 ; the word the VRAM copy lists take as source
ListChannelCopyLists25F7 = $829F ; the VRAM copy lists, a word by list number
RunListChannel25F7:
    dec a
    beq TitleSteps
    dec a
    dec a
    beq RunListChannel25F7_at0
    lda a:ListChannelList,x
    phx
    jsr VramListFromIndex
    plx
    jmp EmitObjectSprites
RunListChannel25F7_at1:
    dec a:ListChannelHold,x
    rts
    lda a:ListChannelHold,x
    bne RunListChannel25F7_at1
    lda a:ListChannelCopySource25F7
    sta z:zBiosAl
    lda a:ListChannelCopySource25F7+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq EmitObjectSprites
    cmp #$FE
    beq RunListChannel25F7_at2
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    lda (zTemp00),y
    jmp VramListFromIndex
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
RunListChannel25F7_at3:
    rts
RunListChannel25F7_at2:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra RunListChannel25F7
RunListChannel25F7_at0:
    bbs0 zPaused,RunListChannel25F7_at3
    lda a:ListChannelPlace,x
    bne RunListChannel25F7_at4
    inc a:ListChannelPlace,x
RunListChannel25F7_at7:
    lda a:ListChannelList,x
    asl a
    tay
    lda a:ListChannelCopyLists25F7,y
    sta a:ListWordLo,x
    lda a:ListChannelCopyLists25F7+1,y
    sta a:ListWordHi,x
    bra TitleBlink
RunListChannel25F7_at4:
    lda a:ListChannelHold,x
    bne RunListChannel25F7_at1
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    lda (zTemp00)
    bmi EmitObjectSprites
    beq RunListChannel25F7_at5
    dec a
    beq RunListChannel25F7_at6
    dec a
    beq RunListChannel25F7_at7
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    iny
    phx
    ldx #$06
    bra TitleCycle
RunListChannel25F7_at6:
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$03
    lda (zTemp00),y
    pha
    and #$F0
    sta a:VDC_DATA_LO
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    phx
    ldx #$05
    ldy #$04
    lda (zTemp00),y
    tay
RunListChannel25F7_at8:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    dey
    bne RunListChannel25F7_at8
    txa
    plx
    bsr AddToListWord
    jmp TitleBlink
RunListChannel25F7_at5:
    ldy #$01
    lda (zTemp00),y
    sta a:ListChannelHold,x
    lda #$02

; @routine 1531:018 RunListChannel1531
; @run 6C:8018
; WHAT IT DOES: Runs one list channel of the list program at sector 1531: kind 1 plays a list of VRAM lists with
; holds, kind 3 steps a list of shifted VRAM copies (kind 3's copy lists at $8E98; an op of $80 or more starts the
; list again), any other kind runs one VRAM list and frees the channel.
; HOW: run_channel_eight with this program's build.
; WAITS: no.
; Entry: A the kind, X the channel. Exit: as RunListChannel0441.
; Nothing the game does loads this program, so nothing is known to reach it.
ChannelCopyLists1531 = $8E98
RunListChannel1531:
    dec a
    beq RunListChannel1531_at1
    dec a
    dec a
    beq RunListChannel1531_at5
    lda a:ListChannelList,x
    phx
    jsr VramListFromIndex1531
    plx
    jmp RunListChannel1531_at2
RunListChannel1531_at0:
    dec a:ListChannelHold,x
    rts
RunListChannel1531_at1:
    lda a:ListChannelHold,x
    bne RunListChannel1531_at0
    lda a:OverlayListChannelSeqs
    sta z:zBiosAl
    lda a:OverlayListChannelSeqs+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq RunListChannel1531_at2
    cmp #$FE
    beq RunListChannel1531_at4
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    lda (zTemp00),y
    jmp VramListFromIndex1531
RunListChannel1531_at2:
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
RunListChannel1531_at3:
    rts
RunListChannel1531_at4:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra RunListChannel1531
RunListChannel1531_at5:
    lda z:zPaused
    bne RunListChannel1531_at3
    lda a:ListChannelPlace,x
    bne RunListChannel1531_at7
    inc a:ListChannelPlace,x
RunListChannel1531_at6:
    lda a:ListChannelList,x
    asl a
    tay
    lda a:ChannelCopyLists1531,y
    sta a:ListWordLo,x
    lda a:ChannelCopyLists1531+1,y
    sta a:ListWordHi,x
    bra RunListChannel1531_at8
RunListChannel1531_at7:
    lda a:ListChannelHold,x
    bne RunListChannel1531_at0
RunListChannel1531_at8:
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    lda (zTemp00)
    beq RunListChannel1531_at10
    dec a
    bne RunListChannel1531_at6
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$03
    lda (zTemp00),y
    pha
    and #$F0
    sta a:VDC_DATA_LO
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    ldy #$04
    lda (zTemp00),y
    tay
RunListChannel1531_at9:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    dey
    bne RunListChannel1531_at9
    lda #$05
    bsr AddToListWord1531
    bra RunListChannel1531_at8
RunListChannel1531_at10:
    ldy #$01
    lda (zTemp00),y
    sta a:ListChannelHold,x
    lda #$02

; @routine 1531:100 AddToListWord1531
; @run 6C:8100
; WHAT IT DOES: As AddToListWord (00C5:133), whose bytes these are.
; HOW: The same instructions; filed here because the runner of the list program at sector 1531 falls into them.
; WAITS: no.
; Entry, exit: as AddToListWord.
AddToListWord1531:
    clc
    adc a:ListWordLo,x
    sta a:ListWordLo,x
    cla
    adc a:ListWordHi,x
    sta a:ListWordHi,x
    rts

; @routine 1531:10F VramListFromTable1531
; @run 6C:810F
; WHAT IT DOES: Runs the VRAM list whose number is in A, for a number of $80 or more, in the list program at sector
; 1531: its own table gives the pointer.
; HOW: VramListFromOwnAt with this program's table and build.
; WAITS: no.
; Entry: A the list number. Exit: as VramListRun.
; Nothing the game does loads this program, so nothing is known to reach it.
VramListsOwn1531 = $8EDC
VramListFromTable1531:
    asl a
    tay
    lda a:VramListsOwn1531,y
    sta z:zProduct1
    lda a:VramListsOwn1531+1,y
    sta z:zProduct2
    cly
    bra VramListRun1531

; @routine 1531:11E VramListFromIndex1531
; @run 6C:811E
; WHAT IT DOES: Runs the VRAM list whose number is in A, in the list program at sector 1531.
; HOW: A number of $80 or more branches to the program's own table; else the pointer from the table at $9802, and on
; into the list loop.
; WAITS: no.
; Entry: A the list number, N from the load of it. Exit: as VramListRun.
; Nothing the game does loads this program, so nothing is known to reach it.
VramListFromIndex1531:
    bmi VramListFromTable1531
    asl a
    tay
    lda a:OverlayListChannelSeqs+2
    sta z:zBiosAl
    lda a:OverlayListChannelSeqs+3
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zProduct1
    iny
    lda (zBiosAl),y
    sta z:zProduct2
    cly

; @routine 1531:136 VramListRun1531
; @run 6C:8136
; WHAT IT DOES: Runs the VRAM list at zp $14, Y its place, in the list program at sector 1531: each entry maps its
; tile bank, sets the VRAM write address, and copies words or runs a stream of commands, until $FF. The bank byte is
; taken as it is.
; HOW: The list loop with this build's calls and bank rules.
; WAITS: no.
; Entry: zp $14 the list, Y the place. Exit: A $FF, C and Z set, N clear; X, Y and V as the last entry leaves them.
; Nothing the game does loads this program, so nothing is known to reach it.
CopyWordsToVdc1531 = $8235
VramListRun1531:
    lda (zProduct1),y
    cmp #$FF
    bne VramListRun1531_at0
    rts
VramListRun1531_at0:
    clc
    adc z:zRamBaseBank
    tam #$20
    inc a
    tam #$40
    iny
    lda (zProduct1),y
    sta z:zTemp11
    iny
    jsr VecClearVdcControlHigh
    jsr VecSelectVramWriteAddress
    lda (zProduct1),y
    iny
    sta z:zMultiplierLo
    sta a:VDC_DATA_LO
    lda (zProduct1),y
    iny
    sta z:zMultiplierHi
    sta a:VDC_DATA_HI
    lda (zProduct1),y
    sta z:zTemp12
    iny
    lda (zProduct1),y
    sta z:zProduct0
    iny
    jsr VecSelectVramData
    lda z:zTemp11
    bmi VramListRun1531_at1
    phy
    bsr VramCommandsFetch1531
    ply
    bra VramListRun1531
VramListRun1531_at1:
    lda (zProduct1),y
    iny
    tax
    phy
    jsr CopyWordsToVdc1531
    ply
    bra VramListRun1531

; @routine 1531:183 VramCommandsFetch1531
; @run 6C:8183
; WHAT IT DOES: As VramCommandsFetch (00C5:1CD), moved to this address in the list program at sector 1531.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsFetch.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsFetch1531:
    cly
    lda (zTemp12),y
    bne VramCommandsFetch1531_at0
    jmp VramCommandsPairs1531
VramCommandsFetch1531_at0:
    bmi VramCommandsFetch1531_at1
    jmp VramCommandsRepeat1531
VramCommandsFetch1531_at1:
    cmp #$FF
    bne VramCommandsFetch1531_at2
    rts
VramCommandsFetch1531_at2:
    cmp #$FE
    bne VramCommandsFetch1531_at3
    jmp VramCommandsAddressAdd1531
VramCommandsFetch1531_at3:
    cmp #$FD
    bne VramCommandsFetch1531_at4
    jmp VramCommandsAddress1531
VramCommandsFetch1531_at4:
    and #$7F
    sta z:zTemp08
VramCommandsFetch1531_at5:
    iny
    lda (zTemp12),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp12),y
    sta a:VDC_DATA_HI
    dec z:zTemp08
    bne VramCommandsFetch1531_at5

; @routine 1531:1B7 VramCommandsNext1531
; @run 6C:81B7
; WHAT IT DOES: As VramCommandsNext (00C5:201), moved to this address in the list program at sector 1531.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsNext.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsNext1531:
    iny
    tya
    clc
    adc z:zTemp12
    sta z:zTemp12
    bcc VramCommandsNext1531_at0
    inc z:zProduct0
VramCommandsNext1531_at0:
    bra VramCommandsFetch1531

; @routine 1531:1C4 VramCommandsRepeat1531
; @run 6C:81C4
; WHAT IT DOES: As VramCommandsRepeat (00C5:20E), moved to this address in the list program at sector 1531.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsRepeat.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsRepeat1531:
    iny
    sta z:zTemp08
    lda (zTemp12),y
    sta z:zTemp09
    iny
    lda (zTemp12),y
    sta z:zTemp0A
VramCommandsRepeat1531_at0:
    lda z:zTemp09
    sta a:VDC_DATA_LO
    lda z:zTemp0A
    sta a:VDC_DATA_HI
    dec z:zTemp08
    bne VramCommandsRepeat1531_at0
    jmp VramCommandsNext1531

; @routine 1531:1E1 VramCommandsPairs1531
; @run 6C:81E1
; WHAT IT DOES: As VramCommandsPairs (00C5:22B), moved to this address in the list program at sector 1531.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsPairs.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsPairs1531:
    iny
    lda (zTemp12),y
    sta z:zTemp08
    iny
    lda (zTemp12),y
    sta z:zTemp09
VramCommandsPairs1531_at0:
    iny
    lda (zTemp12),y
    sta a:VDC_DATA_LO
    lda z:zTemp09
    sta a:VDC_DATA_HI
    dec z:zTemp08
    bne VramCommandsPairs1531_at0
    jmp VramCommandsNext1531

; @routine 1531:1FD VramCommandsAddressAdd1531
; @run 6C:81FD
; WHAT IT DOES: As VramCommandsAddressAdd (00C5:247), moved to this address in the list program at sector 1531.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsAddressAdd.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsAddressAdd1531:
    iny
    jsr VecSelectVramWriteAddress
    lda (zTemp12),y
    clc
    adc z:zMultiplierLo
    sta a:VDC_DATA_LO
    iny
    lda (zTemp12),y
    adc z:zMultiplierHi
    bbs0 zTemp11,VramCommandsAddressAdd1531_at0
    and #$0F
VramCommandsAddressAdd1531_at0:
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    jmp VramCommandsNext1531

; @routine 1531:21C VramCommandsAddress1531
; @run 6C:821C
; WHAT IT DOES: As VramCommandsAddress (00C5:266), moved to this address in the list program at sector 1531.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsAddress.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsAddress1531:
    iny
    jsr VecSelectVramWriteAddress
    lda (zTemp12),y
    sta z:zMultiplierLo
    sta a:VDC_DATA_LO
    iny
    lda (zTemp12),y
    sta z:zMultiplierHi
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    jmp VramCommandsNext1531

; @routine 14E1:018 RunListChannel14E1
; @run 6C:8018
; WHAT IT DOES: Runs one list channel of the list program at sector 14E1: kind 1 plays a list of VRAM lists with
; holds, kind 3 steps a list of shifted VRAM copies (kind 3's copy lists at $8F98), any other kind runs one VRAM
; list and frees the channel.
; HOW: run_channel_eight with this program's build.
; WAITS: no.
; Entry: A the kind, X the channel. Exit: as RunListChannel0441.
; Nothing the game does loads this program, so nothing is known to reach it.
ChannelCopyLists14E1 = $8F98
RunListChannel14E1:
    dec a
    beq RunListChannel14E1_at1
    dec a
    dec a
    beq RunListChannel14E1_at5
    lda a:ListChannelList,x
    phx
    jsr VramListFromIndex14E1
    plx
    jmp RunListChannel14E1_at2
RunListChannel14E1_at0:
    dec a:ListChannelHold,x
    rts
RunListChannel14E1_at1:
    lda a:ListChannelHold,x
    bne RunListChannel14E1_at0
    lda a:OverlayListChannelSeqs
    sta z:zBiosAl
    lda a:OverlayListChannelSeqs+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq RunListChannel14E1_at2
    cmp #$FE
    beq RunListChannel14E1_at4
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    lda (zTemp00),y
    jmp VramListFromIndex14E1
RunListChannel14E1_at2:
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
RunListChannel14E1_at3:
    rts
RunListChannel14E1_at4:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra RunListChannel14E1
RunListChannel14E1_at5:
    lda z:zPaused
    bne RunListChannel14E1_at3
    lda a:ListChannelPlace,x
    bne RunListChannel14E1_at7
    inc a:ListChannelPlace,x
RunListChannel14E1_at6:
    lda a:ListChannelList,x
    asl a
    tay
    lda a:ChannelCopyLists14E1,y
    sta a:ListWordLo,x
    lda a:ChannelCopyLists14E1+1,y
    sta a:ListWordHi,x
    bra RunListChannel14E1_at8
RunListChannel14E1_at7:
    lda a:ListChannelHold,x
    bne RunListChannel14E1_at0
RunListChannel14E1_at8:
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    lda (zTemp00)
    bmi RunListChannel14E1_at2
    beq RunListChannel14E1_at10
    dec a
    bne RunListChannel14E1_at6
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$03
    lda (zTemp00),y
    pha
    and #$F0
    sta a:VDC_DATA_LO
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    ldy #$04
    lda (zTemp00),y
    tay
RunListChannel14E1_at9:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    dey
    bne RunListChannel14E1_at9
    lda #$05
    bsr AddToListWord14E1
    bra RunListChannel14E1_at8
RunListChannel14E1_at10:
    ldy #$01
    lda (zTemp00),y
    sta a:ListChannelHold,x
    lda #$02

; @routine 14E1:102 AddToListWord14E1
; @run 6C:8102
; WHAT IT DOES: As AddToListWord (00C5:133), whose bytes these are.
; HOW: The same instructions; filed here because the runner of the list program at sector 14E1 falls into them.
; WAITS: no.
; Entry, exit: as AddToListWord.
AddToListWord14E1:
    clc
    adc a:ListWordLo,x
    sta a:ListWordLo,x
    cla
    adc a:ListWordHi,x
    sta a:ListWordHi,x
    rts

; @routine 14E1:111 VramListFromTable14E1
; @run 6C:8111
; WHAT IT DOES: Runs the VRAM list whose number is in A, for a number of $80 or more, in the list program at sector
; 14E1: its own table gives the pointer.
; HOW: VramListFromOwnAt with this program's table and build.
; WAITS: no.
; Entry: A the list number. Exit: as VramListRun.
; Nothing the game does loads this program, so nothing is known to reach it.
VramListFromTable14E1:
    asl a
    tay
    lda a:ChannelCopyLists14E1,y
    sta z:zProduct1
    lda a:ChannelCopyLists14E1+1,y
    sta z:zProduct2
    cly
    bra VramListRun14E1

; @routine 14E1:120 VramListFromIndex14E1
; @run 6C:8120
; WHAT IT DOES: Runs the VRAM list whose number is in A, in the list program at sector 14E1.
; HOW: A number of $80 or more branches to the program's own table; else the pointer from the table at $9802, and on
; into the list loop.
; WAITS: no.
; Entry: A the list number, N from the load of it. Exit: as VramListRun.
; Nothing the game does loads this program, so nothing is known to reach it.
VramListFromIndex14E1:
    bmi VramListFromTable14E1
    asl a
    tay
    lda a:OverlayListChannelSeqs+2
    sta z:zBiosAl
    lda a:OverlayListChannelSeqs+3
    sta z:zBiosAh
    lda (zBiosAl),y
    sta z:zProduct1
    iny
    lda (zBiosAl),y
    sta z:zProduct2
    cly

; @routine 14E1:138 VramListRun14E1
; @run 6C:8138
; WHAT IT DOES: Runs the VRAM list at zp $14, Y its place, in the list program at sector 14E1: each entry maps its
; tile bank, sets the VRAM write address, and copies words or runs a stream of commands, until $FF. A bank of 0
; becomes $31 when bit 0 of zIdleFlag is set.
; HOW: The list loop with this build's calls and bank rules.
; WAITS: no.
; Entry: zp $14 the list, Y the place. Exit: A $FF, C and Z set, N clear; X, Y and V as the last entry leaves them.
; Nothing the game does loads this program, so nothing is known to reach it.
CopyWordsToVdc14E1 = $8240
VramListRun14E1:
    lda (zProduct1),y
    cmp #$FF
    bne VramListRun14E1_at0
    rts
VramListRun14E1_at0:
    cmp #$00
    bne VramListRun14E1_at1
    bbr0 zIdleFlag,VramListRun14E1_at1
    lda #$31
VramListRun14E1_at1:
    clc
    adc z:zRamBaseBank
    tam #$20
    inc a
    tam #$40
    iny
    lda (zProduct1),y
    sta z:zTemp11
    iny
    jsr VecClearVdcControlHigh
    jsr VecSelectVramWriteAddress
    lda (zProduct1),y
    iny
    sta z:zMultiplierLo
    sta a:VDC_DATA_LO
    lda (zProduct1),y
    iny
    sta z:zMultiplierHi
    sta a:VDC_DATA_HI
    lda (zProduct1),y
    sta z:zTemp12
    iny
    lda (zProduct1),y
    sta z:zProduct0
    iny
    jsr VecSelectVramData
    lda z:zTemp11
    bmi VramListRun14E1_at2
    phy
    bsr VramCommandsFetch14E1
    ply
    bra VramListRun14E1
VramListRun14E1_at2:
    lda (zProduct1),y
    iny
    tax
    phy
    jsr CopyWordsToVdc14E1
    ply
    bra VramListRun14E1

; @routine 14E1:18E VramCommandsFetch14E1
; @run 6C:818E
; WHAT IT DOES: As VramCommandsFetch (00C5:1CD), moved to this address in the list program at sector 14E1.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsFetch.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsFetch14E1:
    cly
    lda (zTemp12),y
    bne VramCommandsFetch14E1_at0
    jmp VramCommandsPairs14E1
VramCommandsFetch14E1_at0:
    bmi VramCommandsFetch14E1_at1
    jmp VramCommandsRepeat14E1
VramCommandsFetch14E1_at1:
    cmp #$FF
    bne VramCommandsFetch14E1_at2
    rts
VramCommandsFetch14E1_at2:
    cmp #$FE
    bne VramCommandsFetch14E1_at3
    jmp VramCommandsAddressAdd14E1
VramCommandsFetch14E1_at3:
    cmp #$FD
    bne VramCommandsFetch14E1_at4
    jmp VramCommandsAddress14E1
VramCommandsFetch14E1_at4:
    and #$7F
    sta z:zTemp08
VramCommandsFetch14E1_at5:
    iny
    lda (zTemp12),y
    sta a:VDC_DATA_LO
    iny
    lda (zTemp12),y
    sta a:VDC_DATA_HI
    dec z:zTemp08
    bne VramCommandsFetch14E1_at5

; @routine 14E1:1C2 VramCommandsNext14E1
; @run 6C:81C2
; WHAT IT DOES: As VramCommandsNext (00C5:201), moved to this address in the list program at sector 14E1.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsNext.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsNext14E1:
    iny
    tya
    clc
    adc z:zTemp12
    sta z:zTemp12
    bcc VramCommandsNext14E1_at0
    inc z:zProduct0
VramCommandsNext14E1_at0:
    bra VramCommandsFetch14E1

; @routine 14E1:1CF VramCommandsRepeat14E1
; @run 6C:81CF
; WHAT IT DOES: As VramCommandsRepeat (00C5:20E), moved to this address in the list program at sector 14E1.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsRepeat.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsRepeat14E1:
    iny
    sta z:zTemp08
    lda (zTemp12),y
    sta z:zTemp09
    iny
    lda (zTemp12),y
    sta z:zTemp0A
VramCommandsRepeat14E1_at0:
    lda z:zTemp09
    sta a:VDC_DATA_LO
    lda z:zTemp0A
    sta a:VDC_DATA_HI
    dec z:zTemp08
    bne VramCommandsRepeat14E1_at0
    jmp VramCommandsNext14E1

; @routine 14E1:1EC VramCommandsPairs14E1
; @run 6C:81EC
; WHAT IT DOES: As VramCommandsPairs (00C5:22B), moved to this address in the list program at sector 14E1.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsPairs.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsPairs14E1:
    iny
    lda (zTemp12),y
    sta z:zTemp08
    iny
    lda (zTemp12),y
    sta z:zTemp09
VramCommandsPairs14E1_at0:
    iny
    lda (zTemp12),y
    sta a:VDC_DATA_LO
    lda z:zTemp09
    sta a:VDC_DATA_HI
    dec z:zTemp08
    bne VramCommandsPairs14E1_at0
    jmp VramCommandsNext14E1

; @routine 14E1:208 VramCommandsAddressAdd14E1
; @run 6C:8208
; WHAT IT DOES: As VramCommandsAddressAdd (00C5:247), moved to this address in the list program at sector 14E1.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsAddressAdd.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsAddressAdd14E1:
    iny
    jsr VecSelectVramWriteAddress
    lda (zTemp12),y
    clc
    adc z:zMultiplierLo
    sta a:VDC_DATA_LO
    iny
    lda (zTemp12),y
    adc z:zMultiplierHi
    bbs0 zTemp11,VramCommandsAddressAdd14E1_at0
    and #$0F
VramCommandsAddressAdd14E1_at0:
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    jmp VramCommandsNext14E1

; @routine 14E1:227 VramCommandsAddress14E1
; @run 6C:8227
; WHAT IT DOES: As VramCommandsAddress (00C5:266), moved to this address in the list program at sector 14E1.
; HOW: The command loop, its calls pushing this build's return addresses.
; WAITS: no.
; Entry, exit: as VramCommandsAddress.
; Nothing the game does loads this program, so nothing is known to reach it.
VramCommandsAddress14E1:
    iny
    jsr VecSelectVramWriteAddress
    lda (zTemp12),y
    sta z:zMultiplierLo
    sta a:VDC_DATA_LO
    iny
    lda (zTemp12),y
    sta z:zMultiplierHi
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    jmp VramCommandsNext14E1

; @routine 1551:018 RunListChannel1551
; @run 6C:8018
; WHAT IT DOES: Runs one list channel of the list program at sector 1551: kind 1 plays a list of VRAM lists with
; holds, kind 3 steps a list of shifted VRAM copies (as 14E1's, with the copy lists at $9165), any other kind runs
; one VRAM list and frees the channel.
; HOW: run_channel_eight with this program's build.
; WAITS: no.
; Entry: A the kind, X the channel. Exit: as RunListChannel0441.
; Nothing the game does loads this program, so nothing is known to reach it.
ChannelCopyLists1551 = $9165
RunListChannel1551:
    dec a
    beq RunListChannel1551_at1
    dec a
    dec a
    beq RunListChannel1551_at5
    lda a:ListChannelList,x
    phx
    jsr VramListFromIndex14E1
    plx
    jmp RunListChannel1551_at2
RunListChannel1551_at0:
    dec a:ListChannelHold,x
    rts
RunListChannel1551_at1:
    lda a:ListChannelHold,x
    bne RunListChannel1551_at0
    lda a:OverlayListChannelSeqs
    sta z:zBiosAl
    lda a:OverlayListChannelSeqs+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    lda (zTemp00),y
    cmp #$FF
    beq RunListChannel1551_at2
    cmp #$FE
    beq RunListChannel1551_at4
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    lda (zTemp00),y
    jmp VramListFromIndex14E1
RunListChannel1551_at2:
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
RunListChannel1551_at3:
    rts
RunListChannel1551_at4:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra RunListChannel1551
RunListChannel1551_at5:
    lda z:zPaused
    bne RunListChannel1551_at3
    lda a:ListChannelPlace,x
    bne RunListChannel1551_at7
    inc a:ListChannelPlace,x
RunListChannel1551_at6:
    lda a:ListChannelList,x
    asl a
    tay
    lda a:ChannelCopyLists1551,y
    sta a:ListWordLo,x
    lda a:ChannelCopyLists1551+1,y
    sta a:ListWordHi,x
    bra RunListChannel1551_at8
RunListChannel1551_at7:
    lda a:ListChannelHold,x
    bne RunListChannel1551_at0
RunListChannel1551_at8:
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    lda (zTemp00)
    bmi RunListChannel1551_at2
    beq RunListChannel1551_at10
    dec a
    bne RunListChannel1551_at6
    jsr VecClearVdcControlHigh
    jsr VecSelectVramReadAddress
    ldy #$03
    lda (zTemp00),y
    pha
    and #$F0
    sta a:VDC_DATA_LO
    ldy #$01
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramWriteAddress
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta a:VDC_DATA_LO
    iny
    lda (zTemp00),y
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    ldy #$04
    lda (zTemp00),y
    tay
RunListChannel1551_at9:
    lda a:VDC_DATA_LO
    sta a:VDC_DATA_LO
    lda a:VDC_DATA_HI
    sta a:VDC_DATA_HI
    dey
    bne RunListChannel1551_at9
    lda #$05
    bsr AddToListWord14E1
    bra RunListChannel1551_at8
RunListChannel1551_at10:
    ldy #$01
    lda (zTemp00),y
    sta a:ListChannelHold,x
    lda #$02

; @routine 1551:111 VramListFromTable1551
; @run 6C:8111
; WHAT IT DOES: As VramListFromTable14E1 with the table at $91A9, in the list program at sector 1551.
; HOW: VramListFromOwnAt; the build is 14E1's, whose bytes the loop is.
; WAITS: no.
; Entry: A the list number. Exit: as VramListRun.
; Nothing the game does loads this program, so nothing is known to reach it.
VramListsOwn1551 = $91A9
VramListFromTable1551:
    asl a
    tay
    lda a:VramListsOwn1551,y
    sta z:zProduct1
    lda a:VramListsOwn1551+1,y
    sta z:zProduct2
    cly
    bra VramListRun14E1

; @routine 14E1:006 VecVramListRun14E1
; @run 6C:8006
; WHAT IT DOES: The program's entry at $8006: goes to VramListRun14E1. The programs at 1551 and 1781 hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; WAITS: no.
; Entry, exit: as VramListRun14E1.
VecVramListRun14E1:
    jmp VramListRun14E1

; @routine 1531:006 VecVramListRun1531
; @run 6C:8006
; WHAT IT DOES: The program's entry at $8006: goes to VramListRun1531. Nothing found calls it.
; HOW: One jump, no frame of its own.
; WAITS: no.
; Entry, exit: as VramListRun1531.
VecVramListRun1531:
    jmp VramListRun1531
