; @routine 088B:0D3 RandomRowThenFall088B
; @run 70:B0D3
; @stop B0E8
; WHAT IT DOES: Sets the timers, takes a speed from a random row; substate on, then LandWithRow4_088B.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RandomRowThenFall088B:
    lda a:OBJ_SUBSTATE,x
    bne LandWithRow4_088B
    jsr SetTimersOf12To15
    jsr SpeedFromRandomRow
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 088B:129 LandWithRow4_088B
; @run 70:B129
; @stop B141
; WHAT IT DOES: Falls on list row 4; on landing clears the timers, state 3 and two sounds; else LeaveWhenOff088B.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LandWithRow4_088B:
    ldy #$04
    jsr StepListByIndex088A
    lda #$04
    jsr VecStopOnLanding
    bcc LeaveWhenOff088B
    jsr ClearStageTimers
    lda #$03
    sta a:OBJ_STATE,x
    jsr PlaySoundTwo
    rts

; @routine 088B:141 LeaveWhenOff088B
; @run 70:B141
; @stop B179
; WHAT IT DOES: Once off the screen: sounds $54 and 2, the timers cleared, state 10.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LeaveWhenOff088B:
    lda a:OBJ_X_HI,x
    ora a:OBJ_Y_HI,x
    bne LeaveWhenOff088B_at0
    lda a:OBJ_Y_LO,x
    cmp #$10
    bcc LeaveWhenOff088B_at0
    lda a:OBJ_X_LO,x
    cmp #$10
    bcc LeaveWhenOff088B_at0
    cmp #$F0
    bcc LeaveWhenOff088B_at1
LeaveWhenOff088B_at0:
    lda #$54
    jsr VecSoundCommand
    lda #$02
    jsr VecSoundCommand
    jsr ClearStageTimers
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$10
    sta a:OBJ_WORK_E,x
    lda #$0A
    sta a:OBJ_STATE,x
LeaveWhenOff088B_at1:
    rts

; @routine 088B:68F LoadThenByWorkOverOrigin088B
; @run 70:B68F
; @stop B6BF
; WHAT IT DOES: While slot $10 is on the first screen runs its handler by OBJ_WORK_D; else ClearFrame.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadThenByWorkOverOrigin088BHandlers = $B6BF ; handler by step
LoadThenByWorkOverOrigin088B:
    lda a:OBJ_STATE,x
    bne LoadThenByWorkOverOrigin088B_at0
    jsr VecLoadObjectRecord
    txa
    sec
    sbc #$12
    sta a:OBJ_WORK_E,x
    rts
LoadThenByWorkOverOrigin088B_at0:
    stz a:OBJ_X_HI,x
    stz a:OBJ_Y_HI,x
    lda a:OBJ_X_HI+16
    ora a:OBJ_Y_HI+16
    bne ClearFrame
    lda a:OBJ_WORK_D,x
    asl a
    tay
    lda a:LoadThenByWorkOverOrigin088BHandlers,y
    sta z:zTemp00
    lda a:LoadThenByWorkOverOrigin088BHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0E0C:587 LoadHeadingByArg0E0C
; @run 70:BD87
; @stop BDA1
; WHAT IT DOES: Loads and takes a heading by the start argument.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadHeadingByArg0E0CHeadings = $BDA1 ; heading by argument
LoadHeadingByArg0E0C:
    lda a:OBJ_STATE,x
    bne ListAndMove0E0C_5A8
    jsr VecLoadObjectRecord
    lda #$80
    sta z:zTemp00
    lda #$03
    sta z:zTemp01
    ldy a:OBJ_START_ARG,x
    lda a:LoadHeadingByArg0E0CHeadings,y
    jsr VecSetVelocityFromAngle
    rts

; @routine 0E0C:5A8 ListAndMove0E0C_5A8
; @run 70:BDA8
; @stop BDB7
; WHAT IT DOES: Plays the list at $BDB7 and moves.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListAndMove0E0C_5A8:
    lda #$B7
    sta z:zTemp10
    lda #$BD
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecApplyVelocity
    rts

; @routine 0EBA:419 CallD400InBank12_0EBA
; @run 70:AC19
; @stop AC2B
; WHAT IT DOES: The routine at $D400 of the stage's bank 12 in MPR6, then bank 9 again.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
Bank12EntryD400 = $D400 ; a routine of the bank mapped here
CallD400InBank12_0EBA:
    lda #$0C
    clc
    adc z:zRamBaseBank
    tam #$40
    jsr Bank12EntryD400
    lda #$09
    clc
    adc z:zRamBaseBank
    tam #$40
    rts

; @routine 0EBA:42B CallD403InBank12_0EBA
; @run 70:AC2B
; @stop AC3D
; WHAT IT DOES: The routine at $D403 of the stage's bank 12 in MPR6, then bank 9 again.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
Bank12EntryD403 = $D403 ; a routine of the bank mapped here
CallD403InBank12_0EBA:
    lda #$0C
    clc
    adc z:zRamBaseBank
    tam #$40
    jsr Bank12EntryD403
    lda #$09
    clc
    adc z:zRamBaseBank
    tam #$40
    rts

; @routine 0EBA:43D CallD406InBank12_0EBA
; @run 70:AC3D
; @stop AC4F
; WHAT IT DOES: The routine at $D406 of the stage's bank 12 in MPR6, then bank 9 again.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
Bank12EntryD406 = $D406 ; a routine of the bank mapped here
CallD406InBank12_0EBA:
    lda #$0C
    clc
    adc z:zRamBaseBank
    tam #$40
    jsr Bank12EntryD406
    lda #$09
    clc
    adc z:zRamBaseBank
    tam #$40
    rts

; @routine 0EBB:22B LoadFrameByArgSet6_0EBB
; @run 70:B22B
; @stop B23F
; WHAT IT DOES: Once: loads, takes the frame from the start argument, sprite set 6.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadFrameByArgSet6_0EBB:
    lda a:OBJ_STATE,x
    bne LoadFrameByArgSet6_0EBB_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
LoadFrameByArgSet6_0EBB_at0:
    rts

; @routine 0EBC:024 SpawnByScreenSide0EBC
; @run 70:B824
; @stop B860
; WHAT IT DOES: Sets the raster by the screen's side; every 128 frames starts a kind $A3 piece to the left.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnByScreenSide0EBC:
    lda a:OBJ_STATE,x
    bne SpawnByScreenSide0EBC_at0
    jmp VecLoadObjectRecord
SpawnByScreenSide0EBC_at0:
    bsr RasterByScreenSide0EBC
    lda a:OBJ_WORK_D,x
    bne SpawnByScreenSide0EBC_at1
    jsr VecFindFreeSlotFrom30
    bcc SpawnByScreenSide0EBC_at2
    jsr VecClearObjectInY
    lda #$A3
    jsr VecStartObjectAtPlace
    lda #$B8
    sta a:OBJ_Y_LO,y
    lda #$C0
    clc
    adc a:OBJ_X_LO,y
    sta a:OBJ_X_LO,y
    lda #$FF
    adc a:OBJ_X_HI,y
    sta a:OBJ_X_HI,y
    lda #$80
    sta a:OBJ_WORK_D,x
    rts
SpawnByScreenSide0EBC_at1:
    dec a:OBJ_WORK_D,x
SpawnByScreenSide0EBC_at2:
    rts

; @routine 0EBC:2F9 BobByScrollBit0EBC
; @run 70:BAF9
; @stop BB0A
; WHAT IT DOES: Shows its frame, a dot higher when bit 6 of the scroll Y differs from $3E54.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BobByScrollBit0EBC:
    jsr LoadFrameByArgSet6_0EBB
    lda a:ScrollYLo
    eor a:ScrollBgyLo
    and #$40
    beq BobByScrollBit0EBC_at0
    dec a:OBJ_Y_LO,x
BobByScrollBit0EBC_at0:
    rts

; @routine 0EBD:0BA StateThenFrameByWork0EBD
; @run 71:C0BA
; @stop C0BD
; WHAT IT DOES: The state for FrameByWorkOrRun0EBD.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StateThenFrameByWork0EBD:
    lda a:OBJ_STATE,x

; @routine 0EBD:0BD FrameByWorkOrRun0EBD
; @run 71:C0BD
; @stop C0CE
; WHAT IT DOES: Z set: loads with the frame by OBJ_WORK_D; else CountThenKind9B_0EBD.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FrameByWorkOrRun0EBDFrames = $C0CE ; frame by choice
FrameByWorkOrRun0EBD:
    bne CountThenKind9B_0EBD
    jsr VecLoadObjectRecord
    ldy a:OBJ_WORK_D,x
    lda a:FrameByWorkOrRun0EBDFrames,y
    sta a:OBJ_FRAME,x
    jmp LoopFlagBit00EBC_183

; @routine 0EBD:0D9 CountThenKind9B_0EBD
; @run 71:C0D9
; @stop C0ED
; WHAT IT DOES: Falls until OBJ_WORK_E runs out, then becomes kind $9B.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenKind9B_0EBD:
    dec a:OBJ_WORK_E,x
    bne CountThenKind9B_0EBD_at0
    lda #$9B
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
CountThenKind9B_0EBD_at0:
    jsr VecApplyGravityUnlimited
    jmp VecApplyVelocity

; @routine 0EBE:075 FaceThenChoose0EBE
; @run 71:C875
; @stop C887
; WHAT IT DOES: Faces the player, chooses an act and steps the state.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FaceThenChoose0EBE:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    stz a:OBJ_WORK_D,x
    jsr ChooseActByDistance0EBE
    inc a:OBJ_STATE,x
    rts

; @routine 0EBE:357 ChaseNear0EBE
; @run 71:CB57
; @stop CB71
; WHAT IT DOES: Drifts toward the player; within 76 dots state 3; then TurnAtEdges0EBE.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ChaseNear0EBE:
    jsr AnimateThenDrift0EBE
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$4C
    bcs ChaseNear0EBE_at0
    lda #$03
    sta a:OBJ_STATE,x
ChaseNear0EBE_at0:
    jmp TurnAtEdges0EBE

; @routine 0EBE:401 TurnAtEdges0EBE
; @run 71:CC01
; @stop CC44
; WHAT IT DOES: State 5 at a ledge or wall; else state 4 once OBJ_WORK_D runs out.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
TurnAtEdges0EBE:
    lda #$04
    sta z:zProduct1
    lda #$09
    jsr VecProbeTerrain
    lda a:TileHit
    and a:TileHit+1
    and a:TileHit+2
    and #$01
    beq TurnAtEdges0EBE_at0
    lda #$04
    sta z:zProduct1
    lda #$22
    jsr VecProbeTerrain
    and #$02
    beq TurnAtEdges0EBE_at1
TurnAtEdges0EBE_at0:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_SUBSTATE,x
    lda #$05
    sta a:OBJ_STATE,x
    rts
TurnAtEdges0EBE_at1:
    dec a:OBJ_WORK_D,x
    bne TurnAtEdges0EBE_at2
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$04
    sta a:OBJ_STATE,x
TurnAtEdges0EBE_at2:
    rts

; @routine 0EBE:444 RetreatFar0EBE
; @run 71:CC44
; @stop CC60
; WHAT IT DOES: Drifts away from the player; from 108 dots state 2; then TurnAtEdges0EBE.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RetreatFar0EBE:
    jsr AnimateThenDrift0EBE
    jsr VecSideOfPlayer
    and #$01
    eor #$01
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$6C
    bcc RetreatFar0EBE_at0
    lda #$02
    sta a:OBJ_STATE,x
RetreatFar0EBE_at0:
    jmp TurnAtEdges0EBE

; @routine 0EBF:504 FourPiecesThenCount0EBF
; @run 71:D504
; @stop D521
; WHAT IT DOES: Loads and runs PieceWhenDue0EBF four times; later runs it each time OBJ_WORK_D is 0.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FourPiecesThenCount0EBF:
    lda a:OBJ_STATE,x
    bne FourPiecesThenCount0EBF_at0
    jsr VecLoadObjectRecord
    cly
