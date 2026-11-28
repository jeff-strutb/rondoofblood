; @routine 0EBB:172 StruckDoor0EBB
; @run 70:B172
; @stop B19D
; WHAT IT DOES: A struck door, when not held and the player is ready: the route in zField8C, sub-step 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
Stage4SetUp0EBB = $9277 ; a routine of the bank mapped there
RollOnBeyond0EBB = $B995 ; a routine of this overlay
RaftFollow0EBC = $B96F ; a routine of this overlay
PathLoopWordA0EBB = $3DBD ; set after the path's loops
PathLoopWordB0EBB = $3DBE ; set after the path's loops
StruckDoor0EBB:
    lda a:StageDoorHeld
    eor #$01
    and a:PlayerDoorReady
    beq StruckDoor0EBB_at0
    lda a:OBJ_HIT_TAKEN,x
    beq StruckDoor0EBB_at0
    cmp #$03
    bcs StruckDoor0EBB_at0
    lda a:OBJ_START_ARG,x
    and #$0F
    inc a
    sta z:zField8C
    lda #$03
    sta z:zSubStep
    inc a:OBJ_STATE,x
    stz a:OBJ_WORK_E,x
    lda #$04
    sta a:OBJ_WORK_D,x
StruckDoor0EBB_at0:
    rts

; @routine 0EBB:1C6 RouteAfterDoor0EBB
; @run 70:B1C6
; @stop B1EA
; WHAT IT DOES: Once the route is not set: counts, and for a character with bit 2 of ProgressCharacter takes the other route.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RouteAfterDoor0EBB:
    lda z:zField8C
    bmi RouteAfterDoor0EBB_at0
    inc a:OBJ_STATE,x
    lda #$04
    sta a:OBJ_WORK_D,x
    lda a:ProgressCharacter
    and #$04
    beq RouteAfterDoor0EBB_at1
    lda a:OBJ_START_ARG,x
    and #$0F
    ora #$A0
    sta a:OBJ_START_ARG,x
RouteAfterDoor0EBB_at1:
    lda a:OBJ_START_ARG,x
    inc a
    sta z:zField8C
RouteAfterDoor0EBB_at0:
    rts

; @routine 0EBB:3A2 LoadWithStage4Setup0EBB
; @run 70:B3A2
; @stop B3CD
; WHAT IT DOES: Runs $9277 as in stage 4's number, loads; without bit 1 of $D5 cleared, else drops with the player facing by bit 0.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadWithStage4Setup0EBB:
    phx
    lda z:zField82
    pha
    lda #$04
    sta z:zField82
    jsr Stage4SetUp0EBB
    pla
    sta z:zField82
    plx
    jsr VecLoadObjectRecord
    lda z:zRaftRider
    and #$02
    bne LoadWithStage4Setup0EBB_at0
    jmp VecClearObject
LoadWithStage4Setup0EBB_at0:
    lda z:zRaftRider
    and #$01
    sta a:OBJ_FACING_LEFT
    lda #$03
    sta a:OBJ_VY_HI,x
    sta a:OBJ_VY_HI
    rts

; @routine 0EBB:3FC RunBell0EBB
; @run 70:B3FC
; @stop B42C
; WHAT IT DOES: While on screen: barrels, the rope list, the push, the ride, the roll, the planks and the slope.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RunBell0EBB:
    lda a:OBJ_Y_HI,x
    beq RunBell0EBB_at0
    lda a:OBJ_Y_LO,x
    cmp #$40
    bcs RunBell0EBB_at1
RunBell0EBB_at0:
    jsr ThrowBarrels0EBC
    lda #$2C
    sta z:zTemp10
    lda #$B4
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr PushOnWhenHit0EBC
    rol a:OBJ_WORK_D,x
    jsr RideBell0EBB
    jsr LoopFlagBit00EBC_18C
    jsr RollTowardEnd0EBB
    jsr NextPlankByScroll0EBB
    jsr FollowSlope0EBB
RunBell0EBB_at1:
    rts

; @routine 0EBB:433 RideBell0EBB
; @run 70:B433
; @stop B490
; WHAT IT DOES: On the planks: nudges or bounces; falling, lands with debris on the rope's height.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RideBell0EBB:
    lda a:OBJ_SUBSTATE,x
    bne RideBell0EBB_at0
    lda a:ScrollYHiScreen
    cmp a:ScrollYMaxHi
    beq RideBell0EBB_at1
    lda a:OBJ_WORK_I,x
    cmp #$13
    beq RideBell0EBB_at1
    lda a:OBJ_WORK_K,x
    beq RideBell0EBB_at2
    jmp BounceUp0EBB
RideBell0EBB_at2:
    jsr NudgeByWave0EBC
RideBell0EBB_at1:
    rts
