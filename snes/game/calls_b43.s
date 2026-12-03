; asm/rondo/object/calls_b43.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc and batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export RandomRowThenFall088B, LandWithRow4_088B, LandWithRow4_088B_at5, LeaveWhenOff088B, LoadThenByWorkOverOrigin088B, LoadHeadingByArg0E0C, ListAndMove0E0C_5A8
.export CallD400InBank12_0EBA, CallD403InBank12_0EBA, CallD406InBank12_0EBA, LoadFrameByArgSet6_0EBB, SpawnByScreenSide0EBC, BobByScrollBit0EBC
.export StateThenFrameByWork0EBD, FrameByWorkOrRun0EBD, CountThenKind9B_0EBD, FaceThenChoose0EBE, ChaseNear0EBE, TurnAtEdges0EBE
.export RetreatFar0EBE, FourPiecesThenCount0EBF, PieceWhenDue0EBF, PieceAtLevelEnd0EBF, ListThenScatter0F6B, LoadAimScattered10CD
.export ListMoveUntil10CD, RearmWhileLow10CD, OrbitThenAct13FC, SwoopWhileTimed13FC, OrbitCountThenRaster13FC, OrbitThenAct13FD
.export SwoopWhileTimed13FD, MoveUntilBothReady13FD, HomeWithCues16CB, EndHoming16CB, HomeSpawningThenRest16CB, DripAbove16CC
.export CountThenHold16CC, LoadAimByFacing18DC, FlyAccelDropping18DC, LoadOrbiter18DD, OrbitSlot16_18DD

.segment "CODE"
.a8
.i8

; @original RandomRowThenFall088B 70:B0D3
; WHAT IT DOES: Sets the timers, takes a speed from a random row; substate on, then LandWithRow4_088B.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RandomRowThenFall088B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne LandWithRow4_088B
    CALL SetTimersOf12To15
    CALL SpeedFromRandomRow
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @original LandWithRow4_088B 70:B129
; WHAT IT DOES: Falls on list row 4; on landing clears the timers, state 3 and two sounds; else LeaveWhenOff088B.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
LandWithRow4_088B:
.a8
.i8
    ldy #$04
    CALL StepListByIndex088A
; @entry LandWithRow4_088B_at5 70:B12E
LandWithRow4_088B_at5:
.a8
.i8
    lda #$04
    CALL VecStopOnLanding
    bcc LeaveWhenOff088B
    CALL ClearStageTimers
    lda #$03
    sta OBJ_STATE,x
    CALL PlaySoundTwo
    rts

; @original LeaveWhenOff088B 70:B141
; WHAT IT DOES: Once off the screen: sounds $54 and 2, the timers cleared, state 10.
; HOW: The calls in turn. The halves of OBJ_X and OBJ_Y are tested one at a time (byte data); the slot doubled once in Y, which is saved and restored (the sound commands need it).
; PORT: routines of other files by CALL and JUMP.
; Entry: X object, Y (it reaches the sound commands). Exit: no caller reads a register after it.
LeaveWhenOff088B:
.a8
.i8
    phy
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    bne @off
    lda OBJ_Y,y
    cmp #$10
    bcc @off
    lda OBJ_X,y
    cmp #$10
    bcc @off
    cmp #$F0
    bcc @on
@off:
    ply
    lda #$54
    CALL VecSoundCommand
    lda #$02
    CALL VecSoundCommand
    CALL ClearStageTimers
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$10
    sta OBJ_WORK_E,x
    lda #$0A
    sta OBJ_STATE,x
    rts
@on:
    ply
@at1:
    rts

; @original LoadThenByWorkOverOrigin088B 70:B68F
; WHAT IT DOES: While slot $10 is on the first screen runs its handler by OBJ_WORK_D; else ClearFrame.
; HOW: The calls in turn. The high bytes of OBJ_X and OBJ_Y are cleared alone (byte data); the handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 31 33
; @disc code LoadThenByWorkOverOrigin088BHandlers 70:B6BF 3
LoadThenByWorkOverOrigin088B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$12
    sta OBJ_WORK_E,x
    rts
@at0:
    txa
    asl a
    tay
    lda #$00
    sta OBJ_X+1,y
    sta OBJ_Y+1,y
    lda OBJ_X+33
    ora OBJ_Y+33
    beq :+
    JUMP ClearFrame
:
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda LoadThenByWorkOverOrigin088BHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original LoadHeadingByArg0E0C 70:BD87
; WHAT IT DOES: Loads and takes a heading by the start argument.
; HOW: The calls in turn. The speed word $0380 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 55 57
; @disc bytes LoadHeadingByArg0E0CHeadings 70:BDA1 7
LoadHeadingByArg0E0C:
.a8
.i8
    lda OBJ_STATE,x
    bne ListAndMove0E0C_5A8
    CALL VecLoadObjectRecord
    rep #$20
    .a16
    lda #$0380
    sta <zTemp00
    sep #$20
    .a8
    ldy OBJ_START_ARG,x
    lda LoadHeadingByArg0E0CHeadings,y
    CALL VecSetVelocityFromAngle
    rts

; @original ListAndMove0E0C_5A8 70:BDA8
; WHAT IT DOES: Plays the list at $BDB7 and moves.
; HOW: The calls in turn. The list pointer is one 16-bit store.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 55 57
; @disc bytes List_0E0C_BDB7 70:BDB7 9
ListAndMove0E0C_5A8:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_0E0C_BDB7)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    rts

; @original CallD400InBank12_0EBA 70:AC19
; WHAT IT DOES: The routine at $D400 of the stage's bank 12 in MPR6, then bank 9 again.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X and Y reach the bank's routine. Exit: no caller reads a register after it.
CallD400InBank12_0EBA:
.a8
.i8
    ; the original maps bank 12 (zRamBaseBank + $0C) into MPR6 here: bank mapping, hardware, not converted
    CALL OnToD409_0ECB
    ; and maps bank 9 back: not converted
    rts

; @original CallD403InBank12_0EBA 70:AC2B
; WHAT IT DOES: The routine at $D403 of the stage's bank 12 in MPR6, then bank 9 again.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X and Y reach the bank's routine. Exit: no caller reads a register after it.
CallD403InBank12_0EBA:
.a8
.i8
    ; the original maps bank 12 (zRamBaseBank + $0C) into MPR6 here: bank mapping, hardware, not converted
    CALL OnToD6BA0ECB
    ; and maps bank 9 back: not converted
    rts

; @original CallD406InBank12_0EBA 70:AC3D
; WHAT IT DOES: The routine at $D406 of the stage's bank 12 in MPR6, then bank 9 again.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X and Y reach the bank's routine. Exit: no caller reads a register after it.
CallD406InBank12_0EBA:
.a8
.i8
    ; the original maps bank 12 (zRamBaseBank + $0C) into MPR6 here: bank mapping, hardware, not converted
    CALL OnToD987_0ECB
    ; and maps bank 9 back: not converted
    rts

; @original LoadFrameByArgSet6_0EBB 70:B22B
; WHAT IT DOES: Once: loads, takes the frame from the start argument, sprite set 6.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
LoadFrameByArgSet6_0EBB:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
@at0:
    rts

; @original SpawnByScreenSide0EBC 70:B824
; WHAT IT DOES: Sets the raster by the screen's side; every 128 frames starts a kind $A3 piece to the left.
; HOW: The calls in turn. OBJ_Y's low byte alone is stored (byte data); OBJ_X gets $FFC0 added as one 16-bit add.
; PORT: the words of the slot in Y through the Y* macros (X borrowed); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
SpawnByScreenSide0EBC:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    CALL RasterByScreenSide0EBC
    lda OBJ_WORK_D,x
    beq :+
    jmp @at1
:
    CALL VecFindFreeSlotFrom30
    bcs :+
    jmp @at2
:
    CALL VecClearObjectInY
    lda #$A3
    CALL VecStartObjectAtPlace
    tya
    asl a
    tay
    lda #$B8
    sta OBJ_Y,y
    rep #$20
    .a16
    clc
    lda OBJ_X,y
    adc #$FFC0
    sta OBJ_X,y
    sep #$20
    .a8
    lda #$80
    sta OBJ_WORK_D,x
    rts