FourPiecesThenCount0EBF_at1:
    phy
    jsr PieceWhenDue0EBF
    ply
    iny
    cpy #$04
    bcc FourPiecesThenCount0EBF_at1
    rts
FourPiecesThenCount0EBF_at0:
    lda a:OBJ_WORK_D,x
    beq PieceWhenDue0EBF
    dec a:OBJ_WORK_D,x
    rts

; @routine 0EBF:521 PieceWhenDue0EBF
; @run 71:D521
; @stop D542
; WHAT IT DOES: Starts the next kind of eight in a free slot of $20-$27 (argument 0), else PieceAtLevelEnd0EBF.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PieceWhenDue0EBFKinds = $D542 ; kind by count
PieceWhenDue0EBF:
    lda a:OBJ_START_ARG,x
    bne PieceAtLevelEnd0EBF
    inc a:OBJ_WORK_E,x
    jsr ClearOneEmptyOf20to27_0EBF
    bcc PieceWhenDue0EBF_at0
    phy
    lda a:OBJ_WORK_E,x
    and #$07
    tay
    lda a:PieceWhenDue0EBFKinds,y
    ply
    jsr VecStartObjectAtPlace
    lda #$80
    sta a:OBJ_WORK_D,x
PieceWhenDue0EBF_at0:
    rts

; @routine 0EBF:54A PieceAtLevelEnd0EBF
; @run 71:D54A
; @stop D57F
; WHAT IT DOES: Short of the level's end: starts kind $38 in a free slot of $10-$12.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PieceAtLevelEnd0EBF:
    lda a:ScrollXHiScreen
    cmp a:ScrollXMaxHi
    beq PieceAtLevelEnd0EBF_at0
    lda a:ScrollXMaxHi
    sec
    sbc a:ScrollXHiScreen
    cmp #$01
    bne PieceAtLevelEnd0EBF_at1
    lda a:ScrollXLo
    cmp #$C0
    bcs PieceAtLevelEnd0EBF_at0
PieceAtLevelEnd0EBF_at1:
    ldy #$10
PieceAtLevelEnd0EBF_at3:
    lda a:OBJ_KIND,y
    beq PieceAtLevelEnd0EBF_at2
    iny
    cpy #$13
    bcc PieceAtLevelEnd0EBF_at3
PieceAtLevelEnd0EBF_at0:
    rts
PieceAtLevelEnd0EBF_at2:
    jsr VecClearObjectInY
    lda #$38
    jsr VecStartObjectAtPlace
    lda #$F8
    sta a:OBJ_WORK_D,x
    rts

; @routine 0F6B:698 ListThenScatter0F6B
; @run 70:B698
; @stop B6D4
; WHAT IT DOES: Steps its list; every eighth frame starts a kind $9C piece in slots $12-$1F scattered around.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenScatter0F6B:
    jsr StepListByNumberTable
    tst #$07,z:zWaveCounter
    bne ListThenScatter0F6B_at0
    ldy #$12
ListThenScatter0F6B_at2:
    lda a:OBJ_KIND,y
    beq ListThenScatter0F6B_at1
    iny
    cpy #$20
    bne ListThenScatter0F6B_at2
ListThenScatter0F6B_at0:
    rts
ListThenScatter0F6B_at1:
    jsr VecClearObjectInY
    lda #$9C
    jsr VecStartObjectAtPlace
    sxy
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$0F
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$0F
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    sxy
    rts

; @routine 10CD:1A1 LoadAimScattered10CD
; @run 71:C1A1
; @stop C1D0
; WHAT IT DOES: Loads and heads for the player, off by a random angle, at a random speed of four.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAimScattered10CDSpeeds = $C1D0 ; speed word by chance
LoadAimScattered10CD:
    lda a:OBJ_STATE,x
    bne ListMoveUntil10CD
    jsr VecLoadObjectRecord
    jsr VecAngleToPlayer
    pha
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:LoadAimScattered10CDSpeeds,y
    sta z:zTemp00
    lda a:LoadAimScattered10CDSpeeds+1,y
    sta z:zTemp01
    jsr VecNextRandom
    and #$3F
    sec
    sbc #$20
    sta z:zTemp02
    pla
    clc
    adc z:zTemp02
    jsr VecSetVelocityFromAngle
    rts

