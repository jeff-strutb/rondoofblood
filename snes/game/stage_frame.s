; asm/rondo/system/stage_frame.s converted for the SA-1. Conventions: snes/game/player_input.s's head; snes/game/CONVENTIONS.md.

.p816
.include "state.inc"

.export StepScrollAndRunObjects

.segment "CODE"
.a8
.i8

; @original StepScrollAndRunObjects 6B:8A4F
; WHAT IT DOES: Finishes a stage's frame set-up: steps the stream with the scroll, maps the
; object banks, and runs the stage's objects.
; HOW: Calls the overlay's scroll step ($8A36), then jumps to the code at $A000 of the object bank, RunObjects (the
; listing gives its address the name CopyTileBlockToVram, another overlay's code at the same address), which returns to the
; caller. The original's mapping of the bank pair 8 above the RAM base bank (ADC, TAM #$20, INC A, TAM #$40) is the
; hardware's bank mapping: not written (snes/game/hw/stage_frame.txt).
; Every stage overlay holds the same code here.
; Entry: X the caller's. Exit: as RunObjects.
StepScrollAndRunObjects:
.a8
.i8
    CALL StageScrollStep
    JUMP RunObjectsFor              ; the stage's own object bank at $A000 (object_banks.s)
