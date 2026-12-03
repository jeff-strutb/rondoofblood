; scenepic data unit 3: written by tools/snes/engine/scenepic_build.py
.p816
.segment "CODE"
.a8
.i8
.import sp_s02_set2_lut
.import sp_s02_set2_pal
.import sp_s02_set2_t0
.import sp_s02_set2_t1
.import sp_s02_set3_lut
.import sp_s02_set3_pal
.import sp_s02_set3_t0
.import sp_s0a_set0_lut
.import sp_s0a_set0_t0
.import sp_s0a_set0_t1
.import sp_s0a_set1_pal
.import sp_s0a_set1_t0
.import sp_s0a_set2_t0
.import sp_s0a_set3_t0
.export sp_front_set2_t0
.export sp_front_set5_r4
.export sp_front_set7_t0
.export sp_s02_set2
.export sp_s02_set3
.export sp_s02_u00B
.export sp_s02_u00C
.export sp_s02_u00D
.export sp_s02_u00E
.export sp_s0a_set0_pal
.export sp_s0a_set0
.export sp_s0a_set1_lut
.export sp_s0a_set1
.export sp_s0a_set2_lut
.export sp_s0a_set2_pal
.export sp_s0a_set2
.export sp_s0a_set3_lut
.export sp_s0a_set3_pal
.export sp_s0a_set3
.export sp_s0a_set4_lut
.export sp_s0a_set4_pal
.export sp_s0c_set0_lut
.export sp_s0c_set1_lut
sp_front_set2_t0:
    .incbin "sp_front_set2_t0.bin"
sp_front_set5_r4:
    .incbin "sp_front_set5_r4.bin"
sp_front_set7_t0:
    .incbin "sp_front_set7_t0.bin"
sp_s02_set2:
    .word 921
    .byte 2, 2
    .word 0
    .faraddr sp_s02_set2_lut
    .faraddr sp_s02_set2_pal
    .word $0000
    .faraddr sp_s02_set2_t0
    .word 28000
    .word $36B0
    .faraddr sp_s02_set2_t1
    .word 1472
sp_s02_set3:
    .word 333
    .byte 1, 0
    .word 0
    .faraddr sp_s02_set3_lut
    .faraddr sp_s02_set3_pal
    .word $0000
    .faraddr sp_s02_set3_t0
    .word 10656
sp_s02_u00B:
    .byte 1
    .word 3
    .byte 0
    .word 6
    .byte 0
    .faraddr 0
    .word $01CF, 2, sp_s02_u00B_w0, 0, $FFFF
    .word $01EF, 2, sp_s02_u00B_w1, 0, $FFFF
    .word $020F, 2, sp_s02_u00B_w2, 0, $FFFF
sp_s02_u00B_w0:
    .word $0597, $0509
sp_s02_u00B_w1:
    .word $057F, $0402
sp_s02_u00B_w2:
    .word $058E, $0400
sp_s02_u00C:
    .byte 1
    .word 3
    .byte 0
    .word 6
    .byte 0
    .faraddr 0
    .word $01CF, 2, sp_s02_u00C_w0, 0, $FFFF
    .word $01EF, 2, sp_s02_u00C_w1, 0, $FFFF
    .word $020F, 2, sp_s02_u00C_w2, 0, $FFFF
sp_s02_u00C_w0:
    .word $058A, $041B
sp_s02_u00C_w1:
    .word $0545, $05DA
sp_s02_u00C_w2:
    .word $0400, $0400
sp_s02_u00D:
    .byte 1
    .word 5
    .byte 0
    .word 35
    .byte 0
    .faraddr 0
    .word $016C, 7, sp_s02_u00D_w0, 0, $FFFF
    .word $018C, 7, sp_s02_u00D_w1, 0, $FFFF
    .word $01AC, 7, sp_s02_u00D_w2, 0, $FFFF
    .word $01CC, 7, sp_s02_u00D_w3, 0, $FFFF
    .word $01EC, 7, sp_s02_u00D_w4, 0, $FFFF
sp_s02_u00D_w0:
    .word $076C, $04FD, $04CC, $07B4, $0780, $054F, $04DE
sp_s02_u00D_w1:
    .word $0572, $0400, $048F, $076F, $076D, $0400, $0531
sp_s02_u00D_w2:
    .word $0785, $0576, $05E6, $079F, $0400, $055F, $0583
sp_s02_u00D_w3:
    .word $0419, $053F, $045C, $0406, $0434, $045D, $04DF
sp_s02_u00D_w4:
    .word $0585, $04B7, $0400, $0428, $04FF, $059C, $05DB
sp_s02_u00E:
    .byte 0
    .word 6
    .byte 0
    .word 42
    .byte 0
    .faraddr 0
    .word $014C, 7, sp_s02_u00E_w0, 0, $FFFF
    .word $016C, 7, sp_s02_u00E_w1, 0, $FFFF
    .word $018C, 7, sp_s02_u00E_w2, 0, $FFFF
    .word $01AC, 7, sp_s02_u00E_w3, 0, $FFFF
    .word $01CC, 7, sp_s02_u00E_w4, 0, $FFFF
    .word $01EC, 7, sp_s02_u00E_w5, 0, $FFFF
sp_s02_u00E_w0:
    .word $0BB2, $0B39, $0B93, $0B0E, $0AA7, $0A93, $0AB8
sp_s02_u00E_w1:
    .word $0B21, $0B67, $0A98, $0ACA, $0AD1, $0B70, $0A89
sp_s02_u00E_w2:
    .word $0BBA, $0BB0, $0AB3, $0ADD, $0ADA, $0B25, $0B7B
sp_s02_u00E_w3:
    .word $0B0D, $0AEC, $0ADE, $0B47, $0800, $0B88, $0A8B
sp_s02_u00E_w4:
    .word $0A94, $0B0A, $0AEF, $0AA8, $0A95, $0800, $0AB4
sp_s02_u00E_w5:
    .word $0B6B, $0AE1, $0800, $0A96, $0B37, $0B80, $0BB5
sp_s0a_set0_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_s0a_set0:
    .word 1015
    .byte 2, 0
    .word 0
    .faraddr sp_s0a_set0_lut
    .faraddr sp_s0a_set0_pal
    .word $0000
    .faraddr sp_s0a_set0_t0
    .word 28000
    .word $36B0
    .faraddr sp_s0a_set0_t1
    .word 4480
sp_s0a_set1_lut:
    .word $0000
sp_s0a_set1:
    .word 849
    .byte 1, 2
    .word 0
    .faraddr sp_s0a_set1_lut
    .faraddr sp_s0a_set1_pal
    .word $0000
    .faraddr sp_s0a_set1_t0
    .word 27168
sp_s0a_set2_lut:
    .word $0000
sp_s0a_set2_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_s0a_set2:
    .word 794
    .byte 1, 0
    .word 0
    .faraddr sp_s0a_set2_lut
    .faraddr sp_s0a_set2_pal
    .word $0000
    .faraddr sp_s0a_set2_t0
    .word 25408
sp_s0a_set3_lut:
    .word $0000
sp_s0a_set3_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_s0a_set3:
    .word 746
    .byte 1, 0
    .word 0
    .faraddr sp_s0a_set3_lut
    .faraddr sp_s0a_set3_pal
    .word $0000
    .faraddr sp_s0a_set3_t0
    .word 23872
sp_s0a_set4_lut:
    .word $0000
sp_s0a_set4_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_s0c_set0_lut:
    .word $0000
sp_s0c_set1_lut:
    .word $0000
