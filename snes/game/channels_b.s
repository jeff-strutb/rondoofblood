; More of the script slots' starts: asm/rondo/system/channels.s's StartScriptSlotKind2 and
; StartScriptSlotKind4, converted for the SA-1 (beside snes/game/channels.s). Conventions:
; snes/game/player_input.s's head.

.p816
.include "state.inc"

.export StartScriptSlotKind2, StartScriptSlotKind4

.import ClearScriptSlot, SetScriptSlotKindAndScript

.segment "CODE"
.a8
.i8

; @original StartScriptSlotKind2 69:553C
; WHAT IT DOES: Starts a script slot as kind 2: keeps the script in Y, empties the slot, stores the kind and
; the script.
; HOW: ClearScriptSlot, then SetScriptSlotKindAndScript (the original's branch is a jump here).
; Entry: A script, X slot. Exit: A and Y the script, N and Z from it. X kept.
StartScriptSlotKind2:
.a8
.i8
    tay
    CALL ClearScriptSlot
    lda #$02
    JUMP SetScriptSlotKindAndScript

; @original StartScriptSlotKind4 69:554B
; WHAT IT DOES: Starts a script slot as kind 4, as StartScriptSlotKind2.
; HOW: As StartScriptSlotKind2.
; Entry: A script, X slot. Exit: A and Y the script, N and Z from it. X kept.
StartScriptSlotKind4:
.a8
.i8
    tay
    CALL ClearScriptSlot
    lda #$04
    JUMP SetScriptSlotKindAndScript