RideBell0EBB_at0:
    lda #$04
    sta a:OBJ_FRAME,x
    jsr VecApplyVelocityY
    jsr VecApplyGravity
    lda a:OBJ_VY_HI,x
    bmi RideBell0EBB_at3
    lda #$9A
    sta z:zTemp00
    lda a:OBJ_X_LO,x
    sec
    sbc #$70
    sta z:zTemp01
    lda a:OBJ_X_HI,x
    sec
    sbc #$00
    sta z:zTemp02
    lsr z:zTemp02
    ror z:zTemp01
    clc
    adc z:zTemp00
    sta z:zTemp01
    cla
    adc z:zTemp02
    bne DebrisBelow0EBB
    lda a:OBJ_Y_LO,x
    cmp z:zTemp01
    bcs DebrisBelow0EBB
RideBell0EBB_at3:
    jsr CarryPlayerY0EBB
    rts

; @routine 0EBB:4B9 CarryPlayerY0EBB
; @run 70:B4B9
; @stop B4D3
; WHAT IT DOES: While bit 0 of OBJ_WORK_D, moves the player down with the object.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CarryPlayerY0EBB:
    tst #$01,a:OBJ_WORK_D,x
    beq CarryPlayerY0EBB_at0
    lda a:OBJ_VY_LO,x
    clc
    adc a:OBJ_Y_FRAC
    sta a:OBJ_Y_FRAC
    lda a:OBJ_VY_HI,x
    adc a:OBJ_Y_LO
    sta a:OBJ_Y_LO
CarryPlayerY0EBB_at0:
    rts

; @routine 0EBB:4D3 BounceUp0EBB
; @run 70:B4D3
; @stop B4E3
; WHAT IT DOES: Substate 1 with Y speed -3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BounceUp0EBB:
    lda #$01
    sta a:OBJ_SUBSTATE,x
    lda #$00
    sta a:OBJ_VY_LO,x
    lda #$FD
    sta a:OBJ_VY_HI,x
    rts

; @routine 0EBB:4E3 UnpushThenMoveX0EBB
; @run 70:B4E3
; @stop B4EE
; WHAT IT DOES: Clears the player's pushes and moves along X.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
UnpushThenMoveX0EBB:
    stz z:zPushXLo
    stz z:zPushXHi
    stz z:zPushYLo
    stz z:zPushYHi
    jmp VecApplyVelocityX

; @routine 0EBB:4EE StopPush0EBB
; @run 70:B4EE
; @stop B4FB
; WHAT IT DOES: Stops the object and the push; bit 4 of zPlayerPush off.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StopPush0EBB:
    rmb4 z:zPlayerPush
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
    stz z:zPushXLo
    stz z:zPushXHi
    rts

; @routine 0EBB:4FB RollTowardEnd0EBB
; @run 70:B4FB
; @stop B533
; WHAT IT DOES: Rolls on with the player's push; stops at the end.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RollTowardEnd0EBB:
    lda a:ScrollXHiScreen
    cmp a:ScrollXMaxHi
    beq StopPush0EBB
    lda #$00
    sta a:OBJ_VX_LO,x
    lda #$04
    sta a:OBJ_VX_HI,x
    jsr BellEndAfter0EBB
    bcs UnpushThenMoveX0EBB
    lda a:OBJ_X_LO,x
    cmp #$70
    bcs PushBackAtEnd0EBB
    lda #$E0
    sta a:OBJ_VX_LO,x
    lda #$00
    sta a:OBJ_VX_HI,x
    lda a:OBJ_VX_LO
    ora a:OBJ_VX_HI
    beq RollTowardEnd0EBB_at0
    jmp RollOnBeyond0EBB
RollTowardEnd0EBB_at0:
    smb4 z:zPlayerPush
    jsr VecApplyVelocityX

; @routine 0EBB:540 PushBackAtEnd0EBB
; @run 70:B540
; @stop B56A
; WHAT IT DOES: Pushes with the object's speed but never past the level's end.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PushBackAtEnd0EBB:
    rmb4 z:zPlayerPush
    bsr PushBySpeed0EBB
    lda z:zPushXLo
    clc
    adc a:ScrollXFrac
    sta z:zTemp00
    lda z:zPushXHi
    adc a:ScrollXLo
    sta z:zTemp01
    cla
    adc a:ScrollXHiScreen
    cmp a:ScrollXMaxHi
    bne PushBackAtEnd0EBB_at0
    cla
    sec
    sbc a:ScrollXFrac
    sta z:zPushXLo
    cla
    sbc a:ScrollXLo
    sta z:zPushXHi
PushBackAtEnd0EBB_at0:
    rts

; @routine 0EBB:56A BellEndBelow0EBB
; @run 70:B56A
; @stop B574
; WHAT IT DOES: Carry set where the bell may end, unless it or the object two slots before is busy.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BellEndBelow0EBB:
    lda a:OBJ_SUBSTATE,x
    ora a:OBJ_SUBSTATE-2,x
    bne BellEndAfter0EBB+$20
    bra BellEndAfter0EBB+8

