; Unit 81 of the scene sector pool (snes/engine/MODE3_NOTES.txt 6.3): the data track's sectors the stage scenes read, in track order, 64 KB a unit.
; (bg_map_blk_ is the build's one MSU stem whose maker, bg_map_data.py, writes only its own numbers 00-23 and deletes none.)
.p816
.export ScenePool081
.segment "CODE"
ScenePool081:
    .incbin "build/rondo/disc/track02.bin", $B61800, $800
    .incbin "build/rondo/disc/track02.bin", $B62800, $7000
    .incbin "build/rondo/disc/track02.bin", $B6A800, $4000
    .incbin "build/rondo/disc/track02.bin", $C40800, $4800
