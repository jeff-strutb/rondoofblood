; The stage section's entry loader, as each stage program holds it: asm/rondo/system/stage_entry.s converted for the SA-1.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head, snes/game/huc.inc.
;
; The 23 copies are one routine: they differ in the stage program's table of section records and the disc sector. The original's
; listing of each copy names three of its branch targets by labels of other overlays (AnimateAndCueNine, EndingFrameList,
; SoundModulate); decoded from the bytes they are the copy's own raster-effect read, Y read and X store (the labels of the census
; listing of the same routine, asm/rondo/system/stage_census.s). The record and the adds table are the stage program's own data,
; read from the disc at build time.
;
; The record (14 bytes) of a section is read through a pointer in zTemp00-01, which the converted code makes from the table in
; this file; the records are in this file's bank, so the pointer's data bank is the routine's own.

.p816
.include "state.inc"
.include "huc.inc"


.export LoadStageEntry
.export LoadStageEntry024D, LoadStageEntryB, LoadStageEntryC, LoadStageEntryD, LoadStageEntryE, LoadStageEntryF
.export LoadStageEntryG, LoadStageEntryH, LoadStageEntryI, LoadStageEntryJ, LoadStageEntryK, LoadStageEntryL
.export LoadStageEntryM, LoadStageEntryN, LoadStageEntryO, LoadStageEntryP, LoadStageEntryQ, LoadStageEntryR
.export LoadStageEntryS, LoadStageEntryT, LoadStageEntryU, LoadStageEntryV, LoadStageEntryW

.segment "CODE"
.a8
.i8

; @disc load stage 0 0
; @disc bytes StageEntryData 6B:9BC4 14
; @disc bytes LoadStageEntryXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9BC2), each the native address of its record in StageEntryData:
StageEntryRecords:
    .addr StageEntryData

; Each stage's table of entry records, in the slot order of stage_tables.s (13ED's records at $9F62 are 12CD's bytes).
StageEntryRecordTabs:
    .addr StageEntryRecords, StageEntryRecordsB, StageEntryRecordsE, StageEntryRecordsG, StageEntryRecordsI, StageEntryRecordsK
    .addr StageEntryRecordsM, StageEntryRecordsO, StageEntryRecordsQ, StageEntryRecordsS, StageEntryRecordsT, StageEntryRecordsU
    .addr StageEntryRecordsW, StageEntryRecordsC, StageEntryRecordsD, StageEntryRecordsF, StageEntryRecordsH, StageEntryRecordsJ
    .addr StageEntryRecordsL, StageEntryRecordsN, StageEntryRecordsP, StageEntryRecordsR, StageEntryRecordsT, StageEntryRecordsV

; @original LoadStageEntry 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecords, the words at 6B:9BC2) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (024E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
; NATIVE: one routine for every stage (the original's copy at $8952 of each program, each reading its own table of records): the stage's
; table of records is its entry of StageEntryRecordTabs (by slot, StageSlot), its word at twice zField83 the record. The adds table at
; $8A32 is the same 4 bytes in every program (compared on the disc), LoadStageEntryXLoAdds.
LoadStageEntry:
LoadStageEntry024D:
.a8
.i8
    stz <zRasterStage
    phx                             ; X is the caller's until the adds' index, as in the original
    CALL StageSlot
    asl a
    tax
    lda StageEntryRecordTabs,x
    sta <zTemp00
    lda StageEntryRecordTabs+1,x
    sta <zTemp01                    ; the stage's table of records
    plx
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda (<zTemp00),y
    sta <zTemp00                    ; the section's record
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntry_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntry_at1
LoadStageEntry_at0:
    lda (<zTemp00),y
    bne LoadStageEntry_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntry_at3
LoadStageEntry_at2:
    iny
    sta OBJ_X
LoadStageEntry_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntry_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntry_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntry_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryXLoAdds,x
    sta OBJ_X
LoadStageEntry_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntry_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntry_at5
LoadStageEntry_at4:
    iny
LoadStageEntry_at5:
    rts

; @disc load stage 2 0
; @disc bytes StageEntryDataB 6B:9C83 126
; @disc bytes LoadStageEntryBXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9C71), each the native address of its record in StageEntryDataB:
StageEntryRecordsB:
    .addr StageEntryDataB, StageEntryDataB+$E, StageEntryDataB+$1C, StageEntryDataB+$2A, StageEntryDataB+$38, StageEntryDataB+$46, StageEntryDataB+$54, StageEntryDataB+$62
    .addr StageEntryDataB+$70

; @original LoadStageEntryB 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsB, the words at 6B:9C71) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (050E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryB:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsB,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryB_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryB_at1
LoadStageEntryB_at0:
    lda (<zTemp00),y
    bne LoadStageEntryB_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryB_at3
LoadStageEntryB_at2:
    iny
    sta OBJ_X
LoadStageEntryB_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryB_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryB_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryB_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryBXLoAdds,x
    sta OBJ_X
LoadStageEntryB_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryB_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryB_at5
LoadStageEntryB_at4:
    iny
LoadStageEntryB_at5:
    rts

; @disc load stage 19 0
; @disc bytes StageEntryDataC 6B:9EAF 14
; @disc bytes LoadStageEntryCXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9EAD), each the native address of its record in StageEntryDataC:
StageEntryRecordsC:
    .addr StageEntryDataC

