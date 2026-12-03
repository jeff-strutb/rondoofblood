; The tile block set 18 of the background map (tools/snes/engine/bg_map_data.py): 512 blocks of 16 PC Engine
; tilemap words, 32 bytes a block (snes/engine/bg_map_NOTES.txt, DATA).
.p816
.export BgmBlob18
.segment "CODE"
BgmBlob18:
    .incbin "build/snes/engine/bg_map/blk_18.bin"