; @routine 0EBB:574 BellEndAfter0EBB
; @run 70:B574
; @stop B598
; WHAT IT DOES: Carry set when the screen is at the bell's end (scroll under $10, in sub-mode 4 or the player at Y 1), unless it or the object two after is busy.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BellEndAfter0EBB:
    lda a:OBJ_SUBSTATE,x
    ora a:OBJ_SUBSTATE+2,x
    bne BellEndAfter0EBB_at0
    lda a:ScrollXLo
    cmp #$10
    bcs BellEndAfter0EBB_at0
    lda z:zGameSubMode
    cmp #$04
    beq BellEndAfter0EBB_at1
    lda a:OBJ_Y_LO
    dec a
    beq BellEndAfter0EBB_at1
    lda a:OBJ_Y_HI
    bne BellEndAfter0EBB_at1
BellEndAfter0EBB_at0:
    clc
    rts
BellEndAfter0EBB_at1:
    sec
    rts

; @routine 0EBB:598 SlopeStep0EBB
; @run 70:B598
; @stop B5C0
; WHAT IT DOES: Moves the object down the plank's slope with no push.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SlopeStep0EBBSlopes = $B61B ; slope word by plank
SlopeStep0EBB:
    lda a:OBJ_WORK_I,x
    asl a
    tay
    lda a:SlopeStep0EBBSlopes,y
    clc
    adc a:OBJ_Y_FRAC,x
    sta a:OBJ_Y_FRAC,x
    lda a:SlopeStep0EBBSlopes+1,y
    adc a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,x
    cla
    adc a:OBJ_Y_HI,x
    sta a:OBJ_Y_HI,x
    stz z:zPushXLo
    stz z:zPushXHi
    stz z:zPushYLo
    stz z:zPushYHi
    rts

; @routine 0EBB:5C0 FollowSlope0EBB
; @run 70:B5C0
; @stop B61B
; WHAT IT DOES: Pushes the screen down the plank's slope, never past its end; at the last plank the object falls.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FollowSlope0EBB:
    tst #$04,z:zPlayerPush
    bne FollowSlope0EBB_at0
    lda a:ScrollYHiScreen
    cmp a:ScrollYMaxHi
    beq FollowSlope0EBB_at1
    lda a:OBJ_WORK_I,x
    cmp #$13
    beq FollowSlope0EBB_at1
    jsr BellEndAfter0EBB
    bcs SlopeStep0EBB
    lda a:OBJ_WORK_I,x
    asl a
    tay
    lda a:SlopeStep0EBBSlopes,y
    sta z:zPushYLo
    lda a:PlankHeight0EBBSlopes,y
    sta z:zPushYHi
    lda z:zPushYLo
    clc
    adc a:ScrollYFrac
    sta z:zTemp00
    lda z:zPushYHi
    adc a:ScrollYLo
    sta z:zTemp01
    cla
    adc a:ScrollYHiScreen
    cmp a:ScrollYMaxHi
    bne FollowSlope0EBB_at0
    cla
    sec
    sbc a:ScrollYFrac
    sta z:zPushYLo
    cla
    sbc a:ScrollYLo
    sta z:zPushYHi
FollowSlope0EBB_at0:
    rts
FollowSlope0EBB_at1:
    lda #$80
    sta a:OBJ_VY_LO,x
    lda #$03
    sta a:OBJ_VY_HI,x
    jmp VecApplyVelocityY

; @routine 0EBB:643 NextPlankOnScreen0EBB
; @run 70:B643
; @stop B68F
; WHAT IT DOES: Steps to the next plank by the object's level place.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
NextPlankOnScreen0EBB:
    lda a:OBJ_WORK_I,x
    bne NextPlankOnScreen0EBB_at0
    lda a:OBJ_X_LO,x
    cmp #$70
    bcc NextPlankOnScreen0EBB_at1
    inc a:OBJ_WORK_I,x
NextPlankOnScreen0EBB_at1:
    rts
NextPlankOnScreen0EBB_at0:
    lda a:OBJ_WORK_I,x
    cmp #$13
    beq NextPlankOnScreen0EBB_at1
    lda a:OBJ_SUBSTATE,x
    bne NextPlankOnScreen0EBB_at2
    jsr SpawnScattered0EBB
NextPlankOnScreen0EBB_at2:
    jsr PathSetUp0EBB
    lda a:OBJ_X_LO,x
    sec
    sbc #$70
    clc
    adc a:ScrollXLo
    sta z:zTemp00
    lda a:ScrollXHiScreen
    adc #$00
    sta z:zTemp01
    lda a:OBJ_WORK_I,x
    asl a
    tay
    lda a:PlankHeight0EBBPath+1,y
    cmp z:zTemp01
    bne NextPlankByScroll0EBB+$14
    lda z:zTemp00
    cmp a:PlankHeight0EBBPath,y
    bcc NextPlankOnScreen0EBB_at1
    inc a:OBJ_WORK_I,x
    rts

