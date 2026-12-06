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
    .faraddr ObjData_06 + 18568                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_0
    .byte 135                               ; PH_NLISTS
    .byte 128                               ; PH_NPIN
    .byte 4                               ; PH_TABLES
    .byte 64                              ; PH_RING
    .faraddr ObjData_06 + 23882                ; PH_PININFO: mask (bit t = table t+1), slots in tables 1-3
    .faraddr ObjPinLoad_0
    .word 1036                         ; PH_NIDS
    .faraddr ObjData_06 + 24394                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_0
ObjLists_0:
    .faraddr ObjData_06 + 20090
    .faraddr ObjData_06 + 20090
    .faraddr ObjData_06 + 20112
    .faraddr ObjData_06 + 20134
    .faraddr ObjData_06 + 20156
    .faraddr ObjData_06 + 20178
    .faraddr ObjData_06 + 20200
    .faraddr ObjData_06 + 20218
    .faraddr ObjData_06 + 20236
    .faraddr ObjData_06 + 20262
    .faraddr ObjData_06 + 20284
    .faraddr ObjData_06 + 20302
    .faraddr ObjData_06 + 20324
    .faraddr ObjData_06 + 20346
    .faraddr ObjData_06 + 20364
    .faraddr ObjData_06 + 20382
    .faraddr ObjData_06 + 20404
    .faraddr ObjData_06 + 20426
    .faraddr ObjData_06 + 20448
    .faraddr ObjData_06 + 20324
    .faraddr ObjData_06 + 20346
    .faraddr ObjData_06 + 20474
    .faraddr ObjData_06 + 20496
    .faraddr ObjData_06 + 20200
    .faraddr ObjData_06 + 20518
    .faraddr ObjData_06 + 20540
    .faraddr ObjData_06 + 20562
    .faraddr ObjData_06 + 20284
    .faraddr ObjData_06 + 20584
    .faraddr ObjData_06 + 20606
    .faraddr ObjData_06 + 20628
    .faraddr ObjData_06 + 20200
    .faraddr ObjData_06 + 20646
    .faraddr ObjData_06 + 20664
    .faraddr ObjData_06 + 20686
    .faraddr ObjData_06 + 20284
    .faraddr ObjData_06 + 20704
    .faraddr ObjData_06 + 20722
    .faraddr ObjData_06 + 20748
    .faraddr ObjData_06 + 20774
    .faraddr ObjData_06 + 20800
    .faraddr ObjData_06 + 20826
    .faraddr ObjData_06 + 20852
    .faraddr ObjData_06 + 20878
    .faraddr ObjData_06 + 20904
    .faraddr ObjData_06 + 20922
    .faraddr ObjData_06 + 20940
    .faraddr ObjData_06 + 20958
    .faraddr ObjData_06 + 20976
    .faraddr ObjData_06 + 20994
    .faraddr ObjData_06 + 21012
    .faraddr ObjData_06 + 21034
    .faraddr ObjData_06 + 21056
    .faraddr ObjData_06 + 21082
    .faraddr ObjData_06 + 21108
    .faraddr ObjData_06 + 21134
    .faraddr ObjData_06 + 21160
    .faraddr ObjData_06 + 21186
    .faraddr ObjData_06 + 21212
    .faraddr ObjData_06 + 21234
    .faraddr ObjData_06 + 21260
    .faraddr ObjData_06 + 21286
    .faraddr ObjData_06 + 21312
    .faraddr ObjData_06 + 21338
    .faraddr ObjData_06 + 21364
    .faraddr ObjData_06 + 21390
    .faraddr ObjData_06 + 21416
    .faraddr ObjData_06 + 21442
    .faraddr ObjData_06 + 21468
    .faraddr ObjData_06 + 21494
    .faraddr ObjData_06 + 21516
    .faraddr ObjData_06 + 20722
    .faraddr ObjData_06 + 20976
    .faraddr ObjData_06 + 20606
    .faraddr ObjData_06 + 20664
    .faraddr ObjData_06 + 21538
    .faraddr ObjData_06 + 21580
    .faraddr ObjData_06 + 21622
    .faraddr ObjData_06 + 21648
    .faraddr ObjData_06 + 21670
    .faraddr ObjData_06 + 21696
    .faraddr ObjData_06 + 21718
    .faraddr ObjData_06 + 21744
    .faraddr ObjData_06 + 21766
    .faraddr ObjData_06 + 21796
    .faraddr ObjData_06 + 21818
    .faraddr ObjData_06 + 21840
    .faraddr ObjData_06 + 21862
    .faraddr ObjData_06 + 21884
    .faraddr ObjData_06 + 21902
    .faraddr ObjData_06 + 21884
    .faraddr ObjData_06 + 21902
    .faraddr ObjData_06 + 21920
    .faraddr ObjData_06 + 21942
    .faraddr ObjData_06 + 21964
    .faraddr ObjData_06 + 22030
    .faraddr ObjData_06 + 22044
    .faraddr ObjData_06 + 22070
    .faraddr ObjData_06 + 22080
    .faraddr ObjData_06 + 22090
    .faraddr ObjData_06 + 22100
    .faraddr ObjData_06 + 22118
    .faraddr ObjData_06 + 22136
    .faraddr ObjData_06 + 22150
    .faraddr ObjData_06 + 22164
    .faraddr ObjData_06 + 22178
    .faraddr ObjData_06 + 22192
    .faraddr ObjData_06 + 22206
    .faraddr 0
    .faraddr ObjData_06 + 22232
    .faraddr ObjData_06 + 22286
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_06 + 22304
    .faraddr ObjData_06 + 22818
    .faraddr ObjData_06 + 22884
    .faraddr ObjData_06 + 23126
    .faraddr ObjData_06 + 23176
    .faraddr ObjData_06 + 23434
    .faraddr ObjData_06 + 23836
ObjPinLoad_0:                                  ; count, then (VRAM word address, far address, bytes)
    .byte 3
    .word $5000
    .faraddr ObjCell_72 + 512
    .word 8192
    .word $6000
    .faraddr ObjCell_72 + 8704
    .word 8192
    .word $7000
    .faraddr ObjCell_72 + 16896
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
    .faraddr ObjData_06 + 25418                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_06 + 27320                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_1
    .byte 135                               ; PH_NLISTS
    .byte 128                               ; PH_NPIN
    .byte 4                               ; PH_TABLES
    .byte 64                              ; PH_RING
    .faraddr ObjData_06 + 23882                ; PH_PININFO: mask (bit t = table t+1), slots in tables 1-3
    .faraddr ObjPinLoad_1
    .word 950                         ; PH_NIDS
    .faraddr ObjData_07 + 448                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_1
ObjLists_1:
    .faraddr ObjData_06 + 28834
    .faraddr ObjData_06 + 28834
    .faraddr ObjData_06 + 28848
    .faraddr ObjData_06 + 28866
    .faraddr ObjData_06 + 28884
    .faraddr ObjData_06 + 28898
    .faraddr ObjData_06 + 28912
    .faraddr ObjData_06 + 28926
    .faraddr ObjData_06 + 28940
    .faraddr ObjData_06 + 28954
    .faraddr ObjData_06 + 28968
    .faraddr ObjData_06 + 28986
    .faraddr ObjData_06 + 29004
    .faraddr ObjData_06 + 29022
    .faraddr ObjData_06 + 29036
    .faraddr ObjData_06 + 29054
    .faraddr ObjData_06 + 29072
    .faraddr ObjData_06 + 29090
    .faraddr ObjData_06 + 29104
    .faraddr ObjData_06 + 29118
    .faraddr ObjData_06 + 29136
    .faraddr ObjData_06 + 29154
    .faraddr ObjData_06 + 29172
    .faraddr ObjData_06 + 29186
    .faraddr ObjData_06 + 29200
    .faraddr ObjData_06 + 29218
    .faraddr ObjData_06 + 29232
    .faraddr ObjData_06 + 29246
    .faraddr ObjData_06 + 29260
    .faraddr ObjData_06 + 29282
    .faraddr ObjData_06 + 29300
    .faraddr ObjData_06 + 29318
    .faraddr ObjData_06 + 29332
    .faraddr ObjData_06 + 29350
    .faraddr ObjData_06 + 29368
    .faraddr ObjData_06 + 29386
    .faraddr ObjData_06 + 29404
    .faraddr ObjData_06 + 29430
    .faraddr ObjData_06 + 29448
    .faraddr ObjData_06 + 29458
    .faraddr ObjData_06 + 29468
    .faraddr ObjData_06 + 29482
    .faraddr ObjData_06 + 29496
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29524
    .faraddr ObjData_06 + 29550
    .faraddr ObjData_06 + 29564
    .faraddr ObjData_06 + 29578
    .faraddr ObjData_06 + 29592
    .faraddr ObjData_06 + 29610
    .faraddr ObjData_06 + 29632
    .faraddr ObjData_06 + 29654
    .faraddr ObjData_06 + 29386
    .faraddr ObjData_06 + 29680
    .faraddr ObjData_06 + 29702
    .faraddr ObjData_06 + 29724
    .faraddr ObjData_06 + 29746
    .faraddr ObjData_06 + 29760
    .faraddr ObjData_06 + 29774
    .faraddr ObjData_06 + 29784
    .faraddr ObjData_06 + 29818
    .faraddr ObjData_06 + 29832
    .faraddr ObjData_06 + 29842
    .faraddr ObjData_06 + 29852
    .faraddr ObjData_06 + 29862
    .faraddr ObjData_06 + 29884
    .faraddr ObjData_06 + 29906
    .faraddr ObjData_06 + 29928
    .faraddr ObjData_06 + 29950
    .faraddr ObjData_06 + 29972
    .faraddr ObjData_06 + 29986
    .faraddr ObjData_06 + 29986
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 29282
    .faraddr ObjData_06 + 29350
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30074
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30140
    .faraddr ObjData_06 + 30178
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30244
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30310
    .faraddr ObjData_06 + 30376
    .faraddr ObjData_06 + 30386
    .faraddr ObjData_06 + 30396
    .faraddr ObjData_06 + 30406
    .faraddr ObjData_06 + 30424
    .faraddr ObjData_06 + 30442
    .faraddr ObjData_06 + 30456
    .faraddr ObjData_06 + 30470
    .faraddr ObjData_06 + 30484
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr 0
    .faraddr ObjData_06 + 30498
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_06 + 30564
    .faraddr ObjData_06 + 31078
    .faraddr ObjData_06 + 31144
    .faraddr ObjData_06 + 31386
    .faraddr ObjData_06 + 31436
    .faraddr ObjData_07 + 0
    .faraddr ObjData_07 + 402
ObjPinLoad_1:                                  ; count, then (VRAM word address, far address, bytes)
    .byte 3
    .word $5000
    .faraddr ObjCell_73 + 0
    .word 8192
    .word $6000
    .faraddr ObjCell_73 + 8192
    .word 8192
    .word $7000
    .faraddr ObjCell_73 + 16384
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
    .faraddr ObjData_07 + 1472                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_07 + 3370                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_2
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 948                         ; PH_NIDS
    .faraddr ObjData_07 + 7978                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_2
ObjLists_2:
    .faraddr ObjData_06 + 20178
    .faraddr ObjData_06 + 20178
    .faraddr ObjData_07 + 4476
    .faraddr ObjData_07 + 4498
    .faraddr ObjData_07 + 4520
    .faraddr ObjData_07 + 4542
    .faraddr ObjData_07 + 4564
    .faraddr ObjData_07 + 4582
    .faraddr ObjData_07 + 4600
    .faraddr ObjData_07 + 4626
    .faraddr ObjData_07 + 4648
    .faraddr ObjData_07 + 4666
    .faraddr ObjData_07 + 4688
    .faraddr ObjData_07 + 4710
    .faraddr ObjData_07 + 4728
    .faraddr ObjData_07 + 4746
    .faraddr ObjData_07 + 4768
    .faraddr ObjData_07 + 4790
    .faraddr ObjData_07 + 4812
    .faraddr ObjData_07 + 4688
    .faraddr ObjData_07 + 4710
    .faraddr ObjData_07 + 4838
    .faraddr ObjData_07 + 4860
    .faraddr ObjData_07 + 4564
    .faraddr ObjData_07 + 4882
    .faraddr ObjData_07 + 4904
    .faraddr ObjData_07 + 4926
    .faraddr ObjData_07 + 4648
    .faraddr ObjData_07 + 4948
    .faraddr ObjData_07 + 4970
    .faraddr ObjData_07 + 4992
    .faraddr ObjData_07 + 4564
    .faraddr ObjData_07 + 5010
    .faraddr ObjData_07 + 5028
    .faraddr ObjData_07 + 5050
    .faraddr ObjData_07 + 4648
    .faraddr ObjData_07 + 5068
    .faraddr ObjData_07 + 5086
    .faraddr ObjData_07 + 5112
    .faraddr ObjData_07 + 5138
    .faraddr ObjData_07 + 5164
    .faraddr ObjData_07 + 5190
    .faraddr ObjData_07 + 5216
    .faraddr ObjData_07 + 5242
    .faraddr ObjData_07 + 5268
    .faraddr ObjData_07 + 5286
    .faraddr ObjData_07 + 5304
    .faraddr ObjData_07 + 5322
    .faraddr ObjData_07 + 5340
    .faraddr ObjData_07 + 5358
    .faraddr ObjData_07 + 5376
    .faraddr ObjData_07 + 5398
    .faraddr ObjData_07 + 5420
    .faraddr ObjData_07 + 5446
    .faraddr ObjData_07 + 5472
    .faraddr ObjData_07 + 5498
    .faraddr ObjData_07 + 5524
    .faraddr ObjData_07 + 5550
    .faraddr ObjData_07 + 5576
    .faraddr ObjData_07 + 5598
    .faraddr ObjData_07 + 5624
    .faraddr ObjData_07 + 5650
    .faraddr ObjData_07 + 5676
    .faraddr ObjData_07 + 5702
    .faraddr ObjData_07 + 5728
    .faraddr ObjData_07 + 5754
    .faraddr ObjData_07 + 5780
    .faraddr ObjData_07 + 5806
    .faraddr ObjData_07 + 5832
    .faraddr ObjData_07 + 5858
    .faraddr ObjData_07 + 5880
    .faraddr ObjData_07 + 5086
    .faraddr ObjData_07 + 5340
    .faraddr ObjData_07 + 4970
    .faraddr ObjData_07 + 5028
    .faraddr ObjData_07 + 5902
    .faraddr ObjData_07 + 5944
    .faraddr ObjData_07 + 5986
    .faraddr ObjData_07 + 6012
    .faraddr ObjData_07 + 6034
    .faraddr ObjData_07 + 6060
    .faraddr ObjData_07 + 6082
    .faraddr ObjData_07 + 6108
    .faraddr ObjData_07 + 6130
    .faraddr ObjData_07 + 6160
    .faraddr ObjData_07 + 6182
    .faraddr ObjData_07 + 6204
    .faraddr ObjData_07 + 6226
    .faraddr ObjData_07 + 6248
    .faraddr ObjData_07 + 6266
    .faraddr ObjData_07 + 6248
    .faraddr ObjData_07 + 6266
    .faraddr ObjData_07 + 6284
    .faraddr ObjData_07 + 6306
    .faraddr ObjData_07 + 6328
    .faraddr ObjData_07 + 6394
    .faraddr ObjData_07 + 6408
    .faraddr ObjData_07 + 6434
    .faraddr ObjData_07 + 6444
    .faraddr ObjData_07 + 6454
    .faraddr ObjData_07 + 6464
    .faraddr ObjData_07 + 6482
    .faraddr ObjData_07 + 6500
    .faraddr ObjData_07 + 6514
    .faraddr ObjData_07 + 6528
    .faraddr ObjData_07 + 6542
    .faraddr ObjData_07 + 6556
    .faraddr ObjData_07 + 6570
    .faraddr 0
    .faraddr ObjData_07 + 6596
    .faraddr ObjData_07 + 6650
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 6668
    .faraddr ObjData_07 + 7026
    .faraddr ObjData_07 + 7636
    .faraddr ObjData_07 + 7766
    .faraddr ObjData_07 + 7868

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
    .faraddr ObjData_07 + 9002                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_07 + 10756                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_3
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 876                         ; PH_NIDS
    .faraddr ObjData_07 + 14858                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_3
ObjLists_3:
    .faraddr ObjData_07 + 11862
    .faraddr ObjData_07 + 11862
    .faraddr ObjData_07 + 11876
    .faraddr ObjData_07 + 11894
    .faraddr ObjData_07 + 11912
    .faraddr ObjData_07 + 11926
    .faraddr ObjData_07 + 11940
    .faraddr ObjData_07 + 11954
    .faraddr ObjData_07 + 11968
    .faraddr ObjData_07 + 11982
    .faraddr ObjData_07 + 11996
    .faraddr ObjData_07 + 12014
    .faraddr ObjData_07 + 12032
    .faraddr ObjData_07 + 12050
    .faraddr ObjData_07 + 12064
    .faraddr ObjData_07 + 12082
    .faraddr ObjData_07 + 12100
    .faraddr ObjData_07 + 12118
    .faraddr ObjData_07 + 12132
    .faraddr ObjData_07 + 12146
    .faraddr ObjData_06 + 20346
    .faraddr ObjData_07 + 12164
    .faraddr ObjData_07 + 12182
    .faraddr ObjData_07 + 12196
    .faraddr ObjData_07 + 12210
    .faraddr ObjData_07 + 12228
    .faraddr ObjData_07 + 12242
    .faraddr ObjData_07 + 12256
    .faraddr ObjData_07 + 12270
    .faraddr ObjData_07 + 12292
    .faraddr ObjData_07 + 12310
    .faraddr ObjData_07 + 12328
    .faraddr ObjData_07 + 12342
    .faraddr ObjData_07 + 12360
    .faraddr ObjData_07 + 12378
    .faraddr ObjData_07 + 12396
    .faraddr ObjData_07 + 12414
    .faraddr ObjData_07 + 12440
    .faraddr ObjData_07 + 12458
    .faraddr ObjData_07 + 12468
    .faraddr ObjData_07 + 12478
    .faraddr ObjData_07 + 12492
    .faraddr ObjData_07 + 12506
    .faraddr ObjData_07 + 12520
    .faraddr ObjData_07 + 12534
    .faraddr ObjData_07 + 12560
    .faraddr ObjData_07 + 12574
    .faraddr ObjData_07 + 12588
    .faraddr ObjData_07 + 12602
    .faraddr ObjData_07 + 12620
    .faraddr ObjData_07 + 12642
    .faraddr ObjData_07 + 5138
    .faraddr ObjData_07 + 12396
    .faraddr ObjData_07 + 12664
    .faraddr ObjData_07 + 12686
    .faraddr ObjData_07 + 12708
    .faraddr ObjData_07 + 12730
    .faraddr ObjData_07 + 12744
    .faraddr ObjData_07 + 12758
    .faraddr ObjData_07 + 12768
    .faraddr ObjData_07 + 12802
    .faraddr ObjData_07 + 12816
    .faraddr ObjData_07 + 12826
    .faraddr ObjData_07 + 12836
    .faraddr ObjData_07 + 12846
    .faraddr ObjData_07 + 12868
    .faraddr ObjData_07 + 12890
    .faraddr ObjData_07 + 12912
    .faraddr ObjData_07 + 12934
    .faraddr ObjData_07 + 12956
    .faraddr ObjData_07 + 12970
    .faraddr ObjData_07 + 12970
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12292
    .faraddr ObjData_07 + 12360
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 13058
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 13124
    .faraddr ObjData_07 + 13162
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 13228
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 13294
    .faraddr ObjData_07 + 13360
    .faraddr ObjData_07 + 13370
    .faraddr ObjData_07 + 13380
    .faraddr ObjData_07 + 13390
    .faraddr ObjData_07 + 13408
    .faraddr ObjData_07 + 13426
    .faraddr ObjData_07 + 13440
    .faraddr ObjData_07 + 13454
    .faraddr ObjData_07 + 13468
    .faraddr ObjData_07 + 12996
    .faraddr ObjData_07 + 12996
    .faraddr 0
    .faraddr ObjData_07 + 13482
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 13548
    .faraddr ObjData_07 + 13906
    .faraddr ObjData_07 + 14516
    .faraddr ObjData_07 + 14646
    .faraddr ObjData_07 + 14748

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
    .faraddr ObjData_07 + 15882                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_07 + 17792                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_4
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 954                         ; PH_NIDS
    .faraddr ObjData_07 + 23230                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_4
ObjLists_4:
    .faraddr ObjData_07 + 18950
    .faraddr ObjData_07 + 18950
    .faraddr ObjData_07 + 18972
    .faraddr ObjData_07 + 18994
    .faraddr ObjData_07 + 19016
    .faraddr ObjData_07 + 19038
    .faraddr ObjData_07 + 19060
    .faraddr ObjData_07 + 19078
    .faraddr ObjData_07 + 19096
    .faraddr ObjData_07 + 19122
    .faraddr ObjData_07 + 19144
    .faraddr ObjData_07 + 19162
    .faraddr ObjData_07 + 19184
    .faraddr ObjData_07 + 19206
    .faraddr ObjData_07 + 19224
    .faraddr ObjData_07 + 19242
    .faraddr ObjData_07 + 19264
    .faraddr ObjData_07 + 19286
    .faraddr ObjData_07 + 19308
    .faraddr ObjData_07 + 19184
    .faraddr ObjData_07 + 19206
    .faraddr ObjData_07 + 19334
    .faraddr ObjData_07 + 19356
    .faraddr ObjData_07 + 19060
    .faraddr ObjData_07 + 19378
    .faraddr ObjData_07 + 19400
    .faraddr ObjData_07 + 19422
    .faraddr ObjData_07 + 19144
    .faraddr ObjData_07 + 19444
    .faraddr ObjData_07 + 19466
    .faraddr ObjData_07 + 19488
    .faraddr ObjData_07 + 19060
    .faraddr ObjData_07 + 19506
    .faraddr ObjData_07 + 19524
    .faraddr ObjData_07 + 19546
    .faraddr ObjData_07 + 19144
    .faraddr ObjData_07 + 19564
    .faraddr ObjData_07 + 19582
    .faraddr ObjData_07 + 19608
    .faraddr ObjData_07 + 19634
    .faraddr ObjData_07 + 19660
    .faraddr ObjData_07 + 19686
    .faraddr ObjData_07 + 19712
    .faraddr ObjData_07 + 19738
    .faraddr ObjData_07 + 19764
    .faraddr ObjData_07 + 19782
    .faraddr ObjData_07 + 19800
    .faraddr ObjData_07 + 19818
    .faraddr ObjData_07 + 19836
    .faraddr ObjData_07 + 19854
    .faraddr ObjData_07 + 19872
    .faraddr ObjData_07 + 19894
    .faraddr ObjData_07 + 19916
    .faraddr ObjData_07 + 19942
    .faraddr ObjData_07 + 19968
    .faraddr ObjData_07 + 19994
    .faraddr ObjData_07 + 20020
    .faraddr ObjData_07 + 20046
    .faraddr ObjData_07 + 20072
    .faraddr ObjData_07 + 20094
    .faraddr ObjData_07 + 20120
    .faraddr ObjData_07 + 20146
    .faraddr ObjData_07 + 20172
    .faraddr ObjData_07 + 20198
    .faraddr ObjData_07 + 20224
    .faraddr ObjData_07 + 20250
    .faraddr ObjData_07 + 20276
    .faraddr ObjData_07 + 20302
    .faraddr ObjData_07 + 20328
    .faraddr ObjData_07 + 20354
    .faraddr ObjData_07 + 20376
    .faraddr ObjData_07 + 19582
    .faraddr ObjData_07 + 19836
    .faraddr ObjData_07 + 19466
    .faraddr ObjData_07 + 19524
    .faraddr ObjData_07 + 20398
    .faraddr ObjData_07 + 20440
    .faraddr ObjData_07 + 20482
    .faraddr ObjData_07 + 20508
    .faraddr ObjData_07 + 20530
    .faraddr ObjData_07 + 20556
    .faraddr ObjData_07 + 20578
    .faraddr ObjData_07 + 20604
    .faraddr ObjData_07 + 20626
    .faraddr ObjData_07 + 20656
    .faraddr ObjData_07 + 20678
    .faraddr ObjData_07 + 20700
    .faraddr ObjData_07 + 20722
    .faraddr ObjData_07 + 20744
    .faraddr ObjData_07 + 20762
    .faraddr ObjData_07 + 20744
    .faraddr ObjData_07 + 20762
    .faraddr ObjData_07 + 20780
    .faraddr ObjData_07 + 20802
    .faraddr ObjData_07 + 20824
    .faraddr ObjData_07 + 20890
    .faraddr ObjData_07 + 20904
    .faraddr ObjData_07 + 20930
    .faraddr ObjData_07 + 20940
    .faraddr ObjData_07 + 20950
    .faraddr ObjData_07 + 20960
    .faraddr ObjData_07 + 20978
    .faraddr ObjData_07 + 20996
    .faraddr ObjData_07 + 21010
    .faraddr ObjData_07 + 21024
    .faraddr ObjData_07 + 21038
    .faraddr ObjData_07 + 21052
    .faraddr ObjData_07 + 21066
    .faraddr 0
    .faraddr ObjData_07 + 21092
    .faraddr ObjData_07 + 21146
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 21164
    .faraddr ObjData_07 + 21798
    .faraddr ObjData_07 + 21952
    .faraddr ObjData_07 + 22210
    .faraddr ObjData_07 + 22244
    .faraddr ObjData_07 + 22410
    .faraddr ObjData_07 + 22852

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
    .faraddr ObjData_07 + 24254                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_07 + 26020                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_5
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 882                         ; PH_NIDS
    .faraddr ObjData_07 + 30854                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_5
ObjLists_5:
    .faraddr ObjData_07 + 27178
    .faraddr ObjData_07 + 27178
    .faraddr ObjData_07 + 27192
    .faraddr ObjData_07 + 27210
    .faraddr ObjData_07 + 27228
    .faraddr ObjData_07 + 27242
    .faraddr ObjData_07 + 27256
    .faraddr ObjData_07 + 27270
    .faraddr ObjData_07 + 27284
    .faraddr ObjData_07 + 27298
    .faraddr ObjData_07 + 27312
    .faraddr ObjData_07 + 27330
    .faraddr ObjData_07 + 27348
    .faraddr ObjData_07 + 27366
    .faraddr ObjData_07 + 27380
    .faraddr ObjData_07 + 27398
    .faraddr ObjData_07 + 27416
    .faraddr ObjData_07 + 27434
    .faraddr ObjData_07 + 27448
    .faraddr ObjData_06 + 29350
    .faraddr ObjData_06 + 29368
    .faraddr ObjData_07 + 27462
    .faraddr ObjData_07 + 12242
    .faraddr ObjData_07 + 27480
    .faraddr ObjData_07 + 27494
    .faraddr ObjData_07 + 27512
    .faraddr ObjData_07 + 27526
    .faraddr ObjData_07 + 27540
    .faraddr ObjData_07 + 27554
    .faraddr ObjData_07 + 27576
    .faraddr ObjData_07 + 27594
    .faraddr ObjData_07 + 27612
    .faraddr ObjData_07 + 27626
    .faraddr ObjData_07 + 27644
    .faraddr ObjData_07 + 27662
    .faraddr ObjData_06 + 29592
    .faraddr ObjData_07 + 27680
    .faraddr ObjData_07 + 27706
    .faraddr ObjData_07 + 27724
    .faraddr ObjData_07 + 27734
    .faraddr ObjData_07 + 27744
    .faraddr ObjData_07 + 27758
    .faraddr ObjData_07 + 27772
    .faraddr ObjData_07 + 27786
    .faraddr ObjData_06 + 20800
    .faraddr ObjData_07 + 27800
    .faraddr ObjData_07 + 27814
    .faraddr ObjData_07 + 27828
    .faraddr ObjData_07 + 27842
    .faraddr ObjData_07 + 27860
    .faraddr ObjData_07 + 27882
    .faraddr ObjData_07 + 19634
    .faraddr ObjData_06 + 29592
    .faraddr ObjData_07 + 27904
    .faraddr ObjData_07 + 27926
    .faraddr ObjData_07 + 27948
    .faraddr ObjData_07 + 27970
    .faraddr ObjData_07 + 27984
    .faraddr ObjData_07 + 27998
    .faraddr ObjData_07 + 28008
    .faraddr ObjData_07 + 28042
    .faraddr ObjData_07 + 28056
    .faraddr ObjData_07 + 28066
    .faraddr ObjData_07 + 28076
    .faraddr ObjData_07 + 28086
    .faraddr ObjData_07 + 28108
    .faraddr ObjData_07 + 28130
    .faraddr ObjData_07 + 28152
    .faraddr ObjData_07 + 28174
    .faraddr ObjData_07 + 28196
    .faraddr ObjData_07 + 28210
    .faraddr ObjData_07 + 28210
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 27576
    .faraddr ObjData_07 + 27644
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28298
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28364
    .faraddr ObjData_07 + 28402
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28468
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28534
    .faraddr ObjData_07 + 28600
    .faraddr ObjData_07 + 28610
    .faraddr ObjData_07 + 28620
    .faraddr ObjData_07 + 28630
    .faraddr ObjData_07 + 28648
    .faraddr ObjData_07 + 28666
    .faraddr ObjData_07 + 28680
    .faraddr ObjData_07 + 28694
    .faraddr ObjData_07 + 28708
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr 0
    .faraddr ObjData_07 + 28722
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_07 + 28788
    .faraddr ObjData_07 + 29422
    .faraddr ObjData_07 + 29576
    .faraddr ObjData_07 + 29834
    .faraddr ObjData_07 + 29868
    .faraddr ObjData_07 + 30034
    .faraddr ObjData_07 + 30476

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
    .faraddr ObjData_08 + 1988                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_6
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 993                         ; PH_NIDS
    .faraddr ObjData_08 + 7692                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_6
ObjLists_6:
    .faraddr ObjData_08 + 3118
    .faraddr ObjData_08 + 3118
    .faraddr ObjData_08 + 3140
    .faraddr ObjData_08 + 3162
    .faraddr ObjData_08 + 3184
    .faraddr ObjData_08 + 3206
    .faraddr ObjData_08 + 3228
    .faraddr ObjData_08 + 3246
    .faraddr ObjData_08 + 3264
    .faraddr ObjData_08 + 3290
    .faraddr ObjData_08 + 3312
    .faraddr ObjData_08 + 3330
    .faraddr ObjData_08 + 3352
    .faraddr ObjData_08 + 3374
    .faraddr ObjData_08 + 3392
    .faraddr ObjData_08 + 3410
    .faraddr ObjData_08 + 3432
    .faraddr ObjData_08 + 3454
    .faraddr ObjData_08 + 3476
    .faraddr ObjData_08 + 3352
    .faraddr ObjData_08 + 3374
    .faraddr ObjData_08 + 3502
    .faraddr ObjData_08 + 3524
    .faraddr ObjData_08 + 3228
    .faraddr ObjData_08 + 3546
    .faraddr ObjData_08 + 3568
    .faraddr ObjData_08 + 3590
    .faraddr ObjData_08 + 3312
    .faraddr ObjData_08 + 3612
    .faraddr ObjData_08 + 3634
    .faraddr ObjData_08 + 3656
    .faraddr ObjData_08 + 3228
    .faraddr ObjData_08 + 3674
    .faraddr ObjData_08 + 3692
    .faraddr ObjData_08 + 3714
    .faraddr ObjData_08 + 3312
    .faraddr ObjData_08 + 3732
    .faraddr ObjData_08 + 3750
    .faraddr ObjData_08 + 3776
    .faraddr ObjData_08 + 3802
    .faraddr ObjData_06 + 20236
    .faraddr ObjData_08 + 3828
    .faraddr ObjData_08 + 3854
    .faraddr ObjData_08 + 3880
    .faraddr ObjData_08 + 3906
    .faraddr ObjData_08 + 3924
    .faraddr ObjData_08 + 3942
    .faraddr ObjData_08 + 3960
    .faraddr ObjData_06 + 20364
    .faraddr ObjData_08 + 3978
    .faraddr ObjData_08 + 3996
    .faraddr ObjData_08 + 4018
    .faraddr ObjData_08 + 4040
    .faraddr ObjData_08 + 4066
    .faraddr ObjData_08 + 4092
    .faraddr ObjData_08 + 4118
    .faraddr ObjData_08 + 4144
    .faraddr ObjData_08 + 4170
    .faraddr ObjData_08 + 4196
    .faraddr ObjData_08 + 4218
    .faraddr ObjData_08 + 4244
    .faraddr ObjData_08 + 4270
    .faraddr ObjData_08 + 4296
    .faraddr ObjData_08 + 4322
    .faraddr ObjData_08 + 4348
    .faraddr ObjData_08 + 4374
    .faraddr ObjData_08 + 4400
    .faraddr ObjData_08 + 4426
    .faraddr ObjData_08 + 4452
    .faraddr ObjData_08 + 4478
    .faraddr ObjData_08 + 4500
    .faraddr ObjData_08 + 3750
    .faraddr ObjData_06 + 20364
    .faraddr ObjData_08 + 3634
    .faraddr ObjData_08 + 3692
    .faraddr ObjData_08 + 4522
    .faraddr ObjData_08 + 4564
    .faraddr ObjData_08 + 4606
    .faraddr ObjData_08 + 4632
    .faraddr ObjData_08 + 4654
    .faraddr ObjData_08 + 4680
    .faraddr ObjData_08 + 4702
    .faraddr ObjData_08 + 4728
    .faraddr ObjData_08 + 4750
    .faraddr ObjData_08 + 4780
    .faraddr ObjData_08 + 4802
    .faraddr ObjData_08 + 4824
    .faraddr ObjData_08 + 4846
    .faraddr ObjData_08 + 4868
    .faraddr ObjData_08 + 4886
    .faraddr ObjData_08 + 4868
    .faraddr ObjData_08 + 4886
    .faraddr ObjData_08 + 4904
    .faraddr ObjData_08 + 4926
    .faraddr ObjData_08 + 4948
    .faraddr ObjData_08 + 5014
    .faraddr ObjData_08 + 5028
    .faraddr ObjData_08 + 5054
    .faraddr ObjData_08 + 5064
    .faraddr ObjData_08 + 5074
    .faraddr ObjData_08 + 5084
    .faraddr ObjData_08 + 5102
    .faraddr ObjData_08 + 5120
    .faraddr ObjData_08 + 5134
    .faraddr ObjData_08 + 5148
    .faraddr ObjData_08 + 5162
    .faraddr ObjData_08 + 5176
    .faraddr ObjData_08 + 5190
    .faraddr 0
    .faraddr ObjData_08 + 5216
    .faraddr ObjData_08 + 5270
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 5288
    .faraddr ObjData_08 + 5738
    .faraddr ObjData_08 + 6252
    .faraddr ObjData_08 + 6810
    .faraddr ObjData_08 + 6940
    .faraddr ObjData_08 + 7434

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
    .faraddr ObjData_08 + 8716                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_08 + 10560                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_7
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 921                         ; PH_NIDS
    .faraddr ObjData_08 + 15798                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_7
ObjLists_7:
    .faraddr ObjData_08 + 11690
    .faraddr ObjData_08 + 11690
    .faraddr ObjData_08 + 11704
    .faraddr ObjData_08 + 11722
    .faraddr ObjData_08 + 11740
    .faraddr ObjData_08 + 11754
    .faraddr ObjData_08 + 11768
    .faraddr ObjData_08 + 11782
    .faraddr ObjData_08 + 11796
    .faraddr ObjData_08 + 11810
    .faraddr ObjData_08 + 11824
    .faraddr ObjData_08 + 11842
    .faraddr ObjData_08 + 11860
    .faraddr ObjData_08 + 11878
    .faraddr ObjData_08 + 11892
    .faraddr ObjData_08 + 11910
    .faraddr ObjData_08 + 11928
    .faraddr ObjData_08 + 11946
    .faraddr ObjData_08 + 11960
    .faraddr ObjData_08 + 11974
    .faraddr ObjData_08 + 11992
    .faraddr ObjData_08 + 12010
    .faraddr ObjData_08 + 12028
    .faraddr ObjData_08 + 12042
    .faraddr ObjData_08 + 12056
    .faraddr ObjData_08 + 12074
    .faraddr ObjData_08 + 12088
    .faraddr ObjData_08 + 12102
    .faraddr ObjData_08 + 12116
    .faraddr ObjData_08 + 12138
    .faraddr ObjData_08 + 12156
    .faraddr ObjData_08 + 12174
    .faraddr ObjData_08 + 12188
    .faraddr ObjData_08 + 12206
    .faraddr ObjData_08 + 12224
    .faraddr ObjData_08 + 12242
    .faraddr ObjData_08 + 12260
    .faraddr ObjData_08 + 12286
    .faraddr ObjData_08 + 12304
    .faraddr ObjData_08 + 12314
    .faraddr ObjData_08 + 12324
    .faraddr ObjData_08 + 12338
    .faraddr ObjData_08 + 12352
    .faraddr ObjData_08 + 12366
    .faraddr ObjData_08 + 12380
    .faraddr ObjData_08 + 12406
    .faraddr ObjData_08 + 12420
    .faraddr ObjData_08 + 12434
    .faraddr ObjData_08 + 12448
    .faraddr ObjData_08 + 12466
    .faraddr ObjData_08 + 12488
    .faraddr ObjData_08 + 3802
    .faraddr ObjData_08 + 12242
    .faraddr ObjData_08 + 12510
    .faraddr ObjData_08 + 12532
    .faraddr ObjData_08 + 12554
    .faraddr ObjData_08 + 12576
    .faraddr ObjData_08 + 12590
    .faraddr ObjData_08 + 12604
    .faraddr ObjData_08 + 12614
    .faraddr ObjData_08 + 12648
    .faraddr ObjData_08 + 12662
    .faraddr ObjData_08 + 12672
    .faraddr ObjData_08 + 12682
    .faraddr ObjData_08 + 12692
    .faraddr ObjData_08 + 12714
    .faraddr ObjData_08 + 12736
    .faraddr ObjData_08 + 12758
    .faraddr ObjData_08 + 12780
    .faraddr ObjData_08 + 12802
    .faraddr ObjData_08 + 12816
    .faraddr ObjData_08 + 12816
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12138
    .faraddr ObjData_08 + 12206
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12904
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12970
    .faraddr ObjData_08 + 13008
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 13074
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 13140
    .faraddr ObjData_08 + 13206
    .faraddr ObjData_08 + 13216
    .faraddr ObjData_08 + 13226
    .faraddr ObjData_08 + 13236
    .faraddr ObjData_08 + 13254
    .faraddr ObjData_08 + 13272
    .faraddr ObjData_08 + 13286
    .faraddr ObjData_08 + 13300
    .faraddr ObjData_08 + 13314
    .faraddr ObjData_08 + 12842
    .faraddr ObjData_08 + 12842
    .faraddr 0
    .faraddr ObjData_08 + 13328
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 13394
    .faraddr ObjData_08 + 13844
    .faraddr ObjData_08 + 14358
    .faraddr ObjData_08 + 14916
    .faraddr ObjData_08 + 15046
    .faraddr ObjData_08 + 15540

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
    .faraddr ObjData_08 + 16822                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_08 + 18816                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_8
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 996                         ; PH_NIDS
    .faraddr ObjData_08 + 24996                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_8
ObjLists_8:
    .faraddr ObjData_08 + 20178
    .faraddr ObjData_08 + 20178
    .faraddr ObjData_08 + 20200
    .faraddr ObjData_08 + 20222
    .faraddr ObjData_08 + 20244
    .faraddr ObjData_08 + 20266
    .faraddr ObjData_08 + 20288
    .faraddr ObjData_08 + 20306
    .faraddr ObjData_08 + 20324
    .faraddr ObjData_08 + 20350
    .faraddr ObjData_08 + 20372
    .faraddr ObjData_08 + 20390
    .faraddr ObjData_06 + 20134
    .faraddr ObjData_08 + 12448
    .faraddr ObjData_06 + 29118
    .faraddr ObjData_08 + 20412
    .faraddr ObjData_08 + 20434
    .faraddr ObjData_08 + 20456
    .faraddr ObjData_08 + 20478
    .faraddr ObjData_06 + 20134
    .faraddr ObjData_08 + 12448
    .faraddr ObjData_08 + 20504
    .faraddr ObjData_08 + 20526
    .faraddr ObjData_08 + 20288
    .faraddr ObjData_08 + 20548
    .faraddr ObjData_08 + 20570
    .faraddr ObjData_08 + 20592
    .faraddr ObjData_08 + 20372
    .faraddr ObjData_08 + 20614
    .faraddr ObjData_08 + 20636
    .faraddr ObjData_08 + 20658
    .faraddr ObjData_08 + 20288
    .faraddr ObjData_08 + 20676
    .faraddr ObjData_08 + 20694
    .faraddr ObjData_08 + 20716
    .faraddr ObjData_08 + 20372
    .faraddr ObjData_08 + 20734
    .faraddr ObjData_08 + 20752
    .faraddr ObjData_08 + 20778
    .faraddr ObjData_07 + 4812
    .faraddr ObjData_08 + 20804
    .faraddr ObjData_08 + 20830
    .faraddr ObjData_08 + 20856
    .faraddr ObjData_08 + 20882
    .faraddr ObjData_08 + 20908
    .faraddr ObjData_08 + 20926
    .faraddr ObjData_08 + 20944
    .faraddr ObjData_08 + 20962
    .faraddr ObjData_08 + 20980
    .faraddr ObjData_08 + 20998
    .faraddr ObjData_08 + 21016
    .faraddr ObjData_08 + 21038
    .faraddr ObjData_08 + 21060
    .faraddr ObjData_08 + 21086
    .faraddr ObjData_08 + 21112
    .faraddr ObjData_08 + 21138
    .faraddr ObjData_08 + 21164
    .faraddr ObjData_08 + 21190
    .faraddr ObjData_08 + 21216
    .faraddr ObjData_08 + 21238
    .faraddr ObjData_08 + 21264
    .faraddr ObjData_08 + 21290
    .faraddr ObjData_08 + 21316
    .faraddr ObjData_08 + 21342
    .faraddr ObjData_08 + 21368
    .faraddr ObjData_08 + 21394
    .faraddr ObjData_08 + 21420
    .faraddr ObjData_08 + 21446
    .faraddr ObjData_08 + 21472
    .faraddr ObjData_08 + 21498
    .faraddr ObjData_08 + 21520
    .faraddr ObjData_08 + 20752
    .faraddr ObjData_08 + 20980
    .faraddr ObjData_08 + 20636
    .faraddr ObjData_08 + 20694
    .faraddr ObjData_08 + 21542
    .faraddr ObjData_08 + 21584
    .faraddr ObjData_08 + 21626
    .faraddr ObjData_08 + 21652
    .faraddr ObjData_08 + 21674
    .faraddr ObjData_08 + 21700
    .faraddr ObjData_08 + 21722
    .faraddr ObjData_08 + 21748
    .faraddr ObjData_08 + 21770
    .faraddr ObjData_08 + 21800
    .faraddr ObjData_08 + 21822
    .faraddr ObjData_08 + 21844
    .faraddr ObjData_08 + 21866
    .faraddr ObjData_08 + 21888
    .faraddr ObjData_08 + 21906
    .faraddr ObjData_08 + 21888
    .faraddr ObjData_08 + 21906
    .faraddr ObjData_08 + 21924
    .faraddr ObjData_08 + 21946
    .faraddr ObjData_08 + 21968
    .faraddr ObjData_08 + 22034
    .faraddr ObjData_08 + 22048
    .faraddr ObjData_07 + 13380
    .faraddr ObjData_08 + 22074
    .faraddr ObjData_08 + 22084
    .faraddr ObjData_08 + 22094
    .faraddr ObjData_08 + 22112
    .faraddr ObjData_08 + 22130
    .faraddr ObjData_08 + 22144
    .faraddr ObjData_08 + 22158
    .faraddr ObjData_08 + 22172
    .faraddr ObjData_08 + 22186
    .faraddr ObjData_08 + 22200
    .faraddr ObjData_08 + 22226
    .faraddr ObjData_08 + 22232
    .faraddr ObjData_08 + 22286
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 22304
    .faraddr ObjData_08 + 22690
    .faraddr ObjData_08 + 23172
    .faraddr ObjData_08 + 23838
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 24096
    .faraddr ObjData_08 + 24738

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
    .faraddr ObjData_08 + 26020                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_08 + 27862                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_9
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 920                         ; PH_NIDS
    .faraddr ObjData_09 + 1824                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_9
ObjLists_9:
    .faraddr ObjData_08 + 29208
    .faraddr ObjData_08 + 29208
    .faraddr ObjData_08 + 29222
    .faraddr ObjData_08 + 29240
    .faraddr ObjData_08 + 29258
    .faraddr ObjData_08 + 29272
    .faraddr ObjData_08 + 29286
    .faraddr ObjData_08 + 29300
    .faraddr ObjData_08 + 29314
    .faraddr ObjData_08 + 29328
    .faraddr ObjData_08 + 29342
    .faraddr ObjData_08 + 29360
    .faraddr ObjData_08 + 29378
    .faraddr ObjData_08 + 29396
    .faraddr ObjData_08 + 29410
    .faraddr ObjData_08 + 29428
    .faraddr ObjData_08 + 29446
    .faraddr ObjData_06 + 28884
    .faraddr ObjData_08 + 29464
    .faraddr ObjData_08 + 29478
    .faraddr ObjData_08 + 29496
    .faraddr ObjData_08 + 29514
    .faraddr ObjData_08 + 29532
    .faraddr ObjData_08 + 29546
    .faraddr ObjData_08 + 29560
    .faraddr ObjData_08 + 29578
    .faraddr ObjData_08 + 29592
    .faraddr ObjData_08 + 29606
    .faraddr ObjData_08 + 29620
    .faraddr ObjData_08 + 29642
    .faraddr ObjData_08 + 29660
    .faraddr ObjData_08 + 29678
    .faraddr ObjData_08 + 29692
    .faraddr ObjData_08 + 29710
    .faraddr ObjData_08 + 29728
    .faraddr ObjData_08 + 29746
    .faraddr ObjData_08 + 29764
    .faraddr ObjData_08 + 29790
    .faraddr ObjData_08 + 29808
    .faraddr ObjData_08 + 29818
    .faraddr ObjData_08 + 29828
    .faraddr ObjData_08 + 29842
    .faraddr ObjData_08 + 29856
    .faraddr ObjData_08 + 29870
    .faraddr ObjData_07 + 19096
    .faraddr ObjData_08 + 29884
    .faraddr ObjData_08 + 29898
    .faraddr ObjData_08 + 29912
    .faraddr ObjData_07 + 4728
    .faraddr ObjData_08 + 29926
    .faraddr ObjData_08 + 29948
    .faraddr ObjData_08 + 29970
    .faraddr ObjData_08 + 29746
    .faraddr ObjData_08 + 29996
    .faraddr ObjData_08 + 30018
    .faraddr ObjData_08 + 30040
    .faraddr ObjData_08 + 30062
    .faraddr ObjData_08 + 30076
    .faraddr ObjData_08 + 30090
    .faraddr ObjData_08 + 30100
    .faraddr ObjData_08 + 30134
    .faraddr ObjData_08 + 30148
    .faraddr ObjData_08 + 30158
    .faraddr ObjData_08 + 30168
    .faraddr ObjData_08 + 30178
    .faraddr ObjData_08 + 30200
    .faraddr ObjData_08 + 30222
    .faraddr ObjData_08 + 30244
    .faraddr ObjData_08 + 30266
    .faraddr ObjData_08 + 30288
    .faraddr ObjData_08 + 30302
    .faraddr ObjData_08 + 30302
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 29642
    .faraddr ObjData_08 + 29710
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30390
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30456
    .faraddr ObjData_08 + 30494
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30560
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30626
    .faraddr ObjData_08 + 5054
    .faraddr ObjData_08 + 5064
    .faraddr ObjData_08 + 5074
    .faraddr ObjData_08 + 5084
    .faraddr ObjData_08 + 30692
    .faraddr ObjData_08 + 30710
    .faraddr ObjData_08 + 5134
    .faraddr ObjData_08 + 5148
    .faraddr ObjData_08 + 5162
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30328
    .faraddr ObjData_08 + 30724
    .faraddr ObjData_08 + 30730
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_08 + 30796
    .faraddr ObjData_08 + 31182
    .faraddr ObjData_09 + 0
    .faraddr ObjData_09 + 666
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 924
    .faraddr ObjData_09 + 1566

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
    .faraddr ObjData_09 + 2848                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_09 + 4646                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_10
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 898                         ; PH_NIDS
    .faraddr ObjData_09 + 9454                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_10
ObjLists_10:
    .faraddr ObjData_09 + 5864
    .faraddr ObjData_09 + 5864
    .faraddr ObjData_09 + 5886
    .faraddr ObjData_09 + 5908
    .faraddr ObjData_09 + 5930
    .faraddr ObjData_09 + 5952
    .faraddr ObjData_09 + 5974
    .faraddr ObjData_09 + 5992
    .faraddr ObjData_09 + 6010
    .faraddr ObjData_09 + 6036
    .faraddr ObjData_09 + 6058
    .faraddr ObjData_09 + 6076
    .faraddr ObjData_07 + 19242
    .faraddr ObjData_07 + 27626
    .faraddr ObjData_07 + 27644
    .faraddr ObjData_09 + 6098
    .faraddr ObjData_09 + 6120
    .faraddr ObjData_09 + 6142
    .faraddr ObjData_09 + 6164
    .faraddr ObjData_07 + 19242
    .faraddr ObjData_07 + 27626
    .faraddr ObjData_09 + 6190
    .faraddr ObjData_09 + 6212
    .faraddr ObjData_09 + 5974
    .faraddr ObjData_09 + 6234
    .faraddr ObjData_09 + 6256
    .faraddr ObjData_09 + 6278
    .faraddr ObjData_09 + 6058
    .faraddr ObjData_09 + 6300
    .faraddr ObjData_09 + 6322
    .faraddr ObjData_09 + 6344
    .faraddr ObjData_09 + 5974
    .faraddr ObjData_09 + 6362
    .faraddr ObjData_09 + 6380
    .faraddr ObjData_09 + 6402
    .faraddr ObjData_09 + 6058
    .faraddr ObjData_09 + 6420
    .faraddr ObjData_07 + 5190
    .faraddr ObjData_09 + 6438
    .faraddr ObjData_09 + 6464
    .faraddr ObjData_09 + 6490
    .faraddr ObjData_09 + 6516
    .faraddr ObjData_09 + 6542
    .faraddr ObjData_09 + 6568
    .faraddr ObjData_09 + 6594
    .faraddr ObjData_09 + 6612
    .faraddr ObjData_09 + 6630
    .faraddr ObjData_09 + 6648
    .faraddr ObjData_09 + 6666
    .faraddr ObjData_09 + 6684
    .faraddr ObjData_09 + 6702
    .faraddr ObjData_09 + 6724
    .faraddr ObjData_09 + 6746
    .faraddr ObjData_09 + 6772
    .faraddr ObjData_09 + 6798
    .faraddr ObjData_09 + 6824
    .faraddr ObjData_09 + 6850
    .faraddr ObjData_09 + 6876
    .faraddr ObjData_09 + 6902
    .faraddr ObjData_09 + 6924
    .faraddr ObjData_09 + 6950
    .faraddr ObjData_09 + 6976
    .faraddr ObjData_09 + 7002
    .faraddr ObjData_09 + 7028
    .faraddr ObjData_09 + 7054
    .faraddr ObjData_09 + 7080
    .faraddr ObjData_09 + 7106
    .faraddr ObjData_09 + 7132
    .faraddr ObjData_09 + 7158
    .faraddr ObjData_09 + 7184
    .faraddr ObjData_09 + 7206
    .faraddr ObjData_07 + 5190
    .faraddr ObjData_09 + 6666
    .faraddr ObjData_09 + 6322
    .faraddr ObjData_09 + 6380
    .faraddr ObjData_09 + 7228
    .faraddr ObjData_09 + 7270
    .faraddr ObjData_09 + 7312
    .faraddr ObjData_09 + 7338
    .faraddr ObjData_09 + 7360
    .faraddr ObjData_09 + 7386
    .faraddr ObjData_09 + 7408
    .faraddr ObjData_09 + 7434
    .faraddr ObjData_09 + 7456
    .faraddr ObjData_09 + 7486
    .faraddr ObjData_09 + 7508
    .faraddr ObjData_09 + 7530
    .faraddr ObjData_09 + 7552
    .faraddr ObjData_09 + 7574
    .faraddr ObjData_09 + 7592
    .faraddr ObjData_09 + 7574
    .faraddr ObjData_09 + 7592
    .faraddr ObjData_09 + 7610
    .faraddr ObjData_09 + 7632
    .faraddr ObjData_09 + 7654
    .faraddr ObjData_09 + 7720
    .faraddr ObjData_09 + 7734
    .faraddr ObjData_09 + 7760
    .faraddr ObjData_09 + 7770
    .faraddr ObjData_09 + 7780
    .faraddr ObjData_09 + 7790
    .faraddr ObjData_09 + 7808
    .faraddr ObjData_09 + 7826
    .faraddr ObjData_09 + 7840
    .faraddr ObjData_09 + 7854
    .faraddr ObjData_09 + 7868
    .faraddr ObjData_09 + 7882
    .faraddr ObjData_09 + 7896
    .faraddr 0
    .faraddr ObjData_09 + 7922
    .faraddr ObjData_09 + 7976
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 7994
    .faraddr ObjData_09 + 8340
    .faraddr ObjData_09 + 8790
    .faraddr ObjData_09 + 8920
    .faraddr 0
    .faraddr ObjData_09 + 9178
    .faraddr ObjData_09 + 9436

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
    .faraddr ObjData_09 + 10478                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_09 + 12128                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_11
    .byte 136                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 824                         ; PH_NIDS
    .faraddr ObjData_09 + 16496                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_11
ObjLists_11:
    .faraddr ObjData_09 + 13338
    .faraddr ObjData_09 + 13338
    .faraddr ObjData_09 + 13352
    .faraddr ObjData_09 + 13370
    .faraddr ObjData_09 + 13388
    .faraddr ObjData_09 + 13402
    .faraddr ObjData_09 + 13416
    .faraddr ObjData_09 + 13430
    .faraddr ObjData_09 + 13444
    .faraddr ObjData_09 + 13458
    .faraddr ObjData_09 + 13472
    .faraddr ObjData_09 + 13490
    .faraddr ObjData_09 + 13508
    .faraddr ObjData_09 + 13526
    .faraddr ObjData_09 + 13540
    .faraddr ObjData_09 + 13558
    .faraddr ObjData_09 + 13576
    .faraddr ObjData_09 + 13594
    .faraddr ObjData_09 + 13608
    .faraddr ObjData_09 + 13622
    .faraddr ObjData_09 + 13640
    .faraddr ObjData_09 + 13658
    .faraddr ObjData_07 + 27526
    .faraddr ObjData_09 + 13676
    .faraddr ObjData_09 + 13690
    .faraddr ObjData_09 + 13708
    .faraddr ObjData_09 + 13722
    .faraddr ObjData_09 + 13736
    .faraddr ObjData_09 + 13750
    .faraddr ObjData_09 + 13772
    .faraddr ObjData_09 + 13790
    .faraddr ObjData_09 + 13808
    .faraddr ObjData_09 + 13822
    .faraddr ObjData_09 + 13840
    .faraddr ObjData_09 + 13858
    .faraddr ObjData_09 + 13876
    .faraddr ObjData_09 + 13894
    .faraddr ObjData_09 + 13920
    .faraddr ObjData_09 + 13938
    .faraddr ObjData_09 + 13948
    .faraddr ObjData_09 + 13958
    .faraddr ObjData_09 + 13972
    .faraddr ObjData_09 + 13986
    .faraddr ObjData_09 + 14000
    .faraddr ObjData_09 + 14014
    .faraddr ObjData_09 + 14040
    .faraddr ObjData_09 + 14054
    .faraddr ObjData_09 + 14068
    .faraddr ObjData_06 + 20976
    .faraddr ObjData_09 + 14082
    .faraddr ObjData_09 + 14104
    .faraddr ObjData_09 + 14126
    .faraddr ObjData_09 + 13876
    .faraddr ObjData_09 + 14152
    .faraddr ObjData_09 + 14174
    .faraddr ObjData_09 + 14196
    .faraddr ObjData_09 + 14218
    .faraddr ObjData_09 + 14232
    .faraddr ObjData_09 + 14246
    .faraddr ObjData_09 + 14256
    .faraddr ObjData_09 + 14290
    .faraddr ObjData_09 + 14304
    .faraddr ObjData_09 + 14314
    .faraddr ObjData_09 + 14324
    .faraddr ObjData_09 + 14334
    .faraddr ObjData_09 + 14356
    .faraddr ObjData_09 + 14378
    .faraddr ObjData_09 + 14400
    .faraddr ObjData_09 + 14422
    .faraddr ObjData_09 + 14444
    .faraddr ObjData_09 + 14458
    .faraddr ObjData_09 + 14458
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 13772
    .faraddr ObjData_09 + 13840
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14546
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14612
    .faraddr ObjData_09 + 14650
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14716
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14782
    .faraddr ObjData_09 + 14848
    .faraddr ObjData_09 + 14858
    .faraddr ObjData_09 + 14868
    .faraddr ObjData_09 + 14878
    .faraddr ObjData_09 + 14896
    .faraddr ObjData_09 + 14914
    .faraddr ObjData_09 + 14928
    .faraddr ObjData_09 + 14942
    .faraddr ObjData_09 + 14956
    .faraddr ObjData_09 + 14484
    .faraddr ObjData_09 + 14484
    .faraddr 0
    .faraddr ObjData_09 + 14970
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 15036
    .faraddr ObjData_09 + 15382
    .faraddr ObjData_09 + 15832
    .faraddr ObjData_09 + 15962
    .faraddr 0
    .faraddr ObjData_09 + 16220
    .faraddr ObjData_09 + 16478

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
    .faraddr ObjData_09 + 17520                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_09 + 19366                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_12
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 922                         ; PH_NIDS
    .faraddr ObjData_09 + 24440                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_12
ObjLists_12:
    .faraddr ObjData_09 + 20776
    .faraddr ObjData_09 + 20776
    .faraddr ObjData_09 + 20798
    .faraddr ObjData_09 + 20820
    .faraddr ObjData_09 + 20842
    .faraddr ObjData_09 + 20864
    .faraddr ObjData_09 + 20886
    .faraddr ObjData_09 + 20904
    .faraddr ObjData_08 + 3802
    .faraddr ObjData_09 + 20922
    .faraddr ObjData_09 + 20944
    .faraddr ObjData_09 + 20962
    .faraddr ObjData_09 + 20984
    .faraddr ObjData_09 + 21006
    .faraddr ObjData_09 + 13508
    .faraddr ObjData_09 + 21024
    .faraddr ObjData_09 + 21046
    .faraddr ObjData_09 + 21068
    .faraddr ObjData_09 + 21090
    .faraddr ObjData_09 + 20984
    .faraddr ObjData_09 + 21006
    .faraddr ObjData_09 + 21116
    .faraddr ObjData_09 + 21138
    .faraddr ObjData_09 + 20886
    .faraddr ObjData_09 + 21160
    .faraddr ObjData_09 + 21182
    .faraddr ObjData_09 + 21204
    .faraddr ObjData_09 + 20944
    .faraddr ObjData_09 + 21226
    .faraddr ObjData_09 + 21248
    .faraddr ObjData_09 + 21270
    .faraddr ObjData_09 + 20886
    .faraddr ObjData_09 + 21288
    .faraddr ObjData_09 + 21306
    .faraddr ObjData_09 + 21328
    .faraddr ObjData_09 + 20944
    .faraddr ObjData_09 + 21346
    .faraddr ObjData_09 + 21364
    .faraddr ObjData_06 + 20722
    .faraddr ObjData_06 + 20748
    .faraddr ObjData_06 + 20774
    .faraddr ObjData_06 + 20800
    .faraddr ObjData_09 + 21390
    .faraddr ObjData_09 + 21416
    .faraddr ObjData_09 + 21442
    .faraddr ObjData_09 + 21460
    .faraddr ObjData_09 + 21478
    .faraddr ObjData_09 + 21496
    .faraddr ObjData_09 + 21514
    .faraddr ObjData_09 + 21532
    .faraddr ObjData_09 + 21550
    .faraddr ObjData_09 + 21572
    .faraddr ObjData_09 + 21594
    .faraddr ObjData_09 + 21620
    .faraddr ObjData_09 + 21646
    .faraddr ObjData_09 + 21672
    .faraddr ObjData_09 + 21698
    .faraddr ObjData_09 + 21724
    .faraddr ObjData_09 + 21750
    .faraddr ObjData_09 + 21772
    .faraddr ObjData_09 + 21798
    .faraddr ObjData_09 + 21824
    .faraddr ObjData_09 + 21850
    .faraddr ObjData_09 + 21876
    .faraddr ObjData_09 + 21902
    .faraddr ObjData_09 + 21928
    .faraddr ObjData_09 + 21954
    .faraddr ObjData_09 + 21980
    .faraddr ObjData_09 + 22006
    .faraddr ObjData_09 + 22032
    .faraddr ObjData_09 + 22054
    .faraddr ObjData_09 + 21364
    .faraddr ObjData_09 + 21514
    .faraddr ObjData_09 + 21248
    .faraddr ObjData_09 + 21306
    .faraddr ObjData_09 + 22076
    .faraddr ObjData_09 + 22118
    .faraddr ObjData_09 + 22160
    .faraddr ObjData_09 + 22186
    .faraddr ObjData_09 + 22208
    .faraddr ObjData_09 + 22234
    .faraddr ObjData_09 + 22256
    .faraddr ObjData_09 + 22282
    .faraddr ObjData_09 + 22304
    .faraddr ObjData_09 + 22334
    .faraddr ObjData_09 + 22356
    .faraddr ObjData_09 + 22378
    .faraddr ObjData_09 + 22400
    .faraddr ObjData_09 + 22422
    .faraddr ObjData_09 + 22440
    .faraddr ObjData_09 + 22422
    .faraddr ObjData_09 + 22440
    .faraddr ObjData_09 + 22458
    .faraddr ObjData_09 + 22480
    .faraddr ObjData_09 + 22502
    .faraddr ObjData_09 + 22568
    .faraddr ObjData_09 + 22582
    .faraddr ObjData_09 + 22608
    .faraddr ObjData_09 + 22618
    .faraddr ObjData_09 + 22628
    .faraddr ObjData_09 + 22638
    .faraddr ObjData_09 + 22656
    .faraddr ObjData_09 + 22674
    .faraddr ObjData_09 + 22688
    .faraddr ObjData_09 + 22702
    .faraddr ObjData_06 + 22136
    .faraddr ObjData_09 + 22716
    .faraddr ObjData_09 + 22730
    .faraddr 0
    .faraddr ObjData_09 + 22756
    .faraddr ObjData_09 + 22810
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 22828
    .faraddr ObjData_09 + 23090
    .faraddr ObjData_09 + 23348
    .faraddr ObjData_09 + 23866
    .faraddr ObjData_09 + 24124
    .faraddr ObjData_09 + 24254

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
    .faraddr ObjData_09 + 25464                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_09 + 27158                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_13
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 846                         ; PH_NIDS
    .faraddr ObjData_09 + 30196                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_13
ObjLists_13:
    .faraddr ObjData_06 + 28834
    .faraddr ObjData_06 + 28834
    .faraddr ObjData_06 + 28848
    .faraddr ObjData_06 + 28866
    .faraddr ObjData_06 + 28884
    .faraddr ObjData_06 + 28898
    .faraddr ObjData_06 + 28912
    .faraddr ObjData_06 + 28926
    .faraddr ObjData_06 + 28940
    .faraddr ObjData_06 + 28954
    .faraddr ObjData_06 + 28968
    .faraddr ObjData_06 + 28986
    .faraddr ObjData_06 + 29004
    .faraddr ObjData_06 + 29022
    .faraddr ObjData_06 + 29036
    .faraddr ObjData_06 + 29054
    .faraddr ObjData_06 + 29072
    .faraddr ObjData_06 + 29090
    .faraddr ObjData_06 + 29104
    .faraddr ObjData_06 + 29118
    .faraddr ObjData_06 + 29136
    .faraddr ObjData_06 + 29154
    .faraddr ObjData_06 + 29172
    .faraddr ObjData_06 + 29186
    .faraddr ObjData_06 + 29200
    .faraddr ObjData_06 + 29218
    .faraddr ObjData_06 + 29232
    .faraddr ObjData_06 + 29246
    .faraddr ObjData_06 + 29260
    .faraddr ObjData_06 + 29282
    .faraddr ObjData_06 + 29300
    .faraddr ObjData_06 + 29318
    .faraddr ObjData_06 + 29332
    .faraddr ObjData_06 + 29350
    .faraddr ObjData_06 + 29368
    .faraddr ObjData_06 + 29386
    .faraddr ObjData_06 + 29404
    .faraddr ObjData_06 + 29430
    .faraddr ObjData_06 + 29448
    .faraddr ObjData_06 + 29458
    .faraddr ObjData_06 + 29468
    .faraddr ObjData_06 + 29482
    .faraddr ObjData_06 + 29496
    .faraddr ObjData_06 + 29510
    .faraddr ObjData_06 + 29524
    .faraddr ObjData_06 + 29550
    .faraddr ObjData_06 + 29564
    .faraddr ObjData_06 + 29578
    .faraddr ObjData_06 + 29592
    .faraddr ObjData_06 + 29610
    .faraddr ObjData_06 + 29632
    .faraddr ObjData_06 + 29654
    .faraddr ObjData_06 + 29386
    .faraddr ObjData_06 + 29680
    .faraddr ObjData_06 + 29702
    .faraddr ObjData_06 + 29724
    .faraddr ObjData_06 + 29746
    .faraddr ObjData_06 + 29760
    .faraddr ObjData_06 + 29774
    .faraddr ObjData_06 + 29784
    .faraddr ObjData_06 + 29818
    .faraddr ObjData_06 + 29832
    .faraddr ObjData_06 + 29842
    .faraddr ObjData_06 + 29852
    .faraddr ObjData_06 + 29862
    .faraddr ObjData_06 + 29884
    .faraddr ObjData_06 + 29906
    .faraddr ObjData_06 + 29928
    .faraddr ObjData_06 + 29950
    .faraddr ObjData_06 + 29972
    .faraddr ObjData_06 + 29986
    .faraddr ObjData_06 + 29986
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 29282
    .faraddr ObjData_06 + 29350
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30074
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30140
    .faraddr ObjData_06 + 30178
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30244
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30310
    .faraddr ObjData_06 + 30376
    .faraddr ObjData_06 + 30386
    .faraddr ObjData_06 + 30396
    .faraddr ObjData_06 + 30406
    .faraddr ObjData_09 + 28552
    .faraddr ObjData_09 + 28570
    .faraddr ObjData_06 + 30456
    .faraddr ObjData_06 + 30470
    .faraddr ObjData_06 + 30484
    .faraddr ObjData_06 + 30012
    .faraddr ObjData_06 + 30012
    .faraddr 0
    .faraddr ObjData_06 + 30498
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_09 + 28584
    .faraddr ObjData_09 + 28846
    .faraddr ObjData_09 + 29104
    .faraddr ObjData_09 + 29622
    .faraddr ObjData_09 + 29880
    .faraddr ObjData_09 + 30010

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
    .faraddr ObjData_10 + 1738                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_14
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 868                         ; PH_NIDS
    .faraddr ObjData_10 + 7350                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_14
ObjLists_14:
    .faraddr ObjData_10 + 2956
    .faraddr ObjData_10 + 2956
    .faraddr ObjData_10 + 2978
    .faraddr ObjData_10 + 3000
    .faraddr ObjData_10 + 3022
    .faraddr ObjData_10 + 3044
    .faraddr ObjData_10 + 3066
    .faraddr ObjData_10 + 3084
    .faraddr ObjData_10 + 3102
    .faraddr ObjData_10 + 3128
    .faraddr ObjData_10 + 3150
    .faraddr ObjData_10 + 3168
    .faraddr ObjData_10 + 3190
    .faraddr ObjData_10 + 3212
    .faraddr ObjData_10 + 3230
    .faraddr ObjData_10 + 3248
    .faraddr ObjData_10 + 3270
    .faraddr ObjData_10 + 3292
    .faraddr ObjData_10 + 3314
    .faraddr ObjData_10 + 3190
    .faraddr ObjData_10 + 3212
    .faraddr ObjData_10 + 3340
    .faraddr ObjData_10 + 3362
    .faraddr ObjData_10 + 3066
    .faraddr ObjData_10 + 3384
    .faraddr ObjData_10 + 3406
    .faraddr ObjData_10 + 3428
    .faraddr ObjData_10 + 3150
    .faraddr ObjData_10 + 3450
    .faraddr ObjData_10 + 3472
    .faraddr ObjData_10 + 3494
    .faraddr ObjData_10 + 3066
    .faraddr ObjData_10 + 3512
    .faraddr ObjData_10 + 3530
    .faraddr ObjData_10 + 3552
    .faraddr ObjData_10 + 3150
    .faraddr ObjData_10 + 3570
    .faraddr ObjData_10 + 3588
    .faraddr ObjData_10 + 3614
    .faraddr ObjData_10 + 3640
    .faraddr ObjData_08 + 12380
    .faraddr ObjData_10 + 3666
    .faraddr ObjData_10 + 3692
    .faraddr ObjData_10 + 3718
    .faraddr ObjData_10 + 3744
    .faraddr ObjData_10 + 3762
    .faraddr ObjData_10 + 3780
    .faraddr ObjData_10 + 3798
    .faraddr ObjData_10 + 3816
    .faraddr ObjData_10 + 3834
    .faraddr ObjData_10 + 3852
    .faraddr ObjData_10 + 3874
    .faraddr ObjData_10 + 3896
    .faraddr ObjData_10 + 3922
    .faraddr ObjData_10 + 3948
    .faraddr ObjData_10 + 3974
    .faraddr ObjData_10 + 4000
    .faraddr ObjData_10 + 4026
    .faraddr ObjData_10 + 4052
    .faraddr ObjData_10 + 4074
    .faraddr ObjData_10 + 4100
    .faraddr ObjData_10 + 4126
    .faraddr ObjData_10 + 4152
    .faraddr ObjData_10 + 4178
    .faraddr ObjData_10 + 4204
    .faraddr ObjData_10 + 4230
    .faraddr ObjData_10 + 4256
    .faraddr ObjData_10 + 4282
    .faraddr ObjData_10 + 4308
    .faraddr ObjData_10 + 4334
    .faraddr ObjData_07 + 4860
    .faraddr ObjData_10 + 3588
    .faraddr ObjData_10 + 3816
    .faraddr ObjData_10 + 3472
    .faraddr ObjData_10 + 3530
    .faraddr ObjData_10 + 4356
    .faraddr ObjData_10 + 4398
    .faraddr ObjData_10 + 4440
    .faraddr ObjData_10 + 4466
    .faraddr ObjData_10 + 4488
    .faraddr ObjData_10 + 4514
    .faraddr ObjData_10 + 4536
    .faraddr ObjData_10 + 4562
    .faraddr ObjData_10 + 4584
    .faraddr ObjData_10 + 4614
    .faraddr ObjData_10 + 4636
    .faraddr ObjData_10 + 4658
    .faraddr ObjData_10 + 4680
    .faraddr ObjData_10 + 4702
    .faraddr ObjData_10 + 4720
    .faraddr ObjData_10 + 4702
    .faraddr ObjData_10 + 4720
    .faraddr ObjData_10 + 4738
    .faraddr ObjData_10 + 4760
    .faraddr ObjData_10 + 4782
    .faraddr ObjData_10 + 4848
    .faraddr ObjData_10 + 4862
    .faraddr ObjData_10 + 4888
    .faraddr ObjData_10 + 4898
    .faraddr ObjData_10 + 4908
    .faraddr ObjData_10 + 4918
    .faraddr ObjData_10 + 4936
    .faraddr ObjData_10 + 4954
    .faraddr ObjData_10 + 4968
    .faraddr ObjData_10 + 4982
    .faraddr ObjData_10 + 4996
    .faraddr ObjData_10 + 5010
    .faraddr ObjData_10 + 5024
    .faraddr 0
    .faraddr ObjData_10 + 5050
    .faraddr ObjData_10 + 5104
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 5122
    .faraddr ObjData_10 + 5236
    .faraddr ObjData_10 + 5990
    .faraddr ObjData_10 + 6424
    .faraddr ObjData_10 + 6910
    .faraddr ObjData_10 + 6968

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
    .faraddr ObjData_10 + 8374                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_10 + 9968                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_15
    .byte 134                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 796                         ; PH_NIDS
    .faraddr ObjData_10 + 15002                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_15
ObjLists_15:
    .faraddr ObjData_10 + 11186
    .faraddr ObjData_10 + 11186
    .faraddr ObjData_10 + 11200
    .faraddr ObjData_10 + 11218
    .faraddr ObjData_10 + 11236
    .faraddr ObjData_10 + 11250
    .faraddr ObjData_10 + 11264
    .faraddr ObjData_10 + 11278
    .faraddr ObjData_10 + 11292
    .faraddr ObjData_10 + 11306
    .faraddr ObjData_10 + 11320
    .faraddr ObjData_10 + 11338
    .faraddr ObjData_10 + 11356
    .faraddr ObjData_10 + 11374
    .faraddr ObjData_10 + 11388
    .faraddr ObjData_10 + 11406
    .faraddr ObjData_10 + 11424
    .faraddr ObjData_10 + 11442
    .faraddr ObjData_10 + 11456
    .faraddr ObjData_10 + 11470
    .faraddr ObjData_10 + 11488
    .faraddr ObjData_10 + 11506
    .faraddr ObjData_10 + 11524
    .faraddr ObjData_10 + 11538
    .faraddr ObjData_10 + 11552
    .faraddr ObjData_10 + 11570
    .faraddr ObjData_10 + 11584
    .faraddr ObjData_10 + 11598
    .faraddr ObjData_10 + 11612
    .faraddr ObjData_10 + 11634
    .faraddr ObjData_10 + 11652
    .faraddr ObjData_10 + 11670
    .faraddr ObjData_10 + 11684
    .faraddr ObjData_10 + 11702
    .faraddr ObjData_10 + 11720
    .faraddr ObjData_10 + 11738
    .faraddr ObjData_10 + 11756
    .faraddr ObjData_10 + 11782
    .faraddr ObjData_10 + 11800
    .faraddr ObjData_10 + 11810
    .faraddr ObjData_10 + 11820
    .faraddr ObjData_10 + 11834
    .faraddr ObjData_10 + 11848
    .faraddr ObjData_10 + 11862
    .faraddr ObjData_10 + 11876
    .faraddr ObjData_10 + 11902
    .faraddr ObjData_06 + 28834
    .faraddr ObjData_10 + 11916
    .faraddr ObjData_10 + 11930
    .faraddr ObjData_10 + 11948
    .faraddr ObjData_10 + 11970
    .faraddr ObjData_10 + 3640
    .faraddr ObjData_10 + 11738
    .faraddr ObjData_10 + 11992
    .faraddr ObjData_08 + 20390
    .faraddr ObjData_10 + 12014
    .faraddr ObjData_10 + 12036
    .faraddr ObjData_10 + 12050
    .faraddr ObjData_10 + 12064
    .faraddr ObjData_10 + 12074
    .faraddr ObjData_10 + 12108
    .faraddr ObjData_10 + 12122
    .faraddr ObjData_10 + 12132
    .faraddr ObjData_10 + 12142
    .faraddr ObjData_10 + 12152
    .faraddr ObjData_10 + 12174
    .faraddr ObjData_10 + 12196
    .faraddr ObjData_10 + 12218
    .faraddr ObjData_10 + 12240
    .faraddr ObjData_08 + 29856
    .faraddr ObjData_10 + 12262
    .faraddr ObjData_10 + 12262
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 11634
    .faraddr ObjData_10 + 11702
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12350
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12416
    .faraddr ObjData_10 + 12454
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12520
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_08 + 13008
    .faraddr ObjData_10 + 12586
    .faraddr ObjData_10 + 12596
    .faraddr ObjData_10 + 12606
    .faraddr ObjData_10 + 12616
    .faraddr ObjData_10 + 12634
    .faraddr ObjData_10 + 12652
    .faraddr ObjData_10 + 12666
    .faraddr ObjData_10 + 12680
    .faraddr ObjData_10 + 12694
    .faraddr ObjData_10 + 12288
    .faraddr ObjData_10 + 12288
    .faraddr 0
    .faraddr ObjData_10 + 12708
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 12774
    .faraddr ObjData_10 + 12888
    .faraddr ObjData_10 + 13642
    .faraddr ObjData_10 + 14076
    .faraddr ObjData_10 + 14562
    .faraddr ObjData_10 + 14620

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
    .faraddr ObjData_10 + 16026                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_10 + 18132                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_16
    .byte 137                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1052                         ; PH_NIDS
    .faraddr ObjData_10 + 23852                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_16
ObjLists_16:
    .faraddr ObjData_10 + 19406
    .faraddr ObjData_10 + 19406
    .faraddr ObjData_10 + 19428
    .faraddr ObjData_10 + 19450
    .faraddr ObjData_09 + 21138
    .faraddr ObjData_09 + 21160
    .faraddr ObjData_10 + 19472
    .faraddr ObjData_10 + 19490
    .faraddr ObjData_10 + 19508
    .faraddr ObjData_10 + 19534
    .faraddr ObjData_10 + 19556
    .faraddr ObjData_10 + 19574
    .faraddr ObjData_10 + 19596
    .faraddr ObjData_10 + 19618
    .faraddr ObjData_10 + 19636
    .faraddr ObjData_10 + 19654
    .faraddr ObjData_10 + 19676
    .faraddr ObjData_10 + 19698
    .faraddr ObjData_10 + 19720
    .faraddr ObjData_10 + 19596
    .faraddr ObjData_10 + 19618
    .faraddr ObjData_10 + 19746
    .faraddr ObjData_10 + 19768
    .faraddr ObjData_10 + 19472
    .faraddr ObjData_10 + 19790
    .faraddr ObjData_10 + 19812
    .faraddr ObjData_10 + 19834
    .faraddr ObjData_10 + 19556
    .faraddr ObjData_10 + 19856
    .faraddr ObjData_10 + 19878
    .faraddr ObjData_10 + 19900
    .faraddr ObjData_10 + 19472
    .faraddr ObjData_10 + 19918
    .faraddr ObjData_10 + 19936
    .faraddr ObjData_10 + 19958
    .faraddr ObjData_10 + 19556
    .faraddr ObjData_10 + 19976
    .faraddr ObjData_09 + 6490
    .faraddr ObjData_09 + 6516
    .faraddr ObjData_10 + 19994
    .faraddr ObjData_10 + 20020
    .faraddr ObjData_10 + 20046
    .faraddr ObjData_10 + 20072
    .faraddr ObjData_10 + 20098
    .faraddr ObjData_10 + 20124
    .faraddr ObjData_10 + 20142
    .faraddr ObjData_10 + 20160
    .faraddr ObjData_10 + 20178
    .faraddr ObjData_10 + 20196
    .faraddr ObjData_10 + 20214
    .faraddr ObjData_10 + 20232
    .faraddr ObjData_10 + 20254
    .faraddr ObjData_10 + 20276
    .faraddr ObjData_10 + 20302
    .faraddr ObjData_10 + 20328
    .faraddr ObjData_10 + 20354
    .faraddr ObjData_10 + 20380
    .faraddr ObjData_10 + 20406
    .faraddr ObjData_10 + 20432
    .faraddr ObjData_10 + 20454
    .faraddr ObjData_10 + 20480
    .faraddr ObjData_10 + 20506
    .faraddr ObjData_10 + 20532
    .faraddr ObjData_10 + 20558
    .faraddr ObjData_10 + 20584
    .faraddr ObjData_10 + 20610
    .faraddr ObjData_10 + 20636
    .faraddr ObjData_10 + 20662
    .faraddr ObjData_10 + 20688
    .faraddr ObjData_06 + 21818
    .faraddr ObjData_06 + 21840
    .faraddr ObjData_09 + 6490
    .faraddr ObjData_10 + 20196
    .faraddr ObjData_10 + 19878
    .faraddr ObjData_10 + 19936
    .faraddr ObjData_10 + 20714
    .faraddr ObjData_10 + 20756
    .faraddr ObjData_10 + 20798
    .faraddr ObjData_10 + 20824
    .faraddr ObjData_10 + 20846
    .faraddr ObjData_10 + 20872
    .faraddr ObjData_10 + 20894
    .faraddr ObjData_10 + 20920
    .faraddr ObjData_10 + 20942
    .faraddr ObjData_10 + 20972
    .faraddr ObjData_10 + 20994
    .faraddr ObjData_10 + 21016
    .faraddr ObjData_10 + 21038
    .faraddr ObjData_10 + 21060
    .faraddr ObjData_10 + 21078
    .faraddr ObjData_10 + 21060
    .faraddr ObjData_10 + 21078
    .faraddr ObjData_10 + 21096
    .faraddr ObjData_10 + 21118
    .faraddr ObjData_10 + 21140
    .faraddr ObjData_10 + 21206
    .faraddr ObjData_10 + 21220
    .faraddr ObjData_10 + 21246
    .faraddr ObjData_10 + 21256
    .faraddr ObjData_10 + 21266
    .faraddr ObjData_10 + 21276
    .faraddr ObjData_10 + 21294
    .faraddr ObjData_10 + 21312
    .faraddr ObjData_10 + 21326
    .faraddr ObjData_10 + 21340
    .faraddr ObjData_10 + 21354
    .faraddr ObjData_10 + 21368
    .faraddr ObjData_10 + 21382
    .faraddr 0
    .faraddr ObjData_10 + 21408
    .faraddr ObjData_10 + 21462
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 21480
    .faraddr 0
    .faraddr ObjData_10 + 22266
    .faraddr ObjData_10 + 22524
    .faraddr ObjData_10 + 23038
    .faraddr ObjData_10 + 23552
    .faraddr ObjData_10 + 23810
    .faraddr ObjData_10 + 22266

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
    .faraddr ObjData_10 + 24876                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_10 + 26832                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_17
    .byte 137                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 977                         ; PH_NIDS
    .faraddr ObjData_11 + 300                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_17
ObjLists_17:
    .faraddr ObjData_10 + 28090
    .faraddr ObjData_10 + 28090
    .faraddr ObjData_10 + 28104
    .faraddr ObjData_10 + 28122
    .faraddr ObjData_10 + 28140
    .faraddr ObjData_10 + 28154
    .faraddr ObjData_10 + 28168
    .faraddr ObjData_10 + 28182
    .faraddr ObjData_10 + 28196
    .faraddr ObjData_10 + 28210
    .faraddr ObjData_10 + 28224
    .faraddr ObjData_10 + 28242
    .faraddr ObjData_10 + 28260
    .faraddr ObjData_08 + 29898
    .faraddr ObjData_10 + 28278
    .faraddr ObjData_10 + 28296
    .faraddr ObjData_10 + 28314
    .faraddr ObjData_10 + 28332
    .faraddr ObjData_07 + 27540
    .faraddr ObjData_10 + 28346
    .faraddr ObjData_10 + 28364
    .faraddr ObjData_10 + 28382
    .faraddr ObjData_10 + 28400
    .faraddr ObjData_10 + 28414
    .faraddr ObjData_10 + 28428
    .faraddr ObjData_10 + 28446
    .faraddr ObjData_10 + 28460
    .faraddr ObjData_10 + 28474
    .faraddr ObjData_10 + 28488
    .faraddr ObjData_10 + 28510
    .faraddr ObjData_10 + 28528
    .faraddr ObjData_10 + 28546
    .faraddr ObjData_10 + 28560
    .faraddr ObjData_09 + 13920
    .faraddr ObjData_10 + 28578
    .faraddr ObjData_10 + 28596
    .faraddr ObjData_10 + 28614
    .faraddr ObjData_10 + 28640
    .faraddr ObjData_10 + 28658
    .faraddr ObjData_10 + 28668
    .faraddr ObjData_10 + 28678
    .faraddr ObjData_10 + 28692
    .faraddr ObjData_10 + 28706
    .faraddr ObjData_10 + 28720
    .faraddr ObjData_10 + 28734
    .faraddr ObjData_10 + 28760
    .faraddr ObjData_10 + 28774
    .faraddr ObjData_10 + 28788
    .faraddr ObjData_10 + 28802
    .faraddr ObjData_10 + 28820
    .faraddr ObjData_10 + 28842
    .faraddr ObjData_10 + 28864
    .faraddr ObjData_10 + 28596
    .faraddr ObjData_10 + 28890
    .faraddr ObjData_10 + 28912
    .faraddr ObjData_10 + 28934
    .faraddr ObjData_10 + 28956
    .faraddr ObjData_10 + 28970
    .faraddr ObjData_10 + 28984
    .faraddr ObjData_10 + 28994
    .faraddr ObjData_10 + 29028
    .faraddr ObjData_10 + 29042
    .faraddr ObjData_10 + 29052
    .faraddr ObjData_10 + 29062
    .faraddr ObjData_10 + 29072
    .faraddr ObjData_10 + 29094
    .faraddr ObjData_10 + 29116
    .faraddr ObjData_10 + 29138
    .faraddr ObjData_10 + 29160
    .faraddr ObjData_10 + 29182
    .faraddr ObjData_10 + 29196
    .faraddr ObjData_10 + 29196
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 28510
    .faraddr ObjData_09 + 13920
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29284
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29350
    .faraddr ObjData_10 + 29388
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29454
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29520
    .faraddr ObjData_09 + 22618
    .faraddr ObjData_09 + 22628
    .faraddr ObjData_06 + 22070
    .faraddr ObjData_10 + 29586
    .faraddr ObjData_10 + 29604
    .faraddr ObjData_10 + 29622
    .faraddr ObjData_10 + 29636
    .faraddr ObjData_10 + 29650
    .faraddr ObjData_10 + 29664
    .faraddr ObjData_10 + 29222
    .faraddr ObjData_10 + 29222
    .faraddr 0
    .faraddr ObjData_10 + 29678
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_10 + 29744
    .faraddr 0
    .faraddr ObjData_10 + 30530
    .faraddr ObjData_10 + 30788
    .faraddr ObjData_10 + 31302
    .faraddr ObjData_11 + 0
    .faraddr ObjData_11 + 258
    .faraddr ObjData_10 + 30530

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
    .faraddr ObjData_11 + 1324                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_11 + 3236                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_18
    .byte 133                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 955                         ; PH_NIDS
    .faraddr ObjData_11 + 8388                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_18
ObjLists_18:
    .faraddr ObjData_11 + 4218
    .faraddr ObjData_11 + 4218
    .faraddr ObjData_09 + 20776
    .faraddr ObjData_09 + 20798
    .faraddr ObjData_09 + 20820
    .faraddr ObjData_09 + 20842
    .faraddr ObjData_11 + 4240
    .faraddr ObjData_11 + 4258
    .faraddr ObjData_11 + 4276
    .faraddr ObjData_11 + 4302
    .faraddr ObjData_11 + 4324
    .faraddr ObjData_11 + 4342
    .faraddr ObjData_11 + 4364
    .faraddr ObjData_11 + 4386
    .faraddr ObjData_11 + 4404
    .faraddr ObjData_08 + 20548
    .faraddr ObjData_11 + 4422
    .faraddr ObjData_11 + 4444
    .faraddr ObjData_11 + 4466
    .faraddr ObjData_11 + 4364
    .faraddr ObjData_11 + 4386
    .faraddr ObjData_11 + 4492
    .faraddr ObjData_10 + 19450
    .faraddr ObjData_11 + 4240
    .faraddr ObjData_09 + 21138
    .faraddr ObjData_11 + 4514
    .faraddr ObjData_11 + 4536
    .faraddr ObjData_11 + 4324
    .faraddr ObjData_11 + 4558
    .faraddr ObjData_11 + 4580
    .faraddr ObjData_11 + 4602
    .faraddr ObjData_11 + 4240
    .faraddr ObjData_11 + 4620
    .faraddr ObjData_11 + 4638
    .faraddr ObjData_11 + 4660
    .faraddr ObjData_11 + 4324
    .faraddr ObjData_11 + 4678
    .faraddr ObjData_11 + 4696
    .faraddr ObjData_11 + 4722
    .faraddr ObjData_11 + 4748
    .faraddr ObjData_07 + 12534
    .faraddr ObjData_11 + 4774
    .faraddr ObjData_11 + 4800
    .faraddr ObjData_11 + 4826
    .faraddr ObjData_11 + 4852
    .faraddr ObjData_11 + 4870
    .faraddr ObjData_11 + 4888
    .faraddr ObjData_11 + 4906
    .faraddr ObjData_07 + 27842
    .faraddr ObjData_11 + 4924
    .faraddr ObjData_11 + 4942
    .faraddr ObjData_11 + 4964
    .faraddr ObjData_11 + 4986
    .faraddr ObjData_11 + 5012
    .faraddr ObjData_11 + 5038
    .faraddr ObjData_11 + 5064
    .faraddr ObjData_11 + 5090
    .faraddr ObjData_11 + 5116
    .faraddr ObjData_11 + 5142
    .faraddr ObjData_11 + 5164
    .faraddr ObjData_11 + 5190
    .faraddr ObjData_11 + 5216
    .faraddr ObjData_11 + 5242
    .faraddr ObjData_11 + 5268
    .faraddr ObjData_11 + 5294
    .faraddr ObjData_11 + 5320
    .faraddr ObjData_11 + 5346
    .faraddr ObjData_11 + 5372
    .faraddr ObjData_11 + 5398
    .faraddr ObjData_11 + 5424
    .faraddr ObjData_09 + 22032
    .faraddr ObjData_11 + 4696
    .faraddr ObjData_07 + 27842
    .faraddr ObjData_11 + 4580
    .faraddr ObjData_11 + 4638
    .faraddr ObjData_11 + 5446
    .faraddr ObjData_11 + 5488
    .faraddr ObjData_11 + 5530
    .faraddr ObjData_11 + 5556
    .faraddr ObjData_11 + 5578
    .faraddr ObjData_11 + 5604
    .faraddr ObjData_11 + 5626
    .faraddr ObjData_11 + 5652
    .faraddr ObjData_11 + 5674
    .faraddr ObjData_11 + 5704
    .faraddr ObjData_11 + 5726
    .faraddr ObjData_09 + 22356
    .faraddr ObjData_11 + 5748
    .faraddr ObjData_11 + 5770
    .faraddr ObjData_11 + 5788
    .faraddr ObjData_11 + 5770
    .faraddr ObjData_11 + 5788
    .faraddr ObjData_11 + 5806
    .faraddr ObjData_11 + 5828
    .faraddr ObjData_11 + 5850
    .faraddr ObjData_11 + 5916
    .faraddr ObjData_11 + 5930
    .faraddr ObjData_11 + 5956
    .faraddr ObjData_11 + 5966
    .faraddr ObjData_11 + 5976
    .faraddr ObjData_11 + 5986
    .faraddr ObjData_11 + 6004
    .faraddr ObjData_09 + 22674
    .faraddr ObjData_11 + 6022
    .faraddr ObjData_11 + 6036
    .faraddr ObjData_11 + 6050
    .faraddr ObjData_11 + 6064
    .faraddr ObjData_11 + 6078
    .faraddr 0
    .faraddr ObjData_11 + 6104
    .faraddr ObjData_10 + 21078
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 6158
    .faraddr ObjData_11 + 6224
    .faraddr ObjData_11 + 6802
    .faraddr ObjData_11 + 7252
    .faraddr ObjData_11 + 7746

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
    .faraddr ObjData_11 + 9412                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_11 + 11176                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_19
    .byte 133                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 881                         ; PH_NIDS
    .faraddr ObjData_11 + 15938                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_19
ObjLists_19:
    .faraddr ObjData_11 + 12150
    .faraddr ObjData_11 + 12150
    .faraddr ObjData_11 + 12164
    .faraddr ObjData_11 + 12182
    .faraddr ObjData_11 + 12200
    .faraddr ObjData_11 + 12214
    .faraddr ObjData_11 + 12228
    .faraddr ObjData_11 + 12242
    .faraddr ObjData_11 + 12256
    .faraddr ObjData_11 + 12270
    .faraddr ObjData_11 + 12284
    .faraddr ObjData_11 + 12302
    .faraddr ObjData_11 + 12320
    .faraddr ObjData_11 + 12338
    .faraddr ObjData_11 + 12352
    .faraddr ObjData_11 + 12370
    .faraddr ObjData_11 + 12388
    .faraddr ObjData_11 + 12406
    .faraddr ObjData_11 + 12420
    .faraddr ObjData_11 + 12434
    .faraddr ObjData_11 + 12452
    .faraddr ObjData_11 + 12470
    .faraddr ObjData_11 + 12488
    .faraddr ObjData_11 + 12502
    .faraddr ObjData_11 + 12516
    .faraddr ObjData_11 + 12534
    .faraddr ObjData_11 + 12548
    .faraddr ObjData_11 + 12562
    .faraddr ObjData_11 + 12576
    .faraddr ObjData_11 + 12598
    .faraddr ObjData_11 + 12616
    .faraddr ObjData_11 + 12634
    .faraddr ObjData_06 + 20346
    .faraddr ObjData_06 + 20364
    .faraddr ObjData_08 + 3978
    .faraddr ObjData_11 + 12648
    .faraddr ObjData_11 + 12666
    .faraddr ObjData_07 + 4710
    .faraddr ObjData_11 + 12692
    .faraddr ObjData_11 + 12702
    .faraddr ObjData_11 + 12712
    .faraddr ObjData_07 + 27540
    .faraddr ObjData_11 + 12726
    .faraddr ObjData_11 + 12740
    .faraddr ObjData_07 + 4812
    .faraddr ObjData_11 + 12754
    .faraddr ObjData_11 + 12768
    .faraddr ObjData_11 + 12782
    .faraddr ObjData_07 + 12440
    .faraddr ObjData_11 + 12796
    .faraddr ObjData_11 + 12818
    .faraddr ObjData_11 + 12840
    .faraddr ObjData_11 + 12648
    .faraddr ObjData_11 + 12866
    .faraddr ObjData_11 + 12888
    .faraddr ObjData_11 + 12910
    .faraddr ObjData_11 + 12932
    .faraddr ObjData_11 + 12946
    .faraddr ObjData_11 + 12960
    .faraddr ObjData_11 + 12970
    .faraddr ObjData_11 + 13004
    .faraddr ObjData_11 + 13018
    .faraddr ObjData_11 + 13028
    .faraddr ObjData_11 + 13038
    .faraddr ObjData_11 + 13048
    .faraddr ObjData_11 + 13070
    .faraddr ObjData_11 + 13092
    .faraddr ObjData_11 + 13114
    .faraddr ObjData_11 + 13136
    .faraddr ObjData_11 + 13158
    .faraddr ObjData_11 + 13172
    .faraddr ObjData_11 + 13172
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 12598
    .faraddr ObjData_06 + 20364
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13260
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13326
    .faraddr ObjData_11 + 13364
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13430
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13496
    .faraddr ObjData_11 + 13562
    .faraddr ObjData_11 + 13572
    .faraddr ObjData_11 + 13582
    .faraddr ObjData_11 + 13592
    .faraddr ObjData_11 + 13610
    .faraddr ObjData_09 + 28570
    .faraddr ObjData_11 + 13628
    .faraddr ObjData_06 + 30456
    .faraddr ObjData_06 + 30470
    .faraddr ObjData_11 + 13198
    .faraddr ObjData_11 + 13198
    .faraddr 0
    .faraddr ObjData_11 + 13642
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 13708
    .faraddr ObjData_11 + 13774
    .faraddr ObjData_11 + 14352
    .faraddr ObjData_11 + 14802
    .faraddr ObjData_11 + 15296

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
    .faraddr ObjData_11 + 16962                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_11 + 19272                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_20
    .byte 170                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1154                         ; PH_NIDS
    .faraddr ObjData_11 + 25192                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_20
ObjLists_20:
    .faraddr ObjData_11 + 20566
    .faraddr ObjData_11 + 20566
    .faraddr ObjData_11 + 20588
    .faraddr ObjData_11 + 20610
    .faraddr ObjData_08 + 3410
    .faraddr ObjData_08 + 20178
    .faraddr ObjData_11 + 20632
    .faraddr ObjData_11 + 20650
    .faraddr ObjData_11 + 20668
    .faraddr ObjData_11 + 20694
    .faraddr ObjData_11 + 20716
    .faraddr ObjData_11 + 20734
    .faraddr ObjData_11 + 20756
    .faraddr ObjData_11 + 20778
    .faraddr ObjData_06 + 29004
    .faraddr ObjData_11 + 20796
    .faraddr ObjData_11 + 20818
    .faraddr ObjData_11 + 20840
    .faraddr ObjData_08 + 3750
    .faraddr ObjData_11 + 20756
    .faraddr ObjData_11 + 20778
    .faraddr ObjData_11 + 20862
    .faraddr ObjData_07 + 4476
    .faraddr ObjData_11 + 20632
    .faraddr ObjData_07 + 4498
    .faraddr ObjData_11 + 20884
    .faraddr ObjData_11 + 20906
    .faraddr ObjData_11 + 20716
    .faraddr ObjData_11 + 20928
    .faraddr ObjData_11 + 20950
    .faraddr ObjData_11 + 20972
    .faraddr ObjData_11 + 20632
    .faraddr ObjData_11 + 20990
    .faraddr ObjData_11 + 21008
    .faraddr ObjData_11 + 21030
    .faraddr ObjData_11 + 20716
    .faraddr ObjData_11 + 21048
    .faraddr ObjData_11 + 21066
    .faraddr ObjData_09 + 21090
    .faraddr ObjData_06 + 20448
    .faraddr ObjData_11 + 21092
    .faraddr ObjData_11 + 21118
    .faraddr ObjData_11 + 21144
    .faraddr ObjData_11 + 21170
    .faraddr ObjData_11 + 21196
    .faraddr ObjData_11 + 21214
    .faraddr ObjData_11 + 21232
    .faraddr ObjData_11 + 21250
    .faraddr ObjData_11 + 21268
    .faraddr ObjData_11 + 21286
    .faraddr ObjData_11 + 21304
    .faraddr ObjData_11 + 21326
    .faraddr ObjData_11 + 21348
    .faraddr ObjData_11 + 21374
    .faraddr ObjData_11 + 21400
    .faraddr ObjData_11 + 21426
    .faraddr ObjData_11 + 21452
    .faraddr ObjData_11 + 21478
    .faraddr ObjData_11 + 21504
    .faraddr ObjData_11 + 21526
    .faraddr ObjData_11 + 21552
    .faraddr ObjData_11 + 21578
    .faraddr ObjData_11 + 21604
    .faraddr ObjData_11 + 21630
    .faraddr ObjData_11 + 21656
    .faraddr ObjData_11 + 21682
    .faraddr ObjData_11 + 21708
    .faraddr ObjData_11 + 21734
    .faraddr ObjData_11 + 21760
    .faraddr ObjData_11 + 21786
    .faraddr ObjData_11 + 21808
    .faraddr ObjData_11 + 21066
    .faraddr ObjData_11 + 21268
    .faraddr ObjData_11 + 20950
    .faraddr ObjData_11 + 21008
    .faraddr ObjData_11 + 21830
    .faraddr ObjData_11 + 21872
    .faraddr ObjData_11 + 21914
    .faraddr ObjData_11 + 21940
    .faraddr ObjData_11 + 21962
    .faraddr ObjData_11 + 21988
    .faraddr ObjData_11 + 22010
    .faraddr ObjData_11 + 22036
    .faraddr ObjData_11 + 22058
    .faraddr ObjData_11 + 22088
    .faraddr ObjData_11 + 22110
    .faraddr ObjData_11 + 22132
    .faraddr ObjData_11 + 22154
    .faraddr ObjData_10 + 5104
    .faraddr ObjData_11 + 22176
    .faraddr ObjData_10 + 5104
    .faraddr ObjData_11 + 22176
    .faraddr ObjData_11 + 22194
    .faraddr ObjData_11 + 22216
    .faraddr ObjData_11 + 22238
    .faraddr ObjData_11 + 22304
    .faraddr ObjData_11 + 22318
    .faraddr ObjData_11 + 22344
    .faraddr ObjData_11 + 22354
    .faraddr ObjData_11 + 22364
    .faraddr ObjData_11 + 22374
    .faraddr ObjData_11 + 22392
    .faraddr ObjData_11 + 22410
    .faraddr ObjData_11 + 22424
    .faraddr ObjData_11 + 22438
    .faraddr ObjData_11 + 22452
    .faraddr ObjData_11 + 22466
    .faraddr ObjData_11 + 22480
    .faraddr 0
    .faraddr ObjData_11 + 22506
    .faraddr ObjData_11 + 22560
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 22578
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 23124
    .faraddr ObjData_11 + 23510
    .faraddr ObjData_11 + 24024
    .faraddr ObjData_11 + 24058
    .faraddr ObjData_11 + 24088
    .faraddr ObjData_11 + 24122
    .faraddr ObjData_11 + 24172
    .faraddr ObjData_11 + 24222
    .faraddr ObjData_11 + 24272
    .faraddr ObjData_11 + 24318
    .faraddr ObjData_11 + 24348
    .faraddr ObjData_11 + 24382
    .faraddr ObjData_11 + 24420
    .faraddr ObjData_11 + 24458
    .faraddr ObjData_11 + 24500
    .faraddr ObjData_11 + 24538
    .faraddr ObjData_11 + 24588
    .faraddr ObjData_11 + 24638
    .faraddr ObjData_11 + 24680
    .faraddr ObjData_11 + 24730
    .faraddr ObjData_11 + 24760
    .faraddr ObjData_11 + 24794
    .faraddr ObjData_11 + 24824
    .faraddr ObjData_11 + 24858
    .faraddr ObjData_11 + 24892
    .faraddr ObjData_11 + 24938
    .faraddr ObjData_11 + 24976
    .faraddr ObjData_11 + 24824
    .faraddr ObjData_11 + 25022
    .faraddr ObjData_11 + 25056
    .faraddr ObjData_11 + 25090
    .faraddr ObjData_11 + 25090
    .faraddr ObjData_11 + 25132
    .faraddr ObjData_11 + 25132
    .faraddr ObjData_11 + 24824
    .faraddr ObjData_11 + 24824
    .faraddr ObjData_11 + 24794
    .faraddr ObjData_11 + 25132
    .faraddr ObjData_11 + 25158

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
    .faraddr ObjData_11 + 26216                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_11 + 28390                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_21
    .byte 170                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1086                         ; PH_NIDS
    .faraddr ObjData_12 + 1902                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_21
ObjLists_21:
    .faraddr ObjData_11 + 29684
    .faraddr ObjData_11 + 29684
    .faraddr ObjData_11 + 29698
    .faraddr ObjData_11 + 29716
    .faraddr ObjData_11 + 29734
    .faraddr ObjData_11 + 29748
    .faraddr ObjData_11 + 29762
    .faraddr ObjData_11 + 29776
    .faraddr ObjData_11 + 29790
    .faraddr ObjData_11 + 29804
    .faraddr ObjData_11 + 29818
    .faraddr ObjData_11 + 29836
    .faraddr ObjData_11 + 29854
    .faraddr ObjData_10 + 11820
    .faraddr ObjData_11 + 29872
    .faraddr ObjData_11 + 29890
    .faraddr ObjData_11 + 29908
    .faraddr ObjData_11 + 29926
    .faraddr ObjData_11 + 29940
    .faraddr ObjData_11 + 29954
    .faraddr ObjData_11 + 29972
    .faraddr ObjData_11 + 29990
    .faraddr ObjData_11 + 30008
    .faraddr ObjData_11 + 30022
    .faraddr ObjData_11 + 30036
    .faraddr ObjData_11 + 30054
    .faraddr ObjData_11 + 30068
    .faraddr ObjData_08 + 12366
    .faraddr ObjData_11 + 30082
    .faraddr ObjData_11 + 30104
    .faraddr ObjData_11 + 30122
    .faraddr ObjData_11 + 30140
    .faraddr ObjData_11 + 30154
    .faraddr ObjData_11 + 12434
    .faraddr ObjData_11 + 12452
    .faraddr ObjData_08 + 29692
    .faraddr ObjData_11 + 30172
    .faraddr ObjData_08 + 29728
    .faraddr ObjData_11 + 30198
    .faraddr ObjData_11 + 30208
    .faraddr ObjData_11 + 30218
    .faraddr ObjData_06 + 29246
    .faraddr ObjData_10 + 28090
    .faraddr ObjData_11 + 30232
    .faraddr ObjData_11 + 30246
    .faraddr ObjData_11 + 30272
    .faraddr ObjData_11 + 30286
    .faraddr ObjData_11 + 30300
    .faraddr ObjData_11 + 12648
    .faraddr ObjData_11 + 30314
    .faraddr ObjData_11 + 30336
    .faraddr ObjData_09 + 6010
    .faraddr ObjData_08 + 29692
    .faraddr ObjData_11 + 30358
    .faraddr ObjData_11 + 30380
    .faraddr ObjData_11 + 30402
    .faraddr ObjData_11 + 30424
    .faraddr ObjData_11 + 30438
    .faraddr ObjData_11 + 30452
    .faraddr ObjData_11 + 30462
    .faraddr ObjData_11 + 30496
    .faraddr ObjData_11 + 30510
    .faraddr ObjData_11 + 30520
    .faraddr ObjData_11 + 30530
    .faraddr ObjData_11 + 30540
    .faraddr ObjData_11 + 30562
    .faraddr ObjData_11 + 30584
    .faraddr ObjData_11 + 30606
    .faraddr ObjData_11 + 30628
    .faraddr ObjData_11 + 30650
    .faraddr ObjData_11 + 30664
    .faraddr ObjData_11 + 30664
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30104
    .faraddr ObjData_11 + 12434
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30752
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30818
    .faraddr ObjData_11 + 30856
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30922
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30988
    .faraddr ObjData_11 + 31054
    .faraddr ObjData_11 + 31064
    .faraddr ObjData_11 + 31074
    .faraddr ObjData_11 + 31084
    .faraddr ObjData_11 + 31102
    .faraddr ObjData_11 + 31120
    .faraddr ObjData_11 + 31134
    .faraddr ObjData_11 + 31148
    .faraddr ObjData_11 + 31162
    .faraddr ObjData_11 + 30690
    .faraddr ObjData_11 + 30690
    .faraddr 0
    .faraddr ObjData_11 + 31176
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_11 + 31242
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 0
    .faraddr ObjData_12 + 386
    .faraddr ObjData_12 + 900
    .faraddr ObjData_12 + 934
    .faraddr ObjData_12 + 964
    .faraddr ObjData_12 + 998
    .faraddr ObjData_12 + 1048
    .faraddr ObjData_12 + 1098
    .faraddr ObjData_12 + 1148
    .faraddr ObjData_12 + 1194
    .faraddr ObjData_12 + 1224
    .faraddr ObjData_12 + 1258
    .faraddr ObjData_12 + 1296
    .faraddr ObjData_12 + 1334
    .faraddr ObjData_12 + 1376
    .faraddr ObjData_12 + 1414
    .faraddr ObjData_12 + 1464
    .faraddr ObjData_12 + 1514
    .faraddr ObjData_12 + 1556
    .faraddr ObjData_12 + 1606
    .faraddr ObjData_12 + 1636
    .faraddr ObjData_11 + 24794
    .faraddr ObjData_11 + 24824
    .faraddr ObjData_12 + 1670
    .faraddr ObjData_12 + 1704
    .faraddr ObjData_12 + 1750
    .faraddr ObjData_12 + 1788
    .faraddr ObjData_11 + 24824
    .faraddr ObjData_12 + 1834
    .faraddr ObjData_12 + 1868
    .faraddr ObjData_11 + 25090
    .faraddr ObjData_11 + 25090
    .faraddr ObjData_11 + 25132
    .faraddr ObjData_11 + 25132
    .faraddr ObjData_11 + 24824
    .faraddr ObjData_11 + 24824
    .faraddr ObjData_11 + 24794
    .faraddr ObjData_11 + 25132
    .faraddr ObjData_11 + 25158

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
    .faraddr ObjData_12 + 2926                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_12 + 5228                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_22
    .byte 142                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1150                         ; PH_NIDS
    .faraddr ObjData_12 + 10948                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_22
ObjLists_22:
    .faraddr ObjData_12 + 6738
    .faraddr ObjData_12 + 6738
    .faraddr ObjData_12 + 6760
    .faraddr ObjData_12 + 6782
    .faraddr ObjData_09 + 6212
    .faraddr ObjData_09 + 6234
    .faraddr ObjData_12 + 6804
    .faraddr ObjData_12 + 6822
    .faraddr ObjData_07 + 5112
    .faraddr ObjData_12 + 6840
    .faraddr ObjData_12 + 6862
    .faraddr ObjData_12 + 6880
    .faraddr ObjData_10 + 4636
    .faraddr ObjData_06 + 20994
    .faraddr ObjData_12 + 6902
    .faraddr ObjData_12 + 6920
    .faraddr ObjData_12 + 6942
    .faraddr ObjData_12 + 6964
    .faraddr ObjData_12 + 6986
    .faraddr ObjData_10 + 4636
    .faraddr ObjData_06 + 20994
    .faraddr ObjData_12 + 7012
    .faraddr ObjData_08 + 21498
    .faraddr ObjData_12 + 6804
    .faraddr ObjData_08 + 21520
    .faraddr ObjData_12 + 7034
    .faraddr ObjData_12 + 7056
    .faraddr ObjData_12 + 6862
    .faraddr ObjData_12 + 7078
    .faraddr ObjData_12 + 7100
    .faraddr ObjData_12 + 7122
    .faraddr ObjData_12 + 6804
    .faraddr ObjData_12 + 7140
    .faraddr ObjData_12 + 7158
    .faraddr ObjData_12 + 7180
    .faraddr ObjData_12 + 6862
    .faraddr ObjData_12 + 7198
    .faraddr ObjData_12 + 7216
    .faraddr ObjData_12 + 7242
    .faraddr ObjData_12 + 7268
    .faraddr ObjData_12 + 7294
    .faraddr ObjData_12 + 7320
    .faraddr ObjData_12 + 7346
    .faraddr ObjData_12 + 7372
    .faraddr ObjData_12 + 7398
    .faraddr ObjData_12 + 7416
    .faraddr ObjData_12 + 7434
    .faraddr ObjData_12 + 7452
    .faraddr ObjData_12 + 7470
    .faraddr ObjData_12 + 7488
    .faraddr ObjData_12 + 7506
    .faraddr ObjData_12 + 7528
    .faraddr ObjData_12 + 7550
    .faraddr ObjData_12 + 7576
    .faraddr ObjData_12 + 7602
    .faraddr ObjData_12 + 7628
    .faraddr ObjData_12 + 7654
    .faraddr ObjData_12 + 7680
    .faraddr ObjData_12 + 7706
    .faraddr ObjData_12 + 7728
    .faraddr ObjData_12 + 7754
    .faraddr ObjData_12 + 7780
    .faraddr ObjData_12 + 7806
    .faraddr ObjData_12 + 7832
    .faraddr ObjData_12 + 7858
    .faraddr ObjData_12 + 7884
    .faraddr ObjData_12 + 7910
    .faraddr ObjData_12 + 7936
    .faraddr ObjData_12 + 7962
    .faraddr ObjData_12 + 7988
    .faraddr ObjData_12 + 8010
    .faraddr ObjData_12 + 7216
    .faraddr ObjData_12 + 7470
    .faraddr ObjData_12 + 7100
    .faraddr ObjData_12 + 7158
    .faraddr ObjData_12 + 8032
    .faraddr ObjData_12 + 8074
    .faraddr ObjData_12 + 8116
    .faraddr ObjData_12 + 8142
    .faraddr ObjData_12 + 8164
    .faraddr ObjData_12 + 8190
    .faraddr ObjData_12 + 8212
    .faraddr ObjData_12 + 8238
    .faraddr ObjData_12 + 8260
    .faraddr ObjData_12 + 8290
    .faraddr ObjData_12 + 8312
    .faraddr ObjData_12 + 8334
    .faraddr ObjData_12 + 8356
    .faraddr ObjData_12 + 8378
    .faraddr ObjData_12 + 8396
    .faraddr ObjData_12 + 8378
    .faraddr ObjData_12 + 8396
    .faraddr ObjData_12 + 8414
    .faraddr ObjData_12 + 8436
    .faraddr ObjData_12 + 8458
    .faraddr ObjData_12 + 8524
    .faraddr ObjData_12 + 8538
    .faraddr ObjData_12 + 8564
    .faraddr ObjData_12 + 8574
    .faraddr ObjData_12 + 8584
    .faraddr ObjData_12 + 8594
    .faraddr ObjData_12 + 8612
    .faraddr ObjData_12 + 8630
    .faraddr ObjData_12 + 8644
    .faraddr ObjData_12 + 8658
    .faraddr ObjData_12 + 8672
    .faraddr ObjData_12 + 8686
    .faraddr ObjData_12 + 8700
    .faraddr 0
    .faraddr ObjData_12 + 8726
    .faraddr ObjData_12 + 8780
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 8798
    .faraddr ObjData_12 + 9604
    .faraddr ObjData_12 + 10366
    .faraddr ObjData_12 + 10624
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 10882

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
    .faraddr ObjData_12 + 11972                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_12 + 14122                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_23
    .byte 142                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1074                         ; PH_NIDS
    .faraddr ObjData_12 + 19134                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_23
ObjLists_23:
    .faraddr ObjData_12 + 15616
    .faraddr ObjData_12 + 15616
    .faraddr ObjData_12 + 15630
    .faraddr ObjData_12 + 15648
    .faraddr ObjData_12 + 15666
    .faraddr ObjData_12 + 15680
    .faraddr ObjData_12 + 15694
    .faraddr ObjData_12 + 15708
    .faraddr ObjData_12 + 15722
    .faraddr ObjData_12 + 15736
    .faraddr ObjData_12 + 15750
    .faraddr ObjData_12 + 15768
    .faraddr ObjData_09 + 13858
    .faraddr ObjData_07 + 12506
    .faraddr ObjData_12 + 15786
    .faraddr ObjData_12 + 15804
    .faraddr ObjData_12 + 15822
    .faraddr ObjData_12 + 15840
    .faraddr ObjData_12 + 15854
    .faraddr ObjData_10 + 28596
    .faraddr ObjData_12 + 15868
    .faraddr ObjData_12 + 15886
    .faraddr ObjData_12 + 15904
    .faraddr ObjData_12 + 15918
    .faraddr ObjData_12 + 15932
    .faraddr ObjData_12 + 15950
    .faraddr ObjData_12 + 15964
    .faraddr ObjData_12 + 15978
    .faraddr ObjData_12 + 15992
    .faraddr ObjData_12 + 16014
    .faraddr ObjData_12 + 16032
    .faraddr ObjData_12 + 16050
    .faraddr ObjData_12 + 16064
    .faraddr ObjData_10 + 28802
    .faraddr ObjData_07 + 5340
    .faraddr ObjData_07 + 5358
    .faraddr ObjData_12 + 16082
    .faraddr ObjData_12 + 16108
    .faraddr ObjData_12 + 16126
    .faraddr ObjData_12 + 16136
    .faraddr ObjData_12 + 16146
    .faraddr ObjData_12 + 16160
    .faraddr ObjData_12 + 16174
    .faraddr ObjData_12 + 16188
    .faraddr ObjData_12 + 16202
    .faraddr ObjData_12 + 16228
    .faraddr ObjData_12 + 16242
    .faraddr ObjData_12 + 16256
    .faraddr ObjData_12 + 16270
    .faraddr ObjData_12 + 16288
    .faraddr ObjData_12 + 16310
    .faraddr ObjData_12 + 16332
    .faraddr ObjData_07 + 5358
    .faraddr ObjData_12 + 16358
    .faraddr ObjData_12 + 16380
    .faraddr ObjData_12 + 16402
    .faraddr ObjData_12 + 16424
    .faraddr ObjData_12 + 16438
    .faraddr ObjData_12 + 16452
    .faraddr ObjData_12 + 16462
    .faraddr ObjData_12 + 16496
    .faraddr ObjData_12 + 16510
    .faraddr ObjData_12 + 16520
    .faraddr ObjData_12 + 16530
    .faraddr ObjData_12 + 16540
    .faraddr ObjData_12 + 16562
    .faraddr ObjData_12 + 16584
    .faraddr ObjData_12 + 16606
    .faraddr ObjData_12 + 16628
    .faraddr ObjData_12 + 16650
    .faraddr ObjData_12 + 16664
    .faraddr ObjData_12 + 16664
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16014
    .faraddr ObjData_10 + 28802
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16752
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16818
    .faraddr ObjData_12 + 16856
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16922
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16988
    .faraddr ObjData_12 + 17054
    .faraddr ObjData_12 + 17064
    .faraddr ObjData_12 + 17074
    .faraddr ObjData_12 + 17084
    .faraddr ObjData_12 + 17102
    .faraddr ObjData_12 + 17120
    .faraddr ObjData_12 + 17134
    .faraddr ObjData_12 + 17148
    .faraddr ObjData_12 + 17162
    .faraddr ObjData_12 + 16690
    .faraddr ObjData_12 + 16690
    .faraddr 0
    .faraddr ObjData_12 + 17176
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 17242
    .faraddr ObjData_12 + 18048
    .faraddr ObjData_12 + 10366
    .faraddr ObjData_12 + 18810
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 19068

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
    .faraddr ObjData_12 + 20158                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_12 + 22062                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_24
    .byte 145                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 951                         ; PH_NIDS
    .faraddr ObjData_12 + 27756                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_24
ObjLists_24:
    .faraddr ObjData_12 + 23116
    .faraddr ObjData_12 + 23116
    .faraddr ObjData_12 + 23138
    .faraddr ObjData_12 + 23160
    .faraddr ObjData_12 + 23182
    .faraddr ObjData_12 + 23204
    .faraddr ObjData_12 + 23226
    .faraddr ObjData_12 + 23244
    .faraddr ObjData_12 + 23262
    .faraddr ObjData_12 + 23288
    .faraddr ObjData_12 + 23310
    .faraddr ObjData_12 + 23328
    .faraddr ObjData_12 + 23350
    .faraddr ObjData_12 + 23372
    .faraddr ObjData_12 + 23390
    .faraddr ObjData_08 + 3352
    .faraddr ObjData_12 + 23408
    .faraddr ObjData_12 + 23430
    .faraddr ObjData_12 + 23452
    .faraddr ObjData_12 + 23350
    .faraddr ObjData_12 + 23372
    .faraddr ObjData_12 + 23478
    .faraddr ObjData_12 + 23500
    .faraddr ObjData_12 + 23226
    .faraddr ObjData_12 + 23522
    .faraddr ObjData_12 + 23544
    .faraddr ObjData_12 + 23566
    .faraddr ObjData_12 + 23310
    .faraddr ObjData_12 + 23588
    .faraddr ObjData_12 + 23610
    .faraddr ObjData_12 + 23632
    .faraddr ObjData_12 + 23226
    .faraddr ObjData_12 + 23650
    .faraddr ObjData_12 + 23668
    .faraddr ObjData_12 + 23690
    .faraddr ObjData_12 + 23310
    .faraddr ObjData_12 + 23708
    .faraddr ObjData_08 + 12380
    .faraddr ObjData_10 + 3666
    .faraddr ObjData_12 + 23726
    .faraddr ObjData_12 + 23752
    .faraddr ObjData_12 + 23778
    .faraddr ObjData_12 + 23804
    .faraddr ObjData_12 + 23830
    .faraddr ObjData_12 + 23856
    .faraddr ObjData_12 + 23874
    .faraddr ObjData_12 + 23892
    .faraddr ObjData_12 + 23910
    .faraddr ObjData_08 + 29790
    .faraddr ObjData_12 + 23928
    .faraddr ObjData_12 + 23946
    .faraddr ObjData_12 + 23968
    .faraddr ObjData_12 + 23990
    .faraddr ObjData_12 + 24016
    .faraddr ObjData_12 + 24042
    .faraddr ObjData_12 + 24068
    .faraddr ObjData_12 + 24094
    .faraddr ObjData_12 + 24120
    .faraddr ObjData_12 + 24146
    .faraddr ObjData_12 + 24168
    .faraddr ObjData_12 + 24194
    .faraddr ObjData_12 + 24220
    .faraddr ObjData_12 + 24246
    .faraddr ObjData_12 + 24272
    .faraddr ObjData_12 + 24298
    .faraddr ObjData_12 + 24324
    .faraddr ObjData_12 + 24350
    .faraddr ObjData_12 + 24376
    .faraddr ObjData_12 + 24402
    .faraddr ObjData_12 + 24428
    .faraddr ObjData_12 + 24450
    .faraddr ObjData_08 + 12380
    .faraddr ObjData_08 + 29790
    .faraddr ObjData_12 + 23610
    .faraddr ObjData_12 + 23668
    .faraddr ObjData_12 + 24472
    .faraddr ObjData_12 + 24514
    .faraddr ObjData_12 + 24556
    .faraddr ObjData_12 + 24582
    .faraddr ObjData_12 + 24604
    .faraddr ObjData_12 + 24630
    .faraddr ObjData_12 + 24652
    .faraddr ObjData_12 + 24678
    .faraddr ObjData_12 + 24700
    .faraddr ObjData_12 + 24730
    .faraddr ObjData_12 + 24752
    .faraddr ObjData_12 + 24774
    .faraddr ObjData_12 + 24796
    .faraddr ObjData_12 + 16108
    .faraddr ObjData_12 + 24818
    .faraddr ObjData_12 + 16108
    .faraddr ObjData_12 + 24818
    .faraddr ObjData_12 + 24836
    .faraddr ObjData_12 + 24858
    .faraddr ObjData_12 + 24880
    .faraddr ObjData_12 + 16242
    .faraddr ObjData_12 + 24946
    .faraddr ObjData_12 + 24972
    .faraddr ObjData_12 + 24982
    .faraddr ObjData_12 + 24992
    .faraddr ObjData_12 + 25002
    .faraddr ObjData_12 + 25020
    .faraddr ObjData_12 + 25038
    .faraddr ObjData_12 + 25052
    .faraddr ObjData_12 + 25066
    .faraddr ObjData_12 + 25080
    .faraddr ObjData_12 + 25094
    .faraddr ObjData_12 + 25108
    .faraddr 0
    .faraddr ObjData_12 + 25134
    .faraddr ObjData_12 + 25188
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_12 + 25206
    .faraddr ObjData_12 + 25752
    .faraddr ObjData_12 + 26010
    .faraddr ObjData_12 + 26556
    .faraddr ObjData_12 + 26602
    .faraddr ObjData_12 + 26648
    .faraddr ObjData_12 + 26694
    .faraddr ObjData_12 + 26756
    .faraddr ObjData_12 + 26822
    .faraddr ObjData_12 + 26888
    .faraddr ObjData_12 + 26954
    .faraddr ObjData_12 + 26972
    .faraddr ObjData_12 + 27038
    .faraddr ObjData_12 + 27088
    .faraddr ObjData_12 + 27154
    .faraddr ObjData_12 + 27208
    .faraddr ObjData_12 + 27722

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
    .faraddr ObjData_12 + 28780                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_12 + 30544                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_25
    .byte 145                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 881                         ; PH_NIDS
    .faraddr ObjData_13 + 3782                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_25
ObjLists_25:
    .faraddr ObjData_12 + 31590
    .faraddr ObjData_12 + 31590
    .faraddr ObjData_12 + 31604
    .faraddr ObjData_12 + 31622
    .faraddr ObjData_12 + 31640
    .faraddr ObjData_12 + 31654
    .faraddr ObjData_12 + 31668
    .faraddr ObjData_12 + 31682
    .faraddr ObjData_12 + 31696
    .faraddr ObjData_12 + 31710
    .faraddr ObjData_12 + 31724
    .faraddr ObjData_12 + 31742
    .faraddr ObjData_10 + 11470
    .faraddr ObjData_12 + 31760
    .faraddr ObjData_12 + 31774
    .faraddr ObjData_12 + 31792
    .faraddr ObjData_12 + 31810
    .faraddr ObjData_12 + 31828
    .faraddr ObjData_12 + 31842
    .faraddr ObjData_12 + 31856
    .faraddr ObjData_10 + 3212
    .faraddr ObjData_12 + 31874
    .faraddr ObjData_12 + 31892
    .faraddr ObjData_12 + 31906
    .faraddr ObjData_12 + 31920
    .faraddr ObjData_12 + 31938
    .faraddr ObjData_08 + 12028
    .faraddr ObjData_12 + 31952
    .faraddr ObjData_12 + 31966
    .faraddr ObjData_13 + 0
    .faraddr ObjData_13 + 18
    .faraddr ObjData_13 + 36
    .faraddr ObjData_10 + 11782
    .faraddr ObjData_11 + 29854
    .faraddr ObjData_13 + 50
    .faraddr ObjData_13 + 68
    .faraddr ObjData_13 + 86
    .faraddr ObjData_13 + 112
    .faraddr ObjData_13 + 130
    .faraddr ObjData_13 + 140
    .faraddr ObjData_13 + 150
    .faraddr ObjData_13 + 164
    .faraddr ObjData_13 + 178
    .faraddr ObjData_13 + 192
    .faraddr ObjData_13 + 206
    .faraddr ObjData_13 + 232
    .faraddr ObjData_11 + 30068
    .faraddr ObjData_13 + 246
    .faraddr ObjData_13 + 260
    .faraddr ObjData_13 + 278
    .faraddr ObjData_13 + 300
    .faraddr ObjData_13 + 322
    .faraddr ObjData_13 + 68
    .faraddr ObjData_13 + 348
    .faraddr ObjData_13 + 370
    .faraddr ObjData_13 + 392
    .faraddr ObjData_13 + 414
    .faraddr ObjData_13 + 428
    .faraddr ObjData_13 + 442
    .faraddr ObjData_13 + 452
    .faraddr ObjData_13 + 486
    .faraddr ObjData_13 + 500
    .faraddr ObjData_13 + 510
    .faraddr ObjData_13 + 520
    .faraddr ObjData_13 + 530
    .faraddr ObjData_13 + 552
    .faraddr ObjData_13 + 574
    .faraddr ObjData_13 + 596
    .faraddr ObjData_13 + 618
    .faraddr ObjData_13 + 640
    .faraddr ObjData_13 + 654
    .faraddr ObjData_13 + 654
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 0
    .faraddr ObjData_11 + 29854
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 742
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 808
    .faraddr ObjData_13 + 846
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 912
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 978
    .faraddr ObjData_13 + 1044
    .faraddr ObjData_13 + 1054
    .faraddr ObjData_13 + 1064
    .faraddr ObjData_13 + 1074
    .faraddr ObjData_13 + 1092
    .faraddr ObjData_13 + 1110
    .faraddr ObjData_13 + 1124
    .faraddr ObjData_13 + 1138
    .faraddr ObjData_13 + 1152
    .faraddr ObjData_13 + 680
    .faraddr ObjData_13 + 680
    .faraddr 0
    .faraddr ObjData_13 + 1166
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 1232
    .faraddr ObjData_13 + 1778
    .faraddr ObjData_13 + 2036
    .faraddr ObjData_13 + 2582
    .faraddr ObjData_13 + 2628
    .faraddr ObjData_13 + 2674
    .faraddr ObjData_13 + 2720
    .faraddr ObjData_13 + 2782
    .faraddr ObjData_13 + 2848
    .faraddr ObjData_13 + 2914
    .faraddr ObjData_13 + 2980
    .faraddr ObjData_13 + 2998
    .faraddr ObjData_13 + 3064
    .faraddr ObjData_13 + 3114
    .faraddr ObjData_13 + 3180
    .faraddr ObjData_13 + 3234
    .faraddr ObjData_13 + 3748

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
    .faraddr ObjData_13 + 4806                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_13 + 6638                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_26
    .byte 174                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 915                         ; PH_NIDS
    .faraddr ObjData_13 + 11086                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_26
ObjLists_26:
    .faraddr ObjData_07 + 19016
    .faraddr ObjData_07 + 19016
    .faraddr ObjData_07 + 19038
    .faraddr ObjData_13 + 7972
    .faraddr ObjData_06 + 20382
    .faraddr ObjData_13 + 7994
    .faraddr ObjData_13 + 8016
    .faraddr ObjData_13 + 8034
    .faraddr ObjData_11 + 21092
    .faraddr ObjData_13 + 8052
    .faraddr ObjData_13 + 8074
    .faraddr ObjData_13 + 8092
    .faraddr ObjData_13 + 8114
    .faraddr ObjData_13 + 8136
    .faraddr ObjData_11 + 21268
    .faraddr ObjData_13 + 8154
    .faraddr ObjData_13 + 8176
    .faraddr ObjData_13 + 8198
    .faraddr ObjData_06 + 20722
    .faraddr ObjData_13 + 8114
    .faraddr ObjData_13 + 8136
    .faraddr ObjData_13 + 8220
    .faraddr ObjData_08 + 4478
    .faraddr ObjData_13 + 8016
    .faraddr ObjData_08 + 4500
    .faraddr ObjData_13 + 8242
    .faraddr ObjData_13 + 8264
    .faraddr ObjData_13 + 8074
    .faraddr ObjData_13 + 8286
    .faraddr ObjData_13 + 8308
    .faraddr ObjData_13 + 8330
    .faraddr ObjData_13 + 8016
    .faraddr ObjData_13 + 8348
    .faraddr ObjData_13 + 8366
    .faraddr ObjData_13 + 8388
    .faraddr ObjData_13 + 8074
    .faraddr ObjData_13 + 8406
    .faraddr ObjData_13 + 8424
    .faraddr ObjData_13 + 8450
    .faraddr ObjData_13 + 8476
    .faraddr ObjData_13 + 8502
    .faraddr ObjData_10 + 28864
    .faraddr ObjData_13 + 8528
    .faraddr ObjData_13 + 8554
    .faraddr ObjData_13 + 8580
    .faraddr ObjData_13 + 8598
    .faraddr ObjData_13 + 8616
    .faraddr ObjData_13 + 8634
    .faraddr ObjData_13 + 8652
    .faraddr ObjData_13 + 8670
    .faraddr ObjData_13 + 8688
    .faraddr ObjData_13 + 8710
    .faraddr ObjData_13 + 8732
    .faraddr ObjData_13 + 8758
    .faraddr ObjData_13 + 8784
    .faraddr ObjData_13 + 8810
    .faraddr ObjData_13 + 8836
    .faraddr ObjData_13 + 8862
    .faraddr ObjData_13 + 8888
    .faraddr ObjData_13 + 8910
    .faraddr ObjData_13 + 8936
    .faraddr ObjData_13 + 8962
    .faraddr ObjData_13 + 8988
    .faraddr ObjData_13 + 9014
    .faraddr ObjData_13 + 9040
    .faraddr ObjData_13 + 9066
    .faraddr ObjData_13 + 9092
    .faraddr ObjData_13 + 9118
    .faraddr ObjData_13 + 9144
    .faraddr ObjData_13 + 9170
    .faraddr ObjData_11 + 5726
    .faraddr ObjData_13 + 8424
    .faraddr ObjData_13 + 8652
    .faraddr ObjData_13 + 8308
    .faraddr ObjData_13 + 8366
    .faraddr ObjData_13 + 9192
    .faraddr ObjData_13 + 9234
    .faraddr ObjData_13 + 9276
    .faraddr ObjData_13 + 9302
    .faraddr ObjData_13 + 9324
    .faraddr ObjData_13 + 9350
    .faraddr ObjData_13 + 9372
    .faraddr ObjData_13 + 9398
    .faraddr ObjData_13 + 9420
    .faraddr ObjData_13 + 9450
    .faraddr ObjData_13 + 9472
    .faraddr ObjData_13 + 9494
    .faraddr ObjData_13 + 9516
    .faraddr ObjData_13 + 9538
    .faraddr ObjData_13 + 9556
    .faraddr ObjData_13 + 9538
    .faraddr ObjData_13 + 9556
    .faraddr ObjData_13 + 9574
    .faraddr ObjData_13 + 9596
    .faraddr ObjData_13 + 9618
    .faraddr ObjData_13 + 9684
    .faraddr ObjData_13 + 9698
    .faraddr ObjData_09 + 7770
    .faraddr ObjData_09 + 7780
    .faraddr ObjData_13 + 9724
    .faraddr ObjData_13 + 9734
    .faraddr ObjData_13 + 9752
    .faraddr ObjData_13 + 9770
    .faraddr ObjData_13 + 9784
    .faraddr ObjData_13 + 9798
    .faraddr ObjData_13 + 9812
    .faraddr ObjData_13 + 9826
    .faraddr ObjData_13 + 9840
    .faraddr 0
    .faraddr ObjData_13 + 9866
    .faraddr ObjData_13 + 9920
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 9938
    .faraddr ObjData_13 + 9972
    .faraddr ObjData_13 + 10006
    .faraddr ObjData_13 + 10056
    .faraddr ObjData_13 + 10056
    .faraddr ObjData_13 + 10114
    .faraddr ObjData_13 + 10172
    .faraddr ObjData_13 + 10230
    .faraddr ObjData_13 + 10268
    .faraddr ObjData_13 + 10326
    .faraddr ObjData_13 + 10114
    .faraddr ObjData_13 + 10388
    .faraddr ObjData_13 + 10114
    .faraddr ObjData_13 + 10326
    .faraddr ObjData_13 + 10172
    .faraddr ObjData_13 + 10326
    .faraddr ObjData_13 + 10114
    .faraddr ObjData_13 + 10172
    .faraddr ObjData_13 + 10172
    .faraddr ObjData_13 + 10430
    .faraddr ObjData_13 + 10464
    .faraddr ObjData_13 + 10498
    .faraddr ObjData_13 + 10532
    .faraddr ObjData_13 + 10566
    .faraddr ObjData_13 + 10632
    .faraddr ObjData_13 + 10762
    .faraddr ObjData_13 + 10172
    .faraddr ObjData_13 + 10884
    .faraddr ObjData_13 + 10994
    .faraddr ObjData_13 + 11036
    .faraddr ObjData_13 + 10172
    .faraddr ObjData_13 + 10230
    .faraddr ObjData_13 + 10268
    .faraddr ObjData_13 + 10388
    .faraddr ObjData_13 + 10230
    .faraddr ObjData_13 + 10268
    .faraddr ObjData_13 + 10326
    .faraddr ObjData_13 + 10114
    .faraddr ObjData_13 + 10388
    .faraddr ObjData_13 + 10388
    .faraddr ObjData_13 + 10388
    .faraddr ObjData_13 + 10230
    .faraddr ObjData_13 + 10268
    .faraddr ObjData_13 + 10326
    .faraddr ObjData_13 + 10114
    .faraddr ObjData_13 + 10388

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
    .faraddr ObjData_13 + 12110                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_13 + 13806                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_27
    .byte 174                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 847                         ; PH_NIDS
    .faraddr ObjData_13 + 17710                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_27
ObjLists_27:
    .faraddr ObjData_13 + 15140
    .faraddr ObjData_13 + 15140
    .faraddr ObjData_13 + 15154
    .faraddr ObjData_13 + 15172
    .faraddr ObjData_13 + 15190
    .faraddr ObjData_13 + 15204
    .faraddr ObjData_13 + 15218
    .faraddr ObjData_13 + 15232
    .faraddr ObjData_13 + 15246
    .faraddr ObjData_13 + 15260
    .faraddr ObjData_13 + 15274
    .faraddr ObjData_13 + 15292
    .faraddr ObjData_13 + 15310
    .faraddr ObjData_13 + 15328
    .faraddr ObjData_13 + 15342
    .faraddr ObjData_13 + 15360
    .faraddr ObjData_13 + 15378
    .faraddr ObjData_13 + 15396
    .faraddr ObjData_13 + 15410
    .faraddr ObjData_13 + 15424
    .faraddr ObjData_13 + 15442
    .faraddr ObjData_13 + 15460
    .faraddr ObjData_13 + 15478
    .faraddr ObjData_13 + 15492
    .faraddr ObjData_13 + 15506
    .faraddr ObjData_13 + 15524
    .faraddr ObjData_13 + 15538
    .faraddr ObjData_11 + 12782
    .faraddr ObjData_13 + 15552
    .faraddr ObjData_13 + 15574
    .faraddr ObjData_13 + 15592
    .faraddr ObjData_13 + 15610
    .faraddr ObjData_09 + 13858
    .faraddr ObjData_09 + 13876
    .faraddr ObjData_10 + 28560
    .faraddr ObjData_09 + 13920
    .faraddr ObjData_13 + 15624
    .faraddr ObjData_10 + 28596
    .faraddr ObjData_13 + 15650
    .faraddr ObjData_13 + 15660
    .faraddr ObjData_07 + 27814
    .faraddr ObjData_07 + 27828
    .faraddr ObjData_13 + 15670
    .faraddr ObjData_13 + 15684
    .faraddr ObjData_07 + 19608
    .faraddr ObjData_13 + 15698
    .faraddr ObjData_13 + 15712
    .faraddr ObjData_13 + 15726
    .faraddr ObjData_12 + 6902
    .faraddr ObjData_13 + 15740
    .faraddr ObjData_13 + 15762
    .faraddr ObjData_09 + 6490
    .faraddr ObjData_09 + 13920
    .faraddr ObjData_13 + 15784
    .faraddr ObjData_13 + 15806
    .faraddr ObjData_13 + 15828
    .faraddr ObjData_13 + 15850
    .faraddr ObjData_13 + 15864
    .faraddr ObjData_13 + 15878
    .faraddr ObjData_13 + 15888
    .faraddr ObjData_13 + 15922
    .faraddr ObjData_13 + 15936
    .faraddr ObjData_13 + 15946
    .faraddr ObjData_13 + 15956
    .faraddr ObjData_13 + 15966
    .faraddr ObjData_13 + 15988
    .faraddr ObjData_13 + 16010
    .faraddr ObjData_13 + 16032
    .faraddr ObjData_13 + 16054
    .faraddr ObjData_13 + 16076
    .faraddr ObjData_13 + 16090
    .faraddr ObjData_13 + 16090
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 15574
    .faraddr ObjData_09 + 13876
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16178
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16244
    .faraddr ObjData_13 + 16282
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16348
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16414
    .faraddr ObjData_13 + 16480
    .faraddr ObjData_13 + 16490
    .faraddr ObjData_13 + 16500
    .faraddr ObjData_13 + 16510
    .faraddr ObjData_13 + 16528
    .faraddr ObjData_13 + 16546
    .faraddr ObjData_13 + 16560
    .faraddr ObjData_13 + 16574
    .faraddr ObjData_09 + 22688
    .faraddr ObjData_13 + 16116
    .faraddr ObjData_13 + 16116
    .faraddr 0
    .faraddr ObjData_13 + 16588
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 16654
    .faraddr ObjData_13 + 16688
    .faraddr ObjData_13 + 16722
    .faraddr ObjData_13 + 16772
    .faraddr ObjData_13 + 16772
    .faraddr ObjData_13 + 16830
    .faraddr ObjData_13 + 16888
    .faraddr ObjData_13 + 16946
    .faraddr ObjData_13 + 16984
    .faraddr ObjData_13 + 17042
    .faraddr ObjData_13 + 16830
    .faraddr ObjData_13 + 17104
    .faraddr ObjData_13 + 16830
    .faraddr ObjData_13 + 17042
    .faraddr ObjData_13 + 16888
    .faraddr ObjData_13 + 17042
    .faraddr ObjData_13 + 16830
    .faraddr ObjData_13 + 16888
    .faraddr ObjData_13 + 16888
    .faraddr ObjData_13 + 17146
    .faraddr ObjData_13 + 17180
    .faraddr ObjData_13 + 17214
    .faraddr ObjData_13 + 17248
    .faraddr ObjData_13 + 17282
    .faraddr ObjData_13 + 17348
    .faraddr ObjData_13 + 17478
    .faraddr ObjData_13 + 16888
    .faraddr ObjData_13 + 17600
    .faraddr ObjData_13 + 10994
    .faraddr ObjData_13 + 11036
    .faraddr ObjData_13 + 16888
    .faraddr ObjData_13 + 16946
    .faraddr ObjData_13 + 16984
    .faraddr ObjData_13 + 17104
    .faraddr ObjData_13 + 16946
    .faraddr ObjData_13 + 16984
    .faraddr ObjData_13 + 17042
    .faraddr ObjData_13 + 16830
    .faraddr ObjData_13 + 17104
    .faraddr ObjData_13 + 17104
    .faraddr ObjData_13 + 17104
    .faraddr ObjData_13 + 16946
    .faraddr ObjData_13 + 16984
    .faraddr ObjData_13 + 17042
    .faraddr ObjData_13 + 16830
    .faraddr ObjData_13 + 17104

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
    .faraddr ObjData_13 + 18734                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_13 + 20704                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_28
    .byte 174                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 984                         ; PH_NIDS
    .faraddr ObjData_13 + 25316                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_28
ObjLists_28:
    .faraddr ObjData_13 + 22126
    .faraddr ObjData_13 + 22126
    .faraddr ObjData_10 + 4334
    .faraddr ObjData_07 + 4860
    .faraddr ObjData_07 + 4882
    .faraddr ObjData_13 + 22148
    .faraddr ObjData_13 + 22170
    .faraddr ObjData_13 + 22188
    .faraddr ObjData_07 + 12534
    .faraddr ObjData_13 + 22206
    .faraddr ObjData_13 + 22228
    .faraddr ObjData_13 + 22246
    .faraddr ObjData_13 + 22268
    .faraddr ObjData_13 + 22290
    .faraddr ObjData_07 + 27842
    .faraddr ObjData_13 + 22308
    .faraddr ObjData_13 + 22330
    .faraddr ObjData_13 + 22352
    .faraddr ObjData_13 + 22374
    .faraddr ObjData_13 + 22268
    .faraddr ObjData_13 + 22290
    .faraddr ObjData_13 + 22400
    .faraddr ObjData_13 + 22422
    .faraddr ObjData_13 + 22170
    .faraddr ObjData_13 + 22444
    .faraddr ObjData_13 + 22466
    .faraddr ObjData_13 + 22488
    .faraddr ObjData_13 + 22228
    .faraddr ObjData_13 + 22510
    .faraddr ObjData_13 + 22532
    .faraddr ObjData_13 + 22554
    .faraddr ObjData_13 + 22170
    .faraddr ObjData_13 + 22572
    .faraddr ObjData_13 + 22590
    .faraddr ObjData_13 + 22612
    .faraddr ObjData_13 + 22228
    .faraddr ObjData_13 + 22630
    .faraddr ObjData_13 + 22648
    .faraddr ObjData_13 + 22674
    .faraddr ObjData_13 + 22700
    .faraddr ObjData_13 + 22726
    .faraddr ObjData_13 + 22752
    .faraddr ObjData_13 + 22778
    .faraddr ObjData_13 + 22804
    .faraddr ObjData_13 + 22830
    .faraddr ObjData_13 + 22848
    .faraddr ObjData_13 + 22866
    .faraddr ObjData_13 + 22884
    .faraddr ObjData_13 + 22902
    .faraddr ObjData_13 + 22920
    .faraddr ObjData_13 + 22938
    .faraddr ObjData_13 + 22960
    .faraddr ObjData_13 + 22982
    .faraddr ObjData_13 + 23008
    .faraddr ObjData_13 + 23034
    .faraddr ObjData_13 + 23060
    .faraddr ObjData_13 + 23086
    .faraddr ObjData_13 + 23112
    .faraddr ObjData_13 + 23138
    .faraddr ObjData_13 + 23160
    .faraddr ObjData_13 + 23186
    .faraddr ObjData_13 + 23212
    .faraddr ObjData_13 + 23238
    .faraddr ObjData_13 + 23264
    .faraddr ObjData_13 + 23290
    .faraddr ObjData_13 + 23316
    .faraddr ObjData_13 + 23342
    .faraddr ObjData_13 + 23368
    .faraddr ObjData_13 + 23394
    .faraddr ObjData_07 + 20678
    .faraddr ObjData_07 + 20700
    .faraddr ObjData_13 + 22648
    .faraddr ObjData_13 + 22902
    .faraddr ObjData_13 + 22532
    .faraddr ObjData_13 + 22590
    .faraddr ObjData_13 + 23420
    .faraddr ObjData_13 + 23462
    .faraddr ObjData_13 + 23504
    .faraddr ObjData_13 + 23530
    .faraddr ObjData_13 + 23552
    .faraddr ObjData_13 + 23578
    .faraddr ObjData_13 + 23600
    .faraddr ObjData_13 + 23626
    .faraddr ObjData_13 + 23648
    .faraddr ObjData_13 + 23678
    .faraddr ObjData_13 + 23700
    .faraddr ObjData_13 + 23722
    .faraddr ObjData_13 + 23744
    .faraddr ObjData_13 + 23766
    .faraddr ObjData_07 + 6650
    .faraddr ObjData_13 + 23766
    .faraddr ObjData_07 + 6650
    .faraddr ObjData_13 + 23784
    .faraddr ObjData_13 + 23806
    .faraddr ObjData_13 + 23828
    .faraddr ObjData_13 + 23894
    .faraddr ObjData_13 + 23908
    .faraddr ObjData_13 + 23934
    .faraddr ObjData_13 + 23944
    .faraddr ObjData_13 + 23954
    .faraddr ObjData_13 + 23964
    .faraddr ObjData_13 + 23982
    .faraddr ObjData_13 + 24000
    .faraddr ObjData_13 + 24014
    .faraddr ObjData_13 + 24028
    .faraddr ObjData_13 + 24042
    .faraddr ObjData_13 + 24056
    .faraddr ObjData_13 + 24070
    .faraddr 0
    .faraddr ObjData_13 + 24096
    .faraddr ObjData_13 + 24150
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 24168
    .faraddr ObjData_13 + 24202
    .faraddr ObjData_13 + 24236
    .faraddr ObjData_13 + 24286
    .faraddr ObjData_13 + 24286
    .faraddr ObjData_13 + 24344
    .faraddr ObjData_13 + 24402
    .faraddr ObjData_13 + 24460
    .faraddr ObjData_13 + 24498
    .faraddr ObjData_13 + 24556
    .faraddr ObjData_13 + 24344
    .faraddr ObjData_13 + 24618
    .faraddr ObjData_13 + 24344
    .faraddr ObjData_13 + 24556
    .faraddr ObjData_13 + 24402
    .faraddr ObjData_13 + 24556
    .faraddr ObjData_13 + 24344
    .faraddr ObjData_13 + 24402
    .faraddr ObjData_13 + 24402
    .faraddr ObjData_13 + 24660
    .faraddr ObjData_13 + 24694
    .faraddr ObjData_13 + 24728
    .faraddr ObjData_13 + 24762
    .faraddr ObjData_13 + 24796
    .faraddr ObjData_13 + 24862
    .faraddr ObjData_13 + 24992
    .faraddr ObjData_13 + 24402
    .faraddr ObjData_13 + 25114
    .faraddr ObjData_13 + 25224
    .faraddr ObjData_13 + 25266
    .faraddr ObjData_13 + 24402
    .faraddr ObjData_13 + 24460
    .faraddr ObjData_13 + 24498
    .faraddr ObjData_13 + 24618
    .faraddr ObjData_13 + 24460
    .faraddr ObjData_13 + 24498
    .faraddr ObjData_13 + 24556
    .faraddr ObjData_13 + 24344
    .faraddr ObjData_13 + 24618
    .faraddr ObjData_13 + 24618
    .faraddr ObjData_13 + 24618
    .faraddr ObjData_13 + 24460
    .faraddr ObjData_13 + 24498
    .faraddr ObjData_13 + 24556
    .faraddr ObjData_13 + 24344
    .faraddr ObjData_13 + 24618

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
    .faraddr ObjData_13 + 26340                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_13 + 28174                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_29
    .byte 174                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 916                         ; PH_NIDS
    .faraddr ObjData_14 + 324                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_29
ObjLists_29:
    .faraddr ObjData_13 + 29596
    .faraddr ObjData_13 + 29596
    .faraddr ObjData_13 + 29610
    .faraddr ObjData_13 + 29628
    .faraddr ObjData_13 + 29646
    .faraddr ObjData_13 + 29660
    .faraddr ObjData_13 + 29674
    .faraddr ObjData_13 + 29688
    .faraddr ObjData_13 + 29702
    .faraddr ObjData_13 + 29716
    .faraddr ObjData_13 + 29730
    .faraddr ObjData_13 + 29748
    .faraddr ObjData_07 + 12440
    .faraddr ObjData_10 + 28460
    .faraddr ObjData_13 + 29766
    .faraddr ObjData_13 + 29784
    .faraddr ObjData_13 + 29802
    .faraddr ObjData_13 + 29820
    .faraddr ObjData_07 + 12520
    .faraddr ObjData_13 + 29834
    .faraddr ObjData_13 + 29852
    .faraddr ObjData_13 + 29870
    .faraddr ObjData_13 + 29888
    .faraddr ObjData_13 + 29902
    .faraddr ObjData_13 + 29916
    .faraddr ObjData_13 + 29934
    .faraddr ObjData_13 + 29948
    .faraddr ObjData_13 + 29962
    .faraddr ObjData_13 + 29976
    .faraddr ObjData_13 + 29998
    .faraddr ObjData_13 + 30016
    .faraddr ObjData_12 + 15978
    .faraddr ObjData_13 + 30034
    .faraddr ObjData_13 + 30052
    .faraddr ObjData_13 + 30070
    .faraddr ObjData_10 + 4702
    .faraddr ObjData_13 + 30088
    .faraddr ObjData_13 + 30114
    .faraddr ObjData_13 + 30132
    .faraddr ObjData_13 + 30142
    .faraddr ObjData_13 + 30152
    .faraddr ObjData_13 + 30166
    .faraddr ObjData_13 + 30180
    .faraddr ObjData_13 + 30194
    .faraddr ObjData_13 + 30208
    .faraddr ObjData_13 + 30234
    .faraddr ObjData_13 + 30248
    .faraddr ObjData_13 + 30262
    .faraddr ObjData_13 + 30276
    .faraddr ObjData_13 + 30294
    .faraddr ObjData_13 + 30316
    .faraddr ObjData_13 + 30338
    .faraddr ObjData_10 + 4702
    .faraddr ObjData_13 + 30364
    .faraddr ObjData_13 + 30386
    .faraddr ObjData_13 + 30408
    .faraddr ObjData_13 + 30430
    .faraddr ObjData_13 + 30444
    .faraddr ObjData_13 + 30458
    .faraddr ObjData_13 + 30468
    .faraddr ObjData_13 + 30502
    .faraddr ObjData_13 + 30516
    .faraddr ObjData_13 + 30526
    .faraddr ObjData_13 + 30536
    .faraddr ObjData_13 + 30546
    .faraddr ObjData_13 + 30568
    .faraddr ObjData_13 + 30590
    .faraddr ObjData_13 + 30612
    .faraddr ObjData_13 + 30634
    .faraddr ObjData_13 + 30656
    .faraddr ObjData_13 + 30670
    .faraddr ObjData_13 + 30670
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 29998
    .faraddr ObjData_13 + 30052
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30758
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30824
    .faraddr ObjData_07 + 28722
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30862
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30928
    .faraddr ObjData_07 + 20950
    .faraddr ObjData_13 + 30994
    .faraddr ObjData_13 + 31004
    .faraddr ObjData_13 + 31014
    .faraddr ObjData_13 + 31032
    .faraddr ObjData_13 + 31050
    .faraddr ObjData_13 + 31064
    .faraddr ObjData_13 + 31078
    .faraddr ObjData_13 + 31092
    .faraddr ObjData_13 + 30696
    .faraddr ObjData_13 + 30696
    .faraddr 0
    .faraddr ObjData_13 + 31106
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_13 + 31172
    .faraddr ObjData_13 + 31206
    .faraddr ObjData_13 + 31240
    .faraddr ObjData_13 + 31290
    .faraddr ObjData_13 + 31290
    .faraddr ObjData_13 + 31348
    .faraddr ObjData_13 + 31406
    .faraddr ObjData_13 + 31464
    .faraddr ObjData_13 + 31502
    .faraddr ObjData_13 + 31560
    .faraddr ObjData_13 + 31348
    .faraddr ObjData_13 + 31622
    .faraddr ObjData_13 + 31348
    .faraddr ObjData_13 + 31560
    .faraddr ObjData_13 + 31406
    .faraddr ObjData_13 + 31560
    .faraddr ObjData_13 + 31348
    .faraddr ObjData_13 + 31406
    .faraddr ObjData_13 + 31406
    .faraddr ObjData_13 + 31664
    .faraddr ObjData_13 + 31698
    .faraddr ObjData_13 + 31732
    .faraddr ObjData_13 + 31766
    .faraddr ObjData_13 + 31800
    .faraddr ObjData_13 + 31866
    .faraddr ObjData_14 + 0
    .faraddr ObjData_13 + 31406
    .faraddr ObjData_14 + 122
    .faraddr ObjData_14 + 232
    .faraddr ObjData_14 + 274
    .faraddr ObjData_13 + 31406
    .faraddr ObjData_13 + 31464
    .faraddr ObjData_13 + 31502
    .faraddr ObjData_13 + 31622
    .faraddr ObjData_13 + 31464
    .faraddr ObjData_13 + 31502
    .faraddr ObjData_13 + 31560
    .faraddr ObjData_13 + 31348
    .faraddr ObjData_13 + 31622
    .faraddr ObjData_13 + 31622
    .faraddr ObjData_13 + 31622
    .faraddr ObjData_13 + 31464
    .faraddr ObjData_13 + 31502
    .faraddr ObjData_13 + 31560
    .faraddr ObjData_13 + 31348
    .faraddr ObjData_13 + 31622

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
    .faraddr ObjData_14 + 1348                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_14 + 3266                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_30
    .byte 191                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 958                         ; PH_NIDS
    .faraddr ObjData_14 + 7986                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_30
ObjLists_30:
    .faraddr ObjData_14 + 4440
    .faraddr ObjData_14 + 4440
    .faraddr ObjData_14 + 4462
    .faraddr ObjData_14 + 4484
    .faraddr ObjData_11 + 20756
    .faraddr ObjData_14 + 4506
    .faraddr ObjData_14 + 4528
    .faraddr ObjData_14 + 4546
    .faraddr ObjData_10 + 3666
    .faraddr ObjData_14 + 4564
    .faraddr ObjData_14 + 4586
    .faraddr ObjData_14 + 4604
    .faraddr ObjData_08 + 20412
    .faraddr ObjData_08 + 29710
    .faraddr ObjData_08 + 29728
    .faraddr ObjData_07 + 18972
    .faraddr ObjData_14 + 4626
    .faraddr ObjData_14 + 4648
    .faraddr ObjData_14 + 4670
    .faraddr ObjData_08 + 20412
    .faraddr ObjData_08 + 29710
    .faraddr ObjData_14 + 4696
    .faraddr ObjData_14 + 4718
    .faraddr ObjData_14 + 4528
    .faraddr ObjData_14 + 4740
    .faraddr ObjData_14 + 4762
    .faraddr ObjData_14 + 4784
    .faraddr ObjData_14 + 4586
    .faraddr ObjData_14 + 4806
    .faraddr ObjData_14 + 4828
    .faraddr ObjData_14 + 4850
    .faraddr ObjData_14 + 4528
    .faraddr ObjData_14 + 4868
    .faraddr ObjData_14 + 4886
    .faraddr ObjData_14 + 4908
    .faraddr ObjData_14 + 4586
    .faraddr ObjData_14 + 4926
    .faraddr ObjData_14 + 4944
    .faraddr ObjData_14 + 4970
    .faraddr ObjData_14 + 4996
    .faraddr ObjData_14 + 5022
    .faraddr ObjData_11 + 12840
    .faraddr ObjData_14 + 5048
    .faraddr ObjData_14 + 5074
    .faraddr ObjData_14 + 5100
    .faraddr ObjData_14 + 5118
    .faraddr ObjData_14 + 5136
    .faraddr ObjData_14 + 5154
    .faraddr ObjData_10 + 28596
    .faraddr ObjData_12 + 15868
    .faraddr ObjData_14 + 5172
    .faraddr ObjData_14 + 5194
    .faraddr ObjData_14 + 5216
    .faraddr ObjData_14 + 5242
    .faraddr ObjData_14 + 5268
    .faraddr ObjData_14 + 5294
    .faraddr ObjData_14 + 5320
    .faraddr ObjData_14 + 5346
    .faraddr ObjData_14 + 5372
    .faraddr ObjData_14 + 5394
    .faraddr ObjData_14 + 5420
    .faraddr ObjData_14 + 5446
    .faraddr ObjData_14 + 5472
    .faraddr ObjData_14 + 5498
    .faraddr ObjData_14 + 5524
    .faraddr ObjData_14 + 5550
    .faraddr ObjData_14 + 5576
    .faraddr ObjData_14 + 5602
    .faraddr ObjData_14 + 5628
    .faraddr ObjData_11 + 21940
    .faraddr ObjData_14 + 5654
    .faraddr ObjData_14 + 4944
    .faraddr ObjData_10 + 28596
    .faraddr ObjData_14 + 4828
    .faraddr ObjData_14 + 4886
    .faraddr ObjData_14 + 5676
    .faraddr ObjData_14 + 5718
    .faraddr ObjData_14 + 5760
    .faraddr ObjData_14 + 5786
    .faraddr ObjData_14 + 5808
    .faraddr ObjData_14 + 5834
    .faraddr ObjData_14 + 5856
    .faraddr ObjData_14 + 5882
    .faraddr ObjData_14 + 5904
    .faraddr ObjData_14 + 5934
    .faraddr ObjData_14 + 5956
    .faraddr ObjData_14 + 5978
    .faraddr ObjData_14 + 6000
    .faraddr ObjData_14 + 6022
    .faraddr ObjData_14 + 6040
    .faraddr ObjData_14 + 6022
    .faraddr ObjData_14 + 6040
    .faraddr ObjData_14 + 6058
    .faraddr ObjData_14 + 6080
    .faraddr ObjData_14 + 6102
    .faraddr ObjData_14 + 6168
    .faraddr ObjData_14 + 6182
    .faraddr ObjData_14 + 6208
    .faraddr ObjData_14 + 6218
    .faraddr ObjData_14 + 6228
    .faraddr ObjData_14 + 6238
    .faraddr ObjData_14 + 6256
    .faraddr ObjData_14 + 6274
    .faraddr ObjData_07 + 28708
    .faraddr ObjData_14 + 6288
    .faraddr ObjData_14 + 6302
    .faraddr ObjData_14 + 6316
    .faraddr ObjData_14 + 6330
    .faraddr 0
    .faraddr ObjData_14 + 6356
    .faraddr ObjData_14 + 6410
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 6428
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 6718
    .faraddr ObjData_14 + 6920
    .faraddr ObjData_14 + 6954
    .faraddr ObjData_14 + 6980
    .faraddr ObjData_14 + 7006
    .faraddr ObjData_14 + 7032
    .faraddr ObjData_14 + 7058
    .faraddr ObjData_14 + 7084
    .faraddr ObjData_14 + 7110
    .faraddr ObjData_14 + 7136
    .faraddr ObjData_14 + 7162
    .faraddr ObjData_14 + 7188
    .faraddr ObjData_14 + 7214
    .faraddr ObjData_14 + 7240
    .faraddr ObjData_14 + 7266
    .faraddr ObjData_14 + 7266
    .faraddr ObjData_14 + 7292
    .faraddr ObjData_14 + 7292
    .faraddr ObjData_14 + 7318
    .faraddr ObjData_14 + 7344
    .faraddr ObjData_14 + 7344
    .faraddr ObjData_14 + 7344
    .faraddr ObjData_14 + 7344
    .faraddr ObjData_14 + 7344
    .faraddr ObjData_14 + 7370
    .faraddr ObjData_14 + 7388
    .faraddr ObjData_14 + 7370
    .faraddr ObjData_14 + 7388
    .faraddr ObjData_14 + 7406
    .faraddr ObjData_14 + 7424
    .faraddr ObjData_14 + 7406
    .faraddr ObjData_14 + 7424
    .faraddr ObjData_14 + 7442
    .faraddr ObjData_14 + 7468
    .faraddr ObjData_14 + 7494
    .faraddr ObjData_14 + 7520
    .faraddr ObjData_14 + 7546
    .faraddr ObjData_14 + 7572
    .faraddr ObjData_14 + 7594
    .faraddr ObjData_14 + 7620
    .faraddr ObjData_14 + 7646
    .faraddr ObjData_14 + 7672
    .faraddr ObjData_14 + 7698
    .faraddr ObjData_14 + 7720
    .faraddr ObjData_14 + 7738
    .faraddr ObjData_14 + 7764
    .faraddr ObjData_14 + 7786
    .faraddr ObjData_14 + 7812
    .faraddr ObjData_14 + 7838
    .faraddr ObjData_14 + 7864
    .faraddr ObjData_14 + 7890
    .faraddr ObjData_14 + 7912
    .faraddr ObjData_14 + 7912
    .faraddr ObjData_14 + 7938
    .faraddr ObjData_14 + 7960
    .faraddr ObjData_14 + 7960
    .faraddr ObjData_14 + 7960
    .faraddr ObjData_14 + 7960
    .faraddr ObjData_14 + 7960
    .faraddr ObjData_14 + 7960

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
    .faraddr ObjData_14 + 9010                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_14 + 10792                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_31
    .byte 191                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 890                         ; PH_NIDS
    .faraddr ObjData_14 + 15052                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_31
ObjLists_31:
    .faraddr ObjData_14 + 11966
    .faraddr ObjData_14 + 11966
    .faraddr ObjData_14 + 11980
    .faraddr ObjData_14 + 11998
    .faraddr ObjData_14 + 12016
    .faraddr ObjData_14 + 12030
    .faraddr ObjData_14 + 12044
    .faraddr ObjData_14 + 12058
    .faraddr ObjData_14 + 12072
    .faraddr ObjData_14 + 12086
    .faraddr ObjData_14 + 12100
    .faraddr ObjData_14 + 12118
    .faraddr ObjData_14 + 12136
    .faraddr ObjData_14 + 12154
    .faraddr ObjData_14 + 12168
    .faraddr ObjData_14 + 12186
    .faraddr ObjData_14 + 12204
    .faraddr ObjData_14 + 12222
    .faraddr ObjData_14 + 12236
    .faraddr ObjData_14 + 12250
    .faraddr ObjData_11 + 30154
    .faraddr ObjData_14 + 12268
    .faraddr ObjData_14 + 12286
    .faraddr ObjData_14 + 12300
    .faraddr ObjData_14 + 12314
    .faraddr ObjData_14 + 12332
    .faraddr ObjData_06 + 29172
    .faraddr ObjData_14 + 12346
    .faraddr ObjData_14 + 12360
    .faraddr ObjData_14 + 12382
    .faraddr ObjData_14 + 12400
    .faraddr ObjData_14 + 12418
    .faraddr ObjData_14 + 12432
    .faraddr ObjData_07 + 12146
    .faraddr ObjData_06 + 20346
    .faraddr ObjData_06 + 20364
    .faraddr ObjData_14 + 12450
    .faraddr ObjData_11 + 12648
    .faraddr ObjData_14 + 12476
    .faraddr ObjData_14 + 12486
    .faraddr ObjData_14 + 12496
    .faraddr ObjData_13 + 15410
    .faraddr ObjData_14 + 12510
    .faraddr ObjData_14 + 12524
    .faraddr ObjData_11 + 21118
    .faraddr ObjData_14 + 12538
    .faraddr ObjData_14 + 12552
    .faraddr ObjData_09 + 13736
    .faraddr ObjData_07 + 12396
    .faraddr ObjData_14 + 12566
    .faraddr ObjData_14 + 12588
    .faraddr ObjData_14 + 12610
    .faraddr ObjData_06 + 20364
    .faraddr ObjData_14 + 12636
    .faraddr ObjData_14 + 12658
    .faraddr ObjData_14 + 12680
    .faraddr ObjData_14 + 12702
    .faraddr ObjData_14 + 12716
    .faraddr ObjData_14 + 12730
    .faraddr ObjData_14 + 12740
    .faraddr ObjData_14 + 12774
    .faraddr ObjData_14 + 12788
    .faraddr ObjData_14 + 12798
    .faraddr ObjData_14 + 12808
    .faraddr ObjData_14 + 12818
    .faraddr ObjData_14 + 12840
    .faraddr ObjData_14 + 12862
    .faraddr ObjData_14 + 12884
    .faraddr ObjData_14 + 12906
    .faraddr ObjData_14 + 12928
    .faraddr ObjData_14 + 12942
    .faraddr ObjData_14 + 12942
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12382
    .faraddr ObjData_07 + 12146
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 13030
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 13096
    .faraddr ObjData_14 + 13134
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 13200
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 13266
    .faraddr ObjData_14 + 13332
    .faraddr ObjData_14 + 13342
    .faraddr ObjData_14 + 13352
    .faraddr ObjData_14 + 13362
    .faraddr ObjData_14 + 13380
    .faraddr ObjData_14 + 13398
    .faraddr ObjData_14 + 13412
    .faraddr ObjData_14 + 13426
    .faraddr ObjData_14 + 13440
    .faraddr ObjData_14 + 12968
    .faraddr ObjData_14 + 12968
    .faraddr 0
    .faraddr ObjData_14 + 13454
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 13520
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 13810
    .faraddr ObjData_14 + 14012
    .faraddr ObjData_14 + 14046
    .faraddr ObjData_14 + 14072
    .faraddr ObjData_14 + 14098
    .faraddr ObjData_14 + 14124
    .faraddr ObjData_14 + 14150
    .faraddr ObjData_14 + 14176
    .faraddr ObjData_14 + 14202
    .faraddr ObjData_14 + 14228
    .faraddr ObjData_14 + 14254
    .faraddr ObjData_14 + 14280
    .faraddr ObjData_14 + 14306
    .faraddr ObjData_14 + 14332
    .faraddr ObjData_14 + 14358
    .faraddr ObjData_14 + 14358
    .faraddr ObjData_14 + 14384
    .faraddr ObjData_14 + 14384
    .faraddr ObjData_14 + 14410
    .faraddr ObjData_14 + 14436
    .faraddr ObjData_14 + 14436
    .faraddr ObjData_14 + 14436
    .faraddr ObjData_14 + 14436
    .faraddr ObjData_14 + 14436
    .faraddr ObjData_14 + 14462
    .faraddr ObjData_14 + 14480
    .faraddr ObjData_14 + 14462
    .faraddr ObjData_14 + 14480
    .faraddr ObjData_14 + 14498
    .faraddr ObjData_14 + 14516
    .faraddr ObjData_14 + 14498
    .faraddr ObjData_14 + 14516
    .faraddr ObjData_14 + 14534
    .faraddr ObjData_14 + 14560
    .faraddr ObjData_14 + 14586
    .faraddr ObjData_14 + 14612
    .faraddr ObjData_14 + 7214
    .faraddr ObjData_14 + 14638
    .faraddr ObjData_14 + 14660
    .faraddr ObjData_14 + 14686
    .faraddr ObjData_14 + 14712
    .faraddr ObjData_14 + 14738
    .faraddr ObjData_14 + 14764
    .faraddr ObjData_14 + 14786
    .faraddr ObjData_14 + 14804
    .faraddr ObjData_14 + 14830
    .faraddr ObjData_14 + 14852
    .faraddr ObjData_14 + 14878
    .faraddr ObjData_14 + 14904
    .faraddr ObjData_14 + 14930
    .faraddr ObjData_14 + 14956
    .faraddr ObjData_14 + 14978
    .faraddr ObjData_14 + 14978
    .faraddr ObjData_14 + 15004
    .faraddr ObjData_14 + 15026
    .faraddr ObjData_14 + 15026
    .faraddr ObjData_14 + 15026
    .faraddr ObjData_14 + 15026
    .faraddr ObjData_14 + 15026
    .faraddr ObjData_14 + 15026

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
    .faraddr ObjData_14 + 16076                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_14 + 17462                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_32
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 692                         ; PH_NIDS
    .faraddr ObjData_14 + 20626                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_32
ObjLists_32:
    .faraddr ObjData_14 + 18632
    .faraddr ObjData_14 + 18632
    .faraddr ObjData_09 + 5864
    .faraddr ObjData_09 + 5886
    .faraddr ObjData_09 + 5908
    .faraddr ObjData_09 + 5930
    .faraddr ObjData_14 + 18654
    .faraddr ObjData_14 + 18672
    .faraddr ObjData_14 + 18690
    .faraddr ObjData_14 + 18716
    .faraddr ObjData_14 + 18738
    .faraddr ObjData_14 + 18756
    .faraddr ObjData_14 + 18778
    .faraddr ObjData_14 + 18800
    .faraddr ObjData_14 + 18818
    .faraddr ObjData_14 + 18836
    .faraddr ObjData_14 + 18858
    .faraddr ObjData_14 + 18880
    .faraddr ObjData_14 + 5022
    .faraddr ObjData_14 + 18778
    .faraddr ObjData_14 + 18800
    .faraddr ObjData_14 + 18902
    .faraddr ObjData_12 + 6782
    .faraddr ObjData_14 + 18654
    .faraddr ObjData_09 + 6212
    .faraddr ObjData_14 + 18924
    .faraddr ObjData_14 + 18946
    .faraddr ObjData_14 + 18738
    .faraddr ObjData_14 + 18968
    .faraddr ObjData_14 + 18990
    .faraddr ObjData_14 + 19012
    .faraddr ObjData_14 + 18654
    .faraddr ObjData_14 + 19030
    .faraddr ObjData_14 + 19048
    .faraddr ObjData_14 + 19070
    .faraddr ObjData_14 + 18738
    .faraddr ObjData_14 + 19088
    .faraddr ObjData_14 + 19106
    .faraddr ObjData_10 + 28734
    .faraddr ObjData_14 + 19132
    .faraddr ObjData_14 + 19158
    .faraddr ObjData_14 + 19184
    .faraddr ObjData_14 + 19210
    .faraddr ObjData_14 + 19236
    .faraddr ObjData_14 + 19262
    .faraddr ObjData_14 + 19280
    .faraddr ObjData_14 + 19298
    .faraddr ObjData_14 + 19316
    .faraddr ObjData_14 + 19334
    .faraddr ObjData_14 + 19352
    .faraddr ObjData_14 + 19370
    .faraddr ObjData_14 + 19392
    .faraddr ObjData_14 + 19414
    .faraddr ObjData_14 + 19440
    .faraddr ObjData_14 + 19466
    .faraddr ObjData_14 + 19492
    .faraddr ObjData_14 + 19518
    .faraddr ObjData_14 + 19544
    .faraddr ObjData_14 + 19570
    .faraddr ObjData_14 + 19592
    .faraddr ObjData_14 + 19618
    .faraddr ObjData_14 + 19644
    .faraddr ObjData_14 + 19670
    .faraddr ObjData_14 + 19696
    .faraddr ObjData_14 + 19722
    .faraddr ObjData_14 + 19748
    .faraddr ObjData_14 + 19774
    .faraddr ObjData_14 + 19800
    .faraddr ObjData_14 + 19826
    .faraddr ObjData_14 + 19852
    .faraddr ObjData_09 + 7184
    .faraddr ObjData_14 + 19106
    .faraddr ObjData_14 + 19334
    .faraddr ObjData_14 + 18990
    .faraddr ObjData_14 + 19048
    .faraddr ObjData_14 + 19874
    .faraddr ObjData_14 + 19916
    .faraddr ObjData_14 + 19958
    .faraddr ObjData_14 + 19984
    .faraddr ObjData_14 + 20006
    .faraddr ObjData_14 + 20032
    .faraddr ObjData_14 + 20054
    .faraddr ObjData_14 + 20080
    .faraddr ObjData_14 + 20102
    .faraddr ObjData_14 + 20132
    .faraddr ObjData_14 + 20154
    .faraddr ObjData_09 + 7508
    .faraddr ObjData_14 + 20176
    .faraddr ObjData_14 + 20198
    .faraddr ObjData_14 + 20216
    .faraddr ObjData_14 + 20198
    .faraddr ObjData_14 + 20216
    .faraddr ObjData_14 + 20234
    .faraddr ObjData_14 + 20256
    .faraddr ObjData_14 + 20278
    .faraddr ObjData_14 + 20344
    .faraddr ObjData_14 + 20358
    .faraddr ObjData_13 + 31004
    .faraddr ObjData_14 + 20384
    .faraddr ObjData_14 + 20394
    .faraddr ObjData_14 + 20404
    .faraddr ObjData_09 + 14896
    .faraddr ObjData_14 + 20422
    .faraddr ObjData_14 + 20436
    .faraddr ObjData_14 + 20450
    .faraddr ObjData_12 + 17134
    .faraddr ObjData_14 + 20464
    .faraddr ObjData_14 + 20478
    .faraddr 0
    .faraddr ObjData_14 + 20504
    .faraddr ObjData_12 + 8396
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 20558
    .faraddr ObjData_14 + 20592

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
    .faraddr ObjData_14 + 21650                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_14 + 22900                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_33
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 624                         ; PH_NIDS
    .faraddr ObjData_14 + 25558                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_33