@at1:
    dec OBJ_WORK_D,x
@at2:
    rts

; @original BobByScrollBit0EBC 70:BAF9
; WHAT IT DOES: Shows its frame, a dot higher when bit 6 of the scroll Y differs from $3E54.
; HOW: The calls in turn. OBJ_Y's low byte alone is counted down (byte data).
; PORT: the words of a slot through the W* macros (the slot doubled in Y).
; Entry: X object. Exit: no caller reads a register after it.
BobByScrollBit0EBC:
.a8
.i8
    jsr LoadFrameByArgSet6_0EBB
    lda ScrollY
    eor ScrollBgy
    and #$40
    beq @at0
    txa
    asl a
    tay
    lda OBJ_Y,y
    dec a
    sta OBJ_Y,y
@at0:
    rts

; @original StateThenFrameByWork0EBD 71:C0BA
; WHAT IT DOES: The state for FrameByWorkOrRun0EBD.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
StateThenFrameByWork0EBD:
.a8
.i8
    lda OBJ_STATE,x

; @original FrameByWorkOrRun0EBD 71:C0BD
; WHAT IT DOES: Z set: loads with the frame by OBJ_WORK_D; else CountThenKind9B_0EBD.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object, Z set for a new object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes FrameByWorkOrRun0EBDFrames 71:C0CE 11
FrameByWorkOrRun0EBD:
.a8
.i8
    bne CountThenKind9B_0EBD
    CALL VecLoadObjectRecord
    ldy OBJ_WORK_D,x
    lda FrameByWorkOrRun0EBDFrames,y
    sta OBJ_FRAME,x
    JUMP LoopFlagBit00EBC_183

; @original CountThenKind9B_0EBD 71:C0D9
; WHAT IT DOES: Falls until OBJ_WORK_E runs out, then becomes kind $9B.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
CountThenKind9B_0EBD:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original FaceThenChoose0EBE 71:C875
; WHAT IT DOES: Faces the player, chooses an act and steps the state.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FaceThenChoose0EBE:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_WORK_D,x
    CALL ChooseActByDistance0EBE
    inc OBJ_STATE,x
    rts

; @original ChaseNear0EBE 71:CB57
; WHAT IT DOES: Drifts toward the player; within 76 dots state 3; then TurnAtEdges0EBE.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
ChaseNear0EBE:
.a8
.i8
    CALL AnimateThenDrift0EBE
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$4C
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
@at0:
    jmp TurnAtEdges0EBE

; @original TurnAtEdges0EBE 71:CC01
; WHAT IT DOES: State 5 at a ledge or wall; else state 4 once OBJ_WORK_D runs out.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object, Y and C (they reach the terrain probe). Exit: no caller reads a register after it.
TurnAtEdges0EBE:
.a8
.i8
    lda #$04
    sta <zProduct1
    lda #$09
    CALL VecProbeTerrain
    lda TileHit
    and TileHit+1
    and TileHit+2
    and #$01
    beq @at0
    lda #$04
    sta <zProduct1
    lda #$22
    CALL VecProbeTerrain
    and #$02
    beq @at1
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda #$05
    sta OBJ_STATE,x
    rts
@at1:
    dec OBJ_WORK_D,x
    bne @at2
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
@at2:
    rts

; @original RetreatFar0EBE 71:CC44
; WHAT IT DOES: Drifts away from the player; from 108 dots state 2; then TurnAtEdges0EBE.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RetreatFar0EBE:
.a8
.i8
    CALL AnimateThenDrift0EBE
    CALL VecSideOfPlayer
    and #$01
    eor #$01
    sta OBJ_WORK_E,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcc @at0
    lda #$02
    sta OBJ_STATE,x
@at0:
    jmp TurnAtEdges0EBE

; @original FourPiecesThenCount0EBF 71:D504
; WHAT IT DOES: Loads and runs PieceWhenDue0EBF four times; later runs it each time OBJ_WORK_D is 0.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
FourPiecesThenCount0EBF:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CLY_KEEP
@at1:
    phy
    jsr PieceWhenDue0EBF
    ply
    iny
    cpy #$04
    bcc @at1
    rts
