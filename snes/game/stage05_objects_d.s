; stage05_objects_d: asm/rondo/object/stage05_objects_d.s converted for the SA-1 (every routine of the original).
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head. Frame lists and tables the routines read are the
; overlay's own bytes, read from the disc at build time by the `; @disc` lines below (the lists are the pointers StepObjectFrames takes).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export SetUpRidersAround093F, NextOnFirstScreen093F, WalkLeftUntilMap720_093F, StepAndPickSpeed093F
.export MoveTurningAtWalls093F, CountPauseThenState4_093F, WalkRightUntilMap8A0_093F, BySubstate093FD184
.export PickNextAttack093F, SlashForward093F, BackStepWaiting093F, ThrustForward093F, ThrowRepeatedly093F
.export EndAttack093F, BySubstate093FD344, RoarThenWait093F, RainDown093F, RainAtCounts093F
.export DissolveThenBurst093F, DissolveStrips093F, MakeDissolveMask093F, DissolveStripX093F, ThrownDagger093F
.export ByState093FD526, HopFromFacing093F, HopFromFacing093F_rts, FallStep093F, ShieldOnHolder093F
.export ByState093FD745, LoadThenWaitByArgument093F, WaitByArgument093F, WalkLeftOnLanding093F, WalkAndPause093F
.export TurnBack093F, FlyDagger093F

.segment "CODE"
.a8
.i8

; The original's byte pairs (OBJ_X_LO and OBJ_X_HI, ...) are one word array here (WORDS.txt): a byte of the word of the
; element in X (or Y) is reached with the element doubled in the other index register. Each macro below keeps X, Y and
; every flag it is not meant to set: WLDA sets N and Z from the byte and keeps C and V; WSTA and WSTZ keep A and the
; flags; WALU does the arithmetic or compare with the flags coming in (C) and leaves its result flags.
.macro WALU_X op, arr, off
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    op arr+off,y
    YKEEP
.endmacro
.macro WLDA_X arr, off
    php
    phy
    txa
    asl a
    tay
    lda arr+off,y
    ply
    plp
    ora #$00
.endmacro
.macro WSTA_X arr, off
    php
    phy
    pha
    txa
    asl a
    tay
    pla
    sta arr+off,y
    ply
    plp
.endmacro
.macro WSTA_Y arr, off
    php
    phx
    pha
    tya
    asl a
    tax
    pla
    sta arr+off,x
    plx
    plp
.endmacro
.macro WSTZ_X arr, off
    php
    phy
    pha
    txa
    asl a
    tay
    lda #$00
    sta arr+off,y
    pla
    ply
    plp
.endmacro

; @disc load stage 5
; @disc bytes StepAndPickSpeed093FSpeeds 71:D135 2
; @disc bytes StepAndPickSpeed093FList 71:D137 14
; @disc code BySubstate093FD184Handlers 71:D196 6 pick=D1A2:PickNextAttack093F,D1C8:SlashForward093F,D21B:BackStepWaiting093F,D24C:ThrustForward093F,D2C8:ThrowRepeatedly093F,D325:EndAttack093F
; @disc bytes PickNextAttack093FOrder 71:D1C0 8
; @disc bytes SlashForward093FList 71:D200 26
; @disc bytes SlashForward093FSpeeds 71:D219 2
; @disc bytes BackStepWaiting093FList 71:D23D 14
; @disc bytes BackStepWaiting093FSpeeds 71:D24A 2
; @disc bytes ThrustForward093FSpeeds 71:D283 2
; @disc bytes ThrustForward093FList 71:D285 68
; @disc bytes ThrowRepeatedly093FList 71:D30A 28
; @disc bytes EndAttack093FPauses 71:D340 4
; @disc code BySubstate093FD344Handlers 71:D356 3 pick=D35C:RoarThenWait093F,D36A:RainDown093F,D3E3:DissolveThenBurst093F
; @disc bytes RainDown093FList 71:D386 12
; @disc bytes RainAtCounts093FTimes 71:D3CB 8
; @disc bytes RainAtCounts093FSpeeds 71:D3D3 16
; @disc bytes DissolveStripX093FPlaces 71:D465 20
; @disc bytes ThrownDagger093FSpeeds 71:D4DD 2
; @disc bytes FlyDagger093FList 71:D511 22
; @disc code ByState093FD526Handlers 71:D538 3 pick=40D2:VecLoadObjectRecord,D564:HopFromFacing093F_rts,D53E:HopFromFacing093F
; @disc bytes HopFromFacing093FSpeeds 71:D565 4
; @disc bytes ShieldOnHolder093FBoxes 71:D691 140
; @disc bytes FlyDagger093FBoxes 71:D71D 40
; @disc code ByState093FD745Handlers 71:D757 4 pick=D75F:LoadThenWaitByArgument093F,D778:WalkLeftOnLanding093F,D788:WalkAndPause093F,D81C:BySubstate0940D81C
; @disc bytes WaitByArgument093FWaits 71:D770 8
; @disc ptrs WalkAndPause093FLists 71:D7D3 8
; @disc bytes ListD7E3_s5 71:D7E3 46
; @disc bytes ListD801_s5 71:D801 16

