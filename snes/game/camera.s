; The player's move and the camera: asm/rondo/object/camera.s converted for the SA-1 (the routines Stage 0
; runs and the ones they reach), with the kernel's vector to it (asm/rondo/system/vectors.s). The player
; program's vectors it calls ($A006, $A021, $A024) are Richter's (snes/game/richter_state.s). Conventions:
; snes/game/player_input.s's head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export VecPlayerAndCameraFrame, SoundIfOnFirstScreen, StopPlayerX, MovePlayerY, MovePlayerYIfMoving
.export PlayerAndCameraFrame, CameraModeDispatch, PlayerNextX, CameraModeFollow, PlayerWallRight
.export MovePlayerRightOrWall, PlayerXFromNext, MovePlayerRight, PlayerAtRightEdge, NextPastMiddle
.export NextFractionSet, PlayerXPastMiddle, NextPastMiddleAmount, CompareScrollWithRightLimit, PlayerWallLeft
.export MovePlayerLeftOrWall, PlayerXFromNextAlt, MovePlayerLeft, PlayerAtLeftEdge

.import VecSoundCommand, RichterVecApplyMove, RichterVecWall, RichterVecFloor
.import WallLeftPush

.segment "CODE"
.a8
.i8

; @original VecPlayerAndCameraFrame 69:40D8
; WHAT IT DOES: The kernel's vector to PlayerAndCameraFrame. HOW: A jump. Entry, exit: as PlayerAndCameraFrame.
VecPlayerAndCameraFrame:
.a8
.i8
    jmp PlayerAndCameraFrame

; @original SoundIfOnFirstScreen 6A:6589
; WHAT IT DOES: Sounds a command only while the object is on the first screen (X and Y high bytes 0).
; HOW: OBJ_X and OBJ_Y's high bytes by the slot doubled (Y and the flags kept meanwhile); VecSoundCommand.
; Entry: A command, X object. Exit, not played: A the command, N and Z from it, C and V kept. Exit, played: as
; VecSoundCommand with the command's flags.
SoundIfOnFirstScreen:
.a8
.i8
    pha
    phy
    php
    txa
    asl a
    tay
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    beq @play
    plp
    ply
    pla
    rts
@play:
    plp
    ply
    pla
    JUMP VecSoundCommand

; @original StopPlayerX 6A:6598
; WHAT IT DOES: His X speed 0. HOW: OBJ_VX is one word: one 16-bit store of zero.
; Entry: nothing. Exit: all registers and flags kept.
StopPlayerX:
.a8
.i8
    rep #$20
    .a16
    stz OBJ_VX
    sep #$20
    .a8
    rts

