; enemies_l8_st25_more: asm/rondo/object/enemies_l8_st25_more.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are 16-bit (rep #$20 runs, the slot doubled in an index register).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StageTileReadVector9991, DroppingPieceStep, WalkAndTurnAtEdge, ProbeTileSideBit1

.segment "CODE"
.a8
.i8


; @original StageTileReadVector9991 6B:8006
; WHAT IT DOES: Goes to the tile read at $9991 (ProbeTileRead9991).
; HOW: One jump. The twelve overlays of the group whose tile read is at $9991 hold this vector.
; Entry, exit: as ProbeTileRead9991.
StageTileReadVector9991:
    .a8
    .i8
    JUMP ProbeTileRead9991

; @original DroppingPieceStep 70:B824
; WHAT IT DOES: A piece that falls and lands: its first frame loads its record and takes its animation, facing and
; speeds from
; HOW: LoadObjectRecord, StepListByNumberTable, SpawnFlashingPieceWhenRising, ApplyVelocityX and Y, the tile read vector at $8006. 16-bit: OBJ_VX and OBJ_VY from the tables (word copies), OBJ_VY plus $10 (one word add; its N is the speed's sign, as the original's high byte test) and the tile point (zTemp00-01 the position X, zTemp02-03 Y plus 8, word copies); tables read from the disc (@disc). The low byte of OBJ_Y moved by the tile row and by 8 is byte data. The slot doubled in X or Y.
; Entry: X object, Y kept unless a step sets it. Exit: as the last instruction that ran.
; tables by the record's kind; in state 1 each frame steps its list, may start a flashing piece, moves, falls faster
; (Y speed +$10)
; and, once falling, reads the tile $08 below it: when that tile has bit 0 the piece is set back out of the floor, may
; start a
; type $9B object in a free slot of $30 to $4F, and goes to state 2 with its timer 6; other states count the timer
; down.
; FindFreeSlotFrom30 and StartObjectAtPlace.
DroppingPieceStep:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda SoundVoicesFirst+5,y
    sta OBJ_WORK_D,x
    lda DroppingPieceStepFacingLeft,y
    sta OBJ_FACING_LEFT,x
    lda DroppingPieceStepVxHi,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x              ; the high byte alone (byte data)
    plx
    CALL VecApplyVelocityX
    tya
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda DroppingPieceStepVxLo,y
    sta OBJ_VX,x
    lda DroppingPieceStepVyLo,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts
@at0:
    dec a
    beq @at1
    JUMP CountDownThenClearOnTimer
@at1:
    CALL StepListByNumberTable
    CALL SpawnFlashingPieceWhenRising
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
    bpl :+                      ; N of the word's sum: the speed's sign, as the original's high byte
    jmp @at2
:
    rep #$20
    .a16
    lda OBJ_X,y
    sta <zTemp00                ; the point's X
    lda OBJ_Y,y
    clc
    adc #$0008
    sta <zTemp02                ; the point's Y, $08 below
    sep #$20
    .a8
    jsr StageTileReadVector9991
    and #$01
    beq @at2
    txa
    asl a
    tay
    lda OBJ_Y,y                 ; the position's low byte alone, less the tile row (byte data)
    sec
    sbc <zTemp02
    sta OBJ_Y,y
    CALL VecFindFreeSlotFrom30
    bcc @at3
    lda #$9B
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    lda OBJ_Y,x                 ; the new slot's low byte alone (byte data)
    clc
    adc #$08
    sta OBJ_Y,x
    plx
@at3:
    lda #$06
    sta OBJ_WORK_E,x
    stz OBJ_HITBOX_ON,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    inc OBJ_STATE,x
@at2:
    rts

; @original WalkAndTurnAtEdge 70:BCA4
; WHAT IT DOES: A walking object's step: the leap or the hurt answer ends it (C 1); otherwise it steps its animation,
; moves along X and,
; HOW: StartLeapWhenHurtAnswerYes, HurtOnceThenAnswerYes, StepListByNumberTableC585, ApplyVelocityX,
; DistanceXToPlayer, ProbeTileSideBit1, The 65816 form: the object's word fields as 16-bit runs where the original uses them as words.
; Entry: X object, Y kept unless a step sets it. Exit: as the last instruction that ran. The arms that end at the
; first two answers
; when it is near the player and not at its usual height, goes on in other code; when the tile ahead of its feet is
; solid (bit 1) it
; turns round.
; and for the turn ToggleFacing and a tail jump into NegateVelocityX.
; and the near arm ran in no script.
WalkAndTurnAtEdge:
    .a8
    .i8
    CALL StartLeapWhenHurtAnswerYes
    bcc @at0
    rts
@at0:
    CALL HurtOnceThenAnswerYes
    bcc @at1
    rts
@at1:
    CALL StepListByNumberTableC585
    CALL VecApplyVelocityX
    CALL VecDistanceXToPlayer
    cmp #$40
    bcs @at2
    lda OBJ_Y
    cmp #$9A
    beq @at2
    JUMP BackAwayFromPlayer0F6C
@at2:
    jsr ProbeTileSideBit1
    bcc @at3
    CALL ToggleFacing
    JUMP VecNegateVelocityX
@at3:
    rts

; @original ProbeTileSideBit1 71:C324
; WHAT IT DOES: Says (C 1) whether the tile a little ahead of the object's feet has bit 1 in its attribute.
; HOW: The side of the point comes from the sign of the X speed (two offsets at $C357), $16 below the object's Y. 16-bit: the point (zTemp00-01 and zTemp02-03) is the position word plus the offset, word adds (the slot doubled in Y); the speed's sign is read from its high byte alone; tables read from the disc (@disc). The flags and A after the tile read are the original's (the run is before the call).
; Entry: X object. Exit: A the attribute's bit 1, N and Z from it, C that bit, Y and V as the tile read left them.
; The tile read is the vector at $8006.
ProbeTileSideBit1:
    .a8
    .i8
    txa
    asl a
    tay
    lda OBJ_VX+1,y              ; the speed's sign: its high byte alone (byte data)
    asl a
    rol a
    and #$01
    asl a
    phx
    tax
    rep #$20
    .a16
    lda OBJ_X,y
    clc
    adc ProbeTileSideBit1Steps,x
    sta <zTemp00                ; the point's X: the position plus the side's offset
    lda OBJ_Y,y
    clc
    adc #$0016
    sta <zTemp02                ; the point's Y: the position plus $16
    sep #$20
    .a8
    plx
    jsr StageTileReadVector9991
    and #$02
    beq @at0
    sec
    rts
@at0:
    clc
    rts

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 26
; @disc bytes SoundVoicesFirst 70:B914 9
; @disc bytes DroppingPieceStepFacingLeft 70:B91D 24
; @disc bytes DroppingPieceStepVxHi 70:B921 20
; @disc bytes DroppingPieceStepVxLo 70:B925 16
; @disc bytes DroppingPieceStepVyLo 70:B92D 8
; @disc bytes ProbeTileSideBit1Steps 71:C357 8
