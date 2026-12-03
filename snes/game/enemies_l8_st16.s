; enemies_l8_st16: asm/rondo/object/enemies_l8_st16.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are native 16-bit words reached by the slot doubled in Y (or in X where Y holds a table index).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export LoadRecordLaunchByFacing, StepListBounceOffFloorAtRandom, StepListFallThenLandOrClear
.export StepListThenClearWhenEnded, LoadRecordThenFollowOrHomeIn, FollowThenHomeIn, CountFramesThenRunByState
.export LoadRecordLaunchSideways, StepListFallThenTurnToPlayer, StepListSpawnAndMoveXOrClear
.export SoundAndSpawnEveryFourthFrame, LoadRecordRandomFlingOrFall, ClearIfAboveOrFall
.export LoadRecordThenClearEnemiesAtScreen2

.segment "CODE"
.a8
.i8


; @original LoadRecordLaunchByFacing 70:B903
; WHAT IT DOES: Loads the object's record and launches it: the X speed from the tables at $B92E and $B930 by its
; facing, the Y speed $08 then $06, moved once in between.
; HOW: LoadObjectRecord, table reads, ApplyVelocity.; tables read from the disc (@disc).
; 16-bit: OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X object. Exit: A $06, Y the facing doubled, C and V from the move.
LoadRecordLaunchByFacing:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda LoadRecordLaunchByFacingVxHi,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$08
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda LoadRecordLaunchByFacingVxHi+2,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    lda #$06
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    rts

; @original StepListBounceOffFloorAtRandom 70:B934
; WHAT IT DOES: Steps the animation list at $B97E and moves; when its Y low byte reaches $C4 it is put back to $C2 and
; gets a new random speed (X from the table at $B989 by a number to 15, Y from the table at $B9A9 by a number to 7),
; the animation is cleared and the state advances.
; HOW: StepObjectFrames, ApplyVelocity, two NextRandom calls, table reads, stores, an INC.; animation lists are tables of this file, their pointers
; native addresses; tables read from the disc (@disc).
; 16-bit: zTemp10, OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListBounceOffFloorAtRandom:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_B97E)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_Y,y
    YKEEP
    cmp #$C4
    bcc @at0
    lda #$C2
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    CALL VecNextRandom
    and #$0F
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda StepListBounceOffFloorAtRandomVxLo,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    CALL VecNextRandom
    and #$07
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda StepListBounceOffFloorAtRandomVyLo,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepListFallThenLandOrClear 70:B9B9
; WHAT IT DOES: Steps the animation list at $B9F9 and moves; once the X high byte is not 0 the object is cleared.
; Otherwise the Y speed gains $0012 a frame, and at Y low $C4 it stops there, clears OBJ_HITBOX_ON and the animation
; and goes to the next state.
; HOW: StepObjectFrames, ApplyVelocity, a 16-bit add in memory, a compare, a tail jump into ClearObject.; animation lists are tables of this file, their
; pointers native addresses.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListFallThenLandOrClear:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_B9F9)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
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
    beq @LB9CF
    JUMP VecClearObject
@LB9CF:
    SLOT2X
    rep #$20
.a16
    clc
    lda OBJ_VY,x
    adc #$0012
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_Y,y
    YKEEP
    cmp #$C4
    bcc @at0
    lda #$C4
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_Y,y
    YKEEP
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepListThenClearWhenEnded 70:BA04
; WHAT IT DOES: Steps the animation list at $BA15; when it ends the object is cleared.
; HOW: StepObjectFrames, a tail jump into ClearObject. The 65816 form: animation lists are tables of this file, their
; pointers native addresses.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: the step (all kept by ClearObject).
StepListThenClearWhenEnded:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_BA15)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @LBA14
    JUMP VecClearObject
@LBA14:
    rts

; @original LoadRecordThenFollowOrHomeIn 70:BA82
; WHAT IT DOES: In state 0 loads the record and sets the Y speed $1A. In any other state it goes on as
; FollowThenHomeIn (the code after the table of speeds at $BA90).
; HOW: LoadObjectRecord and a store. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordThenFollowOrHomeIn:
.a8
.i8
    lda OBJ_STATE,x
    bne FollowThenHomeIn
    CALL VecLoadObjectRecord
    lda #$1A
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    rts

; @original FollowThenHomeIn 70:BA94
; WHAT IT DOES: LoadRecordThenFollowOrHomeIn from the code after its table: unless the game's sub-mode is 4 it takes
; the place of slot $10, moves by an X speed from the table at $BA90, waits for a hit to take its aim, and once aimed
; homes in with slot 0.
; HOW: CopyObjectPlaceBack, ApplyVelocity, CopyObjectPlace, compares, table reads, stores.; tables read from the disc (@disc).
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X object. Exit: as the last instruction that ran (l8_follow_or_home_exit_shim).
FollowThenHomeIn:
.a8
.i8
    lda <zGameSubMode
    cmp #$04
    bne :+
    jmp @at1