; @routine 0EBB:68F NextPlankByScroll0EBB
; @run 70:B68F
; @stop B6CF
; WHAT IT DOES: Steps to the next plank as the scroll passes the path's places.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
NextPlankByScroll0EBBPath = $B6CF ; path word by plank
NextPlankByScroll0EBB:
    jsr BellEndAfter0EBB
    bcs NextPlankOnScreen0EBB
    lda a:OBJ_WORK_I,x
    bne NextPlankByScroll0EBB_at0
    lda a:OBJ_X_LO,x
    cmp #$70
    bcc NextPlankByScroll0EBB_at1
    inc a:OBJ_WORK_I,x
NextPlankByScroll0EBB_at1:
    rts
NextPlankByScroll0EBB_at0:
    lda a:OBJ_WORK_I,x
    cmp #$13
    beq NextPlankByScroll0EBB_at1
    lda a:OBJ_SUBSTATE,x
    bne NextPlankByScroll0EBB_at2
    jsr SpawnScattered0EBB
NextPlankByScroll0EBB_at2:
    jsr PathSetUp0EBB
    lda a:OBJ_WORK_I,x
    asl a
    tay
    lda a:NextPlankByScroll0EBBPath+1,y
    cmp a:ScrollXHiScreen
    bne NextPlankByScroll0EBB_at1
    lda a:ScrollXLo
    cmp a:NextPlankByScroll0EBBPath,y
    bcc NextPlankByScroll0EBB_at1
    inc a:OBJ_WORK_I,x
    rts

; @routine 0EBB:6F7 PathSetUp0EBB
; @run 70:B6F7
; @stop B728
; WHAT IT DOES: At screen 13 loops the path back to screen 3, twice; after that sets $3DBD-$3DBE.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PathSetUp0EBB:
    lda a:OBJ_WORK_J,x
    cmp #$02
    bcs PathSetUp0EBB_at0
    lda a:ScrollXHiScreen
    cmp #$0D
    bne PathSetUp0EBB_at1
    lda #$03
    sta a:ScrollXHiScreen
    lda #$03
    sta a:ScrollYHiScreen
    lda #$9E
    sta a:LevelStreamLo
    lda #$BB
    sta a:LevelStreamHi
    inc a:OBJ_WORK_J,x
PathSetUp0EBB_at1:
    rts
PathSetUp0EBB_at0:
    lda #$23
    sta a:PathLoopWordA0EBB
    lda #$24
    sta a:PathLoopWordB0EBB
    rts

; @routine 0EBB:783 AboveAll0EBB
; @run 70:B783
; @stop B788
; WHAT IT DOES: zTemp11 $FF.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
AboveAll0EBB:
    lda #$FF
    sta z:zTemp11
    rts

; @routine 0EBB:788 PlankHeight0EBB
; @run 70:B788
; @stop B811
; WHAT IT DOES: The height in zTemp10-zTemp11 of the bell rope under A's place, by slot $11's plank and the level's path.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
PlankHeight0EBBSlopes = $B61C ; slope by step
PlankHeight0EBBPath = $B6CF ; path word by plank
PlankHeight0EBB:
    sta z:zTemp10
    ldy #$11
    clc
    adc a:ScrollXLo
    sta z:zTemp00
    lda #$FF
    adc a:ScrollXHiScreen
    sta z:zTemp01
    lda a:OBJ_X_LO,y
    sec
    sbc #$70
    sta z:zTemp08
    lda a:OBJ_X_HI,y
    sbc #$00
    sta z:zTemp09
    lda z:zTemp00
    clc
    adc z:zTemp08
    sta z:zTemp00
    lda z:zTemp01
    adc z:zTemp09
    sta z:zTemp01
    lda a:ScrollXHiScreen
    cmp #$03
    bne PlankHeight0EBB_at0
    lda a:ScrollXLo
    cmp #$80
    bcc AboveAll0EBB
PlankHeight0EBB_at0:
    lda a:OBJ_WORK_I,y
    dec a
    asl a
    tay
    lda z:zTemp01
    cmp a:PlankHeight0EBBPath+1,y
    bcc PlankHeight0EBB_at1
    bne HalveAbove0EBB
    lda z:zTemp00
    cmp a:PlankHeight0EBBPath,y
    bcs HalveAbove0EBB
PlankHeight0EBB_at1:
    lda a:PlankHeight0EBBPath,y
    sec
    sbc z:zTemp00
    sta z:zTemp02
    lda a:PlankHeight0EBBPath+1,y
    sbc z:zTemp01
    sta z:zTemp03
    lsr z:zTemp03
    ror z:zTemp02
    bsr HalveAbove0EBB
    lda a:PlankHeight0EBBSlopes,y
    cmp #$04
    beq PlankHeight0EBB_at2
    lda z:zTemp10
    sec
    sbc z:zTemp02
    sta z:zTemp10
    lda z:zTemp11
    sbc z:zTemp03
    sta z:zTemp11
    rts
