; asm/rondo/object/calls_b45.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc, batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export StopAtWall0EC0, WalkUntilCount0EC0, ChooseAfterWalk0EC0, SpeedByFacing0EC0, ListSpawnThenState4_0EC0, BounceThenSlide0EC0
.export SlideToStop0EC0, OnToD409_0ECB, OnToD987_0ECB, RippleUnderPlayer0ECB, StepColumns0ECB, ColumnStep0ECB
.export ColumnDown0ECB, ColumnUp0ECB, ColumnPoint0ECB, RippleUnderPlayerB0ECB, StepColumnsB0ECB, ColumnStepB0ECB
.export ColumnDownB0ECB, ColumnUpB0ECB, ColumnPointB0ECB, SevenFromFrame2_0F6B, SideOfLevelEnds10CC, TurnHop10CC
.export LandUnlessPast10CC, ResetKernelWords13ED, LimitThenSink13FB, BySubstate13FB, HideThenWait13FC, TimedCry13FD
.export ThenLaunch16CB, RestartWithSlot18Step7_18DB, CountRoundsThenState6_18DC, CountThenState6_18DC, CountThenHold18DC

.segment "CODE"
.a8
.i8

; @original StopAtWall0EC0 71:D823
; WHAT IT DOES: Without a floor ahead stops in state 3.
; HOW: The calls in turn.
; PORT: the slot's words are native 16-bit words (OBJ_VX/VY/X/Y, zTemp pairs), the slot doubled in Y or X; routines of other files by CALL and JUMP.
; Entry: X object, Y and C (they reach the terrain probe). Exit: no caller reads a register after it.
StopAtWall0EC0:
.a8
.i8
    lda #$0A
    sta <zProduct1
    lda #$2B
    CALL VecProbeTerrain
    and #$01
    bne @at0
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original WalkUntilCount0EC0 71:D842
; WHAT IT DOES: Walks while the list plays; after OBJ_WORK_E, ChooseAfterWalk0EC0.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: zTemp10, OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes WalkUntilCount0EC0Speeds 71:D869 4
; @disc load stage 9
; @disc bytes List_0EC0_D81A 71:D81A 9
WalkUntilCount0EC0:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_0EC0_D81A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    beq ChooseAfterWalk0EC0
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda WalkUntilCount0EC0Speeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    CALL VecApplyVelocityX
    jmp StopAtWall0EC0

; @original ChooseAfterWalk0EC0 71:D86D
; WHAT IT DOES: Faces the player and by chance goes to state 6, state 4 or leaps.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes ChooseAfterWalk0EC0Choices 71:D8D2 16
ChooseAfterWalk0EC0:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
.a8
    CALL VecNextRandom
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda ChooseAfterWalk0EC0Choices,y
    beq @at0
    dec a
    beq @at1
    bra @at2
@at0:
    lda #$06
    sta OBJ_STATE,x
    rts
@at1:
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at2:
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FE00
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$16
    sta OBJ_HITBOX_HALF_W,x
    lda #$08
    sta OBJ_HITBOX_HALF_H,x
    lda #$61
    sta OBJ_FRAME,x
    stz OBJ_WORK_K,x
    lda #$07
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x

; @original SpeedByFacing0EC0 71:D8C0
; WHAT IT DOES: Takes the X speed by the facing.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes SpeedByFacing0EC0Speeds 71:D8E2 4
SpeedByFacing0EC0:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda SpeedByFacing0EC0Speeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    rts

; @original ListSpawnThenState4_0EC0 71:D8E6
; WHAT IT DOES: Plays the list at $D90E; at its end starts a kind $41 and goes to state 4.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y (it reaches the terrain probe). Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes List_0EC0_D90E 71:D90E 13
ListSpawnThenState4_0EC0:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List_0EC0_D90E)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$41
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at1:
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    jmp StopAtWall0EC0

