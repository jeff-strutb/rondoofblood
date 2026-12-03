; scenepic data unit 2: written by tools/snes/engine/scenepic_build.py
.p816
.segment "CODE"
.a8
.i8
.import sp_ending_set10_lut
.import sp_ending_set10_t0
.import sp_ending_set11_lut
.import sp_ending_set11_t0
.import sp_ending_set12_lut
.import sp_ending_set12_t0
.import sp_ending_set13_t0
.import sp_ending_set14_t0
.import sp_ending_set15_t0
.import sp_ending_set1_lut
.import sp_ending_set1_pal
.import sp_ending_set1_t0
.import sp_ending_set1_t1
.import sp_ending_set2_lut
.import sp_ending_set2_t0
.import sp_ending_set2_t1
.import sp_ending_set3_lut
.import sp_ending_set3_t0
.import sp_ending_set3_t1
.import sp_ending_set4_lut
.import sp_ending_set4_t0
.import sp_ending_set5_lut
.import sp_ending_set5_pal
.import sp_ending_set5_t0
.import sp_ending_set6_lut
.import sp_ending_set6_t0
.import sp_ending_set7_lut
.import sp_ending_set7_t0
.import sp_ending_set8_lut
.import sp_ending_set8_t0
.import sp_ending_set9_lut
.import sp_ending_set9_t0
.import sp_s02_set0_t0
.import sp_s02_set0_t1
.import sp_s02_set1_t0
.import sp_s02_set1_t1
.export sp_front_set1_t0
.export sp_front_set7_lut
.export sp_ending_set1
.export sp_ending_set2_pal
.export sp_ending_set2
.export sp_ending_set3_pal
.export sp_ending_set3
.export sp_ending_set4_pal
.export sp_ending_set4
.export sp_ending_set5
.export sp_ending_set6_pal
.export sp_ending_set6
.export sp_ending_set7_pal
.export sp_ending_set7
.export sp_ending_set8_pal
.export sp_ending_set8
.export sp_ending_set9_pal
.export sp_ending_set9
.export sp_ending_set10_pal
.export sp_ending_set10
.export sp_ending_set11_pal
.export sp_ending_set11
.export sp_ending_set12_pal
.export sp_ending_set12
.export sp_ending_set13_lut
.export sp_ending_set13_pal
.export sp_ending_set13
.export sp_ending_set14_lut
.export sp_ending_set14_pal
.export sp_ending_set14
.export sp_ending_set15_lut
.export sp_ending_set15_pal
.export sp_ending_set15
.export sp_s02_set0_lut
.export sp_s02_set0_pal
.export sp_s02_set0
.export sp_s02_set1_lut
.export sp_s02_set1_pal
.export sp_s02_set1
.export sp_s02_set2_lut
.export sp_s02_set3_lut
.export sp_s02_set3_pal
.export sp_s0a_set0_lut
sp_front_set1_t0:
    .incbin "sp_front_set1_t0.bin"
