; room2_region: the room's palettes by camera region (snes/engine/room2_NOTES.txt, tools/snes/assets/room2_regions.py).
; A room that needs more background palettes than the HUD leaves is built with SLOTS (SNES palettes) that hold different groups of colours at different places of
; the camera. bg_load's room record RR_REG points at a table of palette maps, one for each camera key = (ScrollX >> 6, ScrollY >> 6) (the camera's position in
; 64-pixel steps, the level's pixels: ScrollXHiScreen is the screen, ScrollX the pixel in it). BgRegionFrame, once a frame after the game's frame and before
; FrameEffectStep, points the room's palette map (BgRoom+BgrPceToSnes) at the map of the key the camera is in; bg_pal's BgPalRoomEnter (asked by
; FrameEffectStep every frame) sees the new map address and lays the logical colours out through it, marking the palettes: the slots whose group changed get
; their colours in this frame's blank. The tiles' map words (slot numbers) never change; only what a slot holds does, and the build has proved that no camera
; position shows two groups that share a slot (room2_regions.py).
; Table (RR_REG): word kx0, word ky0 (signed), byte nkx, byte nky, then nkx * nky ptr3 of palette maps, row by row.
; Entry: `CALL BgRegionFrame`, D = $3000, M = X = 1. Exit: A, X, Y changed; zTemp00-06 kept.

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_load.inc"

.export BgRegionFrame

.segment "CODE"
.a8
.i8

BgRegionFrame:
.a8
.i8
    lda f:BgRoom+BgrValid
    beq @out
    lda f:BgRoom+BgrRegion
    ora f:BgRoom+BgrRegion+1
    ora f:BgRoom+BgrRegion+2
    bne @go
@out:
    rts
@go:
    lda <zTemp00
    pha
    lda <zTemp01
    pha
    lda <zTemp02
    pha
    lda <zTemp03
    pha
    lda <zTemp04
    pha
    lda <zTemp05
    pha
    lda <zTemp06
    pha
    lda f:BgRoom+BgrRegion
    sta <zTemp00
    lda f:BgRoom+BgrRegion+1
    sta <zTemp01
    lda f:BgRoom+BgrRegion+2
    sta <zTemp02
    php
    rep #$30
.a16
.i16
    ; key x in zTemp03-04
    lda ScrollXHiScreen
    and #$00FF
    asl a
    asl a
    sta <zTemp03
    lda ScrollX
    and #$00FF
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    ora <zTemp03
    ldy #$0000
    sec
    sbc [<zTemp00],y            ; - kx0
    bpl @xp
    lda #$0000
@xp:
    sta <zTemp03
    sep #$20
.a8
    ldy #$0004
    lda [<zTemp00],y            ; nkx
    rep #$20
.a16
    and #$00FF
    sta <zTemp05                ; nkx (the low byte; zTemp05 is a byte, the high byte is kept in the stack below)
    dec a
    cmp <zTemp03
    bcs @xc
    sta <zTemp03                ; clamp to nkx - 1
@xc:
    ; key y
    lda ScrollYHiScreen
    and #$00FF
    asl a
    asl a
    pha
    lda ScrollY
    and #$00FF
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    ora 1,s
    ldy #$0002
    sec
    sbc [<zTemp00],y            ; - ky0
    bpl @yp
    lda #$0000
@yp:
    sta 1,s
    sep #$20
.a8
    ldy #$0005
    lda [<zTemp00],y            ; nky
    rep #$20
.a16
    and #$00FF
    dec a
    cmp 1,s
    bcs @yc
    sta 1,s
@yc:
    ; index = ky * nkx + kx
    lda 1,s                     ; ky
    tax
    lda #$0000
    cpx #$0000
    beq @mul0
@mul:
    clc
    adc <zTemp05                ; + nkx
    dex
    bne @mul
@mul0:
    clc
    adc <zTemp03
    sta <zTemp03
    pla                         ; drop ky
    ; the entry's address: 6 + 3 * index
    lda <zTemp03
    asl a
    clc
    adc <zTemp03
    clc
    adc #$0006
    tay
    sep #$20
.a8
    lda [<zTemp00],y
    cmp f:BgRoom+BgrPceToSnes
    bne @set
    iny
    lda [<zTemp00],y
    cmp f:BgRoom+BgrPceToSnes+1
    bne @set1
    iny
    lda [<zTemp00],y
    cmp f:BgRoom+BgrPceToSnes+2
    beq @done
    bra @set2
@set:
    sta f:BgRoom+BgrPceToSnes
    iny
@set1:
    lda [<zTemp00],y
    sta f:BgRoom+BgrPceToSnes+1
    iny
@set2:
    lda [<zTemp00],y
    sta f:BgRoom+BgrPceToSnes+2
@done:
    plp
.a8
.i8
    pla
    sta <zTemp06
    pla
    sta <zTemp05
    pla
    sta <zTemp04
    pla
    sta <zTemp03
    pla
    sta <zTemp02
    pla
    sta <zTemp01
    pla
    sta <zTemp00
    rts
