; The palette effect slots of the video overlays 00C5, 0111, 14E1, 1531, 1551 (the second half of asm/rondo/menu/effect_slots_census.s converted for the SA-1; the first half is effect_slots_census.s, whose data fills a bank).
; Conventions: snes/game/CONVENTIONS.md. The palette effect slots (ScriptSlot*) and the colour chip: the chip's ports, its block
; moves and the bank mapping are hardware and are CALLs to the names in snes/game/hw/effect_slots_census.txt.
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

.export VecRunListChannels00C5, VecEffectStep00C5, RunListChannels00C5, EffectStep00C5
.export EffectDispatch00C5, EffectList00C5, ClearEffectSlot00C5, EffectFade00C5
.export EffectShade00C5, EffectColour00C5, EffectVceSave00C5, EffectVceRestore00C5
.export EffectFlash00C5, EffectFlashEnd00C5, RunListChannels0111
.export ClearEffectSlot0111, EffectShade0111, EffectColour0111, EffectVceSave0111
.export EffectVceRestore0111, EffectFlash0111, EffectFlashEnd0111
.export EffectStep14E1, EffectDispatch14E1, EffectList14E1, ClearEffectSlot14E1
.export EffectFade14E1, EffectShade14E1, EffectColour14E1, EffectFlash14E1
.export EffectFlashEnd14E1, EffectStep1531, EffectDispatch1531, EffectList1531
.export EffectFade1531, EffectShade1531, EffectColour1531, EffectFlash1531
.export EffectColour1551, VecEffectStep14E1, VecEffectStep1531, SetOverlayEffectCellsB

.segment "CODE"
.a8
.i8

; @original VecRunListChannels00C5 6C:8000
; WHAT IT DOES: Goes to the overlay's routine at $8009.
; HOW: One jump.
; WAITS: no.
; Entry, exit: as the routine it goes to.
VecRunListChannels00C5:
.a8
.i8
    jmp RunListChannels00C5

; @original VecEffectStep00C5 6C:8003
; WHAT IT DOES: Goes to the overlay's routine at $8360.
; HOW: One jump.
; WAITS: no.
; Entry, exit: as the routine it goes to.
VecEffectStep00C5:
.a8
.i8
    jmp EffectStep00C5

; @original RunListChannels00C5 6C:8009
; WHAT IT DOES: Runs every list channel that has a kind, from channel 7 down to 0.
; HOW: A loop with PHX, BSR to RunListChannel at $8018 and PLX.
; WAITS: no.
; Entry: nothing. Exit: X $FF, N set, Z clear; A the last kind read or what the last channel left; Y, C, V as the last channel left them.
RunListChannels00C5:
.a8
.i8
    ldx #$07
@t800B:
    lda a:ListChannelKind,x
    beq @t8014
    phx
    CALL RunListChannel00C5
    plx
@t8014:
    dex
    bpl @t800B
    rts

; @original EffectStep00C5 6C:8360
; WHAT IT DOES: As EffectStep1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectStep1A31.
EffectStep00C5:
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
    bne EffectDispatch00C5
    rts
@at2:
    ldx #$03
    jmp EffectFlash00C5
@at0:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at2
    ldx #$0B
@at4:
    lda a:ScriptSlotKind,x
    beq @at3
    stx <zRichterObject
    jsr EffectDispatch00C5
    ldx <zRichterObject
@at3:
    dex
    bpl @at4
    rts

; @original EffectDispatch00C5 6C:838C
; WHAT IT DOES: As EffectDispatch1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectDispatch1A31.
EffectDispatch00C5:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes00C5,y
    sta <zTemp00
    lda a:EffectTypes00C5+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes00C5:
    .addr EffectList00C5, EffectFade00C5, EffectShade00C5, EffectColour00C5, EffectFlash00C5, EffectVceSave00C5, EffectVceRestore00C5

; @original EffectList00C5 6C:83AA
; WHAT IT DOES: As EffectList1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; WAITS: no.
; Entry, exit: as EffectList1A31.
EffectList00C5:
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
    lda a:EffectLists00C5,y
    sta <zTemp00
    lda a:EffectLists00C5+1,y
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
    bra EffectList00C5
@at3:
    inc a:ScriptSlotField24,x
    stz a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4

