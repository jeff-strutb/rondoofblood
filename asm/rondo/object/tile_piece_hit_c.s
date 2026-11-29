; A hit on a tile piece, the code at $A8A8 of the bank $70 object overlays: the same instructions in each, reading
; that overlay's piece records. See src/rondo/object/tile_piece_hit_c.c.

; @routine 025A:0A8 HitTilePiece025A
; @run 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
; drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
; the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
; zField8F, turns into the record's kind and stops (Stage 00's overlay, its records at PieceRecords025A).
; HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
; ApplyVelocity, or BitMaskFromIndex and stores.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
; handler).
HitTilePiece025A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords025A+2,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:PieceRecords025A-1,y
    bcs HitTilePiece025A_all_hits
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:PieceRecords025A+5,y
    sta a:OBJ_VX_HI,x
    lda a:PieceRecords025A+6,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
HitTilePiece025A_all_hits:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords025A+4,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 051A:0A8 HitTilePiece051A
; @run 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
; drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
; the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
; zField8F, turns into the record's kind and stops (Stage 02's overlay, its records at PieceRecords051A).
; HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
; ApplyVelocity, or BitMaskFromIndex and stores.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
; handler).
HitTilePiece051A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords051A+2,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:PieceRecords051A-1,y
    bcs HitTilePiece051A_all_hits
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:PieceRecords051A+5,y
    sta a:OBJ_VX_HI,x
    lda a:PieceRecords051A+6,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
HitTilePiece051A_all_hits:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords051A+4,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 07DA:0A8 HitTilePiece07DA
; @run 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
; drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
; the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
; zField8F, turns into the record's kind and stops (Stage 04's overlay, its records at PieceRecords07DA).
; HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
; ApplyVelocity, or BitMaskFromIndex and stores.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
; handler).
HitTilePiece07DA:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords07DA+2,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:PieceRecords07DA-1,y
    bcs HitTilePiece07DA_all_hits
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:PieceRecords07DA+5,y
    sta a:OBJ_VX_HI,x
    lda a:PieceRecords07DA+6,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
HitTilePiece07DA_all_hits:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords07DA+4,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 093A:0A8 HitTilePiece093A
; @run 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
; drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
; the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
; zField8F, turns into the record's kind and stops (Stage 05's overlay, its records at PieceRecords093A).
; HOW: A store and DrawTileScript, then on into BreakPieceByCount093A at $A8BC; the C goes on through its instructions
; (the same as the other places'): SoundCommand, StartDebrisBurst, table reads, then ApplyVelocity, or
; BitMaskFromIndex and stores.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
; handler).
HitTilePiece093A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords093A+2,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 0A9A:0A8 HitTilePiece0A9A
; @run 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
; drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
; the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
; zField8F, turns into the record's kind and stops (Stage 06's overlay, its records at PieceRecords0A9A).
; HOW: A store and DrawTileScript, then on into DebrisFlightStep0A9A at $A8BC; the C goes on through its instructions
; (the same as the other places'): SoundCommand, StartDebrisBurst, table reads, then ApplyVelocity, or
; BitMaskFromIndex and stores.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
; handler).
HitTilePiece0A9A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords0A9A+2,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 0BFA:0A8 HitTilePiece0BFA
; @run 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
; drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
; the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
; zField8F, turns into the record's kind and stops (Stage 07's overlay, its records at PieceRecords0BFA).
; HOW: A store and DrawTileScript, then on into DebrisFlightStep0BFA at $A8BC; the C goes on through its instructions
; (the same as the other places'): SoundCommand, StartDebrisBurst, table reads, then ApplyVelocity, or
; BitMaskFromIndex and stores.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
; handler).
HitTilePiece0BFA:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords0BFA+2,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 0D5A:0A8 HitTilePiece0D5A
; @run 70:A8A8
; WHAT IT DOES: A hit on the object's tile piece: $18 frames unhittable (OBJ_INVULN_TIMER), the piece's tile script
; drawn at the next frame (the record's script plus OBJ_WORK_D plus 1), sound $19 and a debris burst; OBJ_WORK_D counts
; the hit; under the record's hits it takes that hit's speeds and moves, at them it sets the bit OBJ_START_ARG names in
; zField8F, turns into the record's kind and stops (Stage 08's overlay, its records at PieceRecords0D5A).
; HOW: A store; DrawTileScript, SoundCommand and StartDebrisBurst; table reads by the record and the hit; then
; ApplyVelocity, or BitMaskFromIndex and stores.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller reads more (DrawTilePiece runs on into it at the end of an object's
; handler).
HitTilePiece0D5A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords0D5A+2,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:PieceRecords0D5A-1,y
    bcs HitTilePiece0D5A_all_hits
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:PieceRecords0D5A+5,y
    sta a:OBJ_VX_HI,x
    lda a:PieceRecords0D5A+6,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
HitTilePiece0D5A_all_hits:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:PieceRecords0D5A+4,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts
