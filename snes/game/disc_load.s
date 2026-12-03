; asm/rondo/system/disc_load.s (the card's backup memory, ADPCM and CD calls, the scene loader): every routine is
; hardware (the card's BIOS entries, the disc, ADPCM, bank mapping), so none is converted; the names are listed in
; snes/game/hw/disc_load.txt.

.p816
.include "state.inc"

.segment "CODE"
.a8
.i8