; @original LoadStageEntryC 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsC, the words at 6B:9EAD) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (05BE:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryC:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsC,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryC_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryC_at1
LoadStageEntryC_at0:
    lda (<zTemp00),y
    bne LoadStageEntryC_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryC_at3
LoadStageEntryC_at2:
    iny
    sta OBJ_X
LoadStageEntryC_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryC_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryC_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryC_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryCXLoAdds,x
    sta OBJ_X
LoadStageEntryC_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryC_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryC_at5
LoadStageEntryC_at4:
    iny
LoadStageEntryC_at5:
    rts

; @disc load scene 5 0 25 27
; @disc bytes StageEntryDataD 6B:9F74 28
; @disc bytes LoadStageEntryDXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9F70), each the native address of its record in StageEntryDataD:
StageEntryRecordsD:
    .addr StageEntryDataD, StageEntryDataD+$E

; @original LoadStageEntryD 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsD, the words at 6B:9F70) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (071E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryD:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsD,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryD_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryD_at1
LoadStageEntryD_at0:
    lda (<zTemp00),y
    bne LoadStageEntryD_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryD_at3
LoadStageEntryD_at2:
    iny
    sta OBJ_X
LoadStageEntryD_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryD_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryD_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryD_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryDXLoAdds,x
    sta OBJ_X
LoadStageEntryD_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryD_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryD_at5
LoadStageEntryD_at4:
    iny
LoadStageEntryD_at5:
    rts

; @disc load stage 4 0
; @disc bytes StageEntryDataE 6B:9D47 210
; @disc bytes LoadStageEntryEXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9D29), each the native address of its record in StageEntryDataE:
StageEntryRecordsE:
    .addr StageEntryDataE, StageEntryDataE+$E, StageEntryDataE+$1C, StageEntryDataE+$2A, StageEntryDataE+$38, StageEntryDataE+$46, StageEntryDataE+$54, StageEntryDataE+$62
    .addr StageEntryDataE+$70, StageEntryDataE+$7E, StageEntryDataE+$8C, StageEntryDataE+$9A, StageEntryDataE+$A8, StageEntryDataE+$B6, StageEntryDataE+$C4

; @original LoadStageEntryE 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsE, the words at 6B:9D29) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (07CE:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryE:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsE,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryE_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryE_at1
LoadStageEntryE_at0:
    lda (<zTemp00),y
    bne LoadStageEntryE_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryE_at3
LoadStageEntryE_at2:
    iny
    sta OBJ_X
LoadStageEntryE_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryE_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryE_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryE_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryEXLoAdds,x
    sta OBJ_X
LoadStageEntryE_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryE_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryE_at5
LoadStageEntryE_at4:
    iny
LoadStageEntryE_at5:
    rts

; @disc load scene 5 0 31 33
; @disc bytes StageEntryDataF 6B:9E74 28
; @disc bytes LoadStageEntryFXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9E70), each the native address of its record in StageEntryDataF:
StageEntryRecordsF:
    .addr StageEntryDataF, StageEntryDataF+$E

