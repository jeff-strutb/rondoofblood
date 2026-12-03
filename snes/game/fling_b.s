; Objects flung from another object, in the Secret stages' overlays: asm/rondo/object/fling_b.s converted for the SA-1. Each overlay
; has the same four states (load, launch, wait, fly); the state tables are the disc's, read at build time and entered by an RTS dispatch
; (the original's jump through zTemp00-01: the port does not leave the handler's address there). The lists handed to
; StepObjectFrames are native addresses of the lists in this file (the callee reads them with the caller's data bank).
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
; The launch routines write OBJ_VX / OBJ_VY as 16-bit words (the speed tables' words); the random step is a byte store to the word's high byte, as the original.

.p816
.include "state.inc"

.export FlungObject05CB, FlungObjectLaunch05CB, FlungObjectWait, FlungObjectFly05CB
.export FlungObject072B, FlungObjectFly072B, FlungObject088D, FlungObjectFly088D
.export FlungObject09EC, FlungObjectLaunch09EC, FlungObjectFly09EC, FlungObject0B4B
.export FlungObjectLaunch0B4B, FlungObjectFly0B4B, FlungObject0CAB, FlungObjectLaunch0CAB
.export FlungObjectFly0CAB, FlungObject0E0A, FlungObjectLaunch0E0A, FlungObjectFly0E0A
.export FlungObject0F6A, FlungObjectLaunch0F6A, FlungObjectFly0F6A, FlungObject10CB
.export FlungObjectLaunch10CB, FlungObjectFly10CB, FlungObject13FB, FlungObjectLaunch13FB
.export FlungObjectFly13FB, FlungObject16CB, FlungObjectLaunch16CB, FlungObjectFly16CB
.export FlungObject18DB, FlungObjectLaunch18DB, FlungObjectFly18DB, FlungObjectWait072B
.export FlungObjectWait088D, FlungObjectWait09EC, FlungObjectWait0B4B, FlungObjectWait0CAB
.export FlungObjectWait0E0A, FlungObjectWait0F6A, FlungObjectWait10CB, FlungObjectWait13FB
.export FlungObjectWait16CB, FlungObjectWait072B_at0, FlungObjectWait088D_at0, FlungObjectWait09EC_at0
.export FlungObjectWait0B4B_at0, FlungObjectWait0CAB_at0, FlungObjectWait0E0A_at0, FlungObjectWait0F6A_at0
.export FlungObjectWait10CB_at0, FlungObjectWait13FB_at0, FlungObjectWait16CB_at0

.segment "CODE"
.a8
.i8

; @original FlungObject05CB 70:B02A
; WHAT IT DOES: An object flung from another (Secret stage 02): cleared unless the slot it was flung from holds
; kind $22; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $B049; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject05CBStates: the handlers by state
; @disc load scene 24
; @disc rets FlungObject05CBStates 70:B049 4 pick=40D2:VecLoadObjectRecord,B051:FlungObjectLaunch05CB,B0B9:FlungObjectWait,B0C2:FlungObjectFly05CB
FlungObject05CB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$22
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject05CBStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectLaunch05CB 70:B051
; WHAT IT DOES: Launches a flung object (Secret stage 02): placed on its source and moved a random step from it,
; given a wait of 1 to 4 frames and one of four speeds on each axis, its animation restarted, to its next state.
; HOW: CopyObjectPlaceBack, five NextRandoms, one ApplyVelocity; the speeds' words at $B0A9 and $B0B1.
; HOW (port): the speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store, put back); the random step stays a byte store to the high byte. Flags: N Z from the INC of the state as the original; A the speed's low byte, Y the table index, C 0 and V unchanged.
; Entry: X object. Exit: A the Y speed's low byte, Y its index, C 0, V from the last NextRandom, N and Z from the
; new state.
; FlungObjectLaunch05CBSpeedsX: four X speeds, low byte then high
; @disc load scene 24
; @disc bytes FlungObjectLaunch05CBSpeedsX 70:B0A9 8
; FlungObjectLaunch05CBSpeedsY: four Y speeds, low byte then high
; @disc load scene 24
; @disc bytes FlungObjectLaunch05CBSpeedsY 70:B0B1 8
FlungObjectLaunch05CB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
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
    sta OBJ_FLING_WAIT,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch05CBSpeedsX,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch05CBSpeedsY,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original FlungObjectWait 70:B0B9
; WHAT IT DOES: A flung object waits: its wait (OBJ_FLING_WAIT) is counted down, and at zero it goes to its next state.
; HOW: DEC, and INC of the state when it reaches zero. The same nine bytes follow every copy of the launch.
; Entry: X object. Exit: N and Z from the wait left, or from the new state; A, X, Y, C and V kept.
FlungObjectWait:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original FlungObjectFly05CB 70:B0C2
; WHAT IT DOES: A flung object flies (Secret stage 02): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $B0D8 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly05CBList: the list at $B0D8 that FlungObjectFly05CB hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 24
; @disc bytes FlungObjectFly05CBList 70:B0D8 12
FlungObjectFly05CB:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly05CBList
    sta <zTemp11
    lda #<FlungObjectFly05CBList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject072B 70:B05A
; WHAT IT DOES: An object flung from another (Secret stage 03): cleared unless the slot it was flung from holds
; kind $22; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $B079; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject072BStates: the handlers by state
; @disc load scene 27
; @disc rets FlungObject072BStates 70:B079 4 pick=40D2:VecLoadObjectRecord,B081:ThrownPiece072B,B0F1:FlungObjectWait072B,B0FA:FlungObjectFly072B
FlungObject072B:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$22
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject072BStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectFly072B 70:B0FA
; WHAT IT DOES: A flung object flies (Secret stage 03): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $B110 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly072BList: the list at $B110 that FlungObjectFly072B hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 27
; @disc bytes FlungObjectFly072BList 70:B110 12
FlungObjectFly072B:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly072BList
    sta <zTemp11
    lda #<FlungObjectFly072BList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject088D 71:C166
; WHAT IT DOES: An object flung from another (Secret stage 04): cleared unless the slot it was flung from holds
; kind $2D; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $C185; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject088DStates: the handlers by state
; @disc load scene 33
; @disc rets FlungObject088DStates 71:C185 4 pick=40D2:VecLoadObjectRecord,C18D:ScatterFromWork088D,C1F7:FlungObjectWait088D,C200:FlungObjectFly088D
FlungObject088D:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$2D
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject088DStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectFly088D 71:C200
; WHAT IT DOES: A flung object flies (Secret stage 04): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $C216 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly088DList: the list at $C216 that FlungObjectFly088D hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 33
; @disc bytes FlungObjectFly088DList 71:C216 12
FlungObjectFly088D:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly088DList
    sta <zTemp11
    lda #<FlungObjectFly088DList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject09EC 70:BEAF
; WHAT IT DOES: An object flung from another (Secret stage 05): cleared unless the slot it was flung from holds
; kind $31; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $BECE; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject09ECStates: the handlers by state
; @disc load scene 39
; @disc rets FlungObject09ECStates 70:BECE 4 pick=40D2:VecLoadObjectRecord,BED6:FlungObjectLaunch09EC,BF3E:FlungObjectWait09EC,BF47:FlungObjectFly09EC
FlungObject09EC:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$31
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject09ECStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectLaunch09EC 70:BED6
; WHAT IT DOES: Launches a flung object (Secret stage 05): placed on its source and moved a random step from it,
; given a wait of 1 to 4 frames and one of four speeds on each axis, its animation restarted, to its next state.
; HOW: CopyObjectPlaceBack, five NextRandoms, one ApplyVelocity; the speeds' words at $BF2E and $BF36.
; HOW (port): the speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store, put back); the random step stays a byte store to the high byte. Flags: N Z from the INC of the state as the original; A the speed's low byte, Y the table index, C 0 and V unchanged.
; Entry: X object. Exit: A the Y speed's low byte, Y its index, C 0, V from the last NextRandom, N and Z from the
; new state.
; FlungObjectLaunch09ECSpeedsX: four X speeds, low byte then high
; @disc load scene 39
; @disc bytes FlungObjectLaunch09ECSpeedsX 70:BF2E 8
; FlungObjectLaunch09ECSpeedsY: four Y speeds, low byte then high
; @disc load scene 39
; @disc bytes FlungObjectLaunch09ECSpeedsY 70:BF36 17
FlungObjectLaunch09EC:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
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
    sta OBJ_FLING_WAIT,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch09ECSpeedsX,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch09ECSpeedsY,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original FlungObjectFly09EC 70:BF47