; @original MovePlayerY 6A:65B3
; WHAT IT DOES: Moves him by his Y speed (fraction, position, sign); above the map's top he is put at Y 0
; unless he may leave it.
; HOW: The fraction byte added as 8 bits; the speed's high byte sign-extended and added to the word OBJ_Y in one 16-bit add
; (C, V, N the add's). Z and A are the original's (the position's high byte): reproduced by the reload of OBJ_Y+1 after the add.
; Entry: nothing. Exit: A the position's high byte, or PlayerMayLeaveTop if it was read; flags from the add,
; or the load.
MovePlayerY:
.a8
.i8
    lda OBJ_VY
    clc
    adc OBJ_Y_FRAC
    sta OBJ_Y_FRAC
    lda OBJ_VY+1
    bmi @down
    rep #$20
    .a16
    and #$00FF
    bra @high
@down:
    rep #$20
    .a16
    and #$00FF
    ora #$FF00
@high:
.a16
    adc OBJ_Y
    sta OBJ_Y
    sep #$20
    .a8
    lda OBJ_Y+1
    bpl @done
    lda PlayerMayLeaveTop
    bne @done
    rep #$20
    .a16
    stz OBJ_Y
    sep #$20
    .a8
    stz OBJ_Y_FRAC
@done:
    rts

; @original MovePlayerYIfMoving 6A:65F4
; WHAT IT DOES: With a Y speed, moves him and, going down, puts him on the floor.
; HOW: MovePlayerY, the player program's floor (RichterVecFloor); the zero test of OBJ_VY is one 16-bit load (A is the speed's low byte, zero
; when not moving: the exit's A and Z are the original's; N is 0 either way).
; Entry: nothing. Exit, not moving: A zero, Z set. Moving up: A the speed's high byte, N set. Down: as the floor.
MovePlayerYIfMoving:
.a8
.i8
    rep #$20
    .a16
    lda OBJ_VY
    sep #$20
    .a8
    beq @done
    jsr MovePlayerY
    lda OBJ_VY+1
    bmi @done
    JUMP RichterVecFloor
@done:
    rts

; @original PlayerAndCameraFrame 6A:6608
; WHAT IT DOES: His move for the frame: the pushes added to his speeds for the frame only (bit 4 X, bit 5 Y,
; which also takes the anchor object's Y fraction), a push with bit 3 lifting him with the scroll instead of
; the camera's mode; then the player program's step after moving, and the seven push bytes cleared.
; HOW: OBJ_VX and OBJ_VY kept on the stack and put back as words; the pushes as words (zPushX, zPushY); ScrollStepY the word
; (0, zPushYHi) from one masked 16-bit copy; the bit-3 add into OBJ_Y's low byte alone is byte data; bits of
; zPlayerPush (A and the flags are free at each test); CameraModeDispatch.
; Entry: nothing. Exit: A and Y as the overlay leaves them, V too, X 7, N 0, Z 1, C 1.
PlayerAndCameraFrame:
.a8
.i8
    rep #$20
    .a16
    lda OBJ_VX
    pha
    lda OBJ_VY
    pha
    sep #$20
    .a8
    lda <zPlayerPush
    and #$10
    beq @no_x_push
    rep #$20
    .a16
    lda OBJ_VX
    clc
    adc <zPushXLo
    sta OBJ_VX
    sep #$20
    .a8
@no_x_push:
    lda <zPlayerPush
    and #$20
    beq @no_y_push
    rep #$20
    .a16
    lda OBJ_VY
    clc
    adc <zPushYLo
    sta OBJ_VY
    sep #$20
    .a8
    ldx PlayerAnchorObject
    lda OBJ_Y_FRAC,x
    sta ScrollYFrac
    sta OBJ_Y_FRAC
@no_y_push:
    lda <zPlayerPush
    and #$08
    beq @camera
    rep #$20
    .a16
    lda <zPushYLo
    and #$FF00
    sta ScrollStepY
    sep #$20
    .a8
    lda <zPushYHi
    eor #$FF
    inc a
    clc
    adc OBJ_Y
    sta OBJ_Y
    bra @moved
@camera:
    jsr CameraModeDispatch
@moved:
    rep #$20
    .a16
    pla
    sta OBJ_VY
    pla
    sta OBJ_VX
    sep #$20
    .a8
    CALL RichterVecApplyMove
    ldx #$00
@clear:
    stz <zPlayerPush,x
    inx
    cpx #$07
    bne @clear
    rts

; @original CameraModeDispatch 6A:6681
; WHAT IT DOES: The camera mode's handler. HOW: CameraModeHandlers by CameraMode.
; Entry: nothing. Exit: as the handler leaves them.
CameraModeDispatch:
.a8
.i8
    lda CameraMode
    asl a
    tax
    jmp (CameraModeHandlers,x)

; The camera modes' handlers, as the disc's table at $6689 holds them (gamedata.py checks its words).
CameraModeHandlers:
    .addr CameraModeFollow, NEAR_CameraModeVertical, CameraModeFollow, CameraModeFollow, NEAR_CameraModeLeftWall
    .addr CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow
    .addr CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow
    .addr CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow
    .addr CameraModeFollow, CameraModeFollow, CameraModeFollow, NEAR_CameraModeCarried, NEAR_CameraModeVertical
    .addr CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow

; @original PlayerNextX 6A:66EF
; WHAT IT DOES: Where his X goes by his speed: fraction and low byte into zTemp04-05.
; HOW: OBJ_X's low byte and OBJ_X_FRAC made one 16-bit value (two arrays), OBJ_VX added in one 16-bit add, stored as the word zTemp04-05;
; A (zTemp05) and Z, N from the high byte reproduced by the reload of zTemp05 (C, V are the add's).
; Entry: nothing. Exit: A zTemp05, N, Z, C, V from its add. X and Y kept.
PlayerNextX:
.a8
.i8
    lda OBJ_X
    xba
    lda OBJ_X_FRAC
    rep #$20
    .a16
    clc
    adc OBJ_VX
    sta <zTemp04
    sep #$20
    .a8
    lda <zTemp05
    rts

; @original CameraModeFollow 6A:678E
; WHAT IT DOES: The camera following him: his Y move, no X scroll yet; moving, he moves left or right (or
; meets a wall); still, a push with bit 2 or 1 moves him left or right.
; HOW: MovePlayerYIfMoving; ScrollStepX zeroed as a word; OBJ_VX one 16-bit load for the zero test (A kept as the speed's low
; byte, zero on the paths that go on); zPlayerPush's bits (the original's TST, A kept).
; Entry: cpu flags current. Exit: A and flags as the path taken left them.
CameraModeFollow:
.a8
.i8
    jsr MovePlayerYIfMoving
    rep #$20
    .a16
    stz ScrollStepX
    lda OBJ_VX
    sep #$20
    .a8
    bne @moving
    TST_KEEP $04, <zPlayerPush
    beq @not_left
    jmp MovePlayerLeftOrWall
@not_left:
    TST_KEEP $02, <zPlayerPush
    beq @still
    jmp MovePlayerRightOrWall
@still:
    rts
@moving:
    lda OBJ_VX+1
    bpl @right
    jmp MovePlayerLeftOrWall
@right:
    jmp MovePlayerRightOrWall

; @original PlayerWallRight 6A:67BB
; WHAT IT DOES: A wall on his right: in the air, falling stops his X speed; on foot he is pushed out by its
; depth (to the left edge near it), and pushed back if the other side is a wall too.
; HOW: The player program's wall (RichterVecWall), side 0 then 1; OBJ_X's low byte.
; Entry: cpu flags current. Exit, no wall: A and flags as the overlay left them, Z set. Exit, wall: A 1, N and
; Z from it.
PlayerWallRight:
.a8
.i8
    ldy #$00
    CALL RichterVecWall
    beq @done
    lda OBJ_STATE
    cmp #$03
    bne @on_foot
    lda OBJ_VY+1
    bmi @wall
    jsr StopPlayerX
    bra @wall
@on_foot:
    lda <zTemp00
    eor #$FF
    inc a
    clc
    adc OBJ_X
    cmp #$10
    bcc @edge
    ldx OBJ_X
    phx
    sta OBJ_X
    stz OBJ_X_FRAC
    jsr StopPlayerX
    stz <zPlayerPush
    ldy #$01
    CALL RichterVecWall
    plx
    and #$FF
    beq @wall
    stx OBJ_X
    bra @wall
@edge:
    jsr PlayerAtLeftEdge
@wall:
    lda #$01
@done:
    rts

; @original MovePlayerRightOrWall 6A:6803
; WHAT IT DOES: A wall on his right, or his move right. HOW: PlayerWallRight, MovePlayerRight.
; Entry: cpu flags current. Exit: as the one that ran last.
MovePlayerRightOrWall:
.a8
.i8
    jsr PlayerWallRight
    beq @move
    rts
@move:
    jmp MovePlayerRight

; @original PlayerXFromNext 6A:680C
; WHAT IT DOES: His X fraction and low byte from zTemp04-05.
; HOW: Two stores. Entry: zTemp04-05. Exit: A zTemp05, N and Z from it. X, Y, C, V kept.
PlayerXFromNext:
.a8
.i8
    lda <zTemp04
    sta OBJ_X_FRAC
    lda <zTemp05
    sta OBJ_X
    rts

; @original MovePlayerRight 6A:6817
; WHAT IT DOES: His move right: stopped at X $F0; past the screen's middle the camera scrolls instead, up to
; the scroll's limit (he is held at $80, or the scroll's rest goes to him).
; HOW: PlayerNextX, NextPastMiddle, CompareScrollWithRightLimit; ScrollStepX the scroll's step; ScrollX,
; ScrollXFrac and ScrollXHiScreen the level's scroll (the scroll's low byte and fraction made one 16-bit value for each add and
; subtract, the third byte ScrollXHiScreen added with the carry, a byte); the steps and zTemp00-05 are words. Exit flags as
; the original's: C, V, N of the last 16-bit add/subtract; A and N, Z the high byte by xba or a reload of zTemp01.
; Entry: nothing. Exit: A, flags as the last step left them. X and Y kept. Clobbers zTemp00-05.
MovePlayerRight:
.a8
.i8
    rep #$20
    .a16
    stz ScrollStepX
    sep #$20
    .a8
    jsr PlayerNextX
    cmp #$F0
    bcc @not_edge
    jmp PlayerAtRightEdge
