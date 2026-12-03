; asm/rondo/system/layer_draw.s (the sprite table's writer: EmitObjectSprites, WriteObjectSprites): both routines build
; and write the video chip's sprite table words, so neither is converted; they are listed in snes/game/hw/layer_draw.txt.

.p816
.include "state.inc"

.segment "CODE"
.a8
.i8
