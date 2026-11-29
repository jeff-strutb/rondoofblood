; @routine 07DD:00E FallStep07DE
; @run 71:C00E
; WHAT IT DOES: Falls without the speed limit and moves.
; HOW: ApplyGravityUnlimited and a tail jump to ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallStep07DE:
    jsr VecApplyGravityUnlimited
    jmp VecApplyVelocity
