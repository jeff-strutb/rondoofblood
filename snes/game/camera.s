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
.import CameraModeVertical, CameraModeLeftWall, CameraModeCarried
.import WallLeftPush

.segment "CODE"
.a8
.i8

; @original VecPlayerAndCameraFrame 69:40D8
; WHAT IT DOES: The kernel's vector to PlayerAndCameraFrame. HOW: A jump. Entry, exit: as PlayerAndCameraFrame.
VecPlayerAndCameraFrame:
    jmp PlayerAndCameraFrame

; @original SoundIfOnFirstScreen 6A:6589
; WHAT IT DOES: Sounds a command only while the object is on the first screen (X and Y high bytes 0).
; HOW: OBJ_X and OBJ_Y's high bytes by the slot doubled (Y and the flags kept meanwhile); VecSoundCommand.
; Entry: A command, X object. Exit, not played: A the command, N and Z from it, C and V kept. Exit, played: as
; VecSoundCommand with the command's flags.
SoundIfOnFirstScreen:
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
    jmp VecSoundCommand

; @original StopPlayerX 6A:6598
; WHAT IT DOES: His X speed 0. HOW: OBJ_VX's two bytes.
; Entry: nothing. Exit: all registers and flags kept.
StopPlayerX:
    stz OBJ_VX
    stz OBJ_VX+1
    rts

; @original MovePlayerY 6A:65B3
; WHAT IT DOES: Moves him by his Y speed (fraction, position, sign); above the map's top he is put at Y 0
; unless he may leave it.
; HOW: OBJ_Y_FRAC and OBJ_Y's bytes in turn as the original (its last add's flags are the exit's).
; Entry: nothing. Exit: A the position's high byte, or PlayerMayLeaveTop if it was read; flags from the add,
; or the load.
MovePlayerY:
    lda OBJ_VY
    clc
    adc OBJ_Y_FRAC
    sta OBJ_Y_FRAC
    lda OBJ_VY+1
    adc OBJ_Y
    sta OBJ_Y
    lda OBJ_VY+1
    bmi @down
    lda #$00                    ; the original's CLA: the carry kept
    bra @high
@down:
    lda #$FF
@high:
    adc OBJ_Y+1
    sta OBJ_Y+1
    bpl @done
    lda PlayerMayLeaveTop
    bne @done
    stz OBJ_Y
    stz OBJ_Y+1
    stz OBJ_Y_FRAC
@done:
    rts

; @original MovePlayerYIfMoving 6A:65F4
; WHAT IT DOES: With a Y speed, moves him and, going down, puts him on the floor.
; HOW: MovePlayerY, the player program's floor (RichterVecFloor).
; Entry: nothing. Exit, not moving: A zero, Z set. Moving up: A the speed's high byte, N set. Down: as the floor.
MovePlayerYIfMoving:
    lda OBJ_VY
    ora OBJ_VY+1
    beq @done
    jsr MovePlayerY
    lda OBJ_VY+1
    bmi @done
    jmp RichterVecFloor
@done:
    rts