@not_edge:
    jsr NextPastMiddle
    bcc PlayerXFromNext
    lda ScrollX
    sta <zTemp03
    lda ScrollXHiScreen
    jsr CompareScrollWithRightLimit
    beq PlayerXFromNext
    jsr NextPastMiddleAmount
    jsr PlayerXPastMiddle
    bcc @was_before
    lda ScrollX
    xba
    lda ScrollXFrac
    rep #$20
    .a16
    clc
    adc OBJ_VX
    sta <zTemp02
    lda OBJ_VX
    sta <zTemp00
    sep #$20
    .a8
    lda #$00                    ; CLA: the carry kept
    adc ScrollXHiScreen
    jsr CompareScrollWithRightLimit
    bcc @scroll
    bra @to_limit
@was_before:
    lda ScrollX
    xba
    lda ScrollXFrac
    rep #$20
    .a16
    clc
    adc <zTemp00
    sta <zTemp02
    sep #$20
    .a8
    lda #$00
    adc ScrollXHiScreen
    jsr CompareScrollWithRightLimit
    bcc @hold
@to_limit:
    lda ScrollX
    xba
    lda ScrollXFrac
    rep #$20
    .a16
    pha
    lda ScrollXMaxLo
    and #$00FF
    xba
    sec
    sbc 1,s
    sta ScrollStepX
    pla
    lda <zTemp04
    sec
    sbc ScrollStepX
    sep #$20
    .a8
    sta OBJ_X_FRAC
    xba
    sta OBJ_X
    rts
@hold:
    lda #$80
    sta OBJ_X
    stz OBJ_X_FRAC
@scroll:
    rep #$20
    .a16
    lda <zTemp00
    sta ScrollStepX
    sep #$20
    .a8
    lda <zTemp01
    rts

; @original PlayerAtRightEdge 6A:68AF
; WHAT IT DOES: Holds him at X $F0. HOW: Two stores.
; Entry: nothing. Exit: A $F0, N 1, Z 0. X, Y, C, V kept.
PlayerAtRightEdge:
.a8
.i8
    lda #$F0
    sta OBJ_X
    stz OBJ_X_FRAC
    rts

; @original NextPastMiddle 6A:68B8
; WHAT IT DOES: Whether zTemp05 (and its fraction) is past the screen's middle, $80.
; HOW: As PlayerXPastMiddle on zTemp05; at exactly $80 the fraction (the original branches into
; PlayerXPastMiddle's fraction test, which reads his own fraction).
; Entry: zTemp05. Exit: C the answer; A and N, Z from the last read or compare. X, Y, V kept.
NextPastMiddle:
.a8
.i8
    lda <zTemp05
    cmp #$80
    bcs @at_or_past
    rts
@at_or_past:
    beq PastMiddleFraction
    rts

; @original NextFractionSet 6A:68C2
; WHAT IT DOES: Whether zTemp04 is not zero. HOW: A load.
; Entry: zTemp04. Exit: A zTemp04, N and Z from it; C set if not zero, else kept.
NextFractionSet:
.a8
.i8
    lda <zTemp04
    bne @set
    rts
@set:
    sec
    rts

; @original PlayerXPastMiddle 6A:68C9
; WHAT IT DOES: Whether his X (and fraction) is past the screen's middle, $80.
; HOW: OBJ_X's low byte against $80; at $80, his fraction not zero.
; Entry: nothing. Exit: as NextPastMiddle.
PlayerXPastMiddle:
.a8
.i8
    lda OBJ_X
    cmp #$80
    bcs @at_or_past
    rts
@at_or_past:
    beq PastMiddleFraction
    rts
PastMiddleFraction:
    lda OBJ_X_FRAC
    bne @set
    rts
@set:
    sec
    rts

; @original NextPastMiddleAmount 6A:68DC
; WHAT IT DOES: How far past the middle zTemp04-05 is, into zTemp00-01.
; HOW: zTemp04-05 less $8000, one 16-bit subtract; A and N, Z of the high byte by the reload of zTemp01 (C, V are the subtract's).
; Entry: zTemp04-05. Exit: A zTemp01, N, Z, C, V from its subtract. X and Y kept.
NextPastMiddleAmount:
.a8
.i8
    rep #$20
    .a16
    lda <zTemp04
    sec
    sbc #$8000
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    rts

; @original CompareScrollWithRightLimit 6A:68EA
; WHAT IT DOES: The scroll (A high, zTemp03 low) against its limit along X.
; HOW: ScrollXMaxHi, then ScrollXMaxLo.
; Entry: A high, zTemp03 low. Exit: A and N, Z, C from the last compare. X, Y, V kept.
CompareScrollWithRightLimit:
.a8
.i8
    cmp ScrollXMaxHi
    bne @done
    lda <zTemp03
    cmp ScrollXMaxLo
@done:
    rts

; @original PlayerWallLeft 6A:68F5
; WHAT IT DOES: A wall on his left, as PlayerWallRight: pushed out by WallLeftPush by depth (to the right edge
; near it).
; HOW: The player program's wall, side 1 then 0.
; Entry: cpu flags current. Exit: as PlayerWallRight.
PlayerWallLeft:
.a8
.i8
    ldy #$01
    CALL RichterVecWall
    beq @done
    lda OBJ_STATE
    cmp #$03
    bne @on_foot
    lda OBJ_VY+1
    bmi @wall
    jsr StopPlayerX
    bra @wall
@on_foot:
    ldx <zTemp00
    lda WallLeftPush,x
    clc
    adc OBJ_X
    cmp #$F0
    bcs @edge
    ldx OBJ_X
    phx
    sta OBJ_X
    stz OBJ_X_FRAC
    jsr StopPlayerX
    stz <zPlayerPush
    ldy #$00
    CALL RichterVecWall
    plx
    and #$FF
    beq @wall
    stx OBJ_X
    bra @wall
@edge:
    jsr PlayerAtRightEdge
@wall:
    lda #$01
@done:
    rts

; @original MovePlayerLeftOrWall 6A:6946
; WHAT IT DOES: A wall on his left, or his move left. HOW: PlayerWallLeft, MovePlayerLeft.
; Entry: cpu flags current. Exit: as the one that ran last.
MovePlayerLeftOrWall:
.a8
.i8
    jsr PlayerWallLeft
    beq @move
    rts
@move:
    jmp MovePlayerLeft

; @original PlayerXFromNextAlt 6A:694F
; WHAT IT DOES: As PlayerXFromNext (the original's second copy). HOW: Two stores.
; Entry: zTemp04-05. Exit: A zTemp05, N and Z from it. X, Y, C, V kept.
PlayerXFromNextAlt:
.a8
.i8
    lda <zTemp04
    sta OBJ_X_FRAC
    lda <zTemp05
    sta OBJ_X
    rts

; @original MovePlayerLeft 6A:695A
; WHAT IT DOES: His move left: stopped at X $10; before the screen's middle the camera scrolls back instead,
; down to the scroll's start (he is held at $80, or the scroll's rest goes to him).
; HOW: As MovePlayerRight, the other way: ScrollXMinHi the start; the sums and the negated scroll (0 - low byte and fraction)
; are 16-bit; exit flags as the original's (A the high byte, N and Z from it by xba or a reload; C, V the last add's).
; Entry: nothing. Exit: A, flags as the last step left them. X and Y kept. Clobbers zTemp00-05.
MovePlayerLeft:
.a8
.i8
    jsr PlayerNextX
    cmp #$10
    bcs @not_below
    jmp PlayerAtLeftEdge
@not_below:
    bne @not_edge
    jmp PlayerAtLeftEdge
@not_edge:
    jsr NextPastMiddle
    bcs PlayerXFromNextAlt
    jsr NextPastMiddleAmount
    lda ScrollXHiScreen
    cmp ScrollXMinHi
    bne @not_first
    lda ScrollXFrac
    ora ScrollX
    bne @scrolled
    bra PlayerXFromNextAlt
@not_first:
    jsr PlayerXPastMiddle
    bcc @scroll_all
    bra @hold
@scrolled:
    jsr PlayerXPastMiddle
    bcs @past
    lda ScrollX
    xba
    lda ScrollXFrac
    rep #$20
    .a16
    clc
    adc OBJ_VX
    sta <zTemp02
    sep #$20
    .a8
    lda #$FF
    adc ScrollXHiScreen
    cmp ScrollXMinHi
    beq @scroll_all
    bra @to_start
@past:
    lda ScrollX
    xba
    lda ScrollXFrac
    rep #$20
    .a16
    clc
    adc <zTemp00
    sta <zTemp02
    sep #$20
    .a8
    lda #$FF
    adc ScrollXHiScreen
    cmp ScrollXMinHi
    beq @hold
@to_start:
    lda ScrollX
    xba
    lda ScrollXFrac
    rep #$20
    .a16
    eor #$FFFF
    inc a
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X
    xba
    lda OBJ_X_FRAC
    rep #$20
    .a16
    clc
    adc <zTemp02
    sep #$20
    .a8
    sta OBJ_X_FRAC
    xba
    sta OBJ_X
    rts
@scroll_all:
    rep #$20
    .a16
    lda OBJ_VX
    sta ScrollStepX
    sep #$20
    .a8
    xba
    rts
@hold:
    lda #$80
    sta OBJ_X
    stz OBJ_X_FRAC
    rep #$20
    .a16
    lda <zTemp00
    sta ScrollStepX
    sep #$20
    .a8
    lda <zTemp01
    rts

; @original PlayerAtLeftEdge 6A:6A06
; WHAT IT DOES: Holds him at X $10. HOW: Two stores.
; Entry: nothing. Exit: A $10, N 0, Z 0. X, Y, C, V kept.
PlayerAtLeftEdge:
.a8
.i8
    lda #$10
    sta OBJ_X
    stz OBJ_X_FRAC
    rts

; ---- the routines of asm/rondo/object/camera.s the first conversion did not reach ----
.export PlayerDistanceSum, MovePlayerX, ScrollStepXFromPlayer, CameraModeCarried
.export CheckPlayerAtLevelEnd, CameraModeLeftWall, CameraModeVertical, MovePlayerYIfMovingGoTo
.export PlayerStopAtRightEdge, PlayerStopAtLeftEdge, PlayerXOnScreen, PlayerYFromNextWord
.export MovePlayerDown, PlayerYPastMiddle, CompareScrollWithBottomLimit, PlayerAtTop
.export PlayerYFromNext, MovePlayerUp

.segment "CODE"
.a8
.i8

; @original PlayerDistanceSum 6A:6557
; WHAT IT DOES: Takes the distance to the player and adds and subtracts fifteen bytes of the object fields to it. What
; the sum means is not known yet.
; HOW: A carry chain through all of them, set once before the last.
; Entry: X object. Exit: A the sum, N, Z, C and V from the last subtract. X and Y kept.
PlayerDistanceSum:
.a8
.i8
    CALL VecDistanceXToPlayer
    adc OBJ_ANIM_STEP+$10
    adc OBJ_ANIM_TIMER+$20
    adc OBJ_Y+34
    sbc OBJ_X_FRAC+$12
    sbc OBJ_Y+38
    adc OBJ_X+40
    adc OBJ_KIND+$15
    sbc OBJ_KIND+$16
    sbc OBJ_X_FRAC+$17
    adc OBJ_Y+96
    adc OBJ_KIND+$31
    sbc OBJ_X+100
    sbc OBJ_Y+102
    adc OBJ_WORK_A
    sec
    sbc OBJ_HURT_TIMER
    rts

; @original MovePlayerX 6A:659F
; WHAT IT DOES: Moves the player by its X speed.
; HOW: Adds the 8.8 speed (the word OBJ_VX) to position low and fraction made one 16-bit value, in one 16-bit add, with no
; carry into the high byte: the player stays on the screen. A the new low byte and N, Z from it by xba; C, V the add's.
; Entry: nothing. Exit: A position low, N, Z, C and V from its add. X and Y kept.
MovePlayerX:
.a8
.i8
    lda OBJ_X
    xba
    lda OBJ_X_FRAC
    rep #$20
    .a16
    clc
    adc OBJ_VX
    sep #$20
    .a8
    sta OBJ_X_FRAC
    xba
    sta OBJ_X
    rts

; @original ScrollStepXFromPlayer 6A:65E7
; WHAT IT DOES: Takes the player's X speed as the frame's scroll step.
; HOW: Copies the word in one 16-bit copy; A the high byte and N, Z from it by xba.
; Entry: nothing. Exit: A the high byte, N and Z from it. X, Y, C, V kept.
ScrollStepXFromPlayer:
.a8
.i8
    rep #$20
    .a16
    lda OBJ_VX
    sta ScrollStepX
    sep #$20
    .a8
    xba
    rts

; @original CameraModeCarried 6A:66C5
; WHAT IT DOES: The camera mode where the scroll follows what carries the player, not the player: moves the player on
; the screen, and takes the push as the scroll step unless bit 4 of zPlayerPush says it was already added to the
; speed.
; HOW: Zeroes both steps (words), MovePlayerYIfMoving, PlayerXOnScreen, copies the push words; A and N, Z the last read byte (zPushYHi) reloaded.
; Entry: cpu flags current. Exit: A and N, Z the last read; C and V as the moves left them; X and Y as the overlay
; left them.
CameraModeCarried:
.a8
.i8
    rep #$20
    .a16
    stz ScrollStepX
    stz ScrollStepY
    sep #$20
    .a8
    jsr MovePlayerYIfMoving
    jsr PlayerXOnScreen
    BBS_KEEP 4, <zPlayerPush, @at0
    rep #$20
    .a16
    lda <zPushXLo
    sta ScrollStepX
    lda <zPushYLo
    sta ScrollStepY
    sep #$20
    .a8
    lda <zPushYHi
@at0:
    rts

; @original CheckPlayerAtLevelEnd 6A:6701
; WHAT IT DOES: When the scroll is at the level's end and the player has walked into the last stretch of the screen,
; $C0 to $EB, sets the player's two exit fields.
; HOW: Compares the scroll's high byte with its limit, and the position with the range.
; Entry: nothing. Exit: A and flags as the last compare or load left them. X, Y, V kept.
CheckPlayerAtLevelEnd:
.a8
.i8
    lda ScrollXHiScreen
    cmp ScrollXMaxHi
    bne @at0
    lda OBJ_X
    cmp #$C0
    bcc @at0
    lda OBJ_X
    cmp #$EC
    bcs @at0
    lda #$FF
    sta OBJ_WORK_E
    lda #$20
    sta OBJ_WORK_F
@at0:
    rts

; @original CameraModeLeftWall 6A:6722
; WHAT IT DOES: The camera mode for a section the scroll does not leave to the left: right as in CameraModeFollow,
; left moves the player on the screen alone. A wall to the left pushes the player right by a table on how deep it
; went.
; HOW: Follows the speed's sign, or bits 2 and 1 of zPlayerPush at no speed, then the overlay's wall entry with Y 1; ScrollStepX
; zeroed as a word, OBJ_VX's zero test one 16-bit load (A is then the speed's low byte, zero on the path that goes on).
; Entry: cpu flags current. Exit: A and flags as the path taken left them; X and Y as the overlay left them or X the
; depth.
CameraModeLeftWall:
.a8
.i8
    jsr CheckPlayerAtLevelEnd
    jsr MovePlayerYIfMoving
    rep #$20
    .a16
    stz ScrollStepX
    lda OBJ_VX
    sep #$20
    .a8
    bne @at0
    TST_KEEP $04, <zPlayerPush
    bne @at1
    TST_KEEP $02, <zPlayerPush
    beq @at2
    jmp MovePlayerRightOrWall
@at2:
    rts
@at0:
    lda OBJ_VX+1
    bmi @at1
    jmp MovePlayerRightOrWall
@at1:
    ldy #$01
    CALL RichterVecWall
    beq @at3
    lda OBJ_STATE
    cmp #$03
    bne @at4
    lda OBJ_VY+1
    bpl @at5
    rts
@at5:
    jmp StopPlayerX
@at4:
    ldx <zTemp00
    lda WallLeftPush,x
    clc
    adc OBJ_X
    cmp #$F0
    bcs @at6
    sta OBJ_X
    stz OBJ_X_FRAC
    jmp StopPlayerX
@at6:
    jmp PlayerAtRightEdge
@at3:
    jsr PlayerNextX
    cmp #$10
    bcs @at7
    jmp PlayerAtLeftEdge
@at7:
    bne @at8
    jmp PlayerAtLeftEdge
@at8:
    jmp PlayerXFromNextAlt

; @original CameraModeVertical 6A:6A0F
; WHAT IT DOES: The camera mode for a section that scrolls up and down: the player moves on the screen along X, and
; the scroll follows it along Y. Going down it asks the overlay about the floor before and after moving.
; HOW: PlayerXOnScreen; ScrollStepY zeroed as a word; one 16-bit load of OBJ_VY: Z for the zero test (a Y speed of zero clears
; the Y scroll's fraction), then xba brings the high byte to A for the sign test (A and N as the original's). The first floor
; answer not zero means no move.
; Entry: cpu flags current. Exit: A and flags as the path taken left them.
CameraModeVertical:
.a8
.i8
    jsr PlayerXOnScreen
    rep #$20
    .a16
    stz ScrollStepY
    lda OBJ_VY
    sep #$20
    .a8
    bne @at0
    stz ScrollYFrac
