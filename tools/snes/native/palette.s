; palette.s -- the native routines that load colours: the VCE's colour words become CGRAM words (video.s,
; NativeColour), each RAM write and exit register as the routine's own. Pointers are read as the translated code
; reads them (native.py, Emitter.indirect): below $8000 from bank $40, from $8000 from the ROM bank holding the
; window banks the original maps when it calls the routine (homes.inc, State_<name>).

.p816
.smart -
.include "native.inc"
.include "ram.inc"
.include "homes.inc"

.export Native_LoadPackedPalette, Native_EffectColour0251, Native_EffectFade0251
.export BgColourPut, BgColourGet
.import SprColourPut, SprColourGet
.import NativeColour, E_128B49_8349__6A6C6F74

.segment "GAME"
.a8
.i8

; A = the byte at (zTemp00),y / (zTemp02),y under the frame overlay's banks (MPR4-6 $6C $6F $74); flags from it.
.a8
.i8
Rd00:
    bit z:zTemp01
    bmi :+
    lda (zTemp00),y
    rts
:   phb
    pea State_Frame * $101
    plb
    plb
    lda (zTemp00),y
    plb
    ora #$00
    rts
.a8
.i8
Rd02:
    bit z:zTemp03
    bmi :+
    lda (zTemp02),y
    rts
:   phb
    pea State_Frame * $101
    plb
    plb
    lda (zTemp02),y
    plb
    ora #$00
    rts

; LoadPackedPalette (0251:4BF, called from the list channels' kind 1 in the frame overlay): the colour address,
; a pointer to the blocks, then count+1 blocks of a byte of ninth bits and eight colours' low bytes. Entry: zp $00
; the list, Y its place. Exit: A the block pointer's low byte, Y 9, N 1, Z 0 (the count's last DEC), C from the
; pointer's add; X kept; zTemp02-03 past the last block, zTemp04 shifted out, zTemp05 $FF.
NVceAddr = NativeScratch+40
.a8
.i8
Native_LoadPackedPalette:
    stx a:.loword(NativeScratch+42)
    jsr Rd00
    sta f:NVceAddr
    iny
    jsr Rd00
    sta f:NVceAddr+1
    iny
    jsr Rd00
    sta z:zTemp02
    iny
    jsr Rd00
    sta z:zTemp03
    ldy #$00
    jsr Rd02
    sta z:zTemp05
@block:
    ldy #$01
    jsr Rd02
    sta z:zTemp04
@colour:
    iny
    jsr Rd02
    xba
    lda #$00
    asl z:zTemp04
    rol a
    xba                         ; the colour: low byte, ninth bit in the high
    rep #$30
    .a16
    .i16
    pha
    lda f:NVceAddr
    and #$01FF
    tax
    pla
    jsr NativeColour
    inx
    txa
    sta f:NVceAddr
    sep #$30
    .a8
    .i8
    cpy #$09
    bcc @colour
    clc
    lda z:zTemp02
    adc #$09
    sta z:zTemp02
    bcc :+
    inc z:zTemp03
:   dec z:zTemp05
    bpl @block
    ldx a:.loword(NativeScratch+42)
    rep #$02                    ; Z 0
    sep #$80                    ; N 1: the DEC's ($FF); C the add's, kept
    rts

; X (16-bit) a colour index: A (16-bit) its PC Engine word, read back from CgBuf (the inverse of NativeColour:
; a five-bit v back to three bits is v >> 2). 16-bit A and X; X kept.
.a8
.i8
NativeColourRead:
    .a16
    .i16
    phx
    txa
    and #$0100
    beq @bg
    txa                         ; a sprite colour: from the PC Engine palette's shadow (video.s, NativeColour)
    and #$00FF
    asl a
    tax
    lda f:SprPalShadow,x
    bra @have
@bg:
    txa                         ; a background colour: from the shadow of all sixteen palettes (video.s NativeColour)
    and #$00FF
    asl a
    tax
    lda f:$429000,x             ; BGR555 (video.s BgPalShadow)
