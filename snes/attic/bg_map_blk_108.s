; Unit 84 of the scene sector pool (snes/engine/MODE3_NOTES.txt 6.3): the data track's sectors the stage scenes read, in track order, 64 KB a unit
; (the last: the pool is 5,440 KB = 85 x 64 KB).
; (bg_map_blk_ is the build's one MSU stem whose maker, bg_map_data.py, writes only its own numbers 00-23 and deletes none.)
.p816
.export ScenePool084
.segment "CODE"
ScenePool084:
    .incbin "build/rondo/disc/track02.bin", $C65000, $5000
    .incbin "build/rondo/disc/track02.bin", $C6A800, $7000
    .incbin "build/rondo/disc/track02.bin", $C72800, $4000
