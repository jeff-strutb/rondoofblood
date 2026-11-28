; @routine 0EC0:023 StopAtWall0EC0
; @run 71:D823
; @stop D842
; WHAT IT DOES: Without a floor ahead stops in state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ColumnBumps0ECB = $D8F7 ; press counts by column
ColumnRaised0ECB = $D90F ; column pressed
ColumnTimers0ECB = $D927 ; counts until it rises
ColumnBumpsB0ECB = $D93F ; press counts by column
ColumnRaisedB0ECB = $D957 ; column pressed
ColumnTimersB0ECB = $D96F ; counts until it rises
OnToD409_0ECBTarget = $D409 ; a routine of this overlay
OnToD987_0ECBTarget = $D987 ; a routine of this overlay
DrawColumnCell0ECB = $D595 ; a routine of this overlay
StopAtWall0EC0:
    lda #$0A
    sta z:zProduct1
    lda #$2B
    jsr VecProbeTerrain
    and #$01
    bne StopAtWall0EC0_at0
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$03
    sta a:OBJ_STATE,x
StopAtWall0EC0_at0:
    rts

; @routine 0EC0:042 WalkUntilCount0EC0
; @run 71:D842
; @stop D869
; WHAT IT DOES: Walks while the list plays; after OBJ_WORK_E, ChooseAfterWalk0EC0.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkUntilCount0EC0Speeds = $D869 ; vx by facing
WalkUntilCount0EC0:
    lda #$1A
    sta z:zTemp10
    lda #$D8
    sta z:zTemp11
    jsr VecStepObjectFrames
    dec a:OBJ_WORK_E,x
    beq ChooseAfterWalk0EC0
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:WalkUntilCount0EC0Speeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:WalkUntilCount0EC0Speeds,y
    sta a:OBJ_VX_LO,x
    jsr VecApplyVelocityX
    jmp StopAtWall0EC0

; @routine 0EC0:06D ChooseAfterWalk0EC0
; @run 71:D86D
; @stop D8C0
; WHAT IT DOES: Faces the player and by chance goes to state 6, state 4 or leaps.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ChooseAfterWalk0EC0Choices = $D8D2 ; action by chance
ChooseAfterWalk0EC0:
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    jsr VecNextRandom
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda a:ChooseAfterWalk0EC0Choices,y
    beq ChooseAfterWalk0EC0_at0
    dec a
    beq ChooseAfterWalk0EC0_at1
    bra ChooseAfterWalk0EC0_at2
ChooseAfterWalk0EC0_at0:
    lda #$06
    sta a:OBJ_STATE,x
    rts
ChooseAfterWalk0EC0_at1:
    lda #$04
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
ChooseAfterWalk0EC0_at2:
    lda #$FE
    sta a:OBJ_VY_HI,x
    lda #$00
    sta a:OBJ_VY_LO,x
    lda #$16
    sta a:OBJ_HITBOX_HALF_W,x
    lda #$08
    sta a:OBJ_HITBOX_HALF_H,x
    lda #$61
    sta a:OBJ_FRAME,x
    stz a:OBJ_WORK_K,x
    lda #$07
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x

; @routine 0EC0:0C0 SpeedByFacing0EC0
; @run 71:D8C0
; @stop D8D2
; WHAT IT DOES: Takes the X speed by the facing.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SpeedByFacing0EC0Speeds = $D8E2 ; vx by facing
SpeedByFacing0EC0:
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:SpeedByFacing0EC0Speeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:SpeedByFacing0EC0Speeds,y
    sta a:OBJ_VX_LO,x
    rts

; @routine 0EC0:0E6 ListSpawnThenState4_0EC0
; @run 71:D8E6
; @stop D90E
; WHAT IT DOES: Plays the list at $D90E; at its end starts a kind $41 and goes to state 4.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSpawnThenState4_0EC0:
    lda #$0E
    sta z:zTemp10
    lda #$D9
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne ListSpawnThenState4_0EC0_at0
    jsr VecFindFreeSlotFrom30
    bcc ListSpawnThenState4_0EC0_at1
    lda #$41
    jsr VecStartObjectAtPlace
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_FACING_LEFT,y
ListSpawnThenState4_0EC0_at1:
    lda #$04
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
ListSpawnThenState4_0EC0_at0:
    jmp StopAtWall0EC0

