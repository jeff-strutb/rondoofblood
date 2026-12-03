; Object calls, calls_b36: asm/rondo/object/calls_b36.s converted for the SA-1 (16 routines).
.p816
.include "state.inc"
.export AimByPlayerSide088B, AccelUntilStill088B, SoundWhenRouteTwo0EBB, DriftUpThenCount0EBB, CountedDrift0EBB, ChooseByDistance0EBE
.export ChooseByDistanceAndFacing0EBE, ChooseActByDistance0EBEHandlerC901, LaunchByArg10CC, LaunchByMotion10CC, ListThenFall10CC, StruckDoor12D0
.export FallToFloorOne161B, ScatterByFacing161B, ListAndMove161B, RecordWhenRouted161F, ChooseByDistance0EBE_011, ChooseByDistanceAndFacing0EBE_017
.export ChooseByDistanceAndFacing0EBE_01D, ChooseByDistanceAndFacing0EBE_023, CountedDrift0EBB_009, LaunchByMotion10CC_005

.segment "CODE"
.a8
.i8

; @original AimByPlayerSide088B 70:B396
; WHAT IT DOES: Faces the player and takes an X speed that way; then AccelUntilStill088B.
; HOW: The speed from the table is one 16-bit copy into OBJ_VX (X holds the doubled slot inside the run and is restored).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 31 33
; @disc bytes AimByPlayerSide088BSpeeds 70:B3B5 4
AimByPlayerSide088B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne AccelUntilStill088B
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda AimByPlayerSide088BSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
    rts

