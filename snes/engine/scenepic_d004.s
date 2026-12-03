; scenepic data unit 4: written by tools/snes/engine/scenepic_build.py
.p816
.segment "CODE"
.a8
.i8
.import sp_s0a_set4_lut
.import sp_s0a_set4_pal
.import sp_s0a_set4_t0
.import sp_s0c_set0_lut
.import sp_s0c_set0_t0
.import sp_s0c_set0_t1
.import sp_s0c_set1_lut
.import sp_s0c_set1_pal
.import sp_s0c_set1_t0
.import sp_s0c_set2_pal
.import sp_s0c_set2_t0
.import sp_s0c_set2_t1
.import sp_s0e_set0_pal
.import sp_s0e_set0_t0
.import sp_s0e_set0_t1
.import sp_s0e_set1_t0
.import sp_s0e_set1_t1
.import sp_s0e_set2_pal
.import sp_s0e_set2_t0
.import sp_s0e_set2_t1
.import sp_s0e_set3_t0
.import sp_s58_set0_pal
.import sp_s58_set0_t0
.import sp_s58_set1_pal
.import sp_s58_set1_t0
.import sp_s58_set1_t1
.export sp_front_set3_t0
.export sp_ending_set0_t1
.export sp_s0a_set4_t1
.export sp_s0a_set4
.export sp_s0c_set0_pal
.export sp_s0c_set0
.export sp_s0c_set1
.export sp_s0c_set2_lut
.export sp_s0c_set2
.export sp_s0e_set0_lut
.export sp_s0e_set0
.export sp_s0e_set1_lut
.export sp_s0e_set1_pal
.export sp_s0e_set1
.export sp_s0e_set2_lut
.export sp_s0e_set2
.export sp_s0e_set3_lut
.export sp_s0e_set3_pal
.export sp_s0e_set3
.export sp_s58_set0_lut
.export sp_s58_set0
.export sp_s58_set1_lut
.export sp_s58_set1
.export sp_s58_set2_lut
.export sp_s58_set2_pal
.export sp_s58_set3_lut
.export sp_s58_set4_lut
.export sp_s58_set5_lut
.export sp_s5a_set0_lut
.export sp_s5a_set1_lut
.export sp_s5a_set2_lut
.export sp_s5a_set3_lut
.export sp_s5a_set4_lut
sp_front_set3_t0:
    .incbin "sp_front_set3_t0.bin"
sp_ending_set0_t1:
    .incbin "sp_ending_set0_t1.bin"
sp_s0a_set4_t1:
    .incbin "sp_s0a_set4_t1.bin"
sp_s0a_set4:
    .word 883
    .byte 2, 0
    .word 0
    .faraddr sp_s0a_set4_lut
    .faraddr sp_s0a_set4_pal
    .word $0000
    .faraddr sp_s0a_set4_t0
    .word 28000
    .word $36B0
    .faraddr sp_s0a_set4_t1
    .word 256
sp_s0c_set0_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_s0c_set0:
    .word 971
    .byte 2, 0
    .word 0
    .faraddr sp_s0c_set0_lut
    .faraddr sp_s0c_set0_pal
    .word $0000
    .faraddr sp_s0c_set0_t0
    .word 28000
    .word $36B0
    .faraddr sp_s0c_set0_t1
    .word 3072
sp_s0c_set1:
    .word 861
    .byte 1, 2
    .word 0
    .faraddr sp_s0c_set1_lut
    .faraddr sp_s0c_set1_pal
    .word $0000
    .faraddr sp_s0c_set1_t0
    .word 27552
sp_s0c_set2_lut:
    .word $0000
sp_s0c_set2:
    .word 1023
    .byte 2, 2
    .word 0
    .faraddr sp_s0c_set2_lut
    .faraddr sp_s0c_set2_pal
    .word $0000
    .faraddr sp_s0c_set2_t0
    .word 28000
    .word $36B0
    .faraddr sp_s0c_set2_t1
    .word 4736
sp_s0e_set0_lut:
    .word $0000
sp_s0e_set0:
    .word 920
    .byte 2, 2
    .word 0
    .faraddr sp_s0e_set0_lut
    .faraddr sp_s0e_set0_pal
    .word $0000
    .faraddr sp_s0e_set0_t0
    .word 28000
    .word $36B0
    .faraddr sp_s0e_set0_t1
    .word 1440
sp_s0e_set1_lut:
    .word $0000
sp_s0e_set1_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $02, $04, $06, $07, $05, $FF, $FF
sp_s0e_set1:
    .word 992
    .byte 2, 0
    .word 0
    .faraddr sp_s0e_set1_lut
    .faraddr sp_s0e_set1_pal
    .word $0000
    .faraddr sp_s0e_set1_t0
    .word 28000
    .word $36B0
    .faraddr sp_s0e_set1_t1
    .word 3744
sp_s0e_set2_lut:
    .word $0000
sp_s0e_set2:
    .word 1008
    .byte 2, 2
    .word 0
    .faraddr sp_s0e_set2_lut
    .faraddr sp_s0e_set2_pal
    .word $0000
    .faraddr sp_s0e_set2_t0
    .word 28000
    .word $36B0
    .faraddr sp_s0e_set2_t1
    .word 4256
sp_s0e_set3_lut:
    .word $0000
sp_s0e_set3_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $01, $FF, $FF, $FF, $FF, $FF
sp_s0e_set3:
    .word 384
    .byte 1, 0
    .word 0
    .faraddr sp_s0e_set3_lut
    .faraddr sp_s0e_set3_pal
    .word $0000
    .faraddr sp_s0e_set3_t0
    .word 12288
sp_s58_set0_lut:
    .word $0000
sp_s58_set0:
    .word 868
    .byte 1, 2
    .word 0
    .faraddr sp_s58_set0_lut
    .faraddr sp_s58_set0_pal
    .word $0000
    .faraddr sp_s58_set0_t0
    .word 27776
sp_s58_set1_lut:
    .word $0000
sp_s58_set1:
    .word 1005
    .byte 2, 2
    .word 0
    .faraddr sp_s58_set1_lut
    .faraddr sp_s58_set1_pal
    .word $0000
    .faraddr sp_s58_set1_t0
    .word 28000
    .word $36B0
    .faraddr sp_s58_set1_t1
    .word 4160
sp_s58_set2_lut:
    .word $0000
sp_s58_set2_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $FF, $FF, $FF, $FF, $FF, $00, $FF
sp_s58_set3_lut:
    .word $0000
sp_s58_set4_lut:
    .word $0000
sp_s58_set5_lut:
    .word $0000
sp_s5a_set0_lut:
    .word $0000
sp_s5a_set1_lut:
    .word $0000
sp_s5a_set2_lut:
    .word $0000
sp_s5a_set3_lut:
    .word $0000
sp_s5a_set4_lut:
    .word $0000
