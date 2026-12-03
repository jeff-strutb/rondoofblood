; vram_mirror: the background pattern store of MODE3 (MODE3_NOTES.txt 6.5). The words the original's VRAM lists write above the map ($1000-$7FFF of its
; 32K-word video memory) are kept as they were written, keyed by the original's word address, in 28 granules of 1K words spread over free BW-RAM
; (ENGINE.md section 2); a bit a tile (address >> 4) marks the tiles written since the room build last made its 8-bit SNES tiles from them.
; No direct page is used (the callers run the original's code on zTemp*): the granule's bank picks one of four long-indexed stores.
; SA-1 code, game conventions (CALL, D = $3000).

.p816
.include "state.inc"
.include "engine.inc"

.export VramMirrorWrite, VramMirrorRead, VramMirrorChanged, VramMirrorGranules

VramMirrorChanged = $43DB00     ; 256 bytes: bit (tile & 7) of byte (tile >> 3), tile = word address >> 4 (0-$7FF) (moved from $43:3300, + $A800)
VM_V            = $43E4E4       ; word  the word being written (the reader's block, moved from $43:32A4, + $B240)
VM_A            = $43E4E6       ; word  its address
VM_B            = $43E4E8       ; word  the granule's bank

.segment "CODE"

; the granules: word address $1000 + 1K * g at these (MODE3_NOTES.txt 6.5; each 2 KB, 2 KB aligned, inside banks $40-$43)
VramMirrorGranules:
    .faraddr $407800, $40C000, $40C800, $40D000, $40D800, $40E000, $40E800, $40F000
    .faraddr $40F800, $418800, $419000, $419800, $41A000, $41A800, $41E000, $41E800
    .faraddr $41F000, $41F800, $422800, $423000, $423800, $42E000, $42E800, $42F000
    .faraddr $42F800, $438800, $439000, $439800

VmBit:
    .byte $01, $02, $04, $08, $10, $20, $40, $80

; WHAT IT DOES: X := the byte offset of word address A in its granule's bank, VM_B := that bank ($40-$43). M = 0, X = 0; A $1000-$7FFF.
VmPlace:
.a16
.i16
    sta f:VM_A
    xba
    lsr a
    lsr a
    and #$003F                  ; address >> 10: 4-31
    sec
    sbc #$0004                  ; the granule, 0-27
    sta f:VM_B
    asl a
    clc
    adc f:VM_B
    tax                         ; 3 * granule
    lda f:VramMirrorGranules+2,x
    and #$00FF
    sta f:VM_B
    lda f:VM_A
    and #$03FF
    asl a
    clc
    adc f:VramMirrorGranules,x  ; the granule's address in its bank + 2 * (address & $3FF) (2 KB aligned: no carry)
    tax
    rts

; WHAT IT DOES: The original's word A written at its word address X (the video memory's word there, as the VDC's data port wrote it), and the tile's changed bit set.
; Entry: M = 0, X = 0; A the word, X the word address $1000-$7FFF. Exit: M = 0, X = 0; A, X, Y kept; flags changed.
VramMirrorWrite:
.a16
.i16
    phx
    phy
    pha
    sta f:VM_V
    txa
    jsr VmPlace
    lda f:VM_V
    jsr VmStore
    lda f:VM_A
    lsr a
    lsr a
    lsr a
    lsr a                       ; the tile
    pha
    and #$0007
    tay                         ; its bit
    pla
    lsr a
    lsr a
    lsr a
    tax                         ; its byte
    sep #$20
.a8
    lda f:VramMirrorChanged,x
    ora VmBit,y
    sta f:VramMirrorChanged,x
    rep #$20
.a16
    pla
    ply
    plx
    rts

; WHAT IT DOES: The word the original's video memory holds at word address X (what VramMirrorWrite last wrote there; BW-RAM's contents before any).
; Entry: M = 0, X = 0; X the word address $1000-$7FFF. Exit: M = 0, X = 0; A the word; X, Y kept; flags changed.
VramMirrorRead:
.a16
.i16
    phx
    txa
    jsr VmPlace
    lda f:VM_B
    cmp #$0041
    beq @b41
    bcs @hi
    lda f:$400000,x
    bra @out
@b41:
    lda f:$410000,x
    bra @out
@hi:
    cmp #$0042
    bne @b43
    lda f:$420000,x
    bra @out
@b43:
    lda f:$430000,x
@out:
    plx
    rts

; WHAT IT DOES: The word A to the place VmPlace found (X, VM_B). M = 0, X = 0.
VmStore:
.a16
.i16
    pha
    lda f:VM_B
    cmp #$0041
    beq @b41
    bcs @hi
    pla
    sta f:$400000,x
    rts
@b41:
    pla
    sta f:$410000,x
    rts
@hi:
    cmp #$0042
    bne @b43
    pla
    sta f:$420000,x
    rts
@b43:
    pla
    sta f:$430000,x
    rts
