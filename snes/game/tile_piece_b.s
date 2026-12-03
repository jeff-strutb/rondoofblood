; Original asm/rondo/object/tile_piece_b.s converted for the SA-1: the scenery pieces drawn from a tile script of fifteen stage overlays
; (the secret stages and Stages 09 to 10), each as TilePieceObject072A with its own overlay's record table. Conventions: snes/game/player_input.s's head.
; A piece in a later state goes on to its overlay's TilePieceInRange (a name the original lacks outside overlay 072A: the same code at
; 70:A860), written out here for each overlay because its draw and its table are the overlay's own.

.p816
.include "state.inc"

.export TilePieceObject05CA, TilePieceInRange05CA
.export TilePieceObject088A, TilePieceInRange088A
.export TilePieceObject09EA, TilePieceInRange09EA
.export TilePieceObject0B4A, TilePieceInRange0B4A
.export TilePieceObject0CAA, TilePieceInRange0CAA
.export TilePieceObject0E0A, TilePieceInRange0E0A
.export TilePieceObject0EBA, TilePieceInRange0EBA
.export TilePieceObject0F6A, TilePieceInRange0F6A
.export TilePieceObject101A, TilePieceInRange101A
.export TilePieceObject117A, TilePieceInRange117A
.export TilePieceObject12DA, TilePieceInRange12DA
.export TilePieceObject13FA, TilePieceInRange13FA
.export TilePieceObject161A, TilePieceInRange161A
.export TilePieceObject16CA, TilePieceInRange16CA
.export TilePieceObject18DA, TilePieceInRange18DA

.segment "CODE"
.a8
.i8


; @original TilePieceObject05CA 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Secret stage 02), as TilePieceObject072A with this ; overlay's tile piece records at $AE61. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange05CA.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (AE61: 16 bytes per start
; argument) and the entry table (AE70) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 22, 24).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange05CA.
; @disc load scene 5 0 22 24
; @disc bytes TilePieceObject05CARecords 70:AE61 159
TilePieceObject05CA:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange05CA
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject05CA_at0
    JUMP VecClearObject
TilePieceObject05CA_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject05CARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject05CARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject05CARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange05CA 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece05CA from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece05CA (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece05CA ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece05CA.
TilePieceInRange05CA:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece05CA
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject05CARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject05CARecords+15,y
    beq @beyond
    JUMP HitTilePiece05CA
@beyond:
    rts

; @original TilePieceObject088A 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Secret stage 04), as TilePieceObject072A with this ; overlay's tile piece records at $C222. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange088A.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (C222: 16 bytes per start
; argument) and the entry table (C231) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 31, 33).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange088A.
; @disc load scene 5 0 31 33
; @disc bytes TilePieceObject088ARecords 71:C222 159
TilePieceObject088A:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange088A
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject088A_at0
    JUMP VecClearObject
TilePieceObject088A_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject088ARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject088ARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject088ARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange088A 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece088A from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece088A (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece088A ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece088A.
TilePieceInRange088A:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece088A
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject088ARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject088ARecords+15,y
    beq @beyond
    JUMP HitTilePiece088A
@beyond:
    rts

; @original TilePieceObject09EA 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Secret stage 05), as TilePieceObject072A with this ; overlay's tile piece records at $BCE2. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange09EA.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (BCE2: 16 bytes per start
; argument) and the entry table (BCF1) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 37, 39).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange09EA.
; @disc load scene 5 0 37 39
; @disc bytes TilePieceObject09EARecords 70:BCE2 159
TilePieceObject09EA:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange09EA
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject09EA_at0
    JUMP VecClearObject
TilePieceObject09EA_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject09EARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject09EARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject09EARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange09EA 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece09EA from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece09EA (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece09EA ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece09EA.
TilePieceInRange09EA:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece09EA
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject09EARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject09EARecords+15,y
    beq @beyond
    JUMP HitTilePiece09EA
@beyond:
    rts

; @original TilePieceObject0B4A 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Secret stage 06), as TilePieceObject072A with this ; overlay's tile piece records at $B36F. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange0B4A.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (B36F: 16 bytes per start
; argument) and the entry table (B36E) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 43, 45).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange0B4A.
; @disc load scene 5 0 43 45
; @disc bytes TilePieceObject0B4ARecords 70:B36E 145
TilePieceObject0B4A:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange0B4A
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject0B4A_at0
    JUMP VecClearObject
TilePieceObject0B4A_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject0B4ARecords+1,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject0B4ARecords+2,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject0B4ARecords+3,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange0B4A 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece0B4A from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece0B4A (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece0B4A ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece0B4A.
TilePieceInRange0B4A:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece0B4A
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject0B4ARecords+4,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject0B4ARecords,y
    beq @beyond
    JUMP HitTilePiece0B4A
@beyond:
    rts

; @original TilePieceObject0CAA 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Secret stage 07), as TilePieceObject072A with this ; overlay's tile piece records at $AE9D. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange0CAA.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (AE9D: 16 bytes per start
; argument) and the entry table (AEBC) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 49, 51).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange0CAA.
; @disc load scene 5 0 49 51
; @disc bytes TilePieceObject0CAARecords 70:AE9D 175
TilePieceObject0CAA:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange0CAA
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject0CAA_at0
    JUMP VecClearObject
TilePieceObject0CAA_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject0CAARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject0CAARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject0CAARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange0CAA 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece0CAA from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece0CAA (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece0CAA ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece0CAA.
TilePieceInRange0CAA:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece0CAA
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject0CAARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject0CAARecords+31,y
    beq @beyond
    JUMP HitTilePiece0CAA
@beyond:
    rts

; @original TilePieceObject0E0A 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Secret stage 08), as TilePieceObject072A with this ; overlay's tile piece records at $AEF4. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange0E0A.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (AEF4: 16 bytes per start
; argument) and the entry table (AF03) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 55, 57).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange0E0A.
; @disc load scene 5 0 55 57
; @disc bytes TilePieceObject0E0ARecords 70:AEF4 159
TilePieceObject0E0A:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange0E0A
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject0E0A_at0
    JUMP VecClearObject
TilePieceObject0E0A_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject0E0ARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject0E0ARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject0E0ARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange0E0A 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece0E0A from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece0E0A (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece0E0A ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece0E0A.
TilePieceInRange0E0A:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece0E0A
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject0E0ARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject0E0ARecords+15,y
    beq @beyond
    JUMP HitTilePiece0E0A
@beyond:
    rts

; @original TilePieceObject0EBA 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Stage 09), as TilePieceObject072A with this ; overlay's tile piece records at $AF1D. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange0EBA.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (AF1D: 16 bytes per start
; argument) and the entry table (AF3C) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 58, 60).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange0EBA.
; @disc load scene 5 0 58 60
; @disc bytes TilePieceObject0EBARecords 70:AF1D 175
TilePieceObject0EBA:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange0EBA
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject0EBA_at0
    JUMP VecClearObject
TilePieceObject0EBA_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject0EBARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject0EBARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject0EBARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange0EBA 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece0EBA from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece0EBA (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece0EBA ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece0EBA.
TilePieceInRange0EBA:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece0EBA
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject0EBARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject0EBARecords+31,y
    beq @beyond
    JUMP HitTilePiece0EBA
@beyond:
    rts

; @original TilePieceObject0F6A 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Secret stage 09), as TilePieceObject072A with this ; overlay's tile piece records at $ADBD. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange0F6A.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (ADBD: 16 bytes per start
; argument) and the entry table (ADBC) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 61, 63).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange0F6A.
; @disc load scene 5 0 61 63
; @disc bytes TilePieceObject0F6ARecords 70:ADBC 145
TilePieceObject0F6A:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange0F6A
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject0F6A_at0
    JUMP VecClearObject
TilePieceObject0F6A_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject0F6ARecords+1,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject0F6ARecords+2,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject0F6ARecords+3,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange0F6A 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece0F6A from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece0F6A (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece0F6A ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece0F6A.
TilePieceInRange0F6A:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece0F6A
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject0F6ARecords+4,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject0F6ARecords,y
    beq @beyond
    JUMP HitTilePiece0F6A
@beyond:
    rts

; @original TilePieceObject101A 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Stage 0A), as TilePieceObject072A with this ; overlay's tile piece records at $B017. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange101A.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (B017: 16 bytes per start
; argument) and the entry table (B046) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 64, 66).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange101A.
; @disc load scene 5 0 64 66
; @disc bytes TilePieceObject101ARecords 70:B017 191
TilePieceObject101A:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange101A
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject101A_at0
    JUMP VecClearObject
TilePieceObject101A_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject101ARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject101ARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject101ARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange101A 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece101A from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece101A (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece101A ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece101A.
TilePieceInRange101A:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece101A
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject101ARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject101ARecords+47,y
    beq @beyond
    JUMP HitTilePiece101A
@beyond:
    rts

; @original TilePieceObject117A 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Stage 0B), as TilePieceObject072A with this ; overlay's tile piece records at $B073. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange117A.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (B073: 16 bytes per start
; argument) and the entry table (B0B2) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 70, 72).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange117A.
; @disc load scene 5 0 70 72
; @disc bytes TilePieceObject117ARecords 70:B073 207
TilePieceObject117A:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange117A
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject117A_at0
    JUMP VecClearObject
TilePieceObject117A_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject117ARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject117ARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject117ARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange117A 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece117A from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece117A (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece117A ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece117A.
TilePieceInRange117A:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece117A
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject117ARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject117ARecords+63,y
    beq @beyond
    JUMP HitTilePiece117A
@beyond:
    rts

; @original TilePieceObject12DA 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Stage 0C), as TilePieceObject072A with this ; overlay's tile piece records at $AEDF. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange12DA.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (AEDF: 16 bytes per start
; argument) and the entry table (AEFE) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 73, 75).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange12DA.
; @disc load scene 5 0 73 75
; @disc bytes TilePieceObject12DARecords 70:AEDF 175
TilePieceObject12DA:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange12DA
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject12DA_at0
    JUMP VecClearObject
TilePieceObject12DA_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject12DARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject12DARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject12DARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange12DA 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece12DA from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece12DA (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece12DA ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece12DA.
TilePieceInRange12DA:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece12DA
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject12DARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject12DARecords+31,y
    beq @beyond
    JUMP HitTilePiece12DA
@beyond:
    rts

; @original TilePieceObject13FA 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Secret stage 0C), as TilePieceObject072A with this ; overlay's tile piece records at $AEA7. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange13FA.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (AEA7: 16 bytes per start
; argument) and the entry table (AEC6) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 76, 78).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange13FA.
; @disc load scene 5 0 76 78
; @disc bytes TilePieceObject13FARecords 70:AEA7 175
TilePieceObject13FA:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange13FA
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject13FA_at0
    JUMP VecClearObject
TilePieceObject13FA_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject13FARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject13FARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject13FARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange13FA 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece13FA from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece13FA (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece13FA ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece13FA.
TilePieceInRange13FA:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece13FA
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject13FARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject13FARecords+31,y
    beq @beyond
    JUMP HitTilePiece13FA
@beyond:
    rts

; @original TilePieceObject161A 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Stage 0E), as TilePieceObject072A with this ; overlay's tile piece records at $B0A3. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange161A.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (B0A3: 16 bytes per start
; argument) and the entry table (B0F2) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 79, 81).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange161A.
; @disc load scene 5 0 79 81
; @disc bytes TilePieceObject161ARecords 70:B0A3 223
TilePieceObject161A:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange161A
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject161A_at0
    JUMP VecClearObject
TilePieceObject161A_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject161ARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject161ARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject161ARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange161A 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece161A from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece161A (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece161A ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece161A.
TilePieceInRange161A:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece161A
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject161ARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject161ARecords+79,y
    beq @beyond
    JUMP HitTilePiece161A
@beyond:
    rts

; @original TilePieceObject16CA 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Secret stage 0E), as TilePieceObject072A with this ; overlay's tile piece records at $AE7D. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange16CA.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (AE7D: 16 bytes per start
; argument) and the entry table (AEBC) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 82, 84).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange16CA.
; @disc load scene 5 0 82 84
; @disc bytes TilePieceObject16CARecords 70:AE7D 207
TilePieceObject16CA:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange16CA
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject16CA_at0
    JUMP VecClearObject
TilePieceObject16CA_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject16CARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject16CARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject16CARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange16CA 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece16CA from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece16CA (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece16CA ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece16CA.
TilePieceInRange16CA:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece16CA
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject16CARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject16CARecords+63,y
    beq @beyond
    JUMP HitTilePiece16CA
@beyond:
    rts

; @original TilePieceObject18DA 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script (Stage 10), as TilePieceObject072A with this ; overlay's tile piece records at $AE85. In its first state the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it
; loads its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies the record's two half sizes into its hit box and draws the tile
; script the record's third byte (plus OBJ_WORK_D) names. In later states TilePieceInRange18DA.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript; the record table of this overlay (AE85: 16 bytes per start
; argument) and the entry table (AEC4) are one @disc table of this file from the disc image of this overlay (stage's load: scene 5, 0, 85, 87).
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange18DA.
; @disc load scene 5 0 85 87
; @disc bytes TilePieceObject18DARecords 70:AE85 207
TilePieceObject18DA:
.a8
.i8
    lda OBJ_STATE,x
    bne TilePieceInRange18DA
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    and <zField8F
    beq TilePieceObject18DA_at0
    JUMP VecClearObject
TilePieceObject18DA_at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject18DARecords,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject18DARecords+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject18DARecords+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceInRange18DA 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes
; straight on to the table entry (DrawTilePiece18DA from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and
; any other high Y not at all. The original has no name for this address in this overlay (it is TilePieceInRange072A's code).
; HOW: OBJ_X and OBJ_Y read as 16-bit words, Y doubled from X (X's high byte by BIT #$FF00; Y's high byte 0, 1 or $FF as the word ranges below $0100, $0100-$013F, $FFC0 up: the original's three high-byte cases with their low-byte limits); the draw is DrawTilePiece18DA (JUMP) or, from $A890, its second part
; written out here against this file's table, ending in HitTilePiece18DA ($A8A8) unless the entry is zero (the return at $A8ED).
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece18DA.
TilePieceInRange18DA:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    bne @draw
    rep #$20
.a16
    lda OBJ_Y,y
    cmp #$0100
    sep #$20
.a8
    bcc @from_table
    rep #$20
.a16
    cmp #$0140
    sep #$20
.a8
    bcc @draw
    rep #$20
.a16
    cmp #$FFC0
    sep #$20
.a8
    bcs @draw
    rts
@draw:
    JUMP DrawTilePiece18DA
@from_table:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda TilePieceObject18DARecords+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda TilePieceObject18DARecords+63,y
    beq @beyond
    JUMP HitTilePiece18DA
@beyond:
    rts