:
    ldy #$10
    CALL VecCopyObjectPlaceBack
    txa
    sec
    sbc #$11
    asl a
    clc
    adc OBJ_FACING_LEFT+16
    tay
    lda LoadRecordThenFollowOrHomeInVxHi,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    bne @at0
    lda OBJ_STATE+16
    cmp #$04
    bne @at1
    lda OBJ_SUBSTATE+16
    cmp #$02
    beq @at2
    cmp #$03
    beq @at2
    rts
@at2:
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_HIT_TAKEN,x
    beq @at1
    cmp #$05
    bcs @at1
    lda OBJ_X
    sec
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sbc OBJ_X,y
    YKEEP
    sta OBJ_WORK_E,x
    lda OBJ_Y
    sec
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sbc OBJ_Y,y
    YKEEP
    sta OBJ_WORK_F,x
    lda #$01
    sta OBJ_WORK_D,x
@at1:
    rts
@at0:
    CALL CarryIfOffSides05CC
    bcs @at3
    lda OBJ_STATE+16
    cmp #$04
    bne @LBB59
@at3:
    ldy #$00
    CALL VecCopyObjectPlace
    lda OBJ_WORK_E,x
    sta OBJ_VX+1
    lda OBJ_WORK_F,x
    sta OBJ_VY+1
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    lda OBJ_WORK_E,x
    beq @at4
    rol a
    rol a
    and #$01
    tay
    lda OBJ_WORK_E,x
    clc
    adc RichterWallLiftHigh+1,y
    sta OBJ_WORK_E,x
@at4:
    lda OBJ_WORK_F,x
    beq @at5
    rol a
    rol a
    and #$01
    tay
    lda OBJ_WORK_F,x
    clc
    adc RichterWallLiftHigh+1,y
    sta OBJ_WORK_F,x
@at5:
    rep #$20
.a16
    lda OBJ_VX+32
    sta OBJ_VX
    lda #$FF00
    sta OBJ_VY
    sep #$20
.a8
    lda #$02
    sta OBJ_WORK_E
    stz OBJ_WORK_F
    rts
@LBB59:
    stz OBJ_HITBOX_ON,x
    stz OBJ_WORK_D,x
    rts

; @original CountFramesThenRunByState 70:BB76
; WHAT IT DOES: Counts OBJ_WORK_D up and runs the code a table at $BB8B names for the object's state (391, 3BA or
; 3FA).
; HOW: An INC, a table of two bytes to zTemp00-01, a jump through them. The 65816 form: tables read from the disc
; (@disc); the jump through zTemp00 takes a native address from the code table.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
CountFramesThenRunByState:
.a8
.i8
    inc OBJ_WORK_D,x
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda CountFramesThenRunByStateWords,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original LoadRecordLaunchSideways 70:BB91
; WHAT IT DOES: Loads the object's record, gives it the X speed from the table at $BBB6 by its facing and the Y speed
; $08, moves it once, then the X speed from the table at $BBB8, the X low speed 0 and the Y speed $04.
; HOW: LoadObjectRecord, table reads by the facing, ApplyVelocity.; tables read from the disc (@disc).
; Entry: X object. Exit: A $04, Y the facing, C and V from the move.
LoadRecordLaunchSideways:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda LoadRecordLaunchSidewaysVxHi,y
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
    lda #$08
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_VY+1,y
    YKEEP
    CALL VecApplyVelocity
    lda LoadRecordLaunchSidewaysVxHi+2,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    lda #$00
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX,y
    lda #$04
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    rts

; @original StepListFallThenTurnToPlayer 70:BBBA
; WHAT IT DOES: Steps the animation list at $BBF1 and moves; at Y low $C8 it takes the facing of the player's side,
; the X speed from the table at $BBF7 by it, stops at Y low $C7, clears the frame and goes to the next state.
; HOW: StepObjectFrames, ApplyVelocity, SideOfPlayer, table reads, stores, an INC.; animation lists are tables of this file, their pointers native addresses;
; tables read from the disc (@disc).
; 16-bit: zTemp10, OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListFallThenTurnToPlayer:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_BBF1)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_Y,y
    YKEEP
    cmp #$C8
    bcc @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda StepListFallThenTurnToPlayerVxHi,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    lda #$C7
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    sta OBJ_Y,y
    YKEEP
    stz OBJ_FRAME,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepListSpawnAndMoveXOrClear 70:BBFA
; WHAT IT DOES: Steps the animation list at $BC14, runs SoundAndSpawnEveryFourthFrame and moves along X; once the X
; high byte is not 0 the object is cleared.
; HOW: StepObjectFrames, a call, ApplyVelocityX, a tail jump into ClearObject.; animation lists are tables of this file, their pointers native addresses.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListSpawnAndMoveXOrClear:
.a8
.i8
    rep #$20
