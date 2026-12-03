; asm/rondo/object/calls_b47.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc, batch1.inc and the word-field macros below.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export RiseOrCircle0F6B, StandByFrame3_0F6C, BrakeOrThrow0F6C, FollowPlayer0F6C, FallThenHop0F6C, LandThenChooseHop0F6C
.export LeapBack0F6C, HopInTwo0F6D, AttackRounds0F6D, StepSideOffsetProbe0F6D

.segment "CODE"
.a8
.i8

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
.macro WCMP f_, h_
    phy
    SLOT_Y2
    cmp f_+h_,y
    YKEEP
.endmacro
.macro WORA f_, h_
    phy
    SLOT_Y2
    ora f_+h_,y
    YKEEP
.endmacro
; The same with the slot in Y (the original's OBJ_X_LO,y): X is borrowed (slot.inc's XKEEP).

; INC / DEC of one byte of the slot's word field (X the slot): X, Y, A and the flags the INC or DEC leaves are kept; B is lost.
.macro WINC f_, h_
    pha
    phx
    txa
    asl a
    tax
    inc f_+h_,x
    php
    lda 2,s
    tax
    lda 3,s
    xba
    lda 1,s
    sta 3,s
    sta 2,s
    xba
    plp
    plp
    plp
.endmacro
.macro WDEC f_, h_
    pha
    phx
    txa
    asl a
    tax
    dec f_+h_,x
    php
    lda 2,s
    tax
    lda 3,s
    xba
    lda 1,s
    sta 3,s
    sta 2,s
    xba
    plp
    plp
    plp
.endmacro

; @original RiseOrCircle0F6B 70:B64B
; WHAT IT DOES: Rises circling to Y $98 shedding pieces; then lists and substate on.
; HOW: The calls in turn. The speed zTemp00-01 is a word store; OBJ_VX takes zProduct1-2 (adjacent) in one 16-bit load and store, OBJ_VY is a 16-bit constant store.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RiseOrCircle0F6B:
    .a8
    .i8
    WLDA OBJ_Y,0
    cmp #$98
    bcc @at0
    lda #$01
    sta OBJ_WORK_G+80
    stz OBJ_WORK_E,x
    CALL StepListByNumberTable
    inc OBJ_SUBSTATE,x
    rts
@at0:
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1              ; the product's middle and high bytes (adjacent)
    sta OBJ_VX,y
    lda #$0080
    sta OBJ_VY,y
    sep #$20
    .a8
    lda OBJ_WORK_G,x
    clc
    adc #$80
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    adc #$02
    sta OBJ_WORK_F,x
    CALL VecApplyVelocityX
    CALL VecApplyVelocityY
    JUMP ListThenScatter0F6B        ; falls on into the next routine of the overlay

; @original StandByFrame3_0F6C 70:BDB6
; WHAT IT DOES: State 6 with frame 3 and OBJ_WORK_F 8.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
StandByFrame3_0F6C:
    .a8
    .i8
    lda #$08
    sta OBJ_WORK_F,x
    lda #$06
    sta OBJ_STATE,x
    lda #$03
    sta OBJ_FRAME,x
    rts

; @original BrakeOrThrow0F6C 70:BDC6
; WHAT IT DOES: A pressed key counts OBJ_WORK_F down to a slide; without one, or while the count runs, every 16th frame spends a heart on a kind $AF piece.
; HOW: The calls in turn. OBJ_VX is a 16-bit constant store.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
BrakeOrThrow0F6C:
    .a8
    .i8
    lda BiosJoyTrigger
    and #$EF
    beq @at0
    dec OBJ_WORK_F,x
    bne @at0
    lda #$01
    sta OBJ_WORK_E
    lda #$0D
    sta OBJ_WORK_D
    CALL ClearAnimationThenStepListC585
    lda #$07
    sta OBJ_STATE,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$0180
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda OBJ_FACING_LEFT,x
    beq @at1
    JUMP VecNegateVelocityX