; @original LoadStageEntryF 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsF, the words at 6B:9E70) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (087E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryF:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsF,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryF_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryF_at1
LoadStageEntryF_at0:
    lda (<zTemp00),y
    bne LoadStageEntryF_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryF_at3
LoadStageEntryF_at2:
    iny
    sta OBJ_X
LoadStageEntryF_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryF_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryF_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryF_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryFXLoAdds,x
    sta OBJ_X
LoadStageEntryF_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryF_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryF_at5
LoadStageEntryF_at4:
    iny
LoadStageEntryF_at5:
    rts

; @disc load stage 5 0
; @disc bytes StageEntryDataG 6B:9D82 126
; @disc bytes LoadStageEntryGXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9D6C), each the native address of its record in StageEntryDataG:
StageEntryRecordsG:
    .addr StageEntryDataG, StageEntryDataG+$E, StageEntryDataG+$1C, StageEntryDataG+$2A, StageEntryDataG+$38, StageEntryDataG+$46, StageEntryDataG+$54, StageEntryDataG+$62
    .addr StageEntryDataG+$62, StageEntryDataG+$62, StageEntryDataG+$70

; @original LoadStageEntryG 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsG, the words at 6B:9D6C) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (092E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryG:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsG,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryG_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryG_at1
LoadStageEntryG_at0:
    lda (<zTemp00),y
    bne LoadStageEntryG_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryG_at3
LoadStageEntryG_at2:
    iny
    sta OBJ_X
LoadStageEntryG_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryG_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryG_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryG_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryGXLoAdds,x
    sta OBJ_X
LoadStageEntryG_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryG_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryG_at5
LoadStageEntryG_at4:
    iny
LoadStageEntryG_at5:
    rts

; @disc load scene 5 0 37 39
; @disc bytes StageEntryDataH 6B:9EBA 28
; @disc bytes LoadStageEntryHXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9EB6), each the native address of its record in StageEntryDataH:
StageEntryRecordsH:
    .addr StageEntryDataH, StageEntryDataH+$E

; @original LoadStageEntryH 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsH, the words at 6B:9EB6) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (09DE:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryH:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsH,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryH_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryH_at1
LoadStageEntryH_at0:
    lda (<zTemp00),y
    bne LoadStageEntryH_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryH_at3
LoadStageEntryH_at2:
    iny
    sta OBJ_X
LoadStageEntryH_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryH_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryH_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryH_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryHXLoAdds,x
    sta OBJ_X
LoadStageEntryH_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryH_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryH_at5
LoadStageEntryH_at4:
    iny
LoadStageEntryH_at5:
    rts

; @disc load stage 6 0
; @disc bytes StageEntryDataI 6B:9D6C 196
; @disc bytes LoadStageEntryIXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9D50), each the native address of its record in StageEntryDataI:
StageEntryRecordsI:
    .addr StageEntryDataI, StageEntryDataI+$E, StageEntryDataI+$1C, StageEntryDataI+$2A, StageEntryDataI+$38, StageEntryDataI+$46, StageEntryDataI+$54, StageEntryDataI+$62
    .addr StageEntryDataI+$70, StageEntryDataI+$7E, StageEntryDataI+$8C, StageEntryDataI+$9A, StageEntryDataI+$A8, StageEntryDataI+$B6

; @original LoadStageEntryI 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsI, the words at 6B:9D50) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (0A8E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryI:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsI,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryI_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryI_at1
LoadStageEntryI_at0:
    lda (<zTemp00),y
    bne LoadStageEntryI_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryI_at3
LoadStageEntryI_at2:
    iny
    sta OBJ_X
LoadStageEntryI_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryI_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryI_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryI_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryIXLoAdds,x
    sta OBJ_X
LoadStageEntryI_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryI_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryI_at5
LoadStageEntryI_at4:
    iny
LoadStageEntryI_at5:
    rts

; @disc load scene 5 0 43 45
; @disc bytes StageEntryDataJ 6B:9E85 28
; @disc bytes LoadStageEntryJXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9E81), each the native address of its record in StageEntryDataJ:
StageEntryRecordsJ:
    .addr StageEntryDataJ, StageEntryDataJ+$E