; WHAT IT DOES: A flung object flies (Secret stage 05): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $BF5D through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly09ECList: the list at $BF5D that FlungObjectFly09EC hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 39
; @disc bytes FlungObjectFly09ECList 70:BF5D 12
FlungObjectFly09EC:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly09ECList
    sta <zTemp11
    lda #<FlungObjectFly09ECList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject0B4B 70:B2B5
; WHAT IT DOES: An object flung from another (Secret stage 06): cleared unless the slot it was flung from holds
; kind $21; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $B2D4; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject0B4BStates: the handlers by state
; @disc load scene 45
; @disc rets FlungObject0B4BStates 70:B2D4 4 pick=40D2:VecLoadObjectRecord,B2DC:FlungObjectLaunch0B4B,B344:FlungObjectWait0B4B,B34D:FlungObjectFly0B4B
FlungObject0B4B:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$21
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject0B4BStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectLaunch0B4B 70:B2DC
; WHAT IT DOES: Launches a flung object (Secret stage 06): placed on its source and moved a random step from it,
; given a wait of 1 to 4 frames and one of four speeds on each axis, its animation restarted, to its next state.
; HOW: CopyObjectPlaceBack, five NextRandoms, one ApplyVelocity; the speeds' words at $B334 and $B33C.
; HOW (port): the speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store, put back); the random step stays a byte store to the high byte. Flags: N Z from the INC of the state as the original; A the speed's low byte, Y the table index, C 0 and V unchanged.
; Entry: X object. Exit: A the Y speed's low byte, Y its index, C 0, V from the last NextRandom, N and Z from the
; new state.
; FlungObjectLaunch0B4BSpeedsX: four X speeds, low byte then high
; @disc load scene 45
; @disc bytes FlungObjectLaunch0B4BSpeedsX 70:B334 8
; FlungObjectLaunch0B4BSpeedsY: four Y speeds, low byte then high
; @disc load scene 45
; @disc bytes FlungObjectLaunch0B4BSpeedsY 70:B33C 17
FlungObjectLaunch0B4B:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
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
    sta OBJ_FLING_WAIT,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch0B4BSpeedsX,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch0B4BSpeedsY,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original FlungObjectFly0B4B 70:B34D