; @original BounceThenSlide0EC0 71:D91B
; WHAT IT DOES: Bounces twice on landing, then SlideToStop0EC0.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y (the landing probe column). Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes BounceThenSlide0EC0Bounces 71:D94A 4
BounceThenSlide0EC0:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne SlideToStop0EC0
    lda #$0C
    CALL VecStopOnLanding
    bcc @at0
    jsr SpeedByFacing0EC0
    lda OBJ_WORK_K,x
    cmp #$02
    bcs @at1
    lda OBJ_WORK_K,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda BounceThenSlide0EC0Bounces,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    inc OBJ_WORK_K,x
@at0:
    rts
@at1:
    inc OBJ_SUBSTATE,x
    rts

; @original SlideToStop0EC0 71:D94E
; WHAT IT DOES: Slows by the facing; stops in state 3 at a wall, at 0 speed or off a ledge.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes SlideToStop0EC0Drag 71:D9B0 4
SlideToStop0EC0:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    clc
    lda OBJ_VX,x
    adc SlideToStop0EC0Drag,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    beq @at0
    lda #$0C
    CALL VecMoveAndLand
    bcs @at0
    and #$01
    beq @at1
    rts
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    lda #$FD00
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$0C
    sta OBJ_HITBOX_HALF_W,x
    lda #$10
    sta OBJ_HITBOX_HALF_H,x
    lda #$03
    sta OBJ_STATE,x
    rts
@at1:
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original OnToD409_0ECB 74:D400
; WHAT IT DOES: A jump on to the code at $D409.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry and exit: the target's.
OnToD409_0ECB:
.a8
.i8
    JUMP RunRipple0ECB

; @original OnToD987_0ECB 74:D406
; WHAT IT DOES: A jump on to the code at $D987.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry and exit: the target's.
OnToD987_0ECB:
.a8
.i8
    JUMP ShowMessage0ECC

; @original RippleUnderPlayer0ECB 74:D429
; WHAT IT DOES: The player standing on the 23 columns bumps the counters of those under it and sinks 2 dots.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y).
; Entry: X object. Exit: no caller reads a register after it.
RippleUnderPlayer0ECB:
.a8
.i8
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    beq @at0
    lda OBJ_Y+0
    bmi @at0
    txa
    asl a
    tay
    lda OBJ_Y+1
    ora OBJ_Y+1,y
    ora OBJ_X+1,y
    bne @at0
    lda OBJ_X+0
    sec
    sbc OBJ_X,y
    clc
    adc #$58
    cmp #$B8
    bcs @at0
    lsr a
    lsr a
    lsr a
    tax
    inc ColumnBumps0ECB,x
    inc OBJ_Y+0
    inc OBJ_Y+0
    dex
    bmi @at1
    inc ColumnBumps0ECB,x
@at1:
    inx
    inx
    cpx #$17
    bcs @at0
    inc ColumnBumps0ECB,x
    inx
    cpx #$17
    bcs @at0
    inc ColumnBumps0ECB,x
@at0:
    rts

; @original StepColumns0ECB 74:D477
; WHAT IT DOES: ColumnStep0ECB for each of the 23 columns, clearing its bumps.
; HOW: The calls in turn.
; PORT: HuC6280-only instructions from huc.inc.
; Entry: nothing. Exit: no caller reads a register after it.
StepColumns0ECB:
.a8
.i8
    CLX_KEEP
@at0:
    jsr ColumnStep0ECB
    stz ColumnBumps0ECB,x
    inx
    cpx #$17
    bne @at0
    rts

; @original ColumnStep0ECB 74:D484
; WHAT IT DOES: Column X: drawn pressed when first bumped, and again 8 counts after the bumps stop.
; HOW: The calls in turn.
; Entry: X the column. Exit: X kept; no caller reads more.
ColumnStep0ECB:
.a8
.i8
    lda ColumnRaised0ECB,x
    bne @at0
    lda ColumnBumps0ECB,x
    beq @at1
    jsr ColumnUp0ECB
    lda #$08
    sta ColumnTimers0ECB,x
    inc ColumnRaised0ECB,x
