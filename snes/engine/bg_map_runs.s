; Made by tools/snes/engine/bg_map_data.py; see snes/engine/bg_map_NOTES.txt (DATA).
.p816
.export BgmRunsScroll, BgmRunsLevel, BgmRunsGame
.segment "CODE"
BgmRunsScroll:                    ; 13 runs from ScrollXFrac up to ScrollStateClearEnd
    .word $6F49, 17
    .word $7010, 96
    .word $7072, 2
    .word $7075, 8
    .word $7165, 40
    .word $75C9, 14
    .word $7664, 18
    .word $775E, 16
    .word $7804, 2
    .word $7812, 1
    .word $7E84, 16
    .word $7F12, 6
    .word $7F3E, 2
    .word 0, 0
BgmRunsLevel:                    ; 2 runs from LevelStreamLo up to LevelAxis
    .word $708E, 2
    .word $7091, 1
    .word 0, 0
BgmRunsGame:                    ; 17 runs from GameRamStart up to GameRamClearEnd
    .word $3100, 1496
    .word $6100, 3608
    .word $6F19, 48
    .word $6F80, 144
    .word $7074, 1
    .word $70C5, 160
    .word $718E, 118
    .word $7473, 79
    .word $7638, 12
    .word $7756, 8
    .word $77EF, 8
    .word $77FA, 3
    .word $780C, 6
    .word $7F1C, 8
    .word $7F27, 3
    .word $7F30, 2
    .word $7F39, 5
    .word 0, 0