; @original PlayerAndCameraFrame 6A:6608
; WHAT IT DOES: His move for the frame: the pushes added to his speeds for the frame only (bit 4 X, bit 5 Y,
; which also takes the anchor object's Y fraction), a push with bit 3 lifting him with the scroll instead of
; the camera's mode; then the player program's step after moving, and the seven push bytes cleared.
; HOW: OBJ_VX and OBJ_VY kept on the stack and put back; the pushes as words (zPushX, zPushY); bits of
; zPlayerPush (A and the flags are free at each test); CameraModeDispatch.
; Entry: nothing. Exit: A and Y as the overlay leaves them, V too, X 7, N 0, Z 1, C 1.
PlayerAndCameraFrame:
    lda OBJ_VX
    pha
    lda OBJ_VX+1
    pha
    lda OBJ_VY
    pha
    lda OBJ_VY+1
    pha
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
    stz ScrollStepY
    lda <zPushYHi
    sta ScrollStepY+1
    eor #$FF
    inc a
    clc
    adc OBJ_Y
    sta OBJ_Y
    bra @moved
@camera:
    jsr CameraModeDispatch
@moved:
    pla
    sta OBJ_VY+1
    pla
    sta OBJ_VY
    pla
    sta OBJ_VX+1
    pla
    sta OBJ_VX
    jsr RichterVecApplyMove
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
    lda CameraMode
    asl a
    tax
    jmp (CameraModeHandlers,x)

; The camera modes' handlers, as the disc's table at $6689 holds them (gamedata.py checks its words).
CameraModeHandlers:
    .addr CameraModeFollow, CameraModeVertical, CameraModeFollow, CameraModeFollow, CameraModeLeftWall
    .addr CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow
    .addr CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow
    .addr CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow
    .addr CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeCarried, CameraModeVertical
    .addr CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow, CameraModeFollow

; @original PlayerNextX 6A:66EF
; WHAT IT DOES: Where his X goes by his speed: fraction and low byte into zTemp04-05.
; HOW: OBJ_VX's bytes added to OBJ_X_FRAC and OBJ_X's low byte.
; Entry: nothing. Exit: A zTemp05, N, Z, C, V from its add. X and Y kept.
PlayerNextX:
    lda OBJ_VX
    clc
    adc OBJ_X_FRAC
    sta <zTemp04
    lda OBJ_VX+1
    adc OBJ_X
    sta <zTemp05
    rts

; @original CameraModeFollow 6A:678E
; WHAT IT DOES: The camera following him: his Y move, no X scroll yet; moving, he moves left or right (or
; meets a wall); still, a push with bit 2 or 1 moves him left or right.
; HOW: MovePlayerYIfMoving; OBJ_VX as one quantity; zPlayerPush's bits (the original's TST, A kept).
; Entry: cpu flags current. Exit: A and flags as the path taken left them.
CameraModeFollow:
    jsr MovePlayerYIfMoving
    stz ScrollStepX
    stz ScrollStepX+1
    lda OBJ_VX+1
    ora OBJ_VX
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
    ldy #$00
    jsr RichterVecWall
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
    jsr RichterVecWall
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
    jsr PlayerWallRight
    beq @move
    rts
@move:
    jmp MovePlayerRight

; @original PlayerXFromNext 6A:680C
; WHAT IT DOES: His X fraction and low byte from zTemp04-05.
; HOW: Two stores. Entry: zTemp04-05. Exit: A zTemp05, N and Z from it. X, Y, C, V kept.
PlayerXFromNext:
    lda <zTemp04
    sta OBJ_X_FRAC
    lda <zTemp05
    sta OBJ_X
    rts

; @original MovePlayerRight 6A:6817
; WHAT IT DOES: His move right: stopped at X $F0; past the screen's middle the camera scrolls instead, up to
; the scroll's limit (he is held at $80, or the scroll's rest goes to him).
; HOW: PlayerNextX, NextPastMiddle, CompareScrollWithRightLimit; ScrollStepX the scroll's step; ScrollX,
; ScrollXFrac and ScrollXHiScreen the level's scroll, a byte at a time as the original.
; Entry: nothing. Exit: A, flags as the last step left them. X and Y kept. Clobbers zTemp00-05.
MovePlayerRight:
    stz ScrollStepX
    stz ScrollStepX+1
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
    lda OBJ_VX
    sta <zTemp00
    clc
    adc ScrollXFrac
    sta <zTemp02
    lda OBJ_VX+1
    sta <zTemp01
    adc ScrollX
    sta <zTemp03
    lda #$00                    ; CLA: the carry kept
    adc ScrollXHiScreen
    jsr CompareScrollWithRightLimit
    bcc @scroll
    bra @to_limit
@was_before:
    lda <zTemp00
    clc
    adc ScrollXFrac
    sta <zTemp02
    lda <zTemp01
    adc ScrollX
    sta <zTemp03
    lda #$00
    adc ScrollXHiScreen
    jsr CompareScrollWithRightLimit
    bcc @hold
@to_limit:
    lda #$00
    sec
    sbc ScrollXFrac
    sta ScrollStepX
    lda ScrollXMaxLo
    sbc ScrollX
    sta ScrollStepX+1
    lda <zTemp04
    sec
    sbc ScrollStepX
    sta OBJ_X_FRAC
    lda <zTemp05
    sbc ScrollStepX+1
    sta OBJ_X
    rts