@at1:
    rts
@at0:
    lda ColumnBumps0ECB,x
    bne @at2
    dec ColumnTimers0ECB,x
    bne @at2
    jsr ColumnDown0ECB
    stz ColumnRaised0ECB,x
@at2:
    rts

; @original ColumnDown0ECB 74:D4AB
; WHAT IT DOES: Column X's cell with the word of the table at $D5C8.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the column. Exit: X kept; no caller reads more.
; @disc load stage 9
; @disc ptrs ColumnDown0ECBCells 74:D5C8 23
; @disc bytes ColumnDown0ECBCellsData 74:D624 71
ColumnDown0ECB:
.a8
.i8
    jsr ColumnPoint0ECB
    CALL ScreenTileAddress0ECB
    txa
    asl a
    tay
    rep #$20
.a16
    lda ColumnDown0ECBCells,y
    sta <zTemp00
    sep #$20
.a8
    JUMP DrawColumnCell0ECB

; @original ColumnUp0ECB 74:D4C1
; WHAT IT DOES: Column X's cell with the word of the table at $D5F6.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the column. Exit: X kept; no caller reads more.
; @disc load stage 9
; @disc ptrs ColumnUp0ECBCells 74:D5F6 23
; @disc bytes ColumnUp0ECBCellsData 74:D66C 77
ColumnUp0ECB:
.a8
.i8
    jsr ColumnPoint0ECB
    CALL ScreenTileAddress0ECB
    txa
    asl a
    tay
    rep #$20
.a16
    lda ColumnUp0ECBCells,y
    sta <zTemp00
    sep #$20
.a8
    JUMP DrawColumnCell0ECB

; @original ColumnPoint0ECB 74:D4D7
; WHAT IT DOES: Column X's screen point from the object's place.
; HOW: The calls in turn.
; PORT: the words of the slot in Y through the Y* macros (X borrowed); the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the column. Exit: X kept; no caller reads more.
; @disc load stage 9
; @disc bytes ColumnPoint0ECBOffsets 74:D4FC 92
ColumnPoint0ECB:
.a8
.i8
    lda <zRichterObject
    asl a
    tay
    lda ColumnPoint0ECBOffsets+$17,x
    xba
    lda ColumnPoint0ECBOffsets,x
    rep #$20
.a16
    clc
    adc OBJ_X,y
    sta <zTemp00
    sep #$20
.a8
    lda ColumnPoint0ECBOffsets+$45,x
    xba
    lda ColumnPoint0ECBOffsets+$2E,x
    rep #$20
.a16
    clc
    adc OBJ_Y,y
    sta <zTemp02
    sep #$20
.a8
    rts

; @original RippleUnderPlayerB0ECB 74:D6DA
; WHAT IT DOES: The player standing on the 20 columns bumps the counters of those under it and sinks 2 dots.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y).
; Entry: X object. Exit: no caller reads a register after it.
RippleUnderPlayerB0ECB:
.a8
.i8
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    beq @at0
    lda OBJ_Y+0
    bmi @at0
    txa
    asl a
    tay
    lda OBJ_Y+1
    ora OBJ_Y+1,y
    ora OBJ_X+1,y
    bne @at0
    lda OBJ_X+0
    sec
    sbc OBJ_X,y
    clc
    adc #$4C
    cmp #$98
    bcs @at0
    lsr a
    lsr a
    lsr a
    tax
    inc ColumnBumpsB0ECB,x
    inc OBJ_Y+0
    inc OBJ_Y+0
    dex
    bmi @at1
    inc ColumnBumpsB0ECB,x
@at1:
    inx
    inx
    cpx #$14
    bcs @at0
    inc ColumnBumpsB0ECB,x
    inx
    cpx #$14
    bcs @at0
    inc ColumnBumpsB0ECB,x