PlankHeight0EBB_at2:
    lda z:zTemp10
    clc
    adc z:zTemp02
    sta z:zTemp10
    lda z:zTemp11
    adc z:zTemp03
    sta z:zTemp11
    rts

; @routine 0EBC:011 HalveAbove0EBB
; @run 70:B811
; @stop B824
; WHAT IT DOES: zTemp11 $FF; unless the step after entry Y is 4, halves the word with a 1 above.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
HalveAbove0EBB:
    lda #$FF
    sta z:zTemp11
    iny
    iny
    lda a:PlankHeight0EBBSlopes,y
    cmp #$04
    beq HalveAbove0EBB_at0
    sec
    ror z:zTemp11
    ror z:zTemp10
HalveAbove0EBB_at0:
    rts

; @routine 0EBC:06D RideRaft0EBC
; @run 70:B86D
; @stop B8BE
; WHAT IT DOES: A platform drifting right that carries the player; notes in $D5 whether he rides.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RideRaft0EBC:
    jsr CountWord_FG_0EBC
    lda a:OBJ_STATE,x
    bne RideRaft0EBC_at0
    jsr VecLoadObjectRecord
    lda #$00
    sta a:OBJ_VX_LO,x
    lda #$01
    sta a:OBJ_VX_HI,x
    rts
RideRaft0EBC_at0:
    jsr PushOnWhenHit0EBC
    rol a:OBJ_WORK_D,x
    lda z:zSubStep
    cmp #$02
    bne RideRaft0EBC_at1
    lda a:OBJ_FACING_LEFT
    and #$01
    ora z:zRaftRider
    sta z:zRaftRider
    tst #$01,a:OBJ_WORK_D,x
    beq RideRaft0EBC_at1
    lda #$02
    ora z:zRaftRider
    sta z:zRaftRider
RideRaft0EBC_at1:
    jsr NudgeByWave0EBC
    jsr LoopFlagBit00EBC_18C
    bsr CallWhenLowAndDue0EBC
    jsr VecApplyVelocityY
    jsr CarryPlayerY0EBB
    tst #$01,a:OBJ_WORK_D,x
    bne RideRaft0EBC_at2
    jmp VecApplyVelocityX
RideRaft0EBC_at2:
    jmp RaftFollow0EBC

; @routine 0EBC:12C NudgeByWave0EBC
; @run 70:B92C
; @stop B94F
; WHAT IT DOES: Every eighth frame bobs by the next of sixteen steps.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
NudgeByWave0EBCBobs = $B94F ; Y step word by count
NudgeByWave0EBC:
    tst #$07,z:zWaveCounter
    bne NudgeByWave0EBC_at0
    lda a:OBJ_WORK_H,x
    and #$0F
    asl a
    tay
    lda a:NudgeByWave0EBCBobs,y
    clc
    adc a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,x
    lda a:NudgeByWave0EBCBobs+1,y
    adc a:OBJ_Y_HI,x
    sta a:OBJ_Y_HI,x
    inc a:OBJ_WORK_H,x
NudgeByWave0EBC_at0:
    rts

; @routine 0EBC:19A SwingRaft0EBC
; @run 70:B99A
; @stop BA01
; WHAT IT DOES: A swinging platform that bobs and dips when first stepped on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SwingRaft0EBC:
    jsr CountWord_FG_0EBC
    lda a:OBJ_STATE,x
    bne SwingRaft0EBC_at0
    jsr VecLoadObjectRecord
    lda #$18
    sta a:OBJ_FRAME,x
    lda #$02
    ora a:OBJ_LOOP_FLAGS,x
    sta a:OBJ_LOOP_FLAGS,x
    lda a:ScrollXLo
    clc
    adc a:OBJ_X_LO,x
    sta a:OBJ_WORK_N,x
    lda a:ScrollXHiScreen
    adc a:OBJ_X_HI,x
    sta a:OBJ_WORK_M,x
    lda a:OBJ_START_ARG,x
    beq SwingRaft0EBC_at1
    lda #$80
    sta a:OBJ_WORK_K,x
    stz a:OBJ_WORK_L,x
SwingRaft0EBC_at1:
    rts
SwingRaft0EBC_at0:
    jsr PushOnWhenHit0EBC
    rol a:OBJ_WORK_D,x
    jsr SwingingPlatform0EBC
    lda a:OBJ_WORK_D,x
    and #$03
    cmp #$01
    bne SwingRaft0EBC_at2
    lda a:OBJ_WORK_E,x
    bmi SwingRaft0EBC_at2
    lda #$80
    sta a:OBJ_WORK_E,x