sp_front_set7_lut:
    .word $0110, $0000, $0111, $0000, $0112, $0031, $0113, $0030
    .word $011B, $0001, $011C, $0005, $0120, $0004, $0121, $002D
    .word $0123, $002F, $0124, $0002, $0125, $001A, $0126, $0032
    .word $0127, $001F, $0128, $0025, $0129, $0020, $012C, $0021
    .word $012D, $001C, $012E, $001D, $012F, $000A, $0130, $000F
    .word $0132, $0017, $0133, $0014, $0134, $0016, $0135, $0015
    .word $0139, $0006, $013D, $000E, $013E, $003E, $0140, $02C0
    .word $0141, $02C1, $0142, $02C2, $0143, $02C3, $0144, $02C4
    .word $0145, $02C5, $0146, $02C6, $0147, $02C7, $0148, $02C8
    .word $0149, $02C9, $014A, $02CA, $014B, $02CB, $014C, $02CC
    .word $014D, $02CD, $014E, $02CE, $014F, $02CF, $0150, $02D0
    .word $0151, $02D1, $0152, $02D2, $0153, $02D3, $0154, $02D4
    .word $0155, $02D5, $0156, $02D6, $0157, $02D7, $0158, $02D8
    .word $0159, $02D9, $015A, $02DA, $015B, $02DB, $015C, $02DC
    .word $015D, $02DD, $015E, $02DE, $015F, $02DF, $0160, $02E0
    .word $0161, $02E1, $0162, $02E2, $0163, $02E3, $0164, $02E4
    .word $0165, $02E5, $0166, $02E6, $0167, $02E7, $0168, $02E8
    .word $0169, $02E9, $016A, $02EA, $016B, $02EB, $016C, $02EC
    .word $016D, $02ED, $016E, $02EE, $016F, $02EF, $0170, $02F0
    .word $0171, $02F1, $0172, $02F2, $0173, $02F3, $0174, $02F4
    .word $0175, $02F5, $0176, $02F6, $0177, $02F7, $0178, $02F8
    .word $0179, $02F9, $017A, $02FA, $017B, $02FB, $017C, $02FC
    .word $017D, $02FD, $017E, $02FE, $017F, $02FF, $01B0, $0026
    .word $01B1, $0018, $01B2, $002C, $01B3, $001E, $01B4, $0011
    .word $01B5, $0008, $01B6, $0007, $01B7, $0024, $01B8, $001B
    .word $01B9, $0010, $01BA, $002A, $01BB, $0027, $01BC, $0019
    .word $01BD, $000D, $01BE, $0028, $01BF, $0003, $01C0, $0013
    .word $01C1, $002E, $01C2, $0029, $01C3, $0012, $01C4, $0037
    .word $01C5, $0036, $01C6, $0035, $045C, $0300, $045D, $0301
    .word $045E, $0302, $045F, $0303, $0460, $0304, $0461, $0305
    .word $0462, $0306, $0463, $0307, $0464, $0308, $0465, $0309
    .word $0466, $030A, $0467, $030B, $0468, $030C, $0469, $030D
    .word $046A, $030E, $046B, $030F, $046C, $0310, $046D, $0311
    .word $046E, $0312, $046F, $0313, $0470, $0314, $0471, $0315
    .word $0472, $0316, $0473, $0317, $0474, $0318, $0475, $0319
    .word $0476, $031A, $0477, $031B, $0478, $031C, $0479, $031D
    .word $047A, $031E, $047B, $031F, $047C, $0320, $047D, $0321
    .word $047E, $0322, $047F, $0323, $0480, $0324, $0481, $0325
    .word $0482, $0326, $0483, $0327, $0484, $0328, $0485, $0329
    .word $0486, $032A, $0487, $032B, $0488, $032C, $0489, $032D
    .word $048A, $032E, $048B, $032F, $048C, $0330, $048D, $0331
    .word $048E, $0332, $048F, $0333, $0490, $0334, $0491, $0335
    .word $0492, $0336, $0493, $0337, $0494, $0338, $0495, $0339
    .word $0496, $033A, $0497, $033B, $0498, $033C, $0499, $033D
    .word $049A, $033E, $049B, $033F, $049C, $0380, $049D, $0381
    .word $049E, $0382, $049F, $0383, $04A0, $0384, $04A1, $0385
    .word $04A2, $0386, $04A3, $0387, $04A4, $0388, $04A5, $0389
    .word $04A6, $038A, $04A7, $038B, $04A8, $038C, $04A9, $038D
    .word $04AA, $038E, $04AB, $038F, $04AC, $0390, $04AD, $0391
    .word $04AE, $0392, $04AF, $0393, $04B0, $0394, $04B1, $0395
    .word $04B2, $0396, $04B3, $0397, $04B4, $0398, $04B5, $0399
    .word $04B6, $039A, $04B7, $039B, $04B8, $039C, $04B9, $039D
    .word $04BA, $039E, $04BB, $039F, $04BC, $03A0, $04BD, $03A1
    .word $04BE, $03A2, $04BF, $03A3, $04C0, $0340, $04C1, $0341
    .word $04C2, $0342, $04C3, $0343, $04C4, $0344, $04C5, $0345
    .word $04C6, $0346, $04C7, $0347, $04C8, $0348, $04C9, $0349
    .word $04CA, $034A, $04CB, $034B, $04CC, $034C, $04CD, $034D
    .word $04CE, $034E, $04CF, $034F, $04D0, $0350, $04D1, $0351
    .word $04D2, $0352, $04D3, $0353, $04D4, $0354, $04D5, $0355
    .word $04D6, $0356, $04D7, $0357, $04D8, $0358, $04D9, $0359
    .word $04DA, $035A, $04DB, $035B, $04DC, $035C, $04DD, $035D
    .word $04DE, $035E, $04DF, $035F, $04E0, $0360, $04E1, $0361
    .word $04E2, $0362, $04E3, $0363, $04E4, $0364, $04E5, $0365
    .word $04E6, $0366, $04E7, $0367, $04E8, $0368, $04E9, $0369
    .word $04EA, $036A, $04EB, $036B, $04EC, $036C, $04ED, $036D
    .word $04EE, $036E, $04EF, $036F, $04F0, $0370, $04F1, $0371
    .word $04F2, $0372, $04F3, $0373, $04F4, $0374, $04F5, $0375
    .word $04F6, $0376, $04F7, $0377, $04F8, $0378, $04F9, $0379
    .word $04FA, $037A, $04FB, $037B, $04FC, $037C, $04FD, $037D
    .word $04FE, $037E, $04FF, $037F, $0700, $03C0, $0701, $03C1
    .word $0702, $03C2, $0703, $03C3, $0704, $03C4, $0705, $03C5
    .word $0706, $03C6, $0707, $03C7, $0708, $03C8, $0709, $03C9
    .word $070A, $03CA, $070B, $03CB, $070C, $03CC, $070D, $03CD
    .word $070E, $03CE, $070F, $03CF, $0710, $03D0, $0711, $03D1
    .word $0712, $03D2, $0713, $03D3, $0714, $03D4, $0715, $03D5
    .word $0716, $03D6, $0717, $03D7, $0718, $03D8, $0719, $03D9
    .word $071A, $03DA, $071B, $03DB, $071C, $03DC, $071D, $03DD
    .word $071E, $03DE, $071F, $03DF, $0720, $03E0, $0721, $03E1
    .word $0722, $03E2, $0723, $03E3, $0724, $03E4, $0725, $03E5
    .word $0726, $03E6, $0727, $03E7, $0728, $03E8, $0729, $03E9
    .word $072A, $03EA, $072B, $03EB, $072C, $03EC, $072D, $03ED
    .word $072E, $03EE, $072F, $03EF, $0730, $03F0, $0731, $03F1
    .word $0732, $03F2, $0733, $03F3, $0734, $03F4, $0735, $03F5
    .word $0736, $03F6, $0737, $03F7, $0738, $03F8, $0739, $03F9
    .word $073A, $03FA, $073B, $03FB, $073C, $03FC, $073D, $03FD
    .word $073E, $03FE, $073F, $03FF
