; Where each object's hitbox lies: asm/rondo/object/hitbox_position.s converted for the SA-1. Conventions:
; snes/game/player_input.s's head; an object's X and Y are words reached with the slot doubled, here kept in
; Y beside the slot in X (Y is pushed and pulled back: the original keeps it).

.p816
.include "state.inc"

.export ComputeHitboxPositions, ComputeHitboxPositionsLong

.segment "CODE"
.a8
.i8

; @original ComputeHitboxPositions 6B:9413
; WHAT IT DOES: Works out where the hitbox centre of each of the first sixteen objects lies: its position plus
; the hitbox's offset, the X offset turned round when the object faces left. An object without a hitbox is
; passed over and its entry left as it was.
; HOW: Per object, the X offset (negated when facing left) is sign extended to 16 bits and added to the word OBJ_X in one 16-bit
; add; its low byte goes to HitboxXLo and its high byte (xba) to HitboxHi; then the Y offset the same way to HitboxYLo, its high
; byte ORed into HitboxHi. Flags: the add's Z and A differ from the original and nothing reads them (the loop's compare sets N Z C). The words of OBJ_X and OBJ_Y by Y, which
; runs at twice X. At the end the compare is made again, since pulling Y took its flags (the loop's last
; compare is the exit's: X $10, N 0, Z 1, C 1). Also 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: A the last value the loop had in A, X $10, N 0, Z 1, C 1. Y kept.
ComputeHitboxPositions:
.a8
.i8
    phy
    ldx #$00
    ldy #$00
@next:
    lda OBJ_HITBOX_ON,x
    beq @skip
    lda OBJ_FACING_LEFT,x
    beq @facing_right
    lda OBJ_HITBOX_DX,x
    eor #$FF
    inc a
    bra @x_offset
@facing_right:
    lda OBJ_HITBOX_DX,x
@x_offset:
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc @x_offset_positive
    ora #$FF00
@x_offset_positive:
    clc
    adc OBJ_X,y
    sep #$20
.a8
    sta HitboxXLo,x
    xba
    sta HitboxHi,x
    lda OBJ_HITBOX_DY,x
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc @y_offset_positive
    ora #$FF00
@y_offset_positive:
    clc
    adc OBJ_Y,y
    sep #$20
.a8
    sta HitboxYLo,x
    xba
    ora HitboxHi,x
    sta HitboxHi,x
@skip:
    inx
    iny
    iny
    cpx #$10
    bcc @next
    ply
    cpx #$10
    rts

; @original ComputeHitboxPositionsLong 6B:9725
; WHAT IT DOES: ComputeHitboxPositions in 05BF's group of stage overlays: the hitbox centres of the first sixteen objects.
; HOW: The same instructions as ComputeHitboxPositions: the words of OBJ_X and OBJ_Y by Y, which runs at twice X (Y pushed and pulled back,
; the loop's last compare made again). 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: as ComputeHitboxPositions.
ComputeHitboxPositionsLong:
.a8
.i8
    phy
    ldx #$00
    ldy #$00
@next:
    lda OBJ_HITBOX_ON,x
    beq @skip
    lda OBJ_FACING_LEFT,x
    beq @facing_right
    lda OBJ_HITBOX_DX,x
    eor #$FF
    inc a
    bra @x_offset
@facing_right:
    lda OBJ_HITBOX_DX,x
@x_offset:
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc @x_offset_positive
    ora #$FF00
@x_offset_positive:
    clc
    adc OBJ_X,y
    sep #$20
.a8
    sta HitboxXLo,x
    xba
    sta HitboxHi,x
    lda OBJ_HITBOX_DY,x
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc @y_offset_positive
    ora #$FF00
@y_offset_positive:
    clc
    adc OBJ_Y,y
    sep #$20
.a8
    sta HitboxYLo,x
    xba
    ora HitboxHi,x
    sta HitboxHi,x
@skip:
    inx
    iny
    iny
    cpx #$10
    bcc @next
    ply
    cpx #$10
    rts