; @original LoadStageEntryJ 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsJ, the words at 6B:9E81) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (0B3E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryJ:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsJ,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryJ_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryJ_at1
LoadStageEntryJ_at0:
    lda (<zTemp00),y
    bne LoadStageEntryJ_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryJ_at3
LoadStageEntryJ_at2:
    iny
    sta OBJ_X
LoadStageEntryJ_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryJ_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryJ_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryJ_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryJXLoAdds,x
    sta OBJ_X
LoadStageEntryJ_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryJ_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryJ_at5
LoadStageEntryJ_at4:
    iny
LoadStageEntryJ_at5:
    rts

; @disc load stage 7 0
; @disc bytes StageEntryDataK 6B:9D25 224
; @disc bytes LoadStageEntryKXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9D05), each the native address of its record in StageEntryDataK:
StageEntryRecordsK:
    .addr StageEntryDataK, StageEntryDataK+$E, StageEntryDataK+$1C, StageEntryDataK+$2A, StageEntryDataK+$38, StageEntryDataK+$46, StageEntryDataK+$54, StageEntryDataK+$62
    .addr StageEntryDataK+$70, StageEntryDataK+$7E, StageEntryDataK+$8C, StageEntryDataK+$9A, StageEntryDataK+$A8, StageEntryDataK+$B6, StageEntryDataK+$C4, StageEntryDataK+$D2

; @original LoadStageEntryK 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsK, the words at 6B:9D05) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (0BEE:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryK:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsK,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryK_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryK_at1
LoadStageEntryK_at0:
    lda (<zTemp00),y
    bne LoadStageEntryK_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryK_at3
LoadStageEntryK_at2:
    iny
    sta OBJ_X
LoadStageEntryK_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryK_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryK_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryK_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryKXLoAdds,x
    sta OBJ_X
LoadStageEntryK_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryK_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryK_at5
LoadStageEntryK_at4:
    iny
LoadStageEntryK_at5:
    rts

; @disc load scene 5 0 49 51
; @disc bytes StageEntryDataL 6B:9E88 28
; @disc bytes LoadStageEntryLXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9E84), each the native address of its record in StageEntryDataL:
StageEntryRecordsL:
    .addr StageEntryDataL, StageEntryDataL+$E

; @original LoadStageEntryL 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsL, the words at 6B:9E84) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (0C9E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryL:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsL,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryL_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryL_at1
LoadStageEntryL_at0:
    lda (<zTemp00),y
    bne LoadStageEntryL_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryL_at3
LoadStageEntryL_at2:
    iny
    sta OBJ_X
LoadStageEntryL_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryL_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryL_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryL_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryLXLoAdds,x
    sta OBJ_X
LoadStageEntryL_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryL_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryL_at5
LoadStageEntryL_at4:
    iny
LoadStageEntryL_at5:
    rts

; @disc load stage 8 0
; @disc bytes StageEntryDataM 6B:9D6D 308
; @disc bytes LoadStageEntryMXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9D41), each the native address of its record in StageEntryDataM:
StageEntryRecordsM:
    .addr StageEntryDataM, StageEntryDataM+$E, StageEntryDataM+$1C, StageEntryDataM+$2A, StageEntryDataM+$38, StageEntryDataM+$46, StageEntryDataM+$54, StageEntryDataM+$62
    .addr StageEntryDataM+$70, StageEntryDataM+$7E, StageEntryDataM+$8C, StageEntryDataM+$9A, StageEntryDataM+$A8, StageEntryDataM+$B6, StageEntryDataM+$C4, StageEntryDataM+$D2
    .addr StageEntryDataM+$E0, StageEntryDataM+$EE, StageEntryDataM+$FC, StageEntryDataM+$10A, StageEntryDataM+$118, StageEntryDataM+$126

; @original LoadStageEntryM 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsM, the words at 6B:9D41) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (0D4E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryM:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsM,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryM_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryM_at1
LoadStageEntryM_at0:
    lda (<zTemp00),y
    bne LoadStageEntryM_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryM_at3
LoadStageEntryM_at2:
    iny
    sta OBJ_X
LoadStageEntryM_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryM_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryM_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryM_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryMXLoAdds,x
    sta OBJ_X
LoadStageEntryM_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryM_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryM_at5
LoadStageEntryM_at4:
    iny
LoadStageEntryM_at5:
    rts

; @disc load scene 5 0 55 57
; @disc bytes StageEntryDataN 6B:9EB7 28
; @disc bytes LoadStageEntryNXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9EB3), each the native address of its record in StageEntryDataN:
StageEntryRecordsN:
    .addr StageEntryDataN, StageEntryDataN+$E

