; The enemy routines of asm/rondo/object/enemies_stage08_temp.s converted for the SA-1: object routines of the stage overlays whose enemy kinds the
; original lists together. Conventions: snes/game/player_input.s's head; macros: huc.inc, slot.inc and the word macros below.
;
; The tables and animation lists the routines read are the disc's own, as the overlay held them, declared by @disc lines (the lists
; the routines hand to StepObjectFrames in zTemp10-11 are local tables of this file: the callee reads them in the data bank it was called
; with). The words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept.

.p816
.include "state.inc"
.include "slot.inc"

.export SetPhase2, SetPhase3, SetPhase4
.export SetSpeedFromPhaseTable, EnterState6IfFlaggedB, AdvanceState
.export EnterState3WithTallHitbox, SetHitboxFromFrameRowsB, StartFacingPlayerThenCheck
.export AnimateThenCountToState3, PickPhaseAtRandomA, PickPhaseAtRandomB
.export StartWithTimerByNextKind, WalkWhileFrameChangesC, StepFramesFacingPlayerE
.export StartWithFrameByNextKind, AnimateByKindThenNextState, AnimateAndSpawnThenPause
.export StartLobTowardPlayerB, StepLobArcB


.segment "CODE"
.a8
.i8

; The animation lists and records the routines point at (listed before the other tables: a pointer takes the first table that holds it).
; @disc load stage 8
; @disc bytes AnimList_LB17B 70:B17B 5
; @disc bytes AnimList_LC9EF 71:C9EF 9
; @disc bytes StepFramesFacingPlayerELists_LC9C1 71:C9C1 13
; @disc bytes StepFramesFacingPlayerELists_LC9CE 71:C9CE 13
; @disc bytes StepFramesFacingPlayerELists_LC9DB 71:C9DB 9
; @disc bytes StepFramesFacingPlayerELists_LC9E4 71:C9E4 11
; @disc bytes AnimateByKindThenNextStateLists_LCD13 71:CD13 27
; @disc bytes AnimateByKindThenNextStateLists_LCD2E 71:CD2E 13

; @original SetPhase2 70:B200
; WHAT IT DOES: Sets the object's f34b8 to 2, the phase SetSpeedFromPhaseTable reads.
; HOW: One store.
; Entry: X object. Exit: A 2, N and Z clear; X, Y, C and V kept.
SetPhase2:
.a8
.i8
    lda #$02
    sta OBJ_WORK_D,x
    rts

; @original SetPhase3 70:B206
; WHAT IT DOES: Sets the object's f34b8 to 3, the phase SetSpeedFromPhaseTable reads.
; HOW: One store.
; Entry: X object. Exit: A 3, N and Z clear; X, Y, C and V kept.
SetPhase3:
.a8
.i8
    lda #$03
    sta OBJ_WORK_D,x
    rts

; @original SetPhase4 70:B20C
; WHAT IT DOES: Sets the object's f34b8 to 4, the phase SetSpeedFromPhaseTable reads.
; HOW: One store.
; Entry: X object. Exit: A 4, N and Z clear; X, Y, C and V kept.
SetPhase4:
.a8
.i8
    lda #$04
    sta OBJ_WORK_D,x
@at0:
    rts

; @original SetSpeedFromPhaseTable 70:B212
; WHAT IT DOES: Sets the object's X and Y speeds from a table of four byte entries, the entry
; picked by the object's phase (f34b8) from a block chosen by the way it faces, and moves the
; object on to its next state.
; HOW: A table at overlay address $B23F gives each facing's block start; the entry's bytes are
; at $B241 to $B244 from there (X low, X high, Y low, Y high; the loads run high byte first).
; The block start passes through zTemp00.
; Entry: X object. Exit: A the last byte loaded; N, Z from the new state; C and V from the add
; of the block start; Y the entry's offset; X kept. Clobbers zTemp00.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; its tables are read from the disc into this file (@disc).
; @disc load stage 8
; @disc bytes SetSpeedFromPhaseTableBlocks 70:B23F 42
; @disc bytes SetSpeedFromPhaseTableSpeeds 70:B241 40
SetSpeedFromPhaseTable:
.a8
.i8
    ldy OBJ_FACING_LEFT,x
    lda SetSpeedFromPhaseTableBlocks,y
    sta <zTemp00
    lda OBJ_WORK_D,x
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    SLOT2X
    rep #$20