; @routine 0EC0:11B BounceThenSlide0EC0
; @run 71:D91B
; @stop D94A
; WHAT IT DOES: Bounces twice on landing, then SlideToStop0EC0.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BounceThenSlide0EC0Bounces = $D94A ; vy word by bounce
BounceThenSlide0EC0:
    lda a:OBJ_SUBSTATE,x
    bne SlideToStop0EC0
    lda #$0C
    jsr VecStopOnLanding
    bcc BounceThenSlide0EC0_at0
    jsr SpeedByFacing0EC0
    lda a:OBJ_WORK_K,x
    cmp #$02
    bcs BounceThenSlide0EC0_at1
    lda a:OBJ_WORK_K,x
    asl a
    tay
    lda a:BounceThenSlide0EC0Bounces+1,y
    sta a:OBJ_VY_HI,x
    lda a:BounceThenSlide0EC0Bounces,y
    sta a:OBJ_VY_LO,x
    inc a:OBJ_WORK_K,x
BounceThenSlide0EC0_at0:
    rts
BounceThenSlide0EC0_at1:
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 0EC0:14E SlideToStop0EC0
; @run 71:D94E
; @stop D9B0
; WHAT IT DOES: Slows by the facing; stops in state 3 at a wall, at 0 speed or off a ledge.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SlideToStop0EC0Drag = $D9B0 ; vx change by facing
SlideToStop0EC0:
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:OBJ_VX_LO,x
    clc
    adc a:SlideToStop0EC0Drag,y
    sta a:OBJ_VX_LO,x
    lda a:OBJ_VX_HI,x
    adc a:SlideToStop0EC0Drag+1,y
    sta a:OBJ_VX_HI,x
    ora a:OBJ_VX_LO,x
    beq SlideToStop0EC0_at0
    lda #$0C
    jsr VecMoveAndLand
    bcs SlideToStop0EC0_at0
    and #$01
    beq SlideToStop0EC0_at1
    rts
SlideToStop0EC0_at0:
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    lda #$FD
    sta a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$0C
    sta a:OBJ_HITBOX_HALF_W,x
    lda #$10
    sta a:OBJ_HITBOX_HALF_H,x
    lda #$03
    sta a:OBJ_STATE,x
    rts
SlideToStop0EC0_at1:
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda #$03
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 0ECB:400 OnToD409_0ECB
; @run 74:D400
; @stop D403
; WHAT IT DOES: A jump on to the code at $D409.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
OnToD409_0ECB:
    jmp OnToD409_0ECBTarget

; @routine 0ECB:406 OnToD987_0ECB
; @run 74:D406
; @stop D409
; WHAT IT DOES: A jump on to the code at $D987.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
OnToD987_0ECB:
    jmp OnToD987_0ECBTarget

; @routine 0ECB:429 RippleUnderPlayer0ECB
; @run 74:D429
; @stop D477
; WHAT IT DOES: The player standing on the 23 columns bumps the counters of those under it and sinks 2 dots.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RippleUnderPlayer0ECBBumps = $D8F7 ; bump counter by column
RippleUnderPlayer0ECB:
    lda a:RichterColumnHit
    ora a:RichterColumnHit+1
    ora a:RichterColumnHit+2
    beq RippleUnderPlayer0ECB_at0
    lda a:OBJ_Y_LO
    bmi RippleUnderPlayer0ECB_at0
    lda a:OBJ_Y_HI
    ora a:OBJ_Y_HI,x
    ora a:OBJ_X_HI,x
    bne RippleUnderPlayer0ECB_at0
    lda a:OBJ_X_LO
    sec
    sbc a:OBJ_X_LO,x
    clc
    adc #$58
    cmp #$B8
    bcs RippleUnderPlayer0ECB_at0
    lsr a
    lsr a
    lsr a
    tax
    inc a:RippleUnderPlayer0ECBBumps,x
    inc a:OBJ_Y_LO
    inc a:OBJ_Y_LO
    dex
    bmi RippleUnderPlayer0ECB_at1
    inc a:RippleUnderPlayer0ECBBumps,x
