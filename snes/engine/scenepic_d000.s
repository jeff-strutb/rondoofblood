; scenepic data unit 0: written by tools/snes/engine/scenepic_build.py
.p816
.segment "CODE"
.a8
.i8
.import sp_front_set0_lut
.import sp_front_set0_t1
.import sp_front_set1_lut
.import sp_front_set1_t0
.import sp_front_set2_lut
.import sp_front_set2_t0
.import sp_front_set3_lut
.import sp_front_set3_t0
.import sp_front_set4_lut
.import sp_front_set4_t0
.import sp_front_set5_lut
.import sp_front_set5_r0
.import sp_front_set5_r1
.import sp_front_set5_r2
.import sp_front_set5_r3
.import sp_front_set5_r4
.import sp_front_set5_t0
.import sp_front_set6_lut
.import sp_front_set6_t0
.import sp_front_set7_lut
.import sp_front_set7_r0
.import sp_front_set7_r1
.import sp_front_set7_r2
.import sp_front_set7_r3
.import sp_front_set7_r4
.import sp_front_set7_t0
.export sp_front_set0_t0
.export sp_front_set0_pal
.export sp_front_set0
.export sp_front_set1_t1
.export sp_front_set1_pal
.export sp_front_set1
.export sp_front_set2_pal
.export sp_front_set2
.export sp_front_set3_t1
.export sp_front_set3_pal
.export sp_front_set3
.export sp_front_set4_pal
.export sp_front_set4
.export sp_front_set5_pal
.export sp_front_set5
.export sp_front_set6_pal
.export sp_front_set6
.export sp_front_set7_pal
.export sp_front_set7
.export sp_front_u014
.export sp_ending_set0_lut
.export sp_ending_set1_lut
.export sp_ending_set2_lut
.export sp_ending_set3_lut
.export sp_ending_set4_lut
.export sp_ending_set5_lut
.export sp_ending_set6_lut
.export sp_ending_set7_lut
sp_front_set0_t0:
    .incbin "sp_front_set0_t0.bin"
sp_front_set0_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_front_set0:
    .word 998
    .byte 2, 0
    .word 998
    .faraddr sp_front_set0_lut
    .faraddr sp_front_set0_pal
    .word $0000
    .faraddr sp_front_set0_t0
    .word 28000
    .word $36B0
    .faraddr sp_front_set0_t1
    .word 3936
sp_front_set1_t1:
    .incbin "sp_front_set1_t1.bin"
sp_front_set1_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $00, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_front_set1:
    .word 880
    .byte 2, 0
    .word 880
    .faraddr sp_front_set1_lut
    .faraddr sp_front_set1_pal
    .word $0000
    .faraddr sp_front_set1_t0
    .word 28000
    .word $36B0
    .faraddr sp_front_set1_t1
    .word 160
sp_front_set2_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $07, $FF, $FF, $FF
sp_front_set2:
    .word 792
    .byte 1, 0
    .word 794
    .faraddr sp_front_set2_lut
    .faraddr sp_front_set2_pal
    .word $0000
    .faraddr sp_front_set2_t0
    .word 25344
sp_front_set3_t1:
    .incbin "sp_front_set3_t1.bin"
sp_front_set3_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $04, $05, $06, $FF, $FF, $FF, $FF, $FF
sp_front_set3:
    .word 919
    .byte 2, 0
    .word 921
    .faraddr sp_front_set3_lut
    .faraddr sp_front_set3_pal
    .word $0000
    .faraddr sp_front_set3_t0
    .word 28000
    .word $36B0
    .faraddr sp_front_set3_t1
    .word 1408
sp_front_set4_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_front_set4:
    .word 762
    .byte 1, 0
    .word 762
    .faraddr sp_front_set4_lut
    .faraddr sp_front_set4_pal
    .word $0000
    .faraddr sp_front_set4_t0
    .word 24384
sp_front_set5_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_front_set5:
    .word 611
    .byte 6, 1
    .word 827
    .faraddr sp_front_set5_lut
    .faraddr sp_front_set5_pal
    .word $0000
    .faraddr sp_front_set5_t0
    .word 19552
    .word $2C00
    .faraddr sp_front_set5_r0
    .word 2048
    .word $3000
    .faraddr sp_front_set5_r1
    .word 2048
    .word $3400
    .faraddr sp_front_set5_r2
    .word 2048
    .word $3800
    .faraddr sp_front_set5_r3
    .word 2048
    .word $3C00
    .faraddr sp_front_set5_r4
    .word 2048
sp_front_set6_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $03, $FF, $FF, $FF, $FF, $FF, $FF
sp_front_set6:
    .word 823
    .byte 1, 0
    .word 825
    .faraddr sp_front_set6_lut
    .faraddr sp_front_set6_pal
    .word $0000
    .faraddr sp_front_set6_t0
    .word 26336
sp_front_set7_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_front_set7:
    .word 63
    .byte 6, 1
    .word 342
    .faraddr sp_front_set7_lut
    .faraddr sp_front_set7_pal
    .word $0000
    .faraddr sp_front_set7_t0
    .word 2016
    .word $2C00
    .faraddr sp_front_set7_r0
    .word 2048
    .word $3000
    .faraddr sp_front_set7_r1
    .word 2048
    .word $3400
    .faraddr sp_front_set7_r2
    .word 2048
    .word $3800
    .faraddr sp_front_set7_r3
    .word 2048
    .word $3C00
    .faraddr sp_front_set7_r4
    .word 2048
sp_front_u014:
    .byte 7
    .word 1
    .byte 2
    .word 6
    .byte 0
    .faraddr 0
    .word $0490, 6, sp_front_u014_w0, sp_front_u014_p0, $0460
sp_front_u014_w0:
    .word $041A, $041D, $0416, $0417, $0406, $0404
sp_front_u014_p0:
    .word $1125, $112E, $1134, $1132, $1139, $1120
sp_ending_set0_lut:
    .word $0000
sp_ending_set1_lut:
    .word $0000
sp_ending_set2_lut:
    .word $0000
sp_ending_set3_lut:
    .word $0000
sp_ending_set4_lut:
    .word $0000
sp_ending_set5_lut:
    .word $0000
sp_ending_set6_lut:
    .word $0000
sp_ending_set7_lut:
    .word $0000