; @original AccelUntilStill088B 70:B3B9
; WHAT IT DOES: Frame list 12; except in frame 12, moves along X and changes the speed by facing until it is 0 (state 3), else on to $B141.
; HOW: OBJ_VX gets the acceleration added as a 16-bit add and is tested for zero as the word the add left (Z identical to the original's ora of both halves); X holds the doubled slot until the branch and is restored on each side.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes AccelUntilStill088BAccel 70:B3EE 4
AccelUntilStill088B:
.a8
.i8
    ldy #$0C
    CALL StepListByIndex088A
    lda OBJ_FRAME,x
    cmp #$0C
    beq @at0
    CALL VecApplyVelocityX
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    clc
    lda OBJ_VX,x
    adc AccelUntilStill088BAccel,y
    sta OBJ_VX,x
    sep #$20
    .a8
    beq @at2
    plx
    JUMP LeaveWhenOff088B
@at2:
    plx
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original SoundWhenRouteTwo0EBB 70:B103
; WHAT IT DOES: When zField85 is 2: sound $C8 and the state on.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
SoundWhenRouteTwo0EBB:
.a8
.i8
    lda <zField85
    cmp #$02
    bne @rts1
    lda #$C8
    CALL VecSoundCommand
    inc OBJ_STATE,x
    rts
@rts1:
    rts

; @original DriftUpThenCount0EBB 70:B112
; WHAT IT DOES: A dot up, then the count CountedDrift0EBB ends with (its branch for zField82 3).
; HOW: OBJ_Y's low byte alone is counted down (byte data, never borrowed from the high byte); the slot doubled in Y.
; Entry: X object. Exit: no caller reads a register after it.
DriftUpThenCount0EBB:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y,y
    dec a
    sta OBJ_Y,y
    bra CountedDrift0EBB_009

; @original CountedDrift0EBB 70:B117
; WHAT IT DOES: A dot down (up when zField82 is 3) for OBJ_WORK_D frames, then the state on and bit 7 of zField8C set.
; HOW: OBJ_Y's low byte alone is counted up (byte data, never carried into the high byte); the slot doubled in Y.
; Entry: X object. Exit: no caller reads a register after it.
CountedDrift0EBB:
.a8
.i8
    lda <zField82
    cmp #$03
    beq DriftUpThenCount0EBB
    txa
    asl a
    tay
    lda OBJ_Y,y
    inc a
    sta OBJ_Y,y
CountedDrift0EBB_009:
    dec OBJ_WORK_D,x
    bne CountedDrift0EBB_at0
    inc OBJ_STATE,x
    lda <zField8C
    ora #$80
    sta <zField8C
CountedDrift0EBB_at0:
    rts

; @original ChooseByDistance0EBE 71:C8C3
; WHAT IT DOES: OBJ_WORK_D 0-3 by the low bits of the distance sum.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object, C as the dispatch left it (the distance sum adds it). Exit: no caller reads a register after it.
ChooseByDistance0EBE:
.a8
.i8
    CALL VecPlayerDistanceSum
    and #$07
    cmp #$02
    bcc ChooseByDistanceAndFacing0EBE_023
    cmp #$02
    beq ChooseByDistanceAndFacing0EBE_01D
    cmp #$03
    beq ChooseByDistanceAndFacing0EBE_017
ChooseByDistance0EBE_011:
    stz OBJ_WORK_D,x
    rts

; @original ChooseByDistanceAndFacing0EBE 71:C8D8
; WHAT IT DOES: OBJ_WORK_D 0-3 by the distance sum, and for the other values by whether it faces as the player does.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object, C as the dispatch left it (the distance sum adds it). Exit: no caller reads a register after it.
ChooseByDistanceAndFacing0EBE:
.a8
.i8
    CALL VecPlayerDistanceSum
    and #$07
    beq ChooseByDistanceAndFacing0EBE_at0
    cmp #$01
    beq ChooseByDistanceAndFacing0EBE_at1
    cmp #$02
    beq ChooseByDistance0EBE_011
    lda OBJ_FACING_LEFT,x
    eor OBJ_FACING_LEFT
    bne ChooseByDistance0EBE_011
ChooseByDistanceAndFacing0EBE_017:
    lda #$01
    sta OBJ_WORK_D,x
    rts
ChooseByDistanceAndFacing0EBE_at1:
ChooseByDistanceAndFacing0EBE_01D:
    lda #$02
    sta OBJ_WORK_D,x
    rts
ChooseByDistanceAndFacing0EBE_at0:
ChooseByDistanceAndFacing0EBE_023:
    lda #$03
    sta OBJ_WORK_D,x
    rts

; @original ChooseActByDistance0EBEHandlerC901 71:C901
; WHAT IT DOES: Sets OBJ_FALL_DRIFT_DELAY to 4 (the third entry of ChooseActByDistance0EBE's handler table; Stage 09's overlay).
; HOW: Decoded from the disc: the disassembly lists no routine here, only the constant that names this address.
; Entry: X object. Exit: as the last instruction left them.
ChooseActByDistance0EBEHandlerC901:
.a8
.i8
    lda #$04
    sta OBJ_FALL_DRIFT_DELAY,x
    rts

; @original LaunchByArg10CC 70:BFA4
; WHAT IT DOES: Loads; with an argument thrown by its facing and a random angle by slot $10's, else as LaunchByMotion10CC; then ListThenFall10CC.
; HOW: Only the high bytes of OBJ_VX and OBJ_VY are set (byte data: the low bytes are left as they are); the slot doubled in Y with the speed parked in B.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes LaunchByArg10CCSpeeds 70:BFC9 2
LaunchByArg10CC:
.a8
.i8
    lda OBJ_STATE,x
    bne ListThenFall10CC
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    beq LaunchByMotion10CC
    ldy OBJ_FACING_LEFT,x
    lda LaunchByArg10CCSpeeds,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$F4
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    lda OBJ_FACING_LEFT+16
    eor #$01
    bra LaunchByMotion10CC_005

; @original LaunchByMotion10CC 70:BFCB
; WHAT IT DOES: A random angle about the one for the sign of slot $10's X speed, and the state on.
; HOW: The two speed bytes $40, $04 are one 16-bit store into zTemp00-01.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes LaunchByMotion10CCCentres 70:BFF0 2
LaunchByMotion10CC:
.a8
.i8
    lda OBJ_VX+33
    rol a
    rol a
LaunchByMotion10CC_005:
    and #$01
    tay
    CALL VecNextRandom
    and #$3F
    sec
    sbc #$20
    clc
    adc LaunchByMotion10CCCentres,y
    pha
    rep #$20
    .a16
    lda #$0440
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    inc OBJ_STATE,x
    rts

; @original ListThenFall10CC 70:BFF2
; WHAT IT DOES: Plays the frame list at $C008, cleared at its end; falls and moves.
; HOW: The list pointer is one 16-bit store.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames10CD_008 71:C008 18
ListThenFall10CC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames10CD_008)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyGravity
    JUMP VecApplyVelocity