RippleUnderPlayer0ECB_at1:
    inx
    inx
    cpx #$17
    bcs RippleUnderPlayer0ECB_at0
    inc a:RippleUnderPlayer0ECBBumps,x
    inx
    cpx #$17
    bcs RippleUnderPlayer0ECB_at0
    inc a:RippleUnderPlayer0ECBBumps,x
RippleUnderPlayer0ECB_at0:
    rts

; @routine 0ECB:477 StepColumns0ECB
; @run 74:D477
; @stop D484
; WHAT IT DOES: ColumnStep0ECB for each of the 23 columns, clearing its bumps.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
StepColumns0ECB:
    clx
StepColumns0ECB_at0:
    jsr ColumnStep0ECB
    stz a:ColumnBumps0ECB,x
    inx
    cpx #$17
    bne StepColumns0ECB_at0
    rts

; @routine 0ECB:484 ColumnStep0ECB
; @run 74:D484
; @stop D4AB
; WHAT IT DOES: Column X: drawn pressed when first bumped, and again 8 counts after the bumps stop.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
ColumnStep0ECB:
    lda a:ColumnRaised0ECB,x
    bne ColumnStep0ECB_at0
    lda a:ColumnBumps0ECB,x
    beq ColumnStep0ECB_at1
    jsr ColumnUp0ECB
    lda #$08
    sta a:ColumnTimers0ECB,x
    inc a:ColumnRaised0ECB,x
ColumnStep0ECB_at1:
    rts
ColumnStep0ECB_at0:
    lda a:ColumnBumps0ECB,x
    bne ColumnStep0ECB_at2
    dec a:ColumnTimers0ECB,x
    bne ColumnStep0ECB_at2
    jsr ColumnDown0ECB
    stz a:ColumnRaised0ECB,x
ColumnStep0ECB_at2:
    rts

; @routine 0ECB:4AB ColumnDown0ECB
; @run 74:D4AB
; @stop D4C1
; WHAT IT DOES: Column X's cell with the word of the table at $D5C8.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
ColumnDown0ECBCells = $D5C8 ; cell word by column
ColumnDown0ECB:
    jsr ColumnPoint0ECB
    jsr ScreenTileAddress0ECB
    txa
    asl a
    tay
    lda a:ColumnDown0ECBCells,y
    sta z:zTemp00
    lda a:ColumnDown0ECBCells+1,y
    sta z:zTemp01
    jmp DrawColumnCell0ECB

; @routine 0ECB:4C1 ColumnUp0ECB
; @run 74:D4C1
; @stop D4D7
; WHAT IT DOES: Column X's cell with the word of the table at $D5F6.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
ColumnUp0ECBCells = $D5F6 ; cell word by column
ColumnUp0ECB:
    jsr ColumnPoint0ECB
    jsr ScreenTileAddress0ECB
    txa
    asl a
    tay
    lda a:ColumnUp0ECBCells,y
    sta z:zTemp00
    lda a:ColumnUp0ECBCells+1,y
    sta z:zTemp01
    jmp DrawColumnCell0ECB

; @routine 0ECB:4D7 ColumnPoint0ECB
; @run 74:D4D7
; @stop D4FC
; WHAT IT DOES: Column X's screen point from the object's place.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
ColumnPoint0ECBOffsets = $D4FC ; x lo, x hi, y lo, y hi by column
ColumnPoint0ECB:
    ldy z:zRichterObject
    lda a:OBJ_X_LO,y
    clc
    adc a:ColumnPoint0ECBOffsets,x
    sta z:zTemp00
    lda a:OBJ_X_HI,y
    adc a:ColumnPoint0ECBOffsets+$17,x
    sta z:zTemp01
    lda a:OBJ_Y_LO,y
    clc
    adc a:ColumnPoint0ECBOffsets+$2E,x
    sta z:zTemp02
    lda a:OBJ_Y_HI,y
    adc a:ColumnPoint0ECBOffsets+$45,x
    sta z:zTemp03
    rts

