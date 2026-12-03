; asm/rondo/system/list_channels_stages.s (5 copies of RunListChannel, one for each stage overlay): every routine runs a list
; channel's lists of video-memory writes, whose copies write the video chip's data port inline, so none is converted; the
; names are listed in snes/game/hw/list_channels_stages.txt.

.p816
.include "state.inc"

.segment "CODE"
.a8
.i8
