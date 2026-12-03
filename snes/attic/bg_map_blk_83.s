; Unit 59 of the scene sector pool (snes/engine/MODE3_NOTES.txt 6.3): the data track's sectors the stage scenes read, in track order, 64 KB a unit.
; (bg_map_blk_ is the build's one MSU stem whose maker, bg_map_data.py, writes only its own numbers 00-23 and deletes none.)
.p816
.export ScenePool059
.segment "CODE"
ScenePool059:
    .incbin "build/rondo/disc/track02.bin", $7BA800, $4000
    .incbin "build/rondo/disc/track02.bin", $7E0800, $C000
