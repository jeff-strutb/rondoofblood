; Maria's object probes: asm/rondo/object/maria_objects_probe.s converted for the SA-1 (9 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are two bytes a slot, reached with the slot doubled in X.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export MariaStagePointFrame, MariaStagePointRow, MariaStagePointStep, MariaObjectProbeBelow
.export MariaObjectProbeBelowAny, MariaObjectProbe, MariaObjectProbeAtBit1, MariaObjectProbeAtSolid
.export MariaObjectProbeAt, MariaStagePointFrame_at0

.segment "CODE"
.a8
.i8

; @original MariaStagePointFrame 6E:C443
; WHAT IT DOES: A frame of her stage's point row (step 2 of the state that runs it): the columns under her, the floor
; and the landing, then MariaStagePointRow; when its count in OBJ_WORK_J runs out, zField89 is set to 1.
; HOW: MariaReadColumns, MariaFloorCheck, MariaLandOnFloor; a BSR to MariaStagePointRow, whose Z says the count ran
; out.
; Entry: nothing. Exit: nothing its caller reads (MariaDeathFrame reaches it by a tail JMP).
MariaStagePointFrame:
.a8
.i8
    CALL MariaReadColumns
    CALL MariaFloorCheck
    CALL MariaLandOnFloor
    jsr MariaStagePointRow
    beq MariaStagePointFrame_at0
    rts
MariaStagePointFrame_at0:
    lda #$01
    sta <zField89
    rts

; @original MariaStagePointRow 6E:C456
; WHAT IT DOES: Gives the stage overlay's entry at $8009 six points $40 apart from $6080, each with her OBJ_WORK_K in
; A; whatever the stage's code leaves in zTemp0F is her OBJ_WORK_K after; her OBJ_WORK_J counts one down.
; HOW: MariaStagePointStep six times (X 6 down to 0).
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: nothing. Exit: Z (the result) from the new OBJ_WORK_J; its one caller branches on it.
MariaStagePointRow:
.a8
.i8
    rep #$20
    .a16
    lda #$6080
    sta <zTemp08
    sep #$20
    .a8
    ldx #$06
MariaStagePointRow_at0:
    lda OBJ_WORK_K
    sta <zTemp0F
    jsr MariaStagePointStep
    bne MariaStagePointRow_at0
    lda <zTemp0F
    sta OBJ_WORK_K
    dec OBJ_WORK_J
    rts

; @original MariaStagePointStep 6E:C473
; WHAT IT DOES: Gives the stage overlay's entry at $8009 the point in zTemp08-09, then moves the point $40 on and
; counts X down.
; HOW: The JSR to $8009 (the C of the routine resident there), a 16-bit add of $0040, DEX.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X the count, A OBJ_WORK_K's value: the registers the stage's routine is entered with. Exit: X (*count) one
; less than the stage's routine left it, Z (the result) from it; its one caller loops on Z.
MariaStagePointStep:
.a8
.i8
    CALL OverlayEntry3
    rep #$20
    .a16
    clc
    lda <zTemp08
    adc #$0040
    sta <zTemp08
    sep #$20
    .a8
    dex
    rts

; @original MariaObjectProbeBelow 6E:CC31
; WHAT IT DOES: Reads the terrain A rows below an object: bits 0 and 4 of the answer, or nothing for an answer with
; bit 7 set.
; HOW: The offset to zTemp06 (zTemp04, zTemp05 and zTemp07 zero), MariaObjectProbe, then AND #$11, or CLA on N set.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: A rows down, X the object. Exit: A the bits, or 0; X kept. Its callers branch on Z from it.
MariaObjectProbeBelow:
.a8
.i8
    rep #$20
    .a16
    and #$00FF
    sta <zTemp06
    stz <zTemp04
    sep #$20
    .a8
    jsr MariaObjectProbe
    bmi MariaObjectProbeBelow_at0
    and #$11
    rts
MariaObjectProbeBelow_at0:
    CLA_KEEP
    rts

; @original MariaObjectProbeBelowAny 6E:CC43
; WHAT IT DOES: Reads the terrain A rows below an object: bits 0, 4 and 5 of the answer.
; HOW: The offset to zTemp06 (zTemp04, zTemp05 and zTemp07 zero), MariaObjectProbe, then AND #$31.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: A rows down, X the object. Exit: A the bits, Z from them; X kept. Its callers read A and Z.
MariaObjectProbeBelowAny:
.a8
.i8
    rep #$20
    .a16
    and #$00FF
    sta <zTemp06
    stz <zTemp04
    sep #$20
    .a8
    jsr MariaObjectProbe
    and #$31
    rts

; @original MariaObjectProbe 6E:CC51
; WHAT IT DOES: Reads the terrain at a point offset from an object: zTemp04-05 across, zTemp06-07 down. A point below
; the bottom of the first screen down reads as nothing.
; HOW: The point to zTemp00-03 (its Y first; a carry out of the low byte is the bottom), then the tail JMP to the
; stage overlay's read at $8006 (StageTileRead).
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X the object, zTemp04-07 the offset. Exit: A the answer (0 past the bottom), N as the read left it (past the
; bottom, from the Y add); X kept. Its callers read A, and MariaObjectProbeBelow N; nothing else.
MariaObjectProbe:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda OBJ_Y,x
    clc
    adc <zTemp06
    sta <zTemp02
    bcs MariaObjectProbe_at0
    lda OBJ_Y+1,x
    adc <zTemp07
    sta <zTemp03
    rep #$20
    .a16
    clc
    lda OBJ_X,x
    adc <zTemp04
    sta <zTemp00
    sep #$20
    .a8
    plx
    lda <zTemp01
    JUMP StageTerrainRead
MariaObjectProbe_at0:
    plx
    lda <zTemp02
    CLA_KEEP
    rts

; @original MariaObjectProbeAtBit1 6E:CC76
; WHAT IT DOES: MariaObjectProbeAt's answer, bit 1 only.
; HOW: A BSR to MariaObjectProbeAt, then AND #$02.
; Entry: as MariaObjectProbeAt. Exit: A the bit, Z from it; X kept. Its callers branch on Z.
MariaObjectProbeAtBit1:
.a8
.i8
    jsr MariaObjectProbeAt
    and #$02
    rts

; @original MariaObjectProbeAtSolid 6E:CC7B
; WHAT IT DOES: MariaObjectProbeAt's answer, bits 0 and 4 only.
; HOW: A BSR to MariaObjectProbeAt, then AND #$11.
; Entry: as MariaObjectProbeAt. Exit: A the bits, Z from them; X kept. Its callers read A and Z.
MariaObjectProbeAtSolid:
.a8
.i8
    jsr MariaObjectProbeAt
    and #$11
    rts

; @original MariaObjectProbeAt 6E:CC80
; WHAT IT DOES: Reads the terrain at a point offset from an object by A across and Y down, each a signed byte.
; HOW: The offsets to zTemp04 and zTemp06 (read back for their signs, which make zTemp05 and zTemp07), then the tail
; JMP to MariaObjectProbe.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: A across, Y down, X the object. Exit: A the answer; X kept. Its callers read A only.
MariaObjectProbeAt:
.a8
.i8
    rep #$20
    .a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    sta <zTemp04
    tya
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    sta <zTemp06
    sep #$20
    .a8
    jmp MariaObjectProbe