; @routine 0ECB:6DA RippleUnderPlayerB0ECB
; @run 74:D6DA
; @stop D728
; WHAT IT DOES: The player standing on the 20 columns bumps the counters of those under it and sinks 2 dots.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RippleUnderPlayerB0ECBBumps = $D93F ; bump counter by column
RippleUnderPlayerB0ECB:
    lda a:RichterColumnHit
    ora a:RichterColumnHit+1
    ora a:RichterColumnHit+2
    beq RippleUnderPlayerB0ECB_at0
    lda a:OBJ_Y_LO
    bmi RippleUnderPlayerB0ECB_at0
    lda a:OBJ_Y_HI
    ora a:OBJ_Y_HI,x
    ora a:OBJ_X_HI,x
    bne RippleUnderPlayerB0ECB_at0
    lda a:OBJ_X_LO
    sec
    sbc a:OBJ_X_LO,x
    clc
    adc #$4C
    cmp #$98
    bcs RippleUnderPlayerB0ECB_at0
    lsr a
    lsr a
    lsr a
    tax
    inc a:RippleUnderPlayerB0ECBBumps,x
    inc a:OBJ_Y_LO
    inc a:OBJ_Y_LO
    dex
    bmi RippleUnderPlayerB0ECB_at1
    inc a:RippleUnderPlayerB0ECBBumps,x
RippleUnderPlayerB0ECB_at1:
    inx
    inx
    cpx #$14
    bcs RippleUnderPlayerB0ECB_at0
    inc a:RippleUnderPlayerB0ECBBumps,x
    inx
    cpx #$14
    bcs RippleUnderPlayerB0ECB_at0
    inc a:RippleUnderPlayerB0ECBBumps,x
RippleUnderPlayerB0ECB_at0:
    rts

; @routine 0ECB:728 StepColumnsB0ECB
; @run 74:D728
; @stop D735
; WHAT IT DOES: ColumnStepB0ECB for each of the 20 columns, clearing its bumps.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
StepColumnsB0ECB:
    clx
StepColumnsB0ECB_at0:
    jsr ColumnStepB0ECB
    stz a:ColumnBumpsB0ECB,x
    inx
    cpx #$14
    bne StepColumnsB0ECB_at0
    rts

; @routine 0ECB:735 ColumnStepB0ECB
; @run 74:D735
; @stop D75C
; WHAT IT DOES: Column X: drawn pressed when first bumped, and again 8 counts after the bumps stop.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
ColumnStepB0ECB:
    lda a:ColumnRaisedB0ECB,x
    bne ColumnStepB0ECB_at0
    lda a:ColumnBumpsB0ECB,x
    beq ColumnStepB0ECB_at1
    jsr ColumnUpB0ECB
    lda #$08
    sta a:ColumnTimersB0ECB,x
    inc a:ColumnRaisedB0ECB,x
ColumnStepB0ECB_at1:
    rts
ColumnStepB0ECB_at0:
    lda a:ColumnBumpsB0ECB,x
    bne ColumnStepB0ECB_at2
    dec a:ColumnTimersB0ECB,x
    bne ColumnStepB0ECB_at2
    jsr ColumnDownB0ECB
    stz a:ColumnRaisedB0ECB,x
ColumnStepB0ECB_at2:
    rts

; @routine 0ECB:75C ColumnDownB0ECB
; @run 74:D75C
; @stop D772
; WHAT IT DOES: Column X's cell with the word of the table at $D7FD.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
ColumnDownB0ECBCells = $D7FD ; cell word by column
ColumnDownB0ECB:
    jsr ColumnPointB0ECB
    jsr ScreenTileAddress0ECB
    txa
    asl a
    tay
    lda a:ColumnDownB0ECBCells,y
    sta z:zTemp00
    lda a:ColumnDownB0ECBCells+1,y
    sta z:zTemp01
    jmp DrawColumnCell0ECB

