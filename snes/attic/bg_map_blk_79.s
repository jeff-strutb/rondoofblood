; Unit 55 of the scene sector pool (snes/engine/MODE3_NOTES.txt 6.3): the data track's sectors the stage scenes read, in track order, 64 KB a unit.
; (bg_map_blk_ is the build's one MSU stem whose maker, bg_map_data.py, writes only its own numbers 00-23 and deletes none.)
.p816
.export ScenePool055
.segment "CODE"
ScenePool055:
    .incbin "build/rondo/disc/track02.bin", $755800, $4800
    .incbin "build/rondo/disc/track02.bin", $75A800, $7000
    .incbin "build/rondo/disc/track02.bin", $762800, $4000
    .incbin "build/rondo/disc/track02.bin", $788800, $800