; @original LoadStageEntryN 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsN, the words at 6B:9EB3) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (0DFE:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryN:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsN,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryN_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryN_at1
LoadStageEntryN_at0:
    lda (<zTemp00),y
    bne LoadStageEntryN_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryN_at3
LoadStageEntryN_at2:
    iny
    sta OBJ_X
LoadStageEntryN_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryN_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryN_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryN_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryNXLoAdds,x
    sta OBJ_X
LoadStageEntryN_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryN_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryN_at5
LoadStageEntryN_at4:
    iny
LoadStageEntryN_at5:
    rts

; @disc load stage 9 0
; @disc bytes StageEntryDataO 6B:9E8E 168
; @disc bytes LoadStageEntryOXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9E76), each the native address of its record in StageEntryDataO:
StageEntryRecordsO:
    .addr StageEntryDataO, StageEntryDataO+$E, StageEntryDataO+$1C, StageEntryDataO+$2A, StageEntryDataO+$38, StageEntryDataO+$46, StageEntryDataO+$54, StageEntryDataO+$62
    .addr StageEntryDataO+$70, StageEntryDataO+$7E, StageEntryDataO+$8C, StageEntryDataO+$9A

; @original LoadStageEntryO 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsO, the words at 6B:9E76) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (0EAE:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryO:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsO,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryO_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryO_at1
LoadStageEntryO_at0:
    lda (<zTemp00),y
    bne LoadStageEntryO_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryO_at3
LoadStageEntryO_at2:
    iny
    sta OBJ_X
LoadStageEntryO_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryO_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryO_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryO_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryOXLoAdds,x
    sta OBJ_X
LoadStageEntryO_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryO_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryO_at5
LoadStageEntryO_at4:
    iny
LoadStageEntryO_at5:
    rts

; @disc load scene 5 0 61 63
; @disc bytes StageEntryDataP 6B:9F2B 28
; @disc bytes LoadStageEntryPXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9F27), each the native address of its record in StageEntryDataP:
StageEntryRecordsP:
    .addr StageEntryDataP, StageEntryDataP+$E

; @original LoadStageEntryP 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsP, the words at 6B:9F27) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (0F5E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryP:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsP,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryP_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryP_at1
LoadStageEntryP_at0:
    lda (<zTemp00),y
    bne LoadStageEntryP_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryP_at3
LoadStageEntryP_at2:
    iny
    sta OBJ_X
LoadStageEntryP_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryP_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryP_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryP_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryPXLoAdds,x
    sta OBJ_X
LoadStageEntryP_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryP_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryP_at5
LoadStageEntryP_at4:
    iny
LoadStageEntryP_at5:
    rts

; @disc load stage 10 0
; @disc bytes StageEntryDataQ 6B:9CD4 182
; @disc bytes LoadStageEntryQXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9CBA), each the native address of its record in StageEntryDataQ:
StageEntryRecordsQ:
    .addr StageEntryDataQ, StageEntryDataQ+$E, StageEntryDataQ+$1C, StageEntryDataQ+$2A, StageEntryDataQ+$38, StageEntryDataQ+$46, StageEntryDataQ+$54, StageEntryDataQ+$62
    .addr StageEntryDataQ+$70, StageEntryDataQ+$7E, StageEntryDataQ+$8C, StageEntryDataQ+$9A, StageEntryDataQ+$A8

; @original LoadStageEntryQ 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsQ, the words at 6B:9CBA) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (100E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryQ:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsQ,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryQ_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryQ_at1
LoadStageEntryQ_at0:
    lda (<zTemp00),y
    bne LoadStageEntryQ_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryQ_at3
LoadStageEntryQ_at2:
    iny
    sta OBJ_X
LoadStageEntryQ_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryQ_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryQ_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryQ_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryQXLoAdds,x
    sta OBJ_X
LoadStageEntryQ_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryQ_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryQ_at5
LoadStageEntryQ_at4:
    iny
LoadStageEntryQ_at5:
    rts

; @disc load scene 5 0 67 69
; @disc bytes StageEntryDataR 6B:9F20 42
; @disc bytes LoadStageEntryRXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9F1A), each the native address of its record in StageEntryDataR:
StageEntryRecordsR:
    .addr StageEntryDataR, StageEntryDataR+$E, StageEntryDataR+$1C

