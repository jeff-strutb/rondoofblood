; @routine 088B:396 AimByPlayerSide088B
; @run 70:B396
; @stop B3B5
; WHAT IT DOES: Faces the player and takes an X speed that way; then AccelUntilStill088B.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
AimByPlayerSide088BSpeeds = $B3B5 ; vx by facing
AimByPlayerSide088B:
    lda a:OBJ_SUBSTATE,x
    bne AccelUntilStill088B
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:AimByPlayerSide088BSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:AimByPlayerSide088BSpeeds,y
    sta a:OBJ_VX_LO,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 088B:3B9 AccelUntilStill088B
; @run 70:B3B9
; @stop B3EE
; WHAT IT DOES: Frame list 12; except in frame 12, moves along X and changes the speed by facing until it is 0 (state 3), else on to $B141.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
AccelUntilStill088BAccel = $B3EE ; vx change by facing
AccelUntilStill088BBeyond = $B141 ; a routine of this overlay
AccelUntilStill088B:
    ldy #$0C
    jsr StepListByIndex088A
    lda a:OBJ_FRAME,x
    cmp #$0C
    beq AccelUntilStill088B_at0
    jsr VecApplyVelocityX
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:OBJ_VX_LO,x
    clc
    adc a:AccelUntilStill088BAccel,y
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    adc a:AccelUntilStill088BAccel+1,y
    sta a:OBJ_VX_HI,x
    ora a:OBJ_VX_LO,x
    beq AccelUntilStill088B_at1
    jmp AccelUntilStill088BBeyond
AccelUntilStill088B_at1:
    lda #$03
    sta a:OBJ_STATE,x
AccelUntilStill088B_at0:
    rts

; @routine 0EBB:103 SoundWhenRouteTwo0EBB
; @run 70:B103
; @stop B112
; WHAT IT DOES: When zField85 is 2: sound $C8 and the state on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
SoundWhenRouteTwo0EBB:
    lda z:zField85
    cmp #$02
    bne StartByRoute0EBB+$1E
    lda #$C8
    jsr VecSoundCommand
    inc a:OBJ_STATE,x
    rts

; @routine 0EBB:112 DriftUpThenCount0EBB
; @run 70:B112
; @stop B117
; WHAT IT DOES: A dot up, then the count CountedDrift0EBB ends with (its branch for zField82 3).
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
DriftUpThenCount0EBB:
    dec a:OBJ_Y_LO,x
    bra CountedDrift0EBB+$09

; @routine 0EBB:117 CountedDrift0EBB
; @run 70:B117
; @stop B12F
; WHAT IT DOES: A dot down (up when zField82 is 3) for OBJ_WORK_D frames, then the state on and bit 7 of zField8C set.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
CountedDrift0EBB:
    lda z:zField82
    cmp #$03
    beq DriftUpThenCount0EBB
    inc a:OBJ_Y_LO,x
    dec a:OBJ_WORK_D,x
    bne CountedDrift0EBB_at0
    inc a:OBJ_STATE,x
    lda z:zField8C
    ora #$80
    sta z:zField8C
CountedDrift0EBB_at0:
    rts

; @routine 0EBE:0C3 ChooseByDistance0EBE
; @run 71:C8C3
; @stop C8D8
; WHAT IT DOES: OBJ_WORK_D 0-3 by the low bits of the distance sum.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, C as the dispatch left it (the distance sum adds it). Exit: no caller reads a register after it.
ChooseByDistance0EBE:
    jsr VecPlayerDistanceSum
    and #$07
    cmp #$02
    bcc ChooseByDistanceAndFacing0EBE+$23
    cmp #$02
    beq ChooseByDistanceAndFacing0EBE+$1D
    cmp #$03
    beq ChooseByDistanceAndFacing0EBE+$17
    stz a:OBJ_WORK_D,x
    rts