; WHAT IT DOES: A flung object flies (Secret stage 06): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $B363 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly0B4BList: the list at $B363 that FlungObjectFly0B4B hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 45
; @disc bytes FlungObjectFly0B4BList 70:B363 12
FlungObjectFly0B4B:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly0B4BList
    sta <zTemp11
    lda #<FlungObjectFly0B4BList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject0CAB 70:B076
; WHAT IT DOES: An object flung from another (Secret stage 07): cleared unless the slot it was flung from holds
; kind $2E; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $B095; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject0CABStates: the handlers by state
; @disc load scene 51
; @disc rets FlungObject0CABStates 70:B095 4 pick=40D2:VecLoadObjectRecord,B09D:FlungObjectLaunch0CAB,B105:FlungObjectWait0CAB,B10E:FlungObjectFly0CAB
FlungObject0CAB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$2E
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject0CABStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectLaunch0CAB 70:B09D
; WHAT IT DOES: Launches a flung object (Secret stage 07): placed on its source and moved a random step from it,
; given a wait of 1 to 4 frames and one of four speeds on each axis, its animation restarted, to its next state.
; HOW: CopyObjectPlaceBack, five NextRandoms, one ApplyVelocity; the speeds' words at $B0F5 and $B0FD.
; HOW (port): the speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store, put back); the random step stays a byte store to the high byte. Flags: N Z from the INC of the state as the original; A the speed's low byte, Y the table index, C 0 and V unchanged.
; Entry: X object. Exit: A the Y speed's low byte, Y its index, C 0, V from the last NextRandom, N and Z from the
; new state.
; FlungObjectLaunch0CABSpeedsX: four X speeds, low byte then high
; @disc load scene 51
; @disc bytes FlungObjectLaunch0CABSpeedsX 70:B0F5 8
; FlungObjectLaunch0CABSpeedsY: four Y speeds, low byte then high
; @disc load scene 51
; @disc bytes FlungObjectLaunch0CABSpeedsY 70:B0FD 17
FlungObjectLaunch0CAB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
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
    sta OBJ_FLING_WAIT,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch0CABSpeedsX,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch0CABSpeedsY,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original FlungObjectFly0CAB 70:B10E