@hold:
    lda #$80
    sta OBJ_X
    stz OBJ_X_FRAC
@scroll:
    lda <zTemp00
    sta ScrollStepX
    lda <zTemp01
    sta ScrollStepX+1
    rts

; @original PlayerAtRightEdge 6A:68AF
; WHAT IT DOES: Holds him at X $F0. HOW: Two stores.
; Entry: nothing. Exit: A $F0, N 1, Z 0. X, Y, C, V kept.
PlayerAtRightEdge:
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
; HOW: zTemp04-05 less $8000, a byte at a time.
; Entry: zTemp04-05. Exit: A zTemp01, N, Z, C, V from its subtract. X and Y kept.
NextPastMiddleAmount:
    lda <zTemp04
    sec
    sbc #$00
    sta <zTemp00
    lda <zTemp05
    sbc #$80
    sta <zTemp01
    rts

; @original CompareScrollWithRightLimit 6A:68EA
; WHAT IT DOES: The scroll (A high, zTemp03 low) against its limit along X.
; HOW: ScrollXMaxHi, then ScrollXMaxLo.
; Entry: A high, zTemp03 low. Exit: A and N, Z, C from the last compare. X, Y, V kept.
CompareScrollWithRightLimit:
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
    ldy #$01
    jsr RichterVecWall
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
    jsr RichterVecWall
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
    jsr PlayerWallLeft
    beq @move
    rts
@move:
    jmp MovePlayerLeft

; @original PlayerXFromNextAlt 6A:694F
; WHAT IT DOES: As PlayerXFromNext (the original's second copy). HOW: Two stores.
; Entry: zTemp04-05. Exit: A zTemp05, N and Z from it. X, Y, C, V kept.
PlayerXFromNextAlt:
    lda <zTemp04
    sta OBJ_X_FRAC
    lda <zTemp05
    sta OBJ_X
    rts

; @original MovePlayerLeft 6A:695A
; WHAT IT DOES: His move left: stopped at X $10; before the screen's middle the camera scrolls back instead,
; down to the scroll's start (he is held at $80, or the scroll's rest goes to him).
; HOW: As MovePlayerRight, the other way: ScrollXMinHi the start.
; Entry: nothing. Exit: A, flags as the last step left them. X and Y kept. Clobbers zTemp00-05.
MovePlayerLeft:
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
    lda OBJ_VX
    clc
    adc ScrollXFrac
    sta <zTemp02
    lda OBJ_VX+1
    adc ScrollX
    sta <zTemp03
    lda #$FF
    adc ScrollXHiScreen
    cmp ScrollXMinHi
    beq @scroll_all
    bra @to_start
@past:
    lda <zTemp00
    clc
    adc ScrollXFrac
    sta <zTemp02
    lda <zTemp01
    adc ScrollX
    sta <zTemp03
    lda #$FF
    adc ScrollXHiScreen
    cmp ScrollXMinHi
    beq @hold
@to_start:
    lda #$00
    sec
    sbc ScrollXFrac
    sta ScrollStepX
    lda #$00                    ; CLA: the borrow kept
    sbc ScrollX
    sta ScrollStepX+1
    lda OBJ_X_FRAC
    clc
    adc <zTemp02
    sta OBJ_X_FRAC
    lda OBJ_X
    adc <zTemp03
    sta OBJ_X
    rts
@scroll_all:
    lda OBJ_VX
    sta ScrollStepX
    lda OBJ_VX+1
    sta ScrollStepX+1
    rts
@hold:
    lda #$80
    sta OBJ_X
    stz OBJ_X_FRAC
    lda <zTemp00
    sta ScrollStepX
    lda <zTemp01
    sta ScrollStepX+1
    rts

; @original PlayerAtLeftEdge 6A:6A06
; WHAT IT DOES: Holds him at X $10. HOW: Two stores.
; Entry: nothing. Exit: A $10, N 0, Z 0. X, Y, C, V kept.
PlayerAtLeftEdge:
    lda #$10
    sta OBJ_X
    stz OBJ_X_FRAC
    rts