; @original SetUpRidersAround093F 71:D083
; WHAT IT DOES: Loads the record, starts list channel 2 with list $84, a wait of $50, and a kind $39 object below and a kind $41 above.
; HOW: ClearObjectInY and StartObjectAtPlace.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SetUpRidersAround093F:
    .a8
    .i8
    CALL VecLoadObjectRecord
    phx
    lda #$84
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    lda #$50
    sta OBJ_PIECE_PLACE,x
    txa
    tay
    dey
    CALL VecClearObjectInY
    lda #$39
    CALL VecStartObjectAtPlace
    iny
    iny
    CALL VecClearObjectInY
    lda #$41
    CALL VecStartObjectAtPlace
    rts

; @original NextOnFirstScreen093F 71:D0AA
; WHAT IT DOES: Goes on once on the first screen.
; HOW: X high.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
NextOnFirstScreen093F:
    .a8
    .i8
    WLDA_X OBJ_X, 1
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original WalkLeftUntilMap720_093F 71:D0B3
; WHAT IT DOES: Walks ($D0DD) leftward; at map X below $0720 goes to state 3. Counts the pause down ($D144).
; HOW: The map X from the camera. 16-bit runs (rep #$20 / sep #$20): OBJ_X.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkLeftUntilMap720_093F:
    .a8
    .i8
    jsr StepAndPickSpeed093F
    stz OBJ_SWOOP_SPEED_LO,x
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX                 ; A the screen byte over the scroll's low byte
    rep #$20
    .a16
    clc
    adc OBJ_X,y                 ; the object's place in the level
    cmp #$0720                  ; (the original's high-byte compare, then the low byte's)
    sep #$20
    .a8
    sta <zTemp00                ; the sum's low byte, as the original leaves it
    bcs @at1
@at0:
    lda #$03
    sta OBJ_STATE,x
@at1:
    jsr CountPauseThenState4_093F
    rts

; @original StepAndPickSpeed093F 71:D0DD
; WHAT IT DOES: Steps the list at $D137; on a new frame takes the speed for OBJ_SWOOP_SPEED_LO and moves turning at walls ($D0F3).
; HOW: StepObjectFrames. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register); routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; its callers read no register after it. On a new frame it runs on into
; MoveTurningAtWalls093F with the direction as the probe's column.
StepAndPickSpeed093F:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(StepAndPickSpeed093FList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc MoveTurningAtWalls093F_at0
    ldy OBJ_SWOOP_SPEED_LO,x
    lda StepAndPickSpeed093FSpeeds,y
    WSTA_X OBJ_VX, 1

; @original MoveTurningAtWalls093F 71:D0F3
; WHAT IT DOES: Moves sideways; with no floor ahead (probe 9) or a wall ahead (probe 2), turns back and moves.
; HOW: ApplyVelocityX and two ProbeTerrain with SpriteFlipMask 8. 16-bit runs (rep #$20 / sep #$20): OBJ_VX.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register); routines of other files by CALL and JUMP.
; Entry: X the object, Y the first probe's column. Exit: X kept; its callers read no register after it.
MoveTurningAtWalls093F:
    .a8
    .i8
    CALL VecApplyVelocityX
    lda #$08
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y                ; the two ROLs of the word: the sign in bit 0, bit 14 in the carry as the original
    rol a
    rol a
    and #$0001
    sep #$20
    .a8
    eor #$01
    tay
    lda TileHit+1,y
    and #$01
    beq MoveTurningAtWalls093F_at1
    lda #$08
    sta <SpriteFlipMask
    lda #$02
    CALL VecProbeTerrain
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y                ; the two ROLs of the word: the sign in bit 0, bit 14 in the carry as the original
    rol a
    rol a
    and #$0001
    sep #$20
    .a8
    eor #$01
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne MoveTurningAtWalls093F_at1
MoveTurningAtWalls093F_at0:
    rts
MoveTurningAtWalls093F_at1:
    CALL VecNegateVelocityX
    JUMP VecApplyVelocityX

; @original CountPauseThenState4_093F 71:D144
; WHAT IT DOES: Counts OBJ_PIECE_PLACE out and goes to state 4.
; HOW: A countdown.
; Entry: X the object. Exit: X kept; its callers read no register after it.
CountPauseThenState4_093F:
    .a8
    .i8
    lda OBJ_PIECE_PLACE,x
    beq @at0
    dec OBJ_PIECE_PLACE,x
    rts
@at0:
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original WalkRightUntilMap8A0_093F 71:D156
; WHAT IT DOES: Walks rightward; from map X $07A0 goes to state 2. Counts the pause down.
; HOW: The map X from the camera. 16-bit runs (rep #$20 / sep #$20): OBJ_X.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkRightUntilMap8A0_093F:
    .a8
    .i8
    jsr StepAndPickSpeed093F
    lda #$01
    sta OBJ_SWOOP_SPEED_LO,x
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX                 ; A the screen byte over the scroll's low byte
    rep #$20
    .a16
    clc
    adc OBJ_X,y                 ; the object's place in the level
    cmp #$07A0                  ; (the original's high-byte compares, then the low byte's)
    sep #$20
    .a8
    sta <zTemp00                ; the sum's low byte, as the original leaves it
    bcc @at1
@at0:
    lda #$02
    sta OBJ_STATE,x
@at1:
    jsr CountPauseThenState4_093F
    rts

; @original BySubstate093FD184 71:D184
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $D196. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate093FD184:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate093FD184Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original PickNextAttack093F 71:D1A2
; WHAT IT DOES: Restarts the animation, a random repeat count and the next substate from the table by count.
; HOW: NextRandom and a table.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PickNextAttack093F:
    .a8
    .i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    CALL VecNextRandom
    and #$03
    sta OBJ_WORK_K,x
    lda OBJ_FALL_LO,x
    and #$07
    tay
    lda PickNextAttack093FOrder,y
    sta OBJ_SUBSTATE,x
    inc OBJ_FALL_LO,x
    rts

; @original SlashForward093F 71:D1C8
; WHAT IT DOES: Steps the list at $D200, at step 8 sounding $95 and $1A, moving forward turning at walls; at its end a pause of $40 and the next substate.
; HOW: MoveTurningAtWalls093F. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register); routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at both SoundCommands is
; passed as 0: it only pushes and pulls it back, and the LDY that follows sets Y (Jeff, 2026-11-28).
SlashForward093F:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(SlashForward093FList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    jmp @at2
@at0:
    bcc @at3
    lda OBJ_ANIM_STEP,x
    cmp #$08
    bne @at1
    lda #$95
    CALL VecSoundCommand
    lda #$1A
    CALL VecSoundCommand
@at1:
    ldy OBJ_FACING_LEFT,x
    lda SlashForward093FSpeeds,y
    WSTA_X OBJ_VX, 1
    jmp MoveTurningAtWalls093F
@at2:
    lda #$40
    sta OBJ_PIECE_NEXT,x
    inc OBJ_SUBSTATE,x
@at3:
    rts

; @original BackStepWaiting093F 71:D21B
; WHAT IT DOES: Steps the list at $D23D, backing on new frames; the pause over, ends the attack ($D325).
; HOW: MoveTurningAtWalls093F. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register); routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BackStepWaiting093F:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(BackStepWaiting093FList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    ldy OBJ_FACING_LEFT,x
    lda BackStepWaiting093FSpeeds,y
    WSTA_X OBJ_VX, 1
    jsr MoveTurningAtWalls093F
@at0:
    dec OBJ_PIECE_NEXT,x
    bne @at1
    jmp EndAttack093F
@at1:
    rts

; @original ThrustForward093F 71:D24C
; WHAT IT DOES: As SlashForward093F with the list at $D285, sounding $95 and 7 at step 9; at its end substate 2.
; HOW: MoveTurningAtWalls093F. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register); routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at both SoundCommands is
; passed as 0: it only pushes and pulls it back, and the LDY that follows sets Y (Jeff, 2026-11-28).
ThrustForward093F:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(ThrustForward093FList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at1
    bcc @at2
    lda OBJ_ANIM_STEP,x
    cmp #$09
    bne @at0
    lda #$95
    CALL VecSoundCommand
    lda #$07
    CALL VecSoundCommand
@at0:
    ldy OBJ_FACING_LEFT,x
    lda ThrustForward093FSpeeds,y
    WSTA_X OBJ_VX, 1
    jmp MoveTurningAtWalls093F
@at1:
    lda #$40
    sta OBJ_PIECE_NEXT,x
    lda #$02
    sta OBJ_SUBSTATE,x
@at2:
    rts

; @original ThrowRepeatedly093F 71:D2C8
; WHAT IT DOES: Steps the list at $D30A, throwing a kind $3B object with sounds $1B and $96 at frame $24; at its end repeats from step 6 while OBJ_WORK_K lasts, then ends the attack.
; HOW: FindFreeSlotFrom30. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at both SoundCommands is
; passed as 0: it only pushes and pulls it back, and the slot search sets Y (Jeff, 2026-11-28).
ThrowRepeatedly093F:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(ThrowRepeatedly093FList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at1
    bcc @at0
    lda OBJ_FRAME,x
    cmp #$24
    bne @at0
    lda #$1B
    CALL VecSoundCommand
    lda #$96
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$3B
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at0:
    rts
@at1:
    lda OBJ_WORK_K,x
    bne @at2
    jmp EndAttack093F
@at2:
    dec OBJ_WORK_K,x
    lda #$06
    sta OBJ_ANIM_STEP,x
    rts

; @original EndAttack093F 71:D325
; WHAT IT DOES: State 3 from its start with the next pause from the table.
; HOW: A count of attacks in OBJ_SWOOP_SPEED_HI.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
EndAttack093F:
    .a8
    .i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    inc OBJ_SWOOP_SPEED_HI,x
    lda OBJ_SWOOP_SPEED_HI,x
    and #$03
    tay
    lda EndAttack093FPauses,y
    sta OBJ_PIECE_PLACE,x
    rts

; @original BySubstate093FD344 71:D344
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $D356. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate093FD344:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate093FD344Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original RoarThenWait093F 71:D35C
; WHAT IT DOES: Sound $97, a count of $40 and the next substate.
; HOW: SoundCommand.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
; as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
RoarThenWait093F:
    .a8
    .i8
    lda #$97
    CALL VecSoundCommand
    lda #$40
    sta OBJ_PIECE_NEXT,x
    inc OBJ_SUBSTATE,x
    rts

; @original RainDown093F 71:D36A
; WHAT IT DOES: Steps the list at $D386, counting and raining ($D391); at its end the next substate with a count of $80.
; HOW: StepObjectFrames. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RainDown093F:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(RainDown093FList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    dec OBJ_PIECE_NEXT,x
    jmp RainAtCounts093F
@at0:
    inc OBJ_SUBSTATE,x
    lda #$80
    sta OBJ_PIECE_NEXT,x
    rts

; @original RainAtCounts093F 71:D391
; WHAT IT DOES: At one of eight counts starts a kind $9E drop with sound $18 and the row's speeds, and moves it.
; HOW: X kept in zClimbStepBefore, the row in zBurstCount.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register); routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept (read back from zClimbStepBefore when a drop started); no caller reads more (it
; ends an object's handler). Y at SoundCommand is passed as 0: it only pushes and pulls it back, and nothing reads
; it after (Jeff, 2026-11-28).
RainAtCounts093F:
    .a8
    .i8
    ldy #$00
@at0:
    lda OBJ_PIECE_NEXT,x
    cmp RainAtCounts093FTimes,y
    beq @at1
    iny
    cpy #$08
    bcc @at0
    rts
@at1:
    stx <zClimbStepBefore
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$9E
    CALL VecStartObjectAtPlace
    lda #$18
    CALL VecSoundCommand
    lda <zBurstCount
    asl a
    tax
    lda RainAtCounts093FSpeeds,x
    WSTA_Y OBJ_VX, 1
    lda RainAtCounts093FSpeeds+1,x
    WSTA_Y OBJ_VY, 1
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zClimbStepBefore
@at2:
    rts

; @original DissolveThenBurst093F 71:D3E3
; WHAT IT DOES: Every other count of OBJ_WORK_D dissolves a strip of tiles by OBJ_WORK_L; at the end becomes kind $93 rising.
; HOW: DissolveStrips093F. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DissolveThenBurst093F:
    .a8
    .i8
    dec OBJ_PIECE_NEXT,x
    beq @at1
    lda OBJ_PIECE_NEXT,x
    and #$01
    bne @at0
    lda OBJ_WORK_L,x
    clc
    adc #$13
    and #$3F
    sta OBJ_WORK_L,x
    jsr DissolveStrips093F
@at0:
    rts
@at1:
    lda #$93
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    lda #$FB00
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$16
    sta OBJ_INVULN_TIMER,x
    rts

; @original DissolveStrips093F 71:D41A
; WHAT IT DOES: Makes the mask ($D429) and applies it to ten tile strips ($D454).
; HOW: X the strip.
; Entry: A the dissolve step (OBJ_WORK_L), X the object (pushed and pulled back). Exit: X kept;
; DissolveThenBurst093F reads no register after it.
DissolveStrips093F:
    .a8
    .i8
    phx
    jsr MakeDissolveMask093F
    CLX_KEEP
@at0:
    jsr DissolveStripX093F
    inx
    cpx #$0A
    bcc @at0
    plx
    rts

; @original MakeDissolveMask093F 71:D429
; WHAT IT DOES: From A: zTemp00 the line (high nibble), zTemp01-02 all bits but the low nibble's.
; HOW: A shift loop and inversion.
; Entry: A the step. Exit: DissolveStrips093F reads no register after it.
MakeDissolveMask093F:
    .a8
    .i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    pla
    and #$0F
    sta <zTemp03
    lda #$01
    sta <zTemp01
    stz <zTemp02
@at0:
    lda <zTemp03
    beq @at1
    asl <zTemp01
    rol <zTemp02
    dec <zTemp03
    bra @at0
@at1:
    lda <zTemp01
    eor #$FF
    sta <zTemp01
    lda <zTemp02
    eor #$FF
    sta <zTemp02
    rts

; @original DissolveStripX093F 71:D454
; WHAT IT DOES: Dissolves the strip at the VRAM address the table gives for X.
; HOW: DissolveWords093F.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the strip. Exit: X kept; DissolveStrips093F reads no other register after it.
DissolveStripX093F:
    .a8
    .i8
    txa
    asl a
    tay
    lda DissolveStripX093FPlaces,y
    sta <zBiosCl
    lda DissolveStripX093FPlaces+1,y
    sta <zBiosCh
    CALL DissolveWords093F
    rts

; @original ThrownDagger093F 71:D4C3
; WHAT IT DOES: State 0 loads it with the facing's speed and $1B upward, and moves.
; HOW: ApplyVelocity; later states at $D4DF.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register); routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ThrownDagger093F:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @lb660
    jmp FlyDagger093F
@lb660:
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    lda ThrownDagger093FSpeeds,y
    WSTA_X OBJ_VX, 1
    lda #$1B
    WSTA_X OBJ_VY, 1
    CALL VecApplyVelocity
    rts

; @original ByState093FD526 71:D526
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $D538. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
ByState093FD526:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ByState093FD526Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original HopFromFacing093F 71:D53E
; WHAT IT DOES: Substate 0 hops by the facing without loop flag bit 1; substate 1 falls ($D569).
; HOW: A speed table. 16-bit runs (rep #$20 / sep #$20): OBJ_VX.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
HopFromFacing093F:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne FallStep093F
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda HopFromFacing093FSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$FE
    WSTA_X OBJ_VY, 1
    lda OBJ_LOOP_FLAGS,x
    and #$FD
    sta OBJ_LOOP_FLAGS,x
    inc OBJ_SUBSTATE,x
; @entry HopFromFacing093F_rts 71:D564
HopFromFacing093F_rts:
    .a8
    .i8
    rts

; @original FallStep093F 71:D569
; WHAT IT DOES: Falls without the speed limit and moves.
; HOW: ApplyGravityUnlimited and a tail jump.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallStep093F:
    .a8
    .i8
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original ShieldOnHolder093F 71:D5B9
; WHAT IT DOES: State 0 loads it. Then, while the slot below holds kind $38, takes its place, facing, hit box setting and the frame's hit box; else cleared.
; HOW: Reads of slot X-1.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ShieldOnHolder093F:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_KIND-1,x
    cmp #$38
    beq @at1
    JUMP VecClearObject
@at1:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_FRAME-1,x
    sec
    sbc #$01
    cmp #$22
    bcc @at2
    lda #$22
@at2:
    asl a
    asl a
    tay
    lda ShieldOnHolder093FBoxes,y
    sta OBJ_HITBOX_DX,x
    lda ShieldOnHolder093FBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda ShieldOnHolder093FBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda ShieldOnHolder093FBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    lda OBJ_FACING_LEFT-1,x
    sta OBJ_FACING_LEFT,x
    lda OBJ_HITBOX_ON-1,x
    sta OBJ_HITBOX_ON,x
    rts

; @original ByState093FD745 71:D745
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $D757. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X the object. Exit: as the handler leaves them.
ByState093FD745:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ByState093FD745Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original LoadThenWaitByArgument093F 71:D75F
; WHAT IT DOES: Loads the record and sets the wait ($D766).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadThenWaitByArgument093F:
    .a8
    .i8
    CALL VecLoadObjectRecord
    jsr WaitByArgument093F
    rts

; @original WaitByArgument093F 71:D766
; WHAT IT DOES: The wait OBJ_START_ARG picks.
; HOW: A table.
; Entry: X the object. Exit: X kept; its callers read no register after it.
WaitByArgument093F:
    .a8
    .i8
    ldy OBJ_START_ARG,x
    lda WaitByArgument093FWaits,y
    sta OBJ_PIECE_NEXT,x
    rts

; @original WalkLeftOnLanding093F 71:D778
; WHAT IT DOES: On landing (height $0A) goes on walking left at -2.
; HOW: StopOnLanding.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register); routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). The landing test's Y and C
; (those the handler was entered with) are passed as 0 and false.
WalkLeftOnLanding093F:
    .a8
    .i8
    lda #$0A
    CALL VecStopOnLanding
    bcc @at0
    inc OBJ_STATE,x
    lda #$FE
    WSTA_X OBJ_VX, 1
@at0:
    rts

; @original WalkAndPause093F 71:D788
; WHAT IT DOES: Steps the list OBJ_START_ARG picks and walks with the ground, turning at walls ($D810), off the ground to state 1; the wait over, state 3.
; HOW: Frames $86-$87 do not move. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: the words of a slot through the W* macros (the slot doubled in the other index register); routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WalkAndPause093F:
    .a8
    .i8
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda WalkAndPause093FLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    lda OBJ_FRAME,x
    cmp #$86
    beq @at0
    cmp #$87
    beq @at0
    lda #$0A
    CALL VecMoveAndLand
    bcs TurnBack093F
    and #$01
    bne @at0
    WSTZ_X OBJ_VX, 1
    lda #$01
    sta OBJ_STATE,x
    rts
@at0:
    lda OBJ_PIECE_NEXT,x
    cmp #$FF
    beq @at1
    dec OBJ_PIECE_NEXT,x
    bne @at1
    jsr WaitByArgument093F
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original TurnBack093F 71:D810
; WHAT IT DOES: Turns the speed and facing about.
; HOW: NegateVelocityX.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
TurnBack093F:
    .a8
    .i8
    CALL VecNegateVelocityX
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    rts

; @original FlyDagger093F 71:D4DF
; WHAT IT DOES: Steps the list at $D511 and takes the hit box the frame names; cleared at the list's end.
; HOW: A box table by frame from $2B. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlyDagger093F:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(FlyDagger093FList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    lda OBJ_FRAME,x
    sec
    sbc #$2B
    asl a
    asl a
    tay
    lda FlyDagger093FBoxes,y
    sta OBJ_HITBOX_DX,x
    lda FlyDagger093FBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda FlyDagger093FBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda FlyDagger093FBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