sp_ending_set1:
    .word 998
    .byte 2, 2
    .word 0
    .faraddr sp_ending_set1_lut
    .faraddr sp_ending_set1_pal
    .word $0000
    .faraddr sp_ending_set1_t0
    .word 28000
    .word $36B0
    .faraddr sp_ending_set1_t1
    .word 3936
sp_ending_set2_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $00, $04, $06, $00, $04, $FF, $FF, $FF
sp_ending_set2:
    .word 1009
    .byte 2, 0
    .word 0
    .faraddr sp_ending_set2_lut
    .faraddr sp_ending_set2_pal
    .word $0000
    .faraddr sp_ending_set2_t0
    .word 28000
    .word $36B0
    .faraddr sp_ending_set2_t1
    .word 4288
sp_ending_set3_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $00, $FF, $FF, $FF, $FF, $FF, $FF, $FF
sp_ending_set3:
    .word 919
    .byte 2, 0
    .word 0
    .faraddr sp_ending_set3_lut
    .faraddr sp_ending_set3_pal
    .word $0000
    .faraddr sp_ending_set3_t0
    .word 28000
    .word $36B0
    .faraddr sp_ending_set3_t1
    .word 1408
sp_ending_set4_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $00, $03, $02, $03, $04, $00, $FF, $FF
sp_ending_set4:
    .word 427
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set4_lut
    .faraddr sp_ending_set4_pal
    .word $0000
    .faraddr sp_ending_set4_t0
    .word 13664
