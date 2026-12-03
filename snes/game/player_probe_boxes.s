; The probe-box terrain reads of the stage overlays: asm/rondo/object/player_probe_boxes.s converted for the SA-1 (13 overlays,
; each with ProbeBoxes<overlay> at 6B:98BD and ProbeBoxesFlagged<overlay> at 6B:991D). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head; snes/game/slot.inc.
;
; Each reads, for a probe and an object, the terrain at the probe's four columns (ProbeTileRead9991, snes/game/player_tile_probe.s)
; into TileHit, TileDepthX and TileDepthY; the flagged copy looks again eight pixels above each column that found floor. The
; probe table of each overlay (words, each a pointer to the probe's four columns of offsets) and the rows it points at are
; read from the disc by the @disc lines, the pointers written as this file's addresses. X is the object's slot and is given
; back; the object's words are reached with it doubled for the routine's length (SLOT2X, XKEEP keeping A and every flag).
; The original's loop back to the next column (its branch to the label DrawSelectedFileDigit, another overlay's name for
; the address of the first column's load) is @column.

.p816
.include "state.inc"
.include "slot.inc"

.export ProbeBoxes05C0, ProbeBoxesFlagged05C0
.export ProbeBoxes0720, ProbeBoxesFlagged0720
.export ProbeBoxes0880, ProbeBoxesFlagged0880
.export ProbeBoxes09E0, ProbeBoxesFlagged09E0
.export ProbeBoxes0B40, ProbeBoxesFlagged0B40
.export ProbeBoxes0CA0, ProbeBoxesFlagged0CA0
.export ProbeBoxes0E00, ProbeBoxesFlagged0E00
.export ProbeBoxes0F60, ProbeBoxesFlagged0F60
.export ProbeBoxes10C0, ProbeBoxesFlagged10C0
.export ProbeBoxes12D0, ProbeBoxesFlagged12D0
.export ProbeBoxes16C0, ProbeBoxesFlagged16C0
.export ProbeBoxes13F0, ProbeBoxesFlagged13F0
.export ProbeBoxes18D0, ProbeBoxesFlagged18D0

.segment "CODE"
.a8
.i8

; @disc load stage 19
; @disc ptrs ProbeBoxes05C0Words 70:BCEC 14
; @disc bytes ProbeBoxes05C0Rows 70:BD08 208
ProbeBoxesFlagged05C0Words = ProbeBoxes05C0Words

; @original ProbeBoxes05C0 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 05BF: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes05C0Words, 14 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes05C0:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes05C0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged05C0 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 05BF: ProbeBoxes05C0, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes05C0.
ProbeBoxesFlagged05C0:
.a8
.i8
    pha
    jsr ProbeBoxes05C0
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged05C0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 20
; @disc ptrs ProbeBoxes0720Words 71:C0D4 14
; @disc bytes ProbeBoxes0720Rows 71:C0F0 208
ProbeBoxesFlagged0720Words = ProbeBoxes0720Words

; @original ProbeBoxes0720 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 071F: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes0720Words, 14 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes0720:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes0720Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged0720 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 071F: ProbeBoxes0720, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes0720.
ProbeBoxesFlagged0720:
.a8
.i8
    pha
    jsr ProbeBoxes0720
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged0720Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 21
; @disc ptrs ProbeBoxes0880Words 71:C251 14
; @disc bytes ProbeBoxes0880Rows 71:C26D 208
ProbeBoxesFlagged0880Words = ProbeBoxes0880Words

; @original ProbeBoxes0880 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 087F: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes0880Words, 14 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes0880:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes0880Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged0880 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 087F: ProbeBoxes0880, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes0880.
ProbeBoxesFlagged0880:
.a8
.i8
    pha
    jsr ProbeBoxes0880
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged0880Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 22
; @disc ptrs ProbeBoxes09E0Words 71:C186 6
; @disc bytes ProbeBoxes09E0Rows 71:C192 80
ProbeBoxesFlagged09E0Words = ProbeBoxes09E0Words

; @original ProbeBoxes09E0 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 09DF: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes09E0Words, 6 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes09E0:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes09E0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged09E0 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 09DF: ProbeBoxes09E0, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes09E0.
ProbeBoxesFlagged09E0:
.a8
.i8
    pha
    jsr ProbeBoxes09E0
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged09E0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 23
; @disc ptrs ProbeBoxes0B40Words 70:B38E 8
; @disc bytes ProbeBoxes0B40Rows 70:B39E 112
ProbeBoxesFlagged0B40Words = ProbeBoxes0B40Words

; @original ProbeBoxes0B40 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 0B3F: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes0B40Words, 8 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes0B40:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes0B40Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged0B40 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 0B3F: ProbeBoxes0B40, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes0B40.
ProbeBoxesFlagged0B40:
.a8
.i8
    pha
    jsr ProbeBoxes0B40
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged0B40Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 24
; @disc ptrs ProbeBoxes0CA0Words 71:C1A5 6
; @disc bytes ProbeBoxes0CA0Rows 71:C1B1 80
ProbeBoxesFlagged0CA0Words = ProbeBoxes0CA0Words

; @original ProbeBoxes0CA0 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 0C9F: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes0CA0Words, 6 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes0CA0:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes0CA0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged0CA0 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 0C9F: ProbeBoxes0CA0, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes0CA0.
ProbeBoxesFlagged0CA0:
.a8
.i8
    pha
    jsr ProbeBoxes0CA0
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged0CA0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 25
; @disc ptrs ProbeBoxes0E00Words 70:AF23 8
; @disc bytes ProbeBoxes0E00Rows 70:AF33 112
ProbeBoxesFlagged0E00Words = ProbeBoxes0E00Words

; @original ProbeBoxes0E00 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 0E-1: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes0E00Words, 8 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes0E00:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes0E00Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged0E00 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 0E-1: ProbeBoxes0E00, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes0E00.
ProbeBoxesFlagged0E00:
.a8
.i8
    pha
    jsr ProbeBoxes0E00
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged0E00Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 26
; @disc ptrs ProbeBoxes0F60Words 70:B01F 6
; @disc bytes ProbeBoxes0F60Rows 70:B02B 80
ProbeBoxesFlagged0F60Words = ProbeBoxes0F60Words

; @original ProbeBoxes0F60 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 0F5F: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes0F60Words, 6 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes0F60:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes0F60Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged0F60 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 0F5F: ProbeBoxes0F60, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes0F60.
ProbeBoxesFlagged0F60:
.a8
.i8
    pha
    jsr ProbeBoxes0F60
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged0F60Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 27
; @disc ptrs ProbeBoxes10C0Words 71:C511 6
; @disc bytes ProbeBoxes10C0Rows 71:C51D 80
ProbeBoxesFlagged10C0Words = ProbeBoxes10C0Words

; @original ProbeBoxes10C0 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 10BF: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes10C0Words, 6 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes10C0:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes10C0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged10C0 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 10BF: ProbeBoxes10C0, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes10C0.
ProbeBoxesFlagged10C0:
.a8
.i8
    pha
    jsr ProbeBoxes10C0
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged10C0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 12
; @disc ptrs ProbeBoxes12D0Words 71:D09B 14
; @disc bytes ProbeBoxes12D0Rows 71:D0B7 208
ProbeBoxesFlagged12D0Words = ProbeBoxes12D0Words

; @original ProbeBoxes12D0 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 12CF: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes12D0Words, 14 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes12D0:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes12D0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged12D0 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 12CF: ProbeBoxes12D0, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes12D0.
ProbeBoxesFlagged12D0:
.a8
.i8
    pha
    jsr ProbeBoxes12D0
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged12D0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 31
; @disc ptrs ProbeBoxes16C0Words 70:BDA9 14
; @disc bytes ProbeBoxes16C0Rows 70:BDC5 208
ProbeBoxesFlagged16C0Words = ProbeBoxes16C0Words

; @original ProbeBoxes16C0 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 16BF: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes16C0Words, 14 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes16C0:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes16C0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged16C0 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 16BF: ProbeBoxes16C0, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes16C0.
ProbeBoxesFlagged16C0:
.a8
.i8
    pha
    jsr ProbeBoxes16C0
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged16C0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 29
; @disc ptrs ProbeBoxes13F0Words 71:C4B9 6
; @disc bytes ProbeBoxes13F0Rows 71:C4C5 80
ProbeBoxesFlagged13F0Words = ProbeBoxes13F0Words

; @original ProbeBoxes13F0 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 13EF: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes13F0Words, 6 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes13F0:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes13F0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged13F0 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 13EF: ProbeBoxes13F0, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes13F0.
ProbeBoxesFlagged13F0:
.a8
.i8
    pha
    jsr ProbeBoxes13F0
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged13F0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next

; @disc load stage 16
; @disc ptrs ProbeBoxes18D0Words 71:C285 14
; @disc bytes ProbeBoxes18D0Rows 71:C2A1 208
ProbeBoxesFlagged18D0Words = ProbeBoxes18D0Words

; @original ProbeBoxes18D0 6B:98BD
; WHAT IT DOES: TerrainLookup in the overlay at sector 18CF: reads the terrain at the four columns of a probe
; around an object, the attribute and how far into the tile for each; a column marked as absent reads as nothing.
; HOW: The shared lookup body with this overlay's probe table (ProbeBoxes18D0Words, 14 pointers to rows of four columns of
; offsets) and ProbeTileRead9991; X doubled for the object's words (SLOT2X / XKEEP).
; The probe's column table pointer is one table word copied to zTemp0C-0D; each column's offsets are 16-bit words added to OBJ_X and OBJ_Y by 16-bit adds (zTemp00-01, zTemp02-03; a column whose X offset has  as its high byte is absent: EOR #$8000 / BIT #$FF00); A, N, Z are the loop's compare as the original; C, V as its last add or call.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's read or add.
; Clobbers zTemp00-0D.
ProbeBoxes18D0:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxes18D0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    rep #$20
.a16
    lda (<zTemp0C),y
    eor #$8000
    bit #$FF00
    beq @absent
    eor #$8000
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    phy
    CALL ProbeTileRead9991
@store:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@absent:
.a16
    iny
    iny
    iny
    iny
    sep #$20
.a8
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra @store

; @original ProbeBoxesFlagged18D0 6B:991D
; WHAT IT DOES: TerrainLookupAlt in the overlay at sector 18CF: ProbeBoxes18D0, then a second look eight pixels
; above each column that found floor; if that too is solid the floor bits come off the column's answer.
; HOW: The shared second-look body with the same table.
; As ProbeBoxes for the pointer and the column's two 16-bit adds; the eight-pixel lift that follows adds to zTemp02's low byte twice (as the original does) and stays 8-bit.
; Entry, exit: as ProbeBoxes18D0.
ProbeBoxesFlagged18D0:
.a8
.i8
    pha
    jsr ProbeBoxes18D0
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeBoxesFlagged18D0Words,y
    sta <zTemp0C
    sep #$20
.a8
    ldy #$00
    sty <zTemp0A
    SLOT2X
@column:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi @skip
    beq @skip
    rep #$20
.a16
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    sta <zTemp00
    iny
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_Y,x
    sta <zTemp02
    iny
    iny
    sep #$20
.a8
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTileRead9991
    ldy <zTemp0A
    and #$01
    beq @pop
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
@pop:
    ply
@next:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne @column
    XKEEP
    rts
@skip:
    iny
    iny
    iny
    iny
    bra @next