; @original ClearEffectSlot00C5 6C:840A
; WHAT IT DOES: As ClearEffectSlot1A31, whose bytes these are.
; HOW: Eight STZ of the slot's columns.
; WAITS: no.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
ClearEffectSlot00C5:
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

; @original EffectFade00C5 6C:8423
; WHAT IT DOES: As EffectFade1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectFade1A31.
EffectFade00C5:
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
    jmp ClearEffectSlot00C5
@at1:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    lda a:EffectFadeLists00C5,y
    sta <zTemp00
    lda a:EffectFadeLists00C5+1,y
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

; @original EffectShade00C5 6C:84CC
; WHAT IT DOES: As EffectShade1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectShade1A31.
EffectShade00C5:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @t84D5
    dec a:ScriptSlotTimer,x
    rts
@t84D5:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at0
    jmp ClearEffectSlot00C5
@at0:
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
@t850E:
    lda (<zTemp00),y
    cmp #$FF
    bne @at1
    rts
@at1:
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
    bne @at6
    inc <zTemp03
@at6:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @t850E

; @original EffectColour00C5 6C:85C0
; WHAT IT DOES: As EffectColour1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectColour1A31.
EffectColour00C5:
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
    adc #<EffectLists00C5              ; the original's #$84: the low byte of the table at $8A84
    sta <zTemp00
    lda #$00
    adc #>EffectLists00C5              ; the original's #$8A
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
    jmp ClearEffectSlot00C5

; @original EffectVceSave00C5 6C:85FA
; WHAT IT DOES: As EffectVceSave1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectVceSave1A31.
EffectVceSave00C5:
.a8
.i8
    CALL ColourSaveAll
    rts

; @original EffectVceRestore00C5 6C:8604
; WHAT IT DOES: As EffectVceRestore1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectVceRestore1A31.
EffectVceRestore00C5:
.a8
.i8
    CALL ColourRestoreAll
    rts

; @original EffectFlash00C5 6C:8621
; WHAT IT DOES: As EffectFlash1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectFlash1A31.
EffectFlash00C5:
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
    jmp EffectFlashEnd00C5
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
    lda a:FlashColours00C5,y
    sta <zTemp02
    lda a:FlashColours00C5+1,y
    sta <zTemp03
    ldy #$00
@at4:
    lda a:FlashPalettes00C5,y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08
    iny
    lda a:FlashPalettes00C5,y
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

; @original EffectFlashEnd00C5 6C:86AC
; WHAT IT DOES: As EffectFlashEnd1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectFlashEnd1A31.
EffectFlashEnd00C5:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot00C5

; @original RunListChannels0111 6C:8009
; WHAT IT DOES: Runs every list channel that has a kind, from channel 7 down to 0. The same bytes as 00C5:009.
; HOW: A loop with PHX, BSR to RunListChannel at $8018 and PLX.
; WAITS: no.
; Entry: nothing. Exit: X $FF, N set, Z clear; A the last kind read or what the last channel left; Y, C, V as the last channel left them.
RunListChannels0111:
.a8
.i8
    ldx #$07
@t800B:
    lda a:ListChannelKind,x
    beq @t8014
    phx
    CALL RunListChannel0111
    plx
@t8014:
    dex
    bpl @t800B
    rts
; ClearEffectSlot0111: the original jumps to EndingEffectList+96 (the slot-giving-back block of the ending overlay's
; EndingEffectList, 8 STZ and RTS, the same bytes as ClearEffectSlot0441); it is written here, in this file.
ClearEffectSlot0111:
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts

; @original EffectShade0111 6C:841A
; WHAT IT DOES: As EffectShade1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectShade1A31.
EffectShade0111:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @t8423
    dec a:ScriptSlotTimer,x
    rts
@t8423:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at0
    jmp ClearEffectSlot0111
@at0:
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
@at8:
    lda (<zTemp00),y
    cmp #$FF
    bne @at1
    rts
@at1:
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
    bne @at7
    inc <zTemp03
@at7:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at8