; @routine 0EBE:0D8 ChooseByDistanceAndFacing0EBE
; @run 71:C8D8
; @stop C901
; WHAT IT DOES: OBJ_WORK_D 0-3 by the distance sum, and for the other values by whether it faces as the player does.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, C as the dispatch left it (the distance sum adds it). Exit: no caller reads a register after it.
ChooseByDistanceAndFacing0EBE:
    jsr VecPlayerDistanceSum
    and #$07
    beq ChooseByDistanceAndFacing0EBE_at0
    cmp #$01
    beq ChooseByDistanceAndFacing0EBE_at1
    cmp #$02
    beq ChooseByDistance0EBE+$11
    lda a:OBJ_FACING_LEFT,x
    eor a:OBJ_FACING_LEFT
    bne ChooseByDistance0EBE+$11
    lda #$01
    sta a:OBJ_WORK_D,x
    rts
ChooseByDistanceAndFacing0EBE_at1:
    lda #$02
    sta a:OBJ_WORK_D,x
    rts
ChooseByDistanceAndFacing0EBE_at0:
    lda #$03
    sta a:OBJ_WORK_D,x
    rts

; @routine 10CC:7A4 LaunchByArg10CC
; @run 70:BFA4
; @stop BFC9
; WHAT IT DOES: Loads; with an argument thrown by its facing and a random angle by slot $10's, else as LaunchByMotion10CC; then ListThenFall10CC.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LaunchByArg10CCSpeeds = $BFC9 ; vx_hi by facing
LaunchByArg10CC:
    lda a:OBJ_STATE,x
    bne ListThenFall10CC
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    beq LaunchByMotion10CC
    ldy a:OBJ_FACING_LEFT,x
    lda a:LaunchByArg10CCSpeeds,y
    sta a:OBJ_VX_HI,x
    lda #$F4
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda a:OBJ_FACING_LEFT+16
    eor #$01
    bra LaunchByMotion10CC+5

; @routine 10CC:7CB LaunchByMotion10CC
; @run 70:BFCB
; @stop BFF0
; WHAT IT DOES: A random angle about the one for the sign of slot $10's X speed, and the state on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LaunchByMotion10CCCentres = $BFF0 ; angle centre by the sign
LaunchByMotion10CC:
    lda a:OBJ_VX_HI+16
    rol a
    rol a
    and #$01
    tay
    jsr VecNextRandom
    and #$3F
    sec
    sbc #$20
    clc
    adc a:LaunchByMotion10CCCentres,y
    pha
    lda #$40
    sta z:zTemp00
    lda #$04
    sta z:zTemp01
    pla
    jsr VecSetVelocityFromAngle
    inc a:OBJ_STATE,x
    rts

; @routine 10CC:7F2 ListThenFall10CC
; @run 70:BFF2
; @stop C008
; WHAT IT DOES: Plays the frame list at $C008, cleared at its end; falls and moves.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ListThenFall10CC:
    lda #$08
    sta z:zTemp10
    lda #$C0
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne ListThenFall10CC_at0
    jmp VecClearObject
ListThenFall10CC_at0:
    jsr VecApplyGravity
    jmp VecApplyVelocity

; @routine 12D0:501 StruckDoor12D0
; @run 6B:9D01
; @stop 9D67
; WHAT IT DOES: A struck door, when not held and the player is ready: the route in zField8C, the sub-step 3; the argument's high nibble starts a script, else arguments 2-5 fade the CD.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
StruckDoor12D0:
    lda a:StageDoorHeld
    eor #$01
    and a:PlayerDoorReady
    beq StruckDoor12D0_at0
    lda a:OBJ_HIT_TAKEN,x
    beq StruckDoor12D0_at0
    cmp #$03
    bcs StruckDoor12D0_at0
    lda a:OBJ_START_ARG,x
    and #$0F
    inc a
    sta z:zField8C
    lda a:CameraMode
    cmp #$01
    beq StruckDoor12D0_at1
    cmp #$18
    bne StruckDoor12D0_at2
