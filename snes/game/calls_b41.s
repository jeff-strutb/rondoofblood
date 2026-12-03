; asm/rondo/object/calls_b41.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc, batch1.inc and the word-field macros below.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export RideThrowing0B4C, FaceOrCharge101B, LandThenChoose101B, MoveThenPounceOrChoose101B, ChooseByPlayer101B, CircleUntilSignal101D
.export TurnThenTrail101E, RearmInPlay101F, OrbitTowardPoint12DB, AimTrailThenSteer12DC, AimAheadOfOwner161D, DrawColumnWhenReady161E

.segment "CODE"
.a8
.i8

; The W* macros below reach a single byte of a word field (a lone high or low byte); every whole word is one 16-bit access.
; The slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY: two bytes a slot) are reached with Y := 2 * X: the original's byte array
; OBJ_X_LO,x is `WLDA OBJ_X,0` and OBJ_X_HI,x is `WLDA OBJ_X,1` (the same for STA, ADC, SBC, CMP, ORA, AND, EOR, STZ). Y, X, A (except as
; the one instruction changes it) and every flag are as the original's one instruction leaves them (slot.inc's YKEEP, batch1.inc's SLOT_Y2).
.macro WLDA f_, h_
    phy
    SLOT_Y2
    lda f_+h_,y
    YKEEP
.endmacro
.macro WSTA f_, h_
    phy
    SLOT_Y2
    sta f_+h_,y
    YKEEP
.endmacro
; The same with the slot in Y (the original's OBJ_X_LO,y): X is borrowed (slot.inc's XKEEP).

; @original RideThrowing0B4C 70:BE27
; WHAT IT DOES: Every fourth count: throws and scripts, hopping higher on landing; at the list's end becomes kind $30.
; HOW: The calls in turn. OBJ_VY takes the hop table's word in one 16-bit load and store.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 43 45
; @disc bytes RideThrowing0B4CHops 70:BE83 6
; @disc load scene 5 0 43 45
; @disc bytes List_0B4C_BE76 70:BE76 13
RideThrowing0B4C:
    .a8
    .i8
    lda OBJ_WORK_H,x
    and #$03
    bne @at0
    rep #$20
    .a16
    lda #.loword(List_0B4C_BE76)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at1
    dec OBJ_WORK_D,x
    CALL ThrowOnCounts0B4C
    CALL ScriptByFrame0B4C
    CALL FallToGroundAt98
    bcc @at0
    lda OBJ_WORK_K,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda RideThrowing0B4CHops,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda OBJ_WORK_K,x
    cmp #$02
    beq @at0
    inc OBJ_WORK_K,x
@at0:
    rts
@at1:
    stz OBJ_WORK_I,x
    ldy #$11
    CALL VecClearObjectInY
    lda #$30
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original FaceOrCharge101B 70:B503
; WHAT IT DOES: Facing as the player does it goes into PounceChoice101B's leap; else walks in, slows, and may turn back into state 10.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FaceOrCharge101B:
    .a8
    .i8
    lda OBJ_FACING_LEFT
    eor OBJ_FACING_LEFT,x
    bne @at0
    rts                         ; the original jumps to the rts at PounceChoice101B+$43
@at0:
    lda OBJ_SUBSTATE,x
    bne @at1
    ldy #$12
    CALL ListByRowThenBox101C
    CALL VecDistanceXToPlayer
    cmp #$40
    bcs @at2
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    bra @at2
@at1:
    CALL SlowByFacing101B
    CALL VecSideOfPlayer
    and #$01
    cmp OBJ_FACING_LEFT,x
    beq @at3
    lda OBJ_STATE
    cmp #$03
    beq @at4
@at3:
    ldy #$04
    CALL ListByRowThenBox101C
    bne @at2
    JUMP RestartIntoStateTwo101B
@at2:
    lda #$04
    CALL VecMoveAndLand
    rts