@at0:
    lda #$40
    sta OBJ_WORK_E
    lda #$10
    sta OBJ_WORK_F
    TST_KEEP $0F, <zWaveCounter
    bne @at1
    lda <zField94
    beq @at1
    CALL VecFindFreeSlotFrom20
    bcc @at1
    lda #$0E
    CALL VecSoundCommand
    lda #$AF
    CALL VecStartObjectAtPlace
    lda <zField94
    sed
    sec
    sbc #$01
    cld
    sta <zField94
@at1:
    rts

; @original FollowPlayer0F6C 70:BE65
; WHAT IT DOES: Keeps 8 dots behind the player, turning at walls; stands with frame 3 once there, or walks off.
; HOW: The calls in turn. OBJ_VX is a 16-bit constant store; the low-byte compares and the low-byte inc/dec of OBJ_X are the original's byte uses (no carry into the high byte) and stay bytes.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FollowPlayer0F6C:
    .a8
    .i8
    lda <zPlayerHealth
    beq @at0
    lda OBJ_Y+0
    cmp #$9A
    bne @at1
    lda OBJ_STATE
    bne @at1
@at0:
    lda #$01
    sta OBJ_WORK_E
    lda #$02
    sta OBJ_HITBOX_ON,x
    CALL ToggleFacing
    ; the original's jump to StepListThenStartPieceAndWalk+$14 (enemies_l8_st25.s): that routine's tail, written out here
    lda #$03
    sta OBJ_STATE,x
    lda #$00
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FF60
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda OBJ_FACING_LEFT,x
    beq @walk_rts
    JUMP VecNegateVelocityX
@walk_rts:
    rts
@at1:
    CALL StepListByNumberTableC585
    lda #$40
    sta OBJ_WORK_E
    lda #$10
    sta OBJ_WORK_F
    lda OBJ_FACING_LEFT
    bne @at2
    lda OBJ_X+0
    clc
    adc #$08
    WCMP OBJ_X,0
    beq @at3
    bcc @at4
@at7:
    lda #$01
    sta OBJ_FACING_LEFT,x
    ldy #$00
    jsr ProbeTileSideBit1_at9
    bcs @at5
    WINC OBJ_X,0
    rts
@at2:
    lda OBJ_X+0
    clc
    adc #$F8
    WCMP OBJ_X,0
    beq @at6
    bcs @at7
@at4:
    stz OBJ_FACING_LEFT,x
    ldy #$02
    jsr ProbeTileSideBit1_at9
    bcs @at5
    WDEC OBJ_X,0
    rts
@at5:
    lda OBJ_STATE
    bne @at8
    lda OBJ_FACING_LEFT
    eor #$01
    and #$01
    sta OBJ_FACING_LEFT
@at8:
    rts
@at3:
    lda OBJ_STATE
    bne @at8
    stz OBJ_FACING_LEFT,x
    jmp StandByFrame3_0F6C
@at6:
    lda OBJ_STATE
    bne @at8
    lda #$01
    sta OBJ_FACING_LEFT,x
    jmp StandByFrame3_0F6C

; @original FallThenHop0F6C 70:BF48
; WHAT IT DOES: Falls; on landing takes the boss's values and goes on into FaceHopStateTen0F6C.
; HOW: The calls in turn. OBJ_VX is zeroed by one 16-bit store.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FallThenHop0F6C:
    .a8
    .i8
    CALL StepListByNumberTableC585
    jsr StepSideOffsetProbe0F6D
    bcc @at0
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
@at0:
    CALL MoveFallLand0F6D
    bcc @ret                    ; the original's FaceHopStateTen0F6C+$26: an rts
    lda #$32
    sta OBJ_HITBOX_ON,x
    lda #$02
    sta OBJ_WORK_C,x
    lda OBJ_HEALTH+16
    sta OBJ_HEALTH,x
    lda #$0C
    sta OBJ_WORK_B,x
    JUMP FaceHopStateTen0F6C        ; falls on into the next routine of the overlay
