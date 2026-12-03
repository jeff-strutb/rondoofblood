; asm/rondo/system/boot_program.s (the PC Engine boot program): every routine is hardware (the card's CD entries, bank mapping, the video chip), so none is converted; the
; names are listed in snes/game/hw/boot_program.txt.

.p816
.include "state.inc"

.segment "CODE"
.a8
.i8