.a16
    lda #.loword(AnimList_13_BC14)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    jsr SoundAndSpawnEveryFourthFrame
    CALL VecApplyVelocityX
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
    beq @at0
    JUMP VecClearObject
@at0:
    rts

; @original SoundAndSpawnEveryFourthFrame 70:BC19
; WHAT IT DOES: When the low two bits of OBJ_WORK_D are 0 plays sound $19 and starts an object of type $29 in a free
; slot of $30 to $3F at the object's place.
; HOW: An AND, SoundCommand, FindFreeSlotFrom30, StartObjectAtPlace.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
SoundAndSpawnEveryFourthFrame:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$03
    bne @at0
    lda #$19
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom30
    bne @at0
    lda #$29
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original LoadRecordRandomFlingOrFall 70:BC30
; WHAT IT DOES: In state 0 loads the record, picks frame $23 or $24 at random and the speed (X and Y) from the table
; at $BC69 by another random number, and writes $BE to OBJ_Y_LO of the slot the record's Y names. Later it runs
; ClearIfAboveOrFall.
; HOW: LoadObjectRecord, two NextRandom calls, table reads, stores, a tail jump.; tables read from the disc (@disc).
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the last instruction that ran. OBJ_Y_LO of slot 11 is written because LoadObjectRecord
; leaves Y 11.
LoadRecordRandomFlingOrFall:
.a8
.i8
    lda OBJ_STATE,x
    bne ClearIfAboveOrFall
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$01
    clc
    adc #$23
    sta OBJ_FRAME,x
    lda #$BE
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta OBJ_Y,x
    XKEEP
    CALL VecNextRandom
    and #$07
    asl a
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda LoadRecordRandomFlingOrFallVxLo,y
    sta OBJ_VX,x
    lda LoadRecordRandomFlingOrFallVxLo+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    rts

; @original ClearIfAboveOrFall 70:BC89
; WHAT IT DOES: When the object's Y high byte is not 0 the object is cleared; otherwise it falls and moves.
; HOW: A test, a tail jump into ClearObject, or ApplyGravityUnlimited and a tail jump into ApplyVelocity..
; Entry: X object. Exit: the load, or as ApplyVelocity.
ClearIfAboveOrFall:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original LoadRecordThenClearEnemiesAtScreen2 70:BC98
; WHAT IT DOES: In state 0 loads the record. Later, when the scroll's screen byte is 2, it sets the scroll's start
; high byte to 2, clears every object of kind $A0 whose flags' low nibble is 2 in slots $10 to $53, sets bit 4 of
; zField8E, plays sound $FE, draws tile script 0 and clears itself.
; HOW: LoadObjectRecord, a loop over the slots with ClearObject, SoundCommand, DrawTileScript, a tail jump into
; ClearObject.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
LoadRecordThenClearEnemiesAtScreen2:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda ScrollXHiScreen
    cmp #$02
    beq @at1
    rts
@at1:
    lda #$02
    sta ScrollXMinHi
    phx
    ldx #$10
@at3:
    lda OBJ_KIND,x
    cmp #$A0
    bne @at2
    lda OBJ_SCROLL_BAND,x
    and #$0F
    cmp #$02
    bne @at2
    CALL VecClearObject
@at2:
    inx
    cpx #$54
    bcc @at3
    plx
    SMB_KEEP 4, <zField8E
    lda #$FE
    CALL VecSoundCommand
    CLY_KEEP
    CLA_KEEP
    CALL VecDrawTileScript
    JUMP VecClearObject

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 19
; @disc bytes LoadRecordLaunchByFacingVxHi 70:B92E 6
; @disc bytes StepListBounceOffFloorAtRandomVxLo 70:B989 32
; @disc bytes StepListBounceOffFloorAtRandomVyLo 70:B9A9 16
; @disc bytes LoadRecordThenFollowOrHomeInVxHi 70:BA90 4
; @disc bytes RichterWallLiftHigh 70:BB5F 3
; @disc code CountFramesThenRunByStateWords 70:BB8B 3
; @disc bytes LoadRecordLaunchSidewaysVxHi 70:BBB6 4
; @disc bytes StepListFallThenTurnToPlayerVxHi 70:BBF7 3
; @disc bytes LoadRecordRandomFlingOrFallVxLo 70:BC69 32
; @disc bytes AnimList_13_B97E 70:B97E 11
; @disc bytes AnimList_13_B9F9 70:B9F9 11
; @disc bytes AnimList_13_BA15 70:BA15 109
; @disc bytes AnimList_13_BBF1 70:BBF1 5
; @disc bytes AnimList_13_BC14 70:BC14 5
