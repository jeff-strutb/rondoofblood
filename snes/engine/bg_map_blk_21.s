; The tile block set 21 of the background map (tools/snes/engine/bg_map_data.py): 512 blocks of 16 PC Engine
; tilemap words, 32 bytes a block (snes/engine/bg_map_NOTES.txt, DATA).
.p816
.export BgmBlob21
.segment "CODE"
BgmBlob21:
    .incbin "build/snes/engine/bg_map/blk_21.bin"
