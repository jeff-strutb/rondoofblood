; Unit 78 of the scene sector pool (snes/engine/MODE3_NOTES.txt 6.3): the data track's sectors the stage scenes read, in track order, 64 KB a unit.
; (bg_map_blk_ is the build's one MSU stem whose maker, bg_map_data.py, writes only its own numbers 00-23 and deletes none.)
.p816
.export ScenePool078
.segment "CODE"
ScenePool078:
    .incbin "build/rondo/disc/track02.bin", $B0E800, $3000
    .incbin "build/rondo/disc/track02.bin", $B12800, $4000
    .incbin "build/rondo/disc/track02.bin", $B38800, $9000
