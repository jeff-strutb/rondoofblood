; The in-game HUD on BG2 (docs/rondo/SNES_PLAN.md 8.1, 17): what the original draws as sprites over pattern memory is here a 32 x 32 map of
; 48 cells in front of the sprites, high priority. The tiles, map and palette are built from the disc by tools/snes/engine/hud_build.py
; (hud_data.inc: base tiles, map, palette, and the pixel patches of every digit place x value and every health bar level). A change of the
; game's state is a patch laid over the shadow tile in ENG_HUD, and the changed tiles go to VRAM through queue 0 (92 budget units a tile).
; Shadow: ENG_HUD + tile * 32 (tile 0 blank, tile = cell + 1); ENG_HUD + $0700 one dirty byte per tile; ENG_HUD + $0800 the variables.
; SA-1 code, CONVENTIONS entry/exit (D $3000, M = X = 1). The HUD's profile bases: GENERAL tiles $4000 map $5000; STAGE0 tiles $2000 map $3000.

.p816
.include "engine.inc"
.include "state.inc"

.export HudInit, HudFrame, HudSetDigit, HudBarTo

HUD_SHADOW  = ENG_HUD
HUD_DIRTY   = ENG_HUD + $0700
HUD_BAR     = ENG_HUD + $0800       ; byte  the health bar level shown
HUD_READY   = ENG_HUD + $0801       ; byte  HudInit has run
HUD_TMP     = ENG_HUD + $0810       ; 16 bytes
HUD_PLACES  = 10
HUD_MAXLEVEL = 92

.segment "CODE"
.a8
.i8

; WHAT IT DOES: Lays the patch list at Y (in this file's bank) over the shadow tiles and marks those tiles dirty.
; Entry: Y the list: a count byte, then per patch 7 bytes: cell, row, mask, planes 0-3. M = 8, X = 16. Exit: Y past the list.
HudApply:
.a8
.i16
    lda a:0,y
    bne @some
    rts
@some:
    sta f:HUD_TMP
    iny
@next:
    rep #$20
.a16
    lda a:0,y                   ; cell | row << 8
    sta f:HUD_TMP+2
    and #$00FF
    inc a                       ; tile = cell + 1
    sta f:HUD_TMP+4
    tax
    sep #$20
.a8
    lda #$01
    sta f:HUD_DIRTY,x
    rep #$20
.a16
    lda f:HUD_TMP+4
    asl a
    asl a
    asl a
    asl a
    asl a                       ; tile * 32
    sta f:HUD_TMP+4
    lda f:HUD_TMP+2
    xba
    and #$00FF
    asl a                       ; row * 2
    clc
    adc f:HUD_TMP+4
    tax
    sep #$20
.a8
    lda a:2,y
    eor #$FF
    sta f:HUD_TMP+6             ; the pixels left alone
    lda f:HUD_SHADOW,x
    and f:HUD_TMP+6
    ora a:3,y
    sta f:HUD_SHADOW,x
    lda f:HUD_SHADOW+1,x
    and f:HUD_TMP+6
    ora a:4,y
    sta f:HUD_SHADOW+1,x
    lda f:HUD_SHADOW+16,x
    and f:HUD_TMP+6
    ora a:5,y
    sta f:HUD_SHADOW+16,x
    lda f:HUD_SHADOW+17,x
    and f:HUD_TMP+6
    ora a:6,y
    sta f:HUD_SHADOW+17,x
    iny
    iny
    iny
    iny
    iny
    iny
    iny
    lda f:HUD_TMP
    dec a
    sta f:HUD_TMP
    beq @end
    brl @next
@end:
    rts

; WHAT IT DOES: Shows digit A (0-15) at place X (0-9) of the HUD's numbers (the original's steps: stock 0-1, score 1-6, score to add 3-6,
; hearts 8-9). Exit: A, X, Y changed.
HudSetDigit:
.a8
.i8
    cpx #HUD_PLACES
    bcc @ok
    rts
@ok:
    and #$0F
    sta f:HUD_TMP+8
    txa
    asl a
    asl a
    asl a
    asl a
    ora f:HUD_TMP+8
    rep #$30
.a16
.i16
    and #$00FF
    asl a
    tax
    lda a:HudDigitPtr,x
    tay
    sep #$20
.a8
    jsr HudApply
    sep #$10
.i8
    rts

; WHAT IT DOES: Sets the health bar to level A (0-92), a level at a time. Exit: A, X, Y changed.
HudBarTo:
.a8
.i8
    cmp #HUD_MAXLEVEL + 1
    bcc @c
    lda #HUD_MAXLEVEL
@c:
    sta f:HUD_TMP+9
    rep #$10
.i16
@loop:
    lda f:HUD_BAR
    cmp f:HUD_TMP+9
    beq @done
    bcs @down
    inc a                       ; up: level shown + 1 is set
    sta f:HUD_BAR
    rep #$20
.a16
    and #$00FF
    asl a
    tax
    lda a:HudBarSetPtr,x
    tay
    sep #$20
.a8
    jsr HudApply
    bra @loop
@down:
    rep #$20
.a16
    and #$00FF
    asl a
    tax
    lda a:HudBarClearPtr,x
    tay
    sep #$20
.a8
    jsr HudApply
    lda f:HUD_BAR
    dec a
    sta f:HUD_BAR
    bra @loop
@done:
    sep #$10
.i8
    rts

; The VRAM word address of the HUD's tiles for the profile in use, in HUD_TMP+10 (word) and of its map in HUD_TMP+12.
HudBases:
.a8
.i8
    rep #$20
.a16
    lda #$4000
    sta f:HUD_TMP+10
    lda #$5000
    sta f:HUD_TMP+12
    lda f:EngSceneKind
    and #$00FF
    cmp #ENG_PROFILE_STAGE0
    bne @g
    lda #$2000
    sta f:HUD_TMP+10
    lda #$3000
    sta f:HUD_TMP+12
@g:
    sep #$20
.a8
    rts

; Sends every dirty tile; a refused one stays dirty for the next blank.
HudFlush:
.a8
.i8
    ldx #$00
@c:
    lda f:HUD_DIRTY,x
    beq @n
    phx
    rep #$30
.a16
.i16
    txa
    and #$00FF
    sta f:HUD_TMP+2
    asl a
    asl a
    asl a
    asl a                       ; tile * 16 words
    clc
    adc f:HUD_TMP+10
    sta f:EngVqArg
    lda f:HUD_TMP+2
    asl a
    asl a
    asl a
    asl a
    asl a                       ; tile * 32 bytes
    clc
    adc #.loword(HUD_SHADOW)
    sta f:EngVqArg+2
    lda #32
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    lda #^HUD_SHADOW
    sta f:EngVqArg+4
    ldx #VQ_BG
    CALL VqAdd
    plx
    bcs @stop
    lda #$00
    sta f:HUD_DIRTY,x
@n:
    inx
    cpx #HUD_CELLS + 1
    bcc @c
@stop:
    rts

; WHAT IT DOES: One frame of the HUD: the health bar follows zField99 (the original's shown health), then the changed tiles are queued.
; Entry: none (HudInit has run). Exit: A, X, Y changed. Called once a frame by the SA-1's frame (NEEDS in hud_NOTES.txt).
HudFrame:
.a8
.i8
    lda f:HUD_READY
    bne @go
    rts
@go:
    lda <zField99
    jsr HudBarTo
    jsr HudBases
    jmp HudFlush

; WHAT IT DOES: Sets the HUD up with the screen forced off, at a stage's or section's start: the map and palette sent, every tile sent, the
; PPU shadow set for BG2 (map, tile base, scroll 0 / $3FF: the first line shows row 0), the hearts drawn from zField95.
; HOW: the base tiles are the HUD with every digit 0 and the bar empty; the game's own redraws put the numbers on.
; Entry: screen off (WaitVblankDisplayOff), EngSceneKind set. Exit: A, X, Y changed.
HudInit:
.a8
.i8
    jsr HudBases
    rep #$30
.a16
.i16
    ldx #$0000
@z:
    lda #$0000
    sta f:HUD_SHADOW,x          ; tile 0: blank
    inx
    inx
    cpx #32
    bcc @z
    ldx #$0000
@t:
    lda a:HudBaseTiles,x
    sta f:HUD_SHADOW+32,x
    inx
    inx
    cpx #HUD_CELLS * 32
    bcc @t
    sep #$30
.a8
.i8
    ldx #HUD_CELLS
    lda #$01
@d:
    sta f:HUD_DIRTY,x
    dex
    bpl @d
    lda #$00
    sta f:HUD_BAR
    ; the map: 32 x 32 words from this file's data
    rep #$20
.a16
    lda f:HUD_TMP+12
    sta f:EngVqArg
    lda #.loword(HudMapWords)
    sta f:EngVqArg+2
    lda #2048
    sta f:EngVqArg+5
    sep #$20
.a8
    lda #^HudMapWords
    sta f:EngVqArg+4
    ldx #VQ_BG
    CALL VqAdd
    ; the palette: HUD_PAL_N palettes of 16 colours at BG palette HUD_PAL_BASE
    rep #$30
.a16
.i16
    ldx #$0000
@p:
    lda a:HudPalette,x
    sta f:EngCgram + HUD_PAL_BASE * 32,x
    inx
    inx
    cpx #HUD_PAL_N * 32
    bcc @p
    sep #$30
.a8
.i8
    ldx #$00
@pd:
    txa
    clc
    adc #HUD_PAL_BASE
    CALL PalDirty
    inx
    cpx #HUD_PAL_N
    bcc @pd
    ; BG2's registers in the PPU shadow: map at HUD_TMP+12 (32 x 32), tiles at HUD_TMP+10, scroll X 0 and Y $3FF
    rep #$20
.a16
    lda f:HUD_TMP+12
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; word address / $400 * 4 = / 256
    sep #$20
.a8
    and #$FC
    sta f:EngPpu + PPU_BG2SC
    rep #$20
.a16
    lda f:HUD_TMP+10
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
.a8
    and #$0F                    ; tile base / $1000
    asl a
    asl a
    asl a
    asl a
    sta f:HUD_TMP
    lda f:EngPpu + PPU_BG12NBA
    and #$0F
    ora f:HUD_TMP
    sta f:EngPpu + PPU_BG12NBA
    lda #$00
    sta f:EngScroll + PPU_BG2HOFS
    sta f:EngScroll + PPU_BG2HOFS + 1
    lda #$FF
    sta f:EngScroll + PPU_BG2VOFS
    lda #$03
    sta f:EngScroll + PPU_BG2VOFS + 1
    lda #$01
    sta f:EngPpuDirty
    sta f:HUD_READY
    ; the hearts: zField95 as two digits, low at place 8
    lda <zField95
    and #$0F
    ldx #$08
    jsr HudSetDigit
    lda <zField95
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    jsr HudSetDigit
    rts

.include "hud_data.inc"
