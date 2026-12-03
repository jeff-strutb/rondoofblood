; The tile block set 23 of the background map (tools/snes/engine/bg_map_data.py): 512 blocks of 16 PC Engine
; tilemap words, 32 bytes a block (snes/engine/bg_map_NOTES.txt, DATA).
.p816
.export BgmBlob23
.segment "CODE"
BgmBlob23:
    .incbin "build/snes/engine/bg_map/blk_23.bin"