@at0:
    lda OBJ_WORK_D,x
    beq PieceWhenDue0EBF
    dec OBJ_WORK_D,x
    rts

; @original PieceWhenDue0EBF 71:D521
; WHAT IT DOES: Starts the next kind of eight in a free slot of $20-$27 (argument 0), else PieceAtLevelEnd0EBF.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes PieceWhenDue0EBFKinds 71:D542 8
PieceWhenDue0EBF:
.a8
.i8
    lda OBJ_START_ARG,x
    bne PieceAtLevelEnd0EBF
    inc OBJ_WORK_E,x
    CALL ClearOneEmptyOf20to27_0EBF
    bcc @at0
    phy
    lda OBJ_WORK_E,x
    and #$07
    tay
    lda PieceWhenDue0EBFKinds,y
    ply
    CALL VecStartObjectAtPlace
    lda #$80
    sta OBJ_WORK_D,x
@at0:
    rts

; @original PieceAtLevelEnd0EBF 71:D54A
; WHAT IT DOES: Short of the level's end: starts kind $38 in a free slot of $10-$12.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
PieceAtLevelEnd0EBF:
.a8
.i8
    lda ScrollXHiScreen
    cmp ScrollXMaxHi
    beq @at0
    lda ScrollXMaxHi
    sec
    sbc ScrollXHiScreen
    cmp #$01
    bne @at1
    lda ScrollX
    cmp #$C0
    bcs @at0
@at1:
    ldy #$10
@at3:
    lda OBJ_KIND,y
    beq @at2
    iny
    cpy #$13
    bcc @at3
@at0:
    rts
@at2:
    CALL VecClearObjectInY
    lda #$38
    CALL VecStartObjectAtPlace
    lda #$F8
    sta OBJ_WORK_D,x
    rts

; @original ListThenScatter0F6B 70:B698
; WHAT IT DOES: Steps its list; every eighth frame starts a kind $9C piece in slots $12-$1F scattered around.
; HOW: The calls in turn. The high bytes of OBJ_VX and OBJ_VY alone are set (byte data); the slot doubled in Y, which is saved and restored (a caller sounds with it).
; PORT: routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: Y the list index, or the slot searched or filled (a caller sounds with it).
ListThenScatter0F6B:
.a8
.i8
    CALL StepListByNumberTable
    TST_KEEP $07, <zWaveCounter
    bne @at0
    ldy #$12
@at2:
    lda OBJ_KIND,y
    beq @at1
    iny
    cpy #$20
    bne @at2
@at0:
    rts
@at1:
    CALL VecClearObjectInY
    lda #$9C
    CALL VecStartObjectAtPlace
    SXY_KEEP
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$0F
    xba
    phy
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    ply
    CALL VecApplyVelocityX
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$0F
    xba
    phy
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    ply
    CALL VecApplyVelocityY
    SXY_KEEP
    rts

; @original LoadAimScattered10CD 71:C1A1
; WHAT IT DOES: Loads and heads for the player, off by a random angle, at a random speed of four.
; HOW: The calls in turn. The table's speed word is one 16-bit copy into zTemp00-01.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes LoadAimScattered10CDSpeeds 71:C1D0 8
LoadAimScattered10CD:
.a8
.i8
    lda OBJ_STATE,x
    bne ListMoveUntil10CD
    CALL VecLoadObjectRecord
    CALL VecAngleToPlayer
    pha
    CALL VecNextRandom
    and #$03
    asl a
    tay
    rep #$20
    .a16
    lda LoadAimScattered10CDSpeeds,y
    sta <zTemp00
    sep #$20
    .a8
    CALL VecNextRandom
    and #$3F
    sec
    sbc #$20
    sta <zTemp02
    pla
    clc
    adc <zTemp02
    CALL VecSetVelocityFromAngle
    rts

