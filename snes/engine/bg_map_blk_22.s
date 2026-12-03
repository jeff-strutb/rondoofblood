; The tile block set 22 of the background map (tools/snes/engine/bg_map_data.py): 512 blocks of 16 PC Engine
; tilemap words, 32 bytes a block (snes/engine/bg_map_NOTES.txt, DATA).
.p816
.export BgmBlob22
.segment "CODE"
BgmBlob22:
    .incbin "build/snes/engine/bg_map/blk_22.bin"