@have:
    sta f:NativeScratch+46
    and #$001C                  ; red's top three bits -> GRB bits 3-5
    asl a
    sta f:NativeScratch+48
    lda f:NativeScratch+46
    xba
    lsr a
    lsr a
    lsr a
    lsr a                       ; blue's five bits (10-14) at 0-4 ...
    and #$0007                  ; ... its top three at 0-2: (bits 12-14 >> 12)
    ora f:NativeScratch+48
    sta f:NativeScratch+48
    lda f:NativeScratch+46
    and #$0380                  ; green's top three (bits 7-9) -> GRB 6-8
    lsr a
    ora f:NativeScratch+48
    plx
    rts

; EffectColour0251 (0251:4FF): kind 3 of the palette effects: one colour from the list the slot's script names
; (the overlay's list table, $9406, or for a negative number the table at $8A0D), then the slot given back.
.a8
.i8
Native_EffectColour0251:
    lda a:ScriptSlotScript,x
    bmi @neg
    asl a
    asl a
    adc f:OverlayEffectColourLists + (State_Frame << 16)
    sta z:zTemp00
    lda #$00
    adc f:OverlayEffectColourLists + 1 + (State_Frame << 16)
    sta z:zTemp01
    bra @list
@neg:
    asl a
    asl a
    adc #$0D
    sta z:zTemp00
    lda #$00
    adc #$8A
    sta z:zTemp01
@list:
    ldy #$00
    jsr Rd00
    sta f:NVceAddr
    iny
    jsr Rd00
    sta f:NVceAddr+1
    iny
    jsr Rd00
    sta f:NativeScratch+50
    iny
    jsr Rd00
    sta f:NativeScratch+51
    rep #$30
    .a16
    .i16
    phx
    lda f:NVceAddr
    and #$01FF
    tax
    lda f:NativeScratch+50
    jsr NativeColour
    plx
    sep #$30
    .a8
    .i8
    jmp E_128B49_8349__6A6C6F74      ; ClearEffectSlot1A31

; EffectFade0251 (0251:362): kind 2: every round the slot's timer runs down; then its palettes' sixteen colours
; each lose a step of red, green and blue (the colours read back, stepped in SavedColoursLo as the original
; does, written again); after eight rounds the slot is given back.
EffectFade0251Lists = $89E5
.a8
.i8
Native_EffectFade0251:
    lda a:ScriptSlotTimer,x
    beq @round
    dec a:ScriptSlotTimer,x
    rts
@round:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @go
    jmp E_128B49_8349__6A6C6F74      ; ClearEffectSlot1A31
@go:
    lda a:ScriptSlotScript,x
    asl a
    tay
    bcc @own
    phb
    pea State_Frame * $101
    plb
    plb
    lda a:EffectFade0251Lists,y
    sta z:zTemp00
    lda a:EffectFade0251Lists+1,y
    sta z:zTemp01
    plb
    bra @list
@own:
    lda f:OverlayEffectFadeLists + (State_Frame << 16)
    sta z:zBiosAl
    lda f:OverlayEffectFadeLists + 1 + (State_Frame << 16)
    sta z:zBiosAh
    phb
    bit z:zBiosAh
    bpl :+
    pea State_Frame * $101
    plb
    plb
:   lda (zBiosAl),y
    sta z:zTemp00
    iny
    lda (zBiosAl),y
    sta z:zTemp01
    plb
@list:
    ldy #$00
    jsr Rd00
    sta a:ScriptSlotTimer,x
    iny
@next:
    jsr Rd00
    cmp #$FF
    bne @palette
    rts
@palette:
    sta z:zTemp08
    iny
    jsr Rd00
    sta z:zTemp09
    iny
    ; tai VCE_DATA_LO,SavedColoursLo,$20: the sixteen colours from the colour address, read back (BGR555: the game's
    ; colours in RAM are the SNES's, ANALYSIS-HOTLOOPS.md / the playbook's rulings)
    phy
    rep #$30
    .a16
    .i16
    lda z:zTemp08
    and #$01FF
    tax
    ldy #$0000
:   jsr ColourGet
    sta a:SavedColoursLo,y
    inx
    iny
    iny
    cpy #$0020
    bne :-
    ; each colour a level darker on each channel (the original's: a three-bit level less one, not below 0; here the
    ; five-bit value of the level below, Down5, the cart's level mapping)
    ldy #$0000
@colour:
    lda a:SavedColoursLo,y
    and #$001F
    tax
    lda f:Down5,x
    and #$00FF
    sta f:NativeScratch+52
    lda a:SavedColoursLo,y
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$001F
    tax
    lda f:Down5,x
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    ora f:NativeScratch+52
    sta f:NativeScratch+52
    lda a:SavedColoursLo,y
    xba
    lsr a
    lsr a
    and #$001F
    tax
    lda f:Down5,x
    and #$00FF
    xba
    asl a
    asl a
    ora f:NativeScratch+52
    sta a:SavedColoursLo,y
    iny
    iny
    cpy #$0020
    bcc @colour
    ; tia SavedColoursLo,VCE_DATA_LO,$20: written again from the colour address
    lda z:zTemp08
    and #$01FF
    tax
    ldy #$0000
:   lda a:SavedColoursLo,y
    jsr ColourPut
    inx
    iny
    iny
    cpy #$0020
    bne :-
    sep #$30
    .a8
    .i8
    ply
    jmp @next

; ---- the background's colours, BGR555 (step 4: colours in game RAM and CGRAM in the SNES's form)
BgPalShadow = $429000           ; 16 x 32: the game's sixteen background palettes, BGR555

; BgColourPut: X (16-bit) a background colour index ($00-$FF: palette x 16 + colour), A (16-bit) the colour, BGR555:
; into the shadow of all sixteen palettes, and palettes 0-7 into CgBuf, the palette's VCgDirty bit set only when the
; colour changes (ANALYSIS-STAGE0.md 3.13). Stage 0's BAT uses palettes 0-2 and the stage loads all sixteen (8-10 as
; zeros): 8-15 are not shown. 16-bit A and X; A and X kept.
.a8
.i8
BgColourPut:
    .a16
    .i16
    pha
    phx
    txa
    asl a
    tax
    lda 3,s
    sta f:BgPalShadow,x
    cpx #$0100                  ; palettes 8-15: the shadow alone
    bcs @out
    cmp f:CgBuf,x
    beq @out                    ; the same colour: its palette not marked
    sta f:CgBuf,x
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; the palette (0-7)
    tax
    sep #$20
    .a8
    lda f:PalBit,x
    ora f:VCgDirty
    sta f:VCgDirty
    rep #$20
    .a16