ObjLists_33:
    .faraddr ObjData_06 + 29172
    .faraddr ObjData_06 + 29172
    .faraddr ObjData_14 + 24070
    .faraddr ObjData_14 + 24088
    .faraddr ObjData_14 + 24106
    .faraddr ObjData_14 + 24120
    .faraddr ObjData_14 + 24134
    .faraddr ObjData_14 + 24148
    .faraddr ObjData_14 + 24162
    .faraddr ObjData_14 + 24176
    .faraddr ObjData_14 + 24190
    .faraddr ObjData_14 + 24208
    .faraddr ObjData_14 + 24226
    .faraddr ObjData_14 + 24244
    .faraddr ObjData_14 + 24258
    .faraddr ObjData_14 + 24276
    .faraddr ObjData_14 + 24294
    .faraddr ObjData_14 + 24312
    .faraddr ObjData_07 + 12228
    .faraddr ObjData_14 + 24326
    .faraddr ObjData_06 + 29430
    .faraddr ObjData_14 + 24344
    .faraddr ObjData_06 + 29468
    .faraddr ObjData_14 + 24362
    .faraddr ObjData_14 + 24376
    .faraddr ObjData_14 + 24394
    .faraddr ObjData_12 + 15616
    .faraddr ObjData_14 + 24408
    .faraddr ObjData_14 + 24422
    .faraddr ObjData_14 + 24444
    .faraddr ObjData_14 + 24462
    .faraddr ObjData_06 + 29578
    .faraddr ObjData_06 + 29592
    .faraddr ObjData_14 + 24480
    .faraddr ObjData_07 + 27706
    .faraddr ObjData_14 + 24498
    .faraddr ObjData_14 + 24516
    .faraddr ObjData_14 + 24542
    .faraddr ObjData_14 + 24560
    .faraddr ObjData_14 + 24570
    .faraddr ObjData_14 + 24580
    .faraddr ObjData_14 + 24594
    .faraddr ObjData_14 + 24608
    .faraddr ObjData_13 + 29934
    .faraddr ObjData_14 + 24622
    .faraddr ObjData_14 + 24648
    .faraddr ObjData_14 + 24662
    .faraddr ObjData_14 + 24676
    .faraddr ObjData_14 + 24690
    .faraddr ObjData_14 + 24708
    .faraddr ObjData_14 + 24730
    .faraddr ObjData_07 + 19686
    .faraddr ObjData_14 + 24498
    .faraddr ObjData_14 + 24752
    .faraddr ObjData_14 + 24774
    .faraddr ObjData_14 + 24796
    .faraddr ObjData_14 + 24818
    .faraddr ObjData_14 + 24832
    .faraddr ObjData_14 + 24846
    .faraddr ObjData_14 + 24856
    .faraddr ObjData_14 + 24890
    .faraddr ObjData_14 + 24904
    .faraddr ObjData_14 + 24914
    .faraddr ObjData_14 + 24924
    .faraddr ObjData_14 + 24934
    .faraddr ObjData_14 + 24956
    .faraddr ObjData_14 + 24978
    .faraddr ObjData_14 + 25000
    .faraddr ObjData_14 + 25022
    .faraddr ObjData_14 + 25044
    .faraddr ObjData_14 + 25058
    .faraddr ObjData_14 + 25058
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 24444
    .faraddr ObjData_14 + 24480
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_07 + 13162
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25146
    .faraddr ObjData_14 + 25184
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25250
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_13 + 30758
    .faraddr ObjData_14 + 25316
    .faraddr ObjData_14 + 25326
    .faraddr ObjData_14 + 25336
    .faraddr ObjData_14 + 25346
    .faraddr ObjData_14 + 25364
    .faraddr ObjData_14 + 25382
    .faraddr ObjData_14 + 6302
    .faraddr ObjData_14 + 25396
    .faraddr ObjData_14 + 25410
    .faraddr ObjData_14 + 25084
    .faraddr ObjData_14 + 25084
    .faraddr 0
    .faraddr ObjData_14 + 25424
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_14 + 25490
    .faraddr ObjData_14 + 25524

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
    .faraddr ObjData_14 + 26582                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_14 + 28736                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_34
    .byte 208                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1076                         ; PH_NIDS
    .faraddr ObjData_15 + 1816                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_34
ObjLists_34:
    .faraddr ObjData_14 + 30062
    .faraddr ObjData_14 + 30062
    .faraddr ObjData_06 + 20496
    .faraddr ObjData_06 + 20518
    .faraddr ObjData_13 + 22126
    .faraddr ObjData_10 + 4334
    .faraddr ObjData_14 + 30084
    .faraddr ObjData_14 + 30102
    .faraddr ObjData_14 + 30120
    .faraddr ObjData_14 + 30146
    .faraddr ObjData_14 + 30168
    .faraddr ObjData_14 + 30186
    .faraddr ObjData_14 + 30208
    .faraddr ObjData_14 + 30230
    .faraddr ObjData_14 + 30248
    .faraddr ObjData_14 + 30266
    .faraddr ObjData_14 + 30288
    .faraddr ObjData_14 + 30310
    .faraddr ObjData_07 + 5138
    .faraddr ObjData_14 + 30208
    .faraddr ObjData_14 + 30230
    .faraddr ObjData_14 + 30332
    .faraddr ObjData_14 + 30354
    .faraddr ObjData_14 + 30084
    .faraddr ObjData_14 + 30376
    .faraddr ObjData_14 + 30398
    .faraddr ObjData_14 + 30420
    .faraddr ObjData_14 + 30168
    .faraddr ObjData_14 + 30442
    .faraddr ObjData_14 + 30464
    .faraddr ObjData_14 + 30486
    .faraddr ObjData_14 + 30084
    .faraddr ObjData_14 + 30504
    .faraddr ObjData_14 + 30522
    .faraddr ObjData_14 + 30544
    .faraddr ObjData_14 + 30168
    .faraddr ObjData_14 + 30562
    .faraddr ObjData_14 + 30580
    .faraddr ObjData_13 + 30208
    .faraddr ObjData_14 + 30606
    .faraddr ObjData_14 + 30632
    .faraddr ObjData_14 + 30658
    .faraddr ObjData_14 + 30684
    .faraddr ObjData_14 + 30710
    .faraddr ObjData_14 + 30736
    .faraddr ObjData_14 + 30754
    .faraddr ObjData_14 + 30772
    .faraddr ObjData_14 + 30790
    .faraddr ObjData_14 + 30808
    .faraddr ObjData_14 + 30826
    .faraddr ObjData_14 + 30844
    .faraddr ObjData_14 + 30866
    .faraddr ObjData_14 + 30888
    .faraddr ObjData_14 + 30914
    .faraddr ObjData_14 + 30940
    .faraddr ObjData_14 + 30966
    .faraddr ObjData_14 + 30992
    .faraddr ObjData_14 + 31018
    .faraddr ObjData_14 + 31044
    .faraddr ObjData_14 + 31066
    .faraddr ObjData_14 + 31092
    .faraddr ObjData_14 + 31118
    .faraddr ObjData_14 + 31144
    .faraddr ObjData_14 + 31170
    .faraddr ObjData_14 + 31196
    .faraddr ObjData_14 + 31222
    .faraddr ObjData_14 + 31248
    .faraddr ObjData_14 + 31274
    .faraddr ObjData_14 + 31300
    .faraddr ObjData_14 + 31326
    .faraddr ObjData_14 + 31348
    .faraddr ObjData_14 + 30580
    .faraddr ObjData_14 + 30808
    .faraddr ObjData_14 + 30464
    .faraddr ObjData_14 + 30522
    .faraddr ObjData_14 + 31370
    .faraddr ObjData_14 + 31412
    .faraddr ObjData_14 + 31454
    .faraddr ObjData_09 + 7530
    .faraddr ObjData_14 + 31480
    .faraddr ObjData_14 + 31506
    .faraddr ObjData_14 + 31528
    .faraddr ObjData_14 + 31554
    .faraddr ObjData_14 + 31576
    .faraddr ObjData_14 + 31606
    .faraddr ObjData_14 + 31628
    .faraddr ObjData_12 + 8142
    .faraddr ObjData_14 + 31650
    .faraddr ObjData_14 + 31672
    .faraddr ObjData_14 + 31690
    .faraddr ObjData_14 + 31672
    .faraddr ObjData_14 + 31690
    .faraddr ObjData_14 + 31708
    .faraddr ObjData_14 + 31730
    .faraddr ObjData_14 + 31752
    .faraddr ObjData_14 + 31818
    .faraddr ObjData_14 + 31832
    .faraddr ObjData_14 + 31858
    .faraddr ObjData_14 + 31868
    .faraddr ObjData_14 + 31878
    .faraddr ObjData_14 + 31888
    .faraddr ObjData_14 + 31906
    .faraddr ObjData_14 + 31924
    .faraddr ObjData_14 + 31938
    .faraddr ObjData_14 + 31952
    .faraddr ObjData_14 + 31966
    .faraddr ObjData_14 + 31980
    .faraddr ObjData_15 + 0
    .faraddr 0
    .faraddr ObjData_15 + 26
    .faraddr ObjData_15 + 80
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 98
    .faraddr ObjData_15 + 132
    .faraddr ObjData_15 + 142
    .faraddr ObjData_15 + 176
    .faraddr ObjData_15 + 176
    .faraddr ObjData_15 + 202
    .faraddr ObjData_15 + 224
    .faraddr ObjData_15 + 246
    .faraddr ObjData_15 + 246
    .faraddr ObjData_15 + 246
    .faraddr ObjData_15 + 246
    .faraddr ObjData_15 + 246
    .faraddr ObjData_15 + 246
    .faraddr ObjData_15 + 296
    .faraddr ObjData_15 + 342
    .faraddr ObjData_15 + 396
    .faraddr ObjData_15 + 458
    .faraddr ObjData_15 + 504
    .faraddr ObjData_15 + 534
    .faraddr ObjData_15 + 534
    .faraddr ObjData_15 + 534
    .faraddr ObjData_15 + 564
    .faraddr ObjData_14 + 7266
    .faraddr ObjData_15 + 594
    .faraddr ObjData_15 + 594
    .faraddr ObjData_15 + 594
    .faraddr ObjData_15 + 594
    .faraddr ObjData_15 + 620
    .faraddr ObjData_15 + 658
    .faraddr ObjData_15 + 684
    .faraddr ObjData_15 + 710
    .faraddr ObjData_15 + 740
    .faraddr ObjData_15 + 594
    .faraddr ObjData_15 + 766
    .faraddr ObjData_15 + 766
    .faraddr ObjData_15 + 800
    .faraddr ObjData_15 + 594
    .faraddr ObjData_15 + 830
    .faraddr ObjData_15 + 830
    .faraddr ObjData_15 + 852
    .faraddr ObjData_15 + 878
    .faraddr ObjData_15 + 912
    .faraddr ObjData_15 + 594
    .faraddr ObjData_15 + 938
    .faraddr ObjData_15 + 960
    .faraddr ObjData_15 + 986
    .faraddr ObjData_15 + 1012
    .faraddr ObjData_15 + 1038
    .faraddr ObjData_15 + 1038
    .faraddr ObjData_15 + 1072
    .faraddr ObjData_15 + 1114
    .faraddr ObjData_15 + 1160
    .faraddr ObjData_15 + 1160
    .faraddr ObjData_15 + 1210
    .faraddr ObjData_15 + 1240
    .faraddr ObjData_15 + 1270
    .faraddr ObjData_15 + 564
    .faraddr ObjData_15 + 564
    .faraddr ObjData_14 + 7266
    .faraddr ObjData_15 + 1304
    .faraddr ObjData_15 + 594
    .faraddr ObjData_15 + 594
    .faraddr ObjData_15 + 1362
    .faraddr ObjData_15 + 1376
    .faraddr ObjData_15 + 1390
    .faraddr ObjData_15 + 1416
    .faraddr ObjData_15 + 1416
    .faraddr ObjData_15 + 1416
    .faraddr ObjData_15 + 1434
    .faraddr ObjData_15 + 1476
    .faraddr ObjData_15 + 1498
    .faraddr ObjData_15 + 1560
    .faraddr ObjData_15 + 1594
    .faraddr ObjData_15 + 1594
    .faraddr ObjData_15 + 1644
    .faraddr ObjData_15 + 1694
    .faraddr ObjData_15 + 1744
    .faraddr ObjData_15 + 1786
    .faraddr ObjData_15 + 1786
    .faraddr ObjData_15 + 1786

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
    .faraddr ObjData_15 + 2840                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_15 + 4850                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_35
    .byte 208                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1004                         ; PH_NIDS
    .faraddr ObjData_15 + 9232                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_35
ObjLists_35:
    .faraddr ObjData_15 + 6160
    .faraddr ObjData_15 + 6160
    .faraddr ObjData_15 + 6174
    .faraddr ObjData_15 + 6192
    .faraddr ObjData_15 + 6210
    .faraddr ObjData_15 + 6224
    .faraddr ObjData_15 + 6238
    .faraddr ObjData_15 + 6252
    .faraddr ObjData_15 + 6266
    .faraddr ObjData_15 + 6280
    .faraddr ObjData_15 + 6294
    .faraddr ObjData_15 + 6312
    .faraddr ObjData_10 + 28346
    .faraddr ObjData_13 + 15478
    .faraddr ObjData_15 + 6330
    .faraddr ObjData_15 + 6348
    .faraddr ObjData_15 + 6366
    .faraddr ObjData_15 + 6384
    .faraddr ObjData_15 + 6398
    .faraddr ObjData_11 + 21286
    .faraddr ObjData_15 + 6412
    .faraddr ObjData_15 + 6430
    .faraddr ObjData_15 + 6448
    .faraddr ObjData_15 + 6462
    .faraddr ObjData_15 + 6476
    .faraddr ObjData_15 + 6494
    .faraddr ObjData_15 + 6508
    .faraddr ObjData_15 + 6522
    .faraddr ObjData_15 + 6536
    .faraddr ObjData_15 + 6558
    .faraddr ObjData_15 + 6576
    .faraddr ObjData_15 + 6594
    .faraddr ObjData_10 + 28640
    .faraddr ObjData_15 + 6608
    .faraddr ObjData_15 + 6626
    .faraddr ObjData_15 + 6644
    .faraddr ObjData_15 + 6662
    .faraddr ObjData_15 + 6688
    .faraddr ObjData_15 + 6706
    .faraddr ObjData_15 + 6716
    .faraddr ObjData_14 + 12928
    .faraddr ObjData_15 + 6726
    .faraddr ObjData_15 + 6740
    .faraddr ObjData_15 + 6754
    .faraddr ObjData_15 + 6768
    .faraddr ObjData_15 + 6794
    .faraddr ObjData_13 + 30152
    .faraddr ObjData_13 + 30166
    .faraddr ObjData_12 + 24818
    .faraddr ObjData_15 + 6808
    .faraddr ObjData_15 + 6830
    .faraddr ObjData_14 + 30606
    .faraddr ObjData_15 + 6644
    .faraddr ObjData_15 + 6852
    .faraddr ObjData_15 + 6874
    .faraddr ObjData_15 + 6896
    .faraddr ObjData_15 + 6918
    .faraddr ObjData_15 + 6932
    .faraddr ObjData_15 + 6946
    .faraddr ObjData_15 + 6956
    .faraddr ObjData_15 + 6990
    .faraddr ObjData_15 + 7004
    .faraddr ObjData_15 + 7014
    .faraddr ObjData_15 + 7024
    .faraddr ObjData_15 + 7034
    .faraddr ObjData_15 + 7056
    .faraddr ObjData_15 + 7078
    .faraddr ObjData_15 + 7100
    .faraddr ObjData_15 + 7122
    .faraddr ObjData_15 + 7144
    .faraddr ObjData_15 + 7158
    .faraddr ObjData_15 + 7158
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 6558
    .faraddr ObjData_15 + 6608
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7246
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7312
    .faraddr ObjData_15 + 7350
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7416
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_14 + 25424
    .faraddr ObjData_15 + 7482
    .faraddr ObjData_15 + 7492
    .faraddr ObjData_07 + 6434
    .faraddr ObjData_15 + 7502
    .faraddr ObjData_15 + 7520
    .faraddr ObjData_15 + 7538
    .faraddr ObjData_15 + 7552
    .faraddr ObjData_15 + 7566
    .faraddr ObjData_15 + 7580
    .faraddr ObjData_15 + 7184
    .faraddr ObjData_15 + 7184
    .faraddr 0
    .faraddr ObjData_15 + 7594
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 7660
    .faraddr ObjData_15 + 7694
    .faraddr ObjData_15 + 7704
    .faraddr ObjData_15 + 7738
    .faraddr ObjData_15 + 7738
    .faraddr ObjData_15 + 7764
    .faraddr ObjData_15 + 7786
    .faraddr ObjData_15 + 7808
    .faraddr ObjData_15 + 7808
    .faraddr ObjData_15 + 7808
    .faraddr ObjData_15 + 7808
    .faraddr ObjData_15 + 7808
    .faraddr ObjData_15 + 7808
    .faraddr ObjData_15 + 7858
    .faraddr ObjData_15 + 7904
    .faraddr ObjData_15 + 7958
    .faraddr ObjData_15 + 8020
    .faraddr ObjData_15 + 8066
    .faraddr ObjData_15 + 8096
    .faraddr ObjData_15 + 8096
    .faraddr ObjData_15 + 8096
    .faraddr ObjData_15 + 8126
    .faraddr ObjData_14 + 6954
    .faraddr ObjData_14 + 6980
    .faraddr ObjData_14 + 6980
    .faraddr ObjData_14 + 6980
    .faraddr ObjData_14 + 6980
    .faraddr ObjData_15 + 8156
    .faraddr ObjData_15 + 8194
    .faraddr ObjData_15 + 8220
    .faraddr ObjData_15 + 8246
    .faraddr ObjData_14 + 14534
    .faraddr ObjData_14 + 6980
    .faraddr ObjData_15 + 8276
    .faraddr ObjData_15 + 8276
    .faraddr ObjData_15 + 8310
    .faraddr ObjData_14 + 6980
    .faraddr ObjData_15 + 8340
    .faraddr ObjData_15 + 8340
    .faraddr ObjData_14 + 7240
    .faraddr ObjData_15 + 8362
    .faraddr ObjData_15 + 8396
    .faraddr ObjData_14 + 6980
    .faraddr ObjData_15 + 8422
    .faraddr ObjData_15 + 8444
    .faraddr ObjData_15 + 8470
    .faraddr ObjData_14 + 14804
    .faraddr ObjData_15 + 8496
    .faraddr ObjData_15 + 8496
    .faraddr ObjData_15 + 8530
    .faraddr ObjData_15 + 8572
    .faraddr ObjData_15 + 8618
    .faraddr ObjData_15 + 8618
    .faraddr ObjData_15 + 8668
    .faraddr ObjData_15 + 8698
    .faraddr ObjData_15 + 8728
    .faraddr ObjData_15 + 8126
    .faraddr ObjData_15 + 8126
    .faraddr ObjData_14 + 6954
    .faraddr ObjData_15 + 8762
    .faraddr ObjData_14 + 6980
    .faraddr ObjData_14 + 6980
    .faraddr ObjData_15 + 8820
    .faraddr ObjData_15 + 8834
    .faraddr ObjData_15 + 8848
    .faraddr ObjData_15 + 8874
    .faraddr ObjData_15 + 8874
    .faraddr ObjData_15 + 8874
    .faraddr ObjData_15 + 8892
    .faraddr ObjData_15 + 8934
    .faraddr ObjData_15 + 8956
    .faraddr ObjData_15 + 9018
    .faraddr ObjData_15 + 9052
    .faraddr ObjData_15 + 9052
    .faraddr ObjData_15 + 9102
    .faraddr ObjData_15 + 9152
    .faraddr ObjData_15 + 1434
    .faraddr ObjData_15 + 9202
    .faraddr ObjData_15 + 9202
    .faraddr ObjData_15 + 9202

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
    .faraddr ObjData_15 + 10256                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_15 + 12052                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_36
    .byte 157                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 897                         ; PH_NIDS
    .faraddr ObjData_15 + 16184                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_36
ObjLists_36:
    .faraddr ObjData_15 + 13182
    .faraddr ObjData_15 + 13182
    .faraddr ObjData_15 + 13204
    .faraddr ObjData_14 + 18632
    .faraddr ObjData_09 + 5864
    .faraddr ObjData_09 + 5886
    .faraddr ObjData_15 + 13226
    .faraddr ObjData_15 + 13244
    .faraddr ObjData_11 + 4466
    .faraddr ObjData_15 + 13262
    .faraddr ObjData_15 + 13284
    .faraddr ObjData_15 + 13302
    .faraddr ObjData_09 + 21138
    .faraddr ObjData_15 + 13324
    .faraddr ObjData_07 + 12342
    .faraddr ObjData_15 + 13342
    .faraddr ObjData_15 + 13364
    .faraddr ObjData_15 + 13386
    .faraddr ObjData_15 + 13408
    .faraddr ObjData_09 + 21138
    .faraddr ObjData_15 + 13324
    .faraddr ObjData_15 + 13434
    .faraddr ObjData_12 + 6738
    .faraddr ObjData_15 + 13226
    .faraddr ObjData_12 + 6760
    .faraddr ObjData_15 + 13456
    .faraddr ObjData_15 + 13478
    .faraddr ObjData_15 + 13284
    .faraddr ObjData_15 + 13500
    .faraddr ObjData_15 + 13522
    .faraddr ObjData_15 + 13544
    .faraddr ObjData_15 + 13226
    .faraddr ObjData_15 + 13562
    .faraddr ObjData_15 + 13580
    .faraddr ObjData_15 + 13602
    .faraddr ObjData_15 + 13284
    .faraddr ObjData_15 + 13620
    .faraddr ObjData_09 + 14014
    .faraddr ObjData_15 + 13638
    .faraddr ObjData_15 + 13664
    .faraddr ObjData_13 + 22374
    .faraddr ObjData_15 + 13690
    .faraddr ObjData_15 + 13716
    .faraddr ObjData_15 + 13742
    .faraddr ObjData_15 + 13768
    .faraddr ObjData_15 + 13786
    .faraddr ObjData_15 + 13804
    .faraddr ObjData_15 + 13822
    .faraddr ObjData_15 + 13840
    .faraddr ObjData_15 + 13858
    .faraddr ObjData_15 + 13876
    .faraddr ObjData_15 + 13898
    .faraddr ObjData_15 + 13920
    .faraddr ObjData_15 + 13946
    .faraddr ObjData_15 + 13972
    .faraddr ObjData_15 + 13998
    .faraddr ObjData_15 + 14024
    .faraddr ObjData_15 + 14050
    .faraddr ObjData_15 + 14076
    .faraddr ObjData_15 + 14098
    .faraddr ObjData_15 + 14124
    .faraddr ObjData_15 + 14150
    .faraddr ObjData_15 + 14176
    .faraddr ObjData_15 + 14202
    .faraddr ObjData_15 + 14228
    .faraddr ObjData_15 + 14254
    .faraddr ObjData_15 + 14280
    .faraddr ObjData_15 + 14306
    .faraddr ObjData_15 + 14332
    .faraddr ObjData_08 + 21844
    .faraddr ObjData_15 + 14358
    .faraddr ObjData_09 + 14014
    .faraddr ObjData_15 + 13840
    .faraddr ObjData_15 + 13522
    .faraddr ObjData_15 + 13580
    .faraddr ObjData_15 + 14380
    .faraddr ObjData_15 + 14422
    .faraddr ObjData_15 + 14464
    .faraddr ObjData_06 + 21818
    .faraddr ObjData_15 + 14490
    .faraddr ObjData_15 + 14516
    .faraddr ObjData_15 + 14538
    .faraddr ObjData_15 + 14564
    .faraddr ObjData_15 + 14586
    .faraddr ObjData_15 + 14616
    .faraddr ObjData_15 + 14638
    .faraddr ObjData_15 + 14660
    .faraddr ObjData_15 + 14682
    .faraddr ObjData_15 + 14704
    .faraddr ObjData_15 + 14722
    .faraddr ObjData_15 + 14704
    .faraddr ObjData_15 + 14722
    .faraddr ObjData_15 + 14740
    .faraddr ObjData_15 + 14762
    .faraddr ObjData_15 + 14784
    .faraddr ObjData_15 + 14850
    .faraddr ObjData_15 + 14864
    .faraddr ObjData_15 + 14890
    .faraddr ObjData_07 + 20930
    .faraddr ObjData_07 + 20940
    .faraddr ObjData_15 + 14900
    .faraddr ObjData_15 + 14918
    .faraddr ObjData_15 + 14936
    .faraddr ObjData_15 + 14950
    .faraddr ObjData_15 + 14964
    .faraddr ObjData_13 + 31064
    .faraddr ObjData_15 + 14978
    .faraddr ObjData_15 + 14992
    .faraddr 0
    .faraddr ObjData_15 + 15018
    .faraddr ObjData_15 + 15072
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 15090
    .faraddr ObjData_15 + 15124
    .faraddr ObjData_15 + 15158
    .faraddr ObjData_15 + 15220
    .faraddr ObjData_15 + 15282
    .faraddr ObjData_15 + 15344
    .faraddr ObjData_15 + 15406
    .faraddr ObjData_15 + 15468
    .faraddr ObjData_15 + 15530
    .faraddr ObjData_15 + 15564
    .faraddr ObjData_15 + 15598
    .faraddr ObjData_15 + 15632
    .faraddr ObjData_15 + 15666
    .faraddr ObjData_15 + 534
    .faraddr ObjData_15 + 15720
    .faraddr ObjData_15 + 15720
    .faraddr ObjData_15 + 15754
    .faraddr ObjData_15 + 15788
    .faraddr ObjData_15 + 15822
    .faraddr ObjData_15 + 15856
    .faraddr ObjData_15 + 15856
    .faraddr ObjData_15 + 15890
    .faraddr ObjData_15 + 8496
    .faraddr ObjData_15 + 15924
    .faraddr ObjData_15 + 15958
    .faraddr ObjData_15 + 16020
    .faraddr ObjData_15 + 16082
    .faraddr ObjData_15 + 16116
    .faraddr ObjData_15 + 16142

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
    .faraddr ObjData_15 + 17208                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_15 + 18864                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_37
    .byte 157                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 827                         ; PH_NIDS
    .faraddr ObjData_15 + 21150                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_37
ObjLists_37:
    .faraddr ObjData_07 + 27178
    .faraddr ObjData_07 + 27178
    .faraddr ObjData_07 + 27192
    .faraddr ObjData_07 + 27210
    .faraddr ObjData_07 + 27228
    .faraddr ObjData_07 + 27242
    .faraddr ObjData_07 + 27256
    .faraddr ObjData_07 + 27270
    .faraddr ObjData_07 + 27284
    .faraddr ObjData_07 + 27298
    .faraddr ObjData_07 + 27312
    .faraddr ObjData_07 + 27330
    .faraddr ObjData_07 + 27348
    .faraddr ObjData_07 + 27366
    .faraddr ObjData_07 + 27380
    .faraddr ObjData_07 + 27398
    .faraddr ObjData_07 + 27416
    .faraddr ObjData_07 + 27434
    .faraddr ObjData_07 + 27448
    .faraddr ObjData_06 + 29350
    .faraddr ObjData_06 + 29368
    .faraddr ObjData_07 + 27462
    .faraddr ObjData_07 + 12242
    .faraddr ObjData_07 + 27480
    .faraddr ObjData_07 + 27494
    .faraddr ObjData_07 + 27512
    .faraddr ObjData_07 + 27526
    .faraddr ObjData_07 + 27540
    .faraddr ObjData_07 + 27554
    .faraddr ObjData_07 + 27576
    .faraddr ObjData_07 + 27594
    .faraddr ObjData_07 + 27612
    .faraddr ObjData_07 + 27626
    .faraddr ObjData_07 + 27644
    .faraddr ObjData_07 + 27662
    .faraddr ObjData_06 + 29592
    .faraddr ObjData_07 + 27680
    .faraddr ObjData_07 + 27706
    .faraddr ObjData_07 + 27724
    .faraddr ObjData_07 + 27734
    .faraddr ObjData_07 + 27744
    .faraddr ObjData_07 + 27758
    .faraddr ObjData_07 + 27772
    .faraddr ObjData_07 + 27786
    .faraddr ObjData_06 + 20800
    .faraddr ObjData_07 + 27800
    .faraddr ObjData_07 + 27814
    .faraddr ObjData_07 + 27828
    .faraddr ObjData_07 + 27842
    .faraddr ObjData_07 + 27860
    .faraddr ObjData_07 + 27882
    .faraddr ObjData_07 + 19634
    .faraddr ObjData_06 + 29592
    .faraddr ObjData_07 + 27904
    .faraddr ObjData_07 + 27926
    .faraddr ObjData_07 + 27948
    .faraddr ObjData_07 + 27970
    .faraddr ObjData_07 + 27984
    .faraddr ObjData_07 + 27998
    .faraddr ObjData_07 + 28008
    .faraddr ObjData_07 + 28042
    .faraddr ObjData_07 + 28056
    .faraddr ObjData_07 + 28066
    .faraddr ObjData_07 + 28076
    .faraddr ObjData_07 + 28086
    .faraddr ObjData_07 + 28108
    .faraddr ObjData_07 + 28130
    .faraddr ObjData_07 + 28152
    .faraddr ObjData_07 + 28174
    .faraddr ObjData_07 + 28196
    .faraddr ObjData_07 + 28210
    .faraddr ObjData_07 + 28210
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 27576
    .faraddr ObjData_07 + 27644
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28298
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28364
    .faraddr ObjData_07 + 28402
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28468
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28534
    .faraddr ObjData_07 + 28600
    .faraddr ObjData_07 + 28610
    .faraddr ObjData_07 + 28620
    .faraddr ObjData_07 + 28630
    .faraddr ObjData_15 + 19986
    .faraddr ObjData_15 + 20004
    .faraddr ObjData_07 + 28680
    .faraddr ObjData_07 + 28694
    .faraddr ObjData_07 + 28708
    .faraddr ObjData_07 + 28236
    .faraddr ObjData_07 + 28236
    .faraddr 0
    .faraddr ObjData_07 + 28722
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 20018
    .faraddr ObjData_15 + 20052
    .faraddr ObjData_15 + 20086
    .faraddr ObjData_15 + 20148
    .faraddr ObjData_15 + 20210
    .faraddr ObjData_15 + 20272
    .faraddr ObjData_15 + 20334
    .faraddr ObjData_15 + 20396
    .faraddr ObjData_15 + 20458
    .faraddr ObjData_15 + 20492
    .faraddr ObjData_15 + 20526
    .faraddr ObjData_15 + 20560
    .faraddr ObjData_15 + 20594
    .faraddr ObjData_15 + 20648
    .faraddr ObjData_15 + 20678
    .faraddr ObjData_15 + 20678
    .faraddr ObjData_15 + 20712
    .faraddr ObjData_15 + 20746
    .faraddr ObjData_15 + 20780
    .faraddr ObjData_15 + 20814
    .faraddr ObjData_15 + 20814
    .faraddr ObjData_15 + 20848
    .faraddr ObjData_15 + 20882
    .faraddr ObjData_15 + 20916
    .faraddr ObjData_15 + 20950
    .faraddr ObjData_15 + 21012
    .faraddr ObjData_15 + 21074
    .faraddr ObjData_15 + 594
    .faraddr ObjData_15 + 21108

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
    .faraddr ObjData_15 + 22174                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_15 + 24240                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_38
    .byte 133                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1032                         ; PH_NIDS
    .faraddr ObjData_15 + 30232                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_38
