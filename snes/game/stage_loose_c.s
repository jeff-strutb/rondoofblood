; Tile pieces and gates of the stages' overlays: asm/rondo/object/stage_loose_c.s converted for the SA-1. Conventions:
; snes/game/CONVENTIONS.md. Each overlay's tables are read from the disc (the @disc lines). Only the high bytes of the doubled-slot
; words (OBJ_VX, OBJ_VY, OBJ_Y) are used, each alone as the original does: byte data, reached with the slot doubled in Y. HitTilePiece117A and HitTilePiece161A run on into
; their overlay's BounceThenOpen (another file's routine): the end of each is a JUMP.

.p816
.include "state.inc"
.include "huc.inc"

.export HitTilePiece101A, BounceThenOpen101A, GateLaterStates101F, HitTilePiece117A, HitTilePiece12DA, BounceThenOpen12DA
.export HitTilePiece161A

; @disc load stage 0xA
; @disc bytes BounceThenOpen101ACounts 70:B016 56 at=HitTilePiece101AItems:3
; @disc load stage 0xB
; @disc bytes HitTilePiece117AItems 70:B075 69
; @disc load stage 0xC
; @disc bytes BounceThenOpen12DACounts 70:AEDE 40 at=HitTilePiece12DAItems:3
; @disc load stage 0xE
; @disc bytes HitTilePiece161AItems 70:B0A5 85

.segment "CODE"
.a8
.i8

; @original HitTilePiece101A 70:A8A8
; WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece101A goes on: it is not
; hit-tested for 24 frames, draws the tile script of its item (the table at $B019 by OBJ_WORK_E) plus OBJ_WORK_D
; plus 1, and runs into BounceThenOpen101A (Stage 0A's overlay).
; HOW: Two table reads, an add and DrawTileScript.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece101A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece101AItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen101A 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in Stage 0A's overlay, with its tables at $B016: a hit piece bounces a few times
; (sound $19 and a debris burst), then notes itself broken in zField8F and becomes what it holds.
; HOW: The same instructions as BounceThenOpen117A but for the table addresses; the velocity high bytes are byte data
; (the original touches no low byte), cleared before the kind is loaded so A, Y, N and Z stay the kind's.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen101A:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen101ACounts,y
    bcs BounceThenOpen101A_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    lda BounceThenOpen101ACounts+6,y
    pha
    lda BounceThenOpen101ACounts+7,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    pla
    sta OBJ_VX+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen101A_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    txa
    asl a
    tay
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    ldy OBJ_WORK_E,x
    lda BounceThenOpen101ACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original GateLaterStates101F 71:D027
; WHAT IT DOES: The states of Stage 0A's gate after the first (GateStates101E): in state 1, once OBJ_WORK_E is 3,
; goes on to state 2; in state 2 falls by gravity until its Y high byte is 2 or more, then goes on a state; in any
; other state does nothing.
; HOW: DEC A on the state, compares, ApplyGravity and ApplyVelocityY.
; Entry: X the object, A its state (not 0). Exit: A, N and Z from the last count or load; after state 2's move C
; from the compare of the Y high byte.
GateLaterStates101F:
.a8
.i8
    dec a
    bne GateLaterStates101F_at0
    lda OBJ_WORK_E,x
    cmp #$03
    bne GateLaterStates101F_ret
GateLaterStates101F_at1:
    inc OBJ_STATE,x
    rts
GateLaterStates101F_at0:
    dec a
    bne GateLaterStates101F_ret
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$02
    bcc GateLaterStates101F_ret
    bra GateLaterStates101F_at1
GateLaterStates101F_ret:
    rts

; @original HitTilePiece117A 70:A8A8
; WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece117A goes on: it is not
; hit-tested for 24 frames, draws the tile script of its item (the table at $B075 by OBJ_WORK_E) plus OBJ_WORK_D
; plus 1, and runs into BounceThenOpen117A (Stage 0B's overlay).
; HOW: Two table reads, an add and DrawTileScript.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece117A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece117AItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript
    JUMP BounceThenOpen117A   ; the original runs on into it (another file)

; @original HitTilePiece12DA 70:A8A8
; WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece12DA goes on: it is not
; hit-tested for 24 frames, draws the tile script of its item (the table at $AEE1 by OBJ_WORK_E) plus OBJ_WORK_D
; plus 1, and runs into BounceThenOpen12DA (Stage 0C's overlay).
; HOW: Two table reads, an add and DrawTileScript.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece12DA:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece12DAItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen12DA 70:A8BC
; WHAT IT DOES: BounceThenOpen117A in Stage 0C's overlay, with its tables at $AEDE: a hit piece bounces a few times
; (sound $19 and a debris burst), then notes itself broken in zField8F and becomes what it holds.
; HOW: The same instructions as BounceThenOpen117A but for the table addresses; the velocity high bytes are byte data
; (the original touches no low byte), cleared before the kind is loaded so A, Y, N and Z stay the kind's.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
; N and Z from the kind.
BounceThenOpen12DA:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen12DACounts,y
    bcs BounceThenOpen12DA_at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    lda BounceThenOpen12DACounts+6,y
    pha
    lda BounceThenOpen12DACounts+7,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    pla
    sta OBJ_VX+1,y
    CALL VecApplyVelocity
    rts
BounceThenOpen12DA_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    txa
    asl a
    tay
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    ldy OBJ_WORK_E,x
    lda BounceThenOpen12DACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original HitTilePiece161A 70:A8A8
; WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece161A goes on: it is not
; hit-tested for 24 frames, draws the tile script of its item (the table at $B0A5 by OBJ_WORK_E) plus OBJ_WORK_D
; plus 1, and runs into BounceThenOpen161A (Stage 0E's overlay).
; HOW: Two table reads, an add and DrawTileScript.
; Entry: X the object. Exit: as BounceThenOpen leaves it.
HitTilePiece161A:
.a8
.i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece161AItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript
    JUMP BounceThenOpen161A   ; the original runs on into it (another file)