@at4:
    lda #$0B
    sta OBJ_WORK_E,x
    CALL SpeedByPlayerSide101B
    lda #$0A
    sta OBJ_STATE,x
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original LandThenChoose101B 70:B696
; WHAT IT DOES: Plays row 2 to a landing, then by the distance and the player's state: wait, walk, turn or attack.
; HOW: The calls in turn; runs into MoveThenPounceOrChoose101B.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
LandThenChoose101B:
    .a8
    .i8
    ldy #$02
    CALL ListByRowThenBox101C
    beq @at0
    bcc ChooseByPlayer101B
    bra MoveThenPounceOrChoose101B
@at0:
    stz OBJ_SUBSTATE,x
    stz OBJ_WORK_E,x
    CALL SpeedByPlayerSide101B

; @original MoveThenPounceOrChoose101B 70:B6AA
; WHAT IT DOES: Moves and lands; then by a random bit leaps as PounceChoice101B does, or chooses (ChooseByPlayer101B).
; HOW: The calls in turn; the leap is the code at $B5FD, written out here.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object; Y and C as the caller left them (the landing test takes them). Exit: no caller reads a register after it.
MoveThenPounceOrChoose101B:
    .a8
    .i8
    lda #$04
    CALL VecMoveAndLand
    and #$01
    bne ChooseByPlayer101B
    ; the leap of PounceChoice101B ($B5FD), written out here
    lda #$02
    sta OBJ_WORK_E,x
    CALL SpeedByPlayerSide101B
    lda #$06
    sta OBJ_STATE,x
    lda #$FA
    WSTA OBJ_VY,1
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original ChooseByPlayer101B 70:B6B6
; WHAT IT DOES: By the distance and the player's state: waits, walks, turns or attacks.
; HOW: The calls in turn. OBJ_VX is zeroed by one 16-bit store.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
ChooseByPlayer101B:
    .a8
    .i8
    CALL VecDistanceXToPlayer
    cmp #$28
    bcc @at3
    lda OBJ_STATE,x
    cmp #$03
    bcs @at4
    lda OBJ_FACING_LEFT
    eor OBJ_FACING_LEFT,x
    beq :+
    jmp @at5
:
@at4:
    CALL PlayerMovesAsFacing101B
    bcc @at6
    beq @at7
@at6:
    rts
@at3:
    stz OBJ_WORK_E,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts
@at7:
    stz OBJ_WORK_E,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$40
    sta OBJ_WORK_F,x
    lda #$2E
    sta OBJ_FRAME,x
    CALL HitBoxByFrameRow101B
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts
@at5:
    lda #$08
    sta OBJ_WORK_E,x
    CALL SpeedByPlayerSide101B
    lda #$09
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    rts

; @original CircleUntilSignal101D 71:C0E1
; WHAT IT DOES: Circles toward one of eight points with a swelling speed; when slot $11 names it near the top, state on.
; HOW: The calls in turn. The sign of OBJ_Y is a 16-bit load (N); the speed zTemp00-01 is built by one 16-bit add on zProduct1-2 (adjacent) and a word store; the point zTemp08-0B is two word copies.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 10
; @disc bytes CircleUntilSignal101DPoints 71:C16F 32
CircleUntilSignal101D:
    .a8
    .i8
    lda OBJ_WORK_M+17
    bmi @at0
    cmp OBJ_START_ARG,x
    bne @at0
    phy
    SLOT_Y2
    rep #$20
    .a16
    lda OBJ_Y,y
    sep #$20
    .a8
    YKEEP
    bmi @at1                    ; N the word's sign
    WLDA OBJ_Y,0
    cmp #$40
    bcs @at0
@at1:
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at0:
    lda OBJ_WORK_H,x
    bne @at2
    CALL VecNextRandom
    and #$3F
    clc
    adc #$40
    sta OBJ_WORK_H,x
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_G,x
@at2:
    dec OBJ_WORK_H,x
    rep #$20
    .a16
    lda #$00C0
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_K,x
    CALL VecScaleByCosine
    rep #$20
    .a16
    lda <zProduct1              ; the product's middle and high bytes (adjacent)
    clc
    adc #$0120
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    inc OBJ_WORK_K,x
    lda OBJ_WORK_G,x
    asl a
    asl a
    tay
    rep #$20
    .a16
    lda CircleUntilSignal101DPoints,y
    sta <zTemp08
    lda CircleUntilSignal101DPoints+2,y
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_D,x
    rts

