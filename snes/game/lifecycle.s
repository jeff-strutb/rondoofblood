; Emptying object slots: asm/rondo/object/lifecycle.s's ClearEnemySlots converted for the SA-1. The file's other three routines
; (ClearObjectInY, ClearObject, ClearObjectExceptPlace) are already converted in snes/game/objects_b.s and snes/game/objects.s and are not
; written twice.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.

.p816
.include "state.inc"

.export ClearEnemySlots

.segment "CODE"
.a8
.i8

; @original ClearEnemySlots 69:5A8D
; WHAT IT DOES: Empties every object slot from $10 to $53, the slots below $10
; staying: the player and what travels with it.
; HOW: ClearObject in a loop.
; Entry: nothing. Exit: X kept, N and Z from X, C 1. A and Y kept.
ClearEnemySlots:
.a8
.i8
    phx
    ldx #$10
@at0:
    CALL ClearObject
    inx
    cpx #$54
    bcc @at0
    plx
    rts