; WHAT IT DOES: A flung object flies (Secret stage 07): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $B124 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly0CABList: the list at $B124 that FlungObjectFly0CAB hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 51
; @disc bytes FlungObjectFly0CABList 70:B124 12
FlungObjectFly0CAB:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly0CABList
    sta <zTemp11
    lda #<FlungObjectFly0CABList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject0E0A 70:AE3A
; WHAT IT DOES: An object flung from another (Secret stage 08): cleared unless the slot it was flung from holds
; kind $21; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $AE59; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject0E0AStates: the handlers by state
; @disc load scene 57
; @disc rets FlungObject0E0AStates 70:AE59 4 pick=40D2:VecLoadObjectRecord,AE61:FlungObjectLaunch0E0A,AEC9:FlungObjectWait0E0A,AED2:FlungObjectFly0E0A
FlungObject0E0A:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$21
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject0E0AStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectLaunch0E0A 70:AE61
; WHAT IT DOES: Launches a flung object (Secret stage 08): placed on its source and moved a random step from it,
; given a wait of 1 to 4 frames and one of four speeds on each axis, its animation restarted, to its next state.
; HOW: CopyObjectPlaceBack, five NextRandoms, one ApplyVelocity; the speeds' words at $AEB9 and $AEC1.
; HOW (port): the speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store, put back); the random step stays a byte store to the high byte. Flags: N Z from the INC of the state as the original; A the speed's low byte, Y the table index, C 0 and V unchanged.
; Entry: X object. Exit: A the Y speed's low byte, Y its index, C 0, V from the last NextRandom, N and Z from the
; new state.
; FlungObjectLaunch0E0ASpeedsX: four X speeds, low byte then high
; @disc load scene 57
; @disc bytes FlungObjectLaunch0E0ASpeedsX 70:AEB9 8
; FlungObjectLaunch0E0ASpeedsY: four Y speeds, low byte then high
; @disc load scene 57
; @disc bytes FlungObjectLaunch0E0ASpeedsY 70:AEC1 17
FlungObjectLaunch0E0A:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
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
    sta OBJ_FLING_WAIT,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch0E0ASpeedsX,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch0E0ASpeedsY,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original FlungObjectFly0E0A 70:AED2
; WHAT IT DOES: A flung object flies (Secret stage 08): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $AEE8 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly0E0AList: the list at $AEE8 that FlungObjectFly0E0A hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 57
; @disc bytes FlungObjectFly0E0AList 70:AEE8 12
FlungObjectFly0E0A:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly0E0AList
    sta <zTemp11
    lda #<FlungObjectFly0E0AList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject0F6A 70:AF66
; WHAT IT DOES: An object flung from another (Secret stage 09): cleared unless the slot it was flung from holds
; kind $22; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $AF85; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject0F6AStates: the handlers by state
; @disc load scene 63
; @disc rets FlungObject0F6AStates 70:AF85 4 pick=40D2:VecLoadObjectRecord,AF8D:FlungObjectLaunch0F6A,AFF5:FlungObjectWait0F6A,AFFE:FlungObjectFly0F6A
FlungObject0F6A:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$22
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject0F6AStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectLaunch0F6A 70:AF8D
; WHAT IT DOES: Launches a flung object (Secret stage 09): placed on its source and moved a random step from it,
; given a wait of 1 to 4 frames and one of four speeds on each axis, its animation restarted, to its next state.
; HOW: CopyObjectPlaceBack, five NextRandoms, one ApplyVelocity; the speeds' words at $AFE5 and $AFED.
; HOW (port): the speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store, put back); the random step stays a byte store to the high byte. Flags: N Z from the INC of the state as the original; A the speed's low byte, Y the table index, C 0 and V unchanged.
; Entry: X object. Exit: A the Y speed's low byte, Y its index, C 0, V from the last NextRandom, N and Z from the
; new state.
; FlungObjectLaunch0F6ASpeedsX: four X speeds, low byte then high
; @disc load scene 63
; @disc bytes FlungObjectLaunch0F6ASpeedsX 70:AFE5 8
; FlungObjectLaunch0F6ASpeedsY: four Y speeds, low byte then high
; @disc load scene 63
; @disc bytes FlungObjectLaunch0F6ASpeedsY 70:AFED 17
FlungObjectLaunch0F6A:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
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
    sta OBJ_FLING_WAIT,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch0F6ASpeedsX,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch0F6ASpeedsY,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original FlungObjectFly0F6A 70:AFFE
