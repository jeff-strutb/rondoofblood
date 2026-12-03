; Unit 42 of the scene sector pool (snes/engine/MODE3_NOTES.txt 6.3): the data track's sectors the stage scenes read, in track order, 64 KB a unit.
; (bg_map_blk_ is the build's one MSU stem whose maker, bg_map_data.py, writes only its own numbers 00-23 and deletes none.)
.p816
.export ScenePool042
.segment "CODE"
ScenePool042:
    .incbin "build/rondo/disc/track02.bin", $5F7800, $2800
    .incbin "build/rondo/disc/track02.bin", $5FA800, $7000
    .incbin "build/rondo/disc/track02.bin", $602800, $4000
    .incbin "build/rondo/disc/track02.bin", $628800, $2800
