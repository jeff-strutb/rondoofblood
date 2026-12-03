; asm/rondo/system/video.s: the video chip's control, scroll and timing writes, and the reset of the display and the game.
; Every routine of the original file is the video chip's, the colour chip's or the bank mapping's (snes/game/hw/video.txt lists them with
; what each does for the game): none is converted here.

.p816
.include "state.inc"

.segment "CODE"
.a8
.i8