; WHAT IT DOES: A flung object flies (Secret stage 09): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $B014 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly0F6AList: the list at $B014 that FlungObjectFly0F6A hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 63
; @disc bytes FlungObjectFly0F6AList 70:B014 12
FlungObjectFly0F6A:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly0F6AList
    sta <zTemp11
    lda #<FlungObjectFly0F6AList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject10CB 70:B0C2
; WHAT IT DOES: An object flung from another (Secret stage 0A): cleared unless the slot it was flung from holds
; kind $29; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $B0E1; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject10CBStates: the handlers by state
; @disc load scene 69
; @disc rets FlungObject10CBStates 70:B0E1 4 pick=40D2:VecLoadObjectRecord,B0E9:FlungObjectLaunch10CB,B151:FlungObjectWait10CB,B15A:FlungObjectFly10CB
FlungObject10CB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$29
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject10CBStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectLaunch10CB 70:B0E9
; WHAT IT DOES: Launches a flung object (Secret stage 0A): placed on its source and moved a random step from it,
; given a wait of 1 to 4 frames and one of four speeds on each axis, its animation restarted, to its next state.
; HOW: CopyObjectPlaceBack, five NextRandoms, one ApplyVelocity; the speeds' words at $B141 and $B149.
; HOW (port): the speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store, put back); the random step stays a byte store to the high byte. Flags: N Z from the INC of the state as the original; A the speed's low byte, Y the table index, C 0 and V unchanged.
; Entry: X object. Exit: A the Y speed's low byte, Y its index, C 0, V from the last NextRandom, N and Z from the
; new state.
; FlungObjectLaunch10CBSpeedsX: four X speeds, low byte then high
; @disc load scene 69
; @disc bytes FlungObjectLaunch10CBSpeedsX 70:B141 8
; FlungObjectLaunch10CBSpeedsY: four Y speeds, low byte then high
; @disc load scene 69
; @disc bytes FlungObjectLaunch10CBSpeedsY 70:B149 17
FlungObjectLaunch10CB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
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
    sta OBJ_FLING_WAIT,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch10CBSpeedsX,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch10CBSpeedsY,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original FlungObjectFly10CB 70:B15A
; WHAT IT DOES: A flung object flies (Secret stage 0A): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $B170 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly10CBList: the list at $B170 that FlungObjectFly10CB hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 69
; @disc bytes FlungObjectFly10CBList 70:B170 12
FlungObjectFly10CB:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly10CBList
    sta <zTemp11
    lda #<FlungObjectFly10CBList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject13FB 70:B084
; WHAT IT DOES: An object flung from another (Secret stage 0C): cleared unless the slot it was flung from holds
; kind $43; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $B0A3; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject13FBStates: the handlers by state
; @disc load scene 78
; @disc rets FlungObject13FBStates 70:B0A3 4 pick=40D2:VecLoadObjectRecord,B0AB:FlungObjectLaunch13FB,B113:FlungObjectWait13FB,B11C:FlungObjectFly13FB
FlungObject13FB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$43
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject13FBStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectLaunch13FB 70:B0AB
; WHAT IT DOES: Launches a flung object (Secret stage 0C): placed on its source and moved a random step from it,
; given a wait of 1 to 4 frames and one of four speeds on each axis, its animation restarted, to its next state.
; HOW: CopyObjectPlaceBack, five NextRandoms, one ApplyVelocity; the speeds' words at $B103 and $B10B.
; HOW (port): the speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store, put back); the random step stays a byte store to the high byte. Flags: N Z from the INC of the state as the original; A the speed's low byte, Y the table index, C 0 and V unchanged.
; Entry: X object. Exit: A the Y speed's low byte, Y its index, C 0, V from the last NextRandom, N and Z from the
; new state.
; FlungObjectLaunch13FBSpeedsX: four X speeds, low byte then high
; @disc load scene 78
; @disc bytes FlungObjectLaunch13FBSpeedsX 70:B103 8
; FlungObjectLaunch13FBSpeedsY: four Y speeds, low byte then high
; @disc load scene 78
; @disc bytes FlungObjectLaunch13FBSpeedsY 70:B10B 17
FlungObjectLaunch13FB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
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
    sta OBJ_FLING_WAIT,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch13FBSpeedsX,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch13FBSpeedsY,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original FlungObjectFly13FB 70:B11C