SwingRaft0EBC_at2:
    jsr BobByTable0EBC
    jsr LoopFlagBit00EBC_18C
    tst #$01,a:OBJ_WORK_D,x
    bne SwingRaft0EBC_at3
    jmp VecApplyVelocityX
SwingRaft0EBC_at3:
    jmp RaftFollow0EBC

; @routine 0EBC:3BB StartBellAbove0EBC
; @run 70:BBBB
; @stop BBE2
; WHAT IT DOES: Starts left of the screen with a kind $35 in slot $14, then HangByRope0EBC.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StartBellAbove0EBC:
    jsr VecLoadObjectRecord
    lda #$06
    sta a:OBJ_SPRITE_SET,x
    lda #$2C
    sta z:zTemp10
    lda #$B4
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$FF
    sta a:OBJ_X_HI,x
    lda #$F0
    sta a:OBJ_X_LO,x
    ldy #$14
    jsr VecClearObjectInY
    lda #$35
    jsr VecStartObjectAtPlace

; @routine 0EBC:3E2 HangByRope0EBC
; @run 70:BBE2
; @stop BC41
; WHAT IT DOES: Placed OBJ_WORK_D from slot $11 at the rope's height; short of the end it drops.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HangByRope0EBC:
    lda a:OBJ_WORK_D,x
    jsr PlankHeight0EBB
    ldy #$11
    jsr BellEndBelow0EBB
    bcs HangByRope0EBC_at0
    lda a:OBJ_X_HI,x
    bne HangByRope0EBC_at1
    lda a:OBJ_X_LO,x
    cmp #$68
    bcs HangByRope0EBC_at2
HangByRope0EBC_at1:
    bra HangByRope0EBC_at3
HangByRope0EBC_at0:
    lda z:zTemp10
    clc
    adc a:OBJ_Y_LO,y
    sta a:OBJ_Y_LO,x
    lda z:zTemp11
    adc a:OBJ_Y_HI,y
    sta a:OBJ_Y_HI,x
    bra HangByRope0EBC_at4
HangByRope0EBC_at3:
    lda z:zTemp10
    clc
    adc #$9A
    sta a:OBJ_Y_LO,x
    lda z:zTemp11
    adc a:OBJ_Y_HI,y
    sta a:OBJ_Y_HI,x
HangByRope0EBC_at4:
    stz z:zTemp00
    lda a:OBJ_WORK_D,x
    bpl HangByRope0EBC_at5
    dec z:zTemp00
HangByRope0EBC_at5:
    clc
    adc a:OBJ_X_LO,y
    sta a:OBJ_X_LO,x
    lda z:zTemp00
    adc a:OBJ_X_HI,y
    sta a:OBJ_X_HI,x
    rts
HangByRope0EBC_at2:
    lda #$04
    sta a:OBJ_VY_HI,x
    jmp VecApplyVelocityY

; @routine 0EBC:441 BellRiseTo0EBC
; @run 70:BC41
; @stop BC6D
; WHAT IT DOES: Moves OBJ_WORK_D to $C0 a dot every other frame, then the state on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BellRiseTo0EBC:
    lda #$2C
    sta z:zTemp10
    lda #$B4
    sta z:zTemp11
    jsr VecStepObjectFrames
    bsr HangByRope0EBC
    jsr DropOrNudge0EBC
    lda a:OBJ_SUBSTATE,x
    bne BellRiseTo0EBC_at0
    jsr SpawnScattered0EBB
BellRiseTo0EBC_at0:
    lda a:OBJ_WORK_D,x
    cmp #$C0
    beq BellRiseTo0EBC_at1
    tst #$01,z:zWaveCounter
    bne BellRiseTo0EBC_at2
    inc a:OBJ_WORK_D,x
BellRiseTo0EBC_at2:
    rts
BellRiseTo0EBC_at1:
    inc a:OBJ_STATE,x
    rts

; @routine 0EBC:46D SwingingBell0EBC
; @run 70:BC6D
; @stop BCD1
; WHAT IT DOES: Swings as a platform, carrying the player, until slot $11 reaches the last plank.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SwingingBell0EBC:
    lda #$2C
    sta z:zTemp10
    lda #$B4
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr HangByRope0EBC
    jsr DropOrNudge0EBC
    lda a:OBJ_SUBSTATE,x
    bne SwingingBell0EBC_at0
    jsr SpawnScattered0EBB
SwingingBell0EBC_at0:
    jsr PushOffWhenHit0EBC
    rol a:OBJ_WORK_O,x
    ldy #$11
    lda a:OBJ_WORK_I,y
    cmp #$13
    beq SwingingBell0EBC_at1
    lda #$00
    sta z:zTemp00
    lda #$0C
    sta z:zTemp01
    lda a:OBJ_WORK_E,x
    jsr VecScaleBySine
    lda a:OBJ_WORK_D,x
    sta z:zTemp00
    lda z:zProduct2
    clc
    adc #$C0
    sta a:OBJ_WORK_D,x
    tst #$01,a:OBJ_WORK_O,x
    beq SwingingBell0EBC_at2
    lda a:OBJ_WORK_D,x
    sec
    sbc z:zTemp00
    clc
    adc a:OBJ_X_LO
    sta a:OBJ_X_LO