; @routine 0ECB:772 ColumnUpB0ECB
; @run 74:D772
; @stop D788
; WHAT IT DOES: Column X's cell with the word of the table at $D825.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
ColumnUpB0ECBCells = $D825 ; cell word by column
ColumnUpB0ECB:
    jsr ColumnPointB0ECB
    jsr ScreenTileAddress0ECB
    txa
    asl a
    tay
    lda a:ColumnUpB0ECBCells,y
    sta z:zTemp00
    lda a:ColumnUpB0ECBCells+1,y
    sta z:zTemp01
    jmp DrawColumnCell0ECB

; @routine 0ECB:788 ColumnPointB0ECB
; @run 74:D788
; @stop D7AD
; WHAT IT DOES: Column X's screen point from the object's place.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
ColumnPointB0ECBOffsets = $D7AD ; x lo, x hi, y lo, y hi by column
ColumnPointB0ECB:
    ldy z:zRichterObject
    lda a:OBJ_X_LO,y
    clc
    adc a:ColumnPointB0ECBOffsets,x
    sta z:zTemp00
    lda a:OBJ_X_HI,y
    adc a:ColumnPointB0ECBOffsets+$14,x
    sta z:zTemp01
    lda a:OBJ_Y_LO,y
    clc
    adc a:ColumnPointB0ECBOffsets+$28,x
    sta z:zTemp02
    lda a:OBJ_Y_HI,y
    adc a:ColumnPointB0ECBOffsets+$3C,x
    sta z:zTemp03
    rts

; @routine 0F6B:6D4 SevenFromFrame2_0F6B
; @run 70:B6D4
; @stop B70A
; WHAT IT DOES: After 128 counts at frame 2: sound $19 and seven kind $B1 pieces in slots $11-$17.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SevenFromFrame2_0F6B:
    jsr ListThenScatter0F6B
    inc a:OBJ_WORK_E,x
    lda a:OBJ_WORK_E,x
    bpl SevenFromFrame2_0F6B_at0
    lda a:OBJ_FRAME,x
    cmp #$02
    bne SevenFromFrame2_0F6B_at0
    lda #$19
    jsr VecSoundCommand
    stz z:zTemp00
    ldy #$11
SevenFromFrame2_0F6B_at1:
    jsr VecClearObjectInY
    lda #$B1
    jsr VecStartObjectAtPlace
    lda z:zTemp00
    sta a:OBJ_START_ARG,y
    inc z:zTemp00
    iny
    cpy #$18
    bne SevenFromFrame2_0F6B_at1
    stz a:OBJ_FRAME,x
    inc a:OBJ_SUBSTATE,x
SevenFromFrame2_0F6B_at0:
    rts

; @routine 10CC:29C SideOfLevelEnds10CC
; @run 70:BA9C
; @stop BAF9
; WHAT IT DOES: OBJ_WORK_O the half and OBJ_WORK_N how near the object is to the level ends at screens 4 and 5.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SideOfLevelEnds10CC:
    lda a:OBJ_X_LO,x
    clc
    adc a:ScrollXLo
    sta z:zTemp00
    lda a:OBJ_X_HI,x
    adc a:ScrollXHiScreen
    sta z:zTemp01
    cmp #$05
    bcs SideOfLevelEnds10CC_at0
    cmp #$04
    bcc SideOfLevelEnds10CC_at1
    lda z:zTemp00
    bmi SideOfLevelEnds10CC_at2
    stz a:OBJ_WORK_O,x
    lda z:zTemp00
    cmp #$20
    bcs SideOfLevelEnds10CC_at3
    bra SideOfLevelEnds10CC_at4
SideOfLevelEnds10CC_at1:
    stz a:OBJ_WORK_O,x
    lda z:zTemp00
    cmp #$E0
    bcc SideOfLevelEnds10CC_at5
    bra SideOfLevelEnds10CC_at4
SideOfLevelEnds10CC_at2:
    lda #$01
    sta a:OBJ_WORK_O,x
    lda z:zTemp00
    cmp #$E0
    bcc SideOfLevelEnds10CC_at3
    bra SideOfLevelEnds10CC_at4
