; asm/rondo/system/stage_steps.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export StageWalkOutScroll, StageShowAndStep, StageStopAndStep, StageLeaveByRoute, StagePauseCdThenStock, StageStockCheck
.export StageStockTake, StageStockWait, StageWaitThenStepTwo


.segment "CODE"
.a8
.i8

; @original StageLeaveByRoute 6B:8720
; WHAT IT DOES: Keeps the route in zField8C, ends the mode, holds the display two frames and hides the player.
; HOW: Stores and an INC.
; Entry: A the route. Exit: A 2, N 0, Z 0. X, Y, C, V kept.
StageLeaveByRoute:
.a8
.i8
    sta zField8C
    inc zModeDone
    lda #$02
    sta zDisplayDelay
    stz OBJ_FRAME
    rts

; The walk-out's three two-byte tables, by route.
; @disc bytes WalkScrollStepByRoute 6B:843C 2
; @disc bytes WalkPlayerStepByRoute 6B:843E 2
; @disc bytes WalkStopXByRoute 6B:8440 2

; @original StageWalkOutScroll 6B:848D
; WHAT IT DOES: A frame of walking the player out of a cleared room: the scroll stepped by the route's direction, the
; player moved with it, the camera and objects run; at the route's stop the scroll halts and the next step comes.
; HOW: (zField8C - 1) AND 1 picks the route; the tables into entry 0's X step and the player's X; StageCameraStep and
; StepScrollAndRunObjects; the X compared with WalkStopXByRoute. The player's X low is the low byte of the word OBJ_X (byte data: the
; add does not carry into the high byte). 16-bit: ScrollStepX is stored as one word (the step in B, 0 in A, one 16-bit store); A and the
; flags it differs in are dead (the next instructions load A). Also 16-bit: ScrollStepX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: walking: A the player's X, N, Z and C from the compare, Y the route; stopped: N and Z from
; zField85's INC.
StageWalkOutScroll:
.a8
.i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda WalkScrollStepByRoute,y
    xba
    lda #$00
    rep #$20
.a16
    sta ScrollStepX             ; the word: the step in the high byte, the low byte 0
    sep #$20
.a8
    stz ScrollXFrac
    lda OBJ_X
    clc
    adc WalkPlayerStepByRoute,y
    sta OBJ_X
    CALL StageCameraStep
    CALL StepScrollAndRunObjects
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X
    cmp WalkStopXByRoute,y
    beq StageWalkOutScroll_at0
    rts
StageWalkOutScroll_at0:
    CALL StageScrollSpeedsOff
    stz ScrollStepX+1
    inc <zField85
    rts

; @original StageShowAndStep 6B:850A
; WHAT IT DOES: The player placed anew with his start frame, the next step.
; HOW: The player's $A003, StageShowStartFrame, INC zField85.
; Entry: nothing. Exit: N and Z from zField85's INC; the rest as StageShowStartFrame left them.
StageShowAndStep:
.a8
.i8
    CALL MariaVecStart
    CALL StageShowStartFrame
    inc <zField85
    rts

; @original StageStopAndStep 6B:868C
; WHAT IT DOES: The scroll stopped, a frame of the objects, the next step.
; HOW: The $80C5 and $8A4F calls, INC zField85.
; Entry: nothing. Exit: N and Z from zField85's INC; the rest as the objects left them.
StageStopAndStep:
.a8
.i8
    CALL StageScrollSpeedsOff
    CALL StepScrollAndRunObjects
    inc <zField85
    rts

; @original StagePauseCdThenStock 6B:87F3
; WHAT IT DOES: Pauses the CD, retrying while the card reports an error, then takes a life (StageStockTake), or with
; none left sets zModeDone $80.
; HOW: CALL BiosCdPause (hardware) until A is zero; LDA zStock, BNE to StageStockTake.
; Entry: X as the card takes it. Exit: with stock as StageStockTake; else A $80, N 1, Z 0.
StagePauseCdThenStock:
.a8
.i8
    CALL BiosCdPause
    tax
    bne StagePauseCdThenStock
    lda <zStock
    bne StageStockTake
    lda #$80
    sta <zModeDone
    rts

; @original StageStockCheck 6B:8802
; WHAT IT DOES: With no stock left goes straight to the wait; else step 2.
; HOW: LDA zStock, BEQ to StageStockWait.
; Entry: nothing. Exit: stock 0: as StageStockWait; else A 2, N 0, Z 0.
StageStockCheck:
.a8
.i8
    lda <zStock
    beq StageStockWait
    lda #$02
    sta <zField80
    rts

; @original StageStockTake 6B:880B
; WHAT IT DOES: Takes one from the stock, in decimal, then StageStockWait.
; HOW: SED, SEC, SBC #1, CLD; running into StageStockWait.
; Entry: A the stock. Exit: as StageStockWait, C 1 when the stock was not zero.
StageStockTake:
.a8
.i8
    sed
    sec
    sbc #$01
    cld
    sta <zStock

; @original StageStockWait 6B:8812
; WHAT IT DOES: Starts the wait after a death: $60 frames in zWaitTimer3, the next step.
; HOW: A store and an INC of zField80.
; Entry: nothing. Exit: A $60, N and Z from zField80's INC. X, Y, C, V kept.
StageStockWait:
.a8
.i8
    lda #$60
    sta <zWaitTimer3
    inc <zField80
    rts

; @original StageWaitThenStepTwo 6B:8819
; WHAT IT DOES: Counts zWaitTimer3 down; when it runs out, step 2.
; HOW: DEC, BEQ.
; Entry: nothing. Exit: counting: N and Z from the DEC; else A 2, N 0, Z 0. X, Y, C, V kept.
StageWaitThenStepTwo:
.a8
.i8
    dec <zWaitTimer3
    beq StageWaitThenStepTwo_at0
    rts
StageWaitThenStepTwo_at0:
    lda #$02
    sta <zField80
    rts
