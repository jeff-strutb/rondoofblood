; Object calls, calls_b32: asm/rondo/object/calls_b32.s converted for the SA-1 (8 routines).
.p816
.include "state.inc"
.export ThrownPiece072B, RiderOfSlot0_088C, LiftWhenRoute0EBB, NoteBellPositions0EBC, ShardUpThenRest0F6D, FlyUntilHit101C
.export SpewAndSettle12DA, DripSpawner161B

.segment "CODE"
.a8
.i8






; @original ThrownPiece072B 70:B081
; WHAT IT DOES: Placed at the slot OBJ_WORK_D names, thrown at random, then given a random course.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; The first two speeds set only a high byte (8-bit, Y doubled); OBJ_VX and OBJ_VY then each take one table word by 16-bit load and store (X doubled, pushed and pulled back).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 25 27
; @disc bytes ThrownPiece072BDrifts 70:B0E1 25
; @disc bytes ThrownPiece072BRises 70:B0E9 17
ThrownPiece072B:
.a8
.i8
    ldy OBJ_WORK_D,x
    CALL VecCopyObjectPlaceBack
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$18
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    CALL VecNextRandom
    and #$03
    inc a
    sta OBJ_WORK_E,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ThrownPiece072BDrifts,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ThrownPiece072BRises,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_LOOP_FLAGS,x
    ora #$02
    sta OBJ_LOOP_FLAGS,x
    inc OBJ_STATE,x
    rts

; @original RiderOfSlot0_088C 70:BBFB
; WHAT IT DOES: Frame by the start argument; for 4 it rides slot 0, lit near the middle, until struck or the screen ends.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Only the low bytes of OBJ_Y and OBJ_X are copied from slot 0 (the high bytes stay, as the original), and the low byte of OBJ_X is compared with $90 and $70: 8-bit accesses, Y doubled.
; Entry: X object. Exit: no caller reads a register after it.
RiderOfSlot0_088C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
@at0:
    lda OBJ_START_ARG,x
    cmp #$04
    bne @at1
    lda HitAttackFlags
    dec a
    beq @at2
    txa
    asl a
    tay
    lda OBJ_Y+0
    sta OBJ_Y,y
    lda OBJ_X+0
    sta OBJ_X,y
    cmp #$90
    bcs @at3
    cmp #$70
    bcc @at3
    lda #$04
    sta OBJ_FRAME,x
    bra @at1
@at3:
    stz OBJ_FRAME,x
@at1:
    lda <zField83
    beq @at4
@at2:
    JUMP VecClearObject
@at4:
    rts

; @original LiftWhenRoute0EBB 70:B1EB
; WHAT IT DOES: Waits for the route to be set, then (sound $C8) sinks $20 counts and goes.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; OBJ_Y's low byte alone is counted up twice (no carry into the high byte, as the original): 8-bit, X doubled and put back.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
LiftWhenRoute0EBB:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$14
    sta StageVramBuffer+2
    lda #$20
    sta OBJ_WORK_D,x
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$05
    sta OBJ_FRAME,x
    lda #$88
    sta OBJ_SPRITE_ATTR,x
@at2:
    rts
@at0:
    dec a
    bne @at1
    lda <zField8C
    beq @at2
    lda #$C8
    CALL VecSoundCommand
    inc OBJ_STATE,x
    rts
@at1:
    phx
    txa
    asl a
    tax
    inc OBJ_Y,x
    inc OBJ_Y,x
    plx
    dec OBJ_WORK_D,x
    bpl @at2
    JUMP VecClearObject

; @original NoteBellPositions0EBC 70:BDA9
; WHAT IT DOES: Notes (OBJ_WORK_K of slots $11 and $13) when it passes under the places they stand for.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Slot 0's OBJ_Y is compared with 1 as one word (16-bit compare, equality: the same branch; A, Z differ and the next load sets them); the other tests read single halves of OBJ_X and OBJ_Y (8-bit).
; Entry: X object. Exit: no caller reads a register after it.
NoteBellPositions0EBC:
.a8
.i8
    CALL LoadFrameByArgSet6_0EBB
    lda <zGameSubMode
    cmp #$04
    bne @s1
    JUMP ReturnOnly0EBC5A8
@s1:
    rep #$20
.a16
    lda OBJ_Y
    cmp #$0001
    sep #$20
.a8
    beq @s3
    JUMP ReturnOnly0EBC5A8
@s3:
    lda OBJ_WORK_K+$11
    bne @at0
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    bne @at0
    lda OBJ_X,y
    cmp #$68
    bcc @at0
    cmp #$70
    bcs @at0
    inc OBJ_WORK_K+$11
