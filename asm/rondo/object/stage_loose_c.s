; @routine 101A:0A8 HitTilePiece101A
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece101A goes on: it is not
; hit-tested for 24 frames, draws the tile script of its item (the table at $B019 by OBJ_WORK_E) plus OBJ_WORK_D
; plus 1, and runs into BounceThenOpen101A (Stage 0A's overlay).
; HOW: Two table reads, an add and DrawTileScript.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece101AItems = $B019 ; the item of each piece, by OBJ_WORK_E
HitTilePiece101A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece101AItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 101A:0BC BounceThenOpen101A
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in Stage 0A's overlay, with its tables at $B016: a hit piece bounces a few times
; (sound $19 and a debris burst), then notes itself broken in zField8F and becomes what it holds.
; HOW: The same instructions as BounceThenOpen117A but for the table addresses.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen101ACounts = $B016 ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen101A:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen101ACounts,y
    bcs BounceThenOpen101A_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen101ACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen101ACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen101A_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen101ACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 101F:027 GateLaterStates101F
; @run 71:D027
; WHAT IT DOES: The states of Stage 0A's gate after the first (GateStates101E): in state 1, once OBJ_WORK_E is 3,
; goes on to state 2; in state 2 falls by gravity until its Y high byte is 2 or more, then goes on a state; in any
; other state does nothing.
; HOW: DEC A on the state, compares, ApplyGravity and ApplyVelocityY.
; WAITS: no.
; Entry: X the object, A its state (not 0). Exit: A, N and Z from the last count or load; after state 2's move C
; from the compare of the Y high byte.
GateLaterStates101F:
    dec a
    bne GateLaterStates101F_at0
    lda a:OBJ_WORK_E,x
    cmp #$03
    bne StartMarkerLeft101F+31
GateLaterStates101F_at1:
    inc a:OBJ_STATE,x
    rts
GateLaterStates101F_at0:
    dec a
    bne StartMarkerLeft101F+31
    jsr VecApplyGravity
    jsr VecApplyVelocityY
    lda a:OBJ_Y_HI,x
    cmp #$02
    bcc StartMarkerLeft101F+31
    bra GateLaterStates101F_at1

; @routine 117A:0A8 HitTilePiece117A
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece117A goes on: it is not
; hit-tested for 24 frames, draws the tile script of its item (the table at $B075 by OBJ_WORK_E) plus OBJ_WORK_D
; plus 1, and runs into BounceThenOpen117A (Stage 0B's overlay).
; HOW: Two table reads, an add and DrawTileScript.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece117AItems = $B075 ; the item of each piece, by OBJ_WORK_E
HitTilePiece117A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece117AItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 12DA:0A8 HitTilePiece12DA
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece12DA goes on: it is not
; hit-tested for 24 frames, draws the tile script of its item (the table at $AEE1 by OBJ_WORK_E) plus OBJ_WORK_D
; plus 1, and runs into BounceThenOpen12DA (Stage 0C's overlay).
; HOW: Two table reads, an add and DrawTileScript.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece12DAItems = $AEE1 ; the item of each piece, by OBJ_WORK_E
HitTilePiece12DA:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece12DAItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript

; @routine 12DA:0BC BounceThenOpen12DA
; @run 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in Stage 0C's overlay, with its tables at $AEDE: a hit piece bounces a few times
; (sound $19 and a debris burst), then notes itself broken in zField8F and becomes what it holds.
; HOW: The same instructions as BounceThenOpen117A but for the table addresses.
; WAITS: no.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen12DACounts = $AEDE ; bounces by piece; 5 on, what it becomes; 6 on, the speeds
BounceThenOpen12DA:
    lda #$19
    jsr VecSoundCommand
    lda #$01
    jsr StartDebrisBurst
    ldy a:OBJ_WORK_E,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    cmp a:BounceThenOpen12DACounts,y
    bcs BounceThenOpen12DA_at0
    lda a:OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc a:OBJ_WORK_E,x
    tay
    lda a:BounceThenOpen12DACounts+6,y
    sta a:OBJ_VX_HI,x
    lda a:BounceThenOpen12DACounts+7,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts
BounceThenOpen12DA_at0:
    ldy a:OBJ_START_ARG,x
    jsr BitMaskFromIndex
    ora z:zField8F
    sta z:zField8F
    ldy a:OBJ_WORK_E,x
    lda a:BounceThenOpen12DACounts+5,y
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 161A:0A8 HitTilePiece161A
; @run 70:A8A8
; @stop A8BC
; WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece161A goes on: it is not
; hit-tested for 24 frames, draws the tile script of its item (the table at $B0A5 by OBJ_WORK_E) plus OBJ_WORK_D
; plus 1, and runs into BounceThenOpen161A (Stage 0E's overlay).
; HOW: Two table reads, an add and DrawTileScript.
; WAITS: no.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece161AItems = $B0A5 ; the item of each piece, by OBJ_WORK_E
HitTilePiece161A:
    lda #$18
    sta a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_E,x
    lda a:HitTilePiece161AItems,y
    clc
    adc a:OBJ_WORK_D,x
    inc a
    cly
    jsr VecDrawTileScript