; @original ListMoveUntil10CD 71:C1D8
; WHAT IT DOES: Plays the list at $C1F8 and moves; hit box on at frame $70; cleared at its end.
; HOW: The calls in turn. The list pointer is one 16-bit store.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes List_10CD_C1F8 71:C1F8 31
ListMoveUntil10CD:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_10CD_C1F8)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyVelocity
    lda OBJ_FRAME,x
    cmp #$70
    bne @at1
    lda #$02
    sta OBJ_HITBOX_ON,x
@at1:
    rts

; @original RearmWhileLow10CD 71:C39D
; WHAT IT DOES: While the player is low, starts copies of its works as its delay runs out.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RearmWhileLow10CD:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    rts
@at0:
    lda OBJ_Y+1
    bmi @at1
    bne @at2
    lda OBJ_Y+0
    cmp #$F0
    bcc @at1
@at2:
    lda OBJ_WORK_D,x
    bne @at1
    stz <zTemp00
    CALL StartCopyOfWorks10CD_3D9
    lda <zTemp00
    beq @at1
    CALL VecNextRandom
    and #$0F
    clc
    adc #$06
    sta OBJ_WORK_D,x
    inc OBJ_WORK_F,x
    rts
@at1:
    lda OBJ_WORK_D,x
    beq @at3
    dec OBJ_WORK_D,x
@at3:
    rts

; @original OrbitThenAct13FC 70:BAC9
; WHAT IT DOES: Orbits with top speed 6; once slot $10's OBJ_WORK_I is set takes it into OBJ_WORK_L and goes to state 3.
; HOW: The calls in turn. The list pointer is one 16-bit store.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 76 78
; @disc bytes List_13FC_BAF7 70:BAF7 17
OrbitThenAct13FC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_13FC_BAF7)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$06
    sta WorkByteA
    lda #$20
    sta WorkByteB
    lda #$20
    sta StreamStepLo
    CALL TimeThenOrbit13FC
    lda OBJ_WORK_I+16
    beq @at0
    sta OBJ_WORK_L,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SwoopWhileTimed13FC 70:BC68
; WHAT IT DOES: Swoops turning to a point beside the player until the time in OBJ_WORK_H-I runs out; then substate on.
; HOW: The calls in turn. The list pointer and the two offset words are 16-bit stores.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 76 78
; @disc bytes List_13FC_BCE9 70:BCE9 17
SwoopWhileTimed13FC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_13FC_BCE9)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL KnockAwayWhenHit13FC
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda #$02
    sta WorkByteA
    lda #$0C
    sta WorkByteB
    lda #$04
    sta StreamStepLo
    rep #$20
    .a16
    lda #$0010
    sta <zTemp08
    lda #$FFE0
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPlayerOffset
    sta <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_D,x
    CALL HomeAroundSlot16_13FC_at51
    lda OBJ_WORK_I,x
    sec
    sbc #$01
    sta OBJ_WORK_I,x
    lda OBJ_WORK_H,x
    sbc #$00
    sta OBJ_WORK_H,x
    ora OBJ_WORK_I,x
    bne @at0
    stz OBJ_HITBOX_ON,x
    lda #$02
    sta OBJ_WORK_C,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original OrbitCountThenRaster13FC 70:BD43
; WHAT IT DOES: Orbits for OBJ_WORK_I counts, then raster effect $0B from line $BF, hit box on, substate on.
; HOW: The calls in turn. The list pointer is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
OrbitCountThenRaster13FC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_13FC_BAF7)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$08
    sta OBJ_WORK_G,x
    lda #$02
    sta WorkByteA
    lda #$04
    sta WorkByteB
    lda #$04
    sta StreamStepLo
    CALL HomeAroundSlot16_13FC
    dec OBJ_WORK_I,x
    bne @at0
    lda #$0B
    sta <zRasterEffect
    lda #$BF
    sta <zRasterArg
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original OrbitThenAct13FD 71:C1B3
; WHAT IT DOES: Orbits with top speed 4; once slot $10's OBJ_WORK_I is set takes it into OBJ_WORK_L and goes to state 3.
; HOW: The calls in turn. The list pointer is one 16-bit store.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 76 78
; @disc bytes List_13FD_BAF7 70:BAF7 17
OrbitThenAct13FD:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_13FD_BAF7)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$04
    sta WorkByteA
    lda #$40
    sta WorkByteB
    lda #$20
    sta StreamStepLo
    CALL TimeThenOrbit13FC
    lda OBJ_WORK_I+16
    beq @at0
    sta OBJ_WORK_L,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SwoopWhileTimed13FD 71:C208
