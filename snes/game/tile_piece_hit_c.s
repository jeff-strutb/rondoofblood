; A hit on a tile piece, the code at $A8A8 of the bank $70 object overlays (asm/rondo/object/tile_piece_hit_c.s): the same
; instructions in each, reading that overlay's piece records. Conventions: snes/game/CONVENTIONS.md; house style
; snes/game/object_loop.s. Each overlay's records are read from the disc as a @disc table local to this file, from the byte
; before the table (the hit count of the record at offset -1) for 128 bytes (eight records of 16).

.p816
.include "state.inc"
.include "huc.inc"

.export HitTilePiece025A, HitTilePiece051A, HitTilePiece07DA, HitTilePiece093A, HitTilePiece0A9A, HitTilePiece0BFA, HitTilePiece0D5A

.segment "CODE"
.a8
.i8

; The hit's work after DrawTileScript, for the overlays whose C runs on in this file: `rec` the label of the table
; (its first byte is the hit count at record -1, so record byte k is rec+1+k). X the object.
.macro TILE_PIECE_BREAK rec
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp rec,y                   ; the record's hit count (record -1)
    bcs @all_hits
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    lda rec+6,y                 ; the hit's speeds (record +5, +6): VX high, VY high
    pha
    lda rec+7,y
    pha
    txa                         ; Y := the slot doubled for the words OBJ_VX, OBJ_VY
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    pla
    sta OBJ_VX+1,y
    CALL VecApplyVelocity
    rts
@all_hits:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda rec+5,y                 ; the record's kind (record +4)
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    phx                         ; X doubled for the words, back after
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts
.endmacro

; @original HitTilePiece025A 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script drawn at
; the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts the hit;
; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in zField8F,
; turns into the record's kind and stops (Stage 00's overlay, its records at PieceRecords025A).
; HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
; ApplyVelocity, or BitMaskFromIndex and stores. The words OBJ_VX, OBJ_VY are reached by the slot doubled.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc load stage 0
; @disc bytes PieceRecords025A_Table 70:AE9A 128
HitTilePiece025A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda PieceRecords025A_Table+3,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript
    TILE_PIECE_BREAK PieceRecords025A_Table

; @original HitTilePiece051A 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script drawn at
; the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts the hit;
; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in zField8F,
; turns into the record's kind and stops (Stage 02's overlay, its records at PieceRecords051A).
; HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
; ApplyVelocity, or BitMaskFromIndex and stores. The words OBJ_VX, OBJ_VY are reached by the slot doubled.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc load stage 2
; @disc bytes PieceRecords051A_Table 70:B07E 128
HitTilePiece051A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda PieceRecords051A_Table+3,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript
    TILE_PIECE_BREAK PieceRecords051A_Table

; @original HitTilePiece07DA 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script drawn at
; the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts the hit;
; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in zField8F,
; turns into the record's kind and stops (Stage 04's overlay, its records at PieceRecords07DA).
; HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
; ApplyVelocity, or BitMaskFromIndex and stores. The words OBJ_VX, OBJ_VY are reached by the slot doubled.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc load stage 4
; @disc bytes PieceRecords07DA_Table 71:D39A 128
HitTilePiece07DA:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda PieceRecords07DA_Table+3,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript
    TILE_PIECE_BREAK PieceRecords07DA_Table

; @original HitTilePiece093A 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script drawn at
; the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts the hit;
; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in zField8F,
; turns into the record's kind and stops (Stage 05's overlay, its records at PieceRecords093A).
; HOW: A store and DrawTileScript, then on into BreakPieceByCount093A at $A8BC (another file's routine: JUMP).
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc load stage 5
; @disc bytes PieceRecords093A_Table 70:B3A7 128
HitTilePiece093A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda PieceRecords093A_Table+3,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript
    JUMP BreakPieceByCount093A

; @original HitTilePiece0A9A 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script drawn at
; the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts the hit;
; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in zField8F,
; turns into the record's kind and stops (Stage 06's overlay, its records at PieceRecords0A9A).
; HOW: A store and DrawTileScript, then on into DebrisFlightStep0A9A at $A8BC (another file's routine: JUMP).
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc load stage 6
; @disc bytes PieceRecords0A9A_Table 70:B677 128
HitTilePiece0A9A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda PieceRecords0A9A_Table+3,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript
    JUMP DebrisFlightStep0A9A

; @original HitTilePiece0BFA 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script drawn at
; the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts the hit;
; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in zField8F,
; turns into the record's kind and stops (Stage 07's overlay, its records at PieceRecords0BFA).
; HOW: A store and DrawTileScript, then on into DebrisFlightStep0BFA at $A8BC (another file's routine: JUMP).
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc load stage 7
; @disc bytes PieceRecords0BFA_Table 70:B036 128
HitTilePiece0BFA:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda PieceRecords0BFA_Table+3,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript
    JUMP DebrisFlightStep0BFA

; @original HitTilePiece0D5A 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script drawn at
; the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts the hit;
; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in zField8F,
; turns into the record's kind and stops (Stage 08's overlay, its records at PieceRecords0D5A).
; HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
; ApplyVelocity, or BitMaskFromIndex and stores. The words OBJ_VX, OBJ_VY are reached by the slot doubled.
; Entry: X the object. Exit: X kept; no caller reads more.
; @disc load stage 8
; @disc bytes PieceRecords0D5A_Table 70:B01B 128
HitTilePiece0D5A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda PieceRecords0D5A_Table+3,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript
    TILE_PIECE_BREAK PieceRecords0D5A_Table