SwingingBell0EBC_at2:
    lda a:OBJ_WORK_E,x
    clc
    adc #$02
    sta a:OBJ_WORK_E,x
    rts
SwingingBell0EBC_at1:
    inc a:OBJ_STATE,x
    rts

; @routine 0EBC:4D1 DropOrNudge0EBC
; @run 70:BCD1
; @stop BD41
; WHAT IT DOES: Nudged, or on the planks bounced up and falling back onto its place (on to $B495).
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
DropOrNudge0EBC:
    lda a:OBJ_SUBSTATE,x
    bne DropOrNudge0EBC_at0
    lda a:OBJ_WORK_K,x
    bne DropOrNudge0EBC_at1
    jmp NudgeByWave0EBC
DropOrNudge0EBC_at0:
    lda #$04
    sta a:OBJ_FRAME,x
    stz z:zTemp00
    lda a:OBJ_VY_HI,x
    bpl DropOrNudge0EBC_at2
    dec z:zTemp00
DropOrNudge0EBC_at2:
    lda a:OBJ_WORK_L,x
    clc
    adc a:OBJ_VY_LO,x
    sta a:OBJ_WORK_L,x
    lda a:OBJ_WORK_M,x
    adc a:OBJ_VY_HI,x
    sta a:OBJ_WORK_M,x
    lda a:OBJ_WORK_N,x
    adc z:zTemp00
    sta a:OBJ_WORK_N,x
    lda a:OBJ_WORK_L,x
    clc
    adc a:OBJ_Y_FRAC,x
    clc
    adc a:OBJ_Y_FRAC,x
    lda a:OBJ_WORK_M,x
    adc a:OBJ_Y_LO,x
    sta a:OBJ_Y_LO,x
    lda a:OBJ_WORK_N,x
    adc a:OBJ_Y_HI,x
    sta a:OBJ_Y_HI,x
    jsr VecApplyGravity
    lda a:OBJ_VY_HI,x
    bmi DropOrNudge0EBC_at3
    lda a:OBJ_WORK_M,x
    bpl DropOrNudge0EBC_at4
DropOrNudge0EBC_at3:
    rts
DropOrNudge0EBC_at4:
    jmp DebrisBelow0EBB+5
DropOrNudge0EBC_at1:
    stz a:OBJ_WORK_L,x
    stz a:OBJ_WORK_M,x
    stz a:OBJ_WORK_N,x
    jmp BounceUp0EBB

; @routine 0EBC:541 BellDownTo0EBC
; @run 70:BD41
; @stop BD8A
; WHAT IT DOES: Moves OBJ_WORK_D up to $FC by 4, carrying the player along.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BellDownTo0EBC:
    lda #$2C
    sta z:zTemp10
    lda #$B4
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr HangByRope0EBC
    jsr NudgeByWave0EBC
    jsr SpawnScattered0EBB
    jsr PushOffWhenHit0EBC
    rol a:OBJ_WORK_O,x
    lda a:OBJ_WORK_D,x
    cmp #$FC
    bcs BellDownTo0EBC_at0
    inc a:OBJ_WORK_D,x
    inc a:OBJ_WORK_D,x
    inc a:OBJ_WORK_D,x
    inc a:OBJ_WORK_D,x
    lda a:OBJ_WORK_D,x
    tst #$01,a:OBJ_WORK_O,x
    beq BellDownTo0EBC_at0
    inc a:OBJ_X_LO
    inc a:OBJ_X_LO
    inc a:OBJ_X_LO
    inc a:OBJ_X_LO
    inc a:OBJ_Y_LO
    inc a:OBJ_Y_LO
BellDownTo0EBC_at0:
    rts

; @routine 0EBC:64F StartChainAfter0EBC
; @run 70:BE4F
; @stop BE73
; WHAT IT DOES: Loads, makes the next slot a kind $36, takes its anchor and starts.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
StartChainAfter0EBC:
    jsr VecLoadObjectRecord
    inx
    jsr VecClearObject
    lda #$36
    sta a:OBJ_KIND,x
    dex
    jsr NotePlaceAbovePrevious0EBC
    jsr PlaceByOffsets0EBC
    lda #$4B
    sta z:zTemp10
    lda #$C1
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$10
    sta a:OBJ_WORK_N,x
    rts