; @original StruckDoor12D0 6B:9D01
; WHAT IT DOES: A struck door, when not held and the player is ready: the route in zField8C, the sub-step 3; the argument's high nibble starts a script, else arguments 2-5 fade the CD.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
StruckDoor12D0:
.a8
.i8
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$03
    bcs @at0
    lda OBJ_START_ARG,x
    and #$0F
    inc a
    sta <zField8C
    lda CameraMode
    cmp #$01
    beq @at1
    cmp #$18
    bne @at2
@at1:
    stz CameraMode
@at2:
    lda #$03
    sta <zSubStep
    inc OBJ_STATE,x
    stz OBJ_WORK_E,x
    lda #$04
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    and #$F0
    beq @at3
    stz <zRasterEffect
    stz CameraMode
    cmp #$F0
    beq @at0
    lsr a
    lsr a
    lsr a
    lsr a
    ora #$80
    phx
    ldx #$06
    CALL VecStartListChannelKind2
    plx
@at0:
    rts
@at3:
    lda OBJ_START_ARG,x
    cmp #$02
    bcc @at0
    cmp #$06
    bcs @at0
    lda #$0C
    JUMP BiosCdFade

; @original FallToFloorOne161B 70:B533
; WHAT IT DOES: Falls until a screen down, then cleared; with OBJ_WORK_E a multiple of 4 it starts kind $9D at its place on the way.
; HOW: OBJ_Y's high byte alone is compared (byte data); the slot doubled in Y.
; Entry: X object. Exit: no caller reads a register after it.
FallToFloorOne161B:
.a8
.i8
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    bne @at0
    JUMP VecClearObject
@at0:
    lda OBJ_WORK_E,x
    and #$03
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$9D
    CALL VecStartObjectAtPlace
@at1:
    rts

; @original ScatterByFacing161B 70:B555
; WHAT IT DOES: Loads, steps out by its facing, takes a first angle and move, then its speed; then ListAndMove161B.
; HOW: OBJ_VX's high byte alone is set (byte data); the two speed words (rand*256, $0400) are 16-bit stores into zTemp00-01.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 14
; @disc bytes ScatterByFacing161BSteps 70:B58D 6
; @disc bytes ScatterByFacing161BAngles 70:B58F 4
; @disc bytes ScatterByFacing161BHeadings 70:B591 2
ScatterByFacing161B:
.a8
.i8
    lda OBJ_STATE,x
    bne ListAndMove161B
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda ScatterByFacing161BSteps,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    CALL VecNextRandom
    and #$1F
    xba
    lda #$00
    rep #$20
    .a16
    sta <zTemp00
    sep #$20
    .a8
    ldy OBJ_FACING_LEFT,x
    lda ScatterByFacing161BAngles,y
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rep #$20
    .a16
    lda #$0400
    sta <zTemp00
    sep #$20
    .a8
    ldy OBJ_FACING_LEFT,x
    lda ScatterByFacing161BHeadings,y
    CALL VecSetVelocityFromAngle
    rts

; @original ListAndMove161B 70:B593
; WHAT IT DOES: Plays the frame list at $B5A2 and moves.
; HOW: The list pointer is one 16-bit store.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames161B_5A2 70:B5A2 6
ListAndMove161B:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames161B_5A2)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    rts

; @original RecordWhenRouted161F 71:D1BD
; WHAT IT DOES: Once zField8C is set: zField83 from the start argument, the object's event recorded, and it is cleared.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RecordWhenRouted161F:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda <zField8C
    beq @rts1
    lda OBJ_START_ARG,x
    sta <zField83
    CALL VecRecordObjectEvent
    JUMP VecClearObject
@rts1:
    rts