SideOfLevelEnds10CC_at0:
    lda #$01
    sta a:OBJ_WORK_O,x
    lda z:zTemp00
    cmp #$20
    bcs SideOfLevelEnds10CC_at5
    bra SideOfLevelEnds10CC_at4
SideOfLevelEnds10CC_at3:
    stz a:OBJ_WORK_N,x
    rts
SideOfLevelEnds10CC_at4:
    lda #$01
    sta a:OBJ_WORK_N,x
    rts
SideOfLevelEnds10CC_at5:
    lda #$02
    sta a:OBJ_WORK_N,x
    rts

; @routine 10CC:35F TurnHop10CC
; @run 70:BB5F
; @stop BB87
; WHAT IT DOES: Halves OBJ_WORK_F and hops by the facing.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
TurnHop10CCSpeeds = $BB87 ; vx by facing
TurnHop10CC:
    lsr a:OBJ_WORK_F,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:TurnHop10CCSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:TurnHop10CCSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda #$FE
    sta a:OBJ_VY_HI,x
    lda #$40
    sta a:OBJ_VY_LO,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 10CC:38F LandUnlessPast10CC
; @run 70:BB8F
; @stop BBBD
; WHAT IT DOES: Past the level's end substate 4; else lands playing its list, then substate 1.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LandUnlessPast10CC:
    jsr SideOfLevelEnds10CC
    lda a:OBJ_WORK_N,x
    cmp #$02
    bne LandUnlessPast10CC_at0
    lda #$04
    sta a:OBJ_SUBSTATE,x
    rts
LandUnlessPast10CC_at0:
    lda #$BD
    sta z:zTemp10
    lda #$BB
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda #$04
    jsr VecStopOnLanding
    bcc LandUnlessPast10CC_at1
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$01
    sta a:OBJ_SUBSTATE,x
LandUnlessPast10CC_at1:
    rts

; @routine 13ED:0CB ResetKernelWords13ED
; @run 6B:80CB
; @stop 80E8
; WHAT IT DOES: With $35 set: clears the random words and counters and sets $7E-$7F to $C64B.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
ResetKernelWords13ED:
    lda z:zGameRunning
    beq ResetKernelWords13ED_at0
    stz z:zRandom0
    stz z:zRandom1
    stz z:zRandom2
    stz z:zRandom3
    stz z:zWaveCounter
    stz z:zFrameTick
    stz z:zDemoPadLast
    stz z:zDemoPadFrames
    lda #$4B
    sta z:zScriptPtr
    lda #$C6
    sta z:zScriptPtrHi
ResetKernelWords13ED_at0:
    rts

; @routine 13FB:3DA LimitThenSink13FB
; @run 70:B3DA
; @stop B3FF
; WHAT IT DOES: Holds the scroll limit; after OBJ_WORK_E sets raster effect $0B and sinks.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LimitThenSink13FB:
    lda #$03
    sta a:ScrollXMaxHi
    lda #$80
    sta a:ScrollXMaxLo
    dec a:OBJ_WORK_E,x
    bne LimitThenSink13FB_at0
    lda #$0B
    sta z:zRasterEffect
    lda #$BF
    sta z:zRasterArg
    lda #$01
    sta a:OBJ_VY_HI,x
    lda #$00
    sta a:OBJ_VY_LO,x
    inc a:OBJ_SUBSTATE,x
LimitThenSink13FB_at0:
    rts

; @routine 13FB:57D BySubstate13FB
; @run 70:B57D
; @stop B592
; WHAT IT DOES: The substate's handler.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BySubstate13FBHandlers = $B592 ; handler by substate
BySubstate13FB:
    stz a:OBJ_WORK_L,x
    lda a:OBJ_SUBSTATE,x
    asl a
    tay
    lda a:BySubstate13FBHandlers,y
    sta z:zTemp00
    lda a:BySubstate13FBHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 13FC:793 HideThenWait13FC
; @run 70:BF93
; @stop BFA5
; WHAT IT DOES: Hit box off, OBJ_WORK_I 192, substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HideThenWait13FC:
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$C0
    sta a:OBJ_WORK_I,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 13FD:458 TimedCry13FD
