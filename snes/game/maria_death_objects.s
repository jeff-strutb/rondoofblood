; Maria's death objects frame: asm/rondo/object/maria_death_objects.s converted for the SA-1 (3 routines). Conventions: snes/game/player_input.s's head.

.p816
.include "state.inc"

.export MariaVecRunObjects, MariaVecDeathObjects, MariaDeathObjects

.segment "CODE"
.a8
.i8


; @original MariaVecRunObjects 6D:A009
; WHAT IT DOES: Her overlay's vector to the run of her objects.
; HOW: One jump.
; Entry, exit: as MariaRunObjects.
MariaVecRunObjects:
.a8
.i8
    JUMP MariaRunObjects

; @original MariaVecDeathObjects 6D:A00F
; WHAT IT DOES: Her overlay's vector to her death's objects frame.
; HOW: One jump.
; Entry, exit: as MariaDeathObjects.
MariaVecDeathObjects:
.a8
.i8
    jmp MariaDeathObjects

; @original MariaDeathObjects 6E:C39F
; WHAT IT DOES: The frame of her death's objects: her death's frame, the player's and the camera's frame, then the
; run of her objects.
; HOW: MariaDeathFrame, PlayerAndCameraFrame (through the kernel's vector at $40D8), MariaRunObjects.
; Entry: nothing. Exit: nothing its callers read (the stage programs, through PlayerProgramDeathObjects, write A, X, Y
; and the flags first).
MariaDeathObjects:
.a8
.i8
    CALL MariaDeathFrame
    CALL VecPlayerAndCameraFrame
    CALL MariaRunObjects
    rts