@at0:
    rts

; @original StepColumnsB0ECB 74:D728
; WHAT IT DOES: ColumnStepB0ECB for each of the 20 columns, clearing its bumps.
; HOW: The calls in turn.
; PORT: HuC6280-only instructions from huc.inc.
; Entry: nothing. Exit: no caller reads a register after it.
StepColumnsB0ECB:
.a8
.i8
    CLX_KEEP
@at0:
    jsr ColumnStepB0ECB
    stz ColumnBumpsB0ECB,x
    inx
    cpx #$14
    bne @at0
    rts

; @original ColumnStepB0ECB 74:D735
; WHAT IT DOES: Column X: drawn pressed when first bumped, and again 8 counts after the bumps stop.
; HOW: The calls in turn.
; Entry: X the column. Exit: X kept; no caller reads more.
ColumnStepB0ECB:
.a8
.i8
    lda ColumnRaisedB0ECB,x
    bne @at0
    lda ColumnBumpsB0ECB,x
    beq @at1
    jsr ColumnUpB0ECB
    lda #$08
    sta ColumnTimersB0ECB,x
    inc ColumnRaisedB0ECB,x
@at1:
    rts
@at0:
    lda ColumnBumpsB0ECB,x
    bne @at2
    dec ColumnTimersB0ECB,x
    bne @at2
    jsr ColumnDownB0ECB
    stz ColumnRaisedB0ECB,x
@at2:
    rts

; @original ColumnDownB0ECB 74:D75C
; WHAT IT DOES: Column X's cell with the word of the table at $D7FD.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the column. Exit: X kept; no caller reads more.
; @disc load stage 9
; @disc ptrs ColumnDownB0ECBCells 74:D7FD 20
; @disc bytes ColumnDownB0ECBCellsData 74:D84D 81
ColumnDownB0ECB:
.a8
.i8
    jsr ColumnPointB0ECB
    CALL ScreenTileAddress0ECB
    txa
    asl a
    tay
    rep #$20
.a16
    lda ColumnDownB0ECBCells,y
    sta <zTemp00
    sep #$20
.a8
    JUMP DrawColumnCell0ECB

; @original ColumnUpB0ECB 74:D772
; WHAT IT DOES: Column X's cell with the word of the table at $D825.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the column. Exit: X kept; no caller reads more.
; @disc load stage 9
; @disc ptrs ColumnUpB0ECBCells 74:D825 20
; @disc bytes ColumnUpB0ECBCellsData 74:D89F 87
ColumnUpB0ECB:
.a8
.i8
    jsr ColumnPointB0ECB
    CALL ScreenTileAddress0ECB
    txa
    asl a
    tay
    rep #$20
.a16
    lda ColumnUpB0ECBCells,y
    sta <zTemp00
    sep #$20
.a8
    JUMP DrawColumnCell0ECB

; @original ColumnPointB0ECB 74:D788
; WHAT IT DOES: Column X's screen point from the object's place.
; HOW: The calls in turn.
; PORT: the words of the slot in Y through the Y* macros (X borrowed); the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: OBJ_X, zTemp00, OBJ_Y, zTemp02 as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X the column. Exit: X kept; no caller reads more.
; @disc load stage 9
; @disc bytes ColumnPointB0ECBOffsets 74:D7AD 80
ColumnPointB0ECB:
.a8
.i8
    lda <zRichterObject
    asl a
    tay
    lda ColumnPointB0ECBOffsets+$14,x
    xba
    lda ColumnPointB0ECBOffsets,x
    rep #$20
.a16
    clc
    adc OBJ_X,y
    sta <zTemp00
    sep #$20
.a8
    lda ColumnPointB0ECBOffsets+$3C,x
    xba
    lda ColumnPointB0ECBOffsets+$28,x
    rep #$20
.a16
    clc
    adc OBJ_Y,y
    sta <zTemp02
    sep #$20