; @original EffectColour0111 6C:850E
; WHAT IT DOES: As EffectColour1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectColour1A31.
EffectColour0111:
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
    adc #<EffectColourLists0111              ; the original's #$D2: the low byte of the table at $89D2
    sta <zTemp00
    lda #$00
    adc #>EffectColourLists0111              ; the original's #$89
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
    jmp ClearEffectSlot0111

; @original EffectVceSave0111 6C:8548
; WHAT IT DOES: As EffectVceSave1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectVceSave1A31.
EffectVceSave0111:
.a8
.i8
    CALL ColourSaveAll
    rts

; @original EffectVceRestore0111 6C:8552
; WHAT IT DOES: As EffectVceRestore1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectVceRestore1A31.
EffectVceRestore0111:
.a8
.i8
    CALL ColourRestoreAll
    rts

; @original EffectFlash0111 6C:856F
; WHAT IT DOES: As EffectFlash1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectFlash1A31.
EffectFlash0111:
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
    jmp EffectFlashEnd0111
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
    lda a:FlashColours0111,y
    sta <zTemp02
    lda a:FlashColours0111+1,y
    sta <zTemp03
    ldy #$00
@t85C4:
    lda a:FlashPalettes0111,y
    cmp #$FF
    bne @at2
    rts
@at2:
    sta <zTemp08
    iny
    lda a:FlashPalettes0111,y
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
    jmp @t85C4

; @original EffectFlashEnd0111 6C:85FA
; WHAT IT DOES: As EffectFlashEnd1A31, whose instructions these are with this overlay's table addresses.
; HOW: The shared body with this overlay's layout.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as EffectFlashEnd1A31.
EffectFlashEnd0111:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot0111

; @original EffectStep14E1 6C:8260
; WHAT IT DOES: One frame of the palette effects of the list program at sector 14E1, which has 8 slots: while
; zPaused is not zero only slots 2 and 3 are run; otherwise slot 3 alone when it holds kind 5, else every slot from
; 7 down to 0 that has a kind.
; HOW: EffectStep's body with this program's shape and tables.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectStep14E1:
.a8
.i8
    lda <zPaused
    beq @at2
    ldx #$02
    jsr @at0
    ldx #$03
@at0:
    lda a:ScriptSlotKind,x
    bne EffectDispatch14E1
    rts
@at1:
    ldx #$03
    jmp EffectFlash14E1
@at2:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at1
    ldx #$07
@at3:
    lda a:ScriptSlotKind,x
    beq @at4
    stx <zRichterObject
    jsr EffectDispatch14E1
    ldx <zRichterObject
@at4:
    dex
    bpl @at3
    rts

; @original EffectDispatch14E1 6C:828D
; WHAT IT DOES: Jumps to the handler of the effect kind in A (1 to 5) for the slot in X, in the list program at
; sector 14E1.
; HOW: The kind less one, doubled, indexes the program's table of handlers; JMP through zTemp00.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectDispatch14E1:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes14E1,y
    sta <zTemp00
    lda a:EffectTypes14E1+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes14E1:
    .addr EffectList14E1, EffectFade14E1, EffectShade14E1, EffectColour14E1, EffectFlash14E1

; @original EffectList14E1 6C:82A7
; WHAT IT DOES: Effect kind 1 of the list program at sector 14E1: plays a list of packed palettes, one each time its
; timer runs out, for the rounds the list names.
; HOW: The list kind's body with this program's shape, tables and loader.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectList14E1:
.a8
.i8
    lda a:ScriptSlotKind+32,x
    beq @at0
    dec a:ScriptSlotKind+32,x
    rts
@at0:
    lda a:ScriptSlotKind+8,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists14E1,y
    sta <zTemp00
    lda a:EffectLists14E1+1,y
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
    sta a:ScriptSlotKind+32,x
@at3:
    lda a:ScriptSlotKind+16,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at4
    CALL LoadPackedPalette14E1
    inc a:ScriptSlotKind+16,x
    bra EffectList14E1
@at4:
    inc a:ScriptSlotKind+24,x
    stz a:ScriptSlotKind+16,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at3
    and #$7F
    cmp a:ScriptSlotKind+24,x
    bcs @at3