; WHAT IT DOES: Swoops turning to a point beside the player until the time in OBJ_WORK_H-I runs out; then substate on.
; HOW: The calls in turn. The list pointer and the two offset words are 16-bit stores.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 76 78
; @disc bytes List_13FD_BCE9 70:BCE9 17
SwoopWhileTimed13FD:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_13FD_BCE9)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL KnockAwayWhenHit13FC
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda #$02
    sta WorkByteA
    lda #$0A
    sta WorkByteB
    lda #$02
    sta StreamStepLo
    rep #$20
    .a16
    lda #$FFF0
    sta <zTemp08
    lda #$0020
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPlayerOffset
    sta <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_D,x
    CALL HomeAroundSlot16_13FC_at51
    lda OBJ_WORK_I,x
    sec
    sbc #$01
    sta OBJ_WORK_I,x
    lda OBJ_WORK_H,x
    sbc #$00
    sta OBJ_WORK_H,x
    ora OBJ_WORK_I,x
    bne @at0
    stz OBJ_HITBOX_ON,x
    lda #$02
    sta OBJ_WORK_C,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original MoveUntilBothReady13FD 71:C37E
; WHAT IT DOES: Moves until slots $11 and $12 are both at substate 2, then the state on.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
MoveUntilBothReady13FD:
.a8
.i8
    CALL MoveTurningToSlot0_13FD
    lda OBJ_SUBSTATE+17
    cmp #$02
    bne @at0
    lda OBJ_SUBSTATE+18
    cmp #$02
    bne @at0
    lda #$00
    sta OBJ_WORK_D,x
    lda #$80
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at0:
    rts

; @original HomeWithCues16CB 70:B40B
; WHAT IT DOES: Homes; on five counts starts a script; at 0, EndHoming16CB.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 82 84
; @disc bytes HomeWithCues16CBCounts 70:B42D 10 at=HomeWithCues16CBScripts:5
HomeWithCues16CB:
.a8
.i8
    CALL HomeOnPoint16CB
    dec OBJ_WORK_D,x
    beq EndHoming16CB
    ldy #$00
    lda OBJ_WORK_D,x
@at1:
    cmp HomeWithCues16CBCounts,y
    beq @at0
    iny
    cpy #$05
    bcc @at1
    rts
@at0:
    phx
    lda HomeWithCues16CBScripts,y
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    rts

; @original EndHoming16CB 70:B437
; WHAT IT DOES: Changes the bits of zField8E, plays the track again, hit box on, state on.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object, Y (kept on the stack by the CD play). Exit: no caller reads a register after it.
EndHoming16CB:
.a8
.i8
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    lda <zField8E
    ora #$04
    sta <zField8E
    stz OBJ_WORK_E,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original HomeSpawningThenRest16CB 70:B56F
; WHAT IT DOES: Homes and spawns; after OBJ_WORK_D with slot $16 empty goes back to state 2.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
HomeSpawningThenRest16CB:
.a8
.i8
    CALL SpawnFromCount32_16CB
    CALL HomeOnPoint16CB
    lda OBJ_WORK_D,x
    beq @at0
    dec OBJ_WORK_D,x
    rts
@at0:
    lda OBJ_KIND+22
    bne @at1
    dec OBJ_WORK_H,x
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original DripAbove16CC 70:B82E
; WHAT IT DOES: Every fourth count starts a kind $9A drop at a random place across, with sound $19 every sixteenth.
; HOW: The calls in turn. OBJ_Y's low byte and OBJ_VX's high byte alone are stored (byte data); the slot doubled in a free register each time.
; PORT: the words of the slot in Y through the Y* macros (X borrowed); routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object, Y (it reaches the sound command). Exit: no caller reads a register after it.
DripAbove16CC:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$03
    beq :+
    jmp @at0
:
    and #$0F
    bne @at1
    lda #$19
    CALL VecSoundCommand
