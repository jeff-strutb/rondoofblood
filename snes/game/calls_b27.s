; Object calls, calls_b27: asm/rondo/object/calls_b27.s converted for the SA-1 (7 routines).
.p816
.include "state.inc"
.export LoadFromSide0EBD, WeaveThenDive0EBF, ShardByArgArc0F6C, PieceArcThenRest0F6D, DebrisFallThenGround12DC, LoadFlyInByArg161B
.export RaiseArmed18DB

.segment "CODE"
.a8
.i8

; WLDX/WLDY: A := byte `off` (0 low, 1 high) of the word `field` of the slot in X (Y): the index is doubled
; for the word array and put back; X, Y, C, V, D and I kept, N and Z from the byte.
.macro WLDX field, off
    php
    phx
    txa
    asl a
    tax
    lda field+off,x
    plx
    plp
    ora #$00
.endmacro

; WSTX/WSTY, WSTZX/WSTZY: store A (or zero) to that byte of the slot's word; A, X, Y and every flag kept.
.macro WSTX field, off
    php
    phx
    pha
    txa
    asl a
    tax
    pla
    sta field+off,x
    plx
    plp
.endmacro

.macro WSTZX field, off
    php
    phx
    pha
    txa
    asl a
    tax
    pla
    stz field+off,x
    plx
    plp
.endmacro

; @original LoadFromSide0EBD 71:C351
; WHAT IT DOES: Comes in from behind the player at its height, from screen 2 until the scroll's limit; other states go to $C3C9.
; HOW: The calls in turn. Converted: a word's two bytes by the doubled slot (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. OBJ_X, OBJ_VX are set by 16-bit constant stores and OBJ_Y copied from slot 0's by one 16-bit load and store; the lone high-byte store of OBJ_VY stays a byte store.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes LoadFromSide0EBDWaits 71:C420 8
; @disc bytes LoadFromSide0EBDRises 71:C424 4
LoadFromSide0EBD:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @at0
    JUMP LoadFromSide0EBDLater
@at0:
    CALL VecLoadObjectRecord
    lda ScrollXHiScreen
    cmp ScrollXMaxHi
    bne @at1
    JUMP VecClearObject
@at1:
    lda ScrollXHiScreen
    cmp #$02
    bcs @at2
    JUMP VecClearObject
@at2:
    txa
    asl a
    tay
    lda OBJ_FACING_LEFT
    beq @at3
    lda #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda #$FFC0
    sta OBJ_X,y
    lda #$0140
    sta OBJ_VX,y
    sep #$20
    .a8
    bra @at4
@at3:
    rep #$20
    .a16
    lda #$0140
    sta OBJ_X,y
    lda #$FEC0
    sta OBJ_VX,y
    sep #$20
    .a8
@at4:
    rep #$20
    .a16
    lda OBJ_Y
    sta OBJ_Y,y
    sep #$20
    .a8
    ldy OBJ_WORK_G,x
    lda LoadFromSide0EBDWaits,y
    sta OBJ_WORK_H,x
    inc OBJ_WORK_F,x
    ldy OBJ_WORK_I,x
    lda LoadFromSide0EBDRises,y
    WSTX OBJ_VY, 1
    JUMP VecApplyVelocityY