; ClearEffectSlot14E1 ($8307): the original's EffectList falls into it; no listing names the routine. Its bytes are
; the slot-clearing block of the same list program (ClearEffectSlot1531: the eight columns, 8 bytes apart).
ClearEffectSlot14E1:
    stz ScriptSlotKind,x
    stz ScriptSlotKind+8,x
    stz ScriptSlotKind+16,x
    stz ScriptSlotKind+24,x
    stz ScriptSlotKind+32,x
    stz ScriptSlotKind+40,x
    stz ScriptSlotKind+48,x
    stz ScriptSlotKind+56,x
    rts

; @original EffectFade14E1 6C:8320
; WHAT IT DOES: Effect kind 2 of the list program at sector 14E1: darkens the list's palettes by one step in each
; component, up to eight rounds. A list number's top bit is shifted out: every list comes through the pointer at
; $9402.
; HOW: The fade kind's body with this program's shape.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectFade14E1:
.a8
.i8
    lda a:ScriptSlotKind+32,x
    beq @at0
    dec a:ScriptSlotKind+32,x
    rts
@at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot14E1
@at1:
    lda a:ScriptSlotKind+8,x
    asl a
    tay
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotKind+32,x
    iny
@at2:
    lda (<zTemp00),y
    cmp #$FF
    bne @at3
    rts
@at3:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadSlotPalette  ; the palette's 16 colours, SNES words, into the slot buffer ScriptSlotKind+64
    CALL ColourFadeSlotBuffer   ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWriteSlotPalette
    jmp @at2

; @original EffectShade14E1 6C:83BB
; WHAT IT DOES: Effect kind 3 of the list program at sector 14E1: writes the list's palettes with each component
; taken down by what zTemp08, zTemp09 and zTemp0A hold. This build does not set them.
; HOW: The shade kind's body with this program's shape, which has no step setup.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectShade14E1:
.a8
.i8
    lda a:ScriptSlotKind+32,x
    beq @at0
    dec a:ScriptSlotKind+32,x
    rts
@at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$08
    bcc @at1
    jmp ClearEffectSlot14E1
@at1:
    lda a:ScriptSlotKind+8,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotKind+32,x
    iny
@at2:
    lda (<zTemp00),y
    cmp #$FF
    bne @at3
    rts
@at3:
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
    bne @at4
    inc <zTemp03
@at4:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at2

; @original EffectColour14E1 6C:84A2
; WHAT IT DOES: Effect kind 4 of the list program at sector 14E1: writes one colour from a table of four bytes and
; gives the slot back.
; HOW: The colour kind's body with this program's shape and table.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectColour14E1:
.a8
.i8
    lda a:ScriptSlotKind+8,x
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
    adc #<EffectColourLists14E1              ; the original's #$63: the low byte of the table at $8963
    sta <zTemp00
    lda #$00
    adc #>EffectColourLists14E1              ; the original's #$89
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
    jmp ClearEffectSlot14E1

; @original EffectFlash14E1 6C:84DC
; WHAT IT DOES: Effect kind 5 of the list program at sector 14E1: saves the VCE's colours the first round, writes
; one colour over the listed palettes each round, and ends after the sixteenth.
; HOW: The flash kind's body with this program's shape and tables.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectFlash14E1:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotKind+24,x
    bne @at0
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$10
    bcc @at1
    jmp EffectFlashEnd14E1
@at1:
    lda a:ScriptSlotKind+8,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotKind+24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours14E1,y
    sta <zTemp02
    lda a:FlashColours14E1+1,y
    sta <zTemp03
    ldy #$00
@at2:
    lda a:FlashPalettes14E1,y
    cmp #$FF
    bne @at3
    rts
@at3:
    sta <zTemp08
    iny
    lda a:FlashPalettes14E1,y
    sta <zTemp09
    iny
    ldx #$00
@at4:
    lda <zTemp02
    sta a:ScriptSlotKind+64,x
    lda <zTemp03
    sta a:ScriptSlotKind+65,x
    inx
    inx
    cpx #$20
    bcc @at4
    CALL ColourWriteSlotPalette
    jmp @at2

; @original EffectFlashEnd14E1 6C:8567
; WHAT IT DOES: The end of kind 5 in the list program at sector 14E1: clears zFadeActive, writes the saved colours
; back and empties the slot.
; HOW: The flash kind's end with this program's shape and buffers.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry: X the slot, Y kept. Exit: A $80, N set, Z clear; X, Y, C and V kept.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectFlashEnd14E1:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground
    CALL ColourRestoreSprites
    jmp ClearEffectSlot14E1

; @original EffectStep1531 6C:8255
; WHAT IT DOES: One frame of the palette effects of the list program at sector 1531, which has 8 slots: while
; zPaused is not zero only slots 2 and 3 are run; otherwise slot 3 alone when it holds kind 5, else every slot from
; 7 down to 0 that has a kind.
; HOW: EffectStep's body with this program's shape and tables.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectStep1531:
.a8
.i8
    lda <zPaused
    beq @at2
    ldx #$02
    jsr @at0
    ldx #$03
@at0:
    lda a:ScriptSlotKind,x
    bne EffectDispatch1531
    rts
@at1:
    ldx #$03
    jmp EffectFlash1531
@at2:
    lda a:ScriptSlotKind+3
    cmp #$05
    beq @at1
    ldx #$07
@at3:
    lda a:ScriptSlotKind,x
    beq @at4
    stx <zRichterObject
    jsr EffectDispatch1531
    ldx <zRichterObject
@at4:
    dex
    bpl @at3
    rts

; @original EffectDispatch1531 6C:8282
; WHAT IT DOES: Jumps to the handler of the effect kind in A (1 to 5) for the slot in X, in the list program at
; sector 1531.
; HOW: The kind less one, doubled, indexes the program's table of handlers; JMP through zTemp00.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectDispatch1531:
.a8
.i8
    dec a
    asl a
    tay
    lda a:EffectTypes1531,y
    sta <zTemp00
    lda a:EffectTypes1531+1,y
    sta <zTemp01
    jmp (ZeroPage)
; The handlers by kind: the original's table of the overlay, one routine address a kind, kind 1 first (the disc has no copy of it).
EffectTypes1531:
    .addr EffectList1531, EffectFade1531, EffectShade1531, EffectColour1531, EffectFlash1531

; @original EffectList1531 6C:829C
; WHAT IT DOES: Effect kind 1 of the list program at sector 1531: plays a list of packed palettes, one each time its
; timer runs out, for the rounds the list names.
; HOW: The list kind's body with this program's shape, tables and loader.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectList1531:
.a8
.i8
    lda a:ScriptSlotKind+32,x
    beq @at0
    dec a:ScriptSlotKind+32,x
    rts
@at0:
    lda a:ScriptSlotKind+8,x
    bpl @at1
    asl a
    tay
    lda a:EffectLists1531,y
    sta <zTemp00
    lda a:EffectLists1531+1,y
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
    sta a:ScriptSlotKind+32,x
@at3:
    lda a:ScriptSlotKind+16,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at4
    CALL LoadPackedPalette1531
    inc a:ScriptSlotKind+16,x
    bra EffectList1531
@at4:
    inc a:ScriptSlotKind+24,x
    stz a:ScriptSlotKind+16,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at3
    and #$7F
    cmp a:ScriptSlotKind+24,x
    bcs @at3
    JUMP ClearEffectSlot1531    ; the original falls through into it, at $82FC

; @original EffectFade1531 6C:8315
; WHAT IT DOES: Effect kind 2 of the list program at sector 1531: darkens the list's palettes by one step in each
; component, up to eight rounds. A list number's top bit is shifted out: every list comes through the pointer at
; $9402.
; HOW: The fade kind's body with this program's shape.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectFade1531:
.a8
.i8
    lda a:ScriptSlotKind+32,x
    beq @at0
    dec a:ScriptSlotKind+32,x
    rts
@at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1531
@at1:
    lda a:ScriptSlotKind+8,x
    asl a
    tay
    lda a:OverlayEffectFadeLists
    sta <zBiosAl
    lda a:OverlayEffectFadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectFadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotKind+32,x
    iny
@at2:
    lda (<zTemp00),y
    cmp #$FF
    bne @at3
    rts
@at3:
    sta <zTemp08
    iny
    lda (<zTemp00),y
    sta <zTemp09
    iny
    CALL ColourReadSlotPalette  ; the palette's 16 colours, SNES words, into the slot buffer ScriptSlotKind+64
    CALL ColourFadeSlotBuffer   ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWriteSlotPalette
    jmp @at2

