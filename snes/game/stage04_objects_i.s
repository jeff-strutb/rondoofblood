; Stage 4's (the overlay of sectors 07DA-07E0) object handlers: asm/rondo/object/stage04_objects_i.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). This file touches no word of an object itself.

.p816
.include "state.inc"
.include "huc.inc"

.export FallStep07DE

.segment "CODE"
.a8
.i8

; @disc load stage 4

; @original FallStep07DE 71:C00E
; WHAT IT DOES: Falls without the speed limit and moves.
; HOW: ApplyGravityUnlimited and a tail jump to ApplyVelocity.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallStep07DE:
    .a8
    .i8
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity
