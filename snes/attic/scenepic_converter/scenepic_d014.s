; scenepic data unit 14: written by tools/snes/engine/scenepic_build.py
.p816
.segment "CODE"
.a8
.i8
.export sp_ending_set1_t0
.export sp_ending_u016
.export sp_s58_u003
sp_ending_set1_t0:
    .incbin "sp_ending_set1_t0.bin"
sp_ending_u016:
    .byte 5
    .word 20
    .byte 0
    .word 480
    .byte 0
    .faraddr 0
    .word $00A4, 24, sp_ending_u016_w0, 0, $FFFF
    .word $00C4, 24, sp_ending_u016_w1, 0, $FFFF
    .word $00E4, 24, sp_ending_u016_w2, 0, $FFFF
    .word $0104, 24, sp_ending_u016_w3, 0, $FFFF
    .word $0124, 24, sp_ending_u016_w4, 0, $FFFF
    .word $0144, 24, sp_ending_u016_w5, 0, $FFFF
    .word $0164, 24, sp_ending_u016_w6, 0, $FFFF
    .word $0184, 24, sp_ending_u016_w7, 0, $FFFF
    .word $01A4, 24, sp_ending_u016_w8, 0, $FFFF
    .word $01C4, 24, sp_ending_u016_w9, 0, $FFFF
    .word $01E4, 24, sp_ending_u016_w10, 0, $FFFF
    .word $0204, 24, sp_ending_u016_w11, 0, $FFFF
    .word $0224, 24, sp_ending_u016_w12, 0, $FFFF
    .word $0244, 24, sp_ending_u016_w13, 0, $FFFF
    .word $0264, 24, sp_ending_u016_w14, 0, $FFFF
    .word $0284, 24, sp_ending_u016_w15, 0, $FFFF
    .word $02A4, 24, sp_ending_u016_w16, 0, $FFFF
    .word $02C4, 24, sp_ending_u016_w17, 0, $FFFF
    .word $02E4, 24, sp_ending_u016_w18, 0, $FFFF
    .word $0304, 24, sp_ending_u016_w19, 0, $FFFF
sp_ending_u016_w0:
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015B, $015C, $015D, $015E, $015F, $0160, $0161, $015A
sp_ending_u016_w1:
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $0162, $0163, $0164, $0165, $0166, $0160, $0161, $015A
sp_ending_u016_w2:
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $0167, $0168, $0168, $0168, $0168, $0169, $0161, $015A
sp_ending_u016_w3:
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $016A, $0168, $0168, $0168, $0168, $016B, $0161, $016C
sp_ending_u016_w4:
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $016D, $016E, $0168, $0168, $0168, $016F, $00BC, $0170
sp_ending_u016_w5:
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $0171, $0172, $0173, $0174, $0175, $0176, $0177, $0178
sp_ending_u016_w6:
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $0179, $017A, $017B, $017C, $017D, $017E, $017F, $0180
sp_ending_u016_w7:
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015A, $0181, $017B, $0182, $0183, $0184, $0185, $0186
sp_ending_u016_w8:
    .word $1187, $1188, $0189, $015A, $015A, $015A, $015A, $015A
    .word $015A, $015A, $015A, $015A, $015A, $015A, $015A, $015A
    .word $015A, $018A, $017B, $018B, $018C, $018D, $018E, $018F
sp_ending_u016_w9:
    .word $1190, $1191, $0192, $1193, $1194, $1195, $015A, $015A
    .word $015A, $015A, $0196, $0197, $0598, $0599, $059A, $019B
    .word $019C, $019D, $019E, $017B, $017B, $017B, $019F, $05A0
sp_ending_u016_w10:
    .word $0DA1, $01A2, $01A3, $0DA4, $0DA5, $0DA6, $11A7, $11A8
    .word $11A9, $11AA, $0DAB, $0DAC, $0DAD, $0DAE, $0DAF, $0DB0
    .word $0DB1, $0DB2, $01B3, $017B, $017B, $017B, $01B4, $05B5
sp_ending_u016_w11:
    .word $05B6, $01B7, $01B8, $0DB9, $0DBA, $0DBB, $0DBC, $0DBD
    .word $0D42, $0DBE, $0DBF, $0DC0, $0DC1, $0DC2, $0DC3, $0DC4
    .word $0DC5, $0DC6, $01C7, $01C8, $017B, $017B, $01C9, $01CA
sp_ending_u016_w12:
    .word $01CB, $01CC, $01CD, $0DCE, $0DCF, $0DD0, $0DD1, $0DA5
    .word $0DD2, $0DD3, $0DD4, $0DD5, $0DD6, $0DD7, $0DD8, $0DD9
    .word $0DDA, $0DDB, $01DC, $01DD, $01DE, $01DF, $017B, $01E0
sp_ending_u016_w13:
    .word $01E1, $01E2, $0DE3, $0DE4, $0DE5, $0DE6, $0DE7, $0DE8
    .word $0DE9, $0DEA, $0DEB, $0DEC, $0DED, $0DEE, $0DEF, $0DF0
    .word $0DF1, $0DF2, $0DF3, $01F4, $01F5, $01F6, $01F7, $01F8
sp_ending_u016_w14:
    .word $01F9, $01FA, $0DFB, $0DFC, $0DFD, $0DFE, $0DFF, $0E00
    .word $0E01, $0E02, $0E03, $0E04, $0E05, $0E06, $0E07, $0E08
    .word $0E09, $0DF2, $0E0A, $0E0B, $020C, $020D, $020E, $020F
sp_ending_u016_w15:
    .word $0210, $0E11, $0E12, $0E13, $0E14, $0E15, $0E16, $0E17
    .word $0E18, $0E19, $0E1A, $0E1B, $0E1C, $0E1D, $0E1E, $0E1F
    .word $0E20, $0DF2, $0E21, $0E22, $0223, $0224, $0225, $0225
sp_ending_u016_w16:
    .word $0226, $0227, $0228, $0229, $022A, $022B, $0E2C, $062D
    .word $062E, $0E2F, $0E30, $0E31, $0E32, $0E33, $0E34, $0E35
    .word $0E36, $0E37, $0E38, $0E39, $0E3A, $123B, $023C, $0225
sp_ending_u016_w17:
    .word $023D, $023E, $0000, $023F, $0240, $0241, $0000, $0242
    .word $0243, $0644, $0645, $0646, $0647, $0648, $0000, $0649
    .word $064A, $064B, $064C, $064D, $064E, $024F, $0250, $0251
sp_ending_u016_w18:
    .word $0252, $0253, $0000, $0254, $0255, $0256, $0257, $0258
    .word $0259, $025A, $0000, $025B, $025C, $025D, $0000, $025E
    .word $025F, $0260, $0261, $0262, $0263, $0264, $0225, $0265
sp_ending_u016_w19:
    .word $0225, $0266, $0267, $0000, $0268, $0269, $026A, $025E
    .word $025E, $025E, $025E, $025E, $0000, $026B, $026C, $026D
    .word $026E, $026F, $0270, $0271, $0225, $0225, $0225, $0225
sp_s58_u003:
    .byte 1
    .word 16
    .byte 0
    .word 256
    .byte 1
    .faraddr 0
    .word $00E8, 16, sp_s58_u003_w0, 0, $FFFF
    .word $0108, 16, sp_s58_u003_w1, 0, $FFFF
    .word $0128, 16, sp_s58_u003_w2, 0, $FFFF
    .word $0148, 16, sp_s58_u003_w3, 0, $FFFF
    .word $0168, 16, sp_s58_u003_w4, 0, $FFFF
    .word $0188, 16, sp_s58_u003_w5, 0, $FFFF
    .word $01A8, 16, sp_s58_u003_w6, 0, $FFFF
    .word $01C8, 16, sp_s58_u003_w7, 0, $FFFF
    .word $01E8, 16, sp_s58_u003_w8, 0, $FFFF
    .word $0208, 16, sp_s58_u003_w9, 0, $FFFF
    .word $0228, 16, sp_s58_u003_w10, 0, $FFFF
    .word $0248, 16, sp_s58_u003_w11, 0, $FFFF
    .word $0268, 16, sp_s58_u003_w12, 0, $FFFF
    .word $0288, 16, sp_s58_u003_w13, 0, $FFFF
    .word $02A8, 16, sp_s58_u003_w14, 0, $FFFF
    .word $02C8, 16, sp_s58_u003_w15, 0, $FFFF