; WHAT IT DOES: A flung object flies (Secret stage 0C): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $B132 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly13FBList: the list at $B132 that FlungObjectFly13FB hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 78
; @disc bytes FlungObjectFly13FBList 70:B132 12
FlungObjectFly13FB:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly13FBList
    sta <zTemp11
    lda #<FlungObjectFly13FBList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject16CB 70:B092
; WHAT IT DOES: An object flung from another (Secret stage 0E): cleared unless the slot it was flung from holds
; kind $29; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $B0B1; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject16CBStates: the handlers by state
; @disc load scene 84
; @disc rets FlungObject16CBStates 70:B0B1 4 pick=40D2:VecLoadObjectRecord,B0B9:FlungObjectLaunch16CB,B121:FlungObjectWait16CB,B12A:FlungObjectFly16CB
FlungObject16CB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$29
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject16CBStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectLaunch16CB 70:B0B9
; WHAT IT DOES: Launches a flung object (Secret stage 0E): placed on its source and moved a random step from it,
; given a wait of 1 to 4 frames and one of four speeds on each axis, its animation restarted, to its next state.
; HOW: CopyObjectPlaceBack, five NextRandoms, one ApplyVelocity; the speeds' words at $B111 and $B119.
; HOW (port): the speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store, put back); the random step stays a byte store to the high byte. Flags: N Z from the INC of the state as the original; A the speed's low byte, Y the table index, C 0 and V unchanged.
; Entry: X object. Exit: A the Y speed's low byte, Y its index, C 0, V from the last NextRandom, N and Z from the
; new state.
; FlungObjectLaunch16CBSpeedsX: four X speeds, low byte then high
; @disc load scene 84
; @disc bytes FlungObjectLaunch16CBSpeedsX 70:B111 8
; FlungObjectLaunch16CBSpeedsY: four Y speeds, low byte then high
; @disc load scene 84
; @disc bytes FlungObjectLaunch16CBSpeedsY 70:B119 17
FlungObjectLaunch16CB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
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
    sta OBJ_FLING_WAIT,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch16CBSpeedsX,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch16CBSpeedsY,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original FlungObjectFly16CB 70:B12A
; WHAT IT DOES: A flung object flies (Secret stage 0E): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $B140 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly16CBList: the list at $B140 that FlungObjectFly16CB hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 84
; @disc bytes FlungObjectFly16CBList 70:B140 12
FlungObjectFly16CB:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly16CBList
    sta <zTemp11
    lda #<FlungObjectFly16CBList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObject18DB 70:B09A
; WHAT IT DOES: An object flung from another (Stage 10): cleared unless the slot it was flung from holds
; kind $30; else its state's handler runs (load its record, launch, wait, fly).
; HOW: One compare, then JumpByStateTableBody with the table at $B0B9; ClearObject through its vector by a tail JMP.
; Entry: X object. Exit: cleared: A the source's kind, N, Z and C from the compare, Y the source; else as the jump:
; A the handler's high byte, Y the doubled state, C the state's bit 7.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; FlungObject18DBStates: the handlers by state
; @disc load scene 87
; @disc rets FlungObject18DBStates 70:B0B9 4 pick=40D2:VecLoadObjectRecord,B0C1:FlungObjectLaunch18DB,B129:FlungObjectWait18DB,B132:FlungObjectFly18DB
FlungObject18DB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
    lda OBJ_KIND,y
    cmp #$30
    beq @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda FlungObject18DBStates,y
    pha
    sep #$20
