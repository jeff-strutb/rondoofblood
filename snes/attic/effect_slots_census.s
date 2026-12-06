; The palette effect slots of the video overlays 0441, 0651, 1231, 1845, 1A31, 1AA0, 1B91, 1C2F, 1CF1, 1DDA, 25F7 (the first half of asm/rondo/menu/effect_slots_census.s converted for the SA-1; the other half is effect_slots_census_b.s, which is too much for one bank).
; Conventions: snes/game/CONVENTIONS.md. The palette effect slots (ScriptSlot*) and the colours: every colour is an SNES BGR555 word (the lists' colour data are
; made at build time from the disc's nine-bit colours, tools/snes/logic/colourconv.py) and the game's colour routines are bg_pal's native `CALL Colour*` ones
; (snes/engine/COLOUR_NATIVE.md): no colour chip port, address latch or bank mapping.
; Tables of the overlays (lists, colours, handler words by negative list number) are named as the original names them and are
; read by name (EffectLists..., FlashColours..., Overlay...Lists: see hw/effect_slots_census.txt).

.p816
.include "state.inc"
.include "huc.inc"

; The overlay header cells OverlayEffectLists / FadeLists / ShadeLists / ColourLists are native RAM words the load of the video overlay sets (SetOverlayEffectCells, at the
; end of this file), each with a bank byte <Name>Bank (snes/game/CONVENTIONS.md section 2). A read through a cell sets the data bank from that byte around the read.
; The lists the cell's table names are native pointers into the same bank (tools/snes/logic/overlaycells.py makes them in this file's bank, next to the table).
.macro CELL_WORD_IZY zptr, bankname, dstlo, dsthi         ; the table word at (zptr),y of the cell's bank into dstlo/dsthi; Y one past it
    phb
    lda a:bankname
    pha
    plb
    lda (<zptr),y
    sta <dstlo
    iny
    lda (<zptr),y
    sta <dsthi
    plb