sp_s58_u003_w0:
    .word $0F37, $0F38, $0F39, $0F3A, $0F3B, $0F3C, $0F3D, $0F3E
    .word $0F3F, $0F40, $0F41, $0F42, $0F43, $0F44, $0F45, $0F46
sp_s58_u003_w1:
    .word $0F37, $0F38, $0F39, $0F3A, $0F47, $0F48, $0F49, $0F4A
    .word $0F4B, $0F4C, $0F4D, $0F42, $0F43, $0F44, $0F45, $0F46
sp_s58_u003_w2:
    .word $0F37, $0F38, $0F39, $0F4E, $0F4F, $0F50, $0F51, $0F52
    .word $0F53, $0F54, $0F55, $0F56, $0F43, $0F44, $0F45, $0F46
sp_s58_u003_w3:
    .word $0F37, $0F38, $0F39, $0F57, $0F58, $0F59, $0F5A, $0F5B
    .word $0F5C, $0F5D, $0F5E, $0F5F, $0F43, $0F44, $0F45, $0F46
sp_s58_u003_w4:
    .word $0F37, $0F38, $0F39, $0F60, $0F61, $0F62, $0F63, $0F64
    .word $0F65, $0F66, $0F67, $0F68, $0F43, $0F44, $0F69, $0F6A
sp_s58_u003_w5:
    .word $0F37, $0F38, $0F6B, $0F6C, $0F6D, $0F6E, $0F6F, $0F70
    .word $0F71, $0F72, $0F73, $0F74, $0F75, $0F76, $0F77, $0F78
sp_s58_u003_w6:
    .word $0F37, $0F38, $0F79, $0F7A, $0F7B, $0F7C, $0F7D, $0F7E
    .word $0F7F, $0F80, $0F81, $0F82, $0F83, $0F84, $0F85, $0F86
sp_s58_u003_w7:
    .word $0F37, $0F38, $0F39, $0F87, $0F88, $0F89, $0F8A, $0F8B
    .word $0F8C, $0F8D, $0F8E, $0F8F, $0F90, $0F44, $0F45, $0F46
sp_s58_u003_w8:
    .word $0F37, $0F38, $0F39, $0F91, $0F92, $0F93, $0F94, $0F95
    .word $0F96, $0F97, $0F98, $0F99, $0F9A, $0F9B, $0F9C, $0F9D
sp_s58_u003_w9:
    .word $0F37, $0F38, $0F39, $0F3A, $0F9E, $0F9F, $0C1C, $0FA0
    .word $0FA1, $0FA2, $0FA3, $0FA4, $0FA5, $0FA6, $0FA7, $0FA8
sp_s58_u003_w10:
    .word $0F37, $0F38, $0F39, $0F3A, $0FA9, $0FAA, $0FAB, $0FAC
    .word $0FAD, $0FAE, $0FAF, $0F42, $0FB0, $0F44, $0FB1, $0FB2
sp_s58_u003_w11:
    .word $0F37, $0F38, $0F39, $0FB3, $0FB4, $0FB4, $0FB5, $0FB6
    .word $0FB7, $0FB8, $0FB9, $0FBA, $0FBB, $0F44, $0F45, $0F46
sp_s58_u003_w12:
    .word $0FBC, $0FBD, $0FBE, $0FBF, $0FC0, $0FC1, $0FC2, $0FC3
    .word $0FC4, $0FC5, $0FC6, $0FC6, $0FC6, $0FC7, $0F45, $0F46
sp_s58_u003_w13:
    .word $0FC8, $0FC9, $0FCA, $0FCB, $0FCC, $0FCD, $0FCE, $0FCF
    .word $0FD0, $0FD1, $0FD2, $0FC6, $0FD3, $0FD4, $0F45, $0F46
sp_s58_u003_w14:
    .word $0FD5, $0FB4, $0FD6, $0FD7, $0FD8, $0FD9, $0FDA, $0FDB
    .word $0FDC, $0DF1, $0DF1, $0FDD, $0FDE, $0FDF, $0F45, $0F46
sp_s58_u003_w15:
    .word $0FE0, $0FE1, $0FE2, $0FE3, $0FE4, $0FE5, $0FE6, $0FE7
    .word $0FE8, $0C59, $0C59, $0C59, $0FE9, $0FEA, $0FEB, $0FEC
