; The sprite subsystem's tables (made by tools/snes/engine/obj_build.py; not edited by hand).
.p816
.segment "CODE"
.a8
.i8

ObjGChunks:                                       ; far address of each 4,096-cell chunk of the global cell table, 4 bytes each
    .faraddr ObjGCells0
    .byte 0
    .faraddr ObjGCells1
    .byte 0
    .faraddr ObjGCells2
    .byte 0
    .faraddr ObjGCells3
    .byte 0
    .faraddr ObjGCells4
    .byte 0
.global ObjGChunks

ObjConsts:
    .byte 240, 224      ; MIRROR_WIDTH 16 and 32 wide
    .byte 16, 0      ; X_MIN 16 and 32 wide
.global ObjConsts
ObjLists:                                       ; the object lists by zRasterStage (88 slots each)
    .byte 84, 85, 86, 87, 80, 81, 82, 83, 0, 1, 2, 4, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79
    .byte 84, 85, 86, 87, 80, 81, 82, 83, 16, 17, 18, 19, 20, 21, 22, 23, 0, 1, 2, 4, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79
    .byte 84, 85, 86, 87, 80, 81, 82, 83, 16, 17, 18, 19, 20, 21, 22, 23, 0, 1, 2, 4, 3, 5, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
    .byte 84, 85, 86, 87, 80, 81, 82, 83, 0, 1, 2, 4, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79
    .byte 84, 85, 86, 87, 80, 81, 82, 83, 0, 1, 2, 4, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79
.global ObjLists

; profile by stage byte (zStage; bit 7 = second route) and character: slot (stage & $1F) | (stage >> 2 & $20), * 2 + character
; (main stages $00-$10 in slots 0-$1F, second routes $80-$8E in $20-$3F: the old (stage & $0F) | (stage >> 3 & $10) put stage $10 on stage $00)
ObjStageProfile:                                  ; 64 stage slots x 2 characters, $FF = none
    .byte 0, 1, 255, 255, 2, 3, 255, 255, 4, 5, 6, 7, 8, 9, 10, 11
    .byte 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 255, 255, 22, 23, 255, 255
    .byte 24, 25, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 0, 1, 255, 255, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37
    .byte 38, 39, 40, 41, 42, 43, 255, 255, 44, 45, 255, 255, 46, 47, 255, 255
    .byte 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255
    .byte 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255
.global ObjStageProfile
ObjSceneProfile:                                  ; by scene number 0-94, $FF = none; then scene $5E after stage $0C
    .byte 48, 49, 93, 93, 52, 53, 52, 92, 92, 92, 94, 94, 95, 95, 96, 96
    .byte 53, 53, 62, 53, 53, 63, 53, 53, 64, 53, 53, 65, 53, 53, 66, 53
    .byte 53, 67, 53, 53, 68, 53, 53, 69, 53, 53, 70, 53, 53, 71, 53, 53
    .byte 72, 53, 53, 73, 53, 53, 74, 53, 53, 75, 53, 53, 76, 53, 53, 77
    .byte 53, 53, 78, 53, 53, 79, 53, 53, 80, 53, 53, 81, 53, 53, 82, 53
    .byte 53, 83, 53, 53, 84, 53, 53, 85, 97, 97, 98, 98, 99, 99, 91, 44
.global ObjSceneProfile
ObjOldCardProfile:                                ; the old System Card's title screen and player screen, $FF = none
    .byte 100, 100
.global ObjOldCardProfile
ObjProfileCount = 101
.global ObjProfileCount
ObjProfiles:
    .faraddr ObjProfile_0
    .faraddr ObjProfile_1
    .faraddr ObjProfile_2
    .faraddr ObjProfile_3
    .faraddr ObjProfile_4
    .faraddr ObjProfile_5
    .faraddr ObjProfile_6
    .faraddr ObjProfile_7
    .faraddr ObjProfile_8
    .faraddr ObjProfile_9
    .faraddr ObjProfile_10
    .faraddr ObjProfile_11
    .faraddr ObjProfile_12
    .faraddr ObjProfile_13
    .faraddr ObjProfile_14
    .faraddr ObjProfile_15
    .faraddr ObjProfile_16
    .faraddr ObjProfile_17
    .faraddr ObjProfile_18
    .faraddr ObjProfile_19
    .faraddr ObjProfile_20
    .faraddr ObjProfile_21
    .faraddr ObjProfile_22
    .faraddr ObjProfile_23
    .faraddr ObjProfile_24
    .faraddr ObjProfile_25
    .faraddr ObjProfile_26
    .faraddr ObjProfile_27
    .faraddr ObjProfile_28
    .faraddr ObjProfile_29
    .faraddr ObjProfile_30
    .faraddr ObjProfile_31
    .faraddr ObjProfile_32
    .faraddr ObjProfile_33
    .faraddr ObjProfile_34
    .faraddr ObjProfile_35
    .faraddr ObjProfile_36
    .faraddr ObjProfile_37
    .faraddr ObjProfile_38
    .faraddr ObjProfile_39
    .faraddr ObjProfile_40
    .faraddr ObjProfile_41
    .faraddr ObjProfile_42
    .faraddr ObjProfile_43
    .faraddr ObjProfile_44
    .faraddr ObjProfile_45
    .faraddr ObjProfile_46
    .faraddr ObjProfile_47
    .faraddr ObjProfile_48
    .faraddr ObjProfile_49
    .faraddr ObjProfile_50
    .faraddr ObjProfile_51
    .faraddr ObjProfile_52
    .faraddr ObjProfile_53
    .faraddr ObjProfile_54
    .faraddr ObjProfile_55
    .faraddr ObjProfile_56
    .faraddr ObjProfile_57
    .faraddr ObjProfile_58
    .faraddr ObjProfile_59
    .faraddr ObjProfile_60
    .faraddr ObjProfile_61
    .faraddr ObjProfile_62
    .faraddr ObjProfile_63
    .faraddr ObjProfile_64
    .faraddr ObjProfile_65
    .faraddr ObjProfile_66
    .faraddr ObjProfile_67
    .faraddr ObjProfile_68
    .faraddr ObjProfile_69
    .faraddr ObjProfile_70
    .faraddr ObjProfile_71
    .faraddr ObjProfile_72
    .faraddr ObjProfile_73
    .faraddr ObjProfile_74
    .faraddr ObjProfile_75
    .faraddr ObjProfile_76
    .faraddr ObjProfile_77
    .faraddr ObjProfile_78
    .faraddr ObjProfile_79
    .faraddr ObjProfile_80
    .faraddr ObjProfile_81
    .faraddr ObjProfile_82
    .faraddr ObjProfile_83
    .faraddr ObjProfile_84
    .faraddr ObjProfile_85
    .faraddr ObjProfile_86
    .faraddr ObjProfile_87
    .faraddr ObjProfile_88
    .faraddr ObjProfile_89
    .faraddr ObjProfile_90
    .faraddr ObjProfile_91
    .faraddr ObjProfile_92
    .faraddr ObjProfile_93
    .faraddr ObjProfile_94
    .faraddr ObjProfile_95
    .faraddr ObjProfile_96
    .faraddr ObjProfile_97
    .faraddr ObjProfile_98
    .faraddr ObjProfile_99
    .faraddr ObjProfile_100
.global ObjProfiles