; @original EffectShade1531 6C:83B0
; WHAT IT DOES: Effect kind 3 of the list program at sector 1531: writes the list's palettes with each component
; taken down by what zTemp08, zTemp09 and zTemp0A hold. This build does not set them.
; HOW: The shade kind's body with this program's shape, which has no step setup.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectShade1531:
.a8
.i8
    lda a:ScriptSlotKind+32,x
    beq @at0
    dec a:ScriptSlotKind+32,x
    rts
@at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$08
    bcc @at1
    JUMP ClearEffectSlot1531
@at1:
    lda a:ScriptSlotKind+8,x
    asl a
    tay
    lda a:OverlayEffectShadeLists
    sta <zBiosAl
    lda a:OverlayEffectShadeLists+1
    sta <zBiosAh
    CELL_WORD_IZY zBiosAl, OverlayEffectShadeListsBank, zTemp00, zTemp01
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotKind+32,x
    iny
@at2:
    lda (<zTemp00),y
    cmp #$FF
    bne @at3
    rts
@at3:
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
    bne @at4
    inc <zTemp03
@at4:
    CALL ColourShadeBlock       ; every colour of the block: zTemp06 levels off each channel, at the colours' numbers (bg_pal_core.s)
    ldy <zHitSlot
    jmp @at2

; @original EffectColour1531 6C:8497
; WHAT IT DOES: Effect kind 4 of the list program at sector 1531: writes one colour from a table of four bytes and
; gives the slot back.
; HOW: The colour kind's body with this program's shape and table.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectColour1531:
.a8
.i8
    lda a:ScriptSlotKind+8,x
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
    adc #<EffectColourLists1531              ; the original's #$4A: the low byte of the table at $894A
    sta <zTemp00
    lda #$00
    adc #>EffectColourLists1531              ; the original's #$89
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
    JUMP ClearEffectSlot1531

; @original EffectFlash1531 6C:84D1
; WHAT IT DOES: Effect kind 5 of the list program at sector 1531: saves the VCE's colours the first round, writes
; one colour over the listed palettes each round, and ends after the sixteenth.
; HOW: The flash kind's body with this program's shape and tables.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectFlash1531:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotKind+24,x
    bne @at0
    CALL ColourSaveBackground
    CALL ColourSaveSprites
@at0:
    inc a:ScriptSlotKind+24,x
    lda a:ScriptSlotKind+24,x
    cmp #$10
    bcc @at1
    JUMP EffectRestoreColours1531
@at1:
    lda a:ScriptSlotKind+8,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotKind+24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda a:FlashColours1531,y
    sta <zTemp02
    lda a:FlashColours1531+1,y
    sta <zTemp03
    ldy #$00
@at2:
    lda a:FlashPalettes1531,y
    cmp #$FF
    bne @at3
    rts
@at3:
    sta <zTemp08
    iny
    lda a:FlashPalettes1531,y
    sta <zTemp09
    iny
    ldx #$00
@at4:
    lda <zTemp02
    sta a:ScriptSlotKind+64,x
    lda <zTemp03
    sta a:ScriptSlotKind+65,x
    inx
    inx
    cpx #$20
    bcc @at4
    CALL ColourWriteSlotPalette
    jmp @at2

; @original EffectColour1551 6C:84A2
; WHAT IT DOES: Effect kind 4 of the list program at sector 1551: writes one colour from a table of four bytes and
; gives the slot back.
; HOW: The colour kind's body with this program's shape and table.
; HOW (port): the colour chip's ports and block moves are native SNES colour routines of bg_pal (CALL Colour*, bg_pal_core.s: every colour an SNES word, no chip port or latch); A, X, Y and the flags are kept as the original's instruction keeps them.
; WAITS: no.
; Entry, exit: as the same routine of version 1A31.
; Nothing the game does loads this program, so nothing is known to reach it.
EffectColour1551:
.a8
.i8
    lda a:ScriptSlotKind+8,x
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
    adc #<EffectColourLists1551              ; the original's #$5D: the low byte of the table at $895D
    sta <zTemp00
    lda #$00
    adc #>EffectColourLists1551              ; the original's #$89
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
    jmp ClearEffectSlot14E1

