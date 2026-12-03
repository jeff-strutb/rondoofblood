; asm/rondo/system/interrupt.s (the kernel's start, the frame interrupt): every routine is the interrupt and start-up code of the PC Engine (the video chip's status and registers, bank mapping, the BIOS's vectors), so none is converted; the names are listed in snes/game/hw/interrupt.txt.

.p816
.include "state.inc"

.segment "CODE"
.a8
.i8