.a8
    rts

; @original SevenFromFrame2_0F6B 70:B6D4
; WHAT IT DOES: After 128 counts at frame 2: sound $19 and seven kind $B1 pieces in slots $11-$17.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
SevenFromFrame2_0F6B:
.a8
.i8
    CALL ListThenScatter0F6B
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    bpl @at0
    lda OBJ_FRAME,x
    cmp #$02
    bne @at0
    lda #$19
    CALL VecSoundCommand
    stz <zTemp00
    ldy #$11
@at1:
    CALL VecClearObjectInY
    lda #$B1
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    inc <zTemp00
    iny
    cpy #$18
    bne @at1
    stz OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SideOfLevelEnds10CC 70:BA9C
; WHAT IT DOES: OBJ_WORK_O the half and OBJ_WORK_N how near the object is to the level ends at screens 4 and 5.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y).
; 16-bit: OBJ_X, zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X object. Exit: no caller reads a register after it.
SideOfLevelEnds10CC:
.a8
.i8
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
.a16
    clc
    adc OBJ_X,y
    sta <zTemp00
    sep #$20
.a8
    xba
    cmp #$05
    bcs @at0
    cmp #$04
    bcc @at1
    lda <zTemp00
    bmi @at2
    stz OBJ_WORK_O,x
    lda <zTemp00
    cmp #$20
    bcs @at3
    bra @at4
@at1:
    stz OBJ_WORK_O,x
    lda <zTemp00
    cmp #$E0
    bcc @at5
    bra @at4
@at2:
    lda #$01
    sta OBJ_WORK_O,x
    lda <zTemp00
    cmp #$E0
    bcc @at3
    bra @at4
@at0:
    lda #$01
    sta OBJ_WORK_O,x
    lda <zTemp00
    cmp #$20
    bcs @at5
    bra @at4
@at3:
    stz OBJ_WORK_N,x
    rts
@at4:
    lda #$01
    sta OBJ_WORK_N,x
    rts
@at5:
    lda #$02
    sta OBJ_WORK_N,x
    rts

; @original TurnHop10CC 70:BB5F
; WHAT IT DOES: Halves OBJ_WORK_F and hops by the facing.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes TurnHop10CCSpeeds 70:BB87 4
TurnHop10CC:
.a8
.i8
    lsr OBJ_WORK_F,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda TurnHop10CCSpeeds,y
    sta OBJ_VX,x
    lda #$FE40
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    inc OBJ_SUBSTATE,x
    rts

; @original LandUnlessPast10CC 70:BB8F
; WHAT IT DOES: Past the level's end substate 4; else lands playing its list, then substate 1.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object, Y (it reaches the landing probe). Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes List_10CC_BBBD 70:BBBD 13
LandUnlessPast10CC:
.a8
.i8
    jsr SideOfLevelEnds10CC
    lda OBJ_WORK_N,x
    cmp #$02
    bne @at0
    lda #$04
    sta OBJ_SUBSTATE,x
    rts
@at0:
    rep #$20
.a16
    lda #.loword(List_10CC_BBBD)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda #$04
    CALL VecStopOnLanding
    bcc @at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_SUBSTATE,x
@at1:
    rts

; @original ResetKernelWords13ED 6B:80CB
; WHAT IT DOES: With $35 set: clears the random words and counters and sets $7E-$7F to $C64B.
; HOW: The calls in turn.
; 16-bit: zScriptPtr as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: nothing. Exit: no caller reads a register after it.
ResetKernelWords13ED:
.a8
.i8
    lda <zGameRunning
    beq @at0
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad13ED
    sta zScriptPtrBank
    rep #$20
.a16
    lda #.loword(DemoPad13ED)
    sta <zScriptPtr
    sep #$20
.a8
@at0:
    rts