.a16
    lda SetSpeedFromPhaseTableSpeeds,y
    sta OBJ_VX,x
    lda SetSpeedFromPhaseTableSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    inc OBJ_STATE,x
    rts

; @original EnterState6IfFlaggedB 71:C94F
; WHAT IT DOES: Sends the object to state 6 when bit 7 of its status flags is set (the same as
; EnterState6IfFlagged, in this stage's overlay).
; HOW: Reads the flags once and masks bit 7; writes the state only when it is set.
; Entry: X object. Exit: A the masked bit, or 6 when entered; N, Z from it; X, Y and C kept.
EnterState6IfFlaggedB:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original AdvanceState 71:C971
; WHAT IT DOES: Moves the object on to its next state.
; HOW: One increment of the state byte.
; Entry: X object. Exit: N, Z from the new state; A, X, Y, C and V kept.
AdvanceState:
.a8
.i8
    inc OBJ_STATE,x
    rts

; @original EnterState3WithTallHitbox 71:CEA6
; WHAT IT DOES: Puts the object in state 3 with a narrow, tall hit rectangle (half width 6, half
; height $18, no offsets), f3358 set to 2 and its step byte cleared.
; HOW: Constant stores.
; Entry: X object. Exit: A 3, N and Z clear; X, Y, C and V kept.
EnterState3WithTallHitbox:
.a8
.i8
    lda #$02
    sta OBJ_WORK_C,x
    lda #$06
    sta OBJ_HITBOX_HALF_W,x
    lda #$18
    sta OBJ_HITBOX_HALF_H,x
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_DY,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original SetHitboxFromFrameRowsB 71:CEEE
; WHAT IT DOES: Sets the object's whole hit rectangle from a four byte row of a table, the row
; chosen by the frame minus $5A; frames under $5A leave it alone.
; HOW: The table is at overlay address $CF12.
; Entry: X object. Exit: A the last byte loaded (or the frame minus $5A when under); N, Z from
; it; C clear when under, else bit 6 of the row number; V from the subtract; Y the row's offset
; when read; X kept.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 8
; @disc bytes SetHitboxFromFrameRowsBRows 71:CF12 28
SetHitboxFromFrameRowsB:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$5A
    bcc @at0
    asl a
    asl a
    tay
    lda SetHitboxFromFrameRowsBRows,y
    sta OBJ_HITBOX_DX,x
    lda SetHitboxFromFrameRowsBRows+1,y
    sta OBJ_HITBOX_DY,x
    lda SetHitboxFromFrameRowsBRows+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitboxFromFrameRowsBRows+3,y
    sta OBJ_HITBOX_HALF_H,x
@at0:
    rts

; @original StartFacingPlayerThenCheck 70:B12B
; WHAT IT DOES: Starts the object from its record, turns it to face the player, sets f3510 to
; $18, and, when its next_kind is 1, either removes the object (the player under $20 pixels
; away along X) or sends it to state 6.
; HOW: LoadObjectRecord, SideOfPlayer, DistanceXToPlayer, ClearObject as a tail jump.
; Entry: X object, D clear. Exit: A, N, Z, C from the last compare or load; V from the
; distance's subtract on the near path; Y 11 (the record); X kept. Clobbers zTemp00, zTemp10-11.
StartFacingPlayerThenCheck:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$18
    sta OBJ_WORK_E,x
    lda OBJ_START_ARG,x
    cmp #$01
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$20
    bcs @at1
    JUMP VecClearObject
@at1:
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original AnimateThenCountToState3 70:B152
; WHAT IT DOES: Unless the object in slot $54 is showing frame 4, animates the object along the
; list at overlay address $B17B and, when its next_kind is not $FF and its X high byte is zero,
; counts f3510 down; at zero it enters state 3.
; HOW: StepObjectFrames, then the tests in that order, each stopping at the first that fails.
; Entry: X object, D clear. Exit: A, N, Z, C from the last compare, load or decrement; Y as the
; animation step left it; X and V kept. Clobbers zTemp10-11.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
AnimateThenCountToState3:
.a8
.i8
    lda OBJ_FRAME+84
    cmp #$04
    beq @at0
    rep #$20
.a16
    lda #.loword(AnimList_LB17B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_START_ARG,x
    cmp #$FF
    beq @at0
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_X+1,y
    YKEEP
    bne @at0
    dec OBJ_WORK_E,x
    bne @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original PickPhaseAtRandomA 70:B1CE
; WHAT IT DOES: Picks the object's phase (the f34b8 byte SetSpeedFromPhaseTable reads) from a
; random number's low three bits: 0 and 1 give phase 3, 2 gives phase 2, 3 gives phase 1, any
; other gives phase 0.
; HOW: NextRandom, compares, and a tail into SetPhase3 or SetPhase2.
; Entry: X object, D clear. Exit: A the phase (or the masked number for phase 0), N, Z from it; C
; from the last compare (V from the random number's add).
PickPhaseAtRandomA:
.a8
.i8
    CALL VecNextRandom
    and #$07
    cmp #$02
    bcs :+
    jmp SetPhase3
:
    cmp #$02
    bne :+
    jmp SetPhase2
:
    cmp #$03
    beq PickPhaseAtRandomB_at0
PickPhaseAtRandomA_at0:
    stz OBJ_WORK_D,x
    rts

; @original PickPhaseAtRandomB 70:B1E3
; WHAT IT DOES: Picks the object's phase from a random number's low three bits: 0 gives phase 3,
; 1 gives phase 2, 2 gives phase 0, 3 to 7 give phase 1 when the object faces the way the player
; does and phase 0 when not.
; HOW: NextRandom, compares, and a tail into SetPhase3 or SetPhase2.
; Entry: X object, D clear. Exit: A the phase (or the facing difference), N, Z from it; C from the
; last compare (V from the random number's add).
PickPhaseAtRandomB:
.a8
.i8
    CALL VecNextRandom
    and #$07
    bne :+
    jmp SetPhase3
:
    cmp #$01
    bne :+
    jmp SetPhase2
:
    cmp #$02
    beq PickPhaseAtRandomA_at0
    lda OBJ_FACING_LEFT,x
    eor OBJ_FACING_LEFT
    bne PickPhaseAtRandomA_at0
PickPhaseAtRandomB_at0:
    lda #$01
    sta OBJ_WORK_D,x
    rts

; @original StartWithTimerByNextKind 71:C95C
; WHAT IT DOES: Starts the object from its record, sets its life_timer from a table at overlay
; address $C96F by its next_kind, and clears f3510 and f3568.
; HOW: LoadObjectRecord, one table read.
; Entry: X object, D clear. Exit: A the timer, N, Z from it; C from the record; Y the next_kind.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 8
; @disc bytes StartWithTimerByNextKindTimers 71:C96F 2
StartWithTimerByNextKind:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartWithTimerByNextKindTimers,y
    sta OBJ_WORK_D,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    rts

; @original WalkWhileFrameChangesC 71:C98F
; WHAT IT DOES: Animates the object facing the player and, on the frames where the picture
; changed, gives it an X speed from a table at overlay address $C9A2 by its f3510 and moves it.
; HOW: StepFramesFacingPlayerE with Y 0, then ApplyVelocityX.
; Entry, exit: as WalkWhileFrameChanges.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; its tables are read from the disc into this file (@disc).
; @disc load stage 8
; @disc bytes WalkWhileFrameChangesCSpeeds 71:C9A2 2
WalkWhileFrameChangesC:
.a8
.i8
    ldy #$00
    jsr StepFramesFacingPlayerE
    bcc @at0
    ldy OBJ_WORK_E,x
    lda WalkWhileFrameChangesCSpeeds,y
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_VX+1,y
    YKEEP
    CALL VecApplyVelocityX
@at0:
    rts

; @original StepFramesFacingPlayerE 71:C9A4
; WHAT IT DOES: Turns the object to face the player and steps its animation along the list whose
; pointer is the pair of bytes at overlay address $C9B9 plus Y.
; HOW: SideOfPlayer, the pointer into zTemp10-11, then StepObjectFrames as a tail jump.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y the list's offset, D clear. Exit: as StepObjectFrames. Clobbers zTemp00,
; zTemp10-11.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 8
; @disc ptrs StepFramesFacingPlayerELists 71:C9B9 4
StepFramesFacingPlayerE:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
.a16
    lda StepFramesFacingPlayerELists,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original StartWithFrameByNextKind 71:CCB0
; WHAT IT DOES: Starts the object from its record, clears f3568, and gives it a frame from a two
; byte table at overlay address $CCC7 by bit 4 of its next_kind.
; HOW: LoadObjectRecord, one table read.
; Entry: X object, D clear. Exit: A the frame, N, Z from it; C bit 3 of next_kind; Y 0 or 1.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 8
; @disc bytes StartWithFrameByNextKindFrames 71:CCC7 2
StartWithFrameByNextKind:
.a8
.i8
    CALL VecLoadObjectRecord
    stz OBJ_WORK_F,x
    lda OBJ_START_ARG,x
    lsr a
    lsr a
    lsr a
    lsr a
    and #$01
    tay
    lda StartWithFrameByNextKindFrames,y
    sta OBJ_FRAME,x
    rts

; @original AnimateByKindThenNextState 71:CCEC
; WHAT IT DOES: Animates the object along one of two lists (pointers at overlay address $CD0F)
; picked by bit 4 of its next_kind; when the list has ended it sets f3250 to 2 and moves the
; object on to its next state.
; HOW: StepObjectFrames.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, D clear. Exit: as StepObjectFrames, or at the end A 2 and N, Z from the new
; state. Clobbers zTemp10-11.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 8
; @disc ptrs AnimateByKindThenNextStateLists 71:CD0F 2
AnimateByKindThenNextState:
.a8
.i8
    lda OBJ_START_ARG,x
    lsr a
    lsr a
    lsr a
    lsr a
    and #$01
    asl a
    tay
    rep #$20
.a16
    lda AnimateByKindThenNextStateLists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original AnimateAndSpawnThenPause 71:CA86
; WHAT IT DOES: While its next_kind is not 0, or the player is within $70 along X, it animates facing the player
; (list 2) and, on the frame change to frame $6B, starts an object of type $41 at its place from a free slot from
; $30. When the list ends, or the player is farther away with next_kind 0, it stops its animation, enters state 3 and
; takes a life_timer from a table at overlay address $CAC7 by two bits of f3568, which it counts up.
; HOW: DistanceXToPlayer, StepFramesFacingPlayerE, FindFreeSlotFrom30, StartObjectAtPlace as a tail jump.
; Entry: X object, D clear. Exit: after a spawn as StartObjectAtPlace left them; pausing: A the timer, N, Z from it,
; Y the table index; otherwise the failing test or the step's flags.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 8
; @disc bytes AnimateAndSpawnThenPauseWaits 71:CAC7 4
AnimateAndSpawnThenPause:
.a8
.i8
    lda OBJ_START_ARG,x
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$70
    bcs @at1
@at0:
    ldy #$02
    jsr StepFramesFacingPlayerE
    beq @at1
    bcc @at2
    lda OBJ_FRAME,x
    cmp #$6B
    bne @at2
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$41
    JUMP VecStartObjectAtPlace
@at1:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    and #$03
    tay
    lda AnimateAndSpawnThenPauseWaits,y
    sta OBJ_WORK_D,x
@at2:
    rts

; @original StartLobTowardPlayerB 71:CBB2
; WHAT IT DOES: StartLobTowardPlayer in this stage's overlay, with its table at overlay address $CBED.
; HOW: The shared body.
; Entry, exit: as StartLobTowardPlayer.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; its tables are read from the disc into this file (@disc).
; @disc load stage 8
; @disc bytes StartLobTowardPlayerBSpeeds 71:CBED 16
StartLobTowardPlayerB:
.a8
.i8
    lda OBJ_STATE,x
    bne StepLobArcB
    CALL VecLoadObjectRecord
    lda #$F0
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda StartLobTowardPlayerBSpeeds,y
    sta OBJ_VX,x
    lda #$FB80
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original StepLobArcB 71:CBFD
; WHAT IT DOES: StepLobArc with the frame list at overlay address $C9EF.
; HOW: The shared body.
; Entry, exit: as StepLobArc.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (native 16-bit words where both halves move together; a half touched alone is a byte access), X and Y kept; the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepLobArcB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_LC9EF)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VY,y
    adc #$0024
    sta OBJ_VY,y
    sep #$20
.a8
    JUMP VecApplyVelocity