.endmacro
.macro CELL_BANK_ENTER bankname                          ; the data bank of the cell until CELL_BANK_LEAVE (the caller's is kept on the stack)
    phb
    lda a:bankname
    pha
    plb
.endmacro
.macro CELL_BANK_LEAVE                                   ; the caller's data bank back; A kept, N and Z from A (plb sets them from the bank)
    plb
    ora #$00
.endmacro

.export EffectStep0441, EffectDispatch0441, EffectList0441, ClearEffectSlot0441
.export EffectFade0441, EffectShade0441, EffectColour0441, EffectFlash0441
.export EffectFlashEnd0441, EffectStep0651, EffectDispatch0651, EffectList0651
.export ClearEffectSlot0651, EffectFade0651, EffectShade0651, EffectColour0651
.export EffectFlash0651, EffectFlashEnd0651, EffectStep1231, EffectDispatch1231
.export EffectList1231, ClearEffectSlot1231, EffectFade1231, EffectShade1231
.export EffectColour1231, EffectFlash1231, EffectFlashEnd1231, EffectStep1845
.export EffectDispatch1845, EffectList1845, ClearEffectSlot1845, EffectFade1845
.export EffectShade1845, EffectColour1845, EffectFlash1845, EffectFlashEnd1845
.export EffectStep1A31, EffectDispatch1A31, EffectList1A31, ClearEffectSlot1A31
.export EffectFade1A31, EffectShade1A31, EffectColour1A31, EffectVceSave1A31
.export EffectVceRestore1A31, EffectFlash1A31, EffectFlashEnd1A31
.export EffectStep1AA0, EffectDispatch1AA0, EffectList1AA0, ClearEffectSlot1AA0
.export EffectFade1AA0, EffectShade1AA0, EffectColour1AA0, EffectFlash1AA0
.export EffectFlashEnd1AA0, EffectStep1B91, EffectDispatch1B91, EffectList1B91
.export ClearEffectSlot1B91, EffectFade1B91, EffectShade1B91, EffectColour1B91
.export EffectVceSave1B91, EffectVceRestore1B91, EffectFlash1B91
.export EffectFlashEnd1B91, EffectStep1C2F, EffectDispatch1C2F, EffectList1C2F
.export ClearEffectSlot1C2F, EffectFade1C2F, EffectShade1C2F, EffectColour1C2F
.export EffectFlash1C2F, EffectFlashEnd1C2F, EffectStep1CF1, EffectDispatch1CF1
.export EffectList1CF1, ClearEffectSlot1CF1, EffectFade1CF1, EffectShade1CF1
.export EffectColour1CF1, EffectVceSave1CF1, EffectVceRestore1CF1
.export EffectFlash1CF1, EffectFlashEnd1CF1, EffectStep1DDA, EffectDispatch1DDA
.export EffectList1DDA, ClearEffectSlot1DDA, EffectFade1DDA, EffectShade1DDA
.export EffectColour1DDA, EffectFlash1DDA, EffectFlashEnd1DDA, EffectStep25F7
.export EffectDispatch25F7, EffectList25F7, ClearEffectSlot25F7, EffectFade25F7
.export EffectShade25F7, EffectColour25F7, EffectVceSave25F7, EffectVceRestore25F7
.export EffectFlash25F7, EffectFlashEnd25F7, SetOverlayEffectCells

.segment "CODE"
.a8
.i8

; @original EffectStep0441 6C:829F
; Unreachable: 6C:829F-6C:82CA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep0441:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch0441
    rts
@at4:
    ldx #$03
    jmp EffectFlash0441
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at4
    ldx #$0B
@at3:
    lda a:ScriptSlotKind,x
    beq @at2
    stx <zRichterObject
    jsr EffectDispatch0441
    ldx <zRichterObject
@at2:
    dex
    bpl @at3
    rts

; @original EffectDispatch0441 6C:82CB
; Unreachable: 6C:82CB-6C:82DA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch0441:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes0441,y
    sta <zTemp00
    lda a:EffectTypes0441+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes0441:
    .addr EffectList0441, EffectFade0441, EffectShade0441, EffectColour0441, EffectFlash0441

; @original EffectList0441 6C:82E5
; Unreachable: 6C:82E5-6C:8344 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $8998); each palette loaded by the packed palette loader at $84BB, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList0441:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists0441,y
    sta <zTemp00
    lda a:EffectLists0441+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPaletteB
    inc a:ScriptSlotField18,x
    bra EffectList0441
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot0441 6C:8345
; Unreachable: 6C:8345-6C:835D (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot0441:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade0441 6C:835E
; Unreachable: 6C:835E-6C:8406 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89BC; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade0441:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot0441
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists0441,y
    sta <zTemp00
    lda a:EffectFadeLists0441+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade0441 6C:8407
; Unreachable: 6C:8407-6C:84BA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade0441:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot0441
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour0441 6C:84FB
; Unreachable: 6C:84FB-6C:8534 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89BC; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour0441:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectFadeLists0441              ; the original's #$BC: the low byte of the table at $89BC
    sta <zTemp00
    lda #$00
    adc #>EffectFadeLists0441              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot0441

; @original EffectFlash0441 6C:8535
; Unreachable: 6C:8535-6C:85BF (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8667 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $8698, $8898 and $3C60;
; the colour table at $85E7 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash0441:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at5
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at5:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at0
    jmp EffectFlashEnd0441
@at0:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours0441,y
    sta <zTemp02
    lda a:FlashColours0441+1,y
    sta <zTemp03
    ldy #$00
@at2:
    lda a:FlashPalettes0441,y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda a:FlashPalettes0441,y
    sta <zTemp09
    iny
    ldx #$00
@at1:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at1
    CALL ColourWritePalette
    jmp @at2

; @original EffectFlashEnd0441 6C:85C0
; Unreachable: 6C:85C0-6C:85E6 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $8698 (256 colours) and $8898 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd0441:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot0441

; @original EffectStep0651 6C:829F
; Unreachable: 6C:829F-6C:82CA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep0651:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch0651
    rts
@at4:
    ldx #$03
    jmp EffectFlash0651
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at4
    ldx #$0B
@at3:
    lda a:ScriptSlotKind,x
    beq @at2
    stx <zRichterObject
    jsr EffectDispatch0651
    ldx <zRichterObject
@at2:
    dex
    bpl @at3
    rts

; @original EffectDispatch0651 6C:82CB
; Unreachable: 6C:82CB-6C:82DA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch0651:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes0651,y
    sta <zTemp00
    lda a:EffectTypes0651+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes0651:
    .addr EffectList0651, EffectFade0651, EffectShade0651, EffectColour0651, EffectFlash0651

; @original EffectList0651 6C:82E5
; Unreachable: 6C:82E5-6C:8344 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $8998); each palette loaded by the packed palette loader at $84BB, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList0651:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists0651,y
    sta <zTemp00
    lda a:EffectLists0651+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPaletteB
    inc a:ScriptSlotField18,x
    bra EffectList0651
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot0651 6C:8345
; Unreachable: 6C:8345-6C:835D (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot0651:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade0651 6C:835E
; Unreachable: 6C:835E-6C:8406 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89AC; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade0651:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot0651
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists0651,y
    sta <zTemp00
    lda a:EffectFadeLists0651+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade0651 6C:8407
; Unreachable: 6C:8407-6C:84BA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade0651:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot0651
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour0651 6C:84FB
; Unreachable: 6C:84FB-6C:8534 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89AC; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour0651:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectFadeLists0651              ; the original's #$AC: the low byte of the table at $89AC
    sta <zTemp00
    lda #$00
    adc #>EffectFadeLists0651              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot0651

; @original EffectFlash0651 6C:8535
; Unreachable: 6C:8535-6C:85BF (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8667 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $8698, $8898 and $3C60;
; the colour table at $85E7 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash0651:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at5
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at5:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at0
    jmp EffectFlashEnd0651
@at0:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours0651,y
    sta <zTemp02
    lda a:FlashColours0651+1,y
    sta <zTemp03
    ldy #$00
@at2:
    lda a:FlashPalettes0651,y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda a:FlashPalettes0651,y
    sta <zTemp09
    iny
    ldx #$00
@at1:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at1
    CALL ColourWritePalette
    jmp @at2

; @original EffectFlashEnd0651 6C:85C0
; Unreachable: 6C:85C0-6C:85E6 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $8698 (256 colours) and $8898 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd0651:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot0651

; @original EffectStep1231 6C:829F
; Unreachable: 6C:829F-6C:82CA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1231:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1231
    rts
@at4:
    ldx #$03
    jmp EffectFlash1231
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at4
    ldx #$0B
@at3:
    lda a:ScriptSlotKind,x
    beq @at2
    stx <zRichterObject
    jsr EffectDispatch1231
    ldx <zRichterObject
@at2:
    dex
    bpl @at3
    rts

; @original EffectDispatch1231 6C:82CB
; Unreachable: 6C:82CB-6C:82DA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch1231:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes1231,y
    sta <zTemp00
    lda a:EffectTypes1231+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes1231:
    .addr EffectList1231, EffectFade1231, EffectShade1231, EffectColour1231, EffectFlash1231

; @original EffectList1231 6C:82E5
; Unreachable: 6C:82E5-6C:8344 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $8998); each palette loaded by the packed palette loader at $84BB, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList1231:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists1231,y
    sta <zTemp00
    lda a:EffectLists1231+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPaletteB
    inc a:ScriptSlotField18,x
    bra EffectList1231
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot1231 6C:8345
; Unreachable: 6C:8345-6C:835D (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1231:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade1231 6C:835E
; Unreachable: 6C:835E-6C:8406 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89B2; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade1231:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1231
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists1231,y
    sta <zTemp00
    lda a:EffectFadeLists1231+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade1231 6C:8407
; Unreachable: 6C:8407-6C:84BA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1231:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1231
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour1231 6C:84FB
; Unreachable: 6C:84FB-6C:8534 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89B2; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1231:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectFadeLists1231              ; the original's #$B2: the low byte of the table at $89B2
    sta <zTemp00
    lda #$00
    adc #>EffectFadeLists1231              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot1231

; @original EffectFlash1231 6C:8535
; Unreachable: 6C:8535-6C:85BF (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8667 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $8698, $8898 and $3C60;
; the colour table at $85E7 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash1231:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at5
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at5:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at0
    jmp EffectFlashEnd1231
@at0:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours1231,y
    sta <zTemp02
    lda a:FlashColours1231+1,y
    sta <zTemp03
    ldy #$00
@at2:
    lda a:FlashPalettes1231,y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda a:FlashPalettes1231,y
    sta <zTemp09
    iny
    ldx #$00
@at1:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at1
    CALL ColourWritePalette
    jmp @at2

; @original EffectFlashEnd1231 6C:85C0
; Unreachable: 6C:85C0-6C:85E6 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $8698 (256 colours) and $8898 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1231:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot1231

; @original EffectStep1845 6C:82AE
; Unreachable: 6C:82AE-6C:82D9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1845:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1845
    rts
@at2:
    ldx #$03
    jmp EffectFlash1845
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at2
    ldx #$0B
@at4:
    lda a:ScriptSlotKind,x
    beq @at3
    stx <zRichterObject
    jsr EffectDispatch1845
    ldx <zRichterObject
@at3:
    dex
    bpl @at4
    rts

; @original EffectDispatch1845 6C:82DA
; Unreachable: 6C:82DA-6C:82E9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82EA holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch1845:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes1845,y
    sta <zTemp00
    lda a:EffectTypes1845+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes1845:
    .addr EffectList1845, EffectFade1845, EffectShade1845, EffectColour1845, EffectFlash1845

; @original EffectList1845 6C:82F4
; Unreachable: 6C:82F4-6C:8353 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89A7); each palette loaded by the packed palette loader at $84CA, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList1845:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists1845,y
    sta <zTemp00
    lda a:EffectLists1845+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPaletteB
    inc a:ScriptSlotField18,x
    bra EffectList1845
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot1845 6C:8354
; Unreachable: 6C:8354-6C:836C (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1845:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade1845 6C:836D
; Unreachable: 6C:836D-6C:8415 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $9412; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade1845:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1845
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists1845,y
    sta <zTemp00
    lda a:EffectFadeLists1845+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade1845 6C:8416
; Unreachable: 6C:8416-6C:84C9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1845:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1845
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour1845 6C:850A
; Unreachable: 6C:850A-6C:8543 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89A7; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1845:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectLists1845              ; the original's #$A7: the low byte of the table at $89A7
    sta <zTemp00
    lda #$00
    adc #>EffectLists1845              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot1845

; @original EffectFlash1845 6C:8544
; Unreachable: 6C:8544-6C:85CE (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8676 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86A7, $88A7 and $3C60;
; the colour table at $85F6 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash1845:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at0
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at1
    jmp EffectFlashEnd1845
@at1:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours1845,y
    sta <zTemp02
    lda a:FlashColours1845+1,y
    sta <zTemp03
    ldy #$00
@at4:
    lda a:FlashPalettes1845,y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08
    iny
    lda a:FlashPalettes1845,y
    sta <zTemp09
    iny
    ldx #$00
@at3:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at3
    CALL ColourWritePalette
    jmp @at4

; @original EffectFlashEnd1845 6C:85CF
; Unreachable: 6C:85CF-6C:85F5 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86A7 (256 colours) and $88A7 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1845:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot1845

; @original EffectStep1A31 6C:829F
; Unreachable: 6C:829F-6C:82CA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1A31:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1A31
    rts
@at4:
    ldx #$03
    jmp EffectFlash1A31
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at4
    ldx #$0B
@at3:
    lda a:ScriptSlotKind,x
    beq @at2
    stx <zRichterObject
    jsr EffectDispatch1A31
    ldx <zRichterObject
@at2:
    dex
    bpl @at3
    rts

; @original EffectDispatch1A31 6C:82CB
; Unreachable: 6C:82CB-6C:82DA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch1A31:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes1A31,y
    sta <zTemp00
    lda a:EffectTypes1A31+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes1A31:
    .addr EffectList1A31, EffectFade1A31, EffectShade1A31, EffectColour1A31, EffectFlash1A31, EffectVceSave1A31, EffectVceRestore1A31

; @original EffectList1A31 6C:82E9
; Unreachable: 6C:82E9-6C:8348 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89C3); each palette loaded by the packed palette loader at $84BF, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList1A31:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists1A31,y
    sta <zTemp00
    lda a:EffectLists1A31+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPalette
    inc a:ScriptSlotField18,x
    bra EffectList1A31
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot1A31 6C:8349
; Unreachable: 6C:8349-6C:8361 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1A31:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade1A31 6C:8362
; Unreachable: 6C:8362-6C:840A (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89D9; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade1A31:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1A31
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists1A31,y
    sta <zTemp00
    lda a:EffectFadeLists1A31+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade1A31 6C:840B
; Unreachable: 6C:840B-6C:84BE (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1A31:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1A31
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour1A31 6C:84FF
; Unreachable: 6C:84FF-6C:8538 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89D9; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1A31:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectFadeLists1A31              ; the original's #$D9: the low byte of the table at $89D9
    sta <zTemp00
    lda #$00
    adc #>EffectFadeLists1A31              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot1A31

; @original EffectVceSave1A31 6C:8539
; Unreachable: 6C:8539-6C:8542 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 6: all 512 colours of the VCE saved in the Super RAM bank mapped at $A000, at $B000.
; HOW: ColourSaveAll (bg_pal): the colours as SNES words in the engine's save area; the original mapped a Super RAM bank and read the colour chip.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags as they were.
EffectVceSave1A31:
.a8
.i8
    CALL ColourSaveAll
    rts

; @original EffectVceRestore1A31 6C:8543
; Unreachable: 6C:8543-6C:854C (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 7: the 512 colours written back to the VCE from the Super RAM bank mapped at $A000, at $B000.
; HOW: ColourRestoreAll (bg_pal): the saved SNES colours written back; the original mapped the Super RAM bank and wrote the colour chip.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags as they were.
EffectVceRestore1A31:
.a8
.i8
    CALL ColourRestoreAll
    rts

; @original EffectFlash1A31 6C:8560
; Unreachable: 6C:8560-6C:85EA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8692 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86C3, $88C3 and $3C60;
; the colour table at $8612 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash1A31:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at0
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at4
    jmp EffectFlashEnd1A31
@at4:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours1A31,y
    sta <zTemp02
    lda a:FlashColours1A31+1,y
    sta <zTemp03
    ldy #$00
@at3:
    lda a:FlashPalettes1A31,y
    cmp #$FF
    bne @at1
    rts
@at1:
    sta <zTemp08
    iny
    lda a:FlashPalettes1A31,y
    sta <zTemp09
    iny
    ldx #$00
@at2:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at2
    CALL ColourWritePalette
    jmp @at3

; @original EffectFlashEnd1A31 6C:85EB
; Unreachable: 6C:85EB-6C:8611 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86C3 (256 colours) and $88C3 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1A31:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot1A31

; @original EffectStep1AA0 6C:82AE
; Unreachable: 6C:82AE-6C:82D9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1AA0:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1AA0
    rts
@at2:
    ldx #$03
    jmp EffectFlash1AA0
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at2
    ldx #$0B
@at4:
    lda a:ScriptSlotKind,x
    beq @at3
    stx <zRichterObject
    jsr EffectDispatch1AA0
    ldx <zRichterObject
@at3:
    dex
    bpl @at4
    rts

; @original EffectDispatch1AA0 6C:82DA
; Unreachable: 6C:82DA-6C:82E9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82EA holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch1AA0:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes1AA0,y
    sta <zTemp00
    lda a:EffectTypes1AA0+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes1AA0:
    .addr EffectList1AA0, EffectFade1AA0, EffectShade1AA0, EffectColour1AA0, EffectFlash1AA0

; @original EffectList1AA0 6C:82F4
; Unreachable: 6C:82F4-6C:8353 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89A7); each palette loaded by the packed palette loader at $84CA, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList1AA0:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists1AA0,y
    sta <zTemp00
    lda a:EffectLists1AA0+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPaletteB
    inc a:ScriptSlotField18,x
    bra EffectList1AA0
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot1AA0 6C:8354
; Unreachable: 6C:8354-6C:836C (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1AA0:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade1AA0 6C:836D
; Unreachable: 6C:836D-6C:8415 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $940E; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade1AA0:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1AA0
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists1AA0,y
    sta <zTemp00
    lda a:EffectFadeLists1AA0+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade1AA0 6C:8416
; Unreachable: 6C:8416-6C:84C9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1AA0:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1AA0
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour1AA0 6C:850A
; Unreachable: 6C:850A-6C:8543 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89A7; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1AA0:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectLists1AA0              ; the original's #$A7: the low byte of the table at $89A7
    sta <zTemp00
    lda #$00
    adc #>EffectLists1AA0              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot1AA0

; @original EffectFlash1AA0 6C:8544
; Unreachable: 6C:8544-6C:85CE (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8676 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86A7, $88A7 and $3C60;
; the colour table at $85F6 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash1AA0:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at0
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at1
    jmp EffectFlashEnd1AA0
@at1:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours1AA0,y
    sta <zTemp02
    lda a:FlashColours1AA0+1,y
    sta <zTemp03
    ldy #$00
@at4:
    lda a:FlashPalettes1AA0,y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08
    iny
    lda a:FlashPalettes1AA0,y
    sta <zTemp09
    iny
    ldx #$00
@at3:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at3
    CALL ColourWritePalette
    jmp @at4

; @original EffectFlashEnd1AA0 6C:85CF
; Unreachable: 6C:85CF-6C:85F5 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86A7 (256 colours) and $88A7 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1AA0:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot1AA0

; @original EffectStep1B91 6C:829F
; Unreachable: 6C:829F-6C:82CA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1B91:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1B91
    rts
@at4:
    ldx #$03
    jmp EffectFlash1B91
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at4
    ldx #$0B
@at3:
    lda a:ScriptSlotKind,x
    beq @at2
    stx <zRichterObject
    jsr EffectDispatch1B91
    ldx <zRichterObject
@at2:
    dex
    bpl @at3
    rts

; @original EffectDispatch1B91 6C:82CB
; Unreachable: 6C:82CB-6C:82DA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch1B91:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes1B91,y
    sta <zTemp00
    lda a:EffectTypes1B91+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes1B91:
    .addr EffectList1B91, EffectFade1B91, EffectShade1B91, EffectColour1B91, EffectFlash1B91, EffectVceSave1B91, EffectVceRestore1B91

; @original EffectList1B91 6C:82E9
; Unreachable: 6C:82E9-6C:8348 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89C3); each palette loaded by the packed palette loader at $84BF, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList1B91:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists1B91,y
    sta <zTemp00
    lda a:EffectLists1B91+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPalette
    inc a:ScriptSlotField18,x
    bra EffectList1B91
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot1B91 6C:8349
; Unreachable: 6C:8349-6C:8361 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1B91:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade1B91 6C:8362
; Unreachable: 6C:8362-6C:840A (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89CF; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade1B91:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1B91
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists1B91,y
    sta <zTemp00
    lda a:EffectFadeLists1B91+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade1B91 6C:840B
; Unreachable: 6C:840B-6C:84BE (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1B91:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1B91
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour1B91 6C:84FF
; Unreachable: 6C:84FF-6C:8538 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89CF; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1B91:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectFadeLists1B91              ; the original's #$CF: the low byte of the table at $89CF
    sta <zTemp00
    lda #$00
    adc #>EffectFadeLists1B91              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot1B91

; @original EffectVceSave1B91 6C:8539
; Unreachable: 6C:8539-6C:8542 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 6: all 512 colours of the VCE saved in the Super RAM bank mapped at $A000, at $B000.
; HOW: ColourSaveAll (bg_pal): the colours as SNES words in the engine's save area; the original mapped a Super RAM bank and read the colour chip.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags as they were.
EffectVceSave1B91:
.a8
.i8
    CALL ColourSaveAll
    rts

; @original EffectVceRestore1B91 6C:8543
; Unreachable: 6C:8543-6C:854C (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 7: the 512 colours written back to the VCE from the Super RAM bank mapped at $A000, at $B000.
; HOW: ColourRestoreAll (bg_pal): the saved SNES colours written back; the original mapped the Super RAM bank and wrote the colour chip.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags as they were.
EffectVceRestore1B91:
.a8
.i8
    CALL ColourRestoreAll
    rts

; @original EffectFlash1B91 6C:8560
; Unreachable: 6C:8560-6C:85EA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8692 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86C3, $88C3 and $3C60;
; the colour table at $8612 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash1B91:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at0
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at4
    jmp EffectFlashEnd1B91
@at4:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours1B91,y
    sta <zTemp02
    lda a:FlashColours1B91+1,y
    sta <zTemp03
    ldy #$00
@at3:
    lda a:FlashPalettes1B91,y
    cmp #$FF
    bne @at1
    rts
@at1:
    sta <zTemp08
    iny
    lda a:FlashPalettes1B91,y
    sta <zTemp09
    iny
    ldx #$00
@at2:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at2
    CALL ColourWritePalette
    jmp @at3

; @original EffectFlashEnd1B91 6C:85EB
; Unreachable: 6C:85EB-6C:8611 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86C3 (256 colours) and $88C3 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1B91:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot1B91

; @original EffectStep1C2F 6C:82AE
; Unreachable: 6C:82AE-6C:82D9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1C2F:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1C2F
    rts
@at2:
    ldx #$03
    jmp EffectFlash1C2F
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at2
    ldx #$0B
@at4:
    lda a:ScriptSlotKind,x
    beq @at3
    stx <zRichterObject
    jsr EffectDispatch1C2F
    ldx <zRichterObject
@at3:
    dex
    bpl @at4
    rts

; @original EffectDispatch1C2F 6C:82DA
; Unreachable: 6C:82DA-6C:82E9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82EA holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch1C2F:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes1C2F,y
    sta <zTemp00
    lda a:EffectTypes1C2F+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes1C2F:
    .addr EffectList1C2F, EffectFade1C2F, EffectShade1C2F, EffectColour1C2F, EffectFlash1C2F

; @original EffectList1C2F 6C:82F4
; Unreachable: 6C:82F4-6C:8353 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89A7); each palette loaded by the packed palette loader at $84CA, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList1C2F:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists1C2F,y
    sta <zTemp00
    lda a:EffectLists1C2F+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPaletteB
    inc a:ScriptSlotField18,x
    bra EffectList1C2F
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot1C2F 6C:8354
; Unreachable: 6C:8354-6C:836C (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1C2F:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade1C2F 6C:836D
; Unreachable: 6C:836D-6C:8415 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $9410; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade1C2F:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1C2F
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists1C2F,y
    sta <zTemp00
    lda a:EffectFadeLists1C2F+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade1C2F 6C:8416
; Unreachable: 6C:8416-6C:84C9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1C2F:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1C2F
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour1C2F 6C:850A
; Unreachable: 6C:850A-6C:8543 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89A7; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1C2F:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectLists1C2F              ; the original's #$A7: the low byte of the table at $89A7
    sta <zTemp00
    lda #$00
    adc #>EffectLists1C2F              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot1C2F

; @original EffectFlash1C2F 6C:8544
; Unreachable: 6C:8544-6C:85CE (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8676 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86A7, $88A7 and $3C60;
; the colour table at $85F6 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash1C2F:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at0
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at1
    jmp EffectFlashEnd1C2F
@at1:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours1C2F,y
    sta <zTemp02
    lda a:FlashColours1C2F+1,y
    sta <zTemp03
    ldy #$00
@at4:
    lda a:FlashPalettes1C2F,y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08
    iny
    lda a:FlashPalettes1C2F,y
    sta <zTemp09
    iny
    ldx #$00
@at3:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at3
    CALL ColourWritePalette
    jmp @at4

; @original EffectFlashEnd1C2F 6C:85CF
; Unreachable: 6C:85CF-6C:85F5 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86A7 (256 colours) and $88A7 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1C2F:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot1C2F

; @original EffectStep1CF1 6C:829F
; Unreachable: 6C:829F-6C:82CA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1CF1:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1CF1
    rts
@at4:
    ldx #$03
    jmp EffectFlash1CF1
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at4
    ldx #$0B
@at3:
    lda a:ScriptSlotKind,x
    beq @at2
    stx <zRichterObject
    jsr EffectDispatch1CF1
    ldx <zRichterObject
@at2:
    dex
    bpl @at3
    rts

; @original EffectDispatch1CF1 6C:82CB
; Unreachable: 6C:82CB-6C:82DA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch1CF1:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes1CF1,y
    sta <zTemp00
    lda a:EffectTypes1CF1+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes1CF1:
    .addr EffectList1CF1, EffectFade1CF1, EffectShade1CF1, EffectColour1CF1, EffectFlash1CF1, EffectVceSave1CF1, EffectVceRestore1CF1

; @original EffectList1CF1 6C:82E9
; Unreachable: 6C:82E9-6C:8348 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89C3); each palette loaded by the packed palette loader at $84BF, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList1CF1:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists1CF1,y
    sta <zTemp00
    lda a:EffectLists1CF1+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPalette
    inc a:ScriptSlotField18,x
    bra EffectList1CF1
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot1CF1 6C:8349
; Unreachable: 6C:8349-6C:8361 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1CF1:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade1CF1 6C:8362
; Unreachable: 6C:8362-6C:840A (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $89D1; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade1CF1:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1CF1
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists1CF1,y
    sta <zTemp00
    lda a:EffectFadeLists1CF1+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade1CF1 6C:840B
; Unreachable: 6C:840B-6C:84BE (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1CF1:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1CF1
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour1CF1 6C:84FF
; Unreachable: 6C:84FF-6C:8538 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89D1; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1CF1:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectFadeLists1CF1              ; the original's #$D1: the low byte of the table at $89D1
    sta <zTemp00
    lda #$00
    adc #>EffectFadeLists1CF1              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot1CF1

; @original EffectVceSave1CF1 6C:8539
; Unreachable: 6C:8539-6C:8542 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 6: all 512 colours of the VCE saved in the Super RAM bank mapped at $A000, at $B000.
; HOW: ColourSaveAll (bg_pal): the colours as SNES words in the engine's save area; the original mapped a Super RAM bank and read the colour chip.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags as they were.
EffectVceSave1CF1:
.a8
.i8
    CALL ColourSaveAll
    rts

; @original EffectVceRestore1CF1 6C:8543
; Unreachable: 6C:8543-6C:854C (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 7: the 512 colours written back to the VCE from the Super RAM bank mapped at $A000, at $B000.
; HOW: ColourRestoreAll (bg_pal): the saved SNES colours written back; the original mapped the Super RAM bank and wrote the colour chip.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags as they were.
EffectVceRestore1CF1:
.a8
.i8
    CALL ColourRestoreAll
    rts

; @original EffectFlash1CF1 6C:8560
; Unreachable: 6C:8560-6C:85EA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8692 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86C3, $88C3 and $3C60;
; the colour table at $8612 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash1CF1:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at0
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at4
    jmp EffectFlashEnd1CF1
@at4:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours1CF1,y
    sta <zTemp02
    lda a:FlashColours1CF1+1,y
    sta <zTemp03
    ldy #$00
@at3:
    lda a:FlashPalettes1CF1,y
    cmp #$FF
    bne @at1
    rts
@at1:
    sta <zTemp08
    iny
    lda a:FlashPalettes1CF1,y
    sta <zTemp09
    iny
    ldx #$00
@at2:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at2
    CALL ColourWritePalette
    jmp @at3

; @original EffectFlashEnd1CF1 6C:85EB
; Unreachable: 6C:85EB-6C:8611 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86C3 (256 colours) and $88C3 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1CF1:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot1CF1

; @original EffectStep1DDA 6C:82AE
; Unreachable: 6C:82AE-6C:82D9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep1DDA:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1DDA
    rts
@at2:
    ldx #$03
    jmp EffectFlash1DDA
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at2
    ldx #$0B
@at4:
    lda a:ScriptSlotKind,x
    beq @at3
    stx <zRichterObject
    jsr EffectDispatch1DDA
    ldx <zRichterObject
@at3:
    dex
    bpl @at4
    rts

; @original EffectDispatch1DDA 6C:82DA
; Unreachable: 6C:82DA-6C:82E9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82EA holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch1DDA:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes1DDA,y
    sta <zTemp00
    lda a:EffectTypes1DDA+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes1DDA:
    .addr EffectList1DDA, EffectFade1DDA, EffectShade1DDA, EffectColour1DDA, EffectFlash1DDA

; @original EffectList1DDA 6C:82F4
; Unreachable: 6C:82F4-6C:8353 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89A7); each palette loaded by the packed palette loader at $84CA, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList1DDA:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists1DDA,y
    sta <zTemp00
    lda a:EffectLists1DDA+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPaletteB
    inc a:ScriptSlotField18,x
    bra EffectList1DDA
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot1DDA 6C:8354
; Unreachable: 6C:8354-6C:836C (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot1DDA:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade1DDA 6C:836D
; Unreachable: 6C:836D-6C:8415 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $9416; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade1DDA:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1DDA
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists1DDA,y
    sta <zTemp00
    lda a:EffectFadeLists1DDA+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade1DDA 6C:8416
; Unreachable: 6C:8416-6C:84C9 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade1DDA:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot1DDA
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour1DDA 6C:850A
; Unreachable: 6C:850A-6C:8543 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89A7; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour1DDA:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectLists1DDA              ; the original's #$A7: the low byte of the table at $89A7
    sta <zTemp00
    lda #$00
    adc #>EffectLists1DDA              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot1DDA

; @original EffectFlash1DDA 6C:8544
; Unreachable: 6C:8544-6C:85CE (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8676 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86A7, $88A7 and $3C60;
; the colour table at $85F6 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash1DDA:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at0
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at1
    jmp EffectFlashEnd1DDA
@at1:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours1DDA,y
    sta <zTemp02
    lda a:FlashColours1DDA+1,y
    sta <zTemp03
    ldy #$00
@at4:
    lda a:FlashPalettes1DDA,y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08
    iny
    lda a:FlashPalettes1DDA,y
    sta <zTemp09
    iny
    ldx #$00
@at3:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at3
    CALL ColourWritePalette
    jmp @at4

; @original EffectFlashEnd1DDA 6C:85CF
; Unreachable: 6C:85CF-6C:85F5 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86A7 (256 colours) and $88A7 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd1DDA:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot1DDA

; @original EffectStep25F7 6C:829F
; Unreachable: 6C:829F-6C:82CA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused only slots 2 and $0B are run;
; otherwise slot 3 alone when it holds kind 5, else every slot from $0B down to 0 that has a kind.
; HOW: zPaused, the kinds at $3C00; EffectDispatch for each slot, the slot kept in zRichterObject's byte across it; kind
; 5 at slot 3 is entered with X 3.
; WAITS: no.
; Entry: Y only for kind 5's block moves. Exit: X $FF, N set, Z clear; A the last kind loaded or what the last handler
; left; C, Y and V as the last handler left them.
EffectStep25F7:
.a8
.i8
    lda <zPaused
    and #$01
    beq @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda a:ScriptSlotKind,x
    bne EffectDispatch25F7
    rts
@at4:
    ldx #$03
    jmp EffectFlash25F7
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at4
    ldx #$0B
@at3:
    lda a:ScriptSlotKind,x
    beq @at2
    stx <zRichterObject
    jsr EffectDispatch25F7
    ldx <zRichterObject
@at2:
    dex
    bpl @at3
    rts

; @original EffectDispatch25F7 6C:82CB
; Unreachable: 6C:82CB-6C:82DA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Sends a palette effect slot to the handler its kind names: the table at $82DB holds one address per
; kind, kind 1 first.
; HOW: The kind less one doubled indexes the table; the word goes through zTemp00 and zTemp01 and is jumped through,
; with A the word's high byte, Y the index, C bit 7 of the kind less one, X the slot.
; WAITS: no.
; Entry: A the kind (not zero), X the slot. Exit: as the handler leaves them.
EffectDispatch25F7:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes25F7,y
    sta <zTemp00
    lda a:EffectTypes25F7+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes25F7:
    .addr EffectList25F7, EffectFade25F7, EffectShade25F7, EffectColour25F7, EffectFlash25F7, EffectVceSave25F7, EffectVceRestore25F7

; @original EffectList25F7 6C:82E9
; Unreachable: 6C:82E9-6C:8348 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 1: a palette effect that plays a list of palette loads; once its timer has run down it takes the
; list's palettes one a step, the timer set from the list's first byte; at the list's end it counts a round and starts
; again, and when the rounds the list names have been played it gives the slot back.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9400 (for a negative list number, a table at
; $89C3); each palette loaded by the packed palette loader at $84BF, whose bytes are LoadPackedPaletteC's.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds named, N,
; Z and C from comparing it with the rounds played, Y 1; X kept.
EffectList25F7:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists25F7,y
    sta <zTemp00
    lda a:EffectLists25F7+1,y
    sta <zTemp01
    bra @at2
@at1:
    asl a
    tay
    lda a:OverlayEffectLists
    sta <zBiosAl
    lda a:OverlayEffectLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectListsBank, zTemp00, zTemp01
@at2:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPalette
    inc a:ScriptSlotField18,x
    bra EffectList25F7
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot25F7 6C:8349
; Unreachable: 6C:8349-6C:8361 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Gives a palette effect slot back: its eight fields cleared.
; HOW: Eight STZ of the slot's columns, the kind first.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot25F7:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFade25F7 6C:8362
; Unreachable: 6C:8362-6C:840A (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 2: a palette effect that fades palettes down: once its timer has run down it counts a round, gives
; the slot back after the eighth, and otherwise takes the list's palettes (a VCE address and colours each) and darkens
; every colour of them by one step in each of its three components, writing them back to the VCE.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9402, or for a negative list number from the
; table at $9410; the VCE read into $3C60 by a TAI, changed word by word, and written back by a TIA.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X
; $20 when a palette was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EffectFade25F7:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot25F7
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists25F7,y
    sta <zTemp00
    lda a:EffectFadeLists25F7+1,y
    sta <zTemp01
    bra @at3
@at2:
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadPalette      ; the palette's 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9

; @original EffectShade25F7 6C:840B
; Unreachable: 6C:840B-6C:84BE (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 3: a palette effect that darkens palettes by an amount that grows each round: once its timer has
; run down it counts a round (the slot is given back after the eighth) and writes the list's palettes to the VCE, each
; colour's blue, green and red parts taken down by 7 less the count, by that times 8 and times 32, not below zero.
; HOW: The slot's fields at $3C00 and up; the list through the pointer at $9404; zTemp08 to zTemp0A the three amounts;
; the blocks (eight colours, their ninth bits first) read through zTemp02.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, Y
; the list's place, V from the last block's pointer add (else kept).
EffectShade25F7:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot25F7
@at1:
    eor #$07
    sta <zTemp06                ; the levels this round takes off every channel (the original's three shifted amounts of it)
    lda a:ScriptSlotScript,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08                ; the number of the block's first colour
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zHitSlot
    lda (<zTemp02)              ; the rows less one; the block's rows are 8 SNES colours (16 bytes) after the count
    sta <zTemp05
    inc <zTemp02
    bne @at8
    inc <zTemp03
@at8:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at9

; @original EffectColour25F7 6C:84FF
; Unreachable: 6C:84FF-6C:8538 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 4: a palette effect that sets one VCE colour and ends: four bytes of a table (a VCE address, the
; colour's two bytes) picked by the list number, the slot then given back.
; HOW: The list number times 4 (the carry the shifts leave added in, as the original does) indexes the table at $9406,
; or for a negative number the table at $89C3; the four bytes go to the VCE ports.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A the last byte read, N and Z from it, Y 3, C and V from the table address's high byte add; X
; kept.
EffectColour25F7:
.a8
.i8
    lda a:ScriptSlotScript,x
    bmi @at0
    asl a
    asl a
    adc a:OverlayEffectColourLists
    sta <zTemp00
    lda #$00
    adc a:OverlayEffectColourLists+1
    sta <zTemp01
    CELL_BANK_ENTER OverlayEffectColourListsBank
    bra @at1
@at0:
    asl a
    asl a
    adc #<EffectLists25F7              ; the original's #$C3: the low byte of the table at $89C3
    sta <zTemp00
    lda #$00
    adc #>EffectLists25F7              ; the original's #$89
    sta <zTemp01
    phb                         ; the table is this file's own: the data bank stays
@at1:
    ldy #$00
    lda (<zTemp00),y
    sta <zTemp08                ; the colour's number
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    lda (<zTemp00),y
    sta <zTemp0A                ; the SNES colour
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    CALL ColourSet
    CELL_BANK_LEAVE
    jmp ClearEffectSlot25F7

; @original EffectVceSave25F7 6C:8539
; Unreachable: 6C:8539-6C:8542 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 6: all 512 colours of the VCE saved in the Super RAM bank mapped at $A000, at $B000.
; HOW: ColourSaveAll (bg_pal): the colours as SNES words in the engine's save area; the original mapped a Super RAM bank and read the colour chip.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags as they were.
EffectVceSave25F7:
.a8
.i8
    CALL ColourSaveAll
    rts

; @original EffectVceRestore25F7 6C:8543
; Unreachable: 6C:8543-6C:854C (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 7: the 512 colours written back to the VCE from the Super RAM bank mapped at $A000, at $B000.
; HOW: ColourRestoreAll (bg_pal): the saved SNES colours written back; the original mapped the Super RAM bank and wrote the colour chip.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags as they were.
EffectVceRestore25F7:
.a8
.i8
    CALL ColourRestoreAll
    rts

; @original EffectFlash25F7 6C:8560
; Unreachable: 6C:8560-6C:85EA (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: Kind 5: a palette effect that flashes: the first time it saves the VCE's background and sprite palettes
; in the overlay's RAM; each round it fills a 16 colour buffer with one colour of its table and writes it over every
; palette the list at $8692 names; after the sixteenth round it puts the saved palettes back and gives the slot up.
; HOW: Zero page $3C set to 1; the count in $3C24; TAI and TIA between the VCE's data port and $86C3, $88C3 and $3C60;
; the colour table at $8612 indexed by the list number times 32 and the count times 2.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept for the block moves. Exit: A $FF at the list's end with Z and C set, X $20 (or the slot when
; no palette was written), Y the list's place, V from the table index's add; after the sixteenth round as EffectFlashEnd
; with C set.
EffectFlash25F7:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at0
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at4
    jmp EffectFlashEnd25F7
@at4:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours25F7,y
    sta <zTemp02
    lda a:FlashColours25F7+1,y
    sta <zTemp03
    ldy #$00
@at3:
    lda a:FlashPalettes25F7,y
    cmp #$FF
    bne @at1
    rts
@at1:
    sta <zTemp08
    iny
    lda a:FlashPalettes25F7,y
    sta <zTemp09
    iny
    ldx #$00
@at2:
    lda <zTemp02
    sta a:SavedColoursLo,x
    lda <zTemp03
    sta a:SavedColoursLo+1,x
    inx
    inx
    cpx #$20
    bcc @at2
    CALL ColourWritePalette
    jmp @at3

; @original EffectFlashEnd25F7 6C:85EB
; Unreachable: 6C:85EB-6C:8611 (no read the game makes loads this sector; kept for completeness)
; WHAT IT DOES: The end of kind 5: the two saved palettes written back to the VCE, the flag at zero page $3C cleared,
; the slot given back.
; HOW: Two TIA from $86C3 (256 colours) and $88C3 (128) to the VCE; the slot cleared by ClearEffectSlot's bytes.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
EffectFlashEnd25F7:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot25F7

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; effect/list overlays: negative-number list tables, fade lists, flash colours and palettes (disc sectors, bank $6C at $8000)
; @disc load raw 0441 6C 8
; @disc ptrs EffectLists0441 6C:8998 18
; @disc bytes EffectFadeLists0441 6C:89BC 150 pal=1
; @disc bytes FlashColours0441 6C:85E7 128 fmt=k
; @disc bytes FlashPalettes0441 6C:8667 50
; @disc load raw 0651 6C 8
; @disc ptrs EffectLists0651 6C:8998 10
; @disc bytes EffectFadeLists0651 6C:89AC 157 pal=1
; @disc bytes FlashColours0651 6C:85E7 128 fmt=k
; @disc bytes FlashPalettes0651 6C:8667 50
; @disc load raw 1231 6C 8
; @disc ptrs EffectLists1231 6C:8998 13
; @disc bytes EffectFadeLists1231 6C:89B2 110 pal=1
; @disc bytes FlashColours1231 6C:85E7 128 fmt=k
; @disc bytes FlashPalettes1231 6C:8667 50
; @disc load raw 1845 6C 8
; @disc bytes EffectLists1845 6C:89A7 32
; @disc bytes EffectFadeData1845 6C:9416 35
; @disc ptrs EffectFadeLists1845 6C:9412 2
; @disc bytes FlashColours1845 6C:85F6 128 fmt=k
; @disc bytes FlashPalettes1845 6C:8676 50
; @disc load raw 1A31 6C 8
; @disc ptrs EffectLists1A31 6C:89C3 11
; @disc bytes EffectFadeLists1A31 6C:89D9 188 pal=1
; @disc bytes FlashColours1A31 6C:8612 128 fmt=k
; @disc bytes FlashPalettes1A31 6C:8692 50
; @disc load raw 1AA0 6C 8
; @disc bytes EffectLists1AA0 6C:89A7 32
; @disc bytes EffectFadeData1AA0 6C:9412 33
; @disc ptrs EffectFadeLists1AA0 6C:940E 2
; @disc bytes FlashColours1AA0 6C:85F6 128 fmt=k
; @disc bytes FlashPalettes1AA0 6C:8676 50
; @disc load raw 1B91 6C 8
; @disc ptrs EffectLists1B91 6C:89C3 6
; @disc bytes EffectFadeLists1B91 6C:89CF 60 pal=1
; @disc bytes FlashColours1B91 6C:8612 128 fmt=k
; @disc bytes FlashPalettes1B91 6C:8692 50
; @disc load raw 1C2F 6C 8
; @disc bytes EffectLists1C2F 6C:89A7 32
; @disc bytes EffectFadeData1C2F 6C:9414 48
; @disc ptrs EffectFadeLists1C2F 6C:9410 2
; @disc bytes FlashColours1C2F 6C:85F6 128 fmt=k
; @disc bytes FlashPalettes1C2F 6C:8676 50
; @disc load raw 1CF1 6C 8
; @disc ptrs EffectLists1CF1 6C:89C3 7
; @disc bytes EffectFadeLists1CF1 6C:89D1 63 pal=1
; @disc bytes FlashColours1CF1 6C:8612 128 fmt=k
; @disc bytes FlashPalettes1CF1 6C:8692 50
; @disc load raw 1DDA 6C 8
; @disc bytes EffectLists1DDA 6C:89A7 32
; @disc bytes EffectFadeData1DDA 6C:941A 61
; @disc ptrs EffectFadeLists1DDA 6C:9416 2
; @disc bytes FlashColours1DDA 6C:85F6 128 fmt=k
; @disc bytes FlashPalettes1DDA 6C:8676 50
; @disc load raw 25F7 6C 8
; @disc bytes EffectLists25F7 6C:89C3 32
; @disc bytes EffectFadeData25F7 6C:9414 44
; @disc ptrs EffectFadeLists25F7 6C:9410 2
; @disc bytes FlashColours25F7 6C:8612 128 fmt=k
; @disc bytes FlashPalettes25F7 6C:8692 50

; Not a routine of the original: the load of the video overlay at bank $6C set the words at $9400-$9406 of its header.
; WHAT IT DOES: Sets the four header cells the palette effect programs read, from the overlay that has just been loaded: OverlayEffectLists, OverlayEffectFadeLists,
; OverlayEffectShadeLists, OverlayEffectColourLists, each the native address of the overlay's table in this file's bank, and their bank bytes (this file's bank).
; Carry set: the overlay is one of this file's (0441 0651 1231 1845 1A31 1AA0 1B91 1C2F 1CF1 1DDA 25F7) and the cells are set. A sector not in this file: carry clear, nothing changed.
; HOW: OverlayEffectCellTable is made by tools/snes/logic/overlaycells.py from the header of every overlay's sector (`; @cells effects 0441 0651 1231 1845 1A31 1AA0 1B91 1C2F 1CF1 1DDA 25F7`): a row is the sector (2 bytes) and the
; four native table addresses; $FFFF ends. Called by OverlaySync (kernel_sa1_frame.s) after every scene load that reads a video overlay.
; Entry: A the overlay's disc sector low byte, X its high byte. Exit: A and X kept, Y changed, C set when the cells were set.
; @cells effects 0441 0651 1231 1845 1A31 1AA0 1B91 1C2F 1CF1 1DDA 25F7
SetOverlayEffectCells:
.a8
.i8
    pha                         ; the sector's low byte (2,s)
    phx                         ; and high byte (1,s)
    ldy #$00
@row:
    lda OverlayEffectCellTable,y
    and OverlayEffectCellTable+1,y
    cmp #$FF
    beq @none                   ; $FFFF ends the table
    lda OverlayEffectCellTable,y
    cmp 2,s
    bne @next
    lda OverlayEffectCellTable+1,y
    cmp 1,s
    beq @found
@next:
    tya
    clc
    adc #$0A
    tay
    bra @row
@found:
    lda OverlayEffectCellTable+2,y
    sta a:OverlayEffectLists
    lda OverlayEffectCellTable+3,y
    sta a:OverlayEffectLists+1
    lda OverlayEffectCellTable+4,y
    sta a:OverlayEffectFadeLists
    lda OverlayEffectCellTable+5,y
    sta a:OverlayEffectFadeLists+1
    lda OverlayEffectCellTable+6,y
    sta a:OverlayEffectShadeLists
    lda OverlayEffectCellTable+7,y
    sta a:OverlayEffectShadeLists+1
    lda OverlayEffectCellTable+8,y
    sta a:OverlayEffectColourLists
    lda OverlayEffectCellTable+9,y
    sta a:OverlayEffectColourLists+1
    phb                         ; the bank of this file (the long entry sets the data bank to it): where the cells' tables are
    pla
    sta a:OverlayEffectListsBank
    sta a:OverlayEffectFadeListsBank
    sta a:OverlayEffectShadeListsBank
    sta a:OverlayEffectColourListsBank
    plx
    pla
    sec
    rts
@none:
                                ; not one of this file's overlays: the cells stay as they are for the other file's routine
    plx
    pla
    clc
    rts