; @original LimitThenSink13FB 70:B3DA
; WHAT IT DOES: Holds the scroll limit; after OBJ_WORK_E sets raster effect $0B and sinks.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y).
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: no caller reads a register after it.
LimitThenSink13FB:
.a8
.i8
    lda #$03
    sta ScrollXMaxHi
    lda #$80
    sta ScrollXMaxLo
    dec OBJ_WORK_E,x
    bne @at0
    lda #$0B
    sta <zRasterEffect
    lda #$BF
    sta <zRasterArg
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0100
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original BySubstate13FB 70:B57D
; WHAT IT DOES: The substate's handler.
; HOW: The calls in turn.
; PORT: the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 76 78
; @disc code BySubstate13FBHandlers 70:B592 7
BySubstate13FB:
.a8
.i8
    stz OBJ_WORK_L,x
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda BySubstate13FBHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original HideThenWait13FC 70:BF93
; WHAT IT DOES: Hit box off, OBJ_WORK_I 192, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
HideThenWait13FC:
.a8
.i8
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$C0
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    rts

; @original TimedCry13FD 71:C458
; WHAT IT DOES: Once loaded takes a random delay; as it runs out a script and sound $4F; every frame a list on channel 4 by the scroll.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
TimedCry13FD:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    dec a
    bne @at1
    inc OBJ_STATE,x
    lda <zCharacter
    beq @at2
@at4:
    CALL VecNextRandom
@at2:
    ora #$C0
    sta OBJ_WORK_D,x
    rts
@at1:
    lda <zField83
    bne @at3
    dec OBJ_WORK_D,x
    bne @at3
    phx
    ldx #$05
    lda #$89
    CALL VecStartScriptSlotKind1
    plx
    lda #$4F
    CALL VecSoundCommand
    jsr @at4
@at3:
    lda ScrollX
    lsr a
    and #$07
    phx
    ldx #$04
    CALL VecStartListChannelKind3
    plx
    rts

; @original ThenLaunch16CB 70:B7A3
; WHAT IT DOES: Runs $B82E; after OBJ_WORK_D launches and steps the state.
; HOW: The calls in turn.
; PORT: the slot's words are native 16-bit words (OBJ_VX/VY/X/Y, zTemp pairs), the slot doubled in Y or X; routines of other files by CALL and JUMP.
; Entry: X object, Y (it reaches the sound in DripAbove16CC). Exit: no caller reads a register after it.
ThenLaunch16CB:
.a8
.i8
    CALL DripAbove16CC
    dec OBJ_WORK_D,x
    bne @at0
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0200
    sta OBJ_VX,y
    sep #$20
.a8
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FDC0
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_STATE,x
@at0:
    rts

; @original RestartWithSlot18Step7_18DB 70:B3E8
; WHAT IT DOES: At step 7 of slot $18's list restarts.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
RestartWithSlot18Step7_18DB:
.a8
.i8
    lda OBJ_ANIM_STEP+24
    beq @at0
    cmp #$07
    beq @at1
@at0:
    rts
@at1:
    stz OBJ_FRAME,x
    stz OBJ_SUBSTATE,x
    rts

; @original CountRoundsThenState6_18DC 70:B8DF
; WHAT IT DOES: Three rounds of substate 2, then state 6.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
CountRoundsThenState6_18DC:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    inc OBJ_WORK_I,x
    lda OBJ_WORK_I,x
    cmp #$03
    bcs @at1
    lda #$02
    sta OBJ_SUBSTATE,x
@at0:
    rts
@at1:
    stz OBJ_WORK_J,x
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original CountThenState6_18DC 70:B990
; WHAT IT DOES: After OBJ_WORK_E state 6.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
CountThenState6_18DC:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    stz OBJ_WORK_J,x
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original CountThenHold18DC 70:BA0B
; WHAT IT DOES: After OBJ_WORK_E: no frame, 32 counts, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
CountThenHold18DC:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    stz OBJ_FRAME,x
    lda #$20
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

