; asm/rondo/system/vram_vectors.s converted for the SA-1: the overlay's entry to the VRAM list runner.
; Conventions: snes/game/player_input.s head.

.p816
.include "state.inc"

.export VecVramListRun

.segment "CODE"
.a8
.i8

; @original VecVramListRun 6C:8006
; WHAT IT DOES: The overlay's entry at $8006: goes to VramListRun.
; HOW: One jump: CALL then return (the caller's return address is the one VramListRun returns through).
; Entry, exit: as VramListRun.
VecVramListRun:
.a8
.i8
    JUMP VramListRun