; @original WeaveThenDive0EBF 71:D6CA
; WHAT IT DOES: Weaves for OBJ_WORK_G counts; unless the player is near then, leaps (sound $CB) and goes on.
; HOW: The calls in turn. Converted: a word's two bytes by the doubled slot (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. The speeds zTemp00-01 are word stores; OBJ_VY and OBJ_VX take zProduct1-2 (adjacent) in one 16-bit load and store; the dive's OBJ_VY is a 16-bit store.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc bytes WeaveThenDive0EBFWaits 71:D747 25
; @disc bytes Frames0EBF_757 71:D757 10
WeaveThenDive0EBF:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames0EBF_757)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    rep #$20
    .a16
    lda #$0080
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_I,x
    CALL VecScaleBySine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #$00A0
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_J,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecApplyVelocityX
    inc OBJ_WORK_I,x
    inc OBJ_WORK_J,x
    dec OBJ_WORK_G,x
    beq @at0
    CALL VecDistanceXToPlayer
    cmp #$38
    bcc @at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$F680
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$40
    sta OBJ_WORK_H,x
    CALL VecNextRandom
    and #$0E
    tay
    lda WeaveThenDive0EBFWaits+1,y
    sta OBJ_WORK_F,x
    lda WeaveThenDive0EBFWaits,y
    sta OBJ_WORK_G,x
    lda #$CB
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original ShardByArgArc0F6C 70:B935
; WHAT IT DOES: A shard flung by its start argument, falling at most 3 a count.
; HOW: The calls in turn. Converted: a word's two bytes by the doubled slot (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. OBJ_VX and OBJ_VY take the speed tables' words in one load and store each; the sign tests of OBJ_VY are 16-bit loads (N from the word) and a 16-bit compare with $0100; OBJ_VY += $10 is one 16-bit add (N the word's sign; the high byte under 3 is a compare with $0300).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 61 63
; @disc bytes ShardByArgArc0F6CPlacesX 70:B9D9 256
; @disc bytes ShardByArgArc0F6CPlacesY 70:B9E0 256
; @disc bytes ShardByArgArc0F6CSpeedsX 70:B9E7 256
; @disc bytes ShardByArgArc0F6CSpeedsY 70:B9F5 256
; @disc bytes ShardByArgArc0F6CFrames 70:BA03 256
ShardByArgArc0F6C:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    ldy OBJ_START_ARG,x
    lda ShardByArgArc0F6CFrames,y
    sta OBJ_FRAME,x
    lda ShardByArgArc0F6CPlacesX,y
    WSTX OBJ_VX, 1
    lda ShardByArgArc0F6CPlacesY,y
    WSTX OBJ_VY, 1
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    lda OBJ_START_ARG,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ShardByArgArc0F6CSpeedsX,y
    sta OBJ_VX,x
    lda ShardByArgArc0F6CSpeedsY,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts
@at0:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bmi @at1                    ; N the sign of the word, as the high byte's
    rep #$20
    .a16
    cmp #$0100
    sep #$20
    .a8
    bmi @at1
    CALL ThrowOnTurn0F6C
@at1:
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0010
    sta OBJ_VY,y
    sep #$20
    .a8
    bmi @at2                    ; N the word's sign, as the high byte's
    rep #$20
    .a16
    cmp #$0300                  ; the high byte under 3
    sep #$20
    .a8
    bcc @at2
    WSTZX OBJ_VY, 0
@at2:
    rts

; @original PieceArcThenRest0F6D 71:C42D
; WHAT IT DOES: A piece arcing by its start argument toward the player's side; landing, leaves a kind $9B object and goes.
; HOW: The calls in turn. Converted: a word's two bytes by the doubled slot (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. OBJ_VX and OBJ_VY take the tables' words in one 16-bit load and store each; the sign test of OBJ_VY is a 16-bit load.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes PieceArcThenRest0F6DFrames 71:C4AA 12
; @disc bytes PieceArcThenRest0F6DSpeeds 71:C4AC 10
; @disc bytes PieceArcThenRest0F6DRises 71:C4B0 6
; @disc bytes PieceArcThenRest0F6DFloors 71:C4B4 2
PieceArcThenRest0F6D:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    stz OBJ_HITBOX_ON,x
    ldy OBJ_START_ARG,x
    lda PieceArcThenRest0F6DFrames,y
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda PieceArcThenRest0F6DSpeeds,y
    sta OBJ_VX,x
    lda PieceArcThenRest0F6DRises,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecSideOfPlayer
    and #$01
    bne @at1
    rts
@at1:
    JUMP VecNegateVelocityX
@at0:
    dec a
    bne @at2
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bmi @at3                    ; N the word's sign
    ldy OBJ_START_ARG,x
    WLDX OBJ_Y, 0
    cmp PieceArcThenRest0F6DFloors,y
    bcc @at3
    lda PieceArcThenRest0F6DFloors,y
    WSTX OBJ_Y, 0
    lda #$10
    sta OBJ_WORK_D,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    inc OBJ_STATE,x
    CALL VecFindFreeSlotFrom20
    lda #$9B
    CALL VecStartObjectAtPlace
@at3:
    rts
@at2:
    dec OBJ_WORK_D,x
    bne @at4
    JUMP VecClearObject
@at4:
    rts

; @original DebrisFallThenGround12DC 70:B96F
; WHAT IT DOES: Debris spreading by slot until its time or the top of the screen; then kind $9C, with a kind $83 left there.
; HOW: The calls in turn. Converted: a word's two bytes by the doubled slot (WLDX/WSTX and the like: registers and flags kept); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. OBJ_VX += table word and OBJ_VY -= table byte (unsigned, AND #$00FF) are 16-bit; OBJ_Y set by a 16-bit store; the high-byte-then-low-byte ladders on OBJ_Y stay byte tests.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load stage 12
; @disc bytes DebrisFallThenGround12DCSteps 70:B9EF 48
; @disc bytes DebrisFallThenGround12DCLifts 70:BA07 24
; @disc bytes Frames12DC_1EA 70:B9EA 6
DebrisFallThenGround12DC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(Frames12DC_1EA)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @lb2
    brl @at0
@lb2:
    WLDX OBJ_Y, 1
    bpl @lb1
    brl @at0
@lb1:
    bne @at1
    WLDX OBJ_Y, 0
    cmp #$18
    bcc @at0
@at1:
    lda OBJ_WORK_D,x
    and #$01
    bne @at2
    CALL VecApplyVelocity
    txa
    sec
    sbc #$20
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VX,x
    clc
    adc DebrisFallThenGround12DCSteps,y
    sta OBJ_VX,x
    lda DebrisFallThenGround12DCLifts,y   ; the lift is a byte (the original subtracts 0 from the high byte)
    and #$00FF
    pha
    lda OBJ_VY,x
    sec
    sbc 1,s
    sta OBJ_VY,x
    pla
    sep #$20
    .a8
    plx
@at2:
    rts
@at0:
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    CALL VecFindFreeSlotFrom30
    bcc @at3
    WLDX OBJ_Y, 1
    bne @at4
    WLDX OBJ_Y, 0
    cmp #$18
    bcs @at5
@at4:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0018
    sta OBJ_Y,y
    sep #$20
    .a8
@at5:
    lda #$83
    CALL VecStartObjectAtPlace
@at3:
    rts

; @original LoadFlyInByArg161B 70:B1DE
; WHAT IT DOES: Flies in from the right, or now and then from the left, above slot 0, sometimes with a kind $2D rider.
; HOW: The calls in turn. Converted: a word's two bytes by the doubled slot (WLDX/WSTX and the like: registers and flags kept); routines of other files by CALL/JUMP. OBJ_X and OBJ_VX are set by 16-bit constant stores; OBJ_Y is slot 0's minus $10 in one 16-bit subtract.
; Entry: X object. Exit: no caller reads a register after it.
LoadFlyInByArg161B:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$04
    sta OBJ_HITBOX_DY,x
    lda #$F0
    sta OBJ_WORK_F,x
    lda OBJ_START_ARG,x
    and #$03
    bne @at0
    CALL VecNextRandom
    and #$03
    beq @at0
    lda #$01
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FFF0
    sta OBJ_X,y
    lda #$0010
    sta OBJ_VX,y
    sep #$20
    .a8
    bra @at1
@at0:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0110
    sta OBJ_X,y
    lda #$FE40
    sta OBJ_VX,y
    sep #$20
    .a8
@at1:
    rep #$20
    .a16
    lda OBJ_Y
    sec
    sbc #$0010
    sta OBJ_Y,y
    sep #$20
    .a8
    CALL VecNextRandom
    and #$03
    bne @at2
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$2D
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    txa
    sta OBJ_WORK_D,y
@at2:
    rts

; @original RaiseArmed18DB 70:B5C7
; WHAT IT DOES: Arms itself with its hit box and three numbered kind $25 parts, two scripts, substate on.
; HOW: The calls in turn. Converted: a word's two bytes by the doubled slot (WLDX/WSTX and the like: registers and flags kept); routines of other files by CALL/JUMP. OBJ_VY is zeroed by one 16-bit store.
; Entry: X object. Exit: no caller reads a register after it.
RaiseArmed18DB:
    .a8
    .i8
    lda #$59
    sta OBJ_FRAME,x
    lda #$5C
    sta OBJ_HEALTH,x
    stz OBJ_PACE,x
    lda #$03
    sta OBJ_WORK_A,x
    stz OBJ_HIT_STATUS,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$E8
    sta OBJ_HITBOX_DX,x
    lda #$F0
    sta OBJ_HITBOX_DY,x
    lda #$10
    sta OBJ_HITBOX_HALF_W,x
    lda #$10
    sta OBJ_HITBOX_HALF_H,x
    ldy #$11
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    iny
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    lda #$02
    sta OBJ_START_ARG,y
    iny
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    lda #$03
    sta OBJ_START_ARG,y
    phx
    lda #$86
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$84
    ldx #$04
    CALL VecStartScriptSlotKind1
    plx
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    rts