ObjLists_38:
    .faraddr ObjData_15 + 25774
    .faraddr ObjData_15 + 25774
    .faraddr ObjData_15 + 25796
    .faraddr ObjData_15 + 25818
    .faraddr ObjData_15 + 25840
    .faraddr ObjData_15 + 25862
    .faraddr ObjData_15 + 25884
    .faraddr ObjData_15 + 25902
    .faraddr ObjData_15 + 25920
    .faraddr ObjData_15 + 25946
    .faraddr ObjData_15 + 25968
    .faraddr ObjData_15 + 25986
    .faraddr ObjData_15 + 26008
    .faraddr ObjData_08 + 11974
    .faraddr ObjData_08 + 11992
    .faraddr ObjData_15 + 26030
    .faraddr ObjData_15 + 26052
    .faraddr ObjData_15 + 26074
    .faraddr ObjData_15 + 26096
    .faraddr ObjData_15 + 26008
    .faraddr ObjData_08 + 11974
    .faraddr ObjData_15 + 26122
    .faraddr ObjData_15 + 26144
    .faraddr ObjData_15 + 25884
    .faraddr ObjData_15 + 26166
    .faraddr ObjData_15 + 26188
    .faraddr ObjData_15 + 26210
    .faraddr ObjData_15 + 25968
    .faraddr ObjData_15 + 26232
    .faraddr ObjData_15 + 26254
    .faraddr ObjData_15 + 26276
    .faraddr ObjData_15 + 25884
    .faraddr ObjData_15 + 26294
    .faraddr ObjData_15 + 26312
    .faraddr ObjData_15 + 26334
    .faraddr ObjData_15 + 25968
    .faraddr ObjData_15 + 26352
    .faraddr ObjData_13 + 206
    .faraddr ObjData_15 + 26370
    .faraddr ObjData_15 + 26396
    .faraddr ObjData_15 + 26422
    .faraddr ObjData_08 + 3750
    .faraddr ObjData_15 + 26448
    .faraddr ObjData_15 + 26474
    .faraddr ObjData_15 + 26500
    .faraddr ObjData_15 + 26518
    .faraddr ObjData_15 + 26536
    .faraddr ObjData_15 + 26554
    .faraddr ObjData_15 + 26572
    .faraddr ObjData_15 + 26590
    .faraddr ObjData_15 + 26608
    .faraddr ObjData_15 + 26630
    .faraddr ObjData_15 + 26652
    .faraddr ObjData_15 + 26678
    .faraddr ObjData_15 + 26704
    .faraddr ObjData_15 + 26730
    .faraddr ObjData_15 + 26756
    .faraddr ObjData_15 + 26782
    .faraddr ObjData_15 + 26808
    .faraddr ObjData_15 + 26830
    .faraddr ObjData_15 + 26856
    .faraddr ObjData_15 + 26882
    .faraddr ObjData_15 + 26908
    .faraddr ObjData_15 + 26934
    .faraddr ObjData_15 + 26960
    .faraddr ObjData_15 + 26986
    .faraddr ObjData_15 + 27012
    .faraddr ObjData_15 + 27038
    .faraddr ObjData_15 + 27064
    .faraddr ObjData_09 + 6098
    .faraddr ObjData_10 + 19596
    .faraddr ObjData_13 + 206
    .faraddr ObjData_15 + 26572
    .faraddr ObjData_15 + 26254
    .faraddr ObjData_15 + 26312
    .faraddr ObjData_15 + 27090
    .faraddr ObjData_15 + 27132
    .faraddr ObjData_15 + 27174
    .faraddr ObjData_15 + 27200
    .faraddr ObjData_15 + 27222
    .faraddr ObjData_15 + 27248
    .faraddr ObjData_15 + 27270
    .faraddr ObjData_15 + 27296
    .faraddr ObjData_15 + 27318
    .faraddr ObjData_15 + 27348
    .faraddr ObjData_15 + 27370
    .faraddr ObjData_15 + 27392
    .faraddr ObjData_15 + 27414
    .faraddr ObjData_15 + 27436
    .faraddr ObjData_15 + 27454
    .faraddr ObjData_15 + 27436
    .faraddr ObjData_15 + 27454
    .faraddr ObjData_15 + 27472
    .faraddr ObjData_15 + 27494
    .faraddr ObjData_15 + 27516
    .faraddr ObjData_15 + 27582
    .faraddr ObjData_15 + 27596
    .faraddr ObjData_15 + 27622
    .faraddr ObjData_15 + 27632
    .faraddr ObjData_15 + 27642
    .faraddr ObjData_15 + 27652
    .faraddr ObjData_15 + 27670
    .faraddr ObjData_10 + 4954
    .faraddr ObjData_15 + 27688
    .faraddr ObjData_15 + 27702
    .faraddr ObjData_15 + 27716
    .faraddr ObjData_15 + 27730
    .faraddr ObjData_15 + 27744
    .faraddr 0
    .faraddr ObjData_15 + 27770
    .faraddr ObjData_15 + 27824
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_15 + 27842
    .faraddr ObjData_15 + 28908
    .faraddr ObjData_15 + 28942
    .faraddr ObjData_15 + 29356
    .faraddr ObjData_15 + 29870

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
    .faraddr ObjData_16 + 0                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_16 + 1922                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_39
    .byte 133                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 960                         ; PH_NIDS
    .faraddr ObjData_16 + 7456                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_39
ObjLists_39:
    .faraddr ObjData_16 + 3440
    .faraddr ObjData_16 + 3440
    .faraddr ObjData_16 + 3454
    .faraddr ObjData_16 + 3472
    .faraddr ObjData_16 + 3490
    .faraddr ObjData_16 + 3504
    .faraddr ObjData_16 + 3518
    .faraddr ObjData_16 + 3532
    .faraddr ObjData_16 + 3546
    .faraddr ObjData_16 + 3560
    .faraddr ObjData_16 + 3574
    .faraddr ObjData_16 + 3592
    .faraddr ObjData_16 + 3610
    .faraddr ObjData_16 + 3628
    .faraddr ObjData_16 + 3642
    .faraddr ObjData_16 + 3660
    .faraddr ObjData_16 + 3678
    .faraddr ObjData_16 + 3696
    .faraddr ObjData_16 + 3710
    .faraddr ObjData_16 + 3724
    .faraddr ObjData_08 + 11860
    .faraddr ObjData_16 + 3742
    .faraddr ObjData_16 + 3760
    .faraddr ObjData_16 + 3774
    .faraddr ObjData_16 + 3788
    .faraddr ObjData_16 + 3806
    .faraddr ObjData_16 + 3820
    .faraddr ObjData_16 + 3834
    .faraddr ObjData_16 + 3848
    .faraddr ObjData_16 + 3870
    .faraddr ObjData_16 + 3888
    .faraddr ObjData_16 + 3906
    .faraddr ObjData_16 + 3920
    .faraddr ObjData_16 + 3938
    .faraddr ObjData_16 + 3956
    .faraddr ObjData_16 + 3974
    .faraddr ObjData_16 + 3992
    .faraddr ObjData_16 + 4018
    .faraddr ObjData_16 + 4036
    .faraddr ObjData_16 + 4046
    .faraddr ObjData_16 + 4056
    .faraddr ObjData_16 + 4070
    .faraddr ObjData_16 + 4084
    .faraddr ObjData_16 + 4098
    .faraddr ObjData_16 + 4112
    .faraddr ObjData_16 + 4138
    .faraddr ObjData_13 + 178
    .faraddr ObjData_13 + 192
    .faraddr ObjData_08 + 29496
    .faraddr ObjData_16 + 4152
    .faraddr ObjData_16 + 4174
    .faraddr ObjData_15 + 26396
    .faraddr ObjData_16 + 3974
    .faraddr ObjData_16 + 4196
    .faraddr ObjData_16 + 4218
    .faraddr ObjData_16 + 4240
    .faraddr ObjData_16 + 4262
    .faraddr ObjData_16 + 4276
    .faraddr ObjData_16 + 4290
    .faraddr ObjData_16 + 4300
    .faraddr ObjData_16 + 4334
    .faraddr ObjData_16 + 4348
    .faraddr ObjData_16 + 4358
    .faraddr ObjData_16 + 4368
    .faraddr ObjData_16 + 4378
    .faraddr ObjData_16 + 4400
    .faraddr ObjData_16 + 4422
    .faraddr ObjData_16 + 4444
    .faraddr ObjData_16 + 4466
    .faraddr ObjData_16 + 4488
    .faraddr ObjData_16 + 4502
    .faraddr ObjData_16 + 4502
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 3870
    .faraddr ObjData_16 + 3938
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4590
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4656
    .faraddr ObjData_16 + 4694
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4760
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4826
    .faraddr ObjData_16 + 4892
    .faraddr ObjData_16 + 4902
    .faraddr ObjData_16 + 4912
    .faraddr ObjData_16 + 4922
    .faraddr ObjData_16 + 4940
    .faraddr ObjData_10 + 12652
    .faraddr ObjData_16 + 4958
    .faraddr ObjData_16 + 4972
    .faraddr ObjData_16 + 4986
    .faraddr ObjData_16 + 4528
    .faraddr ObjData_16 + 4528
    .faraddr 0
    .faraddr ObjData_16 + 5000
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 5066
    .faraddr ObjData_16 + 6132
    .faraddr ObjData_16 + 6166
    .faraddr ObjData_16 + 6580
    .faraddr ObjData_16 + 7094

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
    .faraddr ObjData_16 + 8480                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_16 + 9870                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_40
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 694                         ; PH_NIDS
    .faraddr ObjData_16 + 12898                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_40
ObjLists_40:
    .faraddr ObjData_07 + 18994
    .faraddr ObjData_07 + 18994
    .faraddr ObjData_07 + 19016
    .faraddr ObjData_07 + 19038
    .faraddr ObjData_13 + 7972
    .faraddr ObjData_06 + 20382
    .faraddr ObjData_16 + 11048
    .faraddr ObjData_16 + 11066
    .faraddr ObjData_16 + 11084
    .faraddr ObjData_16 + 11110
    .faraddr ObjData_16 + 11132
    .faraddr ObjData_16 + 11150
    .faraddr ObjData_16 + 11172
    .faraddr ObjData_07 + 12378
    .faraddr ObjData_07 + 12396
    .faraddr ObjData_16 + 11194
    .faraddr ObjData_16 + 11216
    .faraddr ObjData_16 + 11238
    .faraddr ObjData_11 + 4722
    .faraddr ObjData_16 + 11172
    .faraddr ObjData_07 + 12378
    .faraddr ObjData_16 + 11260
    .faraddr ObjData_16 + 11282
    .faraddr ObjData_16 + 11048
    .faraddr ObjData_08 + 4478
    .faraddr ObjData_16 + 11304
    .faraddr ObjData_16 + 11326
    .faraddr ObjData_16 + 11132
    .faraddr ObjData_16 + 11348
    .faraddr ObjData_16 + 11370
    .faraddr ObjData_16 + 11392
    .faraddr ObjData_16 + 11048
    .faraddr ObjData_16 + 11410
    .faraddr ObjData_16 + 11428
    .faraddr ObjData_16 + 11450
    .faraddr ObjData_16 + 11132
    .faraddr ObjData_16 + 11468
    .faraddr ObjData_15 + 13664
    .faraddr ObjData_13 + 22374
    .faraddr ObjData_15 + 13690
    .faraddr ObjData_16 + 11486
    .faraddr ObjData_15 + 6768
    .faraddr ObjData_16 + 11512
    .faraddr ObjData_16 + 11538
    .faraddr ObjData_16 + 11564
    .faraddr ObjData_16 + 11582
    .faraddr ObjData_16 + 11600
    .faraddr ObjData_16 + 11618
    .faraddr ObjData_16 + 11636
    .faraddr ObjData_08 + 4868
    .faraddr ObjData_16 + 11654
    .faraddr ObjData_16 + 11676
    .faraddr ObjData_16 + 11698
    .faraddr ObjData_16 + 11724
    .faraddr ObjData_16 + 11750
    .faraddr ObjData_16 + 11776
    .faraddr ObjData_16 + 11802
    .faraddr ObjData_16 + 11828
    .faraddr ObjData_16 + 11854
    .faraddr ObjData_16 + 11876
    .faraddr ObjData_16 + 11902
    .faraddr ObjData_16 + 11928
    .faraddr ObjData_16 + 11954
    .faraddr ObjData_16 + 11980
    .faraddr ObjData_16 + 12006
    .faraddr ObjData_16 + 12032
    .faraddr ObjData_16 + 12058
    .faraddr ObjData_16 + 12084
    .faraddr ObjData_16 + 12110
    .faraddr ObjData_16 + 12136
    .faraddr ObjData_13 + 9170
    .faraddr ObjData_15 + 13664
    .faraddr ObjData_16 + 11636
    .faraddr ObjData_16 + 11370
    .faraddr ObjData_16 + 11428
    .faraddr ObjData_16 + 12158
    .faraddr ObjData_16 + 12200
    .faraddr ObjData_16 + 12242
    .faraddr ObjData_16 + 12268
    .faraddr ObjData_16 + 12290
    .faraddr ObjData_16 + 12316
    .faraddr ObjData_16 + 12338
    .faraddr ObjData_16 + 12364
    .faraddr ObjData_16 + 12386
    .faraddr ObjData_16 + 12416
    .faraddr ObjData_16 + 12438
    .faraddr ObjData_13 + 9472
    .faraddr ObjData_16 + 12460
    .faraddr ObjData_16 + 12482
    .faraddr ObjData_16 + 12500
    .faraddr ObjData_16 + 12482
    .faraddr ObjData_16 + 12500
    .faraddr ObjData_16 + 12518
    .faraddr ObjData_16 + 12540
    .faraddr ObjData_16 + 12562
    .faraddr ObjData_16 + 12628
    .faraddr ObjData_16 + 12642
    .faraddr ObjData_14 + 20384
    .faraddr ObjData_14 + 20394
    .faraddr ObjData_12 + 17054
    .faraddr ObjData_16 + 12668
    .faraddr ObjData_16 + 12686
    .faraddr ObjData_16 + 12704
    .faraddr ObjData_13 + 31092
    .faraddr ObjData_09 + 7840
    .faraddr ObjData_09 + 7854
    .faraddr ObjData_16 + 12718
    .faraddr ObjData_16 + 12732
    .faraddr 0
    .faraddr ObjData_16 + 12758
    .faraddr ObjData_16 + 12812
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 12830
    .faraddr ObjData_16 + 12864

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
    .faraddr ObjData_16 + 13922                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_16 + 15176                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_41
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 626                         ; PH_NIDS
    .faraddr ObjData_16 + 17750                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_41
ObjLists_41:
    .faraddr ObjData_07 + 12050
    .faraddr ObjData_07 + 12050
    .faraddr ObjData_16 + 16354
    .faraddr ObjData_16 + 16372
    .faraddr ObjData_16 + 16390
    .faraddr ObjData_16 + 16404
    .faraddr ObjData_16 + 16418
    .faraddr ObjData_16 + 16432
    .faraddr ObjData_16 + 16446
    .faraddr ObjData_16 + 16460
    .faraddr ObjData_16 + 16474
    .faraddr ObjData_16 + 16492
    .faraddr ObjData_16 + 16510
    .faraddr ObjData_08 + 29856
    .faraddr ObjData_16 + 16528
    .faraddr ObjData_16 + 16546
    .faraddr ObjData_16 + 16564
    .faraddr ObjData_16 + 16582
    .faraddr ObjData_16 + 16596
    .faraddr ObjData_16 + 16610
    .faraddr ObjData_16 + 16628
    .faraddr ObjData_16 + 16646
    .faraddr ObjData_16 + 16664
    .faraddr ObjData_16 + 16678
    .faraddr ObjData_16 + 16692
    .faraddr ObjData_07 + 27612
    .faraddr ObjData_16 + 16710
    .faraddr ObjData_16 + 16724
    .faraddr ObjData_16 + 16738
    .faraddr ObjData_16 + 16760
    .faraddr ObjData_16 + 16778
    .faraddr ObjData_16 + 16796
    .faraddr ObjData_15 + 6412
    .faraddr ObjData_10 + 19618
    .faraddr ObjData_10 + 19636
    .faraddr ObjData_08 + 20980
    .faraddr ObjData_16 + 16810
    .faraddr ObjData_14 + 30230
    .faraddr ObjData_14 + 24570
    .faraddr ObjData_16 + 16836
    .faraddr ObjData_11 + 30650
    .faraddr ObjData_16 + 16846
    .faraddr ObjData_16 + 16860
    .faraddr ObjData_16 + 16874
    .faraddr ObjData_07 + 5138
    .faraddr ObjData_16 + 16888
    .faraddr ObjData_10 + 28706
    .faraddr ObjData_10 + 28720
    .faraddr ObjData_15 + 6688
    .faraddr ObjData_16 + 16902
    .faraddr ObjData_16 + 16924
    .faraddr ObjData_14 + 19158
    .faraddr ObjData_08 + 20980
    .faraddr ObjData_16 + 16946
    .faraddr ObjData_16 + 16968
    .faraddr ObjData_16 + 16990
    .faraddr ObjData_16 + 17012
    .faraddr ObjData_16 + 17026
    .faraddr ObjData_16 + 17040
    .faraddr ObjData_16 + 17050
    .faraddr ObjData_16 + 17084
    .faraddr ObjData_14 + 24914
    .faraddr ObjData_14 + 24924
    .faraddr ObjData_16 + 17098
    .faraddr ObjData_16 + 17108
    .faraddr ObjData_16 + 17130
    .faraddr ObjData_16 + 17152
    .faraddr ObjData_16 + 17174
    .faraddr ObjData_16 + 17196
    .faraddr ObjData_16 + 17218
    .faraddr ObjData_16 + 17232
    .faraddr ObjData_16 + 17232
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 16760
    .faraddr ObjData_10 + 19618
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17320
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17386
    .faraddr ObjData_14 + 13454
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17424
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17490
    .faraddr ObjData_14 + 25326
    .faraddr ObjData_14 + 25336
    .faraddr ObjData_16 + 17556
    .faraddr ObjData_16 + 17566
    .faraddr ObjData_16 + 17584
    .faraddr ObjData_16 + 17602
    .faraddr ObjData_09 + 14942
    .faraddr ObjData_09 + 14956
    .faraddr ObjData_11 + 6022
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr 0
    .faraddr ObjData_16 + 17616
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 17682
    .faraddr ObjData_16 + 17716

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
    .faraddr ObjData_16 + 18774                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_16 + 20938                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_42
    .byte 188                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1081                         ; PH_NIDS
    .faraddr ObjData_16 + 26160                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_42
ObjLists_42:
    .faraddr ObjData_08 + 20548
    .faraddr ObjData_08 + 20548
    .faraddr ObjData_09 + 21024
    .faraddr ObjData_16 + 22168
    .faraddr ObjData_16 + 22190
    .faraddr ObjData_16 + 22212
    .faraddr ObjData_13 + 8034
    .faraddr ObjData_16 + 22234
    .faraddr ObjData_16 + 22252
    .faraddr ObjData_16 + 22278
    .faraddr ObjData_16 + 22300
    .faraddr ObjData_16 + 22318
    .faraddr ObjData_10 + 4334
    .faraddr ObjData_11 + 21268
    .faraddr ObjData_11 + 21286
    .faraddr ObjData_16 + 22340
    .faraddr ObjData_16 + 22362
    .faraddr ObjData_16 + 22384
    .faraddr ObjData_16 + 22406
    .faraddr ObjData_10 + 4334
    .faraddr ObjData_11 + 21268
    .faraddr ObjData_16 + 22432
    .faraddr ObjData_16 + 22454
    .faraddr ObjData_13 + 8034
    .faraddr ObjData_15 + 27200
    .faraddr ObjData_16 + 22476
    .faraddr ObjData_16 + 22498
    .faraddr ObjData_16 + 22300
    .faraddr ObjData_16 + 22520
    .faraddr ObjData_16 + 22542
    .faraddr ObjData_16 + 22564
    .faraddr ObjData_13 + 8034
    .faraddr ObjData_16 + 22582
    .faraddr ObjData_16 + 22600
    .faraddr ObjData_16 + 22622
    .faraddr ObjData_16 + 22300
    .faraddr ObjData_16 + 22640
    .faraddr ObjData_09 + 6438
    .faraddr ObjData_09 + 6464
    .faraddr ObjData_09 + 6490
    .faraddr ObjData_09 + 6516
    .faraddr ObjData_10 + 19994
    .faraddr ObjData_16 + 22658
    .faraddr ObjData_16 + 22684
    .faraddr ObjData_16 + 22710
    .faraddr ObjData_16 + 22728
    .faraddr ObjData_16 + 22746
    .faraddr ObjData_16 + 22764
    .faraddr ObjData_13 + 8670
    .faraddr ObjData_16 + 22782
    .faraddr ObjData_16 + 22800
    .faraddr ObjData_16 + 22822
    .faraddr ObjData_16 + 22844
    .faraddr ObjData_16 + 22870
    .faraddr ObjData_16 + 22896
    .faraddr ObjData_16 + 22922
    .faraddr ObjData_16 + 22948
    .faraddr ObjData_16 + 22974
    .faraddr ObjData_16 + 23000
    .faraddr ObjData_16 + 23022
    .faraddr ObjData_16 + 23048
    .faraddr ObjData_16 + 23074
    .faraddr ObjData_16 + 23100
    .faraddr ObjData_16 + 23126
    .faraddr ObjData_16 + 23152
    .faraddr ObjData_16 + 23178
    .faraddr ObjData_16 + 23204
    .faraddr ObjData_16 + 23230
    .faraddr ObjData_16 + 23256
    .faraddr ObjData_16 + 23282
    .faraddr ObjData_16 + 23304
    .faraddr ObjData_09 + 6438
    .faraddr ObjData_13 + 8670
    .faraddr ObjData_16 + 22542
    .faraddr ObjData_16 + 22600
    .faraddr ObjData_16 + 23326
    .faraddr ObjData_16 + 23368
    .faraddr ObjData_16 + 23410
    .faraddr ObjData_14 + 31348
    .faraddr ObjData_16 + 23436
    .faraddr ObjData_16 + 23462
    .faraddr ObjData_16 + 23484
    .faraddr ObjData_16 + 23510
    .faraddr ObjData_16 + 23532
    .faraddr ObjData_16 + 23562
    .faraddr ObjData_12 + 7988
    .faraddr ObjData_12 + 8010
    .faraddr ObjData_16 + 23584
    .faraddr ObjData_13 + 9556
    .faraddr ObjData_16 + 23606
    .faraddr ObjData_13 + 9556
    .faraddr ObjData_16 + 23606
    .faraddr ObjData_16 + 23624
    .faraddr ObjData_16 + 23646
    .faraddr ObjData_16 + 23668
    .faraddr ObjData_16 + 23734
    .faraddr ObjData_16 + 23748
    .faraddr ObjData_13 + 9724
    .faraddr ObjData_16 + 23774
    .faraddr ObjData_16 + 23784
    .faraddr ObjData_16 + 23794
    .faraddr ObjData_16 + 23812
    .faraddr ObjData_16 + 23830
    .faraddr ObjData_09 + 7868
    .faraddr ObjData_16 + 23844
    .faraddr ObjData_16 + 23858
    .faraddr ObjData_16 + 23872
    .faraddr ObjData_16 + 23886
    .faraddr 0
    .faraddr ObjData_16 + 23912
    .faraddr ObjData_16 + 23966
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 23984
    .faraddr ObjData_16 + 24018
    .faraddr ObjData_16 + 24052
    .faraddr ObjData_16 + 24082
    .faraddr ObjData_16 + 24112
    .faraddr ObjData_16 + 24142
    .faraddr ObjData_16 + 24208
    .faraddr ObjData_16 + 24266
    .faraddr ObjData_16 + 24312
    .faraddr ObjData_16 + 24354
    .faraddr ObjData_16 + 24392
    .faraddr ObjData_16 + 24458
    .faraddr ObjData_16 + 24520
    .faraddr ObjData_16 + 24574
    .faraddr ObjData_16 + 24620
    .faraddr ObjData_16 + 24638
    .faraddr ObjData_16 + 24652
    .faraddr ObjData_16 + 24682
    .faraddr ObjData_16 + 24700
    .faraddr ObjData_16 + 24750
    .faraddr ObjData_16 + 24776
    .faraddr ObjData_16 + 24794
    .faraddr ObjData_16 + 24812
    .faraddr ObjData_16 + 24838
    .faraddr ObjData_16 + 24876
    .faraddr ObjData_16 + 24906
    .faraddr ObjData_16 + 24916
    .faraddr ObjData_16 + 24926
    .faraddr ObjData_16 + 24932
    .faraddr ObjData_16 + 24958
    .faraddr ObjData_16 + 24984
    .faraddr ObjData_16 + 25010
    .faraddr ObjData_16 + 25036
    .faraddr ObjData_16 + 25062
    .faraddr ObjData_16 + 25088
    .faraddr ObjData_16 + 25106
    .faraddr ObjData_16 + 25120
    .faraddr ObjData_16 + 25138
    .faraddr ObjData_16 + 25156
    .faraddr ObjData_16 + 25174
    .faraddr ObjData_16 + 25200
    .faraddr ObjData_16 + 25222
    .faraddr ObjData_16 + 25240
    .faraddr ObjData_16 + 25290
    .faraddr ObjData_16 + 25340
    .faraddr ObjData_16 + 25386
    .faraddr ObjData_16 + 25420
    .faraddr ObjData_16 + 25458
    .faraddr ObjData_16 + 25524
    .faraddr ObjData_16 + 25574
    .faraddr ObjData_16 + 25632
    .faraddr ObjData_16 + 25698
    .faraddr ObjData_16 + 25724
    .faraddr ObjData_16 + 25750
    .faraddr ObjData_16 + 25804
    .faraddr ObjData_16 + 25862
    .faraddr ObjData_16 + 25916
    .faraddr ObjData_16 + 25982
    .faraddr ObjData_16 + 26040
    .faraddr ObjData_16 + 26102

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
    .faraddr ObjData_16 + 27184                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_16 + 29208                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_43
    .byte 188                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1011                         ; PH_NIDS
    .faraddr ObjData_17 + 1910                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_43
ObjLists_43:
    .faraddr ObjData_11 + 30218
    .faraddr ObjData_11 + 30218
    .faraddr ObjData_16 + 30430
    .faraddr ObjData_16 + 30448
    .faraddr ObjData_07 + 12118
    .faraddr ObjData_16 + 30466
    .faraddr ObjData_16 + 30480
    .faraddr ObjData_16 + 30494
    .faraddr ObjData_16 + 30508
    .faraddr ObjData_16 + 30522
    .faraddr ObjData_16 + 30536
    .faraddr ObjData_16 + 30554
    .faraddr ObjData_08 + 3978
    .faraddr ObjData_16 + 4488
    .faraddr ObjData_16 + 30572
    .faraddr ObjData_16 + 30590
    .faraddr ObjData_16 + 30608
    .faraddr ObjData_16 + 30626
    .faraddr ObjData_16 + 30640
    .faraddr ObjData_16 + 30654
    .faraddr ObjData_16 + 30672
    .faraddr ObjData_16 + 30690
    .faraddr ObjData_16 + 30708
    .faraddr ObjData_16 + 30722
    .faraddr ObjData_16 + 30736
    .faraddr ObjData_16 + 30754
    .faraddr ObjData_16 + 30768
    .faraddr ObjData_09 + 13808
    .faraddr ObjData_16 + 30782
    .faraddr ObjData_16 + 30804
    .faraddr ObjData_16 + 30822
    .faraddr ObjData_16 + 30840
    .faraddr ObjData_16 + 30854
    .faraddr ObjData_16 + 30872
    .faraddr ObjData_13 + 29834
    .faraddr ObjData_13 + 29852
    .faraddr ObjData_16 + 30890
    .faraddr ObjData_16 + 30916
    .faraddr ObjData_13 + 15660
    .faraddr ObjData_16 + 30934
    .faraddr ObjData_16 + 30944
    .faraddr ObjData_16 + 30958
    .faraddr ObjData_10 + 28678
    .faraddr ObjData_10 + 28692
    .faraddr ObjData_14 + 19106
    .faraddr ObjData_16 + 30972
    .faraddr ObjData_16 + 30986
    .faraddr ObjData_16 + 31000
    .faraddr ObjData_13 + 30070
    .faraddr ObjData_16 + 31014
    .faraddr ObjData_16 + 31036
    .faraddr ObjData_13 + 8502
    .faraddr ObjData_13 + 29852
    .faraddr ObjData_16 + 31058
    .faraddr ObjData_16 + 31080
    .faraddr ObjData_16 + 31102
    .faraddr ObjData_16 + 31124
    .faraddr ObjData_16 + 31138
    .faraddr ObjData_16 + 31152
    .faraddr ObjData_16 + 31162
    .faraddr ObjData_16 + 31196
    .faraddr ObjData_13 + 15946
    .faraddr ObjData_13 + 15956
    .faraddr ObjData_16 + 31210
    .faraddr ObjData_16 + 31220
    .faraddr ObjData_14 + 25000
    .faraddr ObjData_16 + 31242
    .faraddr ObjData_16 + 31264
    .faraddr ObjData_16 + 31286
    .faraddr ObjData_16 + 31308
    .faraddr ObjData_16 + 31322
    .faraddr ObjData_16 + 31322
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 30804
    .faraddr ObjData_16 + 30872
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31410
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31476
    .faraddr ObjData_16 + 31514
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31580
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31646
    .faraddr ObjData_13 + 16490
    .faraddr ObjData_13 + 16500
    .faraddr ObjData_09 + 22608
    .faraddr ObjData_16 + 31712
    .faraddr ObjData_13 + 9752
    .faraddr ObjData_16 + 31730
    .faraddr ObjData_16 + 31744
    .faraddr ObjData_16 + 31758
    .faraddr ObjData_10 + 29636
    .faraddr ObjData_16 + 31348
    .faraddr ObjData_16 + 31348
    .faraddr 0
    .faraddr ObjData_16 + 31772
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 31838
    .faraddr ObjData_16 + 31872
    .faraddr ObjData_16 + 31906
    .faraddr ObjData_16 + 31936
    .faraddr ObjData_16 + 31966
    .faraddr ObjData_17 + 0
    .faraddr ObjData_17 + 66
    .faraddr ObjData_17 + 124
    .faraddr ObjData_17 + 170
    .faraddr ObjData_17 + 212
    .faraddr ObjData_17 + 250
    .faraddr ObjData_17 + 316
    .faraddr ObjData_17 + 378
    .faraddr ObjData_17 + 432
    .faraddr ObjData_17 + 478
    .faraddr ObjData_17 + 496
    .faraddr ObjData_17 + 510
    .faraddr ObjData_17 + 540
    .faraddr ObjData_17 + 558
    .faraddr ObjData_17 + 608
    .faraddr ObjData_17 + 634
    .faraddr ObjData_17 + 652
    .faraddr ObjData_17 + 670
    .faraddr ObjData_17 + 696
    .faraddr ObjData_17 + 734
    .faraddr ObjData_17 + 764
    .faraddr ObjData_17 + 774
    .faraddr ObjData_17 + 784
    .faraddr ObjData_17 + 790
    .faraddr ObjData_17 + 816
    .faraddr ObjData_17 + 842
    .faraddr ObjData_17 + 868
    .faraddr ObjData_17 + 894
    .faraddr ObjData_17 + 920
    .faraddr ObjData_17 + 946
    .faraddr ObjData_17 + 964
    .faraddr ObjData_17 + 978
    .faraddr ObjData_17 + 996
    .faraddr ObjData_17 + 1014
    .faraddr ObjData_17 + 1032
    .faraddr ObjData_17 + 1058
    .faraddr ObjData_17 + 1080
    .faraddr ObjData_17 + 1098
    .faraddr ObjData_17 + 1148
    .faraddr ObjData_17 + 1198
    .faraddr ObjData_17 + 1244
    .faraddr ObjData_17 + 1278
    .faraddr ObjData_17 + 1316
    .faraddr ObjData_16 + 25524
    .faraddr ObjData_17 + 1382
    .faraddr ObjData_17 + 1440
    .faraddr ObjData_17 + 1506
    .faraddr ObjData_17 + 1532
    .faraddr ObjData_17 + 1558
    .faraddr ObjData_17 + 1612
    .faraddr ObjData_17 + 1670
    .faraddr ObjData_17 + 1724
    .faraddr ObjData_16 + 25574
    .faraddr ObjData_17 + 1790
    .faraddr ObjData_17 + 1852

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
    .faraddr ObjData_17 + 2934                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 4888                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_44
    .byte 169                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 976                         ; PH_NIDS
    .faraddr ObjData_11 + 25192                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_44