@out:
    plx
    pla
    rts

; BgColourGet: X (16-bit) a background colour index: A (16-bit) the colour, BGR555. X kept.
.a8
.i8
BgColourGet:
    .a16
    .i16
    phx
    txa
    and #$00FF
    asl a
    tax
    lda f:BgPalShadow,x
    plx
    rts

PalBit:
    .byte $01, $02, $04, $08, $10, $20, $40, $80

; ColourGet / ColourPut: X (16-bit) a colour index ($00-$FF the background's, $100-$1FF the sprites'), A (16-bit) the
; colour, BGR555: the background's here, the sprites' through video.s SprColourGet / SprColourPut (the sprite session's).
.a8
.i8
ColourGet:
    .a16
    .i16
    cpx #$0100
    bcs :+
    jmp BgColourGet
:   jmp SprColourGet
ColourPut:
    .a16
    .i16
    cpx #$0100
    bcs :+
    jmp BgColourPut
:   jmp SprColourPut

; Down5: a five-bit channel's level one lower: the levels are the cart's 3-to-5-bit values (0, 4, 9, 13, 18, 22, 27,
; 31: v x 4 + v / 2); a value's level is its value / 4.
Down5:
    .byte $00, $00, $00, $00, $00, $00, $00, $00, $04, $04, $04, $04, $09, $09, $09, $09
    .byte $0D, $0D, $0D, $0D, $12, $12, $12, $12, $16, $16, $16, $16, $1B, $1B, $1B, $1B