.a8
    rts

; @original FlungObjectLaunch18DB 70:B0C1
; WHAT IT DOES: Launches a flung object (Stage 10): placed on its source and moved a random step from it,
; given a wait of 1 to 4 frames and one of four speeds on each axis, its animation restarted, to its next state.
; HOW: CopyObjectPlaceBack, five NextRandoms, one ApplyVelocity; the speeds' words at $B119 and $B121.
; HOW (port): the speed is one 16-bit copy of the table's word into OBJ_VX / OBJ_VY (slot doubled in X for the store, put back); the random step stays a byte store to the high byte. Flags: N Z from the INC of the state as the original; A the speed's low byte, Y the table index, C 0 and V unchanged.
; Entry: X object. Exit: A the Y speed's low byte, Y its index, C 0, V from the last NextRandom, N and Z from the
; new state.
; FlungObjectLaunch18DBSpeedsX: four X speeds, low byte then high
; @disc load scene 87
; @disc bytes FlungObjectLaunch18DBSpeedsX 70:B119 8
; FlungObjectLaunch18DBSpeedsY: four Y speeds, low byte then high
; @disc load scene 87
; @disc bytes FlungObjectLaunch18DBSpeedsY 70:B121 8
FlungObjectLaunch18DB:
.a8
.i8
    ldy OBJ_FLING_SOURCE,x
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
    sta OBJ_FLING_WAIT,x
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch18DBSpeedsX,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX,x
    txa
    lsr a
    tax
    sep #$20
.a8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda FlungObjectLaunch18DBSpeedsY,y
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    txa
    lsr a
    tax
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts

; @original FlungObjectFly18DB 70:B132
; WHAT IT DOES: A flung object flies (Stage 10): it moves and plays its frames; when the list ends it is
; launched again (state 1).
; HOW: ApplyVelocity, then StepObjectFrames on the list at $B148 through zTemp10-11.
; Entry: X object. Exit: list ended: A 1, N and Z from it, C 0; else A $FF, C set when the frame changed; Y as
; StepObjectFrames leaves it, V from ApplyVelocity.
; FlungObjectFly18DBList: the list at $B148 that FlungObjectFly18DB hands over in zTemp10-11 to VecStepObjectFrames
; @disc load scene 87
; @disc bytes FlungObjectFly18DBList 70:B148 12
FlungObjectFly18DB:
.a8
.i8
    CALL VecApplyVelocity
    lda #>FlungObjectFly18DBList
    sta <zTemp11
    lda #<FlungObjectFly18DBList
    sta <zTemp10
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original FlungObjectWait072B 70:B0F1
; WHAT IT DOES: FlungObjectWait in the overlay 072B: the same nine bytes at another address, which the listing does not
; hold as a routine of their own (the flung object's wait state, entered through the state table; the disc's bytes were compared).
; HOW: DEC of OBJ_FLING_WAIT, and INC of the state when it reaches zero.
; Entry: X object. Exit: as FlungObjectWait.
FlungObjectWait072B:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne FlungObjectWait072B_at0
    inc OBJ_STATE,x
FlungObjectWait072B_at0:
    rts

; @original FlungObjectWait088D 71:C1F7
; WHAT IT DOES: FlungObjectWait in the overlay 088D: the same nine bytes at another address, which the listing does not
; hold as a routine of their own (the flung object's wait state, entered through the state table; the disc's bytes were compared).
; HOW: DEC of OBJ_FLING_WAIT, and INC of the state when it reaches zero.
; Entry: X object. Exit: as FlungObjectWait.
FlungObjectWait088D:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne FlungObjectWait088D_at0
    inc OBJ_STATE,x
FlungObjectWait088D_at0:
    rts

; @original FlungObjectWait09EC 70:BF3E
; WHAT IT DOES: FlungObjectWait in the overlay 09EC: the same nine bytes at another address, which the listing does not
; hold as a routine of their own (the flung object's wait state, entered through the state table; the disc's bytes were compared).
; HOW: DEC of OBJ_FLING_WAIT, and INC of the state when it reaches zero.
; Entry: X object. Exit: as FlungObjectWait.
FlungObjectWait09EC:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne FlungObjectWait09EC_at0
    inc OBJ_STATE,x
