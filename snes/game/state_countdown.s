; Original asm/rondo/object/state_countdown.s converted for the SA-1: the eight countdown steps that wait out an object's timer
; and then move its state or step byte on. See snes/game/player_input.s's head for the conventions.

.p816
.include "state.inc"

.export CountdownNextStepA
.export CountdownNextStateA
.export CountdownNextStateB
.export CountdownNextStepB
.export CountdownNextStateC
.export CountdownNextStateD
.export CountdownNextStateE
.export CountdownNextStepC

.segment "CODE"
.a8
.i8

; @original CountdownNextStepA 70:B526
; WHAT IT DOES: Waits out the object's timer (OBJ_WORK_D) and then moves it on: once the timer has
; run down, the object's step byte (OBJ_SUBSTATE) goes up by one.
; HOW: Counts the timer down; if it is not zero it stops, otherwise it adds one to OBJ_SUBSTATE.
; Entry: X object. Exit: N and Z from the last byte written; A, X, Y, C and V kept.
CountdownNextStepA:
.a8
.i8
    dec OBJ_WORK_D,x
    bne CountdownNextStepA_at0
    inc OBJ_SUBSTATE,x
CountdownNextStepA_at0:
    rts

; @original CountdownNextStateA 70:B209
; WHAT IT DOES: Waits out the object's timer (OBJ_WORK_E) and then moves it on: once the timer has
; run down, the object's state byte (the index into its handler table) goes up by one.
; HOW: Counts the timer down; if it is not zero it stops, otherwise it adds one to OBJ_STATE.
; Entry: X object. Exit: N and Z from the last byte written; A, X, Y, C and V kept.
CountdownNextStateA:
.a8
.i8
    dec OBJ_WORK_E,x
    bne CountdownNextStateA_at0
    inc OBJ_STATE,x
CountdownNextStateA_at0:
    rts

; @original CountdownNextStateB 70:B732
; WHAT IT DOES: Waits out the object's timer (OBJ_WORK_D) and then moves it on: once the timer has
; run down, the object's state byte (the index into its handler table) goes up by one.
; HOW: Counts the timer down; if it is not zero it stops, otherwise it adds one to OBJ_STATE.
; Entry: X object. Exit: N and Z from the last byte written; A, X, Y, C and V kept.
CountdownNextStateB:
.a8
.i8
    dec OBJ_WORK_D,x
    bne CountdownNextStateB_at0
    inc OBJ_STATE,x
CountdownNextStateB_at0:
    rts

; @original CountdownNextStepB 71:C45E
; WHAT IT DOES: Waits out the object's timer (OBJ_WORK_G) and then moves it on: once the timer has
; run down, the object's step byte (OBJ_SUBSTATE) goes up by one.
; HOW: Counts the timer down; if it is not zero it stops, otherwise it adds one to OBJ_SUBSTATE.
; Entry: X object. Exit: N and Z from the last byte written; A, X, Y, C and V kept.
CountdownNextStepB:
.a8
.i8
    dec OBJ_WORK_G,x
    bne CountdownNextStepB_at0
    inc OBJ_SUBSTATE,x
CountdownNextStepB_at0:
    rts

; @original CountdownNextStateC 70:B811
; WHAT IT DOES: Waits out the object's timer (OBJ_WORK_D) and then moves it on: once the timer has
; run down, the object's state byte (the index into its handler table) goes up by one.
; HOW: Counts the timer down; if it is not zero it stops, otherwise it adds one to OBJ_STATE.
; Entry: X object. Exit: N and Z from the last byte written; A, X, Y, C and V kept.
CountdownNextStateC:
.a8
.i8
    dec OBJ_WORK_D,x
    bne CountdownNextStateC_at0
    inc OBJ_STATE,x
CountdownNextStateC_at0:
    rts

; @original CountdownNextStateD 70:BEFA
; WHAT IT DOES: Waits out the object's timer (OBJ_WORK_G) and then moves it on: once the timer has
; run down, the object's state byte (the index into its handler table) goes up by one.
; HOW: Counts the timer down; if it is not zero it stops, otherwise it adds one to OBJ_STATE.
; Entry: X object. Exit: N and Z from the last byte written; A, X, Y, C and V kept.
CountdownNextStateD:
.a8
.i8
    dec OBJ_WORK_G,x
    bne CountdownNextStateD_at0
    inc OBJ_STATE,x
CountdownNextStateD_at0:
    rts

; @original CountdownNextStateE 70:B901
; WHAT IT DOES: Waits out the object's timer (OBJ_WORK_D) and then moves it on: once the timer has
; run down, the object's state byte (the index into its handler table) goes up by one.
; HOW: Counts the timer down; if it is not zero it stops, otherwise it adds one to OBJ_STATE.
; Entry: X object. Exit: N and Z from the last byte written; A, X, Y, C and V kept.
CountdownNextStateE:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @done
    inc OBJ_STATE,x
@done:
    rts

; @original CountdownNextStepC 71:C020
; WHAT IT DOES: Waits out the object's timer (OBJ_WORK_G) and then moves it on: once the timer has
; run down, the object's step byte (OBJ_SUBSTATE) goes up by one.
; HOW: Counts the timer down; if it is not zero it stops, otherwise it adds one to OBJ_SUBSTATE.
; Entry: X object. Exit: N and Z from the last byte written; A, X, Y, C and V kept.
CountdownNextStepC:
.a8
.i8
    dec OBJ_WORK_G,x
    bne CountdownNextStepC_at1
CountdownNextStepC_at0:
    inc OBJ_SUBSTATE,x
CountdownNextStepC_at1:
    rts