; @routine 10CD:1D8 ListMoveUntil10CD
; @run 71:C1D8
; @stop C1F8
; WHAT IT DOES: Plays the list at $C1F8 and moves; hit box on at frame $70; cleared at its end.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListMoveUntil10CD:
    lda #$F8
    sta z:zTemp10
    lda #$C1
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne ListMoveUntil10CD_at0
    jmp VecClearObject
ListMoveUntil10CD_at0:
    jsr VecApplyVelocity
    lda a:OBJ_FRAME,x
    cmp #$70
    bne ListMoveUntil10CD_at1
    lda #$02
    sta a:OBJ_HITBOX_ON,x
ListMoveUntil10CD_at1:
    rts

; @routine 10CD:39D RearmWhileLow10CD
; @run 71:C39D
; @stop C3D9
; WHAT IT DOES: While the player is low, starts copies of its works as its delay runs out.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RearmWhileLow10CD:
    lda a:OBJ_STATE,x
    bne RearmWhileLow10CD_at0
    jsr VecLoadObjectRecord
    rts
RearmWhileLow10CD_at0:
    lda a:OBJ_Y_HI
    bmi RearmWhileLow10CD_at1
    bne RearmWhileLow10CD_at2
    lda a:OBJ_Y_LO
    cmp #$F0
    bcc RearmWhileLow10CD_at1
RearmWhileLow10CD_at2:
    lda a:OBJ_WORK_D,x
    bne RearmWhileLow10CD_at1
    stz z:zTemp00
    bsr StartCopyOfWorks10CD_3D9
    lda z:zTemp00
    beq RearmWhileLow10CD_at1
    jsr VecNextRandom
    and #$0F
    clc
    adc #$06
    sta a:OBJ_WORK_D,x
    inc a:OBJ_WORK_F,x
    rts
RearmWhileLow10CD_at1:
    lda a:OBJ_WORK_D,x
    beq RearmWhileLow10CD_at3
    dec a:OBJ_WORK_D,x
RearmWhileLow10CD_at3:
    rts

; @routine 13FC:2C9 OrbitThenAct13FC
; @run 70:BAC9
; @stop BAF7
; WHAT IT DOES: Orbits with top speed 6; once slot $10's OBJ_WORK_I is set takes it into OBJ_WORK_L and goes to state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
OrbitThenAct13FC:
    lda #$F7
    sta z:zTemp10
    lda #$BA
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$06
    sta a:WorkByteA
    lda #$20
    sta a:WorkByteB
    lda #$20
    sta a:StreamStepLo
    jsr TimeThenOrbit13FC
    lda a:OBJ_WORK_I+16
    beq OrbitThenAct13FC_at0
    sta a:OBJ_WORK_L,x
    lda #$03
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
OrbitThenAct13FC_at0:
    rts

; @routine 13FC:468 SwoopWhileTimed13FC
; @run 70:BC68
; @stop BCE9
; WHAT IT DOES: Swoops turning to a point beside the player until the time in OBJ_WORK_H-I runs out; then substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SwoopWhileTimed13FC:
    lda #$E9
    sta z:zTemp10
    lda #$BC
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr KnockAwayWhenHit13FC
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda #$02
    sta a:WorkByteA
    lda #$0C
    sta a:WorkByteB
    lda #$04
    sta a:StreamStepLo
    lda #$10
    sta z:zTemp08
    lda #$00
    sta z:zTemp09
    lda #$E0
    sta z:zTemp0A
    lda #$FF
    sta z:zTemp0B
    jsr VecAngleToPlayerOffset
    sta z:zTemp02
    lda #$02
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$FE
    sta a:OBJ_WORK_D,x
    jsr HomeAroundSlot16_13FC+$51
    lda a:OBJ_WORK_I,x
    sec
    sbc #$01
    sta a:OBJ_WORK_I,x
    lda a:OBJ_WORK_H,x
    sbc #$00
    sta a:OBJ_WORK_H,x
    ora a:OBJ_WORK_I,x
    bne SwoopWhileTimed13FC_at0
    stz a:OBJ_HITBOX_ON,x
    lda #$02
    sta a:OBJ_WORK_C,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