; @routine 0EBC:691 PlaceByOffsets0EBC
; @run 70:BE91
; @stop BEB7
; WHAT IT DOES: The place from its anchor (OBJ_WORK_D-G) and offsets (OBJ_WORK_I-J, L-M).
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PlaceByOffsets0EBC:
    lda a:OBJ_WORK_D,x
    adc a:OBJ_WORK_I,x
    sta a:OBJ_Y_LO,x
    lda a:OBJ_WORK_E,x
    adc a:OBJ_WORK_J,x
    sta a:OBJ_Y_HI,x
    lda a:OBJ_WORK_F,x
    clc
    adc a:OBJ_WORK_L,x
    sta a:OBJ_X_LO,x
    lda a:OBJ_WORK_G,x
    adc a:OBJ_WORK_M,x
    sta a:OBJ_X_HI,x
    rts

; @routine 0EBC:6F6 ChainWait0EBC
; @run 70:BEF6
; @stop BF2E
; WHAT IT DOES: Once on screen counts OBJ_WORK_N down, then sets off in state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ChainWait0EBC:
    jsr NotePlaceAbovePrevious0EBC
    jsr PlaceByOffsets0EBC
    lda #$4B
    sta z:zTemp10
    lda #$C1
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_X_HI,x
    bne ChainWait0EBC_at0
    lda a:OBJ_X_LO,x
    cmp #$20
    bcc ChainWait0EBC_at0
    dec a:OBJ_WORK_N,x
    bne ChainWait0EBC_at0
    lda #$03
    sta a:OBJ_STATE,x
    lda #$80
    sta a:OBJ_VX_LO,x
    lda #$00
    sta a:OBJ_VX_HI,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
ChainWait0EBC_at0:
    rts

; @routine 0EBC:72E ChainFall0EBC
; @run 70:BF2E
; @stop BF87
; WHAT IT DOES: Falls on its offsets; back at its anchor goes to state 1.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ChainFall0EBC:
    jsr NotePlaceAbovePrevious0EBC
    lda #$0F
    sta a:OBJ_FRAME,x
    stz z:zTemp00
    lda a:OBJ_VY_HI,x
    bpl ChainFall0EBC_at0
    dec z:zTemp00
ChainFall0EBC_at0:
    lda a:OBJ_VY_LO,x
    clc
    adc a:OBJ_WORK_H,x
    sta a:OBJ_WORK_H,x
    lda a:OBJ_VY_HI,x
    adc a:OBJ_WORK_I,x
    sta a:OBJ_WORK_I,x
    lda z:zTemp00
    adc a:OBJ_WORK_J,x
    sta a:OBJ_WORK_J,x
    jsr VecApplyGravity
    lda a:OBJ_VY_HI,x
    bmi ChainFall0EBC_at1
    lda a:OBJ_WORK_I,x
    bpl ChainFall0EBC_at2
ChainFall0EBC_at1:
    jsr SumXVelocity0EBC
    jmp PlaceByOffsets0EBC
ChainFall0EBC_at2:
    stz a:OBJ_WORK_H,x
    stz a:OBJ_WORK_I,x
    stz a:OBJ_WORK_J,x
    jsr PlaceByOffsets0EBC
    lda #$01
    sta a:OBJ_STATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    jmp StartChainAfter0EBC+$13

; @routine 0EBC:787 ChainSwing0EBC
; @run 70:BF87
; @stop BFC6
; WHAT IT DOES: Swings along its X speed until an end (or hops when button 2 is pressed); then state 4.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ChainSwing0EBC:
    lda z:zPadPressed
    and #$02
    beq ChainSwing0EBC_at0
    jmp ChainEnd0EBC+$1F
ChainSwing0EBC_at0:
    lda a:OBJ_WORK_L,x
    cmp #$18
    beq ChainSwing0EBC_at1
    jsr VecNextRandom
    and #$01
    bne ChainSwing0EBC_at2
    lda a:OBJ_WORK_L,x
    cmp #$FE
    beq ChainSwing0EBC_at1
ChainSwing0EBC_at2:
    jsr SumXVelocity0EBC
    jsr NotePlaceAbovePrevious0EBC
    jsr PlaceByOffsets0EBC
    lda #$6A
    sta z:zTemp10
    lda #$C1
    sta z:zTemp11
    jsr VecStepObjectFrames
    rts
ChainSwing0EBC_at1:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$04
    sta a:OBJ_STATE,x
    rts

; @routine 0EBC:7C6 ChainEnd0EBC
; @run 70:BFC6
; @stop BFFF
; WHAT IT DOES: At the list's end sets off again or hops by the offset's side.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ChainEnd0EBC:
    jsr NotePlaceAbovePrevious0EBC
    jsr PlaceByOffsets0EBC
    lda #$50
    sta z:zTemp10
    lda #$C1
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne ChainEnd0EBC_at0
    lda a:OBJ_WORK_L,x
    bpl ChainEnd0EBC_at1
    jmp ChainWait0EBC+$22
ChainEnd0EBC_at1:
    jmp ChainEnd0EBC+$1F
ChainEnd0EBC_at0:
    rts