; @original VecEffectStep14E1 6C:8003
; WHAT IT DOES: The program's entry at $8003: goes to EffectStep14E1. The programs at 1551 and 1781 hold the same table. Nothing found calls it.
; HOW: One jump, no frame of its own.
; WAITS: no.
; Entry, exit: as EffectStep14E1.
VecEffectStep14E1:
.a8
.i8
    jmp EffectStep14E1

; @original VecEffectStep1531 6C:8003
; WHAT IT DOES: The program's entry at $8003: goes to EffectStep1531. Nothing found calls it.
; HOW: One jump, no frame of its own.
; WAITS: no.
; Entry, exit: as EffectStep1531.
VecEffectStep1531:
.a8
.i8
    jmp EffectStep1531

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; effect/list overlays: negative-number list tables, fade lists, flash colours and palettes (disc sectors, bank $6C at $8000)
; @disc load raw 00C5 6C 8
; @disc bytes EffectLists00C5 6C:8A84 32
; @disc bytes EffectFadeData00C5 6C:9462 187
; @disc ptrs EffectFadeLists00C5 6C:9444 15
; @disc bytes FlashColours00C5 6C:86D3 128 fmt=k
; @disc bytes FlashPalettes00C5 6C:8753 50
; @disc load raw 0111 6C 8
; @disc bytes EffectColourLists0111 6C:89D2 16 fmt=bbk
; @disc bytes FlashColours0111 6C:8621 128 fmt=k
; @disc bytes FlashPalettes0111 6C:86A1 50
; @disc load raw 14E1 6C 8
; @disc ptrs EffectLists14E1 6C:893D 19
; @disc bytes EffectColourLists14E1 6C:8963 146 pal=1
; @disc bytes FlashColours14E1 6C:858E 128 fmt=k
; @disc bytes FlashPalettes14E1 6C:860E 48
; @disc load raw 1531 6C 8
; @disc ptrs EffectLists1531 6C:8932 12
; @disc bytes EffectListData1531 6C:8952 93 pal=1
; @disc bytes EffectColourLists1531 6C:894A 8 fmt=bbk
; @disc bytes FlashColours1531 6C:8583 128 fmt=k
; @disc bytes FlashPalettes1531 6C:8603 48
; @disc load raw 1551 6C 8
; @disc bytes EffectColourLists1551 6C:895D 16 fmt=bbk

; Not a routine of the original: the load of the video overlay at bank $6C set the words at $9400-$9406 of its header.
; WHAT IT DOES: Sets the four header cells the palette effect programs read, from the overlay that has just been loaded: OverlayEffectLists, OverlayEffectFadeLists,
; OverlayEffectShadeLists, OverlayEffectColourLists, each the native address of the overlay's table in this file's bank, and their bank bytes (this file's bank).
; Carry set: the overlay is one of this file's (00C5 0111 14E1 1531 1551) and the cells are set. A sector not in this file: the cells are cleared (the overlay's header on the disc holds no pointers), carry clear.
; HOW: OverlayEffectCellTable is made by tools/snes/logic/overlaycells.py from the header of every overlay's sector (`; @cells effects 00C5 0111 14E1 1531 1551`): a row is the sector (2 bytes) and the
; four native table addresses; $FFFF ends. Called by OverlaySync (kernel_sa1_frame.s) after every scene load that reads a video overlay.
; Entry: A the overlay's disc sector low byte, X its high byte. Exit: A and X kept, Y changed, C set when the cells were set.
; @cells effects 00C5 0111 14E1 1531 1551
SetOverlayEffectCellsB:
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
    stz a:OverlayEffectLists                      ; no overlay of either file has pointers in its header: the cells are cleared
    stz a:OverlayEffectLists+1
    stz a:OverlayEffectFadeLists
    stz a:OverlayEffectFadeLists+1
    stz a:OverlayEffectShadeLists
    stz a:OverlayEffectShadeLists+1
    stz a:OverlayEffectColourLists
    stz a:OverlayEffectColourLists+1
    phb
    pla
    sta a:OverlayEffectListsBank
    sta a:OverlayEffectFadeListsBank
    sta a:OverlayEffectShadeListsBank
    sta a:OverlayEffectColourListsBank
    plx
    pla
    clc
    rts
