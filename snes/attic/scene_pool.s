; scene_pool: where the data track's sectors are in rondo.msu (MODE3_NOTES.txt section 6.3). The stage scenes' read runs, in track order, end to end, are the pool;
; the pool is 85 MSU units of 64 KB (bg_map_blk_24.s .. bg_map_blk_108.s, labels ScenePool000 .. ScenePool084). ROM tables only.
; A track kilobyte t: the run with first * 2 <= t < (first + sectors) * 2; its pool kilobyte p = pool + t - first * 2; its MSU address ScenePoolUnits[p >> 6] + (p & 63) << 10.

.p816

.export ScenePoolRuns, ScenePoolUnits, SCENE_POOL_RUNS

.import ScenePool000, ScenePool001, ScenePool002, ScenePool003, ScenePool004, ScenePool005, ScenePool006, ScenePool007, ScenePool008, ScenePool009
.import ScenePool010, ScenePool011, ScenePool012, ScenePool013, ScenePool014, ScenePool015, ScenePool016, ScenePool017, ScenePool018, ScenePool019
.import ScenePool020, ScenePool021, ScenePool022, ScenePool023, ScenePool024, ScenePool025, ScenePool026, ScenePool027, ScenePool028, ScenePool029
.import ScenePool030, ScenePool031, ScenePool032, ScenePool033, ScenePool034, ScenePool035, ScenePool036, ScenePool037, ScenePool038, ScenePool039
.import ScenePool040, ScenePool041, ScenePool042, ScenePool043, ScenePool044, ScenePool045, ScenePool046, ScenePool047, ScenePool048, ScenePool049
.import ScenePool050, ScenePool051, ScenePool052, ScenePool053, ScenePool054, ScenePool055, ScenePool056, ScenePool057, ScenePool058, ScenePool059
.import ScenePool060, ScenePool061, ScenePool062, ScenePool063, ScenePool064, ScenePool065, ScenePool066, ScenePool067, ScenePool068, ScenePool069
.import ScenePool070, ScenePool071, ScenePool072, ScenePool073, ScenePool074, ScenePool075, ScenePool076, ScenePool077, ScenePool078, ScenePool079
.import ScenePool080, ScenePool081, ScenePool082, ScenePool083, ScenePool084

SCENE_POOL_RUNS = 73

.segment "CODE"

; 73 x (the run's first sector of the data track, its sectors, its first pool kilobyte), by first sector
ScenePoolRuns:
    .word $0059, $0090, $0000
    .word $01B9, $009B, $0120
    .word $0255, $000E, $0256
    .word $0265, $0008, $0272
    .word $04C1, $0053, $0282
    .word $0515, $000E, $0328
    .word $0525, $0008, $0344
    .word $0571, $0053, $0354
    .word $05C5, $000E, $03FA
    .word $05D5, $0008, $0416
    .word $06D1, $0053, $0426
    .word $0725, $000E, $04CC
    .word $0735, $0008, $04E8
    .word $0781, $0053, $04F8
    .word $07D5, $000E, $059E
    .word $07E5, $0008, $05BA
    .word $0831, $0053, $05CA
    .word $0885, $000E, $0670
    .word $0895, $0008, $068C
    .word $08E1, $0053, $069C
    .word $0935, $000E, $0742
    .word $0945, $0008, $075E
    .word $0991, $0053, $076E
    .word $09E5, $000E, $0814
    .word $09F5, $0008, $0830
    .word $0A41, $0053, $0840
    .word $0A95, $000E, $08E6
    .word $0AA5, $0008, $0902
    .word $0AF1, $0053, $0912
    .word $0B45, $000E, $09B8
    .word $0B55, $0008, $09D4
    .word $0BA1, $0053, $09E4
    .word $0BF5, $000E, $0A8A
    .word $0C05, $0008, $0AA6
    .word $0C51, $0053, $0AB6
    .word $0CA5, $000E, $0B5C
    .word $0CB5, $0008, $0B78
    .word $0D01, $0053, $0B88
    .word $0D55, $000E, $0C2E
    .word $0D65, $0008, $0C4A
    .word $0DB1, $0053, $0C5A
    .word $0E05, $000E, $0D00
    .word $0E15, $0008, $0D1C
    .word $0E61, $0053, $0D2C
    .word $0EB5, $000E, $0DD2
    .word $0EC5, $0008, $0DEE
    .word $0F11, $0053, $0DFE
    .word $0F65, $000E, $0EA4
    .word $0F75, $0008, $0EC0
    .word $0FC1, $0053, $0ED0
    .word $1015, $000E, $0F76
    .word $1025, $0008, $0F92
    .word $1071, $0053, $0FA2
    .word $10C5, $000E, $1048
    .word $10D5, $0008, $1064
    .word $1121, $0053, $1074
    .word $1175, $000E, $111A
    .word $1185, $0008, $1136
    .word $1281, $0053, $1146
    .word $12D5, $000E, $11EC
    .word $12E5, $0008, $1208
    .word $13B1, $0043, $1218
    .word $13F5, $000E, $129E
    .word $1405, $0008, $12BA
    .word $15C1, $0053, $12CA
    .word $1615, $000E, $1370
    .word $1625, $0008, $138C
    .word $1671, $0053, $139C
    .word $16C5, $000E, $1442
    .word $16D5, $0008, $145E
    .word $1881, $0053, $146E
    .word $18D5, $000E, $1514
    .word $18E5, $0008, $1530

; 85 x the unit's MSU address (virtual bank byte, offset word)
ScenePoolUnits:
    .faraddr ScenePool000, ScenePool001, ScenePool002, ScenePool003, ScenePool004, ScenePool005, ScenePool006, ScenePool007, ScenePool008, ScenePool009
    .faraddr ScenePool010, ScenePool011, ScenePool012, ScenePool013, ScenePool014, ScenePool015, ScenePool016, ScenePool017, ScenePool018, ScenePool019
    .faraddr ScenePool020, ScenePool021, ScenePool022, ScenePool023, ScenePool024, ScenePool025, ScenePool026, ScenePool027, ScenePool028, ScenePool029
    .faraddr ScenePool030, ScenePool031, ScenePool032, ScenePool033, ScenePool034, ScenePool035, ScenePool036, ScenePool037, ScenePool038, ScenePool039
    .faraddr ScenePool040, ScenePool041, ScenePool042, ScenePool043, ScenePool044, ScenePool045, ScenePool046, ScenePool047, ScenePool048, ScenePool049
    .faraddr ScenePool050, ScenePool051, ScenePool052, ScenePool053, ScenePool054, ScenePool055, ScenePool056, ScenePool057, ScenePool058, ScenePool059
    .faraddr ScenePool060, ScenePool061, ScenePool062, ScenePool063, ScenePool064, ScenePool065, ScenePool066, ScenePool067, ScenePool068, ScenePool069
    .faraddr ScenePool070, ScenePool071, ScenePool072, ScenePool073, ScenePool074, ScenePool075, ScenePool076, ScenePool077, ScenePool078, ScenePool079
    .faraddr ScenePool080, ScenePool081, ScenePool082, ScenePool083, ScenePool084