SwoopWhileTimed13FC_at0:
    rts

; @routine 13FC:543 OrbitCountThenRaster13FC
; @run 70:BD43
; @stop BD86
; WHAT IT DOES: Orbits for OBJ_WORK_I counts, then raster effect $0B from line $BF, hit box on, substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
OrbitCountThenRaster13FC:
    lda #$F7
    sta z:zTemp10
    lda #$BA
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$08
    sta a:OBJ_WORK_G,x
    lda #$02
    sta a:WorkByteA
    lda #$04
    sta a:WorkByteB
    lda #$04
    sta a:StreamStepLo
    jsr HomeAroundSlot16_13FC
    dec a:OBJ_WORK_I,x
    bne OrbitCountThenRaster13FC_at0
    lda #$0B
    sta z:zRasterEffect
    lda #$BF
    sta z:zRasterArg
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$03
    sta a:OBJ_WORK_I,x
    inc a:OBJ_SUBSTATE,x
OrbitCountThenRaster13FC_at0:
    rts

; @routine 13FD:1B3 OrbitThenAct13FD
; @run 71:C1B3
; @stop C1E1
; WHAT IT DOES: Orbits with top speed 4; once slot $10's OBJ_WORK_I is set takes it into OBJ_WORK_L and goes to state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
OrbitThenAct13FD:
    lda #$F7
    sta z:zTemp10
    lda #$BA
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$04
    sta a:WorkByteA
    lda #$40
    sta a:WorkByteB
    lda #$20
    sta a:StreamStepLo
    jsr TimeThenOrbit13FC
    lda a:OBJ_WORK_I+16
    beq OrbitThenAct13FD_at0
    sta a:OBJ_WORK_L,x
    lda #$03
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
OrbitThenAct13FD_at0:
    rts

; @routine 13FD:208 SwoopWhileTimed13FD
; @run 71:C208
; @stop C289
; WHAT IT DOES: Swoops turning to a point beside the player until the time in OBJ_WORK_H-I runs out; then substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SwoopWhileTimed13FD:
    lda #$E9
    sta z:zTemp10
    lda #$BC
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr KnockAwayWhenHit13FC
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda #$02
    sta a:WorkByteA
    lda #$0A
    sta a:WorkByteB
    lda #$02
    sta a:StreamStepLo
    lda #$F0
    sta z:zTemp08
    lda #$FF
    sta z:zTemp09
    lda #$20
    sta z:zTemp0A
    lda #$00
    sta z:zTemp0B
    jsr VecAngleToPlayerOffset
    sta z:zTemp02
    lda #$02
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$FE
    sta a:OBJ_WORK_D,x
    jsr HomeAroundSlot16_13FC+$51
    lda a:OBJ_WORK_I,x
    sec
    sbc #$01
    sta a:OBJ_WORK_I,x
    lda a:OBJ_WORK_H,x
    sbc #$00
    sta a:OBJ_WORK_H,x
    ora a:OBJ_WORK_I,x
    bne SwoopWhileTimed13FD_at0
    stz a:OBJ_HITBOX_ON,x
    lda #$02
    sta a:OBJ_WORK_C,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_SUBSTATE,x
SwoopWhileTimed13FD_at0:
    rts

; @routine 13FD:37E MoveUntilBothReady13FD
; @run 71:C37E
; @stop C39D
; WHAT IT DOES: Moves until slots $11 and $12 are both at substate 2, then the state on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
MoveUntilBothReady13FD:
    jsr MoveTurningToSlot0_13FD
    lda a:OBJ_SUBSTATE+17
    cmp #$02
    bne MoveUntilBothReady13FD_at0
    lda a:OBJ_SUBSTATE+18
    cmp #$02
    bne MoveUntilBothReady13FD_at0
    lda #$00
    sta a:OBJ_WORK_D,x
    lda #$80
    sta a:OBJ_WORK_E,x
    inc a:OBJ_STATE,x
MoveUntilBothReady13FD_at0:
    rts

; @routine 16CB:40B HomeWithCues16CB
; @run 70:B40B
; @stop B42D
; WHAT IT DOES: Homes; on five counts starts a script; at 0, EndHoming16CB.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HomeWithCues16CBCounts = $B42D ; counts with a script
HomeWithCues16CBScripts = $B432 ; script by count
HomeWithCues16CB:
    jsr HomeOnPoint16CB
    dec a:OBJ_WORK_D,x
    beq EndHoming16CB
    cly
    lda a:OBJ_WORK_D,x
HomeWithCues16CB_at1:
    cmp a:HomeWithCues16CBCounts,y
    beq HomeWithCues16CB_at0
    iny
    cpy #$05
    bcc HomeWithCues16CB_at1
    rts
HomeWithCues16CB_at0:
    phx
    lda a:HomeWithCues16CBScripts,y
    ldx #$05
    jsr VecStartScriptSlotKind1
    plx
    rts

; @routine 16CB:437 EndHoming16CB
; @run 70:B437
; @stop B453
; WHAT IT DOES: Changes the bits of zField8E, plays the track again, hit box on, state on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
EndHoming16CB:
    rmb3 z:zField8E
    rmb4 z:zField8E
    jsr VecCdPlayAgain
    lda z:zField8E
    ora #$04
    sta z:zField8E
    stz a:OBJ_WORK_E,x
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    inc a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 16CB:56F HomeSpawningThenRest16CB
; @run 70:B56F
; @stop B58F
; WHAT IT DOES: Homes and spawns; after OBJ_WORK_D with slot $16 empty goes back to state 2.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HomeSpawningThenRest16CB:
    jsr SpawnFromCount32_16CB
    jsr HomeOnPoint16CB
    lda a:OBJ_WORK_D,x
    beq HomeSpawningThenRest16CB_at0
    dec a:OBJ_WORK_D,x
    rts
HomeSpawningThenRest16CB_at0:
    lda a:OBJ_KIND+22
    bne HomeSpawningThenRest16CB_at1
    dec a:OBJ_WORK_H,x
    lda #$02
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
HomeSpawningThenRest16CB_at1:
    rts

; @routine 16CC:02E DripAbove16CC
; @run 70:B82E
; @stop B86E
; WHAT IT DOES: Every fourth count starts a kind $9A drop at a random place across, with sound $19 every sixteenth.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
DripAbove16CC:
    lda a:OBJ_WORK_D,x
    and #$03
    bne DripAbove16CC_at0
    and #$0F
    bne DripAbove16CC_at1
    lda #$19
    jsr VecSoundCommand
DripAbove16CC_at1:
    jsr VecFindFreeSlotFrom30
    bne DripAbove16CC_at0
    lda #$9A
    jsr VecStartObjectAtPlace
    lda #$C2
    sta a:OBJ_Y_LO,y
    lda #$01
    sta a:OBJ_WORK_D,y
    jsr VecNextRandom
    and #$07
    sta a:OBJ_WORK_E,y
    sxy
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$08
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    stz a:OBJ_VX_HI,x
    sxy
DripAbove16CC_at0:
    rts

; @routine 16CC:286 CountThenHold16CC
; @run 70:BA86
; @stop BA97
; WHAT IT DOES: OBJ_WORK_D on by 2; slot $11 also runs HoldPlayer16CC.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenHold16CC:
    lda a:OBJ_WORK_D,x
    clc
    adc #$02
    sta a:OBJ_WORK_D,x
    cpx #$11
    bne CountThenHold16CC_at0
    jsr HoldPlayer16CC
CountThenHold16CC_at0:
    rts

