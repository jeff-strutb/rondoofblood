; Original asm/rondo/object/terrain.s, second part: the terrain lookups of the stage overlays J (sector 116F) and K (sector 160F), converted for
; the SA-1 as snes/game/terrain.s's others. Split out because the probe tables of the stages' overlays lie at the same
; addresses of different disc images, and a file's @disc pointer tables resolve to the first table of the file that covers the address.
; The terrain read they call is terrain.s's TerrainTileRead.

.p816
.include "state.inc"

.export TerrainLookupJ, TerrainLookupAltJ, TerrainLookupK, TerrainLookupAltK

.segment "CODE"
.a8
.i8

; @original TerrainLookupJ 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; The same code as TerrainLookup; this overlay's probe table is at $D9A2.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 70 72
; @disc ptrs TerrainProbesJ 71:D9A2 20
; @disc bytes TerrainProbeDataJ 71:D9CA 320
; 16-bit: the column's X and Y offsets are read as words through the pointer and added to the object's words (OBJ_X, OBJ_Y,
; X doubled) by one 16-bit ADC each; a column whose offset's high byte is $80 is tested first, and its V (the original's
; add of the low bytes) is reproduced by that one byte add.
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookupJ:
.a8
.i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesJ,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
TerrainLookupJ_at1:
    phx                         ; the slot kept, X doubled for the words
    txa
    asl a
    tax
    iny
    lda (<zTemp0C),y
    cmp #$80
    beq TerrainLookupJ_at0
    dey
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
    plx                         ; the slot back
    phy
    CALL TerrainTileRead
TerrainLookupJ_at2:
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
    bne TerrainLookupJ_at1
    rts
TerrainLookupJ_at0:
    dey
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    iny
    plx                         ; the slot back
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookupJ_at2


; @original TerrainLookupAltJ 6B:960B
; WHAT IT DOES: TerrainLookupJ, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y,
; as the original has it, not the high (a byte add; it cannot be a word add).
; The same code as TerrainLookupAlt; this overlay's probe table is at $D9A2.
; Entry and exit: as TerrainLookupJ.
TerrainLookupAltJ:
.a8
.i8
    pha
    jsr TerrainLookupJ
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesJ,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
TerrainLookupAltJ_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAltJ_at0
    beq TerrainLookupAltJ_at0
    phx                         ; the slot kept, X doubled for the words
    txa
    asl a
    tax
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
    plx                         ; the slot back
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAltJ_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAltJ_at1:
    ply
TerrainLookupAltJ_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAltJ_at2
    rts
TerrainLookupAltJ_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAltJ_at3


; @original TerrainLookupK 6B:95AB
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object: the
; attribute, and how far into the tile, for each. A column marked as absent reads as nothing.
; HOW: The probe table gives each column's offsets from the object, and TerrainTileRead
; reads there. Answers go to TileHit, TileDepthX and TileDepthY.
; The same code as TerrainLookup; this overlay's probe table is at $D6C8.
; Entry: A probe, X object. Exit: A 4, N 0, Z 1, C 1, Y 16, X kept, V from the last column's
; read or add. Clobbers zTemp00-0D.
; @disc load scene 5 0 79 81
; @disc ptrs TerrainProbesK 71:D6C8 14
; @disc bytes TerrainProbeDataK 71:D6E4 224
; 16-bit: the column's X and Y offsets are read as words through the pointer and added to the object's words (OBJ_X, OBJ_Y,
; X doubled) by one 16-bit ADC each; a column whose offset's high byte is $80 is tested first, and its V (the original's
; add of the low bytes) is reproduced by that one byte add.
; ABOUT THE PORT: the probe table's words are native addresses of this file's copy of the probe data; the words of a slot (OBJ_X, OBJ_Y) are read with X doubled
; (saved on the stack for the column, X given back before the terrain read); the original's TerrainTileRead is this file's.
TerrainLookupK:
.a8
.i8
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesK,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
TerrainLookupK_at1:
    phx                         ; the slot kept, X doubled for the words
    txa
    asl a
    tax
    iny
    lda (<zTemp0C),y
    cmp #$80
    beq TerrainLookupK_at0
    dey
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
    plx                         ; the slot back
    phy
    CALL TerrainTileRead
TerrainLookupK_at2:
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
    bne TerrainLookupK_at1
    rts
TerrainLookupK_at0:
    dey
    lda (<zTemp0C),y
    clc
    adc OBJ_X,x
    iny
    plx                         ; the slot back
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    lda #$00
    bra TerrainLookupK_at2


; @original TerrainLookupAltK 6B:960B
; WHAT IT DOES: TerrainLookupK, then a second look at each column that found floor: eight
; pixels above it, and if that too is solid the floor bits come off the column's answer.
; HOW: The same probe's offsets. The second add at $9657 goes back into the low byte of Y,
; as the original has it, not the high (a byte add; it cannot be a word add).
; The same code as TerrainLookupAlt; this overlay's probe table is at $D6C8.
; Entry and exit: as TerrainLookupK.
TerrainLookupAltK:
.a8
.i8
    pha
    jsr TerrainLookupK
    pla
    asl a
    tay
    rep #$20
    .a16
    lda TerrainProbesK,y
    sta <zTemp0C
    sep #$20
    .a8
    ldy #$00
    sty <zTemp0A
TerrainLookupAltK_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bmi TerrainLookupAltK_at0
    beq TerrainLookupAltK_at0
    phx                         ; the slot kept, X doubled for the words
    txa
    asl a
    tax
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
    plx                         ; the slot back
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL TerrainTileRead
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAltK_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAltK_at1:
    ply
TerrainLookupAltK_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    bne TerrainLookupAltK_at2
    rts
TerrainLookupAltK_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAltK_at3
