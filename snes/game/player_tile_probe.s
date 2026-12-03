; The terrain read of the overlay copy at 6B:9991: asm/rondo/object/player_tile_probe.s converted for the SA-1. The logic is
; snes/game/terrain.s's TerrainTileRead (the same routine in another overlay): the original asks the VDC for the background
; table's word at the point; the port reads its own copy (TerrainMap, TerrainList: terrain.s).
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head.

.p816
.include "state.inc"

.export ProbeTileRead9991

.segment "CODE"
.a8
.i8

; @original ProbeTileRead9991 6B:9991
; WHAT IT DOES: Says what the map holds at a point: the attribute of the background tile there, 0 if its page has none,
; $81 for a slope or step, which moves the row in the tile.
; HOW: As TerrainTileRead: the point plus the scroll gives the tile's place in the 64 by 64 table; its word is read from
; TerrainMap (where the original reads VRAM through the VDC); its high bits pick a page of TerrainList and its low byte
; the attribute there. Attributes $80-$9B go to the overlay's handler table (the original's table at $9A2C), called as
; TerrainTileHandler. 16-bit: the point plus ScrollX, ScrollY (the word adds, the column and the row from the word's
; shifts, the table's index), the map's entry (one word store makes zTemp08 the entry's low byte and zTemp09 its high bits),
; the page and attribute pointer (zTemp08-09). The add's C and V are dead (no caller reads them); N and Z come from the attribute.
; Entry: zTemp00-01 X, zTemp02-03 Y. Exit: A the answer, zTemp00 the column, zTemp02 the row. X kept. Clobbers zTemp04-09.
ProbeTileRead9991:
    .a8
    .i8
    rep #$20
    .a16
    lda <zTemp00
    clc
    adc ScrollX
    sta <zTemp04                ; the point's place across, in pixels
    lsr a
    lsr a
    lsr a
    and #$003F
    sta <zTemp05                ; the column of the 64
    lda <zTemp02
    clc
    adc ScrollY
    sta <zTemp07                ; the point's place down, in pixels
    asl a
    asl a
    asl a
    and #$0FC0
    clc
    adc <zTemp05
    sta <zTemp05                ; the table's index: the row of 64 and the column
    sep #$20
    .a8
    lda <zTemp04
    and #$07
    sta <zTemp00
    lda <zTemp07
    and #$07
    sta <zTemp02
    phx                         ; the table's word at the index, from the port's copy
    rep #$30
    .a16
    .i16
    lda <zTemp05
    asl a
    tax
    lda f:TerrainMap,x
    and #$07FF
    sta <zTemp08                ; the entry's low byte, and its high bits in zTemp09
    sep #$30
    .a8
    .i8
    ldx <zTemp09
    lda f:TerrainList,x         ; the page by the word's high bits (the original's SaveBuffer,y)
    plx
    ora #$00                    ; N and Z from the page again (PLX took them)
    bmi @none
    sta <zTemp09                ; the pointer: the entry's low byte in zTemp08, the page in zTemp09
    phx                         ; the original's LDA (zTemp08): TerrainList + page * 256 + zTemp08
    rep #$10
    .i16
    ldx <zTemp08
    lda f:TerrainList,x
    sep #$10
    .i8
    plx
    ora #$00                    ; N and Z from the attribute
    bmi @handler
    rts
@none:
    lda #$00
@done:
    rts
@handler:
    cmp #$9C
    bcs @done
    JUMP TerrainTileHandler     ; the overlay's handlers for $80-$9B (the original's table at $9A2C)