@ret:
    rts

; @original LandThenChooseHop0F6C 70:BFCA
; WHAT IT DOES: On landing, hops again, leaps away, or goes to state 12 by the distance and the count.
; HOW: The calls in turn. OBJ_VX is zeroed and OBJ_VY set by 16-bit stores; the high-byte zero test (the original ORs the high byte with itself) stays a byte test.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
LandThenChooseHop0F6C:
    .a8
    .i8
    CALL StepListByNumberTableC585
    jsr StepSideOffsetProbe0F6D
    bcc @at0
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
@at0:
    CALL MoveFallLand0F6D
    bcc @ret                    ; the original's LeapBack0F6C+$35: an rts
    CALL VecDistanceXToPlayer
    cmp #$58
    bcs :+
    JUMP FaceCallStateTwelve0F6C
:
    WLDA OBJ_VX,1
    WORA OBJ_VX,1
    beq LeapBack0F6C
    inc OBJ_SUBSTATE,x
    lda OBJ_SUBSTATE,x
    cmp #$03
    bcc @hop                    ; the original's FaceHopStateTen0F6C+$0B: that routine's hop, written out below
    CALL VecDistanceXToPlayer
    cmp #$68
    bcs LeapBack0F6C
    JUMP FaceCallStateTwelve0F6C    ; falls on into the next routine of the overlay
@ret:
    rts
@hop:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FD80
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL SpeedByDistance0F6C
    lda #$0E
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    lda #$0A
    sta OBJ_STATE,x
    rts

; @original LeapBack0F6C 71:C016
; WHAT IT DOES: Leaps from the player in state 11.
; HOW: The calls in turn. OBJ_VX and OBJ_VY are 16-bit constant stores.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
LeapBack0F6C:
    .a8
    .i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FDD0
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FA80
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$03
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    lda #$0B
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original HopInTwo0F6D 71:C04C
; WHAT IT DOES: Lands, plays list 15, then hops again or attacks by the distance.
; HOW: The calls in turn. OBJ_VX is zeroed by one 16-bit store.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
HopInTwo0F6D:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    CALL StepListByNumberTableC585
    jsr StepSideOffsetProbe0F6D
    bcc @at1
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
@at1:
    CALL MoveFallLand0F6D
    bcc @at2
    lda #$0F
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    inc OBJ_SUBSTATE,x
@at2:
    rts
@at0:
    CALL StepListByNumberTableC585
    bne @at3
    CALL VecDistanceXToPlayer
    cmp #$50
    bcc @at4
    JUMP FaceHopStateTen0F6C
@at4:
    CALL FaceCallStateTwelve0F6C
    bra AttackRounds0F6D_at11
@at3:
    rts

; @original AttackRounds0F6D 71:C085
; WHAT IT DOES: A leaping attack: leap, land with a sound, slide to a stop, then hop or attack again.
; HOW: The calls in turn. OBJ_VX and OBJ_VY are 16-bit constant stores; the zero test of OBJ_VX is a 16-bit load (Z); the drag is one 16-bit add (A = the new high byte by XBA for the sign-change test).
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object, Y (it reaches a sound). Exit: no caller reads a register after it.
; @disc load scene 5 0 61 63
; @disc bytes AttackRounds0F6DDrag 71:C160 4
AttackRounds0F6D:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    beq :+
    jmp AttackRounds0F6D_at0
:
    CALL StepListByNumberTableC585
    beq :+
    jmp AttackRounds0F6D_at1
:
AttackRounds0F6D_at11:
    lda #$D4
    CALL VecSoundCommand
    lda #$FC
    WSTA OBJ_VY,1
    CALL VecApplyVelocityY
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FD40
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda OBJ_FACING_LEFT,x
    beq AttackRounds0F6D_at2
    CALL VecNegateVelocityX
