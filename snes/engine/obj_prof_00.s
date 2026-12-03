; The sprite subsystem's tables (made by tools/snes/engine/obj_build.py; not edited by hand).
.p816
.segment "CODE"
.a8
.i8

ObjProfile_0:                                  ; ('stage', 0, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 6685
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 9429
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10659
    .faraddr ObjData_06 + 16494                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_06 + 18472                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_0
    .byte 135                               ; PH_NLISTS
    .byte 128                               ; PH_NPIN
    .byte 4                               ; PH_TABLES
    .byte 64                              ; PH_RING
    .faraddr ObjData_06 + 23560                ; PH_PININFO: mask (bit t = table t+1), slots in tables 1-3
    .faraddr ObjPinLoad_0
    .word 988                         ; PH_NIDS
    .faraddr ObjData_06 + 24072                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_0
ObjLists_0:
    .faraddr ObjData_06 + 19890
    .faraddr ObjData_06 + 19890
    .faraddr ObjData_06 + 19912
    .faraddr ObjData_06 + 19934
    .faraddr ObjData_06 + 19956
    .faraddr ObjData_06 + 19978
    .faraddr ObjData_06 + 20000
    .faraddr ObjData_06 + 20018
    .faraddr ObjData_06 + 20036
    .faraddr ObjData_06 + 20062
    .faraddr ObjData_06 + 20084
    .faraddr ObjData_06 + 20102
    .faraddr ObjData_06 + 20124
    .faraddr ObjData_06 + 20146
    .faraddr ObjData_06 + 20164
    .faraddr ObjData_06 + 20182
    .faraddr ObjData_06 + 20204
    .faraddr ObjData_06 + 20226
    .faraddr ObjData_06 + 20248
    .faraddr ObjData_06 + 20124
    .faraddr ObjData_06 + 20146
    .faraddr ObjData_06 + 20274
    .faraddr ObjData_06 + 20296
    .faraddr ObjData_06 + 20000
    .faraddr ObjData_06 + 20318
    .faraddr ObjData_06 + 20340
    .faraddr ObjData_06 + 20362
    .faraddr ObjData_06 + 20084
    .faraddr ObjData_06 + 20384
    .faraddr ObjData_06 + 20406
    .faraddr ObjData_06 + 20428
    .faraddr ObjData_06 + 20000
    .faraddr ObjData_06 + 20446
    .faraddr ObjData_06 + 20464
    .faraddr ObjData_06 + 20486
    .faraddr ObjData_06 + 20084
    .faraddr ObjData_06 + 20504
    .faraddr ObjData_06 + 20522
    .faraddr ObjData_06 + 20548
    .faraddr ObjData_06 + 20574
    .faraddr ObjData_06 + 20600
    .faraddr ObjData_06 + 20626
    .faraddr ObjData_06 + 20652
    .faraddr ObjData_06 + 20678
    .faraddr ObjData_06 + 20704
    .faraddr ObjData_06 + 20722
    .faraddr ObjData_06 + 20740
    .faraddr ObjData_06 + 20758
    .faraddr ObjData_06 + 20776
    .faraddr ObjData_06 + 20794
    .faraddr ObjData_06 + 20812
    .faraddr ObjData_06 + 20834
    .faraddr ObjData_06 + 20856
    .faraddr ObjData_06 + 20882
    .faraddr ObjData_06 + 20908
    .faraddr ObjData_06 + 20934
    .faraddr ObjData_06 + 20960
    .faraddr ObjData_06 + 20986
    .faraddr ObjData_06 + 21012
    .faraddr ObjData_06 + 21034
    .faraddr ObjData_06 + 21060
    .faraddr ObjData_06 + 21086
    .faraddr ObjData_06 + 21112
    .faraddr ObjData_06 + 21138
    .faraddr ObjData_06 + 21164
    .faraddr ObjData_06 + 21190
    .faraddr ObjData_06 + 21216
    .faraddr ObjData_06 + 21242
    .faraddr ObjData_06 + 21268
    .faraddr ObjData_06 + 21294
    .faraddr ObjData_06 + 21316
    .faraddr ObjData_06 + 20522
    .faraddr ObjData_06 + 20776
    .faraddr ObjData_06 + 20406
    .faraddr ObjData_06 + 20464
    .faraddr ObjData_06 + 21338
    .faraddr ObjData_06 + 21380
    .faraddr ObjData_06 + 21422
    .faraddr ObjData_06 + 21448
    .faraddr ObjData_06 + 21470
    .faraddr ObjData_06 + 21496
    .faraddr ObjData_06 + 21518
    .faraddr ObjData_06 + 21544
    .faraddr ObjData_06 + 21566
    .faraddr ObjData_06 + 21596
    .faraddr ObjData_06 + 21618
    .faraddr ObjData_06 + 21640
    .faraddr ObjData_06 + 21662
    .faraddr ObjData_06 + 21684
    .faraddr ObjData_06 + 21702
    .faraddr ObjData_06 + 21684
    .faraddr ObjData_06 + 21702
    .faraddr ObjData_06 + 21720
    .faraddr ObjData_06 + 21742
    .faraddr ObjData_06 + 21764
    .faraddr ObjData_06 + 21830
    .faraddr ObjData_06 + 21844
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_06 + 21870
    .faraddr ObjData_06 + 21884
    .faraddr 0
    .faraddr ObjData_06 + 21910
    .faraddr ObjData_06 + 21964
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_06 + 21982
    .faraddr ObjData_06 + 22496
    .faraddr ObjData_06 + 22562
    .faraddr ObjData_06 + 22804
    .faraddr ObjData_06 + 22854
    .faraddr ObjData_06 + 23112
    .faraddr ObjData_06 + 23514
ObjPinLoad_0:                                  ; count, then (VRAM word address, far address, bytes)
    .byte 3
    .word $5000
    .faraddr ObjCell_51 + 20352
    .word 8192
    .word $6000
    .faraddr ObjCell_52 + 0
    .word 8192
    .word $7000
    .faraddr ObjCell_52 + 8192
    .word 8192

ObjProfile_1:                                  ; ('stage', 0, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 6685
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 9429
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10659
    .faraddr ObjData_06 + 25096                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_06 + 26922                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_1
    .byte 135                               ; PH_NLISTS
    .byte 128                               ; PH_NPIN
    .byte 4                               ; PH_TABLES
    .byte 64                              ; PH_RING
    .faraddr ObjData_06 + 23560                ; PH_PININFO: mask (bit t = table t+1), slots in tables 1-3
    .faraddr ObjPinLoad_1
    .word 912                         ; PH_NIDS
    .faraddr ObjData_07 + 0                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_1
ObjLists_1:
    .faraddr ObjData_06 + 28332
    .faraddr ObjData_06 + 28332
    .faraddr ObjData_06 + 28346
    .faraddr ObjData_06 + 28364
    .faraddr ObjData_06 + 28382
    .faraddr ObjData_06 + 28396
    .faraddr ObjData_06 + 28410
    .faraddr ObjData_06 + 28424
    .faraddr ObjData_06 + 28438
    .faraddr ObjData_06 + 28452
    .faraddr ObjData_06 + 28466
    .faraddr ObjData_06 + 28484
    .faraddr ObjData_06 + 28502
    .faraddr ObjData_06 + 28520
    .faraddr ObjData_06 + 28534
    .faraddr ObjData_06 + 28552
    .faraddr ObjData_06 + 28570
    .faraddr ObjData_06 + 28588
    .faraddr ObjData_06 + 28602
    .faraddr ObjData_06 + 28616
    .faraddr ObjData_06 + 28634
    .faraddr ObjData_06 + 28652
    .faraddr ObjData_06 + 28670
    .faraddr ObjData_06 + 28684
    .faraddr ObjData_06 + 28698
    .faraddr ObjData_06 + 28716
    .faraddr ObjData_06 + 28730
    .faraddr ObjData_06 + 28744
    .faraddr ObjData_06 + 28758
    .faraddr ObjData_06 + 28780
    .faraddr ObjData_06 + 28798
    .faraddr ObjData_06 + 28816
    .faraddr ObjData_06 + 28830
    .faraddr ObjData_06 + 28848
    .faraddr ObjData_06 + 28866
    .faraddr ObjData_06 + 28884
    .faraddr ObjData_06 + 28902
    .faraddr ObjData_06 + 28928
    .faraddr ObjData_06 + 28946
    .faraddr ObjData_06 + 28956
    .faraddr ObjData_06 + 28966
    .faraddr ObjData_06 + 28980
    .faraddr ObjData_06 + 28994
    .faraddr ObjData_06 + 29008
    .faraddr ObjData_06 + 29022
    .faraddr ObjData_06 + 29048
    .faraddr ObjData_06 + 29062
    .faraddr ObjData_06 + 29076
    .faraddr ObjData_06 + 29090
    .faraddr ObjData_06 + 29108
    .faraddr ObjData_06 + 29130
    .faraddr ObjData_06 + 29152
    .faraddr ObjData_06 + 28884
    .faraddr ObjData_06 + 29178
    .faraddr ObjData_06 + 29200
    .faraddr ObjData_06 + 29222
    .faraddr ObjData_06 + 29244
    .faraddr ObjData_06 + 29258
    .faraddr ObjData_06 + 29272
    .faraddr ObjData_06 + 29282
    .faraddr ObjData_06 + 29316
    .faraddr ObjData_06 + 29330
    .faraddr ObjData_06 + 29340
    .faraddr ObjData_06 + 29350
    .faraddr ObjData_06 + 29360
    .faraddr ObjData_06 + 29382
    .faraddr ObjData_06 + 29404
    .faraddr ObjData_06 + 29426
    .faraddr ObjData_06 + 29448
    .faraddr ObjData_06 + 29470
    .faraddr ObjData_06 + 29484
    .faraddr ObjData_06 + 29484
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 28780
    .faraddr ObjData_06 + 28848
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29572
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29638
    .faraddr ObjData_06 + 29676
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29742
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29808
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29510
    .faraddr 0
    .faraddr ObjData_06 + 29874
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_06 + 29940
    .faraddr ObjData_06 + 30454
    .faraddr ObjData_06 + 30520
    .faraddr ObjData_06 + 30762
    .faraddr ObjData_06 + 30812
    .faraddr ObjData_06 + 31070
    .faraddr ObjData_06 + 31472
ObjPinLoad_1:                                  ; count, then (VRAM word address, far address, bytes)
    .byte 3
    .word $5000
    .faraddr ObjCell_52 + 16384
    .word 8192
    .word $6000
    .faraddr ObjCell_53 + 0
    .word 8192
    .word $7000
    .faraddr ObjCell_53 + 8192
    .word 8192

ObjProfile_2:                                  ; ('stage', 2, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 16074
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 19055
    .faraddr ObjData_00 + 20547
    .faraddr ObjData_00 + 21285
    .faraddr ObjData_07 + 1024                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_07 + 2838                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_2
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 906                         ; PH_NIDS
    .faraddr ObjData_07 + 7254                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_2
ObjLists_2:
    .faraddr ObjData_07 + 3852
    .faraddr ObjData_07 + 3852
    .faraddr ObjData_07 + 3874
    .faraddr ObjData_07 + 3896
    .faraddr ObjData_07 + 3918
    .faraddr ObjData_07 + 3940
    .faraddr ObjData_07 + 3962
    .faraddr ObjData_07 + 3980
    .faraddr ObjData_07 + 3998
    .faraddr ObjData_07 + 4024
    .faraddr ObjData_07 + 4046
    .faraddr ObjData_07 + 4064
    .faraddr ObjData_07 + 4086
    .faraddr ObjData_07 + 4108
    .faraddr ObjData_07 + 4126
    .faraddr ObjData_07 + 4144
    .faraddr ObjData_07 + 4166
    .faraddr ObjData_07 + 4188
    .faraddr ObjData_07 + 4210
    .faraddr ObjData_07 + 4086
    .faraddr ObjData_07 + 4108
    .faraddr ObjData_07 + 4236
    .faraddr ObjData_07 + 4258
    .faraddr ObjData_07 + 3962
    .faraddr ObjData_07 + 4280
    .faraddr ObjData_07 + 4302
    .faraddr ObjData_07 + 4324
    .faraddr ObjData_07 + 4046
    .faraddr ObjData_07 + 4346
    .faraddr ObjData_07 + 4368
    .faraddr ObjData_07 + 4390
    .faraddr ObjData_07 + 3962
    .faraddr ObjData_07 + 4408
    .faraddr ObjData_07 + 4426
    .faraddr ObjData_07 + 4448
    .faraddr ObjData_07 + 4046
    .faraddr ObjData_07 + 4466
    .faraddr ObjData_07 + 4484
    .faraddr ObjData_07 + 4510
    .faraddr ObjData_07 + 4536
    .faraddr ObjData_07 + 4562
    .faraddr ObjData_07 + 4588
    .faraddr ObjData_07 + 4614
    .faraddr ObjData_07 + 4640
    .faraddr ObjData_07 + 4666
    .faraddr ObjData_07 + 4684
    .faraddr ObjData_07 + 4702
    .faraddr ObjData_07 + 4720
    .faraddr ObjData_07 + 4738
    .faraddr ObjData_07 + 4756
    .faraddr ObjData_07 + 4774
    .faraddr ObjData_07 + 4796
    .faraddr ObjData_07 + 4818
    .faraddr ObjData_07 + 4844
    .faraddr ObjData_07 + 4870
    .faraddr ObjData_07 + 4896
    .faraddr ObjData_07 + 4922
    .faraddr ObjData_07 + 4948
    .faraddr ObjData_07 + 4974
    .faraddr ObjData_07 + 4996
    .faraddr ObjData_07 + 5022
    .faraddr ObjData_07 + 5048
    .faraddr ObjData_07 + 5074
    .faraddr ObjData_07 + 5100
    .faraddr ObjData_07 + 5126
    .faraddr ObjData_07 + 5152
    .faraddr ObjData_07 + 5178
    .faraddr ObjData_07 + 5204
    .faraddr ObjData_07 + 5230
    .faraddr ObjData_07 + 5256
    .faraddr ObjData_07 + 5278
    .faraddr ObjData_07 + 4484
    .faraddr ObjData_07 + 4738
    .faraddr ObjData_07 + 4368
    .faraddr ObjData_07 + 4426
    .faraddr ObjData_07 + 5300
    .faraddr ObjData_07 + 5342
    .faraddr ObjData_07 + 5384
    .faraddr ObjData_07 + 5410
    .faraddr ObjData_07 + 5432
    .faraddr ObjData_07 + 5458
    .faraddr ObjData_07 + 5480
    .faraddr ObjData_07 + 5506
    .faraddr ObjData_07 + 5528
    .faraddr ObjData_07 + 5558
    .faraddr ObjData_07 + 5580
    .faraddr ObjData_07 + 5602
    .faraddr ObjData_07 + 5624
    .faraddr ObjData_07 + 5646
    .faraddr ObjData_07 + 5664
    .faraddr ObjData_07 + 5646
    .faraddr ObjData_07 + 5664
    .faraddr ObjData_07 + 5682
    .faraddr ObjData_07 + 5704
    .faraddr ObjData_07 + 5726
    .faraddr ObjData_07 + 5792
    .faraddr ObjData_07 + 5806
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 5832
    .faraddr ObjData_07 + 5846
    .faraddr 0
    .faraddr ObjData_07 + 5872
    .faraddr ObjData_07 + 5926
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 5944
    .faraddr ObjData_07 + 6302
    .faraddr ObjData_07 + 6912
    .faraddr ObjData_07 + 7042
    .faraddr ObjData_07 + 7144

ObjProfile_3:                                  ; ('stage', 2, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 16074
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 19055
    .faraddr ObjData_00 + 20547
    .faraddr ObjData_00 + 21285
    .faraddr ObjData_07 + 8278                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_07 + 9950                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_3
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 835                         ; PH_NIDS
    .faraddr ObjData_07 + 13832                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_3
ObjLists_3:
    .faraddr ObjData_07 + 10964
    .faraddr ObjData_07 + 10964
    .faraddr ObjData_07 + 10978
    .faraddr ObjData_07 + 10996
    .faraddr ObjData_07 + 11014
    .faraddr ObjData_07 + 11028
    .faraddr ObjData_07 + 11042
    .faraddr ObjData_07 + 11056
    .faraddr ObjData_07 + 11070
    .faraddr ObjData_07 + 11084
    .faraddr ObjData_07 + 11098
    .faraddr ObjData_07 + 11116
    .faraddr ObjData_07 + 11134
    .faraddr ObjData_06 + 28670
    .faraddr ObjData_07 + 11152
    .faraddr ObjData_07 + 11170
    .faraddr ObjData_07 + 11188
    .faraddr ObjData_07 + 11206
    .faraddr ObjData_07 + 11220
    .faraddr ObjData_06 + 20146
    .faraddr ObjData_06 + 20164
    .faraddr ObjData_07 + 11234
    .faraddr ObjData_07 + 11252
    .faraddr ObjData_07 + 11266
    .faraddr ObjData_07 + 11280
    .faraddr ObjData_07 + 11298
    .faraddr ObjData_07 + 11312
    .faraddr ObjData_07 + 11326
    .faraddr ObjData_07 + 11340
    .faraddr ObjData_07 + 11362
    .faraddr ObjData_07 + 11380
    .faraddr ObjData_07 + 11398
    .faraddr ObjData_07 + 11412
    .faraddr ObjData_07 + 11430
    .faraddr ObjData_07 + 11448
    .faraddr ObjData_07 + 11466
    .faraddr ObjData_07 + 11484
    .faraddr ObjData_07 + 11510
    .faraddr ObjData_07 + 11528
    .faraddr ObjData_07 + 11538
    .faraddr ObjData_07 + 11548
    .faraddr ObjData_07 + 11562
    .faraddr ObjData_07 + 11576
    .faraddr ObjData_07 + 11590
    .faraddr ObjData_07 + 11604
    .faraddr ObjData_07 + 11630
    .faraddr ObjData_07 + 11644
    .faraddr ObjData_07 + 11658
    .faraddr ObjData_07 + 11672
    .faraddr ObjData_07 + 11690
    .faraddr ObjData_07 + 11712
    .faraddr ObjData_07 + 11734
    .faraddr ObjData_07 + 11466
    .faraddr ObjData_07 + 11760
    .faraddr ObjData_07 + 11782
    .faraddr ObjData_07 + 11804
    .faraddr ObjData_07 + 11826
    .faraddr ObjData_07 + 11840
    .faraddr ObjData_07 + 11854
    .faraddr ObjData_07 + 11864
    .faraddr ObjData_07 + 11898
    .faraddr ObjData_07 + 11912
    .faraddr ObjData_07 + 11922
    .faraddr ObjData_07 + 11932
    .faraddr ObjData_07 + 11942
    .faraddr ObjData_07 + 11964
    .faraddr ObjData_07 + 11986
    .faraddr ObjData_07 + 12008
    .faraddr ObjData_07 + 12030
    .faraddr ObjData_07 + 12052
    .faraddr ObjData_07 + 12066
    .faraddr ObjData_07 + 12066
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 11362
    .faraddr ObjData_07 + 11430
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12154
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12220
    .faraddr ObjData_07 + 12258
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12324
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12390
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 12092
    .faraddr ObjData_07 + 12092
    .faraddr 0
    .faraddr ObjData_07 + 12456
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 12522
    .faraddr ObjData_07 + 12880
    .faraddr ObjData_07 + 13490
    .faraddr ObjData_07 + 13620
    .faraddr ObjData_07 + 13722

ObjProfile_4:                                  ; ('stage', 4, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 26448
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 29614
    .faraddr ObjData_00 + 30215
    .faraddr ObjData_00 + 30887
    .faraddr ObjData_07 + 14856                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_07 + 16676                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_4
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 909                         ; PH_NIDS
    .faraddr ObjData_07 + 21888                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_4
ObjLists_4:
    .faraddr ObjData_07 + 17730
    .faraddr ObjData_07 + 17730
    .faraddr ObjData_07 + 17752
    .faraddr ObjData_07 + 17774
    .faraddr ObjData_07 + 17796
    .faraddr ObjData_07 + 17818
    .faraddr ObjData_07 + 17840
    .faraddr ObjData_07 + 17858
    .faraddr ObjData_07 + 17876
    .faraddr ObjData_07 + 17902
    .faraddr ObjData_07 + 17924
    .faraddr ObjData_07 + 17942
    .faraddr ObjData_07 + 17964
    .faraddr ObjData_07 + 17986
    .faraddr ObjData_07 + 18004
    .faraddr ObjData_07 + 18022
    .faraddr ObjData_07 + 18044
    .faraddr ObjData_07 + 18066
    .faraddr ObjData_07 + 18088
    .faraddr ObjData_07 + 17964
    .faraddr ObjData_07 + 17986
    .faraddr ObjData_07 + 18114
    .faraddr ObjData_07 + 18136
    .faraddr ObjData_07 + 17840
    .faraddr ObjData_07 + 18158
    .faraddr ObjData_07 + 18180
    .faraddr ObjData_07 + 18202
    .faraddr ObjData_07 + 17924
    .faraddr ObjData_07 + 18224
    .faraddr ObjData_07 + 18246
    .faraddr ObjData_07 + 18268
    .faraddr ObjData_07 + 17840
    .faraddr ObjData_07 + 18286
    .faraddr ObjData_07 + 18304
    .faraddr ObjData_07 + 18326
    .faraddr ObjData_07 + 17924
    .faraddr ObjData_07 + 18344
    .faraddr ObjData_07 + 18362
    .faraddr ObjData_07 + 18388
    .faraddr ObjData_07 + 18414
    .faraddr ObjData_07 + 18440
    .faraddr ObjData_07 + 18466
    .faraddr ObjData_07 + 18492
    .faraddr ObjData_07 + 18518
    .faraddr ObjData_07 + 18544
    .faraddr ObjData_07 + 18562
    .faraddr ObjData_07 + 18580
    .faraddr ObjData_07 + 18598
    .faraddr ObjData_07 + 18616
    .faraddr ObjData_07 + 18634
    .faraddr ObjData_07 + 18652
    .faraddr ObjData_07 + 18674
    .faraddr ObjData_07 + 18696
    .faraddr ObjData_07 + 18722
    .faraddr ObjData_07 + 18748
    .faraddr ObjData_07 + 18774
    .faraddr ObjData_07 + 18800
    .faraddr ObjData_07 + 18826
    .faraddr ObjData_07 + 18852
    .faraddr ObjData_07 + 18874
    .faraddr ObjData_07 + 18900
    .faraddr ObjData_07 + 18926
    .faraddr ObjData_07 + 18952
    .faraddr ObjData_07 + 18978
    .faraddr ObjData_07 + 19004
    .faraddr ObjData_07 + 19030
    .faraddr ObjData_07 + 19056
    .faraddr ObjData_07 + 19082
    .faraddr ObjData_07 + 19108
    .faraddr ObjData_07 + 19134
    .faraddr ObjData_07 + 19156
    .faraddr ObjData_07 + 18362
    .faraddr ObjData_07 + 18616
    .faraddr ObjData_07 + 18246
    .faraddr ObjData_07 + 18304
    .faraddr ObjData_07 + 19178
    .faraddr ObjData_07 + 19220
    .faraddr ObjData_07 + 19262
    .faraddr ObjData_07 + 19288
    .faraddr ObjData_07 + 19310
    .faraddr ObjData_07 + 19336
    .faraddr ObjData_07 + 19358
    .faraddr ObjData_07 + 19384
    .faraddr ObjData_07 + 19406
    .faraddr ObjData_07 + 19436
    .faraddr ObjData_07 + 19458
    .faraddr ObjData_07 + 19480
    .faraddr ObjData_07 + 19502
    .faraddr ObjData_07 + 19524
    .faraddr ObjData_07 + 19542
    .faraddr ObjData_07 + 19524
    .faraddr ObjData_07 + 19542
    .faraddr ObjData_07 + 19560
    .faraddr ObjData_07 + 19582
    .faraddr ObjData_07 + 19604
    .faraddr ObjData_07 + 19670
    .faraddr ObjData_07 + 19684
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 19710
    .faraddr ObjData_07 + 19724
    .faraddr 0
    .faraddr ObjData_07 + 19750
    .faraddr ObjData_07 + 19804
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 19822
    .faraddr ObjData_07 + 20456
    .faraddr ObjData_07 + 20610
    .faraddr ObjData_07 + 20868
    .faraddr ObjData_07 + 20902
    .faraddr ObjData_07 + 21068
    .faraddr ObjData_07 + 21510

ObjProfile_5:                                  ; ('stage', 4, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 26448
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 29614
    .faraddr ObjData_00 + 30215
    .faraddr ObjData_00 + 30887
    .faraddr ObjData_07 + 22912                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_07 + 24590                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_5
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 838                         ; PH_NIDS
    .faraddr ObjData_07 + 29264                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_5
ObjLists_5:
    .faraddr ObjData_07 + 25644
    .faraddr ObjData_07 + 25644
    .faraddr ObjData_07 + 25658
    .faraddr ObjData_07 + 25676
    .faraddr ObjData_07 + 25694
    .faraddr ObjData_07 + 25708
    .faraddr ObjData_07 + 25722
    .faraddr ObjData_07 + 25736
    .faraddr ObjData_07 + 25750
    .faraddr ObjData_07 + 25764
    .faraddr ObjData_07 + 25778
    .faraddr ObjData_07 + 25796
    .faraddr ObjData_07 + 25814
    .faraddr ObjData_07 + 25832
    .faraddr ObjData_07 + 25846
    .faraddr ObjData_07 + 25864
    .faraddr ObjData_07 + 25882
    .faraddr ObjData_07 + 25900
    .faraddr ObjData_07 + 25914
    .faraddr ObjData_07 + 25928
    .faraddr ObjData_07 + 25946
    .faraddr ObjData_07 + 25964
    .faraddr ObjData_07 + 25982
    .faraddr ObjData_07 + 25996
    .faraddr ObjData_07 + 26010
    .faraddr ObjData_07 + 26028
    .faraddr ObjData_07 + 26042
    .faraddr ObjData_07 + 26056
    .faraddr ObjData_07 + 26070
    .faraddr ObjData_07 + 26092
    .faraddr ObjData_07 + 26110
    .faraddr ObjData_07 + 26128
    .faraddr ObjData_07 + 11448
    .faraddr ObjData_07 + 11466
    .faraddr ObjData_07 + 26142
    .faraddr ObjData_07 + 11510
    .faraddr ObjData_07 + 26160
    .faraddr ObjData_07 + 26186
    .faraddr ObjData_07 + 26204
    .faraddr ObjData_07 + 26214
    .faraddr ObjData_07 + 26224
    .faraddr ObjData_07 + 26238
    .faraddr ObjData_07 + 26252
    .faraddr ObjData_07 + 26266
    .faraddr ObjData_07 + 26280
    .faraddr ObjData_07 + 26306
    .faraddr ObjData_07 + 26320
    .faraddr ObjData_07 + 26334
    .faraddr ObjData_07 + 26348
    .faraddr ObjData_07 + 26366
    .faraddr ObjData_07 + 26388
    .faraddr ObjData_07 + 26410
    .faraddr ObjData_07 + 11510
    .faraddr ObjData_07 + 26436
    .faraddr ObjData_07 + 26458
    .faraddr ObjData_07 + 26480
    .faraddr ObjData_07 + 26502
    .faraddr ObjData_07 + 26516
    .faraddr ObjData_07 + 26530
    .faraddr ObjData_07 + 26540
    .faraddr ObjData_07 + 26574
    .faraddr ObjData_07 + 26588
    .faraddr ObjData_07 + 26598
    .faraddr ObjData_07 + 26608
    .faraddr ObjData_07 + 26618
    .faraddr ObjData_07 + 26640
    .faraddr ObjData_07 + 26662
    .faraddr ObjData_07 + 26684
    .faraddr ObjData_07 + 26706
    .faraddr ObjData_07 + 26728
    .faraddr ObjData_07 + 26742
    .faraddr ObjData_07 + 26742
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26092
    .faraddr ObjData_07 + 11466
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26830
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26896
    .faraddr ObjData_07 + 26934
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 27000
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 27066
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 26768
    .faraddr ObjData_07 + 26768
    .faraddr 0
    .faraddr ObjData_07 + 27132
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 27198
    .faraddr ObjData_07 + 27832
    .faraddr ObjData_07 + 27986
    .faraddr ObjData_07 + 28244
    .faraddr ObjData_07 + 28278
    .faraddr ObjData_07 + 28444
    .faraddr ObjData_07 + 28886

ObjProfile_6:                                  ; ('stage', 5, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 3898
    .faraddr ObjData_01 + 4805
    .faraddr ObjData_01 + 5283
    .faraddr ObjData_08 + 0                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_08 + 1910                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_6
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 954                         ; PH_NIDS
    .faraddr ObjData_08 + 7430                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_6
ObjLists_6:
    .faraddr ObjData_08 + 2960
    .faraddr ObjData_08 + 2960
    .faraddr ObjData_08 + 2982
    .faraddr ObjData_08 + 3004
    .faraddr ObjData_08 + 3026
    .faraddr ObjData_08 + 3048
    .faraddr ObjData_08 + 3070
    .faraddr ObjData_08 + 3088
    .faraddr ObjData_08 + 3106
    .faraddr ObjData_08 + 3132
    .faraddr ObjData_08 + 3154
    .faraddr ObjData_08 + 3172
    .faraddr ObjData_08 + 3194
    .faraddr ObjData_08 + 3216
    .faraddr ObjData_08 + 3234
    .faraddr ObjData_08 + 3252
    .faraddr ObjData_08 + 3274
    .faraddr ObjData_08 + 3296
    .faraddr ObjData_08 + 3318
    .faraddr ObjData_08 + 3194
    .faraddr ObjData_08 + 3216
    .faraddr ObjData_08 + 3344
    .faraddr ObjData_08 + 3366
    .faraddr ObjData_08 + 3070
    .faraddr ObjData_08 + 3388
    .faraddr ObjData_08 + 3410
    .faraddr ObjData_08 + 3432
    .faraddr ObjData_08 + 3154
    .faraddr ObjData_08 + 3454
    .faraddr ObjData_08 + 3476
    .faraddr ObjData_08 + 3498
    .faraddr ObjData_08 + 3070
    .faraddr ObjData_08 + 3516
    .faraddr ObjData_08 + 3534
    .faraddr ObjData_08 + 3556
    .faraddr ObjData_08 + 3154
    .faraddr ObjData_08 + 3574
    .faraddr ObjData_08 + 3592
    .faraddr ObjData_08 + 3618
    .faraddr ObjData_06 + 20036
    .faraddr ObjData_08 + 3644
    .faraddr ObjData_08 + 3670
    .faraddr ObjData_08 + 3696
    .faraddr ObjData_08 + 3722
    .faraddr ObjData_08 + 3748
    .faraddr ObjData_08 + 3766
    .faraddr ObjData_08 + 3784
    .faraddr ObjData_08 + 3802
    .faraddr ObjData_08 + 3820
    .faraddr ObjData_08 + 3838
    .faraddr ObjData_08 + 3856
    .faraddr ObjData_08 + 3878
    .faraddr ObjData_08 + 3900
    .faraddr ObjData_08 + 3926
    .faraddr ObjData_08 + 3952
    .faraddr ObjData_08 + 3978
    .faraddr ObjData_08 + 4004
    .faraddr ObjData_08 + 4030
    .faraddr ObjData_08 + 4056
    .faraddr ObjData_08 + 4078
    .faraddr ObjData_08 + 4104
    .faraddr ObjData_08 + 4130
    .faraddr ObjData_08 + 4156
    .faraddr ObjData_08 + 4182
    .faraddr ObjData_08 + 4208
    .faraddr ObjData_08 + 4234
    .faraddr ObjData_08 + 4260
    .faraddr ObjData_08 + 4286
    .faraddr ObjData_08 + 4312
    .faraddr ObjData_08 + 4338
    .faraddr ObjData_08 + 4360
    .faraddr ObjData_08 + 3592
    .faraddr ObjData_08 + 3820
    .faraddr ObjData_08 + 3476
    .faraddr ObjData_08 + 3534
    .faraddr ObjData_08 + 4382
    .faraddr ObjData_08 + 4424
    .faraddr ObjData_08 + 4466
    .faraddr ObjData_08 + 4492
    .faraddr ObjData_08 + 4514
    .faraddr ObjData_08 + 4540
    .faraddr ObjData_08 + 4562
    .faraddr ObjData_08 + 4588
    .faraddr ObjData_08 + 4610
    .faraddr ObjData_08 + 4640
    .faraddr ObjData_08 + 4662
    .faraddr ObjData_08 + 4684
    .faraddr ObjData_08 + 4706
    .faraddr ObjData_08 + 4728
    .faraddr ObjData_08 + 4746
    .faraddr ObjData_08 + 4728
    .faraddr ObjData_08 + 4746
    .faraddr ObjData_08 + 4764
    .faraddr ObjData_08 + 4786
    .faraddr ObjData_08 + 4808
    .faraddr ObjData_08 + 4874
    .faraddr ObjData_08 + 4888
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 4914
    .faraddr ObjData_08 + 4928
    .faraddr 0
    .faraddr ObjData_08 + 4954
    .faraddr ObjData_08 + 5008
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 5026
    .faraddr ObjData_08 + 5476
    .faraddr ObjData_08 + 5990
    .faraddr ObjData_08 + 6548
    .faraddr ObjData_08 + 6678
    .faraddr ObjData_08 + 7172

ObjProfile_7:                                  ; ('stage', 5, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 3898
    .faraddr ObjData_01 + 4805
    .faraddr ObjData_01 + 5283
    .faraddr ObjData_08 + 8454                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_08 + 10222                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_7
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 883                         ; PH_NIDS
    .faraddr ObjData_08 + 15248                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_7
ObjLists_7:
    .faraddr ObjData_08 + 11272
    .faraddr ObjData_08 + 11272
    .faraddr ObjData_08 + 11286
    .faraddr ObjData_08 + 11304
    .faraddr ObjData_08 + 11322
    .faraddr ObjData_08 + 11336
    .faraddr ObjData_08 + 11350
    .faraddr ObjData_08 + 11364
    .faraddr ObjData_08 + 11378
    .faraddr ObjData_08 + 11392
    .faraddr ObjData_08 + 11406
    .faraddr ObjData_08 + 11424
    .faraddr ObjData_08 + 11442
    .faraddr ObjData_08 + 11460
    .faraddr ObjData_08 + 11474
    .faraddr ObjData_08 + 11492
    .faraddr ObjData_08 + 11510
    .faraddr ObjData_08 + 11528
    .faraddr ObjData_08 + 11542
    .faraddr ObjData_08 + 11556
    .faraddr ObjData_08 + 11574
    .faraddr ObjData_08 + 11592
    .faraddr ObjData_08 + 11610
    .faraddr ObjData_08 + 11624
    .faraddr ObjData_08 + 11638
    .faraddr ObjData_08 + 11656
    .faraddr ObjData_08 + 11670
    .faraddr ObjData_08 + 11684
    .faraddr ObjData_08 + 11698
    .faraddr ObjData_08 + 11720
    .faraddr ObjData_08 + 11738
    .faraddr ObjData_08 + 11756
    .faraddr ObjData_08 + 11770
    .faraddr ObjData_08 + 11788
    .faraddr ObjData_08 + 11806
    .faraddr ObjData_08 + 11824
    .faraddr ObjData_08 + 11842
    .faraddr ObjData_08 + 11868
    .faraddr ObjData_08 + 11886
    .faraddr ObjData_08 + 11896
    .faraddr ObjData_08 + 11906
    .faraddr ObjData_08 + 11920
    .faraddr ObjData_08 + 11934
    .faraddr ObjData_08 + 11948
    .faraddr ObjData_08 + 11962
    .faraddr ObjData_08 + 11988
    .faraddr ObjData_08 + 12002
    .faraddr ObjData_08 + 12016
    .faraddr ObjData_08 + 12030
    .faraddr ObjData_08 + 12048
    .faraddr ObjData_08 + 12070
    .faraddr ObjData_08 + 12092
    .faraddr ObjData_08 + 11824
    .faraddr ObjData_08 + 12118
    .faraddr ObjData_06 + 20102
    .faraddr ObjData_08 + 12140
    .faraddr ObjData_08 + 12162
    .faraddr ObjData_08 + 12176
    .faraddr ObjData_08 + 12190
    .faraddr ObjData_08 + 12200
    .faraddr ObjData_08 + 12234
    .faraddr ObjData_08 + 12248
    .faraddr ObjData_08 + 12258
    .faraddr ObjData_08 + 12268
    .faraddr ObjData_08 + 12278
    .faraddr ObjData_08 + 12300
    .faraddr ObjData_08 + 12322
    .faraddr ObjData_08 + 12344
    .faraddr ObjData_08 + 12366
    .faraddr ObjData_06 + 28994
    .faraddr ObjData_08 + 12388
    .faraddr ObjData_08 + 12388
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 11720
    .faraddr ObjData_08 + 11788
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12476
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12542
    .faraddr ObjData_08 + 12580
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12646
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12712
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 12414
    .faraddr ObjData_08 + 12414
    .faraddr 0
    .faraddr ObjData_08 + 12778
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 12844
    .faraddr ObjData_08 + 13294
    .faraddr ObjData_08 + 13808
    .faraddr ObjData_08 + 14366
    .faraddr ObjData_08 + 14496
    .faraddr ObjData_08 + 14990

ObjProfile_8:                                  ; ('stage', 6, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 8582
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 16900
    .faraddr ObjData_01 + 17832
    .faraddr ObjData_01 + 8582
    .faraddr ObjData_08 + 16272                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_08 + 18184                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_8
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 955                         ; PH_NIDS
    .faraddr ObjData_08 + 24178                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_8
ObjLists_8:
    .faraddr ObjData_08 + 19458
    .faraddr ObjData_08 + 19458
    .faraddr ObjData_08 + 19480
    .faraddr ObjData_08 + 19502
    .faraddr ObjData_08 + 19524
    .faraddr ObjData_08 + 19546
    .faraddr ObjData_08 + 19568
    .faraddr ObjData_08 + 19586
    .faraddr ObjData_08 + 19604
    .faraddr ObjData_08 + 19630
    .faraddr ObjData_08 + 19652
    .faraddr ObjData_08 + 19670
    .faraddr ObjData_08 + 19692
    .faraddr ObjData_08 + 19714
    .faraddr ObjData_08 + 19732
    .faraddr ObjData_08 + 19750
    .faraddr ObjData_08 + 19772
    .faraddr ObjData_08 + 19794
    .faraddr ObjData_08 + 3644
    .faraddr ObjData_08 + 19692
    .faraddr ObjData_08 + 19714
    .faraddr ObjData_08 + 19816
    .faraddr ObjData_08 + 19838
    .faraddr ObjData_08 + 19568
    .faraddr ObjData_08 + 19860
    .faraddr ObjData_08 + 19882
    .faraddr ObjData_08 + 19904
    .faraddr ObjData_08 + 19652
    .faraddr ObjData_08 + 19926
    .faraddr ObjData_08 + 19948
    .faraddr ObjData_08 + 19970
    .faraddr ObjData_08 + 19568
    .faraddr ObjData_08 + 19988
    .faraddr ObjData_08 + 20006
    .faraddr ObjData_08 + 20028
    .faraddr ObjData_08 + 19652
    .faraddr ObjData_08 + 20046
    .faraddr ObjData_08 + 20064
    .faraddr ObjData_08 + 20090
    .faraddr ObjData_08 + 20116
    .faraddr ObjData_08 + 20142
    .faraddr ObjData_08 + 20168
    .faraddr ObjData_08 + 20194
    .faraddr ObjData_08 + 20220
    .faraddr ObjData_08 + 20246
    .faraddr ObjData_08 + 20264
    .faraddr ObjData_08 + 20282
    .faraddr ObjData_08 + 20300
    .faraddr ObjData_08 + 20318
    .faraddr ObjData_08 + 20336
    .faraddr ObjData_08 + 20354
    .faraddr ObjData_08 + 20376
    .faraddr ObjData_08 + 20398
    .faraddr ObjData_08 + 20424
    .faraddr ObjData_08 + 20450
    .faraddr ObjData_08 + 20476
    .faraddr ObjData_08 + 20502
    .faraddr ObjData_08 + 20528
    .faraddr ObjData_08 + 20554
    .faraddr ObjData_08 + 20576
    .faraddr ObjData_08 + 20602
    .faraddr ObjData_08 + 20628
    .faraddr ObjData_08 + 20654
    .faraddr ObjData_08 + 20680
    .faraddr ObjData_08 + 20706
    .faraddr ObjData_08 + 20732
    .faraddr ObjData_08 + 20758
    .faraddr ObjData_08 + 20784
    .faraddr ObjData_08 + 20810
    .faraddr ObjData_08 + 20836
    .faraddr ObjData_08 + 20858
    .faraddr ObjData_08 + 20064
    .faraddr ObjData_08 + 20318
    .faraddr ObjData_08 + 19948
    .faraddr ObjData_08 + 20006
    .faraddr ObjData_08 + 20880
    .faraddr ObjData_08 + 20922
    .faraddr ObjData_08 + 20964
    .faraddr ObjData_08 + 20990
    .faraddr ObjData_08 + 21012
    .faraddr ObjData_08 + 21038
    .faraddr ObjData_08 + 21060
    .faraddr ObjData_08 + 21086
    .faraddr ObjData_08 + 21108
    .faraddr ObjData_08 + 21138
    .faraddr ObjData_07 + 5278
    .faraddr ObjData_06 + 21448
    .faraddr ObjData_08 + 21160
    .faraddr ObjData_08 + 21182
    .faraddr ObjData_08 + 21200
    .faraddr ObjData_08 + 21182
    .faraddr ObjData_08 + 21200
    .faraddr ObjData_08 + 21218
    .faraddr ObjData_08 + 21240
    .faraddr ObjData_08 + 21262
    .faraddr ObjData_08 + 21328
    .faraddr ObjData_08 + 21342
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 21368
    .faraddr ObjData_08 + 21382
    .faraddr ObjData_08 + 21408
    .faraddr ObjData_08 + 21414
    .faraddr ObjData_08 + 21468
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 21486
    .faraddr ObjData_08 + 21872
    .faraddr ObjData_08 + 22354
    .faraddr ObjData_08 + 23020
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 23278
    .faraddr ObjData_08 + 23920

ObjProfile_9:                                  ; ('stage', 6, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 8582
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 16900
    .faraddr ObjData_01 + 17832
    .faraddr ObjData_01 + 8582
    .faraddr ObjData_08 + 25202                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_08 + 26964                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_9
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 880                         ; PH_NIDS
    .faraddr ObjData_09 + 900                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_9
ObjLists_9:
    .faraddr ObjData_08 + 28222
    .faraddr ObjData_08 + 28222
    .faraddr ObjData_08 + 28236
    .faraddr ObjData_08 + 28254
    .faraddr ObjData_08 + 28272
    .faraddr ObjData_08 + 28286
    .faraddr ObjData_08 + 28300
    .faraddr ObjData_08 + 28314
    .faraddr ObjData_08 + 28328
    .faraddr ObjData_08 + 28342
    .faraddr ObjData_08 + 28356
    .faraddr ObjData_08 + 28374
    .faraddr ObjData_08 + 28392
    .faraddr ObjData_08 + 28410
    .faraddr ObjData_08 + 28424
    .faraddr ObjData_08 + 28442
    .faraddr ObjData_08 + 28460
    .faraddr ObjData_08 + 28478
    .faraddr ObjData_08 + 28492
    .faraddr ObjData_08 + 28506
    .faraddr ObjData_08 + 28524
    .faraddr ObjData_08 + 28542
    .faraddr ObjData_08 + 28560
    .faraddr ObjData_08 + 28574
    .faraddr ObjData_08 + 28588
    .faraddr ObjData_08 + 28606
    .faraddr ObjData_08 + 28620
    .faraddr ObjData_08 + 28634
    .faraddr ObjData_08 + 28648
    .faraddr ObjData_08 + 28670
    .faraddr ObjData_08 + 28688
    .faraddr ObjData_08 + 28706
    .faraddr ObjData_06 + 28634
    .faraddr ObjData_07 + 11134
    .faraddr ObjData_08 + 28720
    .faraddr ObjData_07 + 25814
    .faraddr ObjData_08 + 28738
    .faraddr ObjData_08 + 28764
    .faraddr ObjData_08 + 28782
    .faraddr ObjData_08 + 28792
    .faraddr ObjData_08 + 28802
    .faraddr ObjData_08 + 28816
    .faraddr ObjData_08 + 28830
    .faraddr ObjData_08 + 28844
    .faraddr ObjData_08 + 28858
    .faraddr ObjData_08 + 28884
    .faraddr ObjData_07 + 11312
    .faraddr ObjData_08 + 28898
    .faraddr ObjData_06 + 28928
    .faraddr ObjData_08 + 28912
    .faraddr ObjData_08 + 28934
    .faraddr ObjData_08 + 28956
    .faraddr ObjData_07 + 25814
    .faraddr ObjData_08 + 28982
    .faraddr ObjData_08 + 29004
    .faraddr ObjData_08 + 29026
    .faraddr ObjData_08 + 29048
    .faraddr ObjData_08 + 29062
    .faraddr ObjData_08 + 29076
    .faraddr ObjData_08 + 29086
    .faraddr ObjData_08 + 29120
    .faraddr ObjData_08 + 29134
    .faraddr ObjData_08 + 29144
    .faraddr ObjData_08 + 29154
    .faraddr ObjData_08 + 29164
    .faraddr ObjData_08 + 29186
    .faraddr ObjData_08 + 29208
    .faraddr ObjData_08 + 29230
    .faraddr ObjData_08 + 29252
    .faraddr ObjData_08 + 29274
    .faraddr ObjData_08 + 29288
    .faraddr ObjData_08 + 29288
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 28670
    .faraddr ObjData_07 + 11134
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29376
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29442
    .faraddr ObjData_08 + 29480
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29546
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29612
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29678
    .faraddr ObjData_08 + 29684
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 29750
    .faraddr ObjData_08 + 30136
    .faraddr ObjData_08 + 30618
    .faraddr ObjData_08 + 31284
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 0
    .faraddr ObjData_09 + 642

ObjProfile_10:                                  ; ('stage', 7, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 18464
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 22093
    .faraddr ObjData_01 + 23004
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_09 + 1924                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_09 + 3636                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_10
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 855                         ; PH_NIDS
    .faraddr ObjData_09 + 8218                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_10
ObjLists_10:
    .faraddr ObjData_07 + 17796
    .faraddr ObjData_07 + 17796
    .faraddr ObjData_07 + 17818
    .faraddr ObjData_09 + 4758
    .faraddr ObjData_06 + 20182
    .faraddr ObjData_09 + 4780
    .faraddr ObjData_09 + 4802
    .faraddr ObjData_09 + 4820
    .faraddr ObjData_09 + 4838
    .faraddr ObjData_09 + 4864
    .faraddr ObjData_09 + 4886
    .faraddr ObjData_09 + 4904
    .faraddr ObjData_09 + 4926
    .faraddr ObjData_09 + 4948
    .faraddr ObjData_09 + 4966
    .faraddr ObjData_09 + 4984
    .faraddr ObjData_09 + 5006
    .faraddr ObjData_09 + 5028
    .faraddr ObjData_06 + 20522
    .faraddr ObjData_09 + 4926
    .faraddr ObjData_09 + 4948
    .faraddr ObjData_09 + 5050
    .faraddr ObjData_09 + 5072
    .faraddr ObjData_09 + 4802
    .faraddr ObjData_09 + 5094
    .faraddr ObjData_09 + 5116
    .faraddr ObjData_09 + 5138
    .faraddr ObjData_09 + 4886
    .faraddr ObjData_09 + 5160
    .faraddr ObjData_09 + 5182
    .faraddr ObjData_09 + 5204
    .faraddr ObjData_09 + 4802
    .faraddr ObjData_09 + 5222
    .faraddr ObjData_09 + 5240
    .faraddr ObjData_09 + 5262
    .faraddr ObjData_09 + 4886
    .faraddr ObjData_09 + 5280
    .faraddr ObjData_09 + 5298
    .faraddr ObjData_09 + 5324
    .faraddr ObjData_09 + 5350
    .faraddr ObjData_09 + 5376
    .faraddr ObjData_09 + 5402
    .faraddr ObjData_09 + 5428
    .faraddr ObjData_09 + 5454
    .faraddr ObjData_09 + 5480
    .faraddr ObjData_09 + 5498
    .faraddr ObjData_09 + 5516
    .faraddr ObjData_09 + 5534
    .faraddr ObjData_09 + 5552
    .faraddr ObjData_09 + 5570
    .faraddr ObjData_09 + 5588
    .faraddr ObjData_09 + 5610
    .faraddr ObjData_09 + 5632
    .faraddr ObjData_09 + 5658
    .faraddr ObjData_09 + 5684
    .faraddr ObjData_09 + 5710
    .faraddr ObjData_09 + 5736
    .faraddr ObjData_09 + 5762
    .faraddr ObjData_09 + 5788
    .faraddr ObjData_09 + 5810
    .faraddr ObjData_09 + 5836
    .faraddr ObjData_09 + 5862
    .faraddr ObjData_09 + 5888
    .faraddr ObjData_09 + 5914
    .faraddr ObjData_09 + 5940
    .faraddr ObjData_09 + 5966
    .faraddr ObjData_09 + 5992
    .faraddr ObjData_09 + 6018
    .faraddr ObjData_09 + 6044
    .faraddr ObjData_09 + 6070
    .faraddr ObjData_09 + 6092
    .faraddr ObjData_09 + 5298
    .faraddr ObjData_09 + 5552
    .faraddr ObjData_09 + 5182
    .faraddr ObjData_09 + 5240
    .faraddr ObjData_09 + 6114
    .faraddr ObjData_09 + 6156
    .faraddr ObjData_09 + 6198
    .faraddr ObjData_09 + 6224
    .faraddr ObjData_09 + 6246
    .faraddr ObjData_09 + 6272
    .faraddr ObjData_09 + 6294
    .faraddr ObjData_09 + 6320
    .faraddr ObjData_09 + 6342
    .faraddr ObjData_09 + 6372
    .faraddr ObjData_09 + 6394
    .faraddr ObjData_09 + 6416
    .faraddr ObjData_09 + 6438
    .faraddr ObjData_09 + 6460
    .faraddr ObjData_09 + 6478
    .faraddr ObjData_09 + 6460
    .faraddr ObjData_09 + 6478
    .faraddr ObjData_09 + 6496
    .faraddr ObjData_09 + 6518
    .faraddr ObjData_09 + 6540
    .faraddr ObjData_09 + 6606
    .faraddr ObjData_09 + 6620
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 6646
    .faraddr ObjData_09 + 6660
    .faraddr 0
    .faraddr ObjData_09 + 6686
    .faraddr ObjData_09 + 6740
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 6758
    .faraddr ObjData_09 + 7104
    .faraddr ObjData_09 + 7554
    .faraddr ObjData_09 + 7684
    .faraddr 0
    .faraddr ObjData_09 + 7942
    .faraddr ObjData_09 + 8200

ObjProfile_11:                                  ; ('stage', 7, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 18464
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 22093
    .faraddr ObjData_01 + 23004
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_09 + 9242                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_09 + 10808                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_11
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 782                         ; PH_NIDS
    .faraddr ObjData_09 + 14908                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_11
ObjLists_11:
    .faraddr ObjData_09 + 11922
    .faraddr ObjData_09 + 11922
    .faraddr ObjData_09 + 11936
    .faraddr ObjData_09 + 11954
    .faraddr ObjData_09 + 11972
    .faraddr ObjData_09 + 11986
    .faraddr ObjData_09 + 12000
    .faraddr ObjData_09 + 12014
    .faraddr ObjData_09 + 12028
    .faraddr ObjData_09 + 12042
    .faraddr ObjData_09 + 12056
    .faraddr ObjData_09 + 12074
    .faraddr ObjData_09 + 12092
    .faraddr ObjData_09 + 12110
    .faraddr ObjData_09 + 12124
    .faraddr ObjData_09 + 12142
    .faraddr ObjData_09 + 12160
    .faraddr ObjData_09 + 12178
    .faraddr ObjData_09 + 12192
    .faraddr ObjData_06 + 28884
    .faraddr ObjData_09 + 12206
    .faraddr ObjData_09 + 12224
    .faraddr ObjData_09 + 12242
    .faraddr ObjData_09 + 12256
    .faraddr ObjData_09 + 12270
    .faraddr ObjData_09 + 12288
    .faraddr ObjData_09 + 12302
    .faraddr ObjData_09 + 12316
    .faraddr ObjData_09 + 12330
    .faraddr ObjData_09 + 12352
    .faraddr ObjData_09 + 12370
    .faraddr ObjData_09 + 12388
    .faraddr ObjData_09 + 12402
    .faraddr ObjData_06 + 29090
    .faraddr ObjData_09 + 12420
    .faraddr ObjData_09 + 12438
    .faraddr ObjData_09 + 12456
    .faraddr ObjData_08 + 20336
    .faraddr ObjData_09 + 12482
    .faraddr ObjData_09 + 12492
    .faraddr ObjData_09 + 12502
    .faraddr ObjData_09 + 12516
    .faraddr ObjData_07 + 26320
    .faraddr ObjData_07 + 26334
    .faraddr ObjData_09 + 12530
    .faraddr ObjData_09 + 12556
    .faraddr ObjData_09 + 12570
    .faraddr ObjData_09 + 12584
    .faraddr ObjData_09 + 12598
    .faraddr ObjData_09 + 12616
    .faraddr ObjData_09 + 12638
    .faraddr ObjData_09 + 12660
    .faraddr ObjData_09 + 12438
    .faraddr ObjData_09 + 12686
    .faraddr ObjData_09 + 12708
    .faraddr ObjData_09 + 12730
    .faraddr ObjData_09 + 12752
    .faraddr ObjData_09 + 12766
    .faraddr ObjData_09 + 12780
    .faraddr ObjData_09 + 12790
    .faraddr ObjData_09 + 12824
    .faraddr ObjData_09 + 12838
    .faraddr ObjData_09 + 12848
    .faraddr ObjData_09 + 12858
    .faraddr ObjData_09 + 12868
    .faraddr ObjData_09 + 12890
    .faraddr ObjData_09 + 12912
    .faraddr ObjData_09 + 12934
    .faraddr ObjData_09 + 12956
    .faraddr ObjData_09 + 12978
    .faraddr ObjData_09 + 12992
    .faraddr ObjData_09 + 12992
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 12352
    .faraddr ObjData_06 + 29090
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13080
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13146
    .faraddr ObjData_09 + 13184
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13250
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13316
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 13018
    .faraddr ObjData_09 + 13018
    .faraddr 0
    .faraddr ObjData_09 + 13382
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 13448
    .faraddr ObjData_09 + 13794
    .faraddr ObjData_09 + 14244
    .faraddr ObjData_09 + 14374
    .faraddr 0
    .faraddr ObjData_09 + 14632
    .faraddr ObjData_09 + 14890

ObjProfile_12:                                  ; ('stage', 8, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 23018
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 26100
    .faraddr ObjData_01 + 27996
    .faraddr ObjData_01 + 28064
    .faraddr ObjData_09 + 15932                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_09 + 17688                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_12
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 877                         ; PH_NIDS
    .faraddr ObjData_09 + 22502                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_12
ObjLists_12:
    .faraddr ObjData_09 + 18994
    .faraddr ObjData_09 + 18994
    .faraddr ObjData_09 + 19016
    .faraddr ObjData_09 + 19038
    .faraddr ObjData_09 + 19060
    .faraddr ObjData_08 + 19692
    .faraddr ObjData_09 + 19082
    .faraddr ObjData_09 + 19100
    .faraddr ObjData_08 + 3618
    .faraddr ObjData_09 + 19118
    .faraddr ObjData_09 + 19140
    .faraddr ObjData_09 + 19158
    .faraddr ObjData_09 + 19180
    .faraddr ObjData_09 + 19202
    .faraddr ObjData_09 + 19220
    .faraddr ObjData_09 + 19238
    .faraddr ObjData_09 + 19260
    .faraddr ObjData_09 + 19282
    .faraddr ObjData_09 + 19304
    .faraddr ObjData_09 + 19180
    .faraddr ObjData_09 + 19202
    .faraddr ObjData_09 + 19330
    .faraddr ObjData_09 + 19352
    .faraddr ObjData_09 + 19082
    .faraddr ObjData_09 + 19374
    .faraddr ObjData_09 + 19396
    .faraddr ObjData_09 + 19418
    .faraddr ObjData_09 + 19140
    .faraddr ObjData_09 + 19440
    .faraddr ObjData_09 + 19462
    .faraddr ObjData_09 + 19484
    .faraddr ObjData_09 + 19082
    .faraddr ObjData_09 + 19502
    .faraddr ObjData_09 + 19520
    .faraddr ObjData_09 + 19542
    .faraddr ObjData_09 + 19140
    .faraddr ObjData_09 + 19560
    .faraddr ObjData_09 + 19578
    .faraddr ObjData_06 + 20522
    .faraddr ObjData_06 + 20548
    .faraddr ObjData_06 + 20574
    .faraddr ObjData_06 + 20600
    .faraddr ObjData_09 + 19604
    .faraddr ObjData_09 + 19630
    .faraddr ObjData_09 + 19656
    .faraddr ObjData_09 + 19674
    .faraddr ObjData_09 + 19692
    .faraddr ObjData_09 + 19710
    .faraddr ObjData_09 + 19728
    .faraddr ObjData_09 + 19746
    .faraddr ObjData_09 + 19764
    .faraddr ObjData_09 + 19786
    .faraddr ObjData_09 + 19808
    .faraddr ObjData_09 + 19834
    .faraddr ObjData_09 + 19860
    .faraddr ObjData_09 + 19886
    .faraddr ObjData_09 + 19912
    .faraddr ObjData_09 + 19938
    .faraddr ObjData_09 + 19964
    .faraddr ObjData_09 + 19986
    .faraddr ObjData_09 + 20012
    .faraddr ObjData_09 + 20038
    .faraddr ObjData_09 + 20064
    .faraddr ObjData_09 + 20090
    .faraddr ObjData_09 + 20116
    .faraddr ObjData_09 + 20142
    .faraddr ObjData_09 + 20168
    .faraddr ObjData_09 + 20194
    .faraddr ObjData_09 + 20220
    .faraddr ObjData_09 + 20246
    .faraddr ObjData_08 + 20990
    .faraddr ObjData_09 + 19578
    .faraddr ObjData_09 + 19728
    .faraddr ObjData_09 + 19462
    .faraddr ObjData_09 + 19520
    .faraddr ObjData_09 + 20268
    .faraddr ObjData_09 + 20310
    .faraddr ObjData_09 + 20352
    .faraddr ObjData_09 + 20378
    .faraddr ObjData_09 + 20400
    .faraddr ObjData_09 + 20426
    .faraddr ObjData_09 + 20448
    .faraddr ObjData_09 + 20474
    .faraddr ObjData_09 + 20496
    .faraddr ObjData_09 + 20526
    .faraddr ObjData_07 + 5410
    .faraddr ObjData_09 + 20548
    .faraddr ObjData_09 + 20570
    .faraddr ObjData_09 + 20592
    .faraddr ObjData_09 + 20610
    .faraddr ObjData_09 + 20592
    .faraddr ObjData_09 + 20610
    .faraddr ObjData_09 + 20628
    .faraddr ObjData_09 + 20650
    .faraddr ObjData_09 + 20672
    .faraddr ObjData_09 + 20738
    .faraddr ObjData_09 + 20752
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 20778
    .faraddr ObjData_09 + 20792
    .faraddr 0
    .faraddr ObjData_09 + 20818
    .faraddr ObjData_09 + 20872
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 20890
    .faraddr ObjData_09 + 21152
    .faraddr ObjData_09 + 21410
    .faraddr ObjData_09 + 21928
    .faraddr ObjData_09 + 22186
    .faraddr ObjData_09 + 22316

ObjProfile_13:                                  ; ('stage', 8, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 23018
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 26100
    .faraddr ObjData_01 + 27996
    .faraddr ObjData_01 + 28064
    .faraddr ObjData_09 + 23526                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_09 + 25132                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_13
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 802                         ; PH_NIDS
    .faraddr ObjData_09 + 29450                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_13
ObjLists_13:
    .faraddr ObjData_09 + 26422
    .faraddr ObjData_09 + 26422
    .faraddr ObjData_09 + 26436
    .faraddr ObjData_09 + 26454
    .faraddr ObjData_09 + 26472
    .faraddr ObjData_09 + 26486
    .faraddr ObjData_09 + 26500
    .faraddr ObjData_09 + 26514
    .faraddr ObjData_09 + 26528
    .faraddr ObjData_09 + 26542
    .faraddr ObjData_09 + 26556
    .faraddr ObjData_09 + 26574
    .faraddr ObjData_09 + 26592
    .faraddr ObjData_08 + 28560
    .faraddr ObjData_09 + 26610
    .faraddr ObjData_09 + 26628
    .faraddr ObjData_09 + 26646
    .faraddr ObjData_09 + 26664
    .faraddr ObjData_09 + 26678
    .faraddr ObjData_09 + 26692
    .faraddr ObjData_09 + 26710
    .faraddr ObjData_09 + 26728
    .faraddr ObjData_09 + 26746
    .faraddr ObjData_09 + 26760
    .faraddr ObjData_09 + 26774
    .faraddr ObjData_09 + 26792
    .faraddr ObjData_09 + 26806
    .faraddr ObjData_09 + 26820
    .faraddr ObjData_09 + 26834
    .faraddr ObjData_09 + 26856
    .faraddr ObjData_09 + 26874
    .faraddr ObjData_09 + 26892
    .faraddr ObjData_06 + 20164
    .faraddr ObjData_07 + 25928
    .faraddr ObjData_07 + 25946
    .faraddr ObjData_09 + 26906
    .faraddr ObjData_09 + 26924
    .faraddr ObjData_09 + 26950
    .faraddr ObjData_09 + 26968
    .faraddr ObjData_09 + 26978
    .faraddr ObjData_09 + 26988
    .faraddr ObjData_09 + 27002
    .faraddr ObjData_09 + 27016
    .faraddr ObjData_09 + 12288
    .faraddr ObjData_08 + 20116
    .faraddr ObjData_09 + 27030
    .faraddr ObjData_09 + 27044
    .faraddr ObjData_09 + 27058
    .faraddr ObjData_07 + 11510
    .faraddr ObjData_09 + 27072
    .faraddr ObjData_09 + 27094
    .faraddr ObjData_09 + 27116
    .faraddr ObjData_09 + 26906
    .faraddr ObjData_09 + 27142
    .faraddr ObjData_09 + 27164
    .faraddr ObjData_09 + 27186
    .faraddr ObjData_09 + 27208
    .faraddr ObjData_09 + 27222
    .faraddr ObjData_09 + 27236
    .faraddr ObjData_09 + 27246
    .faraddr ObjData_09 + 27280
    .faraddr ObjData_09 + 27294
    .faraddr ObjData_09 + 27304
    .faraddr ObjData_09 + 27314
    .faraddr ObjData_09 + 27324
    .faraddr ObjData_09 + 27346
    .faraddr ObjData_09 + 27368
    .faraddr ObjData_09 + 27390
    .faraddr ObjData_09 + 27412
    .faraddr ObjData_09 + 27434
    .faraddr ObjData_09 + 27448
    .faraddr ObjData_09 + 27448
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 26856
    .faraddr ObjData_07 + 25928
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27536
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27602
    .faraddr ObjData_09 + 27640
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27706
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 13080
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr 0
    .faraddr ObjData_09 + 27772
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 27838
    .faraddr ObjData_09 + 28100
    .faraddr ObjData_09 + 28358
    .faraddr ObjData_09 + 28876
    .faraddr ObjData_09 + 29134
    .faraddr ObjData_09 + 29264

ObjProfile_14:                                  ; ('stage', 9, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 2207
    .faraddr ObjData_02 + 3249
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_10 + 0                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_10 + 1660                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_14
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 829                         ; PH_NIDS
    .faraddr ObjData_10 + 7096                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_14
ObjLists_14:
    .faraddr ObjData_10 + 2798
    .faraddr ObjData_10 + 2798
    .faraddr ObjData_10 + 2820
    .faraddr ObjData_10 + 2842
    .faraddr ObjData_10 + 2864
    .faraddr ObjData_10 + 2886
    .faraddr ObjData_10 + 2908
    .faraddr ObjData_10 + 2926
    .faraddr ObjData_10 + 2944
    .faraddr ObjData_10 + 2970
    .faraddr ObjData_10 + 2992
    .faraddr ObjData_10 + 3010
    .faraddr ObjData_10 + 3032
    .faraddr ObjData_10 + 3054
    .faraddr ObjData_10 + 3072
    .faraddr ObjData_10 + 3090
    .faraddr ObjData_10 + 3112
    .faraddr ObjData_10 + 3134
    .faraddr ObjData_10 + 3156
    .faraddr ObjData_10 + 3032
    .faraddr ObjData_10 + 3054
    .faraddr ObjData_10 + 3182
    .faraddr ObjData_10 + 3204
    .faraddr ObjData_10 + 2908
    .faraddr ObjData_10 + 3226
    .faraddr ObjData_10 + 3248
    .faraddr ObjData_10 + 3270
    .faraddr ObjData_10 + 2992
    .faraddr ObjData_10 + 3292
    .faraddr ObjData_10 + 3314
    .faraddr ObjData_10 + 3336
    .faraddr ObjData_10 + 2908
    .faraddr ObjData_10 + 3354
    .faraddr ObjData_10 + 3372
    .faraddr ObjData_10 + 3394
    .faraddr ObjData_10 + 2992
    .faraddr ObjData_10 + 3412
    .faraddr ObjData_10 + 3430
    .faraddr ObjData_10 + 3456
    .faraddr ObjData_10 + 3482
    .faraddr ObjData_10 + 3508
    .faraddr ObjData_10 + 3534
    .faraddr ObjData_10 + 3560
    .faraddr ObjData_10 + 3586
    .faraddr ObjData_10 + 3612
    .faraddr ObjData_10 + 3630
    .faraddr ObjData_10 + 3648
    .faraddr ObjData_10 + 3666
    .faraddr ObjData_10 + 3684
    .faraddr ObjData_10 + 3702
    .faraddr ObjData_10 + 3720
    .faraddr ObjData_10 + 3742
    .faraddr ObjData_10 + 3764
    .faraddr ObjData_10 + 3790
    .faraddr ObjData_10 + 3816
    .faraddr ObjData_10 + 3842
    .faraddr ObjData_10 + 3868
    .faraddr ObjData_10 + 3894
    .faraddr ObjData_10 + 3920
    .faraddr ObjData_10 + 3942
    .faraddr ObjData_10 + 3968
    .faraddr ObjData_10 + 3994
    .faraddr ObjData_10 + 4020
    .faraddr ObjData_10 + 4046
    .faraddr ObjData_10 + 4072
    .faraddr ObjData_10 + 4098
    .faraddr ObjData_10 + 4124
    .faraddr ObjData_10 + 4150
    .faraddr ObjData_10 + 4176
    .faraddr ObjData_10 + 4202
    .faraddr ObjData_10 + 4224
    .faraddr ObjData_10 + 3430
    .faraddr ObjData_10 + 3684
    .faraddr ObjData_10 + 3314
    .faraddr ObjData_10 + 3372
    .faraddr ObjData_10 + 4246
    .faraddr ObjData_10 + 4288
    .faraddr ObjData_10 + 4330
    .faraddr ObjData_10 + 4356
    .faraddr ObjData_10 + 4378
    .faraddr ObjData_10 + 4404
    .faraddr ObjData_10 + 4426
    .faraddr ObjData_10 + 4452
    .faraddr ObjData_10 + 4474
    .faraddr ObjData_10 + 4504
    .faraddr ObjData_10 + 4526
    .faraddr ObjData_10 + 4548
    .faraddr ObjData_09 + 27390
    .faraddr ObjData_10 + 4570
    .faraddr ObjData_10 + 4588
    .faraddr ObjData_10 + 4570
    .faraddr ObjData_10 + 4588
    .faraddr ObjData_10 + 4606
    .faraddr ObjData_10 + 4628
    .faraddr ObjData_10 + 4650
    .faraddr ObjData_10 + 4716
    .faraddr ObjData_10 + 4730
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 4756
    .faraddr ObjData_10 + 4770
    .faraddr 0
    .faraddr ObjData_10 + 4796
    .faraddr ObjData_10 + 4850
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 4868
    .faraddr ObjData_10 + 4982
    .faraddr ObjData_10 + 5736
    .faraddr ObjData_10 + 6170
    .faraddr ObjData_10 + 6656
    .faraddr ObjData_10 + 6714

ObjProfile_15:                                  ; ('stage', 9, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 2207
    .faraddr ObjData_02 + 3249
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_10 + 8120                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_10 + 9638                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_15
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 758                         ; PH_NIDS
    .faraddr ObjData_10 + 14532                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_15
ObjLists_15:
    .faraddr ObjData_10 + 10776
    .faraddr ObjData_10 + 10776
    .faraddr ObjData_10 + 10790
    .faraddr ObjData_10 + 10808
    .faraddr ObjData_10 + 10826
    .faraddr ObjData_10 + 10840
    .faraddr ObjData_10 + 10854
    .faraddr ObjData_10 + 10868
    .faraddr ObjData_10 + 10882
    .faraddr ObjData_10 + 10896
    .faraddr ObjData_10 + 10910
    .faraddr ObjData_10 + 10928
    .faraddr ObjData_10 + 10946
    .faraddr ObjData_10 + 10964
    .faraddr ObjData_10 + 10978
    .faraddr ObjData_10 + 10996
    .faraddr ObjData_10 + 11014
    .faraddr ObjData_10 + 11032
    .faraddr ObjData_10 + 11046
    .faraddr ObjData_10 + 11060
    .faraddr ObjData_10 + 11078
    .faraddr ObjData_10 + 11096
    .faraddr ObjData_10 + 11114
    .faraddr ObjData_10 + 11128
    .faraddr ObjData_10 + 11142
    .faraddr ObjData_10 + 11160
    .faraddr ObjData_10 + 11174
    .faraddr ObjData_10 + 11188
    .faraddr ObjData_10 + 11202
    .faraddr ObjData_10 + 11224
    .faraddr ObjData_10 + 11242
    .faraddr ObjData_10 + 11260
    .faraddr ObjData_10 + 11274
    .faraddr ObjData_10 + 11292
    .faraddr ObjData_10 + 11310
    .faraddr ObjData_10 + 11328
    .faraddr ObjData_10 + 11346
    .faraddr ObjData_10 + 11372
    .faraddr ObjData_10 + 11390
    .faraddr ObjData_10 + 11400
    .faraddr ObjData_10 + 11410
    .faraddr ObjData_10 + 11424
    .faraddr ObjData_10 + 11438
    .faraddr ObjData_10 + 11452
    .faraddr ObjData_10 + 11466
    .faraddr ObjData_10 + 11492
    .faraddr ObjData_10 + 11506
    .faraddr ObjData_10 + 11520
    .faraddr ObjData_10 + 11534
    .faraddr ObjData_10 + 11552
    .faraddr ObjData_10 + 11574
    .faraddr ObjData_10 + 11596
    .faraddr ObjData_10 + 11328
    .faraddr ObjData_10 + 11622
    .faraddr ObjData_10 + 11644
    .faraddr ObjData_10 + 11666
    .faraddr ObjData_10 + 11688
    .faraddr ObjData_10 + 11702
    .faraddr ObjData_10 + 11716
    .faraddr ObjData_10 + 11726
    .faraddr ObjData_10 + 11760
    .faraddr ObjData_10 + 11774
    .faraddr ObjData_10 + 11784
    .faraddr ObjData_10 + 11794
    .faraddr ObjData_10 + 11804
    .faraddr ObjData_10 + 11826
    .faraddr ObjData_10 + 11848
    .faraddr ObjData_10 + 11870
    .faraddr ObjData_10 + 11892
    .faraddr ObjData_07 + 11252
    .faraddr ObjData_10 + 11914
    .faraddr ObjData_10 + 11914
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11224
    .faraddr ObjData_10 + 11292
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 12002
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 12068
    .faraddr ObjData_10 + 12106
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 12172
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_08 + 12580
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 11940
    .faraddr ObjData_10 + 11940
    .faraddr 0
    .faraddr ObjData_10 + 12238
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 12304
    .faraddr ObjData_10 + 12418
    .faraddr ObjData_10 + 13172
    .faraddr ObjData_10 + 13606
    .faraddr ObjData_10 + 14092
    .faraddr ObjData_10 + 14150

ObjProfile_16:                                  ; ('stage', 10, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 3485
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 9612
    .faraddr ObjData_02 + 10560
    .faraddr ObjData_02 + 11765
    .faraddr ObjData_10 + 15556                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_10 + 17564                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_16
    .byte 137                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1003                         ; PH_NIDS
    .faraddr ObjData_10 + 23058                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_16
ObjLists_16:
    .faraddr ObjData_10 + 18734
    .faraddr ObjData_10 + 18734
    .faraddr ObjData_10 + 18756
    .faraddr ObjData_10 + 18778
    .faraddr ObjData_09 + 19352
    .faraddr ObjData_09 + 19374
    .faraddr ObjData_10 + 18800
    .faraddr ObjData_10 + 18818
    .faraddr ObjData_10 + 18836
    .faraddr ObjData_10 + 18862
    .faraddr ObjData_10 + 18884
    .faraddr ObjData_10 + 18902
    .faraddr ObjData_10 + 18924
    .faraddr ObjData_06 + 29090
    .faraddr ObjData_09 + 12420
    .faraddr ObjData_10 + 18946
    .faraddr ObjData_10 + 18968
    .faraddr ObjData_10 + 18990
    .faraddr ObjData_10 + 19012
    .faraddr ObjData_10 + 18924
    .faraddr ObjData_06 + 29090
    .faraddr ObjData_10 + 19038
    .faraddr ObjData_10 + 19060
    .faraddr ObjData_10 + 18800
    .faraddr ObjData_10 + 19082
    .faraddr ObjData_10 + 19104
    .faraddr ObjData_10 + 19126
    .faraddr ObjData_10 + 18884
    .faraddr ObjData_10 + 19148
    .faraddr ObjData_10 + 19170
    .faraddr ObjData_10 + 19192
    .faraddr ObjData_10 + 18800
    .faraddr ObjData_10 + 19210
    .faraddr ObjData_10 + 19228
    .faraddr ObjData_10 + 19250
    .faraddr ObjData_10 + 18884
    .faraddr ObjData_10 + 19268
    .faraddr ObjData_10 + 19286
    .faraddr ObjData_10 + 19312
    .faraddr ObjData_10 + 19338
    .faraddr ObjData_10 + 19364
    .faraddr ObjData_10 + 19390
    .faraddr ObjData_10 + 19416
    .faraddr ObjData_10 + 19442
    .faraddr ObjData_10 + 19468
    .faraddr ObjData_10 + 19486
    .faraddr ObjData_10 + 19504
    .faraddr ObjData_10 + 19522
    .faraddr ObjData_10 + 19540
    .faraddr ObjData_10 + 19558
    .faraddr ObjData_10 + 19576
    .faraddr ObjData_10 + 19598
    .faraddr ObjData_10 + 19620
    .faraddr ObjData_10 + 19646
    .faraddr ObjData_10 + 19672
    .faraddr ObjData_10 + 19698
    .faraddr ObjData_10 + 19724
    .faraddr ObjData_10 + 19750
    .faraddr ObjData_10 + 19776
    .faraddr ObjData_10 + 19798
    .faraddr ObjData_10 + 19824
    .faraddr ObjData_10 + 19850
    .faraddr ObjData_10 + 19876
    .faraddr ObjData_10 + 19902
    .faraddr ObjData_10 + 19928
    .faraddr ObjData_10 + 19954
    .faraddr ObjData_10 + 19980
    .faraddr ObjData_10 + 20006
    .faraddr ObjData_10 + 20032
    .faraddr ObjData_06 + 21618
    .faraddr ObjData_06 + 21640
    .faraddr ObjData_10 + 19286
    .faraddr ObjData_10 + 19540
    .faraddr ObjData_10 + 19170
    .faraddr ObjData_10 + 19228
    .faraddr ObjData_10 + 20058
    .faraddr ObjData_10 + 20100
    .faraddr ObjData_10 + 20142
    .faraddr ObjData_10 + 20168
    .faraddr ObjData_10 + 20190
    .faraddr ObjData_10 + 20216
    .faraddr ObjData_10 + 20238
    .faraddr ObjData_10 + 20264
    .faraddr ObjData_10 + 20286
    .faraddr ObjData_10 + 20316
    .faraddr ObjData_10 + 20338
    .faraddr ObjData_10 + 20360
    .faraddr ObjData_10 + 20382
    .faraddr ObjData_10 + 20404
    .faraddr ObjData_10 + 20422
    .faraddr ObjData_10 + 20404
    .faraddr ObjData_10 + 20422
    .faraddr ObjData_10 + 20440
    .faraddr ObjData_10 + 20462
    .faraddr ObjData_10 + 20484
    .faraddr ObjData_10 + 20550
    .faraddr ObjData_10 + 20564
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 20590
    .faraddr ObjData_10 + 20604
    .faraddr 0
    .faraddr ObjData_10 + 20630
    .faraddr ObjData_10 + 20684
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 20702
    .faraddr 0
    .faraddr ObjData_10 + 21472
    .faraddr ObjData_10 + 21730
    .faraddr ObjData_10 + 22244
    .faraddr ObjData_10 + 22758
    .faraddr ObjData_10 + 23016
    .faraddr ObjData_10 + 21472

ObjProfile_17:                                  ; ('stage', 10, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 3485
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 9612
    .faraddr ObjData_02 + 10560
    .faraddr ObjData_02 + 11765
    .faraddr ObjData_10 + 24082                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_10 + 25942                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_17
    .byte 137                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 929                         ; PH_NIDS
    .faraddr ObjData_10 + 30974                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_17
ObjLists_17:
    .faraddr ObjData_10 + 27096
    .faraddr ObjData_10 + 27096
    .faraddr ObjData_10 + 27110
    .faraddr ObjData_10 + 27128
    .faraddr ObjData_10 + 27146
    .faraddr ObjData_10 + 27160
    .faraddr ObjData_10 + 27174
    .faraddr ObjData_10 + 27188
    .faraddr ObjData_10 + 27202
    .faraddr ObjData_10 + 27216
    .faraddr ObjData_10 + 27230
    .faraddr ObjData_10 + 27248
    .faraddr ObjData_10 + 27266
    .faraddr ObjData_10 + 27284
    .faraddr ObjData_10 + 27298
    .faraddr ObjData_10 + 27316
    .faraddr ObjData_10 + 27334
    .faraddr ObjData_10 + 27352
    .faraddr ObjData_07 + 26056
    .faraddr ObjData_07 + 18004
    .faraddr ObjData_10 + 27366
    .faraddr ObjData_10 + 27384
    .faraddr ObjData_10 + 27402
    .faraddr ObjData_10 + 27416
    .faraddr ObjData_10 + 27430
    .faraddr ObjData_09 + 12388
    .faraddr ObjData_10 + 27448
    .faraddr ObjData_06 + 29076
    .faraddr ObjData_10 + 27462
    .faraddr ObjData_10 + 27484
    .faraddr ObjData_10 + 27502
    .faraddr ObjData_10 + 27520
    .faraddr ObjData_10 + 27534
    .faraddr ObjData_10 + 27552
    .faraddr ObjData_10 + 27570
    .faraddr ObjData_10 + 27588
    .faraddr ObjData_10 + 27606
    .faraddr ObjData_10 + 27632
    .faraddr ObjData_10 + 27650
    .faraddr ObjData_10 + 27660
    .faraddr ObjData_10 + 27670
    .faraddr ObjData_10 + 27684
    .faraddr ObjData_10 + 27698
    .faraddr ObjData_10 + 27712
    .faraddr ObjData_09 + 5298
    .faraddr ObjData_10 + 27726
    .faraddr ObjData_10 + 27740
    .faraddr ObjData_10 + 27754
    .faraddr ObjData_10 + 27768
    .faraddr ObjData_10 + 27786
    .faraddr ObjData_10 + 27808
    .faraddr ObjData_10 + 27830
    .faraddr ObjData_10 + 27588
    .faraddr ObjData_10 + 27856
    .faraddr ObjData_10 + 27878
    .faraddr ObjData_10 + 27900
    .faraddr ObjData_10 + 27922
    .faraddr ObjData_10 + 27936
    .faraddr ObjData_10 + 27950
    .faraddr ObjData_10 + 27960
    .faraddr ObjData_10 + 27994
    .faraddr ObjData_10 + 28008
    .faraddr ObjData_10 + 28018
    .faraddr ObjData_10 + 28028
    .faraddr ObjData_10 + 28038
    .faraddr ObjData_10 + 28060
    .faraddr ObjData_10 + 28082
    .faraddr ObjData_10 + 28104
    .faraddr ObjData_10 + 28126
    .faraddr ObjData_10 + 28148
    .faraddr ObjData_10 + 28162
    .faraddr ObjData_10 + 28162
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 27484
    .faraddr ObjData_10 + 27552
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28250
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28316
    .faraddr ObjData_10 + 28354
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28420
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28486
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 28188
    .faraddr ObjData_10 + 28188
    .faraddr 0
    .faraddr ObjData_10 + 28552
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 28618
    .faraddr 0
    .faraddr ObjData_10 + 29388
    .faraddr ObjData_10 + 29646
    .faraddr ObjData_10 + 30160
    .faraddr ObjData_10 + 30674
    .faraddr ObjData_10 + 30932
    .faraddr ObjData_10 + 29388

ObjProfile_18:                                  ; ('stage', 11, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 14053
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 16762
    .faraddr ObjData_02 + 16810
    .faraddr ObjData_02 + 20727
    .faraddr ObjData_11 + 0                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_11 + 1832                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_18
    .byte 133                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 915                         ; PH_NIDS
    .faraddr ObjData_11 + 4960                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_18
ObjLists_18:
    .faraddr ObjData_09 + 18994
    .faraddr ObjData_09 + 18994
    .faraddr ObjData_09 + 19016
    .faraddr ObjData_09 + 19038
    .faraddr ObjData_09 + 19060
    .faraddr ObjData_08 + 19692
    .faraddr ObjData_09 + 19082
    .faraddr ObjData_09 + 19100
    .faraddr ObjData_08 + 3618
    .faraddr ObjData_09 + 19118
    .faraddr ObjData_09 + 19140
    .faraddr ObjData_09 + 19158
    .faraddr ObjData_09 + 19180
    .faraddr ObjData_09 + 19202
    .faraddr ObjData_09 + 19220
    .faraddr ObjData_09 + 19238
    .faraddr ObjData_09 + 19260
    .faraddr ObjData_09 + 19282
    .faraddr ObjData_09 + 19304
    .faraddr ObjData_09 + 19180
    .faraddr ObjData_09 + 19202
    .faraddr ObjData_09 + 19330
    .faraddr ObjData_09 + 19352
    .faraddr ObjData_09 + 19082
    .faraddr ObjData_09 + 19374
    .faraddr ObjData_09 + 19396
    .faraddr ObjData_09 + 19418
    .faraddr ObjData_09 + 19140
    .faraddr ObjData_09 + 19440
    .faraddr ObjData_09 + 19462
    .faraddr ObjData_09 + 19484
    .faraddr ObjData_09 + 19082
    .faraddr ObjData_09 + 19502
    .faraddr ObjData_09 + 19520
    .faraddr ObjData_09 + 19542
    .faraddr ObjData_09 + 19140
    .faraddr ObjData_09 + 19560
    .faraddr ObjData_09 + 19578
    .faraddr ObjData_06 + 20522
    .faraddr ObjData_06 + 20548
    .faraddr ObjData_06 + 20574
    .faraddr ObjData_06 + 20600
    .faraddr ObjData_09 + 19604
    .faraddr ObjData_09 + 19630
    .faraddr ObjData_09 + 19656
    .faraddr ObjData_09 + 19674
    .faraddr ObjData_09 + 19692
    .faraddr ObjData_09 + 19710
    .faraddr ObjData_09 + 19728
    .faraddr ObjData_09 + 19746
    .faraddr ObjData_09 + 19764
    .faraddr ObjData_09 + 19786
    .faraddr ObjData_09 + 19808
    .faraddr ObjData_09 + 19834
    .faraddr ObjData_09 + 19860
    .faraddr ObjData_09 + 19886
    .faraddr ObjData_09 + 19912
    .faraddr ObjData_09 + 19938
    .faraddr ObjData_09 + 19964
    .faraddr ObjData_09 + 19986
    .faraddr ObjData_09 + 20012
    .faraddr ObjData_09 + 20038
    .faraddr ObjData_09 + 20064
    .faraddr ObjData_09 + 20090
    .faraddr ObjData_09 + 20116
    .faraddr ObjData_09 + 20142
    .faraddr ObjData_09 + 20168
    .faraddr ObjData_09 + 20194
    .faraddr ObjData_09 + 20220
    .faraddr ObjData_09 + 20246
    .faraddr ObjData_08 + 20990
    .faraddr ObjData_09 + 19578
    .faraddr ObjData_09 + 19728
    .faraddr ObjData_09 + 19462
    .faraddr ObjData_09 + 19520
    .faraddr ObjData_09 + 20268
    .faraddr ObjData_09 + 20310
    .faraddr ObjData_09 + 20352
    .faraddr ObjData_09 + 20378
    .faraddr ObjData_09 + 20400
    .faraddr ObjData_09 + 20426
    .faraddr ObjData_09 + 20448
    .faraddr ObjData_09 + 20474
    .faraddr ObjData_09 + 20496
    .faraddr ObjData_09 + 20526
    .faraddr ObjData_07 + 5410
    .faraddr ObjData_09 + 20548
    .faraddr ObjData_09 + 20570
    .faraddr ObjData_09 + 20592
    .faraddr ObjData_09 + 20610
    .faraddr ObjData_09 + 20592
    .faraddr ObjData_09 + 20610
    .faraddr ObjData_09 + 20628
    .faraddr ObjData_09 + 20650
    .faraddr ObjData_09 + 20672
    .faraddr ObjData_09 + 20738
    .faraddr ObjData_09 + 20752
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 20778
    .faraddr ObjData_09 + 20792
    .faraddr 0
    .faraddr ObjData_09 + 20818
    .faraddr ObjData_09 + 20872
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 2730
    .faraddr ObjData_11 + 2796
    .faraddr ObjData_11 + 3374
    .faraddr ObjData_11 + 3824
    .faraddr ObjData_11 + 4318

ObjProfile_19:                                  ; ('stage', 11, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 14053
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 16762
    .faraddr ObjData_02 + 16810
    .faraddr ObjData_02 + 20727
    .faraddr ObjData_11 + 5984                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_11 + 7670                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_19
    .byte 133                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 842                         ; PH_NIDS
    .faraddr ObjData_11 + 12220                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_19
ObjLists_19:
    .faraddr ObjData_11 + 8560
    .faraddr ObjData_11 + 8560
    .faraddr ObjData_11 + 8574
    .faraddr ObjData_11 + 8592
    .faraddr ObjData_11 + 8610
    .faraddr ObjData_11 + 8624
    .faraddr ObjData_11 + 8638
    .faraddr ObjData_11 + 8652
    .faraddr ObjData_11 + 8666
    .faraddr ObjData_11 + 8680
    .faraddr ObjData_11 + 8694
    .faraddr ObjData_11 + 8712
    .faraddr ObjData_11 + 8730
    .faraddr ObjData_11 + 8748
    .faraddr ObjData_11 + 8762
    .faraddr ObjData_11 + 8780
    .faraddr ObjData_11 + 8798
    .faraddr ObjData_11 + 8816
    .faraddr ObjData_08 + 12016
    .faraddr ObjData_08 + 12030
    .faraddr ObjData_11 + 8830
    .faraddr ObjData_11 + 8848
    .faraddr ObjData_11 + 8866
    .faraddr ObjData_11 + 8880
    .faraddr ObjData_11 + 8894
    .faraddr ObjData_11 + 8912
    .faraddr ObjData_07 + 25832
    .faraddr ObjData_11 + 8926
    .faraddr ObjData_11 + 8940
    .faraddr ObjData_11 + 8962
    .faraddr ObjData_11 + 8980
    .faraddr ObjData_11 + 8998
    .faraddr ObjData_11 + 9012
    .faraddr ObjData_08 + 3820
    .faraddr ObjData_08 + 3838
    .faraddr ObjData_11 + 9030
    .faraddr ObjData_11 + 9048
    .faraddr ObjData_11 + 9074
    .faraddr ObjData_09 + 26978
    .faraddr ObjData_11 + 9092
    .faraddr ObjData_11 + 9102
    .faraddr ObjData_11 + 9116
    .faraddr ObjData_11 + 9130
    .faraddr ObjData_11 + 9144
    .faraddr ObjData_11 + 9158
    .faraddr ObjData_11 + 9184
    .faraddr ObjData_11 + 9198
    .faraddr ObjData_11 + 9212
    .faraddr ObjData_11 + 9226
    .faraddr ObjData_11 + 9244
    .faraddr ObjData_11 + 9266
    .faraddr ObjData_11 + 9288
    .faraddr ObjData_11 + 9030
    .faraddr ObjData_11 + 9314
    .faraddr ObjData_11 + 9336
    .faraddr ObjData_11 + 9358
    .faraddr ObjData_11 + 9380
    .faraddr ObjData_11 + 9394
    .faraddr ObjData_11 + 9408
    .faraddr ObjData_11 + 9418
    .faraddr ObjData_11 + 9452
    .faraddr ObjData_09 + 27304
    .faraddr ObjData_09 + 27314
    .faraddr ObjData_11 + 9466
    .faraddr ObjData_11 + 9476
    .faraddr ObjData_11 + 9498
    .faraddr ObjData_11 + 9520
    .faraddr ObjData_11 + 9542
    .faraddr ObjData_11 + 9564
    .faraddr ObjData_11 + 9586
    .faraddr ObjData_11 + 9600
    .faraddr ObjData_11 + 9600
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 8962
    .faraddr ObjData_08 + 3820
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9688
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9754
    .faraddr ObjData_11 + 9792
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9858
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_07 + 12258
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 9626
    .faraddr ObjData_11 + 9626
    .faraddr 0
    .faraddr ObjData_11 + 9924
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 9990
    .faraddr ObjData_11 + 10056
    .faraddr ObjData_11 + 10634
    .faraddr ObjData_11 + 11084
    .faraddr ObjData_11 + 11578

ObjProfile_20:                                  ; ('stage', 12, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 23548
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 29246
    .faraddr ObjData_02 + 29301
    .faraddr ObjData_03 + 0
    .faraddr ObjData_11 + 13244                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_11 + 15476                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_20
    .byte 170                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1115                         ; PH_NIDS
    .faraddr ObjData_11 + 21134                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_20
ObjLists_20:
    .faraddr ObjData_11 + 16690
    .faraddr ObjData_11 + 16690
    .faraddr ObjData_11 + 16712
    .faraddr ObjData_11 + 16734
    .faraddr ObjData_08 + 3252
    .faraddr ObjData_11 + 16756
    .faraddr ObjData_11 + 16778
    .faraddr ObjData_11 + 16796
    .faraddr ObjData_11 + 16814
    .faraddr ObjData_11 + 16840
    .faraddr ObjData_11 + 16862
    .faraddr ObjData_11 + 16880
    .faraddr ObjData_11 + 16902
    .faraddr ObjData_11 + 16924
    .faraddr ObjData_06 + 28502
    .faraddr ObjData_09 + 19060
    .faraddr ObjData_11 + 16942
    .faraddr ObjData_11 + 16964
    .faraddr ObjData_08 + 3592
    .faraddr ObjData_11 + 16902
    .faraddr ObjData_11 + 16924
    .faraddr ObjData_11 + 16986
    .faraddr ObjData_07 + 17730
    .faraddr ObjData_11 + 16778
    .faraddr ObjData_07 + 17752
    .faraddr ObjData_11 + 17008
    .faraddr ObjData_11 + 17030
    .faraddr ObjData_11 + 16862
    .faraddr ObjData_11 + 17052
    .faraddr ObjData_11 + 17074
    .faraddr ObjData_11 + 17096
    .faraddr ObjData_11 + 16778
    .faraddr ObjData_11 + 17114
    .faraddr ObjData_11 + 17132
    .faraddr ObjData_11 + 17154
    .faraddr ObjData_11 + 16862
    .faraddr ObjData_11 + 17172
    .faraddr ObjData_09 + 19304
    .faraddr ObjData_06 + 20248
    .faraddr ObjData_09 + 4838
    .faraddr ObjData_08 + 20064
    .faraddr ObjData_08 + 20090
    .faraddr ObjData_11 + 17190
    .faraddr ObjData_11 + 17216
    .faraddr ObjData_11 + 17242
    .faraddr ObjData_11 + 17260
    .faraddr ObjData_11 + 17278
    .faraddr ObjData_11 + 17296
    .faraddr ObjData_11 + 17314
    .faraddr ObjData_11 + 17332
    .faraddr ObjData_11 + 17350
    .faraddr ObjData_11 + 17372
    .faraddr ObjData_11 + 17394
    .faraddr ObjData_11 + 17420
    .faraddr ObjData_11 + 17446
    .faraddr ObjData_11 + 17472
    .faraddr ObjData_11 + 17498
    .faraddr ObjData_11 + 17524
    .faraddr ObjData_11 + 17550
    .faraddr ObjData_11 + 17572
    .faraddr ObjData_11 + 17598
    .faraddr ObjData_11 + 17624
    .faraddr ObjData_11 + 17650
    .faraddr ObjData_11 + 17676
    .faraddr ObjData_11 + 17702
    .faraddr ObjData_11 + 17728
    .faraddr ObjData_11 + 17754
    .faraddr ObjData_11 + 17780
    .faraddr ObjData_11 + 17806
    .faraddr ObjData_11 + 17832
    .faraddr ObjData_11 + 17854
    .faraddr ObjData_09 + 19304
    .faraddr ObjData_11 + 17314
    .faraddr ObjData_11 + 17074
    .faraddr ObjData_11 + 17132
    .faraddr ObjData_11 + 17876
    .faraddr ObjData_11 + 17918
    .faraddr ObjData_11 + 17960
    .faraddr ObjData_11 + 17986
    .faraddr ObjData_11 + 18008
    .faraddr ObjData_11 + 18034
    .faraddr ObjData_11 + 18056
    .faraddr ObjData_11 + 18082
    .faraddr ObjData_11 + 18104
    .faraddr ObjData_11 + 18134
    .faraddr ObjData_11 + 18156
    .faraddr ObjData_11 + 18178
    .faraddr ObjData_11 + 18200
    .faraddr ObjData_11 + 18222
    .faraddr ObjData_11 + 18240
    .faraddr ObjData_11 + 18222
    .faraddr ObjData_11 + 18240
    .faraddr ObjData_11 + 18258
    .faraddr ObjData_11 + 18280
    .faraddr ObjData_11 + 18302
    .faraddr ObjData_11 + 18368
    .faraddr ObjData_11 + 18382
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 18408
    .faraddr ObjData_11 + 18422
    .faraddr 0
    .faraddr ObjData_11 + 18448
    .faraddr ObjData_11 + 18502
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 18520
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 19066
    .faraddr ObjData_11 + 19452
    .faraddr ObjData_11 + 19966
    .faraddr ObjData_11 + 20000
    .faraddr ObjData_11 + 20030
    .faraddr ObjData_11 + 20064
    .faraddr ObjData_11 + 20114
    .faraddr ObjData_11 + 20164
    .faraddr ObjData_11 + 20214
    .faraddr ObjData_11 + 20260
    .faraddr ObjData_11 + 20290
    .faraddr ObjData_11 + 20324
    .faraddr ObjData_11 + 20362
    .faraddr ObjData_11 + 20400
    .faraddr ObjData_11 + 20442
    .faraddr ObjData_11 + 20480
    .faraddr ObjData_11 + 20530
    .faraddr ObjData_11 + 20580
    .faraddr ObjData_11 + 20622
    .faraddr ObjData_11 + 20672
    .faraddr ObjData_11 + 20702
    .faraddr ObjData_11 + 20736
    .faraddr ObjData_11 + 20766
    .faraddr ObjData_11 + 20800
    .faraddr ObjData_11 + 20834
    .faraddr ObjData_11 + 20880
    .faraddr ObjData_11 + 20918
    .faraddr ObjData_11 + 20766
    .faraddr ObjData_11 + 20964
    .faraddr ObjData_11 + 20998
    .faraddr ObjData_11 + 21032
    .faraddr ObjData_11 + 21032
    .faraddr ObjData_11 + 21074
    .faraddr ObjData_11 + 21074
    .faraddr ObjData_11 + 20766
    .faraddr ObjData_11 + 20766
    .faraddr ObjData_11 + 20736
    .faraddr ObjData_11 + 21074
    .faraddr ObjData_11 + 21100

ObjProfile_21:                                  ; ('stage', 12, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 23548
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 29246
    .faraddr ObjData_02 + 29301
    .faraddr ObjData_03 + 0
    .faraddr ObjData_11 + 22158                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_11 + 24256                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_21
    .byte 170                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1048                         ; PH_NIDS
    .faraddr ObjData_11 + 29356                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_21
ObjLists_21:
    .faraddr ObjData_11 + 25470
    .faraddr ObjData_11 + 25470
    .faraddr ObjData_11 + 25484
    .faraddr ObjData_11 + 25502
    .faraddr ObjData_11 + 25520
    .faraddr ObjData_11 + 25534
    .faraddr ObjData_11 + 25548
    .faraddr ObjData_11 + 25562
    .faraddr ObjData_11 + 25576
    .faraddr ObjData_11 + 25590
    .faraddr ObjData_11 + 25604
    .faraddr ObjData_11 + 25622
    .faraddr ObjData_11 + 25640
    .faraddr ObjData_10 + 11410
    .faraddr ObjData_11 + 25658
    .faraddr ObjData_11 + 25676
    .faraddr ObjData_11 + 25694
    .faraddr ObjData_11 + 25712
    .faraddr ObjData_11 + 25726
    .faraddr ObjData_11 + 25740
    .faraddr ObjData_11 + 25758
    .faraddr ObjData_11 + 25776
    .faraddr ObjData_11 + 25794
    .faraddr ObjData_11 + 25808
    .faraddr ObjData_11 + 25822
    .faraddr ObjData_11 + 25840
    .faraddr ObjData_11 + 25854
    .faraddr ObjData_08 + 11948
    .faraddr ObjData_11 + 25868
    .faraddr ObjData_11 + 25890
    .faraddr ObjData_11 + 25908
    .faraddr ObjData_08 + 28634
    .faraddr ObjData_08 + 19714
    .faraddr ObjData_08 + 19732
    .faraddr ObjData_11 + 25926
    .faraddr ObjData_11 + 25944
    .faraddr ObjData_11 + 25962
    .faraddr ObjData_11 + 25988
    .faraddr ObjData_11 + 26006
    .faraddr ObjData_11 + 26016
    .faraddr ObjData_10 + 27096
    .faraddr ObjData_07 + 11220
    .faraddr ObjData_11 + 26026
    .faraddr ObjData_11 + 8998
    .faraddr ObjData_11 + 26040
    .faraddr ObjData_11 + 26066
    .faraddr ObjData_11 + 26080
    .faraddr ObjData_11 + 26094
    .faraddr ObjData_11 + 26108
    .faraddr ObjData_11 + 26126
    .faraddr ObjData_11 + 26148
    .faraddr ObjData_11 + 26170
    .faraddr ObjData_11 + 25944
    .faraddr ObjData_11 + 26196
    .faraddr ObjData_11 + 26218
    .faraddr ObjData_11 + 26240
    .faraddr ObjData_11 + 26262
    .faraddr ObjData_11 + 26276
    .faraddr ObjData_11 + 26290
    .faraddr ObjData_11 + 26300
    .faraddr ObjData_11 + 26334
    .faraddr ObjData_11 + 26348
    .faraddr ObjData_11 + 26358
    .faraddr ObjData_11 + 26368
    .faraddr ObjData_11 + 26378
    .faraddr ObjData_11 + 26400
    .faraddr ObjData_11 + 26422
    .faraddr ObjData_11 + 26444
    .faraddr ObjData_11 + 26466
    .faraddr ObjData_11 + 26488
    .faraddr ObjData_11 + 26502
    .faraddr ObjData_11 + 26502
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 25890
    .faraddr ObjData_08 + 19732
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26590
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26656
    .faraddr ObjData_11 + 26694
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26760
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26826
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 26528
    .faraddr ObjData_11 + 26528
    .faraddr 0
    .faraddr ObjData_11 + 26892
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 26958
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 27504
    .faraddr ObjData_11 + 27890
    .faraddr ObjData_11 + 28404
    .faraddr ObjData_11 + 28438
    .faraddr ObjData_11 + 28468
    .faraddr ObjData_11 + 28502
    .faraddr ObjData_11 + 28552
    .faraddr ObjData_11 + 28602
    .faraddr ObjData_11 + 28652
    .faraddr ObjData_11 + 28698
    .faraddr ObjData_11 + 28728
    .faraddr ObjData_11 + 28762
    .faraddr ObjData_11 + 28800
    .faraddr ObjData_11 + 28838
    .faraddr ObjData_11 + 28880
    .faraddr ObjData_11 + 20164
    .faraddr ObjData_11 + 28918
    .faraddr ObjData_11 + 28968
    .faraddr ObjData_11 + 29010
    .faraddr ObjData_11 + 29060
    .faraddr ObjData_11 + 29090
    .faraddr ObjData_11 + 20736
    .faraddr ObjData_11 + 20766
    .faraddr ObjData_11 + 29124
    .faraddr ObjData_11 + 29158
    .faraddr ObjData_11 + 29204
    .faraddr ObjData_11 + 29242
    .faraddr ObjData_11 + 20766
    .faraddr ObjData_11 + 29288
    .faraddr ObjData_11 + 29322
    .faraddr ObjData_11 + 21032
    .faraddr ObjData_11 + 21032
    .faraddr ObjData_11 + 21074
    .faraddr ObjData_11 + 21074
    .faraddr ObjData_11 + 20766
    .faraddr ObjData_11 + 20766
    .faraddr ObjData_11 + 20736
    .faraddr ObjData_11 + 21074
    .faraddr ObjData_11 + 21100

ObjProfile_22:                                  ; ('stage', 14, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 2788
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 7723
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_03 + 13242
    .faraddr ObjData_12 + 0                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_12 + 2218                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_22
    .byte 142                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1108                         ; PH_NIDS
    .faraddr ObjData_12 + 7794                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_22
ObjLists_22:
    .faraddr ObjData_12 + 3636
    .faraddr ObjData_12 + 3636
    .faraddr ObjData_12 + 3658
    .faraddr ObjData_12 + 3680
    .faraddr ObjData_12 + 3702
    .faraddr ObjData_08 + 4338
    .faraddr ObjData_12 + 3724
    .faraddr ObjData_12 + 3742
    .faraddr ObjData_07 + 4510
    .faraddr ObjData_12 + 3760
    .faraddr ObjData_12 + 3782
    .faraddr ObjData_12 + 3800
    .faraddr ObjData_12 + 3822
    .faraddr ObjData_12 + 3844
    .faraddr ObjData_12 + 3862
    .faraddr ObjData_12 + 3880
    .faraddr ObjData_12 + 3902
    .faraddr ObjData_12 + 3924
    .faraddr ObjData_12 + 3946
    .faraddr ObjData_12 + 3822
    .faraddr ObjData_12 + 3844
    .faraddr ObjData_12 + 3972
    .faraddr ObjData_12 + 3994
    .faraddr ObjData_12 + 3724
    .faraddr ObjData_12 + 4016
    .faraddr ObjData_12 + 4038
    .faraddr ObjData_12 + 4060
    .faraddr ObjData_12 + 3782
    .faraddr ObjData_12 + 4082
    .faraddr ObjData_12 + 4104
    .faraddr ObjData_12 + 4126
    .faraddr ObjData_12 + 3724
    .faraddr ObjData_12 + 4144
    .faraddr ObjData_12 + 4162
    .faraddr ObjData_12 + 4184
    .faraddr ObjData_12 + 3782
    .faraddr ObjData_12 + 4202
    .faraddr ObjData_12 + 4220
    .faraddr ObjData_12 + 4246
    .faraddr ObjData_12 + 4272
    .faraddr ObjData_12 + 4298
    .faraddr ObjData_12 + 4324
    .faraddr ObjData_12 + 4350
    .faraddr ObjData_12 + 4376
    .faraddr ObjData_12 + 4402
    .faraddr ObjData_12 + 4420
    .faraddr ObjData_12 + 4438
    .faraddr ObjData_12 + 4456
    .faraddr ObjData_08 + 21182
    .faraddr ObjData_08 + 21200
    .faraddr ObjData_12 + 4474
    .faraddr ObjData_12 + 4496
    .faraddr ObjData_12 + 4518
    .faraddr ObjData_12 + 4544
    .faraddr ObjData_12 + 4570
    .faraddr ObjData_12 + 4596
    .faraddr ObjData_12 + 4622
    .faraddr ObjData_12 + 4648
    .faraddr ObjData_12 + 4674
    .faraddr ObjData_12 + 4696
    .faraddr ObjData_12 + 4722
    .faraddr ObjData_12 + 4748
    .faraddr ObjData_12 + 4774
    .faraddr ObjData_12 + 4800
    .faraddr ObjData_12 + 4826
    .faraddr ObjData_12 + 4852
    .faraddr ObjData_12 + 4878
    .faraddr ObjData_12 + 4904
    .faraddr ObjData_12 + 4930
    .faraddr ObjData_12 + 4956
    .faraddr ObjData_12 + 4978
    .faraddr ObjData_12 + 4220
    .faraddr ObjData_08 + 21182
    .faraddr ObjData_12 + 4104
    .faraddr ObjData_12 + 4162
    .faraddr ObjData_12 + 5000
    .faraddr ObjData_12 + 5042
    .faraddr ObjData_12 + 5084
    .faraddr ObjData_12 + 5110
    .faraddr ObjData_12 + 5132
    .faraddr ObjData_12 + 5158
    .faraddr ObjData_12 + 5180
    .faraddr ObjData_12 + 5206
    .faraddr ObjData_12 + 5228
    .faraddr ObjData_12 + 5258
    .faraddr ObjData_12 + 5280
    .faraddr ObjData_12 + 5302
    .faraddr ObjData_12 + 5324
    .faraddr ObjData_12 + 5346
    .faraddr ObjData_12 + 5364
    .faraddr ObjData_12 + 5346
    .faraddr ObjData_12 + 5364
    .faraddr ObjData_12 + 5382
    .faraddr ObjData_12 + 5404
    .faraddr ObjData_12 + 5426
    .faraddr ObjData_12 + 5492
    .faraddr ObjData_12 + 5506
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 5532
    .faraddr ObjData_12 + 5546
    .faraddr 0
    .faraddr ObjData_12 + 5572
    .faraddr ObjData_12 + 5626
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 5644
    .faraddr ObjData_12 + 6450
    .faraddr ObjData_12 + 7212
    .faraddr ObjData_12 + 7470
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 7728

ObjProfile_23:                                  ; ('stage', 14, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 2788
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 7723
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_03 + 13242
    .faraddr ObjData_12 + 8818                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_12 + 10886                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_23
    .byte 142                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1033                         ; PH_NIDS
    .faraddr ObjData_12 + 15738                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_23
ObjLists_23:
    .faraddr ObjData_12 + 12288
    .faraddr ObjData_12 + 12288
    .faraddr ObjData_12 + 12302
    .faraddr ObjData_12 + 12320
    .faraddr ObjData_12 + 12338
    .faraddr ObjData_12 + 12352
    .faraddr ObjData_12 + 12366
    .faraddr ObjData_12 + 12380
    .faraddr ObjData_12 + 12394
    .faraddr ObjData_12 + 12408
    .faraddr ObjData_12 + 12422
    .faraddr ObjData_12 + 12440
    .faraddr ObjData_12 + 12458
    .faraddr ObjData_07 + 11576
    .faraddr ObjData_12 + 12476
    .faraddr ObjData_12 + 12494
    .faraddr ObjData_12 + 12512
    .faraddr ObjData_12 + 12530
    .faraddr ObjData_12 + 12544
    .faraddr ObjData_12 + 12558
    .faraddr ObjData_12 + 12576
    .faraddr ObjData_12 + 12594
    .faraddr ObjData_12 + 12612
    .faraddr ObjData_12 + 12626
    .faraddr ObjData_12 + 12640
    .faraddr ObjData_12 + 12658
    .faraddr ObjData_12 + 12672
    .faraddr ObjData_12 + 12686
    .faraddr ObjData_12 + 12700
    .faraddr ObjData_12 + 12722
    .faraddr ObjData_12 + 12740
    .faraddr ObjData_12 + 12758
    .faraddr ObjData_12 + 12772
    .faraddr ObjData_10 + 4570
    .faraddr ObjData_10 + 4588
    .faraddr ObjData_12 + 12790
    .faraddr ObjData_12 + 12808
    .faraddr ObjData_12 + 12834
    .faraddr ObjData_12 + 12852
    .faraddr ObjData_12 + 12862
    .faraddr ObjData_12 + 12872
    .faraddr ObjData_12 + 12886
    .faraddr ObjData_12 + 12900
    .faraddr ObjData_12 + 12914
    .faraddr ObjData_12 + 12928
    .faraddr ObjData_12 + 12954
    .faraddr ObjData_12 + 12968
    .faraddr ObjData_12 + 12982
    .faraddr ObjData_12 + 12996
    .faraddr ObjData_12 + 13014
    .faraddr ObjData_12 + 13036
    .faraddr ObjData_12 + 13058
    .faraddr ObjData_12 + 12790
    .faraddr ObjData_12 + 13084
    .faraddr ObjData_12 + 13106
    .faraddr ObjData_12 + 13128
    .faraddr ObjData_12 + 13150
    .faraddr ObjData_12 + 13164
    .faraddr ObjData_12 + 13178
    .faraddr ObjData_12 + 13188
    .faraddr ObjData_12 + 13222
    .faraddr ObjData_12 + 13236
    .faraddr ObjData_12 + 13246
    .faraddr ObjData_12 + 13256
    .faraddr ObjData_12 + 13266
    .faraddr ObjData_12 + 13288
    .faraddr ObjData_12 + 13310
    .faraddr ObjData_12 + 13332
    .faraddr ObjData_12 + 13354
    .faraddr ObjData_12 + 13376
    .faraddr ObjData_12 + 13390
    .faraddr ObjData_12 + 13390
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 12722
    .faraddr ObjData_10 + 4570
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13478
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13544
    .faraddr ObjData_12 + 13582
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13648
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13714
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 13416
    .faraddr ObjData_12 + 13416
    .faraddr 0
    .faraddr ObjData_12 + 13780
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 13846
    .faraddr ObjData_12 + 14652
    .faraddr ObjData_12 + 7212
    .faraddr ObjData_12 + 15414
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 15672

ObjProfile_24:                                  ; ('stage', 16, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 15252
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 20179
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_12 + 16762                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_12 + 18588                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_24
    .byte 145                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 912                         ; PH_NIDS
    .faraddr ObjData_12 + 24076                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_24
ObjLists_24:
    .faraddr ObjData_12 + 19562
    .faraddr ObjData_12 + 19562
    .faraddr ObjData_12 + 19584
    .faraddr ObjData_12 + 19606
    .faraddr ObjData_12 + 19628
    .faraddr ObjData_12 + 19650
    .faraddr ObjData_12 + 19672
    .faraddr ObjData_12 + 19690
    .faraddr ObjData_12 + 19708
    .faraddr ObjData_12 + 19734
    .faraddr ObjData_12 + 19756
    .faraddr ObjData_12 + 19774
    .faraddr ObjData_12 + 19796
    .faraddr ObjData_10 + 11292
    .faraddr ObjData_10 + 11310
    .faraddr ObjData_08 + 3194
    .faraddr ObjData_12 + 19818
    .faraddr ObjData_12 + 19840
    .faraddr ObjData_12 + 19862
    .faraddr ObjData_12 + 19796
    .faraddr ObjData_10 + 11292
    .faraddr ObjData_12 + 19888
    .faraddr ObjData_12 + 19910
    .faraddr ObjData_12 + 19672
    .faraddr ObjData_12 + 19932
    .faraddr ObjData_12 + 19954
    .faraddr ObjData_12 + 19976
    .faraddr ObjData_12 + 19756
    .faraddr ObjData_12 + 19998
    .faraddr ObjData_12 + 20020
    .faraddr ObjData_12 + 20042
    .faraddr ObjData_12 + 19672
    .faraddr ObjData_12 + 20060
    .faraddr ObjData_12 + 20078
    .faraddr ObjData_12 + 20100
    .faraddr ObjData_12 + 19756
    .faraddr ObjData_12 + 20118
    .faraddr ObjData_10 + 3508
    .faraddr ObjData_10 + 3534
    .faraddr ObjData_12 + 20136
    .faraddr ObjData_12 + 20162
    .faraddr ObjData_12 + 20188
    .faraddr ObjData_12 + 20214
    .faraddr ObjData_12 + 20240
    .faraddr ObjData_12 + 20266
    .faraddr ObjData_12 + 20284
    .faraddr ObjData_12 + 20302
    .faraddr ObjData_12 + 20320
    .faraddr ObjData_12 + 20338
    .faraddr ObjData_09 + 12092
    .faraddr ObjData_12 + 20356
    .faraddr ObjData_12 + 20378
    .faraddr ObjData_12 + 20400
    .faraddr ObjData_12 + 20426
    .faraddr ObjData_12 + 20452
    .faraddr ObjData_12 + 20478
    .faraddr ObjData_12 + 20504
    .faraddr ObjData_12 + 20530
    .faraddr ObjData_12 + 20556
    .faraddr ObjData_12 + 20578
    .faraddr ObjData_12 + 20604
    .faraddr ObjData_12 + 20630
    .faraddr ObjData_12 + 20656
    .faraddr ObjData_12 + 20682
    .faraddr ObjData_12 + 20708
    .faraddr ObjData_12 + 20734
    .faraddr ObjData_12 + 20760
    .faraddr ObjData_12 + 20786
    .faraddr ObjData_12 + 20812
    .faraddr ObjData_12 + 20838
    .faraddr ObjData_12 + 20860
    .faraddr ObjData_10 + 3508
    .faraddr ObjData_12 + 20338
    .faraddr ObjData_12 + 20020
    .faraddr ObjData_12 + 20078
    .faraddr ObjData_12 + 20882
    .faraddr ObjData_12 + 20924
    .faraddr ObjData_12 + 20966
    .faraddr ObjData_12 + 20992
    .faraddr ObjData_12 + 21014
    .faraddr ObjData_12 + 21040
    .faraddr ObjData_12 + 21062
    .faraddr ObjData_12 + 21088
    .faraddr ObjData_12 + 21110
    .faraddr ObjData_12 + 21140
    .faraddr ObjData_12 + 21162
    .faraddr ObjData_12 + 21184
    .faraddr ObjData_12 + 21206
    .faraddr ObjData_12 + 21228
    .faraddr ObjData_12 + 21246
    .faraddr ObjData_12 + 21228
    .faraddr ObjData_12 + 21246
    .faraddr ObjData_12 + 21264
    .faraddr ObjData_12 + 21286
    .faraddr ObjData_12 + 21308
    .faraddr ObjData_12 + 21374
    .faraddr ObjData_12 + 21388
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 21414
    .faraddr ObjData_12 + 21428
    .faraddr 0
    .faraddr ObjData_12 + 21454
    .faraddr ObjData_12 + 21508
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 21526
    .faraddr ObjData_12 + 22072
    .faraddr ObjData_12 + 22330
    .faraddr ObjData_12 + 22876
    .faraddr ObjData_12 + 22922
    .faraddr ObjData_12 + 22968
    .faraddr ObjData_12 + 23014
    .faraddr ObjData_12 + 23076
    .faraddr ObjData_12 + 23142
    .faraddr ObjData_12 + 23208
    .faraddr ObjData_12 + 23274
    .faraddr ObjData_12 + 23292
    .faraddr ObjData_12 + 23358
    .faraddr ObjData_12 + 23408
    .faraddr ObjData_12 + 23474
    .faraddr ObjData_12 + 23528
    .faraddr ObjData_12 + 24042

ObjProfile_25:                                  ; ('stage', 16, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 15252
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 20179
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_12 + 25100                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_12 + 26788                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_25
    .byte 145                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 843                         ; PH_NIDS
    .faraddr ObjData_13 + 0                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_25
ObjLists_25:
    .faraddr ObjData_12 + 27754
    .faraddr ObjData_12 + 27754
    .faraddr ObjData_12 + 27768
    .faraddr ObjData_12 + 27786
    .faraddr ObjData_12 + 27804
    .faraddr ObjData_12 + 27818
    .faraddr ObjData_12 + 27832
    .faraddr ObjData_12 + 27846
    .faraddr ObjData_12 + 27860
    .faraddr ObjData_12 + 27874
    .faraddr ObjData_12 + 27888
    .faraddr ObjData_12 + 27906
    .faraddr ObjData_10 + 11060
    .faraddr ObjData_12 + 27924
    .faraddr ObjData_12 + 27938
    .faraddr ObjData_12 + 27956
    .faraddr ObjData_12 + 27974
    .faraddr ObjData_12 + 27992
    .faraddr ObjData_12 + 28006
    .faraddr ObjData_12 + 28020
    .faraddr ObjData_12 + 28038
    .faraddr ObjData_12 + 28056
    .faraddr ObjData_12 + 28074
    .faraddr ObjData_12 + 28088
    .faraddr ObjData_12 + 28102
    .faraddr ObjData_12 + 28120
    .faraddr ObjData_08 + 11610
    .faraddr ObjData_12 + 28134
    .faraddr ObjData_12 + 28148
    .faraddr ObjData_12 + 28170
    .faraddr ObjData_12 + 28188
    .faraddr ObjData_12 + 28206
    .faraddr ObjData_10 + 11372
    .faraddr ObjData_11 + 25640
    .faraddr ObjData_12 + 28220
    .faraddr ObjData_12 + 28238
    .faraddr ObjData_12 + 28256
    .faraddr ObjData_12 + 28282
    .faraddr ObjData_12 + 28300
    .faraddr ObjData_12 + 28310
    .faraddr ObjData_12 + 28320
    .faraddr ObjData_08 + 28492
    .faraddr ObjData_12 + 28334
    .faraddr ObjData_12 + 28348
    .faraddr ObjData_12 + 28362
    .faraddr ObjData_12 + 28388
    .faraddr ObjData_11 + 25854
    .faraddr ObjData_12 + 28402
    .faraddr ObjData_12 + 28416
    .faraddr ObjData_12 + 28434
    .faraddr ObjData_12 + 28456
    .faraddr ObjData_12 + 28478
    .faraddr ObjData_12 + 28238
    .faraddr ObjData_12 + 28504
    .faraddr ObjData_12 + 28526
    .faraddr ObjData_12 + 28548
    .faraddr ObjData_12 + 28570
    .faraddr ObjData_12 + 28584
    .faraddr ObjData_12 + 28598
    .faraddr ObjData_12 + 28608
    .faraddr ObjData_12 + 28642
    .faraddr ObjData_12 + 28656
    .faraddr ObjData_12 + 28666
    .faraddr ObjData_12 + 28676
    .faraddr ObjData_12 + 28686
    .faraddr ObjData_12 + 28708
    .faraddr ObjData_12 + 28730
    .faraddr ObjData_12 + 28752
    .faraddr ObjData_12 + 28774
    .faraddr ObjData_09 + 26988
    .faraddr ObjData_12 + 28796
    .faraddr ObjData_12 + 28796
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28170
    .faraddr ObjData_11 + 25640
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28884
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28950
    .faraddr ObjData_12 + 28988
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 29054
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 29120
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 28822
    .faraddr ObjData_12 + 28822
    .faraddr 0
    .faraddr ObjData_12 + 29186
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 29252
    .faraddr ObjData_12 + 29798
    .faraddr ObjData_12 + 30056
    .faraddr ObjData_12 + 30602
    .faraddr ObjData_12 + 30648
    .faraddr ObjData_12 + 30694
    .faraddr ObjData_12 + 30740
    .faraddr ObjData_12 + 30802
    .faraddr ObjData_12 + 30868
    .faraddr ObjData_12 + 30934
    .faraddr ObjData_12 + 31000
    .faraddr ObjData_12 + 31018
    .faraddr ObjData_12 + 31084
    .faraddr ObjData_12 + 31134
    .faraddr ObjData_12 + 31200
    .faraddr ObjData_12 + 31254
    .faraddr ObjData_12 + 31768

ObjProfile_26:                                  ; ('secret', 130, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 20727
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 24802
    .faraddr ObjData_03 + 24863
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_13 + 1024                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_13 + 2778                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_26
    .byte 174                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 876                         ; PH_NIDS
    .faraddr ObjData_13 + 6948                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_26
ObjLists_26:
    .faraddr ObjData_13 + 4032
    .faraddr ObjData_13 + 4032
    .faraddr ObjData_13 + 4054
    .faraddr ObjData_10 + 18734
    .faraddr ObjData_10 + 18756
    .faraddr ObjData_10 + 18778
    .faraddr ObjData_13 + 4076
    .faraddr ObjData_13 + 4094
    .faraddr ObjData_08 + 20064
    .faraddr ObjData_13 + 4112
    .faraddr ObjData_13 + 4134
    .faraddr ObjData_13 + 4152
    .faraddr ObjData_13 + 4174
    .faraddr ObjData_13 + 4196
    .faraddr ObjData_11 + 17314
    .faraddr ObjData_13 + 4214
    .faraddr ObjData_13 + 4236
    .faraddr ObjData_13 + 4258
    .faraddr ObjData_06 + 20548
    .faraddr ObjData_13 + 4174
    .faraddr ObjData_13 + 4196
    .faraddr ObjData_13 + 4280
    .faraddr ObjData_08 + 4338
    .faraddr ObjData_13 + 4076
    .faraddr ObjData_08 + 4360
    .faraddr ObjData_13 + 4302
    .faraddr ObjData_13 + 4324
    .faraddr ObjData_13 + 4134
    .faraddr ObjData_13 + 4346
    .faraddr ObjData_13 + 4368
    .faraddr ObjData_13 + 4390
    .faraddr ObjData_13 + 4076
    .faraddr ObjData_13 + 4408
    .faraddr ObjData_13 + 4426
    .faraddr ObjData_13 + 4448
    .faraddr ObjData_13 + 4134
    .faraddr ObjData_13 + 4466
    .faraddr ObjData_09 + 5324
    .faraddr ObjData_09 + 5350
    .faraddr ObjData_09 + 5376
    .faraddr ObjData_09 + 5402
    .faraddr ObjData_13 + 4484
    .faraddr ObjData_13 + 4510
    .faraddr ObjData_13 + 4536
    .faraddr ObjData_13 + 4562
    .faraddr ObjData_13 + 4580
    .faraddr ObjData_13 + 4598
    .faraddr ObjData_13 + 4616
    .faraddr ObjData_13 + 4634
    .faraddr ObjData_13 + 4652
    .faraddr ObjData_13 + 4670
    .faraddr ObjData_13 + 4692
    .faraddr ObjData_13 + 4714
    .faraddr ObjData_13 + 4740
    .faraddr ObjData_13 + 4766
    .faraddr ObjData_13 + 4792
    .faraddr ObjData_13 + 4818
    .faraddr ObjData_13 + 4844
    .faraddr ObjData_13 + 4870
    .faraddr ObjData_13 + 4892
    .faraddr ObjData_13 + 4918
    .faraddr ObjData_13 + 4944
    .faraddr ObjData_13 + 4970
    .faraddr ObjData_13 + 4996
    .faraddr ObjData_13 + 5022
    .faraddr ObjData_13 + 5048
    .faraddr ObjData_13 + 5074
    .faraddr ObjData_13 + 5100
    .faraddr ObjData_13 + 5126
    .faraddr ObjData_13 + 5152
    .faraddr ObjData_13 + 5174
    .faraddr ObjData_09 + 5324
    .faraddr ObjData_13 + 4634
    .faraddr ObjData_13 + 4368
    .faraddr ObjData_13 + 4426
    .faraddr ObjData_13 + 5196
    .faraddr ObjData_13 + 5238
    .faraddr ObjData_13 + 5280
    .faraddr ObjData_07 + 5580
    .faraddr ObjData_13 + 5306
    .faraddr ObjData_13 + 5332
    .faraddr ObjData_13 + 5354
    .faraddr ObjData_13 + 5380
    .faraddr ObjData_13 + 5402
    .faraddr ObjData_13 + 5432
    .faraddr ObjData_13 + 5454
    .faraddr ObjData_13 + 5476
    .faraddr ObjData_13 + 5498
    .faraddr ObjData_09 + 20872
    .faraddr ObjData_13 + 5520
    .faraddr ObjData_09 + 20872
    .faraddr ObjData_13 + 5520
    .faraddr ObjData_13 + 5538
    .faraddr ObjData_13 + 5560
    .faraddr ObjData_13 + 5582
    .faraddr ObjData_13 + 5648
    .faraddr ObjData_13 + 5662
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 5688
    .faraddr ObjData_13 + 5702
    .faraddr 0
    .faraddr ObjData_13 + 5728
    .faraddr ObjData_13 + 5782
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 5800
    .faraddr ObjData_13 + 5834
    .faraddr ObjData_13 + 5868
    .faraddr ObjData_13 + 5918
    .faraddr ObjData_13 + 5918
    .faraddr ObjData_13 + 5976
    .faraddr ObjData_13 + 6034
    .faraddr ObjData_13 + 6092
    .faraddr ObjData_13 + 6130
    .faraddr ObjData_13 + 6188
    .faraddr ObjData_13 + 5976
    .faraddr ObjData_13 + 6250
    .faraddr ObjData_13 + 5976
    .faraddr ObjData_13 + 6188
    .faraddr ObjData_13 + 6034
    .faraddr ObjData_13 + 6188
    .faraddr ObjData_13 + 5976
    .faraddr ObjData_13 + 6034
    .faraddr ObjData_13 + 6034
    .faraddr ObjData_13 + 6292
    .faraddr ObjData_13 + 6326
    .faraddr ObjData_13 + 6360
    .faraddr ObjData_13 + 6394
    .faraddr ObjData_13 + 6428
    .faraddr ObjData_13 + 6494
    .faraddr ObjData_13 + 6624
    .faraddr ObjData_13 + 6034
    .faraddr ObjData_13 + 6746
    .faraddr ObjData_13 + 6856
    .faraddr ObjData_13 + 6898
    .faraddr ObjData_13 + 6034
    .faraddr ObjData_13 + 6092
    .faraddr ObjData_13 + 6130
    .faraddr ObjData_13 + 6250
    .faraddr ObjData_13 + 6092
    .faraddr ObjData_13 + 6130
    .faraddr ObjData_13 + 6188
    .faraddr ObjData_13 + 5976
    .faraddr ObjData_13 + 6250
    .faraddr ObjData_13 + 6250
    .faraddr ObjData_13 + 6250
    .faraddr ObjData_13 + 6092
    .faraddr ObjData_13 + 6130
    .faraddr ObjData_13 + 6188
    .faraddr ObjData_13 + 5976
    .faraddr ObjData_13 + 6250

ObjProfile_27:                                  ; ('secret', 130, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 20727
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 24802
    .faraddr ObjData_03 + 24863
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_13 + 7972                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_13 + 9592                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_27
    .byte 174                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 809                         ; PH_NIDS
    .faraddr ObjData_13 + 13212                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_27
ObjLists_27:
    .faraddr ObjData_07 + 25832
    .faraddr ObjData_07 + 25832
    .faraddr ObjData_13 + 10846
    .faraddr ObjData_13 + 10864
    .faraddr ObjData_13 + 10882
    .faraddr ObjData_13 + 10896
    .faraddr ObjData_13 + 10910
    .faraddr ObjData_13 + 10924
    .faraddr ObjData_13 + 10938
    .faraddr ObjData_13 + 10952
    .faraddr ObjData_13 + 10966
    .faraddr ObjData_13 + 10984
    .faraddr ObjData_06 + 28848
    .faraddr ObjData_13 + 11002
    .faraddr ObjData_13 + 11016
    .faraddr ObjData_13 + 11034
    .faraddr ObjData_13 + 11052
    .faraddr ObjData_13 + 11070
    .faraddr ObjData_13 + 11084
    .faraddr ObjData_13 + 11098
    .faraddr ObjData_07 + 11412
    .faraddr ObjData_13 + 11116
    .faraddr ObjData_13 + 11134
    .faraddr ObjData_13 + 11148
    .faraddr ObjData_13 + 11162
    .faraddr ObjData_13 + 11180
    .faraddr ObjData_06 + 29062
    .faraddr ObjData_13 + 11194
    .faraddr ObjData_13 + 11208
    .faraddr ObjData_13 + 11230
    .faraddr ObjData_13 + 11248
    .faraddr ObjData_13 + 11266
    .faraddr ObjData_09 + 12438
    .faraddr ObjData_08 + 20318
    .faraddr ObjData_08 + 20336
    .faraddr ObjData_13 + 11280
    .faraddr ObjData_13 + 11298
    .faraddr ObjData_07 + 11672
    .faraddr ObjData_13 + 11324
    .faraddr ObjData_10 + 27650
    .faraddr ObjData_13 + 11334
    .faraddr ObjData_13 + 11348
    .faraddr ObjData_13 + 11362
    .faraddr ObjData_12 + 12658
    .faraddr ObjData_07 + 26410
    .faraddr ObjData_13 + 11376
    .faraddr ObjData_13 + 11390
    .faraddr ObjData_13 + 11404
    .faraddr ObjData_13 + 11418
    .faraddr ObjData_13 + 11436
    .faraddr ObjData_13 + 11458
    .faraddr ObjData_12 + 3946
    .faraddr ObjData_13 + 11280
    .faraddr ObjData_13 + 11480
    .faraddr ObjData_13 + 11502
    .faraddr ObjData_13 + 11524
    .faraddr ObjData_13 + 11546
    .faraddr ObjData_13 + 11560
    .faraddr ObjData_13 + 11574
    .faraddr ObjData_13 + 11584
    .faraddr ObjData_13 + 11618
    .faraddr ObjData_13 + 11632
    .faraddr ObjData_10 + 28008
    .faraddr ObjData_10 + 28018
    .faraddr ObjData_13 + 11642
    .faraddr ObjData_13 + 11664
    .faraddr ObjData_13 + 11686
    .faraddr ObjData_13 + 11708
    .faraddr ObjData_13 + 11730
    .faraddr ObjData_13 + 11752
    .faraddr ObjData_13 + 11766
    .faraddr ObjData_13 + 11766
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11230
    .faraddr ObjData_08 + 20318
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11854
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11920
    .faraddr ObjData_13 + 11958
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 12024
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_12 + 13478
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 11792
    .faraddr ObjData_13 + 11792
    .faraddr 0
    .faraddr ObjData_13 + 12090
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 12156
    .faraddr ObjData_13 + 12190
    .faraddr ObjData_13 + 12224
    .faraddr ObjData_13 + 12274
    .faraddr ObjData_13 + 12274
    .faraddr ObjData_13 + 12332
    .faraddr ObjData_13 + 12390
    .faraddr ObjData_13 + 12448
    .faraddr ObjData_13 + 12486
    .faraddr ObjData_13 + 12544
    .faraddr ObjData_13 + 12332
    .faraddr ObjData_13 + 12606
    .faraddr ObjData_13 + 12332
    .faraddr ObjData_13 + 12544
    .faraddr ObjData_13 + 12390
    .faraddr ObjData_13 + 12544
    .faraddr ObjData_13 + 12332
    .faraddr ObjData_13 + 12390
    .faraddr ObjData_13 + 12390
    .faraddr ObjData_13 + 12648
    .faraddr ObjData_13 + 12682
    .faraddr ObjData_13 + 12716
    .faraddr ObjData_13 + 12750
    .faraddr ObjData_13 + 12784
    .faraddr ObjData_13 + 12850
    .faraddr ObjData_13 + 12980
    .faraddr ObjData_13 + 12390
    .faraddr ObjData_13 + 13102
    .faraddr ObjData_13 + 6856
    .faraddr ObjData_13 + 6898
    .faraddr ObjData_13 + 12390
    .faraddr ObjData_13 + 12448
    .faraddr ObjData_13 + 12486
    .faraddr ObjData_13 + 12606
    .faraddr ObjData_13 + 12448
    .faraddr ObjData_13 + 12486
    .faraddr ObjData_13 + 12544
    .faraddr ObjData_13 + 12332
    .faraddr ObjData_13 + 12606
    .faraddr ObjData_13 + 12606
    .faraddr ObjData_13 + 12606
    .faraddr ObjData_13 + 12448
    .faraddr ObjData_13 + 12486
    .faraddr ObjData_13 + 12544
    .faraddr ObjData_13 + 12332
    .faraddr ObjData_13 + 12606

ObjProfile_28:                                  ; ('secret', 131, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 25189
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 24802
    .faraddr ObjData_03 + 27250
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_13 + 14236                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_13 + 16128                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_28
    .byte 174                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 945                         ; PH_NIDS
    .faraddr ObjData_13 + 20596                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_28
ObjLists_28:
    .faraddr ObjData_13 + 17470
    .faraddr ObjData_13 + 17470
    .faraddr ObjData_10 + 4202
    .faraddr ObjData_10 + 4224
    .faraddr ObjData_07 + 18136
    .faraddr ObjData_07 + 18158
    .faraddr ObjData_13 + 17492
    .faraddr ObjData_13 + 17510
    .faraddr ObjData_13 + 17528
    .faraddr ObjData_13 + 17554
    .faraddr ObjData_13 + 17576
    .faraddr ObjData_13 + 17594
    .faraddr ObjData_13 + 17616
    .faraddr ObjData_13 + 17638
    .faraddr ObjData_13 + 17656
    .faraddr ObjData_13 + 17674
    .faraddr ObjData_13 + 17696
    .faraddr ObjData_13 + 17718
    .faraddr ObjData_13 + 17740
    .faraddr ObjData_13 + 17616
    .faraddr ObjData_13 + 17638
    .faraddr ObjData_13 + 17766
    .faraddr ObjData_13 + 17788
    .faraddr ObjData_13 + 17492
    .faraddr ObjData_13 + 17810
    .faraddr ObjData_13 + 17832
    .faraddr ObjData_13 + 17854
    .faraddr ObjData_13 + 17576
    .faraddr ObjData_13 + 17876
    .faraddr ObjData_13 + 17898
    .faraddr ObjData_13 + 17920
    .faraddr ObjData_13 + 17492
    .faraddr ObjData_13 + 17938
    .faraddr ObjData_13 + 17956
    .faraddr ObjData_13 + 17978
    .faraddr ObjData_13 + 17576
    .faraddr ObjData_13 + 17996
    .faraddr ObjData_13 + 18014
    .faraddr ObjData_13 + 18040
    .faraddr ObjData_13 + 18066
    .faraddr ObjData_13 + 18092
    .faraddr ObjData_12 + 13058
    .faraddr ObjData_13 + 18118
    .faraddr ObjData_13 + 18144
    .faraddr ObjData_13 + 18170
    .faraddr ObjData_13 + 18188
    .faraddr ObjData_13 + 18206
    .faraddr ObjData_13 + 18224
    .faraddr ObjData_13 + 18242
    .faraddr ObjData_13 + 18260
    .faraddr ObjData_13 + 18278
    .faraddr ObjData_13 + 18300
    .faraddr ObjData_13 + 18322
    .faraddr ObjData_13 + 18348
    .faraddr ObjData_13 + 18374
    .faraddr ObjData_13 + 18400
    .faraddr ObjData_13 + 18426
    .faraddr ObjData_13 + 18452
    .faraddr ObjData_13 + 18478
    .faraddr ObjData_13 + 18500
    .faraddr ObjData_13 + 18526
    .faraddr ObjData_13 + 18552
    .faraddr ObjData_13 + 18578
    .faraddr ObjData_13 + 18604
    .faraddr ObjData_13 + 18630
    .faraddr ObjData_13 + 18656
    .faraddr ObjData_13 + 18682
    .faraddr ObjData_13 + 18708
    .faraddr ObjData_13 + 18734
    .faraddr ObjData_13 + 18760
    .faraddr ObjData_13 + 18782
    .faraddr ObjData_13 + 18014
    .faraddr ObjData_13 + 18242
    .faraddr ObjData_13 + 17898
    .faraddr ObjData_13 + 17956
    .faraddr ObjData_13 + 18804
    .faraddr ObjData_13 + 18846
    .faraddr ObjData_13 + 18888
    .faraddr ObjData_13 + 18914
    .faraddr ObjData_13 + 18936
    .faraddr ObjData_13 + 18962
    .faraddr ObjData_13 + 18984
    .faraddr ObjData_13 + 19010
    .faraddr ObjData_13 + 19032
    .faraddr ObjData_13 + 19062
    .faraddr ObjData_13 + 19084
    .faraddr ObjData_13 + 19106
    .faraddr ObjData_13 + 19128
    .faraddr ObjData_13 + 19150
    .faraddr ObjData_13 + 19168
    .faraddr ObjData_13 + 19150
    .faraddr ObjData_13 + 19168
    .faraddr ObjData_13 + 19186
    .faraddr ObjData_13 + 19208
    .faraddr ObjData_13 + 19230
    .faraddr ObjData_13 + 19296
    .faraddr ObjData_13 + 19310
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 19336
    .faraddr ObjData_13 + 19350
    .faraddr 0
    .faraddr ObjData_13 + 19376
    .faraddr ObjData_13 + 19430
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 19448
    .faraddr ObjData_13 + 19482
    .faraddr ObjData_13 + 19516
    .faraddr ObjData_13 + 19566
    .faraddr ObjData_13 + 19566
    .faraddr ObjData_13 + 19624
    .faraddr ObjData_13 + 19682
    .faraddr ObjData_13 + 19740
    .faraddr ObjData_13 + 19778
    .faraddr ObjData_13 + 19836
    .faraddr ObjData_13 + 19624
    .faraddr ObjData_13 + 19898
    .faraddr ObjData_13 + 19624
    .faraddr ObjData_13 + 19836
    .faraddr ObjData_13 + 19682
    .faraddr ObjData_13 + 19836
    .faraddr ObjData_13 + 19624
    .faraddr ObjData_13 + 19682
    .faraddr ObjData_13 + 19682
    .faraddr ObjData_13 + 19940
    .faraddr ObjData_13 + 19974
    .faraddr ObjData_13 + 20008
    .faraddr ObjData_13 + 20042
    .faraddr ObjData_13 + 20076
    .faraddr ObjData_13 + 20142
    .faraddr ObjData_13 + 20272
    .faraddr ObjData_13 + 19682
    .faraddr ObjData_13 + 20394
    .faraddr ObjData_13 + 20504
    .faraddr ObjData_13 + 20546
    .faraddr ObjData_13 + 19682
    .faraddr ObjData_13 + 19740
    .faraddr ObjData_13 + 19778
    .faraddr ObjData_13 + 19898
    .faraddr ObjData_13 + 19740
    .faraddr ObjData_13 + 19778
    .faraddr ObjData_13 + 19836
    .faraddr ObjData_13 + 19624
    .faraddr ObjData_13 + 19898
    .faraddr ObjData_13 + 19898
    .faraddr ObjData_13 + 19898
    .faraddr ObjData_13 + 19740
    .faraddr ObjData_13 + 19778
    .faraddr ObjData_13 + 19836
    .faraddr ObjData_13 + 19624
    .faraddr ObjData_13 + 19898

ObjProfile_29:                                  ; ('secret', 131, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 25189
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 24802
    .faraddr ObjData_03 + 27250
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_13 + 21620                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_13 + 23378                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_29
    .byte 174                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 878                         ; PH_NIDS
    .faraddr ObjData_13 + 27228                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_29
ObjLists_29:
    .faraddr ObjData_13 + 24720
    .faraddr ObjData_13 + 24720
    .faraddr ObjData_13 + 24734
    .faraddr ObjData_13 + 24752
    .faraddr ObjData_13 + 24770
    .faraddr ObjData_13 + 24784
    .faraddr ObjData_13 + 24798
    .faraddr ObjData_13 + 24812
    .faraddr ObjData_13 + 24826
    .faraddr ObjData_13 + 24840
    .faraddr ObjData_13 + 24854
    .faraddr ObjData_13 + 24872
    .faraddr ObjData_11 + 17332
    .faraddr ObjData_13 + 24890
    .faraddr ObjData_13 + 24904
    .faraddr ObjData_13 + 24922
    .faraddr ObjData_13 + 24940
    .faraddr ObjData_13 + 24958
    .faraddr ObjData_13 + 24972
    .faraddr ObjData_10 + 27570
    .faraddr ObjData_10 + 27588
    .faraddr ObjData_13 + 24986
    .faraddr ObjData_07 + 26320
    .faraddr ObjData_13 + 25004
    .faraddr ObjData_13 + 25018
    .faraddr ObjData_13 + 25036
    .faraddr ObjData_08 + 29274
    .faraddr ObjData_13 + 25050
    .faraddr ObjData_13 + 25064
    .faraddr ObjData_13 + 25086
    .faraddr ObjData_13 + 25104
    .faraddr ObjData_13 + 25122
    .faraddr ObjData_13 + 25136
    .faraddr ObjData_13 + 25154
    .faraddr ObjData_10 + 27768
    .faraddr ObjData_13 + 25172
    .faraddr ObjData_13 + 25190
    .faraddr ObjData_13 + 25216
    .faraddr ObjData_13 + 25234
    .faraddr ObjData_13 + 25244
    .faraddr ObjData_13 + 25254
    .faraddr ObjData_13 + 25268
    .faraddr ObjData_13 + 25282
    .faraddr ObjData_13 + 25296
    .faraddr ObjData_13 + 25310
    .faraddr ObjData_13 + 25336
    .faraddr ObjData_07 + 12052
    .faraddr ObjData_13 + 25350
    .faraddr ObjData_10 + 19540
    .faraddr ObjData_13 + 25364
    .faraddr ObjData_13 + 25386
    .faraddr ObjData_13 + 25408
    .faraddr ObjData_13 + 25172
    .faraddr ObjData_13 + 25434
    .faraddr ObjData_13 + 25456
    .faraddr ObjData_13 + 25478
    .faraddr ObjData_13 + 25500
    .faraddr ObjData_13 + 25514
    .faraddr ObjData_13 + 25528
    .faraddr ObjData_13 + 25538
    .faraddr ObjData_13 + 25572
    .faraddr ObjData_13 + 25586
    .faraddr ObjData_13 + 25596
    .faraddr ObjData_13 + 25606
    .faraddr ObjData_13 + 25616
    .faraddr ObjData_13 + 25638
    .faraddr ObjData_13 + 25660
    .faraddr ObjData_13 + 25682
    .faraddr ObjData_13 + 25704
    .faraddr ObjData_13 + 25726
    .faraddr ObjData_13 + 25740
    .faraddr ObjData_13 + 25740
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25086
    .faraddr ObjData_13 + 25154
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25828
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25894
    .faraddr ObjData_13 + 12090
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25932
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25998
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 25766
    .faraddr ObjData_13 + 25766
    .faraddr 0
    .faraddr ObjData_13 + 26064
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 26130
    .faraddr ObjData_13 + 26164
    .faraddr ObjData_13 + 26198
    .faraddr ObjData_13 + 26248
    .faraddr ObjData_13 + 26248
    .faraddr ObjData_13 + 26306
    .faraddr ObjData_13 + 26364
    .faraddr ObjData_13 + 26422
    .faraddr ObjData_13 + 26460
    .faraddr ObjData_13 + 26518
    .faraddr ObjData_13 + 26306
    .faraddr ObjData_13 + 26580
    .faraddr ObjData_13 + 26306
    .faraddr ObjData_13 + 26518
    .faraddr ObjData_13 + 26364
    .faraddr ObjData_13 + 26518
    .faraddr ObjData_13 + 26306
    .faraddr ObjData_13 + 26364
    .faraddr ObjData_13 + 26364
    .faraddr ObjData_13 + 26622
    .faraddr ObjData_13 + 26656
    .faraddr ObjData_13 + 26690
    .faraddr ObjData_13 + 26724
    .faraddr ObjData_13 + 26758
    .faraddr ObjData_13 + 26824
    .faraddr ObjData_13 + 26954
    .faraddr ObjData_13 + 26364
    .faraddr ObjData_13 + 27076
    .faraddr ObjData_13 + 27186
    .faraddr ObjData_12 + 23358
    .faraddr ObjData_13 + 26364
    .faraddr ObjData_13 + 26422
    .faraddr ObjData_13 + 26460
    .faraddr ObjData_13 + 26580
    .faraddr ObjData_13 + 26422
    .faraddr ObjData_13 + 26460
    .faraddr ObjData_13 + 26518
    .faraddr ObjData_13 + 26306
    .faraddr ObjData_13 + 26580
    .faraddr ObjData_13 + 26580
    .faraddr ObjData_13 + 26580
    .faraddr ObjData_13 + 26422
    .faraddr ObjData_13 + 26460
    .faraddr ObjData_13 + 26518
    .faraddr ObjData_13 + 26306
    .faraddr ObjData_13 + 26580

ObjProfile_30:                                  ; ('secret', 132, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 27682
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 28868
    .faraddr ObjData_03 + 29080
    .faraddr ObjData_03 + 30158
    .faraddr ObjData_13 + 28252                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_13 + 30092                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_30
    .byte 191                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 919                         ; PH_NIDS
    .faraddr ObjData_14 + 2684                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_30
ObjLists_30:
    .faraddr ObjData_08 + 19524
    .faraddr ObjData_08 + 19524
    .faraddr ObjData_08 + 19546
    .faraddr ObjData_13 + 31186
    .faraddr ObjData_11 + 16902
    .faraddr ObjData_13 + 31208
    .faraddr ObjData_13 + 31230
    .faraddr ObjData_13 + 31248
    .faraddr ObjData_10 + 3534
    .faraddr ObjData_13 + 31266
    .faraddr ObjData_13 + 31288
    .faraddr ObjData_13 + 31306
    .faraddr ObjData_13 + 31328
    .faraddr ObjData_13 + 31350
    .faraddr ObjData_13 + 31368
    .faraddr ObjData_09 + 19180
    .faraddr ObjData_13 + 31386
    .faraddr ObjData_13 + 31408
    .faraddr ObjData_13 + 31430
    .faraddr ObjData_13 + 31328
    .faraddr ObjData_13 + 31350
    .faraddr ObjData_13 + 31456
    .faraddr ObjData_13 + 31478
    .faraddr ObjData_13 + 31230
    .faraddr ObjData_13 + 31500
    .faraddr ObjData_13 + 31522
    .faraddr ObjData_13 + 31544
    .faraddr ObjData_13 + 31288
    .faraddr ObjData_13 + 31566
    .faraddr ObjData_13 + 31588
    .faraddr ObjData_13 + 31610
    .faraddr ObjData_13 + 31230
    .faraddr ObjData_13 + 31628
    .faraddr ObjData_13 + 31646
    .faraddr ObjData_13 + 31668
    .faraddr ObjData_13 + 31288
    .faraddr ObjData_13 + 31686
    .faraddr ObjData_13 + 31704
    .faraddr ObjData_13 + 31730
    .faraddr ObjData_13 + 31756
    .faraddr ObjData_13 + 31782
    .faraddr ObjData_11 + 9288
    .faraddr ObjData_13 + 31808
    .faraddr ObjData_13 + 31834
    .faraddr ObjData_13 + 31860
    .faraddr ObjData_13 + 31878
    .faraddr ObjData_13 + 31896
    .faraddr ObjData_13 + 31914
    .faraddr ObjData_13 + 31932
    .faraddr ObjData_13 + 31950
    .faraddr ObjData_13 + 31968
    .faraddr ObjData_14 + 0
    .faraddr ObjData_14 + 22
    .faraddr ObjData_14 + 48
    .faraddr ObjData_14 + 74
    .faraddr ObjData_14 + 100
    .faraddr ObjData_14 + 126
    .faraddr ObjData_14 + 152
    .faraddr ObjData_14 + 178
    .faraddr ObjData_14 + 200
    .faraddr ObjData_14 + 226
    .faraddr ObjData_14 + 252
    .faraddr ObjData_14 + 278
    .faraddr ObjData_14 + 304
    .faraddr ObjData_14 + 330
    .faraddr ObjData_14 + 356
    .faraddr ObjData_14 + 382
    .faraddr ObjData_14 + 408
    .faraddr ObjData_14 + 434
    .faraddr ObjData_11 + 17986
    .faraddr ObjData_14 + 460
    .faraddr ObjData_13 + 31704
    .faraddr ObjData_13 + 31932
    .faraddr ObjData_13 + 31588
    .faraddr ObjData_13 + 31646
    .faraddr ObjData_14 + 482
    .faraddr ObjData_14 + 524
    .faraddr ObjData_14 + 566
    .faraddr ObjData_14 + 592
    .faraddr ObjData_14 + 614
    .faraddr ObjData_14 + 640
    .faraddr ObjData_14 + 662
    .faraddr ObjData_14 + 688
    .faraddr ObjData_14 + 710
    .faraddr ObjData_14 + 740
    .faraddr ObjData_14 + 762
    .faraddr ObjData_14 + 784
    .faraddr ObjData_14 + 806
    .faraddr ObjData_14 + 828
    .faraddr ObjData_14 + 846
    .faraddr ObjData_14 + 828
    .faraddr ObjData_14 + 846
    .faraddr ObjData_14 + 864
    .faraddr ObjData_14 + 886
    .faraddr ObjData_14 + 908
    .faraddr ObjData_14 + 974
    .faraddr ObjData_14 + 988
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 1014
    .faraddr ObjData_14 + 1028
    .faraddr 0
    .faraddr ObjData_14 + 1054
    .faraddr ObjData_14 + 1108
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 1126
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 1416
    .faraddr ObjData_14 + 1618
    .faraddr ObjData_14 + 1652
    .faraddr ObjData_14 + 1678
    .faraddr ObjData_14 + 1704
    .faraddr ObjData_14 + 1730
    .faraddr ObjData_14 + 1756
    .faraddr ObjData_14 + 1782
    .faraddr ObjData_14 + 1808
    .faraddr ObjData_14 + 1834
    .faraddr ObjData_14 + 1860
    .faraddr ObjData_14 + 1886
    .faraddr ObjData_14 + 1912
    .faraddr ObjData_14 + 1938
    .faraddr ObjData_14 + 1964
    .faraddr ObjData_14 + 1964
    .faraddr ObjData_14 + 1990
    .faraddr ObjData_14 + 1990
    .faraddr ObjData_14 + 2016
    .faraddr ObjData_14 + 2042
    .faraddr ObjData_14 + 2042
    .faraddr ObjData_14 + 2042
    .faraddr ObjData_14 + 2042
    .faraddr ObjData_14 + 2042
    .faraddr ObjData_14 + 2068
    .faraddr ObjData_14 + 2086
    .faraddr ObjData_14 + 2068
    .faraddr ObjData_14 + 2086
    .faraddr ObjData_14 + 2104
    .faraddr ObjData_14 + 2122
    .faraddr ObjData_14 + 2104
    .faraddr ObjData_14 + 2122
    .faraddr ObjData_14 + 2140
    .faraddr ObjData_14 + 2166
    .faraddr ObjData_14 + 2192
    .faraddr ObjData_14 + 2218
    .faraddr ObjData_14 + 2244
    .faraddr ObjData_14 + 2270
    .faraddr ObjData_14 + 2292
    .faraddr ObjData_14 + 2318
    .faraddr ObjData_14 + 2344
    .faraddr ObjData_14 + 2370
    .faraddr ObjData_14 + 2396
    .faraddr ObjData_14 + 2418
    .faraddr ObjData_14 + 2436
    .faraddr ObjData_14 + 2462
    .faraddr ObjData_14 + 2484
    .faraddr ObjData_14 + 2510
    .faraddr ObjData_14 + 2536
    .faraddr ObjData_14 + 2562
    .faraddr ObjData_14 + 2588
    .faraddr ObjData_14 + 2610
    .faraddr ObjData_14 + 2610
    .faraddr ObjData_14 + 2636
    .faraddr ObjData_14 + 2658
    .faraddr ObjData_14 + 2658
    .faraddr ObjData_14 + 2658
    .faraddr ObjData_14 + 2658
    .faraddr ObjData_14 + 2658
    .faraddr ObjData_14 + 2658

ObjProfile_31:                                  ; ('secret', 132, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 27682
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 28868
    .faraddr ObjData_03 + 29080
    .faraddr ObjData_03 + 30158
    .faraddr ObjData_14 + 3708                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_14 + 5414                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_31
    .byte 191                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 852                         ; PH_NIDS
    .faraddr ObjData_14 + 9414                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_31
ObjLists_31:
    .faraddr ObjData_14 + 6508
    .faraddr ObjData_14 + 6508
    .faraddr ObjData_14 + 6522
    .faraddr ObjData_14 + 6540
    .faraddr ObjData_14 + 6558
    .faraddr ObjData_14 + 6572
    .faraddr ObjData_14 + 6586
    .faraddr ObjData_14 + 6600
    .faraddr ObjData_14 + 6614
    .faraddr ObjData_14 + 6628
    .faraddr ObjData_14 + 6642
    .faraddr ObjData_14 + 6660
    .faraddr ObjData_14 + 6678
    .faraddr ObjData_14 + 6696
    .faraddr ObjData_14 + 6710
    .faraddr ObjData_14 + 6728
    .faraddr ObjData_14 + 6746
    .faraddr ObjData_14 + 6764
    .faraddr ObjData_08 + 28606
    .faraddr ObjData_14 + 6778
    .faraddr ObjData_08 + 19714
    .faraddr ObjData_14 + 6796
    .faraddr ObjData_14 + 6814
    .faraddr ObjData_14 + 6828
    .faraddr ObjData_14 + 6842
    .faraddr ObjData_14 + 6860
    .faraddr ObjData_14 + 6874
    .faraddr ObjData_14 + 6888
    .faraddr ObjData_14 + 6902
    .faraddr ObjData_14 + 6924
    .faraddr ObjData_14 + 6942
    .faraddr ObjData_06 + 28744
    .faraddr ObjData_14 + 6960
    .faraddr ObjData_14 + 6978
    .faraddr ObjData_14 + 6996
    .faraddr ObjData_14 + 7014
    .faraddr ObjData_14 + 7032
    .faraddr ObjData_11 + 26108
    .faraddr ObjData_14 + 7058
    .faraddr ObjData_14 + 7068
    .faraddr ObjData_14 + 7078
    .faraddr ObjData_13 + 11084
    .faraddr ObjData_09 + 12242
    .faraddr ObjData_14 + 7092
    .faraddr ObjData_14 + 7106
    .faraddr ObjData_14 + 7132
    .faraddr ObjData_12 + 12288
    .faraddr ObjData_14 + 7146
    .faraddr ObjData_13 + 4196
    .faraddr ObjData_14 + 7160
    .faraddr ObjData_14 + 7182
    .faraddr ObjData_14 + 7204
    .faraddr ObjData_14 + 7014
    .faraddr ObjData_14 + 7230
    .faraddr ObjData_14 + 7252
    .faraddr ObjData_14 + 7274
    .faraddr ObjData_14 + 7296
    .faraddr ObjData_14 + 7310
    .faraddr ObjData_14 + 7324
    .faraddr ObjData_14 + 7334
    .faraddr ObjData_14 + 7368
    .faraddr ObjData_14 + 7382
    .faraddr ObjData_14 + 7392
    .faraddr ObjData_14 + 7402
    .faraddr ObjData_14 + 7412
    .faraddr ObjData_14 + 7434
    .faraddr ObjData_14 + 7456
    .faraddr ObjData_14 + 7478
    .faraddr ObjData_14 + 7500
    .faraddr ObjData_14 + 7522
    .faraddr ObjData_14 + 7536
    .faraddr ObjData_14 + 7536
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 6924
    .faraddr ObjData_14 + 6978
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_08 + 29480
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7624
    .faraddr ObjData_14 + 7662
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7728
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7794
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 7562
    .faraddr ObjData_14 + 7562
    .faraddr 0
    .faraddr ObjData_14 + 7860
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 7926
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 8216
    .faraddr ObjData_14 + 8418
    .faraddr ObjData_14 + 8452
    .faraddr ObjData_14 + 8478
    .faraddr ObjData_14 + 8504
    .faraddr ObjData_14 + 8530
    .faraddr ObjData_14 + 8556
    .faraddr ObjData_14 + 8582
    .faraddr ObjData_14 + 8608
    .faraddr ObjData_14 + 8634
    .faraddr ObjData_14 + 8660
    .faraddr ObjData_14 + 8686
    .faraddr ObjData_14 + 8712
    .faraddr ObjData_14 + 8738
    .faraddr ObjData_14 + 8764
    .faraddr ObjData_14 + 8764
    .faraddr ObjData_14 + 8790
    .faraddr ObjData_14 + 8790
    .faraddr ObjData_14 + 8816
    .faraddr ObjData_14 + 8842
    .faraddr ObjData_14 + 8842
    .faraddr ObjData_14 + 8842
    .faraddr ObjData_14 + 8842
    .faraddr ObjData_14 + 8842
    .faraddr ObjData_14 + 8868
    .faraddr ObjData_14 + 8886
    .faraddr ObjData_14 + 8868
    .faraddr ObjData_14 + 8886
    .faraddr ObjData_14 + 8904
    .faraddr ObjData_14 + 8922
    .faraddr ObjData_14 + 8904
    .faraddr ObjData_14 + 8922
    .faraddr ObjData_14 + 8940
    .faraddr ObjData_14 + 8966
    .faraddr ObjData_14 + 8992
    .faraddr ObjData_14 + 9018
    .faraddr ObjData_14 + 9044
    .faraddr ObjData_14 + 9070
    .faraddr ObjData_14 + 1964
    .faraddr ObjData_14 + 9092
    .faraddr ObjData_14 + 9118
    .faraddr ObjData_14 + 9144
    .faraddr ObjData_14 + 9170
    .faraddr ObjData_14 + 2104
    .faraddr ObjData_14 + 9192
    .faraddr ObjData_14 + 9218
    .faraddr ObjData_14 + 9240
    .faraddr ObjData_14 + 9266
    .faraddr ObjData_14 + 9292
    .faraddr ObjData_14 + 9318
    .faraddr ObjData_14 + 9344
    .faraddr ObjData_14 + 9366
    .faraddr ObjData_14 + 9366
    .faraddr ObjData_14 + 9392
    .faraddr ObjData_14 + 2344
    .faraddr ObjData_14 + 2344
    .faraddr ObjData_14 + 2344
    .faraddr ObjData_14 + 2344
    .faraddr ObjData_14 + 2344
    .faraddr ObjData_14 + 2344

ObjProfile_32:                                  ; ('secret', 133, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 2794
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_04 + 2898
    .faraddr ObjData_14 + 10438                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_14 + 11746                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_32
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 653                         ; PH_NIDS
    .faraddr ObjData_14 + 14820                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_32
ObjLists_32:
    .faraddr ObjData_14 + 12836
    .faraddr ObjData_14 + 12836
    .faraddr ObjData_14 + 12858
    .faraddr ObjData_09 + 19238
    .faraddr ObjData_14 + 12880
    .faraddr ObjData_14 + 12902
    .faraddr ObjData_14 + 12924
    .faraddr ObjData_14 + 12942
    .faraddr ObjData_14 + 12960
    .faraddr ObjData_14 + 12986
    .faraddr ObjData_14 + 13008
    .faraddr ObjData_14 + 13026
    .faraddr ObjData_14 + 13048
    .faraddr ObjData_07 + 11448
    .faraddr ObjData_07 + 11466
    .faraddr ObjData_07 + 4258
    .faraddr ObjData_14 + 13070
    .faraddr ObjData_14 + 13092
    .faraddr ObjData_13 + 31782
    .faraddr ObjData_14 + 13048
    .faraddr ObjData_07 + 11448
    .faraddr ObjData_14 + 13114
    .faraddr ObjData_14 + 13136
    .faraddr ObjData_14 + 12924
    .faraddr ObjData_14 + 13158
    .faraddr ObjData_14 + 13180
    .faraddr ObjData_14 + 13202
    .faraddr ObjData_14 + 13008
    .faraddr ObjData_14 + 13224
    .faraddr ObjData_14 + 13246
    .faraddr ObjData_14 + 13268
    .faraddr ObjData_14 + 12924
    .faraddr ObjData_14 + 13286
    .faraddr ObjData_14 + 13304
    .faraddr ObjData_14 + 13326
    .faraddr ObjData_14 + 13008
    .faraddr ObjData_14 + 13344
    .faraddr ObjData_14 + 13362
    .faraddr ObjData_14 + 13388
    .faraddr ObjData_09 + 12660
    .faraddr ObjData_14 + 13414
    .faraddr ObjData_12 + 3946
    .faraddr ObjData_14 + 13440
    .faraddr ObjData_14 + 13466
    .faraddr ObjData_14 + 13492
    .faraddr ObjData_14 + 13510
    .faraddr ObjData_14 + 13528
    .faraddr ObjData_14 + 13546
    .faraddr ObjData_14 + 13564
    .faraddr ObjData_14 + 13582
    .faraddr ObjData_14 + 13600
    .faraddr ObjData_14 + 13622
    .faraddr ObjData_14 + 13644
    .faraddr ObjData_14 + 13670
    .faraddr ObjData_14 + 13696
    .faraddr ObjData_14 + 13722
    .faraddr ObjData_14 + 13748
    .faraddr ObjData_14 + 13774
    .faraddr ObjData_14 + 13800
    .faraddr ObjData_14 + 13822
    .faraddr ObjData_14 + 13848
    .faraddr ObjData_14 + 13874
    .faraddr ObjData_14 + 13900
    .faraddr ObjData_14 + 13926
    .faraddr ObjData_14 + 13952
    .faraddr ObjData_14 + 13978
    .faraddr ObjData_14 + 14004
    .faraddr ObjData_14 + 14030
    .faraddr ObjData_14 + 14056
    .faraddr ObjData_14 + 14082
    .faraddr ObjData_14 + 14104
    .faraddr ObjData_14 + 13362
    .faraddr ObjData_14 + 13564
    .faraddr ObjData_14 + 13246
    .faraddr ObjData_14 + 13304
    .faraddr ObjData_14 + 14126
    .faraddr ObjData_14 + 14168
    .faraddr ObjData_14 + 14210
    .faraddr ObjData_14 + 14236
    .faraddr ObjData_14 + 14258
    .faraddr ObjData_14 + 14284
    .faraddr ObjData_14 + 14306
    .faraddr ObjData_14 + 14332
    .faraddr ObjData_14 + 14354
    .faraddr ObjData_14 + 14384
    .faraddr ObjData_14 + 14406
    .faraddr ObjData_14 + 14428
    .faraddr ObjData_14 + 14450
    .faraddr ObjData_14 + 14472
    .faraddr ObjData_14 + 14490
    .faraddr ObjData_14 + 14472
    .faraddr ObjData_14 + 14490
    .faraddr ObjData_14 + 14508
    .faraddr ObjData_14 + 14530
    .faraddr ObjData_14 + 14552
    .faraddr ObjData_14 + 14618
    .faraddr ObjData_14 + 14632
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 14658
    .faraddr ObjData_14 + 14672
    .faraddr 0
    .faraddr ObjData_14 + 14698
    .faraddr ObjData_13 + 19168
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 14752
    .faraddr ObjData_14 + 14786

ObjProfile_33:                                  ; ('secret', 133, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 2794
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_04 + 2898
    .faraddr ObjData_14 + 15844                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_14 + 17018                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_33
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 586                         ; PH_NIDS
    .faraddr ObjData_14 + 19440                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_33
ObjLists_33:
    .faraddr ObjData_14 + 6874
    .faraddr ObjData_14 + 6874
    .faraddr ObjData_14 + 18108
    .faraddr ObjData_14 + 18126
    .faraddr ObjData_14 + 18144
    .faraddr ObjData_14 + 18158
    .faraddr ObjData_14 + 18172
    .faraddr ObjData_14 + 18186
    .faraddr ObjData_14 + 18200
    .faraddr ObjData_14 + 18214
    .faraddr ObjData_14 + 18228
    .faraddr ObjData_14 + 18246
    .faraddr ObjData_11 + 9012
    .faraddr ObjData_08 + 28830
    .faraddr ObjData_14 + 18264
    .faraddr ObjData_14 + 18282
    .faraddr ObjData_14 + 18300
    .faraddr ObjData_14 + 18318
    .faraddr ObjData_14 + 18332
    .faraddr ObjData_11 + 9074
    .faraddr ObjData_14 + 18346
    .faraddr ObjData_14 + 18364
    .faraddr ObjData_09 + 27016
    .faraddr ObjData_14 + 18382
    .faraddr ObjData_14 + 18396
    .faraddr ObjData_06 + 29008
    .faraddr ObjData_14 + 18414
    .faraddr ObjData_14 + 18428
    .faraddr ObjData_14 + 18442
    .faraddr ObjData_14 + 18464
    .faraddr ObjData_14 + 18482
    .faraddr ObjData_14 + 18500
    .faraddr ObjData_14 + 18514
    .faraddr ObjData_12 + 12458
    .faraddr ObjData_14 + 18532
    .faraddr ObjData_14 + 18550
    .faraddr ObjData_14 + 18568
    .faraddr ObjData_14 + 18594
    .faraddr ObjData_14 + 18612
    .faraddr ObjData_14 + 18622
    .faraddr ObjData_14 + 18632
    .faraddr ObjData_14 + 18646
    .faraddr ObjData_14 + 18660
    .faraddr ObjData_13 + 25036
    .faraddr ObjData_07 + 18388
    .faraddr ObjData_14 + 18674
    .faraddr ObjData_12 + 12672
    .faraddr ObjData_14 + 18688
    .faraddr ObjData_14 + 18702
    .faraddr ObjData_14 + 18720
    .faraddr ObjData_14 + 18742
    .faraddr ObjData_10 + 19286
    .faraddr ObjData_14 + 18550
    .faraddr ObjData_14 + 18764
    .faraddr ObjData_14 + 18786
    .faraddr ObjData_14 + 18808
    .faraddr ObjData_14 + 18830
    .faraddr ObjData_14 + 18844
    .faraddr ObjData_14 + 18858
    .faraddr ObjData_14 + 18868
    .faraddr ObjData_14 + 18902
    .faraddr ObjData_14 + 18916
    .faraddr ObjData_14 + 18926
    .faraddr ObjData_14 + 18936
    .faraddr ObjData_14 + 18946
    .faraddr ObjData_14 + 18968
    .faraddr ObjData_14 + 18990
    .faraddr ObjData_10 + 28060
    .faraddr ObjData_14 + 19012
    .faraddr ObjData_14 + 19034
    .faraddr ObjData_14 + 19048
    .faraddr ObjData_14 + 19048
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 18464
    .faraddr ObjData_12 + 12458
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_06 + 29808
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19136
    .faraddr ObjData_14 + 19174
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19240
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_13 + 25828
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 19074
    .faraddr ObjData_14 + 19074
    .faraddr 0
    .faraddr ObjData_14 + 19306
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 19372
    .faraddr ObjData_14 + 19406

ObjProfile_34:                                  ; ('secret', 134, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 3847
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 8548
    .faraddr ObjData_04 + 8765
    .faraddr ObjData_04 + 9104
    .faraddr ObjData_14 + 20464                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_14 + 22532                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_34
    .byte 208                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1033                         ; PH_NIDS
    .faraddr ObjData_14 + 27240                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_34
ObjLists_34:
    .faraddr ObjData_14 + 23762
    .faraddr ObjData_14 + 23762
    .faraddr ObjData_14 + 23784
    .faraddr ObjData_14 + 23806
    .faraddr ObjData_14 + 23828
    .faraddr ObjData_13 + 4174
    .faraddr ObjData_14 + 23850
    .faraddr ObjData_14 + 23868
    .faraddr ObjData_09 + 19578
    .faraddr ObjData_14 + 23886
    .faraddr ObjData_14 + 23908
    .faraddr ObjData_14 + 23926
    .faraddr ObjData_14 + 13136
    .faraddr ObjData_10 + 27570
    .faraddr ObjData_10 + 27588
    .faraddr ObjData_14 + 23948
    .faraddr ObjData_14 + 23970
    .faraddr ObjData_14 + 23992
    .faraddr ObjData_14 + 24014
    .faraddr ObjData_14 + 13136
    .faraddr ObjData_10 + 27570
    .faraddr ObjData_14 + 24040
    .faraddr ObjData_12 + 3822
    .faraddr ObjData_14 + 23850
    .faraddr ObjData_08 + 4492
    .faraddr ObjData_14 + 24062
    .faraddr ObjData_14 + 24084
    .faraddr ObjData_14 + 23908
    .faraddr ObjData_14 + 24106
    .faraddr ObjData_14 + 24128
    .faraddr ObjData_14 + 24150
    .faraddr ObjData_14 + 23850
    .faraddr ObjData_14 + 24168
    .faraddr ObjData_14 + 24186
    .faraddr ObjData_14 + 24208
    .faraddr ObjData_14 + 23908
    .faraddr ObjData_14 + 24226
    .faraddr ObjData_10 + 19364
    .faraddr ObjData_10 + 19390
    .faraddr ObjData_14 + 24244
    .faraddr ObjData_12 + 12928
    .faraddr ObjData_14 + 24270
    .faraddr ObjData_14 + 24296
    .faraddr ObjData_14 + 24322
    .faraddr ObjData_14 + 24348
    .faraddr ObjData_14 + 24366
    .faraddr ObjData_14 + 24384
    .faraddr ObjData_14 + 24402
    .faraddr ObjData_14 + 24420
    .faraddr ObjData_14 + 24438
    .faraddr ObjData_14 + 24456
    .faraddr ObjData_14 + 24478
    .faraddr ObjData_14 + 24500
    .faraddr ObjData_14 + 24526
    .faraddr ObjData_14 + 24552
    .faraddr ObjData_14 + 24578
    .faraddr ObjData_14 + 24604
    .faraddr ObjData_14 + 24630
    .faraddr ObjData_14 + 24656
    .faraddr ObjData_14 + 24678
    .faraddr ObjData_14 + 24704
    .faraddr ObjData_14 + 24730
    .faraddr ObjData_14 + 24756
    .faraddr ObjData_14 + 24782
    .faraddr ObjData_14 + 24808
    .faraddr ObjData_14 + 24834
    .faraddr ObjData_14 + 24860
    .faraddr ObjData_14 + 24886
    .faraddr ObjData_14 + 24912
    .faraddr ObjData_14 + 24938
    .faraddr ObjData_07 + 5580
    .faraddr ObjData_10 + 19364
    .faraddr ObjData_14 + 24420
    .faraddr ObjData_14 + 24128
    .faraddr ObjData_14 + 24186
    .faraddr ObjData_14 + 24960
    .faraddr ObjData_14 + 25002
    .faraddr ObjData_14 + 25044
    .faraddr ObjData_09 + 6416
    .faraddr ObjData_14 + 25070
    .faraddr ObjData_14 + 25096
    .faraddr ObjData_14 + 25118
    .faraddr ObjData_14 + 25144
    .faraddr ObjData_14 + 25166
    .faraddr ObjData_14 + 25196
    .faraddr ObjData_14 + 25218
    .faraddr ObjData_14 + 25240
    .faraddr ObjData_14 + 25262
    .faraddr ObjData_14 + 25284
    .faraddr ObjData_14 + 25302
    .faraddr ObjData_14 + 25284
    .faraddr ObjData_14 + 25302
    .faraddr ObjData_14 + 25320
    .faraddr ObjData_14 + 25342
    .faraddr ObjData_14 + 25364
    .faraddr ObjData_14 + 25430
    .faraddr ObjData_14 + 25444
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 25470
    .faraddr ObjData_14 + 25484
    .faraddr 0
    .faraddr ObjData_14 + 25510
    .faraddr ObjData_14 + 25564
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 25582
    .faraddr ObjData_14 + 25616
    .faraddr ObjData_14 + 25626
    .faraddr ObjData_14 + 25660
    .faraddr ObjData_14 + 25660
    .faraddr ObjData_14 + 25686
    .faraddr ObjData_14 + 25708
    .faraddr ObjData_14 + 25730
    .faraddr ObjData_14 + 25730
    .faraddr ObjData_14 + 25730
    .faraddr ObjData_14 + 25730
    .faraddr ObjData_14 + 25730
    .faraddr ObjData_14 + 25730
    .faraddr ObjData_14 + 25780
    .faraddr ObjData_14 + 25826
    .faraddr ObjData_14 + 25880
    .faraddr ObjData_14 + 25942
    .faraddr ObjData_14 + 25988
    .faraddr ObjData_14 + 26018
    .faraddr ObjData_14 + 26018
    .faraddr ObjData_14 + 26018
    .faraddr ObjData_14 + 26048
    .faraddr ObjData_14 + 26078
    .faraddr ObjData_14 + 26104
    .faraddr ObjData_14 + 26104
    .faraddr ObjData_14 + 26104
    .faraddr ObjData_14 + 26104
    .faraddr ObjData_14 + 26130
    .faraddr ObjData_14 + 26168
    .faraddr ObjData_14 + 26194
    .faraddr ObjData_14 + 26220
    .faraddr ObjData_14 + 2140
    .faraddr ObjData_14 + 26104
    .faraddr ObjData_14 + 26250
    .faraddr ObjData_14 + 26250
    .faraddr ObjData_14 + 26284
    .faraddr ObjData_14 + 26104
    .faraddr ObjData_14 + 26314
    .faraddr ObjData_14 + 26314
    .faraddr ObjData_14 + 26336
    .faraddr ObjData_12 + 31768
    .faraddr ObjData_14 + 26362
    .faraddr ObjData_14 + 26104
    .faraddr ObjData_14 + 26388
    .faraddr ObjData_14 + 26410
    .faraddr ObjData_14 + 26436
    .faraddr ObjData_14 + 2436
    .faraddr ObjData_14 + 26462
    .faraddr ObjData_14 + 26462
    .faraddr ObjData_14 + 26496
    .faraddr ObjData_14 + 26538
    .faraddr ObjData_14 + 26584
    .faraddr ObjData_14 + 26584
    .faraddr ObjData_14 + 26634
    .faraddr ObjData_14 + 26664
    .faraddr ObjData_14 + 26694
    .faraddr ObjData_14 + 26048
    .faraddr ObjData_14 + 26048
    .faraddr ObjData_14 + 26078
    .faraddr ObjData_14 + 26728
    .faraddr ObjData_14 + 26104
    .faraddr ObjData_14 + 26104
    .faraddr ObjData_14 + 26786
    .faraddr ObjData_14 + 26800
    .faraddr ObjData_14 + 26814
    .faraddr ObjData_14 + 26840
    .faraddr ObjData_14 + 26840
    .faraddr ObjData_14 + 26840
    .faraddr ObjData_14 + 26858
    .faraddr ObjData_14 + 26900
    .faraddr ObjData_14 + 26922
    .faraddr ObjData_14 + 26984
    .faraddr ObjData_14 + 27018
    .faraddr ObjData_14 + 27018
    .faraddr ObjData_14 + 27068
    .faraddr ObjData_14 + 27118
    .faraddr ObjData_14 + 27168
    .faraddr ObjData_14 + 27210
    .faraddr ObjData_14 + 27210
    .faraddr ObjData_14 + 27210

ObjProfile_35:                                  ; ('secret', 134, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 3847
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 8548
    .faraddr ObjData_04 + 8765
    .faraddr ObjData_04 + 9104
    .faraddr ObjData_14 + 28264                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_14 + 30190                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_35
    .byte 208                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 962                         ; PH_NIDS
    .faraddr ObjData_15 + 2504                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_35
ObjLists_35:
    .faraddr ObjData_14 + 31404
    .faraddr ObjData_14 + 31404
    .faraddr ObjData_14 + 31418
    .faraddr ObjData_14 + 31436
    .faraddr ObjData_14 + 31454
    .faraddr ObjData_14 + 31468
    .faraddr ObjData_14 + 31482
    .faraddr ObjData_14 + 31496
    .faraddr ObjData_14 + 31510
    .faraddr ObjData_14 + 31524
    .faraddr ObjData_14 + 31538
    .faraddr ObjData_14 + 31556
    .faraddr ObjData_07 + 11412
    .faraddr ObjData_14 + 31574
    .faraddr ObjData_14 + 31588
    .faraddr ObjData_14 + 31606
    .faraddr ObjData_14 + 31624
    .faraddr ObjData_14 + 31642
    .faraddr ObjData_09 + 27058
    .faraddr ObjData_07 + 11510
    .faraddr ObjData_14 + 31656
    .faraddr ObjData_14 + 31674
    .faraddr ObjData_14 + 31692
    .faraddr ObjData_14 + 31706
    .faraddr ObjData_14 + 31720
    .faraddr ObjData_13 + 24972
    .faraddr ObjData_14 + 31738
    .faraddr ObjData_14 + 31752
    .faraddr ObjData_14 + 31766
    .faraddr ObjData_14 + 31788
    .faraddr ObjData_14 + 31806
    .faraddr ObjData_14 + 31824
    .faraddr ObjData_14 + 31838
    .faraddr ObjData_07 + 26348
    .faraddr ObjData_09 + 19728
    .faraddr ObjData_09 + 19746
    .faraddr ObjData_14 + 31856
    .faraddr ObjData_14 + 31882
    .faraddr ObjData_14 + 31900
    .faraddr ObjData_14 + 31910
    .faraddr ObjData_14 + 31920
    .faraddr ObjData_14 + 31934
    .faraddr ObjData_14 + 31948
    .faraddr ObjData_14 + 31962
    .faraddr ObjData_10 + 19312
    .faraddr ObjData_14 + 31976
    .faraddr ObjData_15 + 0
    .faraddr ObjData_15 + 14
    .faraddr ObjData_15 + 28
    .faraddr ObjData_15 + 46
    .faraddr ObjData_15 + 68
    .faraddr ObjData_15 + 90
    .faraddr ObjData_09 + 19746
    .faraddr ObjData_15 + 116
    .faraddr ObjData_15 + 138
    .faraddr ObjData_15 + 160
    .faraddr ObjData_15 + 182
    .faraddr ObjData_15 + 196
    .faraddr ObjData_15 + 210
    .faraddr ObjData_15 + 220
    .faraddr ObjData_15 + 254
    .faraddr ObjData_15 + 268
    .faraddr ObjData_15 + 278
    .faraddr ObjData_15 + 288
    .faraddr ObjData_15 + 298
    .faraddr ObjData_15 + 320
    .faraddr ObjData_15 + 342
    .faraddr ObjData_15 + 364
    .faraddr ObjData_15 + 386
    .faraddr ObjData_15 + 408
    .faraddr ObjData_15 + 422
    .faraddr ObjData_15 + 422
    .faraddr ObjData_15 + 448
    .faraddr ObjData_14 + 31788
    .faraddr ObjData_07 + 26348
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 510
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 576
    .faraddr ObjData_13 + 25828
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 614
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 680
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 448
    .faraddr ObjData_15 + 448
    .faraddr 0
    .faraddr ObjData_15 + 746
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 812
    .faraddr ObjData_15 + 846
    .faraddr ObjData_15 + 856
    .faraddr ObjData_15 + 890
    .faraddr ObjData_15 + 890
    .faraddr ObjData_15 + 916
    .faraddr ObjData_15 + 938
    .faraddr ObjData_15 + 960
    .faraddr ObjData_15 + 960
    .faraddr ObjData_15 + 960
    .faraddr ObjData_15 + 960
    .faraddr ObjData_15 + 960
    .faraddr ObjData_15 + 960
    .faraddr ObjData_15 + 1010
    .faraddr ObjData_15 + 1056
    .faraddr ObjData_15 + 1110
    .faraddr ObjData_15 + 1172
    .faraddr ObjData_15 + 1218
    .faraddr ObjData_15 + 1248
    .faraddr ObjData_15 + 1248
    .faraddr ObjData_15 + 1248
    .faraddr ObjData_15 + 1278
    .faraddr ObjData_15 + 1308
    .faraddr ObjData_15 + 1334
    .faraddr ObjData_15 + 1334
    .faraddr ObjData_15 + 1334
    .faraddr ObjData_15 + 1334
    .faraddr ObjData_15 + 1360
    .faraddr ObjData_14 + 1730
    .faraddr ObjData_14 + 1756
    .faraddr ObjData_15 + 1398
    .faraddr ObjData_15 + 1428
    .faraddr ObjData_15 + 1334
    .faraddr ObjData_15 + 1454
    .faraddr ObjData_15 + 1454
    .faraddr ObjData_15 + 1488
    .faraddr ObjData_15 + 1334
    .faraddr ObjData_15 + 1518
    .faraddr ObjData_15 + 1518
    .faraddr ObjData_15 + 1540
    .faraddr ObjData_15 + 1566
    .faraddr ObjData_15 + 1600
    .faraddr ObjData_15 + 1334
    .faraddr ObjData_15 + 1626
    .faraddr ObjData_15 + 1648
    .faraddr ObjData_15 + 1674
    .faraddr ObjData_15 + 1700
    .faraddr ObjData_15 + 1726
    .faraddr ObjData_15 + 1726
    .faraddr ObjData_15 + 1760
    .faraddr ObjData_15 + 1802
    .faraddr ObjData_15 + 1848
    .faraddr ObjData_15 + 1848
    .faraddr ObjData_15 + 1898
    .faraddr ObjData_15 + 1928
    .faraddr ObjData_15 + 1958
    .faraddr ObjData_15 + 1278
    .faraddr ObjData_15 + 1278
    .faraddr ObjData_15 + 1308
    .faraddr ObjData_15 + 1992
    .faraddr ObjData_15 + 1334
    .faraddr ObjData_15 + 1334
    .faraddr ObjData_15 + 2050
    .faraddr ObjData_15 + 2064
    .faraddr ObjData_15 + 2078
    .faraddr ObjData_15 + 2104
    .faraddr ObjData_15 + 2104
    .faraddr ObjData_15 + 2104
    .faraddr ObjData_15 + 2122
    .faraddr ObjData_15 + 2164
    .faraddr ObjData_15 + 2186
    .faraddr ObjData_15 + 2248
    .faraddr ObjData_15 + 2282
    .faraddr ObjData_15 + 2282
    .faraddr ObjData_15 + 2332
    .faraddr ObjData_15 + 2382
    .faraddr ObjData_15 + 2432
    .faraddr ObjData_15 + 2474
    .faraddr ObjData_15 + 2474
    .faraddr ObjData_15 + 2474

ObjProfile_36:                                  ; ('secret', 135, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 9230
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 10602
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_15 + 3528                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_15 + 5246                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_36
    .byte 157                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 858                         ; PH_NIDS
    .faraddr ObjData_15 + 9180                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_36
ObjLists_36:
    .faraddr ObjData_15 + 6296
    .faraddr ObjData_15 + 6296
    .faraddr ObjData_15 + 6318
    .faraddr ObjData_14 + 12836
    .faraddr ObjData_14 + 12858
    .faraddr ObjData_09 + 19238
    .faraddr ObjData_07 + 17858
    .faraddr ObjData_15 + 6340
    .faraddr ObjData_15 + 6358
    .faraddr ObjData_15 + 6384
    .faraddr ObjData_15 + 6406
    .faraddr ObjData_15 + 6424
    .faraddr ObjData_06 + 20296
    .faraddr ObjData_07 + 18004
    .faraddr ObjData_10 + 27366
    .faraddr ObjData_15 + 6446
    .faraddr ObjData_15 + 6468
    .faraddr ObjData_15 + 6490
    .faraddr ObjData_15 + 6512
    .faraddr ObjData_06 + 20296
    .faraddr ObjData_07 + 18004
    .faraddr ObjData_15 + 6538
    .faraddr ObjData_15 + 6560
    .faraddr ObjData_07 + 17858
    .faraddr ObjData_10 + 18946
    .faraddr ObjData_15 + 6582
    .faraddr ObjData_15 + 6604
    .faraddr ObjData_15 + 6406
    .faraddr ObjData_15 + 6626
    .faraddr ObjData_15 + 6648
    .faraddr ObjData_15 + 6670
    .faraddr ObjData_07 + 17858
    .faraddr ObjData_15 + 6688
    .faraddr ObjData_15 + 6706
    .faraddr ObjData_15 + 6728
    .faraddr ObjData_15 + 6406
    .faraddr ObjData_15 + 6746
    .faraddr ObjData_07 + 4536
    .faraddr ObjData_07 + 4562
    .faraddr ObjData_07 + 4588
    .faraddr ObjData_13 + 17740
    .faraddr ObjData_15 + 6764
    .faraddr ObjData_15 + 6790
    .faraddr ObjData_15 + 6816
    .faraddr ObjData_15 + 6842
    .faraddr ObjData_15 + 6860
    .faraddr ObjData_15 + 6878
    .faraddr ObjData_15 + 6896
    .faraddr ObjData_07 + 18634
    .faraddr ObjData_15 + 28
    .faraddr ObjData_15 + 6914
    .faraddr ObjData_15 + 6936
    .faraddr ObjData_15 + 6958
    .faraddr ObjData_15 + 6984
    .faraddr ObjData_15 + 7010
    .faraddr ObjData_15 + 7036
    .faraddr ObjData_15 + 7062
    .faraddr ObjData_15 + 7088
    .faraddr ObjData_15 + 7114
    .faraddr ObjData_15 + 7136
    .faraddr ObjData_15 + 7162
    .faraddr ObjData_15 + 7188
    .faraddr ObjData_15 + 7214
    .faraddr ObjData_15 + 7240
    .faraddr ObjData_15 + 7266
    .faraddr ObjData_15 + 7292
    .faraddr ObjData_15 + 7318
    .faraddr ObjData_15 + 7344
    .faraddr ObjData_15 + 7370
    .faraddr ObjData_15 + 7396
    .faraddr ObjData_15 + 7418
    .faraddr ObjData_07 + 4536
    .faraddr ObjData_07 + 18634
    .faraddr ObjData_15 + 6648
    .faraddr ObjData_15 + 6706
    .faraddr ObjData_15 + 7440
    .faraddr ObjData_15 + 7482
    .faraddr ObjData_15 + 7524
    .faraddr ObjData_15 + 7550
    .faraddr ObjData_15 + 7572
    .faraddr ObjData_15 + 7598
    .faraddr ObjData_15 + 7620
    .faraddr ObjData_15 + 7646
    .faraddr ObjData_15 + 7668
    .faraddr ObjData_15 + 7698
    .faraddr ObjData_15 + 7720
    .faraddr ObjData_15 + 7742
    .faraddr ObjData_15 + 7764
    .faraddr ObjData_07 + 19542
    .faraddr ObjData_14 + 1108
    .faraddr ObjData_07 + 19542
    .faraddr ObjData_14 + 1108
    .faraddr ObjData_15 + 7786
    .faraddr ObjData_15 + 7808
    .faraddr ObjData_15 + 7830
    .faraddr ObjData_15 + 7896
    .faraddr ObjData_15 + 7910
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 7936
    .faraddr ObjData_15 + 7950
    .faraddr 0
    .faraddr ObjData_15 + 7976
    .faraddr ObjData_15 + 8030
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 8048
    .faraddr ObjData_15 + 8082
    .faraddr ObjData_15 + 8116
    .faraddr ObjData_15 + 8178
    .faraddr ObjData_15 + 8240
    .faraddr ObjData_15 + 8302
    .faraddr ObjData_15 + 8364
    .faraddr ObjData_15 + 8426
    .faraddr ObjData_15 + 8488
    .faraddr ObjData_15 + 8522
    .faraddr ObjData_15 + 8556
    .faraddr ObjData_15 + 8590
    .faraddr ObjData_15 + 8624
    .faraddr ObjData_15 + 8678
    .faraddr ObjData_15 + 8708
    .faraddr ObjData_15 + 8708
    .faraddr ObjData_15 + 8742
    .faraddr ObjData_15 + 8776
    .faraddr ObjData_15 + 8810
    .faraddr ObjData_15 + 8844
    .faraddr ObjData_15 + 8844
    .faraddr ObjData_15 + 8878
    .faraddr ObjData_15 + 8912
    .faraddr ObjData_15 + 8946
    .faraddr ObjData_15 + 8980
    .faraddr ObjData_15 + 9042
    .faraddr ObjData_15 + 9104
    .faraddr ObjData_14 + 26362
    .faraddr ObjData_15 + 9138

ObjProfile_37:                                  ; ('secret', 135, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 9230
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 10602
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_15 + 10204                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_15 + 11784                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_37
    .byte 157                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 789                         ; PH_NIDS
    .faraddr ObjData_15 + 15334                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_37
ObjLists_37:
    .faraddr ObjData_15 + 12826
    .faraddr ObjData_15 + 12826
    .faraddr ObjData_15 + 12840
    .faraddr ObjData_15 + 12858
    .faraddr ObjData_15 + 12876
    .faraddr ObjData_15 + 12890
    .faraddr ObjData_15 + 12904
    .faraddr ObjData_15 + 12918
    .faraddr ObjData_15 + 12932
    .faraddr ObjData_15 + 12946
    .faraddr ObjData_15 + 12960
    .faraddr ObjData_15 + 12978
    .faraddr ObjData_09 + 19202
    .faraddr ObjData_15 + 12996
    .faraddr ObjData_15 + 13010
    .faraddr ObjData_15 + 13028
    .faraddr ObjData_15 + 13046
    .faraddr ObjData_15 + 13064
    .faraddr ObjData_15 + 13078
    .faraddr ObjData_08 + 3838
    .faraddr ObjData_11 + 9030
    .faraddr ObjData_15 + 13092
    .faraddr ObjData_15 + 13110
    .faraddr ObjData_15 + 13124
    .faraddr ObjData_15 + 13138
    .faraddr ObjData_07 + 11398
    .faraddr ObjData_06 + 28966
    .faraddr ObjData_15 + 13156
    .faraddr ObjData_15 + 13170
    .faraddr ObjData_15 + 13192
    .faraddr ObjData_15 + 13210
    .faraddr ObjData_15 + 13228
    .faraddr ObjData_15 + 13242
    .faraddr ObjData_15 + 13260
    .faraddr ObjData_11 + 9226
    .faraddr ObjData_14 + 18514
    .faraddr ObjData_15 + 13278
    .faraddr ObjData_14 + 18532
    .faraddr ObjData_15 + 13304
    .faraddr ObjData_15 + 13314
    .faraddr ObjData_07 + 26252
    .faraddr ObjData_07 + 26266
    .faraddr ObjData_15 + 13324
    .faraddr ObjData_15 + 13338
    .faraddr ObjData_15 + 13352
    .faraddr ObjData_15 + 13378
    .faraddr ObjData_13 + 11334
    .faraddr ObjData_13 + 11348
    .faraddr ObjData_15 + 13392
    .faraddr ObjData_15 + 13410
    .faraddr ObjData_15 + 13432
    .faraddr ObjData_15 + 13454
    .faraddr ObjData_14 + 18514
    .faraddr ObjData_15 + 13480
    .faraddr ObjData_15 + 13502
    .faraddr ObjData_15 + 13524
    .faraddr ObjData_15 + 13546
    .faraddr ObjData_15 + 13560
    .faraddr ObjData_15 + 13574
    .faraddr ObjData_15 + 13584
    .faraddr ObjData_15 + 13618
    .faraddr ObjData_15 + 13632
    .faraddr ObjData_15 + 13642
    .faraddr ObjData_15 + 13652
    .faraddr ObjData_15 + 13662
    .faraddr ObjData_15 + 13684
    .faraddr ObjData_15 + 13706
    .faraddr ObjData_15 + 13728
    .faraddr ObjData_15 + 13750
    .faraddr ObjData_15 + 13772
    .faraddr ObjData_15 + 13786
    .faraddr ObjData_15 + 13786
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13192
    .faraddr ObjData_15 + 13260
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13874
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13940
    .faraddr ObjData_09 + 27772
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13978
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 14044
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 13812
    .faraddr ObjData_15 + 13812
    .faraddr 0
    .faraddr ObjData_15 + 14110
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 14176
    .faraddr ObjData_15 + 14210
    .faraddr ObjData_15 + 14244
    .faraddr ObjData_15 + 14306
    .faraddr ObjData_15 + 14368
    .faraddr ObjData_15 + 14430
    .faraddr ObjData_15 + 14492
    .faraddr ObjData_15 + 14554
    .faraddr ObjData_15 + 14616
    .faraddr ObjData_15 + 14650
    .faraddr ObjData_15 + 14684
    .faraddr ObjData_15 + 14718
    .faraddr ObjData_15 + 14752
    .faraddr ObjData_15 + 14806
    .faraddr ObjData_15 + 14836
    .faraddr ObjData_15 + 14836
    .faraddr ObjData_15 + 14870
    .faraddr ObjData_15 + 14904
    .faraddr ObjData_15 + 14938
    .faraddr ObjData_15 + 14972
    .faraddr ObjData_15 + 14972
    .faraddr ObjData_15 + 15006
    .faraddr ObjData_15 + 15040
    .faraddr ObjData_15 + 15074
    .faraddr ObjData_15 + 15108
    .faraddr ObjData_15 + 15170
    .faraddr ObjData_15 + 15232
    .faraddr ObjData_15 + 15266
    .faraddr ObjData_15 + 15292

ObjProfile_38:                                  ; ('secret', 136, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 10676
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 8548
    .faraddr ObjData_04 + 8765
    .faraddr ObjData_04 + 15856
    .faraddr ObjData_15 + 16358                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_15 + 18338                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_38
    .byte 133                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 989                         ; PH_NIDS
    .faraddr ObjData_15 + 24028                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_38
ObjLists_38:
    .faraddr ObjData_15 + 19776
    .faraddr ObjData_15 + 19776
    .faraddr ObjData_15 + 19798
    .faraddr ObjData_15 + 19820
    .faraddr ObjData_12 + 19562
    .faraddr ObjData_12 + 19584
    .faraddr ObjData_15 + 19842
    .faraddr ObjData_15 + 19860
    .faraddr ObjData_15 + 19878
    .faraddr ObjData_15 + 19904
    .faraddr ObjData_15 + 19926
    .faraddr ObjData_15 + 19944
    .faraddr ObjData_08 + 3048
    .faraddr ObjData_15 + 19966
    .faraddr ObjData_15 + 19984
    .faraddr ObjData_15 + 20002
    .faraddr ObjData_15 + 20024
    .faraddr ObjData_15 + 20046
    .faraddr ObjData_15 + 20068
    .faraddr ObjData_08 + 3048
    .faraddr ObjData_15 + 19966
    .faraddr ObjData_15 + 20094
    .faraddr ObjData_15 + 20116
    .faraddr ObjData_15 + 19842
    .faraddr ObjData_15 + 20138
    .faraddr ObjData_15 + 20160
    .faraddr ObjData_15 + 20182
    .faraddr ObjData_15 + 19926
    .faraddr ObjData_15 + 20204
    .faraddr ObjData_15 + 20226
    .faraddr ObjData_15 + 20248
    .faraddr ObjData_15 + 19842
    .faraddr ObjData_15 + 20266
    .faraddr ObjData_15 + 20284
    .faraddr ObjData_15 + 20306
    .faraddr ObjData_15 + 19926
    .faraddr ObjData_15 + 20324
    .faraddr ObjData_15 + 20342
    .faraddr ObjData_08 + 19604
    .faraddr ObjData_15 + 20368
    .faraddr ObjData_15 + 20394
    .faraddr ObjData_15 + 20420
    .faraddr ObjData_15 + 20446
    .faraddr ObjData_15 + 20472
    .faraddr ObjData_15 + 20498
    .faraddr ObjData_15 + 20516
    .faraddr ObjData_15 + 20534
    .faraddr ObjData_15 + 20552
    .faraddr ObjData_15 + 20570
    .faraddr ObjData_11 + 25988
    .faraddr ObjData_15 + 20588
    .faraddr ObjData_15 + 20610
    .faraddr ObjData_15 + 20632
    .faraddr ObjData_15 + 20658
    .faraddr ObjData_15 + 20684
    .faraddr ObjData_15 + 20710
    .faraddr ObjData_15 + 20736
    .faraddr ObjData_15 + 20762
    .faraddr ObjData_15 + 20788
    .faraddr ObjData_15 + 20810
    .faraddr ObjData_15 + 20836
    .faraddr ObjData_15 + 20862
    .faraddr ObjData_15 + 20888
    .faraddr ObjData_15 + 20914
    .faraddr ObjData_15 + 20940
    .faraddr ObjData_15 + 20966
    .faraddr ObjData_15 + 20992
    .faraddr ObjData_15 + 21018
    .faraddr ObjData_15 + 21044
    .faraddr ObjData_09 + 4984
    .faraddr ObjData_15 + 21070
    .faraddr ObjData_15 + 20342
    .faraddr ObjData_15 + 20570
    .faraddr ObjData_15 + 20226
    .faraddr ObjData_15 + 20284
    .faraddr ObjData_15 + 21092
    .faraddr ObjData_15 + 21134
    .faraddr ObjData_15 + 21176
    .faraddr ObjData_08 + 4360
    .faraddr ObjData_15 + 21202
    .faraddr ObjData_15 + 21228
    .faraddr ObjData_15 + 21250
    .faraddr ObjData_15 + 21276
    .faraddr ObjData_15 + 21298
    .faraddr ObjData_15 + 21328
    .faraddr ObjData_15 + 21350
    .faraddr ObjData_15 + 21372
    .faraddr ObjData_15 + 21394
    .faraddr ObjData_07 + 4738
    .faraddr ObjData_07 + 4756
    .faraddr ObjData_07 + 4738
    .faraddr ObjData_07 + 4756
    .faraddr ObjData_15 + 21416
    .faraddr ObjData_15 + 21438
    .faraddr ObjData_15 + 21460
    .faraddr ObjData_12 + 12900
    .faraddr ObjData_15 + 21526
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 21552
    .faraddr ObjData_14 + 24270
    .faraddr 0
    .faraddr ObjData_15 + 21566
    .faraddr ObjData_15 + 21620
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 21638
    .faraddr ObjData_15 + 22704
    .faraddr ObjData_15 + 22738
    .faraddr ObjData_15 + 23152
    .faraddr ObjData_15 + 23666

ObjProfile_39:                                  ; ('secret', 136, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 10676
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 8548
    .faraddr ObjData_04 + 8765
    .faraddr ObjData_04 + 15856
    .faraddr ObjData_15 + 25052                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_15 + 26890                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_39
    .byte 133                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 918                         ; PH_NIDS
    .faraddr ObjData_16 + 362                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_39
ObjLists_39:
    .faraddr ObjData_15 + 28312
    .faraddr ObjData_15 + 28312
    .faraddr ObjData_15 + 28326
    .faraddr ObjData_15 + 28344
    .faraddr ObjData_15 + 28362
    .faraddr ObjData_15 + 28376
    .faraddr ObjData_15 + 28390
    .faraddr ObjData_15 + 28404
    .faraddr ObjData_15 + 28418
    .faraddr ObjData_15 + 28432
    .faraddr ObjData_15 + 28446
    .faraddr ObjData_15 + 28464
    .faraddr ObjData_15 + 28482
    .faraddr ObjData_15 + 28500
    .faraddr ObjData_15 + 28514
    .faraddr ObjData_15 + 28532
    .faraddr ObjData_15 + 28550
    .faraddr ObjData_15 + 28568
    .faraddr ObjData_15 + 28582
    .faraddr ObjData_15 + 28596
    .faraddr ObjData_15 + 28614
    .faraddr ObjData_15 + 28632
    .faraddr ObjData_08 + 11460
    .faraddr ObjData_15 + 28650
    .faraddr ObjData_15 + 28664
    .faraddr ObjData_15 + 28682
    .faraddr ObjData_15 + 28696
    .faraddr ObjData_15 + 28710
    .faraddr ObjData_15 + 28724
    .faraddr ObjData_15 + 28746
    .faraddr ObjData_15 + 28764
    .faraddr ObjData_15 + 28782
    .faraddr ObjData_15 + 28796
    .faraddr ObjData_15 + 28814
    .faraddr ObjData_15 + 28832
    .faraddr ObjData_15 + 28850
    .faraddr ObjData_15 + 28868
    .faraddr ObjData_15 + 28894
    .faraddr ObjData_15 + 28912
    .faraddr ObjData_15 + 28922
    .faraddr ObjData_15 + 28932
    .faraddr ObjData_15 + 28946
    .faraddr ObjData_15 + 28960
    .faraddr ObjData_15 + 28974
    .faraddr ObjData_11 + 16814
    .faraddr ObjData_15 + 28988
    .faraddr ObjData_15 + 29002
    .faraddr ObjData_15 + 29016
    .faraddr ObjData_15 + 29030
    .faraddr ObjData_15 + 29048
    .faraddr ObjData_15 + 29070
    .faraddr ObjData_15 + 29092
    .faraddr ObjData_15 + 28850
    .faraddr ObjData_15 + 29118
    .faraddr ObjData_15 + 29140
    .faraddr ObjData_15 + 29162
    .faraddr ObjData_15 + 29184
    .faraddr ObjData_15 + 29198
    .faraddr ObjData_15 + 29212
    .faraddr ObjData_15 + 29222
    .faraddr ObjData_15 + 29256
    .faraddr ObjData_15 + 29270
    .faraddr ObjData_15 + 29280
    .faraddr ObjData_15 + 29290
    .faraddr ObjData_15 + 29300
    .faraddr ObjData_15 + 29322
    .faraddr ObjData_15 + 29344
    .faraddr ObjData_15 + 29366
    .faraddr ObjData_15 + 29388
    .faraddr ObjData_15 + 29410
    .faraddr ObjData_15 + 29424
    .faraddr ObjData_15 + 29424
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 28746
    .faraddr ObjData_15 + 28814
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29512
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29578
    .faraddr ObjData_15 + 29616
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29682
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29748
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 29450
    .faraddr ObjData_15 + 29450
    .faraddr 0
    .faraddr ObjData_15 + 29814
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 29880
    .faraddr ObjData_13 + 5834
    .faraddr ObjData_15 + 30946
    .faraddr ObjData_15 + 31360
    .faraddr ObjData_16 + 0

ObjProfile_40:                                  ; ('secret', 137, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 17417
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 18959
    .faraddr ObjData_03 + 24863
    .faraddr ObjData_04 + 19051
    .faraddr ObjData_16 + 1386                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_16 + 2698                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_40
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 655                         ; PH_NIDS
    .faraddr ObjData_16 + 5562                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_40
ObjLists_40:
    .faraddr ObjData_16 + 3796
    .faraddr ObjData_16 + 3796
    .faraddr ObjData_13 + 4032
    .faraddr ObjData_13 + 4054
    .faraddr ObjData_10 + 18734
    .faraddr ObjData_10 + 18756
    .faraddr ObjData_16 + 3818
    .faraddr ObjData_16 + 3836
    .faraddr ObjData_16 + 3854
    .faraddr ObjData_16 + 3880
    .faraddr ObjData_16 + 3902
    .faraddr ObjData_16 + 3920
    .faraddr ObjData_14 + 23828
    .faraddr ObjData_16 + 3942
    .faraddr ObjData_15 + 13242
    .faraddr ObjData_16 + 3960
    .faraddr ObjData_16 + 3982
    .faraddr ObjData_16 + 4004
    .faraddr ObjData_16 + 4026
    .faraddr ObjData_14 + 23828
    .faraddr ObjData_16 + 3942
    .faraddr ObjData_16 + 4052
    .faraddr ObjData_12 + 3702
    .faraddr ObjData_16 + 3818
    .faraddr ObjData_08 + 4338
    .faraddr ObjData_16 + 4074
    .faraddr ObjData_16 + 4096
    .faraddr ObjData_16 + 3902
    .faraddr ObjData_16 + 4118
    .faraddr ObjData_16 + 4140
    .faraddr ObjData_16 + 4162
    .faraddr ObjData_16 + 3818
    .faraddr ObjData_16 + 4180
    .faraddr ObjData_16 + 4198
    .faraddr ObjData_16 + 4220
    .faraddr ObjData_16 + 3902
    .faraddr ObjData_16 + 4238
    .faraddr ObjData_07 + 4588
    .faraddr ObjData_13 + 17740
    .faraddr ObjData_15 + 6764
    .faraddr ObjData_16 + 4256
    .faraddr ObjData_10 + 27830
    .faraddr ObjData_16 + 4282
    .faraddr ObjData_16 + 4308
    .faraddr ObjData_16 + 4334
    .faraddr ObjData_16 + 4352
    .faraddr ObjData_16 + 4370
    .faraddr ObjData_16 + 4388
    .faraddr ObjData_16 + 4406
    .faraddr ObjData_08 + 4728
    .faraddr ObjData_16 + 4424
    .faraddr ObjData_16 + 4446
    .faraddr ObjData_16 + 4468
    .faraddr ObjData_16 + 4494
    .faraddr ObjData_16 + 4520
    .faraddr ObjData_16 + 4546
    .faraddr ObjData_16 + 4572
    .faraddr ObjData_16 + 4598
    .faraddr ObjData_16 + 4624
    .faraddr ObjData_16 + 4646
    .faraddr ObjData_16 + 4672
    .faraddr ObjData_16 + 4698
    .faraddr ObjData_16 + 4724
    .faraddr ObjData_16 + 4750
    .faraddr ObjData_16 + 4776
    .faraddr ObjData_16 + 4802
    .faraddr ObjData_16 + 4828
    .faraddr ObjData_16 + 4854
    .faraddr ObjData_16 + 4880
    .faraddr ObjData_16 + 4906
    .faraddr ObjData_13 + 5152
    .faraddr ObjData_07 + 4588
    .faraddr ObjData_16 + 4406
    .faraddr ObjData_16 + 4140
    .faraddr ObjData_16 + 4198
    .faraddr ObjData_16 + 4928
    .faraddr ObjData_16 + 4970
    .faraddr ObjData_16 + 5012
    .faraddr ObjData_14 + 24938
    .faraddr ObjData_16 + 5038
    .faraddr ObjData_16 + 5064
    .faraddr ObjData_16 + 5086
    .faraddr ObjData_16 + 5112
    .faraddr ObjData_16 + 5134
    .faraddr ObjData_16 + 5164
    .faraddr ObjData_16 + 5186
    .faraddr ObjData_13 + 5454
    .faraddr ObjData_16 + 5208
    .faraddr ObjData_16 + 5230
    .faraddr ObjData_16 + 5248
    .faraddr ObjData_16 + 5230
    .faraddr ObjData_16 + 5248
    .faraddr ObjData_16 + 5266
    .faraddr ObjData_16 + 5288
    .faraddr ObjData_16 + 5310
    .faraddr ObjData_16 + 5376
    .faraddr ObjData_16 + 5390
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 5416
    .faraddr ObjData_16 + 5430
    .faraddr 0
    .faraddr ObjData_16 + 5456
    .faraddr ObjData_16 + 5510
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 5528
    .faraddr ObjData_15 + 14650

ObjProfile_41:                                  ; ('secret', 137, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 17417
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 18959
    .faraddr ObjData_03 + 24863
    .faraddr ObjData_04 + 19051
    .faraddr ObjData_16 + 6586                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_16 + 7764                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_41
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 588                         ; PH_NIDS
    .faraddr ObjData_16 + 10362                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_41
ObjLists_41:
    .faraddr ObjData_16 + 8862
    .faraddr ObjData_16 + 8862
    .faraddr ObjData_16 + 8876
    .faraddr ObjData_16 + 8894
    .faraddr ObjData_16 + 8912
    .faraddr ObjData_16 + 8926
    .faraddr ObjData_16 + 8940
    .faraddr ObjData_16 + 8954
    .faraddr ObjData_16 + 8968
    .faraddr ObjData_16 + 8982
    .faraddr ObjData_16 + 8996
    .faraddr ObjData_16 + 9014
    .faraddr ObjData_07 + 25928
    .faraddr ObjData_07 + 11252
    .faraddr ObjData_16 + 9032
    .faraddr ObjData_16 + 9050
    .faraddr ObjData_16 + 9068
    .faraddr ObjData_16 + 9086
    .faraddr ObjData_16 + 9100
    .faraddr ObjData_16 + 9114
    .faraddr ObjData_16 + 9132
    .faraddr ObjData_16 + 9150
    .faraddr ObjData_11 + 9130
    .faraddr ObjData_16 + 9168
    .faraddr ObjData_16 + 9182
    .faraddr ObjData_15 + 13228
    .faraddr ObjData_09 + 27044
    .faraddr ObjData_16 + 9200
    .faraddr ObjData_16 + 9214
    .faraddr ObjData_16 + 9236
    .faraddr ObjData_16 + 9254
    .faraddr ObjData_16 + 9272
    .faraddr ObjData_07 + 26186
    .faraddr ObjData_16 + 9286
    .faraddr ObjData_16 + 9304
    .faraddr ObjData_16 + 9322
    .faraddr ObjData_16 + 9340
    .faraddr ObjData_16 + 9366
    .faraddr ObjData_14 + 18622
    .faraddr ObjData_16 + 9384
    .faraddr ObjData_11 + 26488
    .faraddr ObjData_16 + 9394
    .faraddr ObjData_12 + 12612
    .faraddr ObjData_16 + 9408
    .faraddr ObjData_16 + 9422
    .faraddr ObjData_16 + 9448
    .faraddr ObjData_16 + 9462
    .faraddr ObjData_16 + 9476
    .faraddr ObjData_16 + 9490
    .faraddr ObjData_16 + 9508
    .faraddr ObjData_16 + 9530
    .faraddr ObjData_09 + 5376
    .faraddr ObjData_16 + 9322
    .faraddr ObjData_16 + 9552
    .faraddr ObjData_16 + 9574
    .faraddr ObjData_16 + 9596
    .faraddr ObjData_16 + 9618
    .faraddr ObjData_16 + 9632
    .faraddr ObjData_16 + 9646
    .faraddr ObjData_16 + 9656
    .faraddr ObjData_16 + 9690
    .faraddr ObjData_14 + 18926
    .faraddr ObjData_14 + 18936
    .faraddr ObjData_16 + 9704
    .faraddr ObjData_16 + 9714
    .faraddr ObjData_16 + 9736
    .faraddr ObjData_16 + 9758
    .faraddr ObjData_16 + 9780
    .faraddr ObjData_16 + 9802
    .faraddr ObjData_16 + 9824
    .faraddr ObjData_16 + 9838
    .faraddr ObjData_16 + 9838
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9236
    .faraddr ObjData_16 + 9286
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9926
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9992
    .faraddr ObjData_16 + 10030
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 10096
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 10162
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr 0
    .faraddr ObjData_16 + 10228
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 10294
    .faraddr ObjData_16 + 10328

ObjProfile_42:                                  ; ('secret', 138, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 19877
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 25083
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_04 + 25344
    .faraddr ObjData_16 + 11386                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_16 + 13460                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_42
    .byte 188                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1036                         ; PH_NIDS
    .faraddr ObjData_16 + 18480                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_42
ObjLists_42:
    .faraddr ObjData_14 + 12858
    .faraddr ObjData_14 + 12858
    .faraddr ObjData_09 + 19238
    .faraddr ObjData_14 + 12880
    .faraddr ObjData_14 + 12902
    .faraddr ObjData_16 + 14586
    .faraddr ObjData_09 + 4820
    .faraddr ObjData_16 + 14608
    .faraddr ObjData_16 + 14626
    .faraddr ObjData_16 + 14652
    .faraddr ObjData_16 + 14674
    .faraddr ObjData_11 + 26218
    .faraddr ObjData_16 + 14692
    .faraddr ObjData_09 + 4966
    .faraddr ObjData_16 + 14714
    .faraddr ObjData_07 + 4280
    .faraddr ObjData_16 + 14732
    .faraddr ObjData_16 + 14754
    .faraddr ObjData_16 + 14776
    .faraddr ObjData_16 + 14692
    .faraddr ObjData_09 + 4966
    .faraddr ObjData_16 + 14802
    .faraddr ObjData_14 + 13158
    .faraddr ObjData_09 + 4820
    .faraddr ObjData_16 + 14824
    .faraddr ObjData_16 + 14846
    .faraddr ObjData_16 + 14868
    .faraddr ObjData_16 + 14674
    .faraddr ObjData_16 + 14890
    .faraddr ObjData_16 + 14912
    .faraddr ObjData_16 + 14934
    .faraddr ObjData_09 + 4820
    .faraddr ObjData_16 + 14952
    .faraddr ObjData_16 + 14970
    .faraddr ObjData_16 + 14992
    .faraddr ObjData_16 + 14674
    .faraddr ObjData_16 + 15010
    .faraddr ObjData_15 + 13454
    .faraddr ObjData_16 + 15028
    .faraddr ObjData_10 + 19286
    .faraddr ObjData_10 + 19312
    .faraddr ObjData_10 + 19338
    .faraddr ObjData_16 + 15054
    .faraddr ObjData_16 + 15080
    .faraddr ObjData_16 + 15106
    .faraddr ObjData_16 + 15124
    .faraddr ObjData_16 + 15142
    .faraddr ObjData_16 + 15160
    .faraddr ObjData_09 + 5570
    .faraddr ObjData_16 + 15178
    .faraddr ObjData_16 + 15196
    .faraddr ObjData_16 + 15218
    .faraddr ObjData_16 + 15240
    .faraddr ObjData_16 + 15266
    .faraddr ObjData_16 + 15292
    .faraddr ObjData_16 + 15318
    .faraddr ObjData_16 + 15344
    .faraddr ObjData_16 + 15370
    .faraddr ObjData_16 + 15396
    .faraddr ObjData_16 + 15418
    .faraddr ObjData_16 + 15444
    .faraddr ObjData_16 + 15470
    .faraddr ObjData_16 + 15496
    .faraddr ObjData_16 + 15522
    .faraddr ObjData_16 + 15548
    .faraddr ObjData_16 + 15574
    .faraddr ObjData_16 + 15600
    .faraddr ObjData_16 + 15626
    .faraddr ObjData_16 + 15652
    .faraddr ObjData_14 + 14104
    .faraddr ObjData_16 + 15678
    .faraddr ObjData_15 + 13454
    .faraddr ObjData_09 + 5570
    .faraddr ObjData_16 + 14912
    .faraddr ObjData_16 + 14970
    .faraddr ObjData_16 + 15700
    .faraddr ObjData_16 + 15742
    .faraddr ObjData_16 + 15784
    .faraddr ObjData_16 + 15810
    .faraddr ObjData_16 + 15832
    .faraddr ObjData_16 + 15858
    .faraddr ObjData_16 + 15880
    .faraddr ObjData_16 + 15906
    .faraddr ObjData_16 + 15928
    .faraddr ObjData_16 + 15958
    .faraddr ObjData_14 + 14428
    .faraddr ObjData_16 + 15980
    .faraddr ObjData_16 + 16002
    .faraddr ObjData_09 + 6478
    .faraddr ObjData_16 + 16024
    .faraddr ObjData_09 + 6478
    .faraddr ObjData_16 + 16024
    .faraddr ObjData_16 + 16042
    .faraddr ObjData_16 + 16064
    .faraddr ObjData_16 + 16086
    .faraddr ObjData_16 + 16152
    .faraddr ObjData_16 + 16166
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 16192
    .faraddr ObjData_16 + 16206
    .faraddr 0
    .faraddr ObjData_16 + 16232
    .faraddr ObjData_16 + 16286
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 16304
    .faraddr ObjData_16 + 16338
    .faraddr ObjData_16 + 16372
    .faraddr ObjData_16 + 16402
    .faraddr ObjData_16 + 16432
    .faraddr ObjData_16 + 16462
    .faraddr ObjData_16 + 16528
    .faraddr ObjData_16 + 16586
    .faraddr ObjData_16 + 16632
    .faraddr ObjData_16 + 16674
    .faraddr ObjData_16 + 16712
    .faraddr ObjData_16 + 16778
    .faraddr ObjData_16 + 16840
    .faraddr ObjData_16 + 16894
    .faraddr ObjData_16 + 16940
    .faraddr ObjData_16 + 16958
    .faraddr ObjData_16 + 16972
    .faraddr ObjData_16 + 17002
    .faraddr ObjData_16 + 17020
    .faraddr ObjData_16 + 17070
    .faraddr ObjData_16 + 17096
    .faraddr ObjData_16 + 17114
    .faraddr ObjData_16 + 17132
    .faraddr ObjData_16 + 17158
    .faraddr ObjData_16 + 17196
    .faraddr ObjData_16 + 17226
    .faraddr ObjData_16 + 17236
    .faraddr ObjData_16 + 17246
    .faraddr ObjData_16 + 17252
    .faraddr ObjData_16 + 17278
    .faraddr ObjData_16 + 17304
    .faraddr ObjData_16 + 17330
    .faraddr ObjData_16 + 17356
    .faraddr ObjData_16 + 17382
    .faraddr ObjData_16 + 17408
    .faraddr ObjData_16 + 17426
    .faraddr ObjData_16 + 17440
    .faraddr ObjData_16 + 17458
    .faraddr ObjData_16 + 17476
    .faraddr ObjData_16 + 17494
    .faraddr ObjData_16 + 17520
    .faraddr ObjData_16 + 17542
    .faraddr ObjData_16 + 17560
    .faraddr ObjData_16 + 17610
    .faraddr ObjData_16 + 17660
    .faraddr ObjData_16 + 17706
    .faraddr ObjData_16 + 17740
    .faraddr ObjData_16 + 17778
    .faraddr ObjData_16 + 17844
    .faraddr ObjData_16 + 17894
    .faraddr ObjData_16 + 17952
    .faraddr ObjData_16 + 18018
    .faraddr ObjData_16 + 18044
    .faraddr ObjData_16 + 18070
    .faraddr ObjData_16 + 18124
    .faraddr ObjData_16 + 18182
    .faraddr ObjData_16 + 18236
    .faraddr ObjData_16 + 18302
    .faraddr ObjData_16 + 18360
    .faraddr ObjData_16 + 18422

ObjProfile_43:                                  ; ('secret', 138, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 19877
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 25083
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_04 + 25344
    .faraddr ObjData_16 + 19504                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_16 + 21440                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_43
    .byte 188                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 967                         ; PH_NIDS
    .faraddr ObjData_16 + 26014                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_43
ObjLists_43:
    .faraddr ObjData_16 + 22558
    .faraddr ObjData_16 + 22558
    .faraddr ObjData_16 + 22572
    .faraddr ObjData_16 + 22590
    .faraddr ObjData_16 + 22608
    .faraddr ObjData_16 + 22622
    .faraddr ObjData_16 + 22636
    .faraddr ObjData_16 + 22650
    .faraddr ObjData_16 + 22664
    .faraddr ObjData_16 + 22678
    .faraddr ObjData_16 + 22692
    .faraddr ObjData_16 + 22710
    .faraddr ObjData_06 + 28830
    .faraddr ObjData_11 + 26080
    .faraddr ObjData_16 + 22728
    .faraddr ObjData_16 + 22746
    .faraddr ObjData_16 + 22764
    .faraddr ObjData_16 + 22782
    .faraddr ObjData_08 + 28898
    .faraddr ObjData_06 + 28928
    .faraddr ObjData_13 + 11098
    .faraddr ObjData_16 + 22796
    .faraddr ObjData_14 + 31574
    .faraddr ObjData_16 + 22814
    .faraddr ObjData_16 + 22828
    .faraddr ObjData_14 + 7146
    .faraddr ObjData_16 + 22846
    .faraddr ObjData_13 + 11180
    .faraddr ObjData_16 + 22860
    .faraddr ObjData_16 + 22882
    .faraddr ObjData_16 + 22900
    .faraddr ObjData_16 + 22918
    .faraddr ObjData_09 + 12420
    .faraddr ObjData_09 + 12438
    .faraddr ObjData_08 + 20318
    .faraddr ObjData_08 + 20336
    .faraddr ObjData_16 + 22932
    .faraddr ObjData_16 + 22958
    .faraddr ObjData_16 + 22976
    .faraddr ObjData_16 + 22986
    .faraddr ObjData_16 + 22996
    .faraddr ObjData_16 + 23010
    .faraddr ObjData_10 + 27670
    .faraddr ObjData_10 + 27684
    .faraddr ObjData_16 + 23024
    .faraddr ObjData_16 + 23050
    .faraddr ObjData_16 + 23064
    .faraddr ObjData_16 + 23078
    .faraddr ObjData_12 + 3862
    .faraddr ObjData_16 + 23092
    .faraddr ObjData_16 + 23114
    .faraddr ObjData_16 + 4256
    .faraddr ObjData_08 + 20336
    .faraddr ObjData_16 + 23136
    .faraddr ObjData_16 + 23158
    .faraddr ObjData_16 + 23180
    .faraddr ObjData_16 + 23202
    .faraddr ObjData_16 + 23216
    .faraddr ObjData_16 + 23230
    .faraddr ObjData_16 + 23240
    .faraddr ObjData_16 + 23274
    .faraddr ObjData_16 + 23288
    .faraddr ObjData_16 + 23298
    .faraddr ObjData_13 + 11632
    .faraddr ObjData_16 + 23308
    .faraddr ObjData_16 + 23330
    .faraddr ObjData_16 + 23352
    .faraddr ObjData_16 + 23374
    .faraddr ObjData_16 + 23396
    .faraddr ObjData_16 + 23418
    .faraddr ObjData_16 + 23432
    .faraddr ObjData_16 + 23432
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 22882
    .faraddr ObjData_09 + 12438
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23520
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23586
    .faraddr ObjData_16 + 23624
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23690
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23756
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 23458
    .faraddr ObjData_16 + 23458
    .faraddr 0
    .faraddr ObjData_16 + 23822
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 23888
    .faraddr ObjData_16 + 23922
    .faraddr ObjData_16 + 23956
    .faraddr ObjData_16 + 23986
    .faraddr ObjData_16 + 24016
    .faraddr ObjData_16 + 24046
    .faraddr ObjData_16 + 24112
    .faraddr ObjData_16 + 24170
    .faraddr ObjData_16 + 24216
    .faraddr ObjData_16 + 24258
    .faraddr ObjData_16 + 24296
    .faraddr ObjData_16 + 24362
    .faraddr ObjData_16 + 24424
    .faraddr ObjData_16 + 24478
    .faraddr ObjData_16 + 24524
    .faraddr ObjData_16 + 24542
    .faraddr ObjData_16 + 24556
    .faraddr ObjData_16 + 24586
    .faraddr ObjData_16 + 24604
    .faraddr ObjData_16 + 24654
    .faraddr ObjData_16 + 24680
    .faraddr ObjData_16 + 24698
    .faraddr ObjData_16 + 24716
    .faraddr ObjData_16 + 24742
    .faraddr ObjData_16 + 24780
    .faraddr ObjData_16 + 24810
    .faraddr ObjData_16 + 24820
    .faraddr ObjData_16 + 24830
    .faraddr ObjData_16 + 24836
    .faraddr ObjData_16 + 24862
    .faraddr ObjData_16 + 24888
    .faraddr ObjData_16 + 24914
    .faraddr ObjData_16 + 24940
    .faraddr ObjData_16 + 24966
    .faraddr ObjData_16 + 24992
    .faraddr ObjData_16 + 25010
    .faraddr ObjData_16 + 25024
    .faraddr ObjData_16 + 25042
    .faraddr ObjData_16 + 25060
    .faraddr ObjData_16 + 25078
    .faraddr ObjData_16 + 25104
    .faraddr ObjData_16 + 25126
    .faraddr ObjData_16 + 25144
    .faraddr ObjData_16 + 25194
    .faraddr ObjData_16 + 25244
    .faraddr ObjData_16 + 25290
    .faraddr ObjData_16 + 25324
    .faraddr ObjData_16 + 25362
    .faraddr ObjData_16 + 17844
    .faraddr ObjData_16 + 25428
    .faraddr ObjData_16 + 25486
    .faraddr ObjData_16 + 25552
    .faraddr ObjData_16 + 25578
    .faraddr ObjData_16 + 25604
    .faraddr ObjData_16 + 25658
    .faraddr ObjData_16 + 25716
    .faraddr ObjData_16 + 25770
    .faraddr ObjData_16 + 25836
    .faraddr ObjData_16 + 25894
    .faraddr ObjData_16 + 25956

ObjProfile_44:                                  ; ('secret', 140, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 23548
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 29246
    .faraddr ObjData_02 + 29301
    .faraddr ObjData_03 + 0
    .faraddr ObjData_16 + 27038                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_16 + 28914                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_44
    .byte 169                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 937                         ; PH_NIDS
    .faraddr ObjData_11 + 21134                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_44
ObjLists_44:
    .faraddr ObjData_16 + 3796
    .faraddr ObjData_16 + 3796
    .faraddr ObjData_13 + 4032
    .faraddr ObjData_13 + 4054
    .faraddr ObjData_10 + 18734
    .faraddr ObjData_10 + 18756
    .faraddr ObjData_16 + 3818
    .faraddr ObjData_16 + 3836
    .faraddr ObjData_16 + 3854
    .faraddr ObjData_16 + 3880
    .faraddr ObjData_16 + 3902
    .faraddr ObjData_16 + 3920
    .faraddr ObjData_14 + 23828
    .faraddr ObjData_16 + 3942
    .faraddr ObjData_15 + 13242
    .faraddr ObjData_16 + 3960
    .faraddr ObjData_16 + 3982
    .faraddr ObjData_16 + 4004
    .faraddr ObjData_16 + 4026
    .faraddr ObjData_14 + 23828
    .faraddr ObjData_16 + 3942
    .faraddr ObjData_16 + 4052
    .faraddr ObjData_12 + 3702
    .faraddr ObjData_16 + 3818
    .faraddr ObjData_08 + 4338
    .faraddr ObjData_16 + 4074
    .faraddr ObjData_16 + 4096
    .faraddr ObjData_16 + 3902
    .faraddr ObjData_16 + 4118
    .faraddr ObjData_16 + 4140
    .faraddr ObjData_16 + 4162
    .faraddr ObjData_16 + 3818
    .faraddr ObjData_16 + 4180
    .faraddr ObjData_16 + 4198
    .faraddr ObjData_16 + 4220
    .faraddr ObjData_16 + 3902
    .faraddr ObjData_16 + 4238
    .faraddr ObjData_07 + 4588
    .faraddr ObjData_13 + 17740
    .faraddr ObjData_15 + 6764
    .faraddr ObjData_16 + 4256
    .faraddr ObjData_10 + 27830
    .faraddr ObjData_16 + 4282
    .faraddr ObjData_16 + 4308
    .faraddr ObjData_16 + 4334
    .faraddr ObjData_16 + 4352
    .faraddr ObjData_16 + 4370
    .faraddr ObjData_16 + 4388
    .faraddr ObjData_16 + 4406
    .faraddr ObjData_08 + 4728
    .faraddr ObjData_16 + 4424
    .faraddr ObjData_16 + 4446
    .faraddr ObjData_16 + 4468
    .faraddr ObjData_16 + 4494
    .faraddr ObjData_16 + 4520
    .faraddr ObjData_16 + 4546
    .faraddr ObjData_16 + 4572
    .faraddr ObjData_16 + 4598
    .faraddr ObjData_16 + 4624
    .faraddr ObjData_16 + 4646
    .faraddr ObjData_16 + 4672
    .faraddr ObjData_16 + 4698
    .faraddr ObjData_16 + 4724
    .faraddr ObjData_16 + 4750
    .faraddr ObjData_16 + 4776
    .faraddr ObjData_16 + 4802
    .faraddr ObjData_16 + 4828
    .faraddr ObjData_16 + 4854
    .faraddr ObjData_16 + 4880
    .faraddr ObjData_16 + 4906
    .faraddr ObjData_13 + 5152
    .faraddr ObjData_07 + 4588
    .faraddr ObjData_16 + 4406
    .faraddr ObjData_16 + 4140
    .faraddr ObjData_16 + 4198
    .faraddr ObjData_16 + 4928
    .faraddr ObjData_16 + 4970
    .faraddr ObjData_16 + 5012
    .faraddr ObjData_14 + 24938
    .faraddr ObjData_16 + 5038
    .faraddr ObjData_16 + 5064
    .faraddr ObjData_16 + 5086
    .faraddr ObjData_16 + 5112
    .faraddr ObjData_16 + 5134
    .faraddr ObjData_16 + 5164
    .faraddr ObjData_16 + 5186
    .faraddr ObjData_13 + 5454
    .faraddr ObjData_16 + 5208
    .faraddr ObjData_16 + 5230
    .faraddr ObjData_16 + 5248
    .faraddr ObjData_16 + 5230
    .faraddr ObjData_16 + 5248
    .faraddr ObjData_16 + 5266
    .faraddr ObjData_16 + 5288
    .faraddr ObjData_16 + 5310
    .faraddr ObjData_16 + 5376
    .faraddr ObjData_16 + 5390
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 5416
    .faraddr ObjData_16 + 5430
    .faraddr 0
    .faraddr ObjData_16 + 5456
    .faraddr ObjData_16 + 5510
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 5528
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 14650
    .faraddr ObjData_16 + 30064
    .faraddr ObjData_16 + 30094
    .faraddr ObjData_16 + 30128
    .faraddr ObjData_16 + 30178
    .faraddr ObjData_16 + 30228
    .faraddr ObjData_16 + 30278
    .faraddr ObjData_16 + 30324
    .faraddr ObjData_16 + 30354
    .faraddr ObjData_16 + 30388
    .faraddr ObjData_16 + 30426
    .faraddr ObjData_16 + 30464
    .faraddr ObjData_16 + 30506
    .faraddr ObjData_16 + 30544
    .faraddr ObjData_16 + 30594
    .faraddr ObjData_16 + 30644
    .faraddr ObjData_16 + 30686
    .faraddr ObjData_16 + 30736
    .faraddr ObjData_16 + 30766
    .faraddr ObjData_16 + 30800
    .faraddr ObjData_16 + 30830
    .faraddr ObjData_16 + 30864
    .faraddr ObjData_16 + 30898
    .faraddr ObjData_16 + 30944
    .faraddr ObjData_16 + 30982
    .faraddr ObjData_16 + 31028
    .faraddr ObjData_16 + 31062
    .faraddr ObjData_16 + 31096
    .faraddr ObjData_16 + 31130
    .faraddr ObjData_16 + 31172
    .faraddr ObjData_16 + 31214
    .faraddr ObjData_16 + 31240
    .faraddr ObjData_16 + 31266
    .faraddr ObjData_16 + 31266
    .faraddr ObjData_16 + 31300
    .faraddr ObjData_16 + 31330

ObjProfile_45:                                  ; ('secret', 140, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 23548
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 29246
    .faraddr ObjData_02 + 29301
    .faraddr ObjData_03 + 0
    .faraddr ObjData_17 + 0                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 1742                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_45
    .byte 169                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 870                         ; PH_NIDS
    .faraddr ObjData_11 + 29356                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_45
ObjLists_45:
    .faraddr ObjData_16 + 8862
    .faraddr ObjData_16 + 8862
    .faraddr ObjData_16 + 8876
    .faraddr ObjData_16 + 8894
    .faraddr ObjData_16 + 8912
    .faraddr ObjData_16 + 8926
    .faraddr ObjData_16 + 8940
    .faraddr ObjData_16 + 8954
    .faraddr ObjData_16 + 8968
    .faraddr ObjData_16 + 8982
    .faraddr ObjData_16 + 8996
    .faraddr ObjData_16 + 9014
    .faraddr ObjData_07 + 25928
    .faraddr ObjData_07 + 11252
    .faraddr ObjData_16 + 9032
    .faraddr ObjData_16 + 9050
    .faraddr ObjData_16 + 9068
    .faraddr ObjData_16 + 9086
    .faraddr ObjData_16 + 9100
    .faraddr ObjData_16 + 9114
    .faraddr ObjData_16 + 9132
    .faraddr ObjData_16 + 9150
    .faraddr ObjData_11 + 9130
    .faraddr ObjData_16 + 9168
    .faraddr ObjData_16 + 9182
    .faraddr ObjData_15 + 13228
    .faraddr ObjData_09 + 27044
    .faraddr ObjData_16 + 9200
    .faraddr ObjData_16 + 9214
    .faraddr ObjData_16 + 9236
    .faraddr ObjData_16 + 9254
    .faraddr ObjData_16 + 9272
    .faraddr ObjData_07 + 26186
    .faraddr ObjData_16 + 9286
    .faraddr ObjData_16 + 9304
    .faraddr ObjData_16 + 9322
    .faraddr ObjData_16 + 9340
    .faraddr ObjData_16 + 9366
    .faraddr ObjData_14 + 18622
    .faraddr ObjData_16 + 9384
    .faraddr ObjData_11 + 26488
    .faraddr ObjData_16 + 9394
    .faraddr ObjData_12 + 12612
    .faraddr ObjData_16 + 9408
    .faraddr ObjData_16 + 9422
    .faraddr ObjData_16 + 9448
    .faraddr ObjData_16 + 9462
    .faraddr ObjData_16 + 9476
    .faraddr ObjData_16 + 9490
    .faraddr ObjData_16 + 9508
    .faraddr ObjData_16 + 9530
    .faraddr ObjData_09 + 5376
    .faraddr ObjData_16 + 9322
    .faraddr ObjData_16 + 9552
    .faraddr ObjData_16 + 9574
    .faraddr ObjData_16 + 9596
    .faraddr ObjData_16 + 9618
    .faraddr ObjData_16 + 9632
    .faraddr ObjData_16 + 9646
    .faraddr ObjData_16 + 9656
    .faraddr ObjData_16 + 9690
    .faraddr ObjData_14 + 18926
    .faraddr ObjData_14 + 18936
    .faraddr ObjData_16 + 9704
    .faraddr ObjData_16 + 9714
    .faraddr ObjData_16 + 9736
    .faraddr ObjData_16 + 9758
    .faraddr ObjData_16 + 9780
    .faraddr ObjData_16 + 9802
    .faraddr ObjData_16 + 9824
    .faraddr ObjData_16 + 9838
    .faraddr ObjData_16 + 9838
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9236
    .faraddr ObjData_16 + 9286
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9926
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9992
    .faraddr ObjData_16 + 10030
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 10096
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 10162
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 9864
    .faraddr ObjData_16 + 9864
    .faraddr 0
    .faraddr ObjData_16 + 10228
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 10294
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 10328
    .faraddr ObjData_17 + 2892
    .faraddr ObjData_17 + 2922
    .faraddr ObjData_17 + 2956
    .faraddr ObjData_17 + 3006
    .faraddr ObjData_17 + 3056
    .faraddr ObjData_17 + 3106
    .faraddr ObjData_17 + 3152
    .faraddr ObjData_17 + 3182
    .faraddr ObjData_17 + 3216
    .faraddr ObjData_17 + 3254
    .faraddr ObjData_17 + 3292
    .faraddr ObjData_17 + 3334
    .faraddr ObjData_17 + 3372
    .faraddr ObjData_17 + 3422
    .faraddr ObjData_17 + 3472
    .faraddr ObjData_17 + 3514
    .faraddr ObjData_17 + 3564
    .faraddr ObjData_17 + 3594
    .faraddr ObjData_17 + 3628
    .faraddr ObjData_17 + 3658
    .faraddr ObjData_17 + 3692
    .faraddr ObjData_17 + 3726
    .faraddr ObjData_17 + 3772
    .faraddr ObjData_17 + 3810
    .faraddr ObjData_17 + 3856
    .faraddr ObjData_17 + 3890
    .faraddr ObjData_17 + 3924
    .faraddr ObjData_17 + 3958
    .faraddr ObjData_17 + 4000
    .faraddr ObjData_17 + 4042
    .faraddr ObjData_17 + 4068
    .faraddr ObjData_17 + 4094
    .faraddr ObjData_17 + 4094
    .faraddr ObjData_17 + 4128
    .faraddr ObjData_17 + 4158

ObjProfile_46:                                  ; ('secret', 142, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_00 + 2061
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 26080
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_17 + 4184                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 5380                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_46
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 597                         ; PH_NIDS
    .faraddr ObjData_17 + 8216                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_46
ObjLists_46:
    .faraddr ObjData_08 + 3388
    .faraddr ObjData_08 + 3388
    .faraddr ObjData_17 + 6422
    .faraddr ObjData_06 + 19890
    .faraddr ObjData_06 + 19912
    .faraddr ObjData_06 + 19934
    .faraddr ObjData_17 + 6444
    .faraddr ObjData_09 + 19082
    .faraddr ObjData_12 + 28478
    .faraddr ObjData_17 + 6462
    .faraddr ObjData_17 + 6484
    .faraddr ObjData_17 + 6502
    .faraddr ObjData_07 + 3918
    .faraddr ObjData_17 + 6524
    .faraddr ObjData_09 + 19202
    .faraddr ObjData_07 + 17818
    .faraddr ObjData_17 + 6542
    .faraddr ObjData_17 + 6564
    .faraddr ObjData_17 + 6586
    .faraddr ObjData_07 + 3918
    .faraddr ObjData_17 + 6524
    .faraddr ObjData_17 + 6612
    .faraddr ObjData_17 + 6634
    .faraddr ObjData_17 + 6444
    .faraddr ObjData_17 + 6656
    .faraddr ObjData_17 + 6678
    .faraddr ObjData_17 + 6700
    .faraddr ObjData_17 + 6484
    .faraddr ObjData_17 + 6722
    .faraddr ObjData_17 + 6744
    .faraddr ObjData_17 + 6766
    .faraddr ObjData_17 + 6444
    .faraddr ObjData_17 + 6784
    .faraddr ObjData_17 + 6802
    .faraddr ObjData_17 + 6824
    .faraddr ObjData_17 + 6484
    .faraddr ObjData_17 + 6842
    .faraddr ObjData_08 + 20168
    .faraddr ObjData_17 + 6860
    .faraddr ObjData_17 + 6886
    .faraddr ObjData_06 + 29152
    .faraddr ObjData_17 + 6912
    .faraddr ObjData_17 + 6938
    .faraddr ObjData_17 + 6964
    .faraddr ObjData_17 + 6990
    .faraddr ObjData_17 + 7008
    .faraddr ObjData_17 + 7026
    .faraddr ObjData_17 + 7044
    .faraddr ObjData_07 + 26348
    .faraddr ObjData_09 + 19728
    .faraddr ObjData_17 + 7062
    .faraddr ObjData_17 + 7084
    .faraddr ObjData_17 + 7106
    .faraddr ObjData_17 + 7132
    .faraddr ObjData_17 + 7158
    .faraddr ObjData_17 + 7184
    .faraddr ObjData_17 + 7210
    .faraddr ObjData_17 + 7236
    .faraddr ObjData_17 + 7262
    .faraddr ObjData_17 + 7284
    .faraddr ObjData_17 + 7310
    .faraddr ObjData_17 + 7336
    .faraddr ObjData_17 + 7362
    .faraddr ObjData_17 + 7388
    .faraddr ObjData_17 + 7414
    .faraddr ObjData_17 + 7440
    .faraddr ObjData_17 + 7466
    .faraddr ObjData_17 + 7492
    .faraddr ObjData_17 + 7518
    .faraddr ObjData_17 + 7544
    .faraddr ObjData_17 + 7566
    .faraddr ObjData_08 + 20168
    .faraddr ObjData_07 + 26348
    .faraddr ObjData_17 + 6744
    .faraddr ObjData_17 + 6802
    .faraddr ObjData_17 + 7588
    .faraddr ObjData_17 + 7630
    .faraddr ObjData_17 + 7672
    .faraddr ObjData_07 + 5256
    .faraddr ObjData_17 + 7698
    .faraddr ObjData_17 + 7724
    .faraddr ObjData_17 + 7746
    .faraddr ObjData_17 + 7772
    .faraddr ObjData_17 + 7794
    .faraddr ObjData_17 + 7824
    .faraddr ObjData_13 + 5152
    .faraddr ObjData_13 + 5174
    .faraddr ObjData_17 + 7846
    .faraddr ObjData_17 + 7868
    .faraddr ObjData_09 + 20592
    .faraddr ObjData_17 + 7868
    .faraddr ObjData_09 + 20592
    .faraddr ObjData_17 + 7886
    .faraddr ObjData_17 + 7908
    .faraddr ObjData_17 + 7930
    .faraddr ObjData_17 + 7996
    .faraddr ObjData_17 + 8010
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_17 + 8036
    .faraddr ObjData_17 + 8050
    .faraddr 0
    .faraddr ObjData_17 + 8076
    .faraddr ObjData_17 + 8130
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_17 + 8148
    .faraddr ObjData_17 + 8182

ObjProfile_47:                                  ; ('secret', 142, 1)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_00 + 14603
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 26080
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_17 + 9240                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 10294                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_47
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 526                         ; PH_NIDS
    .faraddr ObjData_17 + 11354                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_47
ObjLists_47:
    .faraddr ObjData_09 + 26422
    .faraddr ObjData_09 + 26422
    .faraddr ObjData_09 + 26436
    .faraddr ObjData_09 + 26454
    .faraddr ObjData_09 + 26472
    .faraddr ObjData_09 + 26486
    .faraddr ObjData_09 + 26500
    .faraddr ObjData_09 + 26514
    .faraddr ObjData_09 + 26528
    .faraddr ObjData_09 + 26542
    .faraddr ObjData_09 + 26556
    .faraddr ObjData_09 + 26574
    .faraddr ObjData_09 + 26592
    .faraddr ObjData_08 + 28560
    .faraddr ObjData_09 + 26610
    .faraddr ObjData_09 + 26628
    .faraddr ObjData_09 + 26646
    .faraddr ObjData_09 + 26664
    .faraddr ObjData_09 + 26678
    .faraddr ObjData_09 + 26692
    .faraddr ObjData_09 + 26710
    .faraddr ObjData_09 + 26728
    .faraddr ObjData_09 + 26746
    .faraddr ObjData_09 + 26760
    .faraddr ObjData_09 + 26774
    .faraddr ObjData_09 + 26792
    .faraddr ObjData_09 + 26806
    .faraddr ObjData_09 + 26820
    .faraddr ObjData_09 + 26834
    .faraddr ObjData_09 + 26856
    .faraddr ObjData_09 + 26874
    .faraddr ObjData_09 + 26892
    .faraddr ObjData_06 + 20164
    .faraddr ObjData_07 + 25928
    .faraddr ObjData_07 + 25946
    .faraddr ObjData_09 + 26906
    .faraddr ObjData_09 + 26924
    .faraddr ObjData_09 + 26950
    .faraddr ObjData_09 + 26968
    .faraddr ObjData_09 + 26978
    .faraddr ObjData_09 + 26988
    .faraddr ObjData_09 + 27002
    .faraddr ObjData_09 + 27016
    .faraddr ObjData_09 + 12288
    .faraddr ObjData_08 + 20116
    .faraddr ObjData_09 + 27030
    .faraddr ObjData_09 + 27044
    .faraddr ObjData_09 + 27058
    .faraddr ObjData_07 + 11510
    .faraddr ObjData_09 + 27072
    .faraddr ObjData_09 + 27094
    .faraddr ObjData_09 + 27116
    .faraddr ObjData_09 + 26906
    .faraddr ObjData_09 + 27142
    .faraddr ObjData_09 + 27164
    .faraddr ObjData_09 + 27186
    .faraddr ObjData_09 + 27208
    .faraddr ObjData_09 + 27222
    .faraddr ObjData_09 + 27236
    .faraddr ObjData_09 + 27246
    .faraddr ObjData_09 + 27280
    .faraddr ObjData_09 + 27294
    .faraddr ObjData_09 + 27304
    .faraddr ObjData_09 + 27314
    .faraddr ObjData_09 + 27324
    .faraddr ObjData_09 + 27346
    .faraddr ObjData_09 + 27368
    .faraddr ObjData_09 + 27390
    .faraddr ObjData_09 + 27412
    .faraddr ObjData_09 + 27434
    .faraddr ObjData_09 + 27448
    .faraddr ObjData_09 + 27448
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 26856
    .faraddr ObjData_07 + 25928
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27536
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27602
    .faraddr ObjData_09 + 27640
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27706
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 13080
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 27474
    .faraddr ObjData_09 + 27474
    .faraddr 0
    .faraddr ObjData_09 + 27772
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_17 + 8148
    .faraddr ObjData_17 + 11320

ObjProfile_48:                                  ; ('scene', 0, 0)
    .faraddr ObjData_00 + 0
    .faraddr ObjData_04 + 27853
    .faraddr 0
    .faraddr ObjData_05 + 0
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_05 + 4268
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_17 + 12378                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 13032                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 326                         ; PH_NIDS
    .faraddr ObjData_17 + 14338                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_48

ObjProfile_49:                                  ; ('scene', 1, 0)
    .faraddr ObjData_00 + 13173
    .faraddr ObjData_05 + 6939
    .faraddr 0
    .faraddr ObjData_05 + 6983
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_05 + 11251
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_17 + 15362                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 16032                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 334                         ; PH_NIDS
    .faraddr ObjData_17 + 17370                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_49

ObjProfile_50:                                  ; ('scene', 2, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_17 + 18394                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 19202                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 403                         ; PH_NIDS
    .faraddr ObjData_17 + 20844                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_50

ObjProfile_51:                                  ; ('scene', 3, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 20860
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_17 + 21868                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 22132                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 131                         ; PH_NIDS
    .faraddr ObjData_17 + 22658                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_51

ObjProfile_52:                                  ; ('scene', 4, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_17 + 23682                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 24502                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 409                         ; PH_NIDS
    .faraddr ObjData_17 + 20844                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_52

ObjProfile_53:                                  ; ('scene', 7, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 22306
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_17 + 26140                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 26880                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 369                         ; PH_NIDS
    .faraddr ObjData_17 + 28358                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_53

ObjProfile_54:                                  ; ('scene', 8, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_17 + 29382                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 30202                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 409                         ; PH_NIDS
    .faraddr ObjData_17 + 20844                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_54

ObjProfile_55:                                  ; ('scene', 10, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 0                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 808                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 403                         ; PH_NIDS
    .faraddr ObjData_17 + 20844                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_55

ObjProfile_56:                                  ; ('scene', 11, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 25621
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 2446                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 2844                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 198                         ; PH_NIDS
    .faraddr ObjData_18 + 3638                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_56

ObjProfile_57:                                  ; ('scene', 12, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 4662                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 5476                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 406                         ; PH_NIDS
    .faraddr ObjData_17 + 20844                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_57

ObjProfile_58:                                  ; ('scene', 13, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 26260
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 7110                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 7854                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 371                         ; PH_NIDS
    .faraddr ObjData_18 + 9340                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_58

ObjProfile_59:                                  ; ('scene', 14, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 10364                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 11184                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 409                         ; PH_NIDS
    .faraddr ObjData_17 + 20844                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_59

ObjProfile_60:                                  ; ('scene', 15, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 0
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 12826                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 13400                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 286                         ; PH_NIDS
    .faraddr ObjData_18 + 14546                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_60

ObjProfile_61:                                  ; ('scene', 18, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 6685
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 9429
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10659
    .faraddr ObjData_18 + 15570                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 15990                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 209                         ; PH_NIDS
    .faraddr ObjData_18 + 17460                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_61

ObjProfile_62:                                  ; ('scene', 21, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 16074
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 19055
    .faraddr ObjData_00 + 20547
    .faraddr ObjData_00 + 21285
    .faraddr ObjData_18 + 18484                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 18960                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 237                         ; PH_NIDS
    .faraddr ObjData_18 + 20022                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_62

ObjProfile_63:                                  ; ('scene', 24, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 20727
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 24802
    .faraddr ObjData_03 + 24863
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 21046                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 21572                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 262                         ; PH_NIDS
    .faraddr ObjData_18 + 22862                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_63

ObjProfile_64:                                  ; ('scene', 27, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 25189
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 24802
    .faraddr ObjData_03 + 27250
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 23886                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 24506                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 309                         ; PH_NIDS
    .faraddr ObjData_18 + 25884                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_64

ObjProfile_65:                                  ; ('scene', 30, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 26448
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 29614
    .faraddr ObjData_00 + 30215
    .faraddr ObjData_00 + 30887
    .faraddr ObjData_18 + 26908                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 27398                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 244                         ; PH_NIDS
    .faraddr ObjData_18 + 28504                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_65

ObjProfile_66:                                  ; ('scene', 33, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 27682
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 28868
    .faraddr ObjData_03 + 29080
    .faraddr ObjData_03 + 30158
    .faraddr ObjData_18 + 29528                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 29906                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 188                         ; PH_NIDS
    .faraddr ObjData_19 + 0                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_66

ObjProfile_67:                                  ; ('scene', 36, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 3898
    .faraddr ObjData_01 + 4805
    .faraddr ObjData_01 + 5283
    .faraddr ObjData_19 + 1024                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 1254                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 114                         ; PH_NIDS
    .faraddr ObjData_19 + 2340                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 1                               ; PH_RES: every cell resident (method R)
.global ObjProfile_67

ObjProfile_68:                                  ; ('scene', 39, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 2794
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_04 + 2898
    .faraddr ObjData_19 + 3364                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 3876                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 255                         ; PH_NIDS
    .faraddr ObjData_19 + 5002                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_68

ObjProfile_69:                                  ; ('scene', 42, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 8582
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 16900
    .faraddr ObjData_01 + 17832
    .faraddr ObjData_01 + 8582
    .faraddr ObjData_19 + 6026                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 6376                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 174                         ; PH_NIDS
    .faraddr ObjData_19 + 7678                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_69

ObjProfile_70:                                  ; ('scene', 45, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 3847
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 8548
    .faraddr ObjData_04 + 8765
    .faraddr ObjData_04 + 9104
    .faraddr ObjData_19 + 8702                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 9280                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 288                         ; PH_NIDS
    .faraddr ObjData_19 + 10546                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_70

ObjProfile_71:                                  ; ('scene', 48, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 18464
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 22093
    .faraddr ObjData_01 + 23004
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_19 + 11570                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 12086                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 257                         ; PH_NIDS
    .faraddr ObjData_19 + 13244                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_71

ObjProfile_72:                                  ; ('scene', 51, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 9230
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 10602
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_19 + 14268                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 14752                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 241                         ; PH_NIDS
    .faraddr ObjData_19 + 15822                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_72

ObjProfile_73:                                  ; ('scene', 54, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 23018
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 26100
    .faraddr ObjData_01 + 27996
    .faraddr ObjData_01 + 28064
    .faraddr ObjData_19 + 16846                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 17256                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 204                         ; PH_NIDS
    .faraddr ObjData_19 + 18606                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_73

ObjProfile_74:                                  ; ('scene', 57, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 10676
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 8548
    .faraddr ObjData_04 + 8765
    .faraddr ObjData_04 + 15856
    .faraddr ObjData_19 + 19630                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 19794                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 81                         ; PH_NIDS
    .faraddr ObjData_19 + 21268                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 1                               ; PH_RES: every cell resident (method R)
.global ObjProfile_74

ObjProfile_75:                                  ; ('scene', 60, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 2207
    .faraddr ObjData_02 + 3249
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_19 + 22292                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 22460                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 83                         ; PH_NIDS
    .faraddr ObjData_19 + 23634                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 1                               ; PH_RES: every cell resident (method R)
.global ObjProfile_75

ObjProfile_76:                                  ; ('scene', 63, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 17417
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 18959
    .faraddr ObjData_03 + 24863
    .faraddr ObjData_04 + 19051
    .faraddr ObjData_19 + 24658                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 25174                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 257                         ; PH_NIDS
    .faraddr ObjData_19 + 26308                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_76

ObjProfile_77:                                  ; ('scene', 66, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 3485
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 9612
    .faraddr ObjData_02 + 10560
    .faraddr ObjData_02 + 11765
    .faraddr ObjData_19 + 27332                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 27880                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 273                         ; PH_NIDS
    .faraddr ObjData_19 + 29094                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_77

ObjProfile_78:                                  ; ('scene', 69, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 19877
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 25083
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_04 + 25344
    .faraddr ObjData_19 + 30118                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 30648                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 264                         ; PH_NIDS
    .faraddr ObjData_20 + 0                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_78

ObjProfile_79:                                  ; ('scene', 72, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 14053
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 16762
    .faraddr ObjData_02 + 16810
    .faraddr ObjData_02 + 20727
    .faraddr ObjData_20 + 1024                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 1442                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 208                         ; PH_NIDS
    .faraddr ObjData_20 + 2384                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_79

ObjProfile_80:                                  ; ('scene', 75, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 23548
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 29246
    .faraddr ObjData_02 + 29301
    .faraddr ObjData_03 + 0
    .faraddr ObjData_20 + 3408                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 3724                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 157                         ; PH_NIDS
    .faraddr ObjData_20 + 4974                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_80

ObjProfile_81:                                  ; ('scene', 78, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 23548
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 29246
    .faraddr ObjData_02 + 29301
    .faraddr ObjData_03 + 0
    .faraddr ObjData_20 + 5998                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 6514                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 257                         ; PH_NIDS
    .faraddr ObjData_20 + 4974                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_81

ObjProfile_82:                                  ; ('scene', 81, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 2788
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 7723
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_03 + 13242
    .faraddr ObjData_20 + 7700                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 8350                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 324                         ; PH_NIDS
    .faraddr ObjData_20 + 9800                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_82

ObjProfile_83:                                  ; ('scene', 84, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 26080
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_20 + 10824                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 11216                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 195                         ; PH_NIDS
    .faraddr ObjData_20 + 12278                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_83

ObjProfile_84:                                  ; ('scene', 87, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 15252
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 20179
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_20 + 13302                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 13502                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 99                         ; PH_NIDS
    .faraddr ObjData_20 + 14516                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 1                               ; PH_RES: every cell resident (method R)
.global ObjProfile_84

ObjProfile_85:                                  ; ('scene', 88, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_20 + 15540                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 16100                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 279                         ; PH_NIDS
    .faraddr ObjData_17 + 20844                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_85

ObjProfile_86:                                  ; ('scene', 89, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 3648
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_20 + 17230                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 17870                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 319                         ; PH_NIDS
    .faraddr ObjData_20 + 19148                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_86

ObjProfile_87:                                  ; ('scene', 91, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 7594
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_20 + 20172                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 20810                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 318                         ; PH_NIDS
    .faraddr ObjData_20 + 22084                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_87

ObjProfile_88:                                  ; ('scene', 92, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_20 + 23108                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 23904                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 397                         ; PH_NIDS
    .faraddr ObjData_17 + 20844                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_88

ObjProfile_89:                                  ; ('scene', 93, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 10497
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_20 + 25522                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 26152                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 314                         ; PH_NIDS
    .faraddr ObjData_20 + 27410                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_89

ObjProfile_90:                                  ; ('scene', 94, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 23548
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 29246
    .faraddr ObjData_02 + 29301
    .faraddr ObjData_03 + 0
    .faraddr ObjData_20 + 28434                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 29002                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 283                         ; PH_NIDS
    .faraddr ObjData_20 + 4974                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_90

ObjProfile_91:                                  ; ('oldcard', 0, 0)
    .faraddr ObjData_06 + 14316
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_20 + 30188                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 30190                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 0                         ; PH_NIDS
    .faraddr ObjData_20 + 30192                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_91