@at0:
    xba
    bmi @at1
    CALL RichterVecFloor
    bne @at2
    jsr MovePlayerDown
    stz <zPlayerPush
    JUMP RichterVecFloor
@at2:
    rts
@at1:
    jmp MovePlayerUp

; @original MovePlayerYIfMovingGoTo 6A:6A39
; WHAT IT DOES: Goes to MovePlayerYIfMoving. Nothing in the kernel reaches it.
; HOW: One jump.
; Entry, exit: as MovePlayerYIfMoving.
MovePlayerYIfMovingGoTo:
.a8
.i8
    jmp MovePlayerYIfMoving

; @original PlayerStopAtRightEdge 6A:6A3C
; WHAT IT DOES: Stops the player at the right edge, for PlayerXOnScreen.
; HOW: Writes the position and zeroes the fraction.
; Entry: nothing. Exit: A $F0, N 1, Z 0. X, Y, C, V kept.
PlayerStopAtRightEdge:
.a8
.i8
    lda #$F0
PlayerStopAtRightEdge_at0:
    sta OBJ_X
    stz OBJ_X_FRAC
    rts

; @original PlayerStopAtLeftEdge 6A:6A45
; WHAT IT DOES: Stops the player at the left edge, for PlayerXOnScreen.
; HOW: The same write as PlayerStopAtRightEdge, with $10.
; Entry: nothing. Exit: A $10, N 0, Z 0. X, Y, C, V kept.
PlayerStopAtLeftEdge:
.a8
.i8
    lda #$10
    bra PlayerStopAtRightEdge_at0