; @run 71:C458
; @stop C49A
; WHAT IT DOES: Once loaded takes a random delay; as it runs out a script and sound $4F; every frame a list on channel 4 by the scroll.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
TimedCry13FD:
    lda a:OBJ_STATE,x
    bne TimedCry13FD_at0
    jmp VecLoadObjectRecord
TimedCry13FD_at0:
    dec a
    bne TimedCry13FD_at1
    inc a:OBJ_STATE,x
    lda z:zCharacter
    beq TimedCry13FD_at2
TimedCry13FD_at4:
    jsr VecNextRandom
TimedCry13FD_at2:
    ora #$C0
    sta a:OBJ_WORK_D,x
    rts
TimedCry13FD_at1:
    lda z:zField83
    bne TimedCry13FD_at3
    dec a:OBJ_WORK_D,x
    bne TimedCry13FD_at3
    phx
    ldx #$05
    lda #$89
    jsr VecStartScriptSlotKind1
    plx
    lda #$4F
    jsr VecSoundCommand
    bsr TimedCry13FD_at4
TimedCry13FD_at3:
    lda a:ScrollXLo
    lsr a
    and #$07
    phx
    ldx #$04
    jsr VecStartListChannelKind3
    plx
    rts

; @routine 16CB:7A3 ThenLaunch16CB
; @run 70:B7A3
; @stop B7C3
; WHAT IT DOES: Runs $B82E; after OBJ_WORK_D launches and steps the state.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ThenLaunch16CB:
    jsr DripAbove16CC
    dec a:OBJ_WORK_D,x
    bne ThenLaunch16CB_at0
    lda #$02
    sta a:OBJ_VX_HI,x
    lda #$00
    sta a:OBJ_VX_LO,x
    lda #$FD
    sta a:OBJ_VY_HI,x
    lda #$C0
    sta a:OBJ_VY_LO,x
    inc a:OBJ_STATE,x
ThenLaunch16CB_at0:
    rts

; @routine 18DB:3E8 RestartWithSlot18Step7_18DB
; @run 70:B3E8
; @stop B3F9
; WHAT IT DOES: At step 7 of slot $18's list restarts.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RestartWithSlot18Step7_18DB:
    lda a:OBJ_ANIM_STEP+24
    beq RestartWithSlot18Step7_18DB_at0
    cmp #$07
    beq RestartWithSlot18Step7_18DB_at1
RestartWithSlot18Step7_18DB_at0:
    rts
RestartWithSlot18Step7_18DB_at1:
    stz a:OBJ_FRAME,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 18DC:0DF CountRoundsThenState6_18DC
; @run 70:B8DF
; @stop B900
; WHAT IT DOES: Three rounds of substate 2, then state 6.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CountRoundsThenState6_18DC:
    dec a:OBJ_WORK_E,x
    bne CountRoundsThenState6_18DC_at0
    inc a:OBJ_WORK_I,x
    lda a:OBJ_WORK_I,x
    cmp #$03
    bcs CountRoundsThenState6_18DC_at1
    lda #$02
    sta a:OBJ_SUBSTATE,x
CountRoundsThenState6_18DC_at0:
    rts
CountRoundsThenState6_18DC_at1:
    stz a:OBJ_WORK_J,x
    lda #$06
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 18DC:190 CountThenState6_18DC
; @run 70:B990
; @stop B9A1
; WHAT IT DOES: After OBJ_WORK_E state 6.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenState6_18DC:
    dec a:OBJ_WORK_E,x
    bne CountThenState6_18DC_at0
    stz a:OBJ_WORK_J,x
    lda #$06
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
CountThenState6_18DC_at0:
    rts

; @routine 18DC:20B CountThenHold18DC
; @run 70:BA0B
; @stop BA1C
; WHAT IT DOES: After OBJ_WORK_E: no frame, 32 counts, substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenHold18DC:
    dec a:OBJ_WORK_E,x
    bne CountThenHold18DC_at0
    stz a:OBJ_FRAME,x
    lda #$20
    sta a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
CountThenHold18DC_at0:
    rts