FlungObjectWait09EC_at0:
    rts

; @original FlungObjectWait0B4B 70:B344
; WHAT IT DOES: FlungObjectWait in the overlay 0B4B: the same nine bytes at another address, which the listing does not
; hold as a routine of their own (the flung object's wait state, entered through the state table; the disc's bytes were compared).
; HOW: DEC of OBJ_FLING_WAIT, and INC of the state when it reaches zero.
; Entry: X object. Exit: as FlungObjectWait.
FlungObjectWait0B4B:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne FlungObjectWait0B4B_at0
    inc OBJ_STATE,x
FlungObjectWait0B4B_at0:
    rts

; @original FlungObjectWait0CAB 70:B105
; WHAT IT DOES: FlungObjectWait in the overlay 0CAB: the same nine bytes at another address, which the listing does not
; hold as a routine of their own (the flung object's wait state, entered through the state table; the disc's bytes were compared).
; HOW: DEC of OBJ_FLING_WAIT, and INC of the state when it reaches zero.
; Entry: X object. Exit: as FlungObjectWait.
FlungObjectWait0CAB:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne FlungObjectWait0CAB_at0
    inc OBJ_STATE,x
FlungObjectWait0CAB_at0:
    rts

; @original FlungObjectWait0E0A 70:AEC9
; WHAT IT DOES: FlungObjectWait in the overlay 0E0A: the same nine bytes at another address, which the listing does not
; hold as a routine of their own (the flung object's wait state, entered through the state table; the disc's bytes were compared).
; HOW: DEC of OBJ_FLING_WAIT, and INC of the state when it reaches zero.
; Entry: X object. Exit: as FlungObjectWait.
FlungObjectWait0E0A:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne FlungObjectWait0E0A_at0
    inc OBJ_STATE,x
FlungObjectWait0E0A_at0:
    rts

; @original FlungObjectWait0F6A 70:AFF5
; WHAT IT DOES: FlungObjectWait in the overlay 0F6A: the same nine bytes at another address, which the listing does not
; hold as a routine of their own (the flung object's wait state, entered through the state table; the disc's bytes were compared).
; HOW: DEC of OBJ_FLING_WAIT, and INC of the state when it reaches zero.
; Entry: X object. Exit: as FlungObjectWait.
FlungObjectWait0F6A:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne FlungObjectWait0F6A_at0
    inc OBJ_STATE,x
FlungObjectWait0F6A_at0:
    rts

; @original FlungObjectWait10CB 70:B151
; WHAT IT DOES: FlungObjectWait in the overlay 10CB: the same nine bytes at another address, which the listing does not
; hold as a routine of their own (the flung object's wait state, entered through the state table; the disc's bytes were compared).
; HOW: DEC of OBJ_FLING_WAIT, and INC of the state when it reaches zero.
; Entry: X object. Exit: as FlungObjectWait.
FlungObjectWait10CB:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne FlungObjectWait10CB_at0
    inc OBJ_STATE,x
FlungObjectWait10CB_at0:
    rts

; @original FlungObjectWait13FB 70:B113
; WHAT IT DOES: FlungObjectWait in the overlay 13FB: the same nine bytes at another address, which the listing does not
; hold as a routine of their own (the flung object's wait state, entered through the state table; the disc's bytes were compared).
; HOW: DEC of OBJ_FLING_WAIT, and INC of the state when it reaches zero.
; Entry: X object. Exit: as FlungObjectWait.
FlungObjectWait13FB:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne FlungObjectWait13FB_at0
    inc OBJ_STATE,x
FlungObjectWait13FB_at0:
    rts

; @original FlungObjectWait16CB 70:B121
; WHAT IT DOES: FlungObjectWait in the overlay 16CB: the same nine bytes at another address, which the listing does not
; hold as a routine of their own (the flung object's wait state, entered through the state table; the disc's bytes were compared).
; HOW: DEC of OBJ_FLING_WAIT, and INC of the state when it reaches zero.
; Entry: X object. Exit: as FlungObjectWait.
FlungObjectWait16CB:
.a8
.i8
    dec OBJ_FLING_WAIT,x
    bne FlungObjectWait16CB_at0
    inc OBJ_STATE,x
FlungObjectWait16CB_at0:
    rts