; @original TurnThenTrail101E 71:CA6B
; WHAT IT DOES: Turns while the list plays; then aims from the next slot beside the player and fills the trail with that angle.
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses; HuC6280-only instructions from huc.inc.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load stage 10
; @disc bytes TurnThenTrail101ETurns 71:CAD5 6 at=TurnThenTrail101EOffsets:2
; @disc load stage 10
; @disc bytes List_101E_CABC 71:CABC 25
TurnThenTrail101E:
    .a8
    .i8
    ldy OBJ_FACING_LEFT,x
    lda OBJ_WORK_D,x
    clc
    adc TurnThenTrail101ETurns,y
    sta OBJ_WORK_D,x
    rep #$20
    .a16
    lda #.loword(List_101E_CABC)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$1A
    CALL VecSoundCommand
    rep #$20
    .a16
    stz <zTemp08
    sep #$20
    .a8
    lda OBJ_WORK_N,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda TurnThenTrail101EOffsets,y
    sta <zTemp0A
    sep #$20
    .a8
    phx
    inx
    CALL VecAngleToPlayerOffset
    plx
    and #$F8
    sta OBJ_WORK_D,x
    CLY_KEEP
@at1:
    sta TurnThenTrail101ETrail,y
    iny
    cpy #$80
    bcc @at1
    lda #$02
    sta OBJ_WORK_M,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original RearmInPlay101F 71:D7FF
; WHAT IT DOES: While not in sub-mode 3: moves with the scroll and, as its delay runs out, starts copies of its works.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RearmInPlay101F:
    .a8
    .i8
    lda <zGameSubMode
    cmp #$03
    bne @at0
    rts
@at0:
    lda OBJ_STATE,x
    bne @at1
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    and #$F0
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    and #$0F
    sta OBJ_WORK_E,x
    rts
@at1:
    CALL MoveWithScrollY1020
    lda OBJ_WORK_D,x
    bne @at2
    stz <zTemp00
    CALL StartCopyOfWorks1020_047
    lda <zTemp00
    beq @at2
    CALL VecNextRandom
    and #$0F
    clc
    adc #$10
    sta OBJ_WORK_D,x
    inc OBJ_WORK_F,x
    rts
@at2:
    lda OBJ_WORK_D,x
    beq @at3
    dec OBJ_WORK_D,x
@at3:
    rts

; @original OrbitTowardPoint12DB 70:B4B2
; WHAT IT DOES: Flies turning toward one of four points at random rates; after OBJ_WORK_H frames goes to state 3.
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load stage 12
; @disc bytes OrbitTowardPoint12DBPoints 70:B523 16 at=OrbitTowardPoint12DBRates:8
; @disc load stage 12
; @disc bytes List_12DB_B4A3 70:B4A3 15
OrbitTowardPoint12DB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_12DB_B4A3)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_F,x
    and #$1F
    bne @at0
    lda #$29
    CALL VecSoundCommand
@at0:
    lda #$C0
    sta <zTemp00
    lda #$00
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda #$00
    sta <zTemp09
    lda OrbitTowardPoint12DBPoints,y
    sta <zTemp08
    lda #$00
    sta <zTemp0B
    lda OrbitTowardPoint12DBPoints+1,y
    sta <zTemp0A
    CALL VecAngleToPoint
    pha
    CALL VecNextRandom
    and #$07
    tay
    lda OrbitTowardPoint12DBRates,y
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    pla
    sta <zTemp02
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    dec OBJ_WORK_H,x
    bne @at1
    lda #$80
    sta OBJ_WORK_H,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original AimTrailThenSteer12DC 70:BE70