; @original PlayerXOnScreen 6A:6A49
; WHAT IT DOES: Moves the player along X by its speed, on the screen alone, unless there is a wall, and keeps it
; between $10 and $EF.
; HOW: Follows the speed's sign, or bits 2 and 1 of zPlayerPush at no speed, through the wall checks; OBJ_VX one 16-bit load (Z, then
; xba for the sign); the move is one 16-bit add of the speed to the position low byte and fraction made one value (A the new low byte).
; Entry: cpu flags current. Exit: A and flags as the path taken left them.
PlayerXOnScreen:
.a8
.i8
    rep #$20
    .a16
    lda OBJ_VX
    sep #$20
    .a8
    beq @at0
    xba
    bmi @at1
@at4:
    jsr PlayerWallRight
    bne @at2
@at3:
    lda OBJ_X
    xba
    lda OBJ_X_FRAC
    rep #$20
    .a16
    clc
    adc OBJ_VX
    sep #$20
    .a8
    sta OBJ_X_FRAC
    xba
    sta OBJ_X
    cmp #$F0
    bcc :+
    jmp PlayerStopAtRightEdge
    :
    cmp #$10
    bcs :+
    jmp PlayerStopAtLeftEdge
    :
@at2:
    rts
@at1:
    jsr PlayerWallLeft
    beq @at3
    rts
@at0:
    TST_KEEP $04, <zPlayerPush
    bne @at1
    TST_KEEP $02, <zPlayerPush
    bne @at4
    rts

; @original PlayerYFromNextWord 6A:6A88
; WHAT IT DOES: Accepts the Y position worked out in zTemp04-06, with its high byte.
; HOW: Copies it to the position: the fraction a byte, zTemp05-06 one 16-bit copy into the word OBJ_Y; A reloaded as the high byte.
; Entry: zTemp04-06. Exit: A the high byte, N and Z from it. X, Y, C, V kept.
PlayerYFromNextWord:
.a8
.i8
    lda <zTemp04
    sta OBJ_Y_FRAC
    rep #$20
    .a16
    lda <zTemp05
    sta OBJ_Y
    sep #$20
    .a8
    lda <zTemp06
    rts