@at1:
    CALL VecFindFreeSlotFrom30
    bne @at0
    lda #$9A
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    lda #$C2
    sta OBJ_Y,x
    plx
    lda #$01
    sta OBJ_WORK_D,y
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_E,y
    SXY_KEEP
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$08
    xba
    phy
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    ply
    CALL VecApplyVelocityX
    phy
    txa
    asl a
    tay
    lda #$00
    sta OBJ_VX+1,y
    ply
    SXY_KEEP
@at0:
    rts

; @original CountThenHold16CC 70:BA86
; WHAT IT DOES: OBJ_WORK_D on by 2; slot $11 also runs HoldPlayer16CC.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
CountThenHold16CC:
.a8
.i8
    lda OBJ_WORK_D,x
    clc
    adc #$02
    sta OBJ_WORK_D,x
    cpx #$11
    bne @at0
    CALL HoldPlayer16CC
@at0:
    rts

; @original LoadAimByFacing18DC 70:BF10
; WHAT IT DOES: Loads, steps by facing and takes a speed.
; HOW: The calls in turn. OBJ_VX's high byte alone is set first (byte data); then the table's speed is one 16-bit copy into OBJ_VX.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes LoadAimByFacing18DCSteps 70:BF39 10 at=LoadAimByFacing18DCSpeeds:2,FlyAccelDropping18DCAccel:6
LoadAimByFacing18DC:
.a8
.i8
    inc OBJ_WORK_D,x
    lda OBJ_STATE,x
    bne FlyAccelDropping18DC
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda LoadAimByFacing18DCSteps,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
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
    lda LoadAimByFacing18DCSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    rts

; @original FlyAccelDropping18DC 70:BF43
; WHAT IT DOES: Flies speeding up with a list channel; every other count drops a kind $2A piece.
; HOW: The calls in turn. The list pointer is one 16-bit store; OBJ_VX gets the acceleration added as one 16-bit add (nothing reads its flags or A afterwards).
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes List_18DC_BF8F 70:BF8F 5
FlyAccelDropping18DC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_18DC_BF8F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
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
    adc FlyAccelDropping18DCAccel,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$8E
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    lda OBJ_WORK_D,x
    and #$01
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$2A
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at0:
    rts

; @original LoadOrbiter18DD 71:C017
; WHAT IT DOES: Loads a piece at its place by slot, then OrbitSlot16_18DD.
; HOW: The calls in turn. OBJ_X and OBJ_Y are each one 16-bit store of the table's byte (and #$00FF).
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes LoadOrbiter18DDHeadings 71:C054 12 at=LoadOrbiter18DDPlaces:4
LoadOrbiter18DD:
.a8
.i8
    lda OBJ_STATE,x
    beq :+
    jmp OrbitSlot16_18DD
:
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$11
    tay
    lda LoadOrbiter18DDHeadings,y
    sta OBJ_WORK_D,x
    tya
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadOrbiter18DDPlaces,y
    and #$00FF
    sta OBJ_X,x
    lda LoadOrbiter18DDPlaces,y
    xba
    and #$00FF
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    lda #$00
    sta OBJ_WORK_F,x
    lda #$00
    sta OBJ_WORK_E,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$12
    sta OBJ_FRAME,x
    rts

; @original OrbitSlot16_18DD 71:C060
; WHAT IT DOES: Spirals toward slot $10 ever faster; cleared once on the other side of it.
; HOW: The calls in turn. Slot 16's X and Y are 16-bit copies into zTemp08-0B.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes OrbitSlot16_18DDSides 71:C0C1 4
OrbitSlot16_18DD:
.a8
.i8
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    clc
    adc #$08
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc #$00
    sta OBJ_WORK_E,x
    rep #$20
    .a16
    lda OBJ_X+32
    sta <zTemp08
    lda OBJ_Y+32
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    and #$F8
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    CALL LeftOfSlot16_18DD
    pha
    txa
    sec
    sbc #$11
    tay
    pla
    cmp OrbitSlot16_18DDSides,y
    beq @at0
    JUMP VecClearObject
@at0:
    rts