sp_ending_set5:
    .word 840
    .byte 1, 2
    .word 0
    .faraddr sp_ending_set5_lut
    .faraddr sp_ending_set5_pal
    .word $0000
    .faraddr sp_ending_set5_t0
    .word 26880
sp_ending_set6_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $05, $04, $03, $07, $03, $00, $06, $07
sp_ending_set6:
    .word 585
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set6_lut
    .faraddr sp_ending_set6_pal
    .word $0000
    .faraddr sp_ending_set6_t0
    .word 18720
sp_ending_set7_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $03, $05, $05, $00, $00, $00, $00, $00
sp_ending_set7:
    .word 285
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set7_lut
    .faraddr sp_ending_set7_pal
    .word $0000
    .faraddr sp_ending_set7_t0
    .word 9120
sp_ending_set8_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $05, $00, $03, $01, $02, $00, $03, $06
sp_ending_set8:
    .word 187
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set8_lut
    .faraddr sp_ending_set8_pal
    .word $0000
    .faraddr sp_ending_set8_t0
    .word 5984
sp_ending_set9_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $02, $05, $FF, $FF, $03, $05, $01, $05
sp_ending_set9:
    .word 150
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set9_lut
    .faraddr sp_ending_set9_pal
    .word $0000
    .faraddr sp_ending_set9_t0
    .word 4800
sp_ending_set10_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $05, $FF, $06, $FF, $07, $01, $01, $06
sp_ending_set10:
    .word 135
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set10_lut
    .faraddr sp_ending_set10_pal
    .word $0000
    .faraddr sp_ending_set10_t0
    .word 4320
sp_ending_set11_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $05, $06, $FF, $06, $02, $01, $06, $07
sp_ending_set11:
    .word 124
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set11_lut
    .faraddr sp_ending_set11_pal
    .word $0000
    .faraddr sp_ending_set11_t0
    .word 3968
sp_ending_set12_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $05, $FF, $03, $FF, $07, $03, $03, $05
sp_ending_set12:
    .word 114
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set12_lut
    .faraddr sp_ending_set12_pal
    .word $0000
    .faraddr sp_ending_set12_t0
    .word 3648
sp_ending_set13_lut:
    .word $0000
sp_ending_set13_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $05, $FF, $FF, $FF, $03, $06, $06, $07
sp_ending_set13:
    .word 112
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set13_lut
    .faraddr sp_ending_set13_pal
    .word $0000
    .faraddr sp_ending_set13_t0
    .word 3584
sp_ending_set14_lut:
    .word $0000
sp_ending_set14_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $02, $05, $FF, $FF, $01, $02, $03, $05
sp_ending_set14:
    .word 122
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set14_lut
    .faraddr sp_ending_set14_pal
    .word $0000
    .faraddr sp_ending_set14_t0
    .word 3904
sp_ending_set15_lut:
    .word $0000
sp_ending_set15_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $06, $03, $00, $FF, $05, $01, $07, $01
sp_ending_set15:
    .word 88
    .byte 1, 0
    .word 0
    .faraddr sp_ending_set15_lut
    .faraddr sp_ending_set15_pal
    .word $0000
    .faraddr sp_ending_set15_t0
    .word 2816
sp_s02_set0_lut:
    .word $0000
sp_s02_set0_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $01, $02, $FF, $FF, $FF, $FF, $FF, $FF
sp_s02_set0:
    .word 978
    .byte 2, 0
    .word 0
    .faraddr sp_s02_set0_lut
    .faraddr sp_s02_set0_pal
    .word $0000
    .faraddr sp_s02_set0_t0
    .word 28000
    .word $36B0
    .faraddr sp_s02_set0_t1
    .word 3296
sp_s02_set1_lut:
    .word $0000
sp_s02_set1_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $01, $FF, $FF, $FF, $FF, $FF, $FF
sp_s02_set1:
    .word 1011
    .byte 2, 0
    .word 0
    .faraddr sp_s02_set1_lut
    .faraddr sp_s02_set1_pal
    .word $0000
    .faraddr sp_s02_set1_t0
    .word 28000
    .word $36B0
    .faraddr sp_s02_set1_t1
    .word 4352
sp_s02_set2_lut:
    .word $0000
sp_s02_set3_lut:
    .word $0000
sp_s02_set3_pal:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF
sp_s0a_set0_lut:
    .word $0000