; @original LoadStageEntryR 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsR, the words at 6B:9F1A) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (10BE:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryR:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsR,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryR_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryR_at1
LoadStageEntryR_at0:
    lda (<zTemp00),y
    bne LoadStageEntryR_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryR_at3
LoadStageEntryR_at2:
    iny
    sta OBJ_X
LoadStageEntryR_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryR_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryR_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryR_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryRXLoAdds,x
    sta OBJ_X
LoadStageEntryR_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryR_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryR_at5
LoadStageEntryR_at4:
    iny
LoadStageEntryR_at5:
    rts

; @disc load stage 11 0
; @disc bytes StageEntryDataS 6B:9CE4 112
; @disc bytes LoadStageEntrySXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9CD4), each the native address of its record in StageEntryDataS:
StageEntryRecordsS:
    .addr StageEntryDataS, StageEntryDataS+$E, StageEntryDataS+$1C, StageEntryDataS+$2A, StageEntryDataS+$38, StageEntryDataS+$46, StageEntryDataS+$54, StageEntryDataS+$62

; @original LoadStageEntryS 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsS, the words at 6B:9CD4) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (116E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryS:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsS,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryS_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryS_at1
LoadStageEntryS_at0:
    lda (<zTemp00),y
    bne LoadStageEntryS_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryS_at3
LoadStageEntryS_at2:
    iny
    sta OBJ_X
LoadStageEntryS_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryS_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryS_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryS_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntrySXLoAdds,x
    sta OBJ_X
LoadStageEntryS_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryS_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryS_at5
LoadStageEntryS_at4:
    iny
LoadStageEntryS_at5:
    rts

; @disc load stage 12 0
; @disc bytes StageEntryDataT 6B:9F62 28
; @disc bytes LoadStageEntryTXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9F5E), each the native address of its record in StageEntryDataT:
StageEntryRecordsT:
    .addr StageEntryDataT, StageEntryDataT+$E

; @original LoadStageEntryT 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsT, the words at 6B:9F5E) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (12CE:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryT:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsT,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryT_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryT_at1
LoadStageEntryT_at0:
    lda (<zTemp00),y
    bne LoadStageEntryT_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryT_at3
LoadStageEntryT_at2:
    iny
    sta OBJ_X
LoadStageEntryT_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryT_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryT_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryT_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryTXLoAdds,x
    sta OBJ_X
LoadStageEntryT_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryT_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryT_at5
LoadStageEntryT_at4:
    iny
LoadStageEntryT_at5:
    rts

; @disc load stage 14 0
; @disc bytes StageEntryDataU 6B:9D0E 280
; @disc bytes LoadStageEntryUXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9CE6), each the native address of its record in StageEntryDataU:
StageEntryRecordsU:
    .addr StageEntryDataU, StageEntryDataU+$E, StageEntryDataU+$1C, StageEntryDataU+$2A, StageEntryDataU+$38, StageEntryDataU+$46, StageEntryDataU+$54, StageEntryDataU+$62
    .addr StageEntryDataU+$70, StageEntryDataU+$7E, StageEntryDataU+$8C, StageEntryDataU+$9A, StageEntryDataU+$A8, StageEntryDataU+$B6, StageEntryDataU+$C4, StageEntryDataU+$D2
    .addr StageEntryDataU+$E0, StageEntryDataU+$EE, StageEntryDataU+$FC, StageEntryDataU+$10A

; @original LoadStageEntryU 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsU, the words at 6B:9CE6) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (160E:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryU:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsU,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryU_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryU_at1
LoadStageEntryU_at0:
    lda (<zTemp00),y
    bne LoadStageEntryU_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryU_at3
LoadStageEntryU_at2:
    iny
    sta OBJ_X
LoadStageEntryU_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryU_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryU_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryU_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryUXLoAdds,x
    sta OBJ_X
LoadStageEntryU_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryU_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryU_at5
LoadStageEntryU_at4:
    iny
LoadStageEntryU_at5:
    rts

; @disc load scene 5 0 82 84
; @disc bytes StageEntryDataV 6B:9F51 28
; @disc bytes LoadStageEntryVXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9F4D), each the native address of its record in StageEntryDataV:
StageEntryRecordsV:
    .addr StageEntryDataV, StageEntryDataV+$E