; @routine 18DC:710 LoadAimByFacing18DC
; @run 70:BF10
; @stop BF39
; WHAT IT DOES: Loads, steps by facing and takes a speed.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAimByFacing18DCSteps = $BF39 ; first vx_hi by facing
LoadAimByFacing18DCSpeeds = $BF3B ; vx by facing
LoadAimByFacing18DC:
    inc a:OBJ_WORK_D,x
    lda a:OBJ_STATE,x
    bne FlyAccelDropping18DC
    jsr VecLoadObjectRecord
    ldy a:OBJ_FACING_LEFT,x
    lda a:LoadAimByFacing18DCSteps,y
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:LoadAimByFacing18DCSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:LoadAimByFacing18DCSpeeds+1,y
    sta a:OBJ_VX_HI,x
    rts

; @routine 18DC:743 FlyAccelDropping18DC
; @run 70:BF43
; @stop BF8F
; WHAT IT DOES: Flies speeding up with a list channel; every other count drops a kind $2A piece.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyAccelDropping18DCAccel = $BF3F ; vx change by facing
FlyAccelDropping18DC:
    lda #$8F
    sta z:zTemp10
    lda #$BF
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecApplyVelocity
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:OBJ_VX_LO,x
    clc
    adc a:FlyAccelDropping18DCAccel,y
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    adc a:FlyAccelDropping18DCAccel+1,y
    sta a:OBJ_VX_HI,x
    lda #$8E
    phx
    ldx #$05
    jsr VecStartListChannelKind2
    plx
    lda a:OBJ_WORK_D,x
    and #$01
    bne FlyAccelDropping18DC_at0
    jsr VecFindFreeSlotFrom30
    bcc FlyAccelDropping18DC_at0
    lda #$2A
    jsr VecStartObjectAtPlace
    lda #$01
    sta a:OBJ_START_ARG,y
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
FlyAccelDropping18DC_at0:
    rts

; @routine 18DD:017 LoadOrbiter18DD
; @run 71:C017
; @stop C054
; WHAT IT DOES: Loads a piece at its place by slot, then OrbitSlot16_18DD.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadOrbiter18DDHeadings = $C054 ; heading by slot
LoadOrbiter18DDPlaces = $C058 ; x, y by slot
LoadOrbiter18DD:
    lda a:OBJ_STATE,x
    bne OrbitSlot16_18DD
    jsr VecLoadObjectRecord
    txa
    sec
    sbc #$11
    tay
    lda a:LoadOrbiter18DDHeadings,y
    sta a:OBJ_WORK_D,x
    tya
    asl a
    tay
    lda a:LoadOrbiter18DDPlaces,y
    sta a:OBJ_X_LO,x
    lda a:LoadOrbiter18DDPlaces+1,y
    sta a:OBJ_Y_LO,x
    stz a:OBJ_X_HI,x
    stz a:OBJ_Y_HI,x
    lda #$00
    sta a:OBJ_WORK_F,x
    lda #$00
    sta a:OBJ_WORK_E,x
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    lda #$12
    sta a:OBJ_FRAME,x
    rts

; @routine 18DD:060 OrbitSlot16_18DD
; @run 71:C060
; @stop C0C1
; WHAT IT DOES: Spirals toward slot $10 ever faster; cleared once on the other side of it.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
OrbitSlot16_18DDSides = $C0C1 ; side kept by slot
OrbitSlot16_18DD:
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_F,x
    clc
    adc #$08
    sta a:OBJ_WORK_F,x
    lda a:OBJ_WORK_E,x
    adc #$00
    sta a:OBJ_WORK_E,x
    lda a:OBJ_X_LO+16
    sta z:zTemp08
    lda a:OBJ_X_HI+16
    sta z:zTemp09
    lda a:OBJ_Y_LO+16
    sta z:zTemp0A
    lda a:OBJ_Y_HI+16
    sta z:zTemp0B
    jsr VecAngleToPoint
    and #$F8
    sta z:zTemp02
    lda #$08
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    sta a:OBJ_WORK_D,x
    jsr LeftOfSlot16_18DD
    pha
    txa
    sec
    sbc #$11
    tay
    pla
    cmp a:OrbitSlot16_18DDSides,y
    beq OrbitSlot16_18DD_at0
    jmp VecClearObject
OrbitSlot16_18DD_at0:
    rts