; WHAT IT DOES: Counts OBJ_WORK_L: turning down while it runs, aiming at the player on its last step, else filling the trail.
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp08.
; PORT: routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object, Y as the caller holds it. Exit: Y and C, which the caller's fall takes.
AimTrailThenSteer12DC:
    .a8
    .i8
    lda OBJ_WORK_L,x
    beq @at0
    dec OBJ_WORK_L,x
    bne @at1
    lda #$1A
    CALL VecSoundCommand
    phx
    inx
    rep #$20
    .a16
    stz <zTemp08
    sep #$20
    .a8
    lda #$F0
    sta <zTemp0A
    lda #$FF
    sta <zTemp0B
    CALL VecAngleToPlayerOffset
    plx
    and #$F8
    sta OBJ_WORK_D,x
    lda #$01
    sta OBJ_WORK_M,x
    rts
@at0:
    stz OBJ_WORK_M,x
    lda OBJ_WORK_D,x
    CLY_KEEP
@at2:
    sta AimTrailThenSteer12DCTrail,y
    iny
    cpy #$F0
    bcc @at2
    rts
@at1:
    lda #$40
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$F8
    sta OBJ_WORK_D,x
    rts

; @original AimAheadOfOwner161D 71:C37E
; WHAT IT DOES: Aims at the hit box point of the object in OBJ_WORK_L, off by a random side, and substate on.
; HOW: The calls in turn. The owner's OBJ_X plus the unsigned offset byte (AND #$00FF) is one 16-bit add into zTemp08-09; OBJ_Y is one 16-bit copy to zTemp0A-0B; the speed is a word store.
; PORT: the words of the slot in Y through the Y* macros (X borrowed); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 14
; @disc bytes AimAheadOfOwner161DSpreads 71:C3D0 2
AimAheadOfOwner161D:
    .a8
    .i8
    ldy OBJ_WORK_L,x
    lda OBJ_HITBOX_DX,y
    sta <zTemp00
    lda OBJ_FACING_LEFT,y
    beq @at0
    lda <zTemp00
    eor #$FF
    inc a
    sta <zTemp00
@at0:
    tya
    asl a
    tay
    rep #$20
    .a16
    lda <zTemp00                ; the offset byte, unsigned, added to the owner's word
    and #$00FF
    clc
    adc OBJ_X,y
    sta <zTemp08
    lda OBJ_Y,y
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    rep #$20
    .a16
    lda #$0600
    sta <zTemp00
    sep #$20
    .a8
    CALL VecNextRandom
    and #$01
    tay
    lda <zTemp02
    clc
    adc AimAheadOfOwner161DSpreads,y
    CALL VecSetVelocityFromAngle
    lda #$0A
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
    rts

; @original DrawColumnWhenReady161E 71:CD5A
; WHAT IT DOES: Once off the left edge and not yet drawn: draws four rows of four cells from the argument's tile list.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 14
; @disc bytes DrawColumnWhenReady161EFirst 71:CDC5 32 at=DrawColumnWhenReady161ERows:4,DrawColumnWhenReady161ETiles:12
DrawColumnWhenReady161E:
    .a8
    .i8
    stz <zTemp08
    CALL VramReadByArg161E
    CALL VdcReadData            ; hardware: A the video data port's low byte, Y its high byte
    cmp #$13
    beq @at0
    WLDA OBJ_X,1
    cmp #$FF
    bne @at0
    WLDA OBJ_X,0
    bpl @at0
    lda #$04
    sta <zTemp00
    stz <zTemp08
    ldy OBJ_WORK_D,x
    lda DrawColumnWhenReady161EFirst,y
    tay
@at2:
    CALL VramWriteByArg161E
    lda DrawColumnWhenReady161ERows,y
    phx
    tax
    lda #$04
    sta <zTemp01
@at1:
    lda DrawColumnWhenReady161ETiles,x
    CALL VdcWriteDataLow        ; hardware: A to the video data port's low byte
    pha
    lda #$B1
    CALL VdcWriteDataHigh       ; hardware: A to its high byte (the original's ST2 #$B1; A is kept)
    pla
    inx
    dec <zTemp01
    bne @at1
    plx
    iny
    lda <zTemp08
    clc
    adc #$40
    sta <zTemp08
    dec <zTemp00
    bne @at2
@at0:
    rts