AttackRounds0F6D_at2:
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FE00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$02
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    inc OBJ_SUBSTATE,x
AttackRounds0F6D_at1:
    rts
AttackRounds0F6D_at0:
    dec a
    beq :+
    jmp AttackRounds0F6D_at3
:
    lda OBJ_ANIM_TIMER,x
    cmp #$01
    bne AttackRounds0F6D_at4
    lda OBJ_ANIM_STEP,x
    cmp #$05
    bne AttackRounds0F6D_at4
    lda #$07
    CALL VecSoundCommand
AttackRounds0F6D_at4:
    CALL StepListByNumberTableC585
    jsr StepSideOffsetProbe0F6D
    bcc AttackRounds0F6D_at5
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
AttackRounds0F6D_at5:
    CALL MoveFallLand0F6D
    bcc AttackRounds0F6D_at1
    lda #$08
    sta OBJ_WORK_D,x
    CALL ClearAnimationThenStepListC585
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FE80
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda OBJ_FACING_LEFT,x
    beq AttackRounds0F6D_at6
    CALL VecNegateVelocityX
AttackRounds0F6D_at6:
    inc OBJ_SUBSTATE,x
    rts
AttackRounds0F6D_at3:
    CALL StepListByNumberTableC585
    bne :+
    jmp AttackRounds0F6D_at7
:
    CALL VecApplyVelocityX
    jsr StepSideOffsetProbe0F6D
    bcc AttackRounds0F6D_at8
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
AttackRounds0F6D_at8:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sep #$20
    .a8
    bne :+                      ; Z the word's: the original's lo OR hi
    jmp AttackRounds0F6D_at9
:
    lda OBJ_VX+1,y              ; the old high byte (the sign) for the test below
    sta <zTemp00
    lda OBJ_FACING_LEFT,x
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
    adc AttackRounds0F6DDrag,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    xba                         ; A the new high byte, as the original's last ADC leaves it
    eor <zTemp00
    and #$80
    beq AttackRounds0F6D_at9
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
AttackRounds0F6D_at9:
    rts
AttackRounds0F6D_at7:
    CALL VecDistanceXToPlayer
    cmp #$50
    bcc AttackRounds0F6D_at10
    JUMP FaceHopStateTen0F6C
AttackRounds0F6D_at10:
    CALL FaceCallStateTwelve0F6C
    jmp AttackRounds0F6D_at11

; @original StepSideOffsetProbe0F6D 71:C316
; WHAT IT DOES: The side probe of the second offset pairs, by the direction of the X speed.
; HOW: The calls in turn. The sign of OBJ_VX is a 16-bit load (N); the probe point is OBJ_X plus the step word and OBJ_Y plus $16, each one 16-bit add stored as a word (C is set or cleared at the end, as the original).
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: C at a wall; X and Y as the tile read leaves them.
; @disc load scene 5 0 61 63
; @disc bytes ProbeTileSideBit1Steps 71:C357 4
StepSideOffsetProbe0F6D:
    .a8
    .i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y                ; N the velocity's sign (the original's ASL, ROL of the high byte)
    sep #$20
    .a8
    bmi @sneg
    ldy #$04
    bra ProbeTileSideBit1_at9
@sneg:
    ldy #$06
; ProbeTileSideBit1 ($C324, in enemies_l8_st25_more.s) from its +9, where the original runs on with Y the step's index: written out here
ProbeTileSideBit1_at9:
    .a8
    .i8
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    clc
    adc ProbeTileSideBit1Steps,y
    sta <zTemp00
    lda OBJ_Y,x
    clc
    adc #$0016
    sta <zTemp02
    sep #$20
    .a8
    plx
    CALL StageTileReadVector9991
    and #$02
    beq @probe_clear
    sec
    rts
@probe_clear:
    clc
    rts