@at0:
    lda OBJ_KIND+$13
    lda OBJ_WORK_K+$13
    bne @at1
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    bne @at1
    lda OBJ_X+39
    bne @at1
    lda OBJ_X,y
    sec
    sbc OBJ_X+38
    clc
    adc #$08
    cmp #$10
    bcs @at1
    inc OBJ_WORK_K+$13
@at1:
    rts

; @original ShardUpThenRest0F6D 71:C4B6
; WHAT IT DOES: A shard thrown up at one of four speeds; falling fast, becomes kind $83.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; OBJ_VY's high byte is set first and tested for sign and zero (both flags are read, so 8-bit on that byte); OBJ_VY and OBJ_VX are then set from table words and later cleared by 16-bit stores.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 61 63
; @disc bytes ShardUpThenRest0F6DRises 71:C513 16
; @disc bytes ShardUpThenRest0F6DDrifts 71:C51B 8
ShardUpThenRest0F6D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ShardUpThenRest0F6DRises,y
    sta OBJ_VY,x
    lda ShardUpThenRest0F6DDrifts,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    lda #$04
    sta OBJ_FRAME,x
    rts
@at0:
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    bmi @at1
    beq @at1
    lda #$83
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
.a8
@at1:
    rts

; @original FlyUntilHit101C 70:BD80
; WHAT IT DOES: Flies; hit by the player, speeds off by the offset from slot 0 (state on) or, struck, falls back (state 3).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; The first branch makes only the speeds' high bytes from differences of low bytes (8-bit); the second sets OBJ_VX from a table word and clears OBJ_VY by 16-bit stores (X doubled, pushed and pulled back).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 10
; @disc bytes FlyUntilHit101CSpeeds 70:BD7C 4
FlyUntilHit101C:
.a8
.i8
    CALL VecApplyVelocityX
    lda OBJ_HIT_STATUS,x
    and #$80
    bne @at0
    lda OBJ_HIT_TAKEN,x
    bne @lb1
    brl @at1
@lb1:
    txa
    asl a
    tay
    lda OBJ_X,y
    sec
    sbc OBJ_X+0
    sta OBJ_VX+1,y
    lda OBJ_Y,y
    sec
    sbc OBJ_Y+0
    sta OBJ_VY+1,y
    stz OBJ_HITBOX_ON,x
    lda #$20
    sta OBJ_WORK_D,x
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    inc OBJ_STATE,x
    rts
@at0:
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda FlyUntilHit101CSpeeds,y
    sta OBJ_VX,x
    lda #$0000
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    stz OBJ_HITBOX_ON,x
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$03
    sta OBJ_STATE,x
@at1:
    rts

; @original SpewAndSettle12DA 70:AE6E
; WHAT IT DOES: Fills the free slots with kind $9A bits along a ring, then becomes kind $88 at level X $20C.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Every access here is to one byte of a word (the speeds' high bytes; OBJ_X made from ScrollX's low byte and the separate ScrollXHiScreen byte, which is not the high byte of the ScrollX word; OBJ_Y's low byte): all stay 8-bit by the slot doubled in Y.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 12
; @disc bytes SpewAndSettle12DASteps 70:AECE 80
SpewAndSettle12DA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    rts
@at0:
    lda OBJ_WORK_D,x
    and #$07
    asl a
    tay
    lda SpewAndSettle12DASteps+1,y
    pha
    lda SpewAndSettle12DASteps,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    pla
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    inc OBJ_WORK_D,x
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$9A
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_E,y
    bra @at0
@at1:
    lda #$88
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    lda #$0C
    sec
    sbc ScrollX+0
    sta OBJ_X,y
    lda #$02
    sbc ScrollXHiScreen
    sta OBJ_X+1,y
    lda #$A8
    sta OBJ_Y,y
    rts

; @original DripSpawner161B 70:B5A7
; WHAT IT DOES: On screen, drips kind $32 objects into slots $1C-$1F at random intervals.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; OBJ_Y's high byte alone is tested for zero (8-bit); OBJ_WORK_D and OBJ_WORK_E are two separate byte arrays, not a word.
; Entry: X object. Exit: no caller reads a register after it.
DripSpawner161B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$3F
    clc
    adc #$40
    sta OBJ_WORK_E,x
    rts
@at0:
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at1
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    beq @at2
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    rts
@at2:
    ldy #$1C
@at4:
    lda OBJ_KIND,y
    beq @at3
    iny
    cpy #$20
    bcc @at4
    CALL VecNextRandom
    and #$3F
    clc
    adc #$40
    sta OBJ_WORK_E,x
    rts
@at3:
    lda #$32
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$3F
    sta OBJ_WORK_E,x
    lda #$01
    sta OBJ_WORK_D,x
@at1:
    rts
