; asm/rondo/system/stage_mode.s converted for the SA-1. Conventions: snes/game/player_input.s's head; snes/game/CONVENTIONS.md.

.p816
.include "state.inc"

.export StageWaitTimerStep, StageWaitTimerToStep2

.segment "CODE"
.a8
.i8

; @original StageWaitTimerStep 6B:8823
; WHAT IT DOES: Counts a wait down and, when it reaches zero, moves the stage on one step.
; HOW: zWaitTimer3 down by one; when that gives zero, zField80 up by one.
; Entry: nothing. Exit: N and Z from the byte last changed. A, X, Y, C and V kept.
StageWaitTimerStep:
.a8
.i8
    dec <zWaitTimer3
    beq StageWaitTimerStep_at0
    rts
StageWaitTimerStep_at0:
    inc <zField80
    rts

; @original StageWaitTimerToStep2 6B:8819
; WHAT IT DOES: Counts a wait down and, when it reaches zero, sets the stage's step to 2.
; HOW: zWaitTimer3 down by one; when that gives zero, zField80 is set to 2.
; Entry: nothing. Exit: N and Z from the byte last handled (the count, or the 2 stored). A is 2
; when the count reached zero, else kept. X, Y, C and V kept.
StageWaitTimerToStep2:
.a8
.i8
    dec <zWaitTimer3
    beq StageWaitTimerToStep2_at0
    rts
StageWaitTimerToStep2_at0:
    lda #$02
    sta <zField80
    rts