; @original LoadStageEntryV 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsV, the words at 6B:9F4D) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (16BE:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryV:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsV,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryV_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryV_at1
LoadStageEntryV_at0:
    lda (<zTemp00),y
    bne LoadStageEntryV_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryV_at3
LoadStageEntryV_at2:
    iny
    sta OBJ_X
LoadStageEntryV_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryV_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryV_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryV_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryVXLoAdds,x
    sta OBJ_X
LoadStageEntryV_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryV_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryV_at5
LoadStageEntryV_at4:
    iny
LoadStageEntryV_at5:
    rts

; @disc load stage 16 0
; @disc bytes StageEntryDataW 6B:9ECF 98
; @disc bytes LoadStageEntryWXLoAdds 6B:8A32 4
; The section records' pointers (the words at 6B:9EC1), each the native address of its record in StageEntryDataW:
StageEntryRecordsW:
    .addr StageEntryDataW, StageEntryDataW+$E, StageEntryDataW+$1C, StageEntryDataW+$2A, StageEntryDataW+$38, StageEntryDataW+$46, StageEntryDataW+$54

; @original LoadStageEntryW 6B:8952
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and limits,
; the player's start position and the raster effect.
; HOW (16-bit): the record pointer is one word load/store into zTemp00-01, the player\'s OBJ_Y one zero-extended word store; no flag read after either differs.
; The scroll high bytes (record byte 0/1 and 1 into the +1 bytes of ScrollX/ScrollY), OBJ_X (low byte alone, high cleared) and the
; bias add into OBJ_X low are byte data: each half comes from its own record byte, none from a word.
; HOW: The record is a pointer from this stage program's table (StageEntryRecordsW, the words at 6B:9EC1) by zField83; its
; bytes go to the scroll state, the limits and the player's slot in the order the record keeps them. The scroll words are the
; port's ScrollX/ScrollY (the original's Lo and Hi arrays as one word each, the Hi byte at +1). The record's own table and adds table
; are this copy's (18CE:152).
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers zTemp00-01.
LoadStageEntryW:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecordsW,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
    lda (<zTemp00),y
    iny
    sta ScrollXHiScreen
    sta ScrollXHiScreen+1
    sta ScrollXHiScreen+2
    sta ScrollXHiScreen+3
    sta ScrollXHiScreen+4
    sta ScrollXHiScreen+5
    sta ScrollXHiScreen+6
    sta ScrollXHiScreen+7
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
    sta ScrollX+9
    sta ScrollX+11
    sta ScrollX+13
    sta ScrollX+15
    lda (<zTemp00),y
    iny
    sta ScrollYHiScreen
    and #$01
    sta ScrollY+1
    lda (<zTemp00),y
    iny
    sta ScrollX
    lda (<zTemp00),y
    iny
    sta ScrollY
    lda (<zTemp00),y
    iny
    sta CameraMode
    lda (<zTemp00),y
    iny
    sta ScrollColumnBlocks
    lda (<zTemp00),y
    iny
    sta ScrollXMinHi
    lda (<zTemp00),y
    iny
    sta ScrollXMaxHi
    lda (<zTemp00),y
    iny
    sta ScrollYMinHi
    lda (<zTemp00),y
    iny
    sta ScrollYMax+1
    BBR_KEEP 1, <zField8E, LoadStageEntryW_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntryW_at1
LoadStageEntryW_at0:
    lda (<zTemp00),y
    bne LoadStageEntryW_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntryW_at3
LoadStageEntryW_at2:
    iny
    sta OBJ_X
LoadStageEntryW_at3:
    lda (<zTemp00),y
    iny
    rep #$20
.a16
    and #$00FF
    sta OBJ_Y
    sep #$20
.a8
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntryW_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntryW_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntryW_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryWXLoAdds,x
    sta OBJ_X
LoadStageEntryW_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntryW_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntryW_at5
LoadStageEntryW_at4:
    iny
LoadStageEntryW_at5:
    rts