StruckDoor12D0_at1:
    stz a:CameraMode
StruckDoor12D0_at2:
    lda #$03
    sta z:zSubStep
    inc a:OBJ_STATE,x
    stz a:OBJ_WORK_E,x
    lda #$04
    sta a:OBJ_WORK_D,x
    lda a:OBJ_START_ARG,x
    and #$F0
    beq StruckDoor12D0_at3
    stz z:zRasterEffect
    stz a:CameraMode
    cmp #$F0
    beq StruckDoor12D0_at0
    lsr a
    lsr a
    lsr a
    lsr a
    ora #$80
    phx
    ldx #$06
    jsr VecStartListChannelKind2
    plx
StruckDoor12D0_at0:
    rts
StruckDoor12D0_at3:
    lda a:OBJ_START_ARG,x
    cmp #$02
    bcc StruckDoor12D0_at0
    cmp #$06
    bcs StruckDoor12D0_at0
    lda #$0C
    jmp BiosCdFade

; @routine 161B:533 FallToFloorOne161B
; @run 70:B533
; @stop B555
; WHAT IT DOES: Falls until a screen down, then cleared; with OBJ_WORK_E a multiple of 4 it starts kind $9D at its place on the way.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
FallToFloorOne161B:
    jsr VecApplyGravity
    jsr VecApplyVelocityY
    lda a:OBJ_Y_HI,x
    cmp #$01
    bne FallToFloorOne161B_at0
    jmp VecClearObject
FallToFloorOne161B_at0:
    lda a:OBJ_WORK_E,x
    and #$03
    bne FallToFloorOne161B_at1
    jsr VecFindFreeSlotFrom30
    bcc FallToFloorOne161B_at1
    lda #$9D
    jsr VecStartObjectAtPlace
FallToFloorOne161B_at1:
    rts

; @routine 161B:555 ScatterByFacing161B
; @run 70:B555
; @stop B58D
; WHAT IT DOES: Loads, steps out by its facing, takes a first angle and move, then its speed; then ListAndMove161B.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ScatterByFacing161BSteps = $B58D ; first vx_hi by facing
ScatterByFacing161BAngles = $B58F ; first angle by facing
ScatterByFacing161BHeadings = $B591 ; angle by facing
ScatterByFacing161B:
    lda a:OBJ_STATE,x
    bne ListAndMove161B
    jsr VecLoadObjectRecord
    ldy a:OBJ_FACING_LEFT,x
    lda a:ScatterByFacing161BSteps,y
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    jsr VecNextRandom
    and #$1F
    sta z:zTemp01
    stz z:zTemp00
    lda a:ScatterByFacing161BAngles,y
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda #$00
    sta z:zTemp00
    lda #$04
    sta z:zTemp01
    ldy a:OBJ_FACING_LEFT,x
    lda a:ScatterByFacing161BHeadings,y
    jsr VecSetVelocityFromAngle
    rts

; @routine 161B:593 ListAndMove161B
; @run 70:B593
; @stop B5A2
; WHAT IT DOES: Plays the frame list at $B5A2 and moves.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ListAndMove161B:
    lda #$A2
    sta z:zTemp10
    lda #$B5
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecApplyVelocity
    rts

; @routine 161F:1BD RecordWhenRouted161F
; @run 71:D1BD
; @stop D1D4
; WHAT IT DOES: Once zField8C is set: zField83 from the start argument, the object's event recorded, and it is cleared.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
RecordWhenRouted161F:
    lda a:OBJ_STATE,x
    bne RecordWhenRouted161F_at0
    jmp VecLoadObjectRecord
RecordWhenRouted161F_at0:
    lda z:zField8C
    beq LoadItemByArg161F+$2E
    lda a:OBJ_START_ARG,x
    sta z:zField83
    jsr VecRecordObjectEvent
    jmp VecClearObject