; @original MovePlayerDown 6A:6A98
; WHAT IT DOES: Moves the player down, or the scroll under it, as MovePlayerRight does to the right.
; HOW: The 16.8 next position in zTemp04-06 (the fraction a byte, zTemp05-06 the word OBJ_Y plus the speed's high byte and the carry, one
; 16-bit add), then as MovePlayerRight on the Y fields (16-bit sums and subtracts of the scroll's low byte and fraction; exit flags as there).
; Entry: nothing. Exit: A, flags as the last step left them. X and Y kept. Clobbers zTemp00-06.
MovePlayerDown:
.a8
.i8
    rep #$20
    .a16
    stz ScrollStepY
    sep #$20
    .a8
    lda OBJ_VY
    clc
    adc OBJ_Y_FRAC
    sta <zTemp04
    lda OBJ_VY+1
    rep #$20
    .a16
    and #$00FF
    adc OBJ_Y
    sta <zTemp05
    sep #$20
    .a8
    jsr NextPastMiddle
    bcs :+
    jmp PlayerYFromNextWord
    :
    lda ScrollY
    sta <zTemp03
    lda ScrollYHiScreen
    jsr CompareScrollWithBottomLimit
    bne :+
    jmp PlayerYFromNextWord
    :
    jsr NextPastMiddleAmount
    jsr PlayerYPastMiddle
    bcc @at0
    lda ScrollY
    xba
    lda ScrollYFrac
    rep #$20
    .a16
    clc
    adc OBJ_VY
    sta <zTemp02
    lda OBJ_VY
    sta <zTemp00
    sep #$20
    .a8
    lda #$00
    adc ScrollYHiScreen
    jsr CompareScrollWithBottomLimit
    bcc @at1
    bra @at2
@at0:
    lda ScrollY
    xba
    lda ScrollYFrac
    rep #$20
    .a16
    clc
    adc <zTemp00
    sta <zTemp02
    sep #$20
    .a8
    lda #$00
    adc ScrollYHiScreen
    jsr CompareScrollWithBottomLimit
    bcc @at3
@at2:
    lda ScrollY
    xba
    lda ScrollYFrac
    rep #$20
    .a16
    pha
    lda ScrollYMax
    and #$00FF
    xba
    sec
    sbc 1,s
    sta ScrollStepY
    pla
    lda <zTemp04
    sec
    sbc ScrollStepY
    sep #$20
    .a8
    sta OBJ_Y_FRAC
    xba
    sta OBJ_Y
    rts
@at3:
    lda #$80
    sta OBJ_Y
    stz OBJ_Y_FRAC
@at1:
    rep #$20
    .a16
    lda <zTemp00
    sta ScrollStepY
    sep #$20
    .a8
    lda <zTemp01
    rts

; @original PlayerYPastMiddle 6A:6B3D
; WHAT IT DOES: Says whether the player is at the screen's middle or past it, along Y.
; HOW: As PlayerXPastMiddle.
; Entry: nothing. Exit: as NextPastMiddle.
PlayerYPastMiddle:
.a8
.i8
    lda OBJ_Y
    cmp #$80
    bcs @at0
    rts
@at0:
    beq @at1
    rts
@at1:
    lda OBJ_Y_FRAC
    bne @at2
    rts
@at2:
    sec
    rts

; @original CompareScrollWithBottomLimit 6A:6B50
; WHAT IT DOES: Compares a vertical scroll position with the section's bottom limit.
; HOW: A and zTemp03 made one 16-bit value (high, low), one 16-bit compare with the word ScrollYMax; Z and C are the original's (its only
; readers are MovePlayerDown's bne and bcc); A and N differ (nothing reads them).
; Entry: A high, zTemp03 low. Exit: A and N, Z, C from the last compare. X, Y, V kept.
CompareScrollWithBottomLimit:
.a8
.i8
    xba
    lda <zTemp03
    rep #$20
    .a16
    cmp ScrollYMax
    sep #$20
    .a8
    rts

; @original PlayerAtTop 6A:6B5B
; WHAT IT DOES: Puts the player at the top of the map.
; HOW: Zeroes its Y position: the fraction a byte, OBJ_Y one 16-bit store of zero.
; Entry: nothing. Exit: all registers and flags kept.
PlayerAtTop:
.a8
.i8
    stz OBJ_Y_FRAC
    rep #$20
    .a16
    stz OBJ_Y
    sep #$20
    .a8
    rts

; @original PlayerYFromNext 6A:6B65
; WHAT IT DOES: Accepts the Y position worked out in zTemp04-05.
; HOW: Copies it to the position.
; Entry: zTemp04-05. Exit: A zTemp05, N and Z from it. X, Y, C, V kept.
PlayerYFromNext:
.a8
.i8
    lda <zTemp04
    sta OBJ_Y_FRAC
    lda <zTemp05
    sta OBJ_Y
    rts

; @original MovePlayerUp 6A:6B70
; WHAT IT DOES: Moves the player up, or the scroll under it, as MovePlayerLeft does to the left, and stops the player
; at the top of the map if it would pass it.
; HOW: The next position (the word OBJ_VY added to the position low byte and fraction made one value, one 16-bit add; Z of the high byte
; zTemp05 reloaded for the zero test, C the add's), then as MovePlayerLeft on the Y fields.
; Entry: nothing. Exit: A, flags as the last step left them. X and Y kept. Clobbers zTemp00-05.
MovePlayerUp:
.a8
.i8
    lda OBJ_Y
    xba
    lda OBJ_Y_FRAC
    rep #$20
    .a16
    clc
    adc OBJ_VY
    sta <zTemp04
    sep #$20
    .a8
    lda <zTemp05
    bne :+
    jmp PlayerAtTop
    :
    bcs :+
    jmp PlayerAtTop
    :
    jsr NextPastMiddle
    bcc :+
    jmp PlayerYFromNext
    :
    jsr NextPastMiddleAmount
    lda ScrollYHiScreen
    cmp ScrollYMinHi
    bne @at0
    lda ScrollYFrac
    ora ScrollY
    bne @at1
    jmp PlayerYFromNext
@at0:
    jsr PlayerYPastMiddle
    bcc @at2
    bra @at3
@at1:
    jsr PlayerYPastMiddle
    bcs @at4
    lda ScrollY
    xba
    lda ScrollYFrac
    rep #$20
    .a16
    clc
    adc OBJ_VY
    sta <zTemp02
    sep #$20
    .a8
    lda #$FF
    adc ScrollYHiScreen
    cmp ScrollYMinHi
    beq @at2
    bra @at5
@at4:
    lda ScrollY
    xba
    lda ScrollYFrac
    rep #$20
    .a16
    clc
    adc <zTemp00
    sta <zTemp02
    sep #$20
    .a8
    lda #$FF
    adc ScrollYHiScreen
    cmp ScrollYMinHi
    beq @at3
@at5:
    lda ScrollY
    xba
    lda ScrollYFrac
    rep #$20
    .a16
    eor #$FFFF
    inc a
    sta ScrollStepY
    sep #$20
    .a8
    lda OBJ_Y
    xba
    lda OBJ_Y_FRAC
    rep #$20
    .a16
    clc
    adc ScrollStepY
    sep #$20
    .a8
    sta OBJ_Y_FRAC
    xba
    sta OBJ_Y
    rts
@at2:
    rep #$20
    .a16
    lda OBJ_VY
    sta ScrollStepY
    sep #$20
    .a8
    xba
    rts
@at3:
    lda #$80
    sta OBJ_Y
    stz OBJ_Y_FRAC
    rep #$20
    .a16
    lda <zTemp00
    sta ScrollStepY
    sep #$20
    .a8
    lda <zTemp01
    rts

