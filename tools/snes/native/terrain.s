; terrain.s -- step 3's terrain read (ANALYSIS-NATIVE.md 3): TerrainTileRead (024F:67F, terrain.c; the filed copy
; 050F:67F) and its handlers for attributes $80-$9B (024F:752-0250:1B1), hand-ported to read the SNES's map.
;
; The original reads the background entry at the point from VRAM (the BAT) and takes its attribute from the stage
; section's buffer at $7D00 by the entry's tile. Here the entry is the SNES's (MapCol, BG1's map by columns: the cell
; at column c, row r is word 64c + r), and the attribute comes from NC_TerrainClass0 by its SNES tile: the same
; attribute, built at build time from section 0's record as ExpandStageLists builds the buffer (native.py,
; terrain_tables; stage 0 has that section alone, and the read stops on another).
;
; Exits as terrain.c gives them (TerrainTileRead: A the answer, zTemp00 the column, zTemp02 the row, X kept;
; zTemp04-09 clobbered), with the flags the lookups pass on (lookup_exit_shim): a plain answer N and Z from A, C
; clear, V clear (stage 0's pages are below 3: native.py checks); an attribute from $9C, N and Z from it less $9C,
; C set, V clear; an attribute $80-$9B goes to its handler with A the attribute, Y twice (attribute - $80), C clear
; and V set, and the handler's exit is the read's (A $81; Y, C and V as terrain.c's handler exits).

.p816
.smart -

.include "native.inc"
.include "ram.inc"
.include "ovl.inc"

.export Native_loose_024F_67F
.export Native_loose_024F_752, Native_loose_024F_752_975F, Native_loose_024F_752_9770, Native_loose_024F_752_9781
.export Native_loose_024F_752_9795, Native_loose_024F_752_97A9, Native_loose_024F_752_97AE
.export Native_loose_024F_752_97BB, Native_loose_024F_752_97CC
.export Native_loose_0250_0FD, Native_loose_0250_0FD_9906, Native_loose_0250_0FD_9914, Native_loose_0250_0FD_991F
.export Native_loose_0250_170, Native_loose_0250_170_9975, Native_loose_0250_170_997F, Native_loose_0250_170_9989
.export Native_loose_0250_170_9993, Native_loose_0250_170_999D, Native_loose_0250_170_99A7
.export Native_loose_0250_170_99B1
.import NC_TerrainClass0, NT_TileHandlers

; A the byte at the overlay table (bank $6B, addr) + Y; X and Y kept.
.macro RD6B addr
    phx
    tyx
    lda f:0+PCE($6B, addr),x
    plx
.endmacro

.segment "GAME"
.a8
.i8

; TerrainTileRead (024F:67F). Entry: zTemp00-01 X, zTemp02-03 Y (from the screen's top left).
Native_loose_024F_67F:
    lda z:zField82
    beq :+
    jsl NativeTrap              ; a stage section other than stage 0's: its attributes are not built
    .word $FFC0
:   lda z:zTemp00               ; the column: (X + the scroll) >> 3 AND 63; zTemp00 its pixel
    clc
    adc a:ScrollXLo
    tay
    lda z:zTemp01
    adc a:ScrollXHi
    lsr a
    tya
    ror a
    lsr a
    lsr a
    sta z:zTemp05
    tya
    and #$07
    sta z:zTemp00
    lda z:zTemp02               ; the row: (Y + the scroll) >> 3 AND 63; zTemp02 its pixel
    clc
    adc a:ScrollYLo
    tay
    lda z:zTemp03
    adc a:ScrollYHi
    lsr a
    tya
    ror a
    lsr a
    lsr a
    asl a                       ; 2 x row
    sta z:zTemp08
    tya
    and #$07
    sta z:zTemp02
    lda z:zTemp05               ; 128 x column + 2 x row: the cell's word in MapCol
    lsr a
    sta z:zTemp09
    lda #$00
    ror a
    ora z:zTemp08
    sta z:zTemp08
    lda #<MapCol
    sta z:zTemp04
    lda #>MapCol
    sta z:zTemp05
    lda #^MapCol
    sta z:zTemp06
    rep #$30
    .a16
    .i16
    ldy z:zTemp08
    lda [zTemp04],y             ; the SNES entry
    and #$03FF
    tay                         ; its tile
    sep #$20
    .a8
    lda #<NC_TerrainClass0
    sta z:zTemp04
    lda #>NC_TerrainClass0
    sta z:zTemp05
    lda #^NC_TerrainClass0
    sta z:zTemp06
    lda [zTemp04],y             ; the attribute
    sep #$10
    .i8
    cmp #$80
    bcs @high
    ora #$00                    ; plain: N and Z from it, C clear (the compare's), V clear
    clv
    rts
@high:
    cmp #$9C
    bcc @handled
    clv                         ; past the handled ones: N and Z from it less $9C, C set
    rts
@handled:
    sta z:zTemp07
    sec
    sbc #$80
    asl a
    tay                         ; Y twice (attribute - $80), as the original enters the handler
    phx
    tyx
    rep #$20
    .a16
    lda f:NT_TileHandlers,x
    plx
    pha                         ; the handler's entry less one: the jump
    sep #$20
    .a8
    lda z:zTemp07
    clc
    sep #$40                    ; C clear, V set
    rts

; ---- the handlers (terrain.c): each answers A $81 (N set, Z clear).

; TileStepAt (TileStepC $80, TileStepD $83): the column's step added to the row. Y the column; C, V from the add.
.macro STEP_AT table
    ldy z:zTemp00
    RD6B table
    clc
    adc z:zTemp02
    sta z:zTemp02
    lda #$81
    rts
.endmacro
; TileRowAt (TileRowA-E): the new row from the table at row x 8 + column. Y the index; C, V from that add.
.macro ROW_AT table
    lda z:zTemp02
    asl a
    asl a
    asl a
    clc
    adc z:zTemp00
    tay
    RD6B table
    sta z:zTemp02
    lda #$81
    rts
.endmacro
; lift_row: the row n higher. C, V from the subtract; Y kept.
.macro LIFT n
    lda z:zTemp02
    sec
    sbc #n
    sta z:zTemp02
    lda #$81
    rts
.endmacro

Native_loose_024F_752:                      ; $9752 TileStepC ($80)
    STEP_AT $97ED
Native_loose_024F_752_975F:                 ; $975F TileRowA ($81)
    ROW_AT $97F5
Native_loose_024F_752_9770:                 ; $9770 TileRowB ($82)
    ROW_AT $9835
Native_loose_024F_752_9781:                 ; $9781 TileHalfStepA ($87-$8A): pair (tile - $83) x 2, one more on the
    sec                                     ; tile's right half (column bit 2)
    sbc #$83
    asl a
    tay
    lda z:zTemp00
    and #$04
    beq :+
    iny
:   RD6B $97DD
    clc
    adc z:zTemp02
    sta z:zTemp02
    lda #$81
    rts
Native_loose_024F_752_9795:                 ; $9795 TileHalfStepB ($8C-$8F): as A, one more on the left half
    sec
    sbc #$8C
    asl a
    tay
    lda z:zTemp00
    and #$04
    bne :+
    iny
:   RD6B $97E5
    clc
    adc z:zTemp02
    sta z:zTemp02
    lda #$81
    rts
Native_loose_024F_752_97A9:                 ; $97A9 TileNudgeA ($86, $8B): the row one lower; Y, C, V kept
    inc z:zTemp02
    lda #$81
    rts
Native_loose_024F_752_97AE:                 ; $97AE TileStepD ($83)
    STEP_AT $9875
Native_loose_024F_752_97BB:                 ; $97BB TileRowC ($84)
    ROW_AT $987D
Native_loose_024F_752_97CC:                 ; $97CC TileRowD ($85)
    ROW_AT $98BD

; step_offset: the row plus the offset at Y, one more. Y kept; C, V from the add (not the one more).
OffsetStep:
    RD6B $9968                  ; TileRowOffsets
    clc
    adc z:zTemp02
    inc a
    sta z:zTemp02
    lda #$81
    rts
Native_loose_0250_0FD:                      ; $98FD TileStepTwice ($93): Y the column's offset plus one
    ldy z:zTemp00
    RD6B $9968
    inc a
    tay
    bra OffsetStep
Native_loose_0250_0FD_9906:                 ; $9906 TileRowOffset ($92): TileRowsE at row x 8 + the column's
    ldy z:zTemp00                           ; offset, plus one; C, V from that add
    RD6B $9968
    sta z:zTemp04
    lda z:zTemp02
    asl a
    asl a
    asl a
    clc
    adc z:zTemp04
    inc a
    tay
    RD6B $9930
    sta z:zTemp02
    lda #$81
    rts
Native_loose_0250_0FD_9914:                 ; $9914 TileStepOffset ($91): Y the column
    ldy z:zTemp00
    bra OffsetStep
Native_loose_0250_0FD_991F:                 ; $991F TileRowE ($90)
    ROW_AT $9930

Native_loose_0250_170:                      ; $9970 TileNudgeB ($94): the row one lower; Y, C, V kept
    inc z:zTemp02
    lda #$81
    rts
Native_loose_0250_170_9975:                 ; $9975 TileLift7 ($95)
    LIFT 7
Native_loose_0250_170_997F:                 ; $997F TileLift6
    LIFT 6
Native_loose_0250_170_9989:                 ; $9989 TileLift5
    LIFT 5
Native_loose_0250_170_9993:                 ; $9993 TileLift4
    LIFT 4
Native_loose_0250_170_999D:                 ; $999D TileLift3
    LIFT 3
Native_loose_0250_170_99A7:                 ; $99A7 TileLift2
    LIFT 2
Native_loose_0250_170_99B1:                 ; $99B1 TileLift1 ($9B)
    LIFT 1