ObjLists_44:
    .faraddr ObjData_07 + 18994
    .faraddr ObjData_07 + 18994
    .faraddr ObjData_07 + 19016
    .faraddr ObjData_07 + 19038
    .faraddr ObjData_13 + 7972
    .faraddr ObjData_06 + 20382
    .faraddr ObjData_16 + 11048
    .faraddr ObjData_16 + 11066
    .faraddr ObjData_16 + 11084
    .faraddr ObjData_16 + 11110
    .faraddr ObjData_16 + 11132
    .faraddr ObjData_16 + 11150
    .faraddr ObjData_16 + 11172
    .faraddr ObjData_07 + 12378
    .faraddr ObjData_07 + 12396
    .faraddr ObjData_16 + 11194
    .faraddr ObjData_16 + 11216
    .faraddr ObjData_16 + 11238
    .faraddr ObjData_11 + 4722
    .faraddr ObjData_16 + 11172
    .faraddr ObjData_07 + 12378
    .faraddr ObjData_16 + 11260
    .faraddr ObjData_16 + 11282
    .faraddr ObjData_16 + 11048
    .faraddr ObjData_08 + 4478
    .faraddr ObjData_16 + 11304
    .faraddr ObjData_16 + 11326
    .faraddr ObjData_16 + 11132
    .faraddr ObjData_16 + 11348
    .faraddr ObjData_16 + 11370
    .faraddr ObjData_16 + 11392
    .faraddr ObjData_16 + 11048
    .faraddr ObjData_16 + 11410
    .faraddr ObjData_16 + 11428
    .faraddr ObjData_16 + 11450
    .faraddr ObjData_16 + 11132
    .faraddr ObjData_16 + 11468
    .faraddr ObjData_15 + 13664
    .faraddr ObjData_13 + 22374
    .faraddr ObjData_15 + 13690
    .faraddr ObjData_16 + 11486
    .faraddr ObjData_15 + 6768
    .faraddr ObjData_16 + 11512
    .faraddr ObjData_16 + 11538
    .faraddr ObjData_16 + 11564
    .faraddr ObjData_16 + 11582
    .faraddr ObjData_16 + 11600
    .faraddr ObjData_16 + 11618
    .faraddr ObjData_16 + 11636
    .faraddr ObjData_08 + 4868
    .faraddr ObjData_16 + 11654
    .faraddr ObjData_16 + 11676
    .faraddr ObjData_16 + 11698
    .faraddr ObjData_16 + 11724
    .faraddr ObjData_16 + 11750
    .faraddr ObjData_16 + 11776
    .faraddr ObjData_16 + 11802
    .faraddr ObjData_16 + 11828
    .faraddr ObjData_16 + 11854
    .faraddr ObjData_16 + 11876
    .faraddr ObjData_16 + 11902
    .faraddr ObjData_16 + 11928
    .faraddr ObjData_16 + 11954
    .faraddr ObjData_16 + 11980
    .faraddr ObjData_16 + 12006
    .faraddr ObjData_16 + 12032
    .faraddr ObjData_16 + 12058
    .faraddr ObjData_16 + 12084
    .faraddr ObjData_16 + 12110
    .faraddr ObjData_16 + 12136
    .faraddr ObjData_13 + 9170
    .faraddr ObjData_15 + 13664
    .faraddr ObjData_16 + 11636
    .faraddr ObjData_16 + 11370
    .faraddr ObjData_16 + 11428
    .faraddr ObjData_16 + 12158
    .faraddr ObjData_16 + 12200
    .faraddr ObjData_16 + 12242
    .faraddr ObjData_16 + 12268
    .faraddr ObjData_16 + 12290
    .faraddr ObjData_16 + 12316
    .faraddr ObjData_16 + 12338
    .faraddr ObjData_16 + 12364
    .faraddr ObjData_16 + 12386
    .faraddr ObjData_16 + 12416
    .faraddr ObjData_16 + 12438
    .faraddr ObjData_13 + 9472
    .faraddr ObjData_16 + 12460
    .faraddr ObjData_16 + 12482
    .faraddr ObjData_16 + 12500
    .faraddr ObjData_16 + 12482
    .faraddr ObjData_16 + 12500
    .faraddr ObjData_16 + 12518
    .faraddr ObjData_16 + 12540
    .faraddr ObjData_16 + 12562
    .faraddr ObjData_16 + 12628
    .faraddr ObjData_16 + 12642
    .faraddr ObjData_14 + 20384
    .faraddr ObjData_14 + 20394
    .faraddr ObjData_12 + 17054
    .faraddr ObjData_16 + 12668
    .faraddr ObjData_16 + 12686
    .faraddr ObjData_16 + 12704
    .faraddr ObjData_13 + 31092
    .faraddr ObjData_09 + 7840
    .faraddr ObjData_09 + 7854
    .faraddr ObjData_16 + 12718
    .faraddr ObjData_16 + 12732
    .faraddr 0
    .faraddr ObjData_16 + 12758
    .faraddr ObjData_16 + 12812
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 12830
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 12864
    .faraddr ObjData_17 + 6118
    .faraddr ObjData_17 + 6148
    .faraddr ObjData_17 + 6182
    .faraddr ObjData_17 + 6232
    .faraddr ObjData_17 + 6282
    .faraddr ObjData_17 + 6332
    .faraddr ObjData_17 + 6378
    .faraddr ObjData_17 + 6408
    .faraddr ObjData_17 + 6442
    .faraddr ObjData_17 + 6480
    .faraddr ObjData_17 + 6518
    .faraddr ObjData_17 + 6560
    .faraddr ObjData_17 + 6598
    .faraddr ObjData_17 + 6648
    .faraddr ObjData_17 + 6698
    .faraddr ObjData_17 + 6740
    .faraddr ObjData_17 + 6790
    .faraddr ObjData_17 + 6820
    .faraddr ObjData_17 + 6854
    .faraddr ObjData_17 + 6884
    .faraddr ObjData_17 + 6918
    .faraddr ObjData_17 + 6952
    .faraddr ObjData_17 + 6998
    .faraddr ObjData_17 + 7036
    .faraddr ObjData_17 + 7082
    .faraddr ObjData_17 + 7116
    .faraddr ObjData_17 + 7150
    .faraddr ObjData_17 + 7184
    .faraddr ObjData_17 + 7226
    .faraddr ObjData_17 + 7268
    .faraddr ObjData_17 + 7294
    .faraddr ObjData_17 + 7320
    .faraddr ObjData_17 + 7320
    .faraddr ObjData_17 + 7354
    .faraddr ObjData_17 + 7384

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
    .faraddr ObjData_17 + 7410                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 9228                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_45
    .byte 169                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 908                         ; PH_NIDS
    .faraddr ObjData_12 + 1902                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_45
ObjLists_45:
    .faraddr ObjData_07 + 12050
    .faraddr ObjData_07 + 12050
    .faraddr ObjData_16 + 16354
    .faraddr ObjData_16 + 16372
    .faraddr ObjData_16 + 16390
    .faraddr ObjData_16 + 16404
    .faraddr ObjData_16 + 16418
    .faraddr ObjData_16 + 16432
    .faraddr ObjData_16 + 16446
    .faraddr ObjData_16 + 16460
    .faraddr ObjData_16 + 16474
    .faraddr ObjData_16 + 16492
    .faraddr ObjData_16 + 16510
    .faraddr ObjData_08 + 29856
    .faraddr ObjData_16 + 16528
    .faraddr ObjData_16 + 16546
    .faraddr ObjData_16 + 16564
    .faraddr ObjData_16 + 16582
    .faraddr ObjData_16 + 16596
    .faraddr ObjData_16 + 16610
    .faraddr ObjData_16 + 16628
    .faraddr ObjData_16 + 16646
    .faraddr ObjData_16 + 16664
    .faraddr ObjData_16 + 16678
    .faraddr ObjData_16 + 16692
    .faraddr ObjData_07 + 27612
    .faraddr ObjData_16 + 16710
    .faraddr ObjData_16 + 16724
    .faraddr ObjData_16 + 16738
    .faraddr ObjData_16 + 16760
    .faraddr ObjData_16 + 16778
    .faraddr ObjData_16 + 16796
    .faraddr ObjData_15 + 6412
    .faraddr ObjData_10 + 19618
    .faraddr ObjData_10 + 19636
    .faraddr ObjData_08 + 20980
    .faraddr ObjData_16 + 16810
    .faraddr ObjData_14 + 30230
    .faraddr ObjData_14 + 24570
    .faraddr ObjData_16 + 16836
    .faraddr ObjData_11 + 30650
    .faraddr ObjData_16 + 16846
    .faraddr ObjData_16 + 16860
    .faraddr ObjData_16 + 16874
    .faraddr ObjData_07 + 5138
    .faraddr ObjData_16 + 16888
    .faraddr ObjData_10 + 28706
    .faraddr ObjData_10 + 28720
    .faraddr ObjData_15 + 6688
    .faraddr ObjData_16 + 16902
    .faraddr ObjData_16 + 16924
    .faraddr ObjData_14 + 19158
    .faraddr ObjData_08 + 20980
    .faraddr ObjData_16 + 16946
    .faraddr ObjData_16 + 16968
    .faraddr ObjData_16 + 16990
    .faraddr ObjData_16 + 17012
    .faraddr ObjData_16 + 17026
    .faraddr ObjData_16 + 17040
    .faraddr ObjData_16 + 17050
    .faraddr ObjData_16 + 17084
    .faraddr ObjData_14 + 24914
    .faraddr ObjData_14 + 24924
    .faraddr ObjData_16 + 17098
    .faraddr ObjData_16 + 17108
    .faraddr ObjData_16 + 17130
    .faraddr ObjData_16 + 17152
    .faraddr ObjData_16 + 17174
    .faraddr ObjData_16 + 17196
    .faraddr ObjData_16 + 17218
    .faraddr ObjData_16 + 17232
    .faraddr ObjData_16 + 17232
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 16760
    .faraddr ObjData_10 + 19618
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17320
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17386
    .faraddr ObjData_14 + 13454
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17424
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17490
    .faraddr ObjData_14 + 25326
    .faraddr ObjData_14 + 25336
    .faraddr ObjData_16 + 17556
    .faraddr ObjData_16 + 17566
    .faraddr ObjData_16 + 17584
    .faraddr ObjData_16 + 17602
    .faraddr ObjData_09 + 14942
    .faraddr ObjData_09 + 14956
    .faraddr ObjData_11 + 6022
    .faraddr ObjData_16 + 17258
    .faraddr ObjData_16 + 17258
    .faraddr 0
    .faraddr ObjData_16 + 17616
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 17682
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_16 + 17716
    .faraddr ObjData_17 + 10458
    .faraddr ObjData_17 + 10488
    .faraddr ObjData_17 + 10522
    .faraddr ObjData_17 + 10572
    .faraddr ObjData_17 + 10622
    .faraddr ObjData_17 + 10672
    .faraddr ObjData_17 + 10718
    .faraddr ObjData_17 + 10748
    .faraddr ObjData_17 + 10782
    .faraddr ObjData_17 + 10820
    .faraddr ObjData_17 + 10858
    .faraddr ObjData_17 + 10900
    .faraddr ObjData_17 + 10938
    .faraddr ObjData_17 + 10988
    .faraddr ObjData_17 + 11038
    .faraddr ObjData_17 + 11080
    .faraddr ObjData_17 + 11130
    .faraddr ObjData_17 + 11160
    .faraddr ObjData_17 + 11194
    .faraddr ObjData_17 + 11224
    .faraddr ObjData_17 + 11258
    .faraddr ObjData_17 + 11292
    .faraddr ObjData_17 + 11338
    .faraddr ObjData_17 + 11376
    .faraddr ObjData_17 + 11422
    .faraddr ObjData_17 + 6820
    .faraddr ObjData_17 + 11456
    .faraddr ObjData_17 + 11490
    .faraddr ObjData_17 + 11532
    .faraddr ObjData_17 + 11574
    .faraddr ObjData_17 + 11600
    .faraddr ObjData_17 + 11626
    .faraddr ObjData_17 + 11626
    .faraddr ObjData_17 + 11660
    .faraddr ObjData_17 + 11690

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
    .faraddr ObjData_17 + 11716                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 12990                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_46
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 636                         ; PH_NIDS
    .faraddr ObjData_17 + 16046                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_46
ObjLists_46:
    .faraddr ObjData_08 + 3546
    .faraddr ObjData_08 + 3546
    .faraddr ObjData_11 + 4218
    .faraddr ObjData_09 + 20776
    .faraddr ObjData_09 + 20798
    .faraddr ObjData_09 + 20820
    .faraddr ObjData_17 + 14112
    .faraddr ObjData_17 + 14130
    .faraddr ObjData_17 + 14148
    .faraddr ObjData_17 + 14174
    .faraddr ObjData_17 + 14196
    .faraddr ObjData_17 + 14214
    .faraddr ObjData_17 + 14236
    .faraddr ObjData_15 + 26590
    .faraddr ObjData_17 + 14258
    .faraddr ObjData_08 + 20526
    .faraddr ObjData_17 + 14276
    .faraddr ObjData_17 + 14298
    .faraddr ObjData_17 + 14320
    .faraddr ObjData_17 + 14236
    .faraddr ObjData_15 + 26590
    .faraddr ObjData_17 + 14346
    .faraddr ObjData_10 + 19428
    .faraddr ObjData_17 + 14112
    .faraddr ObjData_10 + 19450
    .faraddr ObjData_17 + 14368
    .faraddr ObjData_17 + 14390
    .faraddr ObjData_17 + 14196
    .faraddr ObjData_17 + 14412
    .faraddr ObjData_17 + 14434
    .faraddr ObjData_17 + 14456
    .faraddr ObjData_17 + 14112
    .faraddr ObjData_17 + 14474
    .faraddr ObjData_17 + 14492
    .faraddr ObjData_17 + 14514
    .faraddr ObjData_17 + 14196
    .faraddr ObjData_17 + 14532
    .faraddr ObjData_17 + 14550
    .faraddr ObjData_17 + 14576
    .faraddr ObjData_17 + 14602
    .faraddr ObjData_06 + 29654
    .faraddr ObjData_17 + 14628
    .faraddr ObjData_17 + 14654
    .faraddr ObjData_17 + 14680
    .faraddr ObjData_17 + 14706
    .faraddr ObjData_17 + 14724
    .faraddr ObjData_17 + 14742
    .faraddr ObjData_17 + 14760
    .faraddr ObjData_17 + 14778
    .faraddr ObjData_17 + 14796
    .faraddr ObjData_17 + 14814
    .faraddr ObjData_17 + 14836
    .faraddr ObjData_17 + 14858
    .faraddr ObjData_17 + 14884
    .faraddr ObjData_17 + 14910
    .faraddr ObjData_17 + 14936
    .faraddr ObjData_17 + 14962
    .faraddr ObjData_17 + 14988
    .faraddr ObjData_17 + 15014
    .faraddr ObjData_17 + 15036
    .faraddr ObjData_17 + 15062
    .faraddr ObjData_17 + 15088
    .faraddr ObjData_17 + 15114
    .faraddr ObjData_17 + 15140
    .faraddr ObjData_17 + 15166
    .faraddr ObjData_17 + 15192
    .faraddr ObjData_17 + 15218
    .faraddr ObjData_17 + 15244
    .faraddr ObjData_17 + 15270
    .faraddr ObjData_17 + 15296
    .faraddr ObjData_11 + 5424
    .faraddr ObjData_17 + 14550
    .faraddr ObjData_17 + 14778
    .faraddr ObjData_17 + 14434
    .faraddr ObjData_17 + 14492
    .faraddr ObjData_17 + 15318
    .faraddr ObjData_17 + 15360
    .faraddr ObjData_17 + 15402
    .faraddr ObjData_17 + 15428
    .faraddr ObjData_17 + 15450
    .faraddr ObjData_17 + 15476
    .faraddr ObjData_17 + 15498
    .faraddr ObjData_17 + 15524
    .faraddr ObjData_17 + 15546
    .faraddr ObjData_17 + 15576
    .faraddr ObjData_13 + 9170
    .faraddr ObjData_11 + 5726
    .faraddr ObjData_17 + 15598
    .faraddr ObjData_17 + 15620
    .faraddr ObjData_17 + 15638
    .faraddr ObjData_17 + 15620
    .faraddr ObjData_17 + 15638
    .faraddr ObjData_17 + 15656
    .faraddr ObjData_17 + 15678
    .faraddr ObjData_17 + 15700
    .faraddr ObjData_17 + 15766
    .faraddr ObjData_17 + 15780
    .faraddr ObjData_09 + 14868
    .faraddr ObjData_17 + 15806
    .faraddr ObjData_13 + 16480
    .faraddr ObjData_17 + 15816
    .faraddr ObjData_17 + 15834
    .faraddr ObjData_17 + 15852
    .faraddr ObjData_14 + 25396
    .faraddr ObjData_14 + 25410
    .faraddr ObjData_16 + 31744
    .faraddr ObjData_17 + 15866
    .faraddr ObjData_17 + 15880
    .faraddr 0
    .faraddr ObjData_17 + 15906
    .faraddr ObjData_17 + 15960
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_17 + 15978
    .faraddr ObjData_17 + 16012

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
    .faraddr ObjData_17 + 17070                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 18200                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_47
    .byte 130                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 564                         ; PH_NIDS
    .faraddr ObjData_17 + 20844                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_47
ObjLists_47:
    .faraddr ObjData_16 + 4084
    .faraddr ObjData_16 + 4084
    .faraddr ObjData_17 + 19306
    .faraddr ObjData_17 + 19324
    .faraddr ObjData_17 + 19342
    .faraddr ObjData_17 + 19356
    .faraddr ObjData_17 + 19370
    .faraddr ObjData_17 + 19384
    .faraddr ObjData_17 + 19398
    .faraddr ObjData_17 + 19412
    .faraddr ObjData_17 + 19426
    .faraddr ObjData_17 + 19444
    .faraddr ObjData_17 + 19462
    .faraddr ObjData_17 + 19480
    .faraddr ObjData_17 + 19494
    .faraddr ObjData_17 + 19512
    .faraddr ObjData_17 + 19530
    .faraddr ObjData_17 + 19548
    .faraddr ObjData_17 + 19562
    .faraddr ObjData_17 + 19576
    .faraddr ObjData_17 + 19594
    .faraddr ObjData_17 + 19612
    .faraddr ObjData_17 + 19630
    .faraddr ObjData_17 + 19644
    .faraddr ObjData_17 + 19658
    .faraddr ObjData_17 + 19676
    .faraddr ObjData_17 + 19690
    .faraddr ObjData_17 + 19704
    .faraddr ObjData_17 + 19718
    .faraddr ObjData_17 + 19740
    .faraddr ObjData_17 + 19758
    .faraddr ObjData_17 + 19776
    .faraddr ObjData_17 + 19790
    .faraddr ObjData_16 + 16510
    .faraddr ObjData_17 + 19808
    .faraddr ObjData_17 + 19826
    .faraddr ObjData_17 + 19844
    .faraddr ObjData_17 + 19870
    .faraddr ObjData_17 + 19888
    .faraddr ObjData_17 + 19898
    .faraddr ObjData_13 + 640
    .faraddr ObjData_17 + 19908
    .faraddr ObjData_06 + 29468
    .faraddr ObjData_06 + 29482
    .faraddr ObjData_17 + 19922
    .faraddr ObjData_17 + 19948
    .faraddr ObjData_16 + 16710
    .faraddr ObjData_17 + 19962
    .faraddr ObjData_11 + 21268
    .faraddr ObjData_17 + 19976
    .faraddr ObjData_17 + 19998
    .faraddr ObjData_17 + 14602
    .faraddr ObjData_17 + 19826
    .faraddr ObjData_17 + 20020
    .faraddr ObjData_17 + 20042
    .faraddr ObjData_17 + 20064
    .faraddr ObjData_17 + 20086
    .faraddr ObjData_17 + 20100
    .faraddr ObjData_17 + 20114
    .faraddr ObjData_17 + 20124
    .faraddr ObjData_17 + 20158
    .faraddr ObjData_17 + 20172
    .faraddr ObjData_17 + 20182
    .faraddr ObjData_17 + 20192
    .faraddr ObjData_17 + 20202
    .faraddr ObjData_17 + 20224
    .faraddr ObjData_17 + 20246
    .faraddr ObjData_17 + 20268
    .faraddr ObjData_17 + 20290
    .faraddr ObjData_17 + 20312
    .faraddr ObjData_17 + 20326
    .faraddr ObjData_17 + 20326
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 19740
    .faraddr ObjData_16 + 16510
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20414
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20480
    .faraddr ObjData_17 + 20518
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20584
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20650
    .faraddr ObjData_17 + 20716
    .faraddr ObjData_17 + 20726
    .faraddr ObjData_17 + 20736
    .faraddr ObjData_17 + 20746
    .faraddr ObjData_17 + 20764
    .faraddr ObjData_17 + 20782
    .faraddr ObjData_17 + 20796
    .faraddr ObjData_11 + 13628
    .faraddr ObjData_06 + 30456
    .faraddr ObjData_17 + 20352
    .faraddr ObjData_17 + 20352
    .faraddr 0
    .faraddr ObjData_13 + 16282
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_17 + 15978
    .faraddr ObjData_17 + 20810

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
    .faraddr ObjData_17 + 21868                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 22522                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 326                         ; PH_NIDS
    .faraddr ObjData_17 + 23828                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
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
    .faraddr ObjData_17 + 24852                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 25522                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 334                         ; PH_NIDS
    .faraddr ObjData_17 + 26860                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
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
    .faraddr ObjData_17 + 27884                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_17 + 28692                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 403                         ; PH_NIDS
    .faraddr ObjData_17 + 30334                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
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
    .faraddr ObjData_17 + 31358                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 0                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 131                         ; PH_NIDS
    .faraddr ObjData_18 + 526                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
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
    .faraddr ObjData_18 + 1550                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 4540                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_52
    .byte 26                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1494                         ; PH_NIDS
    .faraddr ObjData_17 + 30334                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_52
ObjLists_52:
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_18 + 6178
    .faraddr 0
    .faraddr ObjData_18 + 6584
    .faraddr 0
    .faraddr ObjData_18 + 7462
    .faraddr 0
    .faraddr ObjData_18 + 8828
    .faraddr 0
    .faraddr ObjData_18 + 9114
    .faraddr ObjData_18 + 9244
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_18 + 10246

ObjProfile_53:                                  ; ('scene', 5, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 10756                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 4540                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 409                         ; PH_NIDS
    .faraddr ObjData_17 + 30334                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_53

ObjProfile_54:                                  ; ('scene', 7, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 22306
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 11576                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 12316                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 369                         ; PH_NIDS
    .faraddr ObjData_18 + 13794                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_54

ObjProfile_55:                                  ; ('scene', 8, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 14818                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 15638                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 409                         ; PH_NIDS
    .faraddr ObjData_17 + 30334                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_55

ObjProfile_56:                                  ; ('scene', 10, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 17276                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 18084                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 403                         ; PH_NIDS
    .faraddr ObjData_17 + 30334                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_56

ObjProfile_57:                                  ; ('scene', 11, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 25621
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 19722                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 20120                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 198                         ; PH_NIDS
    .faraddr ObjData_18 + 20914                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_57

ObjProfile_58:                                  ; ('scene', 12, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 21938                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 22752                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 406                         ; PH_NIDS
    .faraddr ObjData_17 + 30334                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_58

ObjProfile_59:                                  ; ('scene', 13, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 26260
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 24386                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 25130                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 371                         ; PH_NIDS
    .faraddr ObjData_18 + 26616                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_59

ObjProfile_60:                                  ; ('scene', 14, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 27640                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 28460                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 409                         ; PH_NIDS
    .faraddr ObjData_17 + 30334                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_60

ObjProfile_61:                                  ; ('scene', 15, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 0
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_18 + 30102                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_18 + 30676                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 286                         ; PH_NIDS
    .faraddr ObjData_19 + 0                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_61

ObjProfile_62:                                  ; ('scene', 18, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 6685
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 9429
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10659
    .faraddr ObjData_19 + 1024                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 1444                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 209                         ; PH_NIDS
    .faraddr ObjData_19 + 2914                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_62

ObjProfile_63:                                  ; ('scene', 21, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 16074
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 19055
    .faraddr ObjData_00 + 20547
    .faraddr ObjData_00 + 21285
    .faraddr ObjData_19 + 3938                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 4414                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 237                         ; PH_NIDS
    .faraddr ObjData_19 + 5476                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_63

ObjProfile_64:                                  ; ('scene', 24, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 20727
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 24802
    .faraddr ObjData_03 + 24863
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_19 + 6500                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 7026                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 262                         ; PH_NIDS
    .faraddr ObjData_19 + 8316                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_64

ObjProfile_65:                                  ; ('scene', 27, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 25189
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 24802
    .faraddr ObjData_03 + 27250
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_19 + 9340                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 9960                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 309                         ; PH_NIDS
    .faraddr ObjData_19 + 11338                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_65

ObjProfile_66:                                  ; ('scene', 30, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_00 + 26448
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 29614
    .faraddr ObjData_00 + 30215
    .faraddr ObjData_00 + 30887
    .faraddr ObjData_19 + 12362                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 12852                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 244                         ; PH_NIDS
    .faraddr ObjData_19 + 13958                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_66

ObjProfile_67:                                  ; ('scene', 33, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 27682
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 28868
    .faraddr ObjData_03 + 29080
    .faraddr ObjData_03 + 30158
    .faraddr ObjData_19 + 14982                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 15360                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 188                         ; PH_NIDS
    .faraddr ObjData_19 + 16482                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_67

ObjProfile_68:                                  ; ('scene', 36, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 3898
    .faraddr ObjData_01 + 4805
    .faraddr ObjData_01 + 5283
    .faraddr ObjData_19 + 17506                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 17736                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 114                         ; PH_NIDS
    .faraddr ObjData_19 + 18822                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 1                               ; PH_RES: every cell resident (method R)
.global ObjProfile_68

ObjProfile_69:                                  ; ('scene', 39, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 2794
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_04 + 2898
    .faraddr ObjData_19 + 19846                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 20358                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 255                         ; PH_NIDS
    .faraddr ObjData_19 + 21484                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_69

ObjProfile_70:                                  ; ('scene', 42, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 8582
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 16900
    .faraddr ObjData_01 + 17832
    .faraddr ObjData_01 + 8582
    .faraddr ObjData_19 + 22508                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 22858                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 174                         ; PH_NIDS
    .faraddr ObjData_19 + 24160                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_70

ObjProfile_71:                                  ; ('scene', 45, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 3847
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 8548
    .faraddr ObjData_04 + 8765
    .faraddr ObjData_04 + 9104
    .faraddr ObjData_19 + 25184                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 25762                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 288                         ; PH_NIDS
    .faraddr ObjData_19 + 27028                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_71

ObjProfile_72:                                  ; ('scene', 48, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 18464
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 22093
    .faraddr ObjData_01 + 23004
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_19 + 28052                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_19 + 28568                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 257                         ; PH_NIDS
    .faraddr ObjData_19 + 29726                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_72

ObjProfile_73:                                  ; ('scene', 51, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 9230
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 10602
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_19 + 30750                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 0                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 241                         ; PH_NIDS
    .faraddr ObjData_20 + 1070                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_73

ObjProfile_74:                                  ; ('scene', 54, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_01 + 23018
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_01 + 26100
    .faraddr ObjData_01 + 27996
    .faraddr ObjData_01 + 28064
    .faraddr ObjData_20 + 2094                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 2504                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 204                         ; PH_NIDS
    .faraddr ObjData_20 + 3854                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_74

ObjProfile_75:                                  ; ('scene', 57, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 10676
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 8548
    .faraddr ObjData_04 + 8765
    .faraddr ObjData_04 + 15856
    .faraddr ObjData_20 + 4878                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 5042                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 81                         ; PH_NIDS
    .faraddr ObjData_20 + 6516                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 1                               ; PH_RES: every cell resident (method R)
.global ObjProfile_75

ObjProfile_76:                                  ; ('scene', 60, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 0
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 2207
    .faraddr ObjData_02 + 3249
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_20 + 7540                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 7708                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 83                         ; PH_NIDS
    .faraddr ObjData_20 + 8882                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 1                               ; PH_RES: every cell resident (method R)
.global ObjProfile_76

ObjProfile_77:                                  ; ('scene', 63, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 17417
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 18959
    .faraddr ObjData_03 + 24863
    .faraddr ObjData_04 + 19051
    .faraddr ObjData_20 + 9906                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 10422                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 257                         ; PH_NIDS
    .faraddr ObjData_20 + 11556                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_77

ObjProfile_78:                                  ; ('scene', 66, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 3485
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 9612
    .faraddr ObjData_02 + 10560
    .faraddr ObjData_02 + 11765
    .faraddr ObjData_20 + 12580                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 13128                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 273                         ; PH_NIDS
    .faraddr ObjData_20 + 14342                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_78

ObjProfile_79:                                  ; ('scene', 69, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 19877
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_04 + 25083
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_04 + 25344
    .faraddr ObjData_20 + 15366                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 15896                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 264                         ; PH_NIDS
    .faraddr ObjData_20 + 17090                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_79

ObjProfile_80:                                  ; ('scene', 72, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 14053
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 16762
    .faraddr ObjData_02 + 16810
    .faraddr ObjData_02 + 20727
    .faraddr ObjData_20 + 18114                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 18532                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 208                         ; PH_NIDS
    .faraddr ObjData_20 + 19474                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_80

ObjProfile_81:                                  ; ('scene', 75, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 23548
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 29246
    .faraddr ObjData_02 + 29301
    .faraddr ObjData_03 + 0
    .faraddr ObjData_20 + 20498                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 20814                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 157                         ; PH_NIDS
    .faraddr ObjData_20 + 22064                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_81

ObjProfile_82:                                  ; ('scene', 78, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 23548
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 29246
    .faraddr ObjData_02 + 29301
    .faraddr ObjData_03 + 0
    .faraddr ObjData_20 + 23088                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 23604                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 257                         ; PH_NIDS
    .faraddr ObjData_20 + 22064                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_82

ObjProfile_83:                                  ; ('scene', 81, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 2788
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 7723
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_03 + 13242
    .faraddr ObjData_20 + 24790                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 25440                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 324                         ; PH_NIDS
    .faraddr ObjData_20 + 26890                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_83

ObjProfile_84:                                  ; ('scene', 84, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_04 + 26080
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_20 + 27914                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 28306                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 195                         ; PH_NIDS
    .faraddr ObjData_20 + 29368                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_84

ObjProfile_85:                                  ; ('scene', 87, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_03 + 15252
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_03 + 20179
    .faraddr ObjData_03 + 20469
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_20 + 30392                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_20 + 30592                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 99                         ; PH_NIDS
    .faraddr ObjData_21 + 0                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 1                               ; PH_RES: every cell resident (method R)
.global ObjProfile_85

ObjProfile_86:                                  ; ('scene', 88, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_21 + 1024                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_21 + 1584                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 279                         ; PH_NIDS
    .faraddr ObjData_17 + 30334                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_86

ObjProfile_87:                                  ; ('scene', 89, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 3648
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_21 + 2714                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_21 + 3354                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 319                         ; PH_NIDS
    .faraddr ObjData_21 + 4632                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_87

ObjProfile_88:                                  ; ('scene', 91, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 7594
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_21 + 5656                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_21 + 6294                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 318                         ; PH_NIDS
    .faraddr ObjData_21 + 7568                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_88

ObjProfile_89:                                  ; ('scene', 92, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 12672
    .faraddr ObjData_05 + 18473
    .faraddr ObjData_05 + 20436
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_21 + 8592                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_21 + 9388                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 397                         ; PH_NIDS
    .faraddr ObjData_17 + 30334                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_89

ObjProfile_90:                                  ; ('scene', 93, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 10497
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_21 + 11006                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_21 + 11636                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 314                         ; PH_NIDS
    .faraddr ObjData_21 + 12894                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_90

ObjProfile_91:                                  ; ('scene', 94, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_00 + 4796
    .faraddr ObjData_02 + 23548
    .faraddr ObjData_00 + 8553
    .faraddr ObjData_02 + 29246
    .faraddr ObjData_02 + 29301
    .faraddr ObjData_03 + 0
    .faraddr ObjData_21 + 13918                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_21 + 14486                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 283                         ; PH_NIDS
    .faraddr ObjData_20 + 22064                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_91

ObjProfile_92:                                  ; ('world', 1, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 22306
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_21 + 15672                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_21 + 18198                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_92
    .byte 19                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1262                         ; PH_NIDS
    .faraddr ObjData_18 + 13794                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_92
ObjLists_92:
    .faraddr ObjData_21 + 19676
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_21 + 19686
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_21 + 20352
    .faraddr ObjData_21 + 20370
    .faraddr ObjData_21 + 20916
    .faraddr ObjData_21 + 21030
    .faraddr ObjData_21 + 21200
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_21 + 21374
    .faraddr ObjData_21 + 21576
    .faraddr ObjData_21 + 21834
    .faraddr 0
    .faraddr ObjData_21 + 22500

ObjProfile_93:                                  ; ('world', 2, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 20860
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_21 + 23422                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_21 + 24074                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_93
    .byte 16                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 325                         ; PH_NIDS
    .faraddr ObjData_18 + 526                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_93
ObjLists_93:
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_21 + 24600
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_21 + 25126
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_21 + 24600

ObjProfile_94:                                  ; ('world', 3, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 25621
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_21 + 25432                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_21 + 26168                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_94
    .byte 10                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 367                         ; PH_NIDS
    .faraddr ObjData_18 + 20914                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_94
ObjLists_94:
    .faraddr 0
    .faraddr ObjData_21 + 26962
    .faraddr ObjData_21 + 27220
    .faraddr ObjData_21 + 27398
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_21 + 27560
    .faraddr ObjData_21 + 27722

ObjProfile_95:                                  ; ('world', 4, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_05 + 26260
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_21 + 27804                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_21 + 29492                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_95
    .byte 11                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 843                         ; PH_NIDS
    .faraddr ObjData_18 + 26616                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_95
ObjLists_95:
    .faraddr ObjData_21 + 30974
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_22 + 0
    .faraddr ObjData_22 + 574
    .faraddr 0
    .faraddr ObjData_22 + 1340
    .faraddr ObjData_22 + 1570
    .faraddr 0
    .faraddr ObjData_22 + 1812
    .faraddr ObjData_22 + 2578

ObjProfile_96:                                  ; ('world', 5, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 0
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_22 + 2852                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_22 + 4490                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_96
    .byte 15                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 818                         ; PH_NIDS
    .faraddr ObjData_19 + 0                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_96
ObjLists_96:
    .faraddr 0
    .faraddr ObjData_22 + 5640
    .faraddr 0
    .faraddr ObjData_22 + 6002
    .faraddr 0
    .faraddr ObjData_22 + 6002
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_22 + 6388
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_22 + 7242
    .faraddr ObjData_22 + 6388

ObjProfile_97:                                  ; ('world', 6, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 3648
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_22 + 7792                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_22 + 9612                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_97
    .byte 12                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 909                         ; PH_NIDS
    .faraddr ObjData_21 + 4632                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_97
ObjLists_97:
    .faraddr 0
    .faraddr ObjData_22 + 10382
    .faraddr ObjData_22 + 10936
    .faraddr ObjData_22 + 11082
    .faraddr 0
    .faraddr ObjData_22 + 11200
    .faraddr 0
    .faraddr ObjData_22 + 11842
    .faraddr ObjData_22 + 12664
    .faraddr 0
    .faraddr ObjData_22 + 13070
    .faraddr ObjData_22 + 13456

ObjProfile_98:                                  ; ('world', 7, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 7594
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_22 + 13718                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_22 + 9612                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_98
    .byte 17                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 1139                         ; PH_NIDS
    .faraddr ObjData_21 + 7568                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_98
ObjLists_98:
    .faraddr 0
    .faraddr ObjData_22 + 15998
    .faraddr ObjData_22 + 16256
    .faraddr 0
    .faraddr ObjData_22 + 17450
    .faraddr 0
    .faraddr ObjData_22 + 17856
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_22 + 18942
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_22 + 19940

ObjProfile_99:                                  ; ('world', 8, 0)
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr 0
    .faraddr ObjData_06 + 10497
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_00 + 10655
    .faraddr ObjData_22 + 20962                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_22 + 22042                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr ObjLists_99
    .byte 6                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 539                         ; PH_NIDS
    .faraddr ObjData_21 + 12894                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_99
ObjLists_99:
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_22 + 23300
    .faraddr ObjData_22 + 23998
    .faraddr ObjData_22 + 24256

ObjProfile_100:                                  ; ('oldcard', 0, 0)
    .faraddr ObjData_06 + 14316
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr 0
    .faraddr ObjData_22 + 24326                ; PH_CELLS: local id - 1 -> global id (words)
    .faraddr ObjData_22 + 24328                ; PH_INIT: pattern cell, local id; $FFFF
    .faraddr 0
    .byte 0                               ; PH_NLISTS
    .byte 0                               ; PH_NPIN
    .byte 2                               ; PH_TABLES
    .byte 128                              ; PH_RING
    .faraddr 0
    .faraddr 0
    .word 0                         ; PH_NIDS
    .faraddr ObjData_22 + 24330                ; PH_PSETS: pattern cell -> the sprite sets that name it (bit s)
    .byte 0                               ; PH_RES: every cell resident (method R)
.global ObjProfile_100

