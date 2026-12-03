; asm/rondo/system/vram_update_census.s: the census copies of VramListFromTable (pickers of VRAM lists for the video loader).
; Every routine of the original file is the video chip's, the colour chip's or the bank mapping's (snes/game/hw/vram_update_census.txt lists them with
; what each does for the game): none is converted here.

.p816
.include "state.inc"

.segment "CODE"
.a8
.i8
