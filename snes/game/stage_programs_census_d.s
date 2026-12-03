; asm/rondo/system/stage_programs_census.s converted for the SA-1: the 1A2D, 1B8D, 1CED, 14DD and 1531 programs. These programs are loaded by no scene (codemap.unloaded_programs),
; so nothing reaches them yet; they are converted with the rest of the listing. The tables each routine reads are the disc's bytes of the
; program's own four sectors, written here as data (the build's @disc cannot read sectors no scene loads), their pointers made native.
; Conventions: snes/game/CONVENTIONS.md; snes/game/player_input.s head; snes/game/huc.inc; snes/game/slot.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StageClearedWalkOn14DD, StageBossWalkOut14DD, StageNextRouteStage14DD, StageLoadRowMap14DD
.export StageRouteSetUpA14DD, StageRouteSetUpB14DD, StageResetScroll14DD, StageLoadScreen14DD
.export StageLevelStart14DD, StageUnpackList14DD, StageProbePoints14DD, StageProbeAgain14DD
.export ClearEffectSlot1531, EffectRestoreColours1531, StageStart1A2D, ResetStageVariables1A2D
.export StageSectionNext1A2D, ExpandStageVramRuns1A2E, StartStageLists1A2E, ExpandStageLists1A2F
.export TerrainLookup1A2F, TerrainLookupAlt1A2F, StageStart1B8D, ResetStageVariables1B8D
.export StageSectionNext1B8D, ExpandStageVramRuns1B8E, StartStageLists1B8E, ExpandStageLists1B8F
.export TerrainLookup1B8F, TerrainLookupAlt1B8F, StageStart1CED, ResetStageVariables1CED
.export StageSectionNext1CED, ExpandStageVramRuns1CEE, StartStageLists1CEE, ExpandStageLists1CEF
.export TerrainLookup1CEF, TerrainLookupAlt1CEF

.segment "CODE"
.a8
.i8

; The merged word arrays (WORDS.txt) reached by a slot or layer index in X (W_) or in Y (WY_): the byte `arr`+`off` of the
; element, off 2 * the original's byte offset + 0 (the low byte) or 1 (the high byte). Y (X for WY_) is borrowed through
; slot.inc and given back; A and the flags are exactly what the original's instruction leaves (loads: N and Z from the
; byte; stores: A and every flag kept; arithmetic: C, V, N, Z of the operation).
.macro W_LDA arr, off
    SLOT2F
    lda arr+off,y
    YKEEP
.endmacro
.macro W_STA arr, off
    php
    xba
    SLOT2F
    xba
    sta arr+off,y
    YKEEP
    plp
.endmacro
.macro W_STZ arr, off
    php
    xba
    SLOT2X
    stz arr+off,x
    XKEEP
    xba
    plp
.endmacro
.macro W_OP op_, arr, off
    xba
    SLOT2F
    xba
    op_ arr+off,y
    YKEEP
.endmacro
.macro W_ADC arr, off
    W_OP adc, arr, off
.endmacro
.macro W_SBC arr, off
    W_OP sbc, arr, off
.endmacro
.macro W_CMP arr, off
    W_OP cmp, arr, off
.endmacro
.macro W_AND arr, off
    W_OP and, arr, off
.endmacro
.macro W_ORA arr, off
    W_OP ora, arr, off
.endmacro
.macro W_EOR arr, off
    W_OP eor, arr, off
.endmacro
; Y the slot (layer) index: the same through X.
.macro SLOTY2F
    phx
    php
    tya
    asl a
    tax
    plp
.endmacro
.macro WY_LDA arr, off
    SLOTY2F
    lda arr+off,x
    XKEEP
.endmacro
.macro WY_STA arr, off
    php
    xba
    SLOTY2F
    xba
    sta arr+off,x
    XKEEP
    plp
.endmacro
.macro WY_STZ arr, off
    php
    xba
    SLOTY2F
    stz arr+off,x
    XKEEP
    xba
    plp
.endmacro
.macro WY_OP op_, arr, off
    xba
    SLOTY2F
    xba
    op_ arr+off,x
    XKEEP
.endmacro
.macro WY_ADC arr, off
    WY_OP adc, arr, off
.endmacro
.macro WY_SBC arr, off
    WY_OP sbc, arr, off
.endmacro
.macro WY_CMP arr, off
    WY_OP cmp, arr, off
.endmacro
.macro WY_AND arr, off
    WY_OP and, arr, off
.endmacro
.macro WY_ORA arr, off
    WY_OP ora, arr, off
.endmacro
.macro WY_EOR arr, off
    WY_OP eor, arr, off
.endmacro

; The original's block move from KernelZeros (TAI): `len` bytes from `dest` cleared; A, X, Y and every flag kept.
.macro ZERO_BLOCK dest, len
.local zl
    php
    phx
    rep #$10
    .i16
    ldx #.loword(len-1)
zl: stz dest,x
    dex
    bpl zl
    sep #$10
    .i8
    plx
    plp
.endmacro

.macro ZERO_BLOCK_F dest, len
.local zl
    php
    pha
    phx
    rep #$10
    .i16
    lda #$00
    ldx #.loword(len-1)
zl: sta f:dest,x
    dex
    bpl zl
    sep #$10
    .i8
    plx
    pla
    plp
.endmacro

; @original StageClearedWalkOn14DD 6B:8511
; WHAT IT DOES: StageClearedWalkOn3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageClearedWalkOn3CD's code with this build's table addresses.
; Entry: as StageClearedWalkOn3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageClearedWalkOn14DD:
.a8
.i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda StageWalkScrollSteps3CD,y
    sta ScrollStepX+1
    stz ScrollStepX
    lda OBJ_X+17
    clc
    adc StageWalkXSteps3CD,y
    sta OBJ_X+17
    CALL StageFrameA08D3CD
    CALL StageOverlayFrame3CD
    lda ScrollX
    beq StageClearedWalkOn14DD_at0
    rts
StageClearedWalkOn14DD_at0:
    lda <zField8C
    cmp #$07
    bcs StageClearedWalkOn14DD_at1
    inc <zField82
    lda <zField82
    tay
    lda StageNextByRoute14DD,y
    sta <zField83
    sta <zField86
    bra StageClearedWalkOn14DD_at2
StageClearedWalkOn14DD_at1:
    inc <zField83
    SMB_KEEP 4, <zField8E
    lda #$FF
    CALL VecSoundCommand
StageClearedWalkOn14DD_at2:
    SMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$07
    bcs StageClearedWalkOn14DD_at3
    jsr StageRouteSetUpA14DD
    jsr StageRouteSetUpB14DD
StageClearedWalkOn14DD_at3:
    jsr StageLoadRowMap14DD
    ZERO_BLOCK ScrollXFrac, $0030
    ZERO_BLOCK ScrollColumnBlocks, $0088
    lda <zField8E
    pha
    jsr StageLoadScreen14DD
    pla
    sta <zField8E
    lda CameraMode
    cmp #$0D
    bne StageClearedWalkOn14DD_at4
    CALL MapOverlayBank7At8044
    CALL StageOverlayWindow_74E
    jsr StageLoadScreen14DD
StageClearedWalkOn14DD_at4:
    RMB_KEEP 1, <zField8E
    lda <zField8C
    cmp #$09
    bcs StageClearedWalkOn14DD_at6
    cmp #$07
    bcs StageClearedWalkOn14DD_at5
StageClearedWalkOn14DD_at6:
    jsr StageLevelStart14DD
StageClearedWalkOn14DD_at5:
    stz <zField8C
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    rts

; @original StageBossWalkOut14DD 6B:85FD
; WHAT IT DOES: StageBossWalkOut3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageBossWalkOut3CD's code with this build's table addresses.
; Entry: as StageBossWalkOut3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageBossWalkOut14DD:
.a8
.i8
    lda #$B8
    sta OBJ_WORK_B+16
    CALL StageFrameA0003CD
    CALL VecPlayerAndCameraFrame
    CALL PlayerProgramObjects
    CALL StageFrameA08D3CD
    CALL StageOverlayFrame3CD
    lda OBJ_X+17
    cmp #$F0
    beq StageNextRouteStage14DD
    rts

; @original StageNextRouteStage14DD 6B:8619
; WHAT IT DOES: StageNextRouteStage3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageNextRouteStage3CD's code with this build's table addresses.
; Entry: as StageNextRouteStage3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageNextRouteStage14DD:
.a8
.i8
    lda #$02
    sta <zDisplayDelay
    stz OBJ_WORK_B+16
    stz StageDoorHeld
    stz OBJ_WORK_C
    inc <zField82
    lda <zField82
    tay
    lda StageNextByRoute14DD,y
    sta <zField83
    CLA_KEEP
    sta <zClearKind
    stz OBJ_SPRITE_SET+72
    rts

; @original StageLoadRowMap14DD 6B:881E
; WHAT IT DOES: StageLoadRowMap3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageLoadRowMap3CD's code with this build's table addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: as StageLoadRowMap3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageLoadRowMap14DD:
.a8
.i8
    ZERO_BLOCK OBJ_HITBOX_DY+32, $00FF
    lda <zField82
    asl a
    tay
    rep #$20
.a16
    lda StageRowMapPointers14DD,y
    sta <zTemp00
    sep #$20
.a8
    CLY_KEEP
StageLoadRowMap14DD_at1:
    lda (<zTemp00),y
    tax
    iny
StageLoadRowMap14DD_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne StageLoadRowMap14DD_at0
    rts
StageLoadRowMap14DD_at0:
    asl a
    rol <zTemp02
    lsr a
    sta OBJ_HITBOX_DY+32,x
    inx
    BBS_KEEP 0, <zTemp02, StageLoadRowMap14DD_at1
    bra StageLoadRowMap14DD_at2

; @original StageRouteSetUpA14DD 6B:884D
; WHAT IT DOES: StageRouteSetUpA3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageRouteSetUpA3CD's code with this build's table addresses.
; Entry: as StageRouteSetUpA3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageRouteSetUpA14DD:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageRouteSounds14DD,x
    CALL VecStartListChannel0Kind2
    jmp StageUnpackList14DD

; @original StageRouteSetUpB14DD 6B:885B
; WHAT IT DOES: StageRouteSetUpB3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageRouteSetUpB3CD's code with this build's table addresses.
; Entry: as StageRouteSetUpB3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageRouteSetUpB14DD:
.a8
.i8
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageRouteScripts14DD,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original StageResetScroll14DD 6B:8878
; WHAT IT DOES: StageResetScroll3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageResetScroll3CD's code with this build's table addresses.
; Entry: as StageResetScroll3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageResetScroll14DD:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    ZERO_BLOCK ScrollXFrac, $0030
    ZERO_BLOCK ScrollColumnBlocks, $0088
    stz OBJ_VY+160
    lda <zField8E
    pha
    jsr StageLoadScreen14DD
    pla
    sta <zField8E
    CALL MapOverlayBank7At8044
    CALL StageOverlayWindow_74E
    ldy <zRasterEffect
    lda EffectSecondSetUp3CD,y
    beq StageResetScroll14DD_at0
    ZERO_BLOCK ScrollXFrac, $0030
    ZERO_BLOCK ScrollColumnBlocks, $0088
    lda <zField8E
    pha
    jsr StageLoadScreen14DD
    pla
    sta <zField8E
    CALL StageOverlayWindow_79D
StageResetScroll14DD_at0:
    ZERO_BLOCK ScrollXFrac, $0030
    ZERO_BLOCK ScrollColumnBlocks, $0088

; @original StageLoadScreen14DD 6B:88D2
; WHAT IT DOES: StageLoadScreen3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageLoadScreen3CD's code with this build's table addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: as StageLoadScreen3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageLoadScreen14DD:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageScreenPointers14DD,y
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
    and #$01
    sta ScrollX+1
    sta ScrollX+3
    sta ScrollX+5
    sta ScrollX+7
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
    BBR_KEEP 1, <zField8E, StageLoadScreen14DD_at5
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra StageLoadScreen14DD_at0
StageLoadScreen14DD_at5:
    lda (<zTemp00),y
    bne StageLoadScreen14DD_at1
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra StageLoadScreen14DD_at2
StageLoadScreen14DD_at1:
    iny
    sta OBJ_X+17
StageLoadScreen14DD_at2:
    lda (<zTemp00),y
    iny
    sta OBJ_X_FRAC+48
    stz OBJ_X+128
    stz OBJ_SPRITE_ATTR+24
    lda <zCharacter
    beq StageLoadScreen14DD_at0
    lda OBJ_SUBSTATE+24
    cmp #$05
    bcc StageLoadScreen14DD_at0
    sec
    sbc #$05
    cmp #$04
    bcs StageLoadScreen14DD_at0
    tax
    lda OBJ_X+17
    clc
    adc StageScreenXAdds3CD,x
    sta OBJ_X+17
StageLoadScreen14DD_at0:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi StageLoadScreen14DD_at3
    iny
    sta OBJ_FRAME+56
    bra StageLoadScreen14DD_at4
StageLoadScreen14DD_at3:
    iny
StageLoadScreen14DD_at4:
    rts

; @original StageLevelStart14DD 6B:89B2
; WHAT IT DOES: StageLevelStart3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageLevelStart3CD's code with this build's table addresses. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageLevelRecords14DD, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: as StageLevelStart3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageLevelStart14DD:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7At8044
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageLevelRecords14DD,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageLevelRecords14DD+2,y
    sta LevelAxis
    lda StageLevelRecords14DD+3,y
    beq StageLevelStart14DD_at0
    phy
    CLY_KEEP
StageLevelStart14DD_at1:
    lda #$00
    sta EventFlags,y
    iny
    cpy #$20
    bcc StageLevelStart14DD_at1
    ply
StageLevelStart14DD_at0:
    CALL VecStreamFullWalk
    CALL StageOverlayFrame3CD
    rts

; @original StageUnpackList14DD 6B:9035
; WHAT IT DOES: StageUnpackList3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageUnpackList3CD's code with this build's table addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: as StageUnpackList3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageUnpackList14DD:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$02FF
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    rep #$20
.a16
    lda StageListPointers14DD,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original StageProbePoints14DD 6B:968D
; WHAT IT DOES: StageProbePoints3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageProbePoints3CD's code with this build's table addresses. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: as StageProbePoints3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageProbePoints14DD:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda StageProbeLists14DD,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
StageProbePoints14DD_at0:
    lda (<zTemp0C),y
    clc
    W_ADC OBJ_X, 17
    sta <zTemp00
    iny
    lda (<zTemp0C),y
    adc OBJ_SPRITE_ATTR+24,x
    sta <zTemp01
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_X_FRAC+48,x
    sta <zTemp02
    iny
    lda (<zTemp0C),y
    W_ADC OBJ_X, 128
    sta <zTemp03
    iny
    phy
    CALL ProbeTile3CD
    ldy <zTemp0A
    sta TileHit+3,y
    lda <zTemp00
    sta TileDepthX+3,y
    lda <zTemp02
    sta TileDepthY+3,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    bne StageProbePoints14DD_at0
    rts

; @original StageProbeAgain14DD 6B:96DB
; WHAT IT DOES: StageProbeAgain3CD's code in the copy of its program at 14DD (and 15BD, 177D), which reads its own tables.
; HOW: StageProbeAgain3CD's code with this build's table addresses. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: as StageProbeAgain3CD.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageProbeAgain14DD:
.a8
.i8
    pha
    jsr StageProbePoints14DD
    pla
    asl a
    tay
    rep #$20
.a16
    lda StageProbeLists14DD,y
    sta <zTemp0C
    sep #$20
.a8
    xba
    CLY_KEEP
    sty <zTemp0A
StageProbeAgain14DD_at2:
    phy
    ldy <zTemp0A
    lda TileHit+3,y
    ply
    and #$81
    bmi StageProbeAgain14DD_at0
    beq StageProbeAgain14DD_at0
    lda (<zTemp0C),y
    clc
    W_ADC OBJ_X, 17
    sta <zTemp00
    iny
    lda (<zTemp0C),y
    adc OBJ_SPRITE_ATTR+24,x
    sta <zTemp01
    iny
    lda (<zTemp0C),y
    clc
    adc OBJ_X_FRAC+48,x
    sta <zTemp02
    iny
    lda (<zTemp0C),y
    W_ADC OBJ_X, 128
    sta <zTemp03
    iny
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL ProbeTile3CD
    ldy <zTemp0A
    and #$01
    beq StageProbeAgain14DD_at1
    ldy <zTemp0A
    lda TileHit+3,y
    and #$7E
    sta TileHit+3,y
StageProbeAgain14DD_at1:
    ply
StageProbeAgain14DD_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp StageProbeAgain14DD_at2
:
    rts
StageProbeAgain14DD_at0:
    iny
    iny
    iny
    iny
    bra StageProbeAgain14DD_at3

; @original ClearEffectSlot1531 6B:82FC
; WHAT IT DOES: Empties a palette effect slot of the list program at sector 1531: its eight fields, 8 bytes apart from $3C00.
; HOW: Eight STZ of the slot's columns, the kind first. This build has 8 slots where the later ones have 12.
; Entry: X the slot. Exit: A, X, Y and the flags kept.
; Nothing the game does loads sector 1531, and nothing is known to reach this routine.
ClearEffectSlot1531:
.a8
.i8
    stz ScriptSlotKind,x
    stz ScriptSlotKind+8,x
    stz ScriptSlotKind+16,x
    stz ScriptSlotKind+24,x
    stz ScriptSlotKind+32,x
    stz ScriptSlotKind+40,x
    stz ScriptSlotKind+48,x
    stz ScriptSlotKind+56,x
    rts

; @original EffectRestoreColours1531 6B:855C
; WHAT IT DOES: Ends a palette effect of the list program at sector 1531: clears zFadeActive, sends the program's 256 background and 128 sprite colours to the VCE, and empties the slot.
; HOW: Two TIA, from $8632 to colour 0 and from $8832 to colour $180, then a jump to ClearEffectSlot1531.
; Entry: X the slot; Y pushed by the block moves. Exit: A $80, N set, Z clear. X, Y, C, V kept.
; Nothing the game does loads sector 1531, and nothing is known to reach this routine.
EffectRestoreColours1531:
.a8
.i8
    stz <zFadeActive
    CALL ColourRestoreBackground ; the original: two TIA of the program's 256 background and 128 sprite colours, the ones its flash saved (bg_pal)
    CALL ColourRestoreSprites
    JUMP ClearEffectSlot1531

; @original StageStart1A2D 6B:802D
; WHAT IT DOES: StageStart026D's code in the program at 1A2D: its section order table at $9CBD, its rows 3 and 4 spawner at $8F5A.
; HOW: StageStartOrderAt (the body of 026D:02D) with those two. The music and plain ends after it are the bytes of StageStartMusic026D and StageStartPlain026D at the same addresses, which serve here.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStart1A2D:
.a8
.i8
    CALL VecResetGameState
    jsr StartStageLists1A2E
    jsr ExpandStageVramRuns1A2E
    CALL InitStage1A2E
    CALL MapOverlayBanks5And6
    CALL PlayerProgramStart
    CALL SpawnStageObjectsRows011A2E
    CALL SpawnStageObjectsRows34026E
    CALL SetUpStageObjects1A2E
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda SectionOrder1A2D,y
    sta <zField86
    jsr ResetStageVariables1A2D
    BBS_KEEP 0, <zField8E, :+
    JUMP StageStartPlain026D
:
    lda <zStage
    bpl :+
    JUMP StageStartMusic026D
:
    cmp #$0C
    bne :+
    JUMP StageStartMusic026D
:
    JUMP VecCdPlayAgain

; @original ResetStageVariables1A2D 6B:80B4
; WHAT IT DOES: While the game runs, clears the random bytes, zWaveCounter, zFrameTick and $207C-$207D, and points $207E at $DCA3.
; HOW: reset_stage_variables (player_stage_start.c), the body of 024D:0CB, with this program's pointer. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $DC and N set. X, Y, C, V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ResetStageVariables1A2D:
.a8
.i8
    lda <zGameRunning
    beq ResetStageVariables1A2D_at0
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad1A2D
    sta zScriptPtrBank
    rep #$20
.a16
    lda #.loword(DemoPad1A2D)
    sta <zScriptPtr
    sep #$20
.a8
    xba
ResetStageVariables1A2D_at0:
    rts

; @original StageSectionNext1A2D 6B:8634
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from this program's section order by it.
; HOW: As StageSectionNext (024D:66A), with this program's table.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSectionNext1A2D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda SectionOrder1A2D,y
    sta <zField83
    rts

; @original ExpandStageVramRuns1A2E 6B:883D
; WHAT IT DOES: Clears the stage's VRAM copy buffer and fills the runs of the current section's list, from this program's table of lists at $9CCD.
; HOW: expand_vram_runs (stage_vram_runs.c), the body of 024E:082, with this program's table. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageVramRuns1A2E:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    rep #$20
.a16
    lda StageVramRunTable1A2E,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
ExpandStageVramRuns1A2E_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns1A2E_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns1A2E_at0
    rts
ExpandStageVramRuns1A2E_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns1A2E_at1
    bra ExpandStageVramRuns1A2E_at2

; @original StartStageLists1A2E 6B:886C
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists, and the section's script for the character in script slot 7.
; HOW: As StartStageLists (024E:0B1), with this program's tables, ExpandStageLists1A2F, script slot 7 (the loaded routine: 6) and its return addresses.
; Entry: nothing. Exit: as StartScriptSlotKind1, X 7; C and V from the script index's add. Y as the list expansion left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StartStageLists1A2E:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListNumbers1A2E,x
    CALL VecStartListChannel0Kind2
    jsr ExpandStageLists1A2F
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptNumbers1A2E,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original ExpandStageLists1A2F 6B:9235
; WHAT IT DOES: Builds the stage's list buffer ($7D00, $300 bytes) from the current section's record, from this program's table of records at $9CC5.
; HOW: expand_stage_lists (stage_lists.c), the body of 024F:277, with this program's table. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place; Y the last index used; X 0 if a run was stored, else kept. Clobbers zTemp00-04.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageLists1A2F:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    rep #$20
.a16
    lda StageListTable1A2F,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original TerrainLookup1A2F 6B:95CD
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object (as TerrainLookupB, 024F:5AB), from
; this program's probe table at $BCDF.
; HOW: TerrainLookupB's code with this program's table, reading with the read at $96A1. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ProbeTable1A2F, zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A probe, X object. Exit: as TerrainLookupB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookup1A2F:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable1A2F,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookup1A2F_at1:
    iny
    lda (<zTemp0C),y            ; the X offset's high byte: $80 marks no offset
    dey
    cmp #$80
    beq TerrainLookup1A2F_at0
    phx
    txa
    asl a
    tax                         ; X the slot doubled for the words
    rep #$20
.a16
    lda (<zTemp0C),y            ; the X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00                ; the probe's X word
    iny
    iny
    lda (<zTemp0C),y            ; the Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02                ; the probe's Y word
    sep #$20
.a8
    plx
    iny
    iny
    phy
    CALL TerrainTileRead026F
TerrainLookup1A2F_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookup1A2F_at1
:
    rts
TerrainLookup1A2F_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    CLA_KEEP
    bra TerrainLookup1A2F_at2

; @original TerrainLookupAlt1A2F 6B:962D
; WHAT IT DOES: TerrainLookup1A2F, then a second look at each column that found floor (as TerrainLookupAltB, 024F:60B).
; HOW: TerrainLookupAltB's code with this program's table. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last). Also 16-bit: ProbeTable1A2F, zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry and exit: as TerrainLookup1A2F.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookupAlt1A2F:
.a8
.i8
    pha
    jsr TerrainLookup1A2F
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable1A2F,y
    sta <zTemp0C
    sep #$20
.a8
    xba
    CLY_KEEP
    sty <zTemp0A
TerrainLookupAlt1A2F_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bpl :+
    jmp TerrainLookupAlt1A2F_at0
:
    bne :+
    jmp TerrainLookupAlt1A2F_at0
:
    phx
    txa
    asl a
    tax                         ; X the slot doubled for the words
    rep #$20
.a16
    lda (<zTemp0C),y            ; the X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00                ; the probe's X word
    iny
    iny
    lda (<zTemp0C),y            ; the Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02                ; the probe's Y word
    sep #$20
.a8
    plx
    iny
    iny
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL TerrainTileRead026F
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAlt1A2F_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAlt1A2F_at1:
    ply
TerrainLookupAlt1A2F_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookupAlt1A2F_at2
:
    rts
TerrainLookupAlt1A2F_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAlt1A2F_at3

; @original StageStart1B8D 6B:802D
; WHAT IT DOES: StageStart026D's code in the program at 1B8D: its section order table at $9D09, its rows 3 and 4 spawner at $8F5A.
; HOW: StageStartOrderAt (the body of 026D:02D) with those two. The music and plain ends after it are the bytes of StageStartMusic026D and StageStartPlain026D at the same addresses, which serve here.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStart1B8D:
.a8
.i8
    CALL VecResetGameState
    jsr StartStageLists1B8E
    jsr ExpandStageVramRuns1B8E
    CALL InitStage1B8E
    CALL MapOverlayBanks5And6
    CALL PlayerProgramStart
    CALL SpawnStageObjectsRows011B8E
    CALL SpawnStageObjectsRows34026E
    CALL SetUpStageObjects1B8E
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda SectionOrder1B8D,y
    sta <zField86
    jsr ResetStageVariables1B8D
    BBS_KEEP 0, <zField8E, :+
    JUMP StageStartPlain026D
:
    lda <zStage
    bpl :+
    JUMP StageStartMusic026D
:
    cmp #$0C
    bne :+
    JUMP StageStartMusic026D
:
    JUMP VecCdPlayAgain

; @original ResetStageVariables1B8D 6B:80B4
; WHAT IT DOES: While the game runs, clears the random bytes, zWaveCounter, zFrameTick and $207C-$207D, and points $207E at $D9C4.
; HOW: reset_stage_variables (player_stage_start.c), the body of 024D:0CB, with this program's pointer. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $D9 and N set. X, Y, C, V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ResetStageVariables1B8D:
.a8
.i8
    lda <zGameRunning
    beq ResetStageVariables1B8D_at0
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad1B8D
    sta zScriptPtrBank
    rep #$20
.a16
    lda #.loword(DemoPad1B8D)
    sta <zScriptPtr
    sep #$20
.a8
    xba
ResetStageVariables1B8D_at0:
    rts

; @original StageSectionNext1B8D 6B:8634
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from this program's section order by it.
; HOW: As StageSectionNext (024D:66A), with this program's table.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSectionNext1B8D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda SectionOrder1B8D,y
    sta <zField83
    rts

; @original ExpandStageVramRuns1B8E 6B:883D
; WHAT IT DOES: Clears the stage's VRAM copy buffer and fills the runs of the current section's list, from this program's table of lists at $9D15.
; HOW: expand_vram_runs (stage_vram_runs.c), the body of 024E:082, with this program's table. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageVramRuns1B8E:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    rep #$20
.a16
    lda StageVramRunTable1B8E,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
ExpandStageVramRuns1B8E_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns1B8E_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns1B8E_at0
    rts
ExpandStageVramRuns1B8E_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns1B8E_at1
    bra ExpandStageVramRuns1B8E_at2

; @original StartStageLists1B8E 6B:886C
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists, and the section's script for the character in script slot 7.
; HOW: As StartStageLists (024E:0B1), with this program's tables, ExpandStageLists1B8F, script slot 7 (the loaded routine: 6) and its return addresses.
; Entry: nothing. Exit: as StartScriptSlotKind1, X 7; C and V from the script index's add. Y as the list expansion left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StartStageLists1B8E:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListNumbers1B8E,x
    CALL VecStartListChannel0Kind2
    jsr ExpandStageLists1B8F
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptNumbers1B8E,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original ExpandStageLists1B8F 6B:9235
; WHAT IT DOES: Builds the stage's list buffer ($7D00, $300 bytes) from the current section's record, from this program's table of records at $9D0D.
; HOW: expand_stage_lists (stage_lists.c), the body of 024F:277, with this program's table. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place; Y the last index used; X 0 if a run was stored, else kept. Clobbers zTemp00-04.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageLists1B8F:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    rep #$20
.a16
    lda StageListTable1B8F,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original TerrainLookup1B8F 6B:95CD
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object (as TerrainLookupB, 024F:5AB), from
; this program's probe table at $D85F.
; HOW: TerrainLookupB's code with this program's table, reading with the read at $96A1. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ProbeTable1B8F, zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A probe, X object. Exit: as TerrainLookupB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookup1B8F:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable1B8F,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookup1B8F_at1:
    iny
    lda (<zTemp0C),y            ; the X offset's high byte: $80 marks no offset
    dey
    cmp #$80
    beq TerrainLookup1B8F_at0
    phx
    txa
    asl a
    tax                         ; X the slot doubled for the words
    rep #$20
.a16
    lda (<zTemp0C),y            ; the X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00                ; the probe's X word
    iny
    iny
    lda (<zTemp0C),y            ; the Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02                ; the probe's Y word
    sep #$20
.a8
    plx
    iny
    iny
    phy
    CALL TerrainTileRead026F
TerrainLookup1B8F_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookup1B8F_at1
:
    rts
TerrainLookup1B8F_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    CLA_KEEP
    bra TerrainLookup1B8F_at2

; @original TerrainLookupAlt1B8F 6B:962D
; WHAT IT DOES: TerrainLookup1B8F, then a second look at each column that found floor (as TerrainLookupAltB, 024F:60B).
; HOW: TerrainLookupAltB's code with this program's table. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last). Also 16-bit: ProbeTable1B8F, zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry and exit: as TerrainLookup1B8F.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookupAlt1B8F:
.a8
.i8
    pha
    jsr TerrainLookup1B8F
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable1B8F,y
    sta <zTemp0C
    sep #$20
.a8
    xba
    CLY_KEEP
    sty <zTemp0A
TerrainLookupAlt1B8F_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bpl :+
    jmp TerrainLookupAlt1B8F_at0
:
    bne :+
    jmp TerrainLookupAlt1B8F_at0
:
    phx
    txa
    asl a
    tax                         ; X the slot doubled for the words
    rep #$20
.a16
    lda (<zTemp0C),y            ; the X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00                ; the probe's X word
    iny
    iny
    lda (<zTemp0C),y            ; the Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02                ; the probe's Y word
    sep #$20
.a8
    plx
    iny
    iny
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL TerrainTileRead026F
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAlt1B8F_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAlt1B8F_at1:
    ply
TerrainLookupAlt1B8F_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookupAlt1B8F_at2
:
    rts
TerrainLookupAlt1B8F_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAlt1B8F_at3

; @original StageStart1CED 6B:802D
; WHAT IT DOES: StageStart026D's code in the program at 1CED: its section order table at $9C99, its rows 3 and 4 spawner at $8F5A.
; HOW: StageStartOrderAt (the body of 026D:02D) with those two. The music and plain ends after it are the bytes of StageStartMusic026D and StageStartPlain026D at the same addresses, which serve here.
; Entry: nothing.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageStart1CED:
.a8
.i8
    CALL VecResetGameState
    jsr StartStageLists1CEE
    jsr ExpandStageVramRuns1CEE
    CALL InitStage1CEE
    CALL MapOverlayBanks5And6
    CALL PlayerProgramStart
    CALL SpawnStageObjectsRows011CEE
    CALL SpawnStageObjectsRows34026E
    CALL SetUpStageObjects1CEE
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda SectionOrder1CED,y
    sta <zField86
    jsr ResetStageVariables1CED
    BBS_KEEP 0, <zField8E, :+
    JUMP StageStartPlain026D
:
    lda <zStage
    bpl :+
    JUMP StageStartMusic026D
:
    cmp #$0C
    bne :+
    JUMP StageStartMusic026D
:
    JUMP VecCdPlayAgain

; @original ResetStageVariables1CED 6B:80B4
; WHAT IT DOES: While the game runs, clears the random bytes, zWaveCounter, zFrameTick and $207C-$207D, and points $207E at $DC06.
; HOW: reset_stage_variables (player_stage_start.c), the body of 024D:0CB, with this program's pointer. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A $DC and N set. X, Y, C, V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ResetStageVariables1CED:
.a8
.i8
    lda <zGameRunning
    beq ResetStageVariables1CED_at0
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    lda #^DemoPad1CED
    sta zScriptPtrBank
    rep #$20
.a16
    lda #.loword(DemoPad1CED)
    sta <zScriptPtr
    sep #$20
.a8
    xba
ResetStageVariables1CED_at0:
    rts

; @original StageSectionNext1CED 6B:8634
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from this program's section order by it.
; HOW: As StageSectionNext (024D:66A), with this program's table.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StageSectionNext1CED:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda SectionOrder1CED,y
    sta <zField83
    rts

; @original ExpandStageVramRuns1CEE 6B:883D
; WHAT IT DOES: Clears the stage's VRAM copy buffer and fills the runs of the current section's list, from this program's table of lists at $9CAB.
; HOW: expand_vram_runs (stage_vram_runs.c), the body of 024E:082, with this program's table. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageVramRuns1CEE:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    rep #$20
.a16
    lda StageVramRunTable1CEE,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
ExpandStageVramRuns1CEE_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns1CEE_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns1CEE_at0
    rts
ExpandStageVramRuns1CEE_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns1CEE_at1
    bra ExpandStageVramRuns1CEE_at2

; @original StartStageLists1CEE 6B:886C
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists, and the section's script for the character in script slot 7.
; HOW: As StartStageLists (024E:0B1), with this program's tables, ExpandStageLists1CEF, script slot 7 (the loaded routine: 6) and its return addresses.
; Entry: nothing. Exit: as StartScriptSlotKind1, X 7; C and V from the script index's add. Y as the list expansion left it.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
StartStageLists1CEE:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListNumbers1CEE,x
    CALL VecStartListChannel0Kind2
    jsr ExpandStageLists1CEF
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptNumbers1CEE,x
    ldx #$07
    JUMP VecStartScriptSlotKind1

; @original ExpandStageLists1CEF 6B:9235
; WHAT IT DOES: Builds the stage's list buffer ($7D00, $300 bytes) from the current section's record, from this program's table of records at $9C9F.
; HOW: expand_stage_lists (stage_lists.c), the body of 024F:277, with this program's table. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place; Y the last index used; X 0 if a run was stored, else kept. Clobbers zTemp00-04.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
ExpandStageLists1CEF:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    rep #$20
.a16
    lda StageListTable1CEF,y
    sta <zTemp00
    sep #$20
.a8
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original TerrainLookup1CEF 6B:95CD
; WHAT IT DOES: Reads the terrain at the four columns of a probe around an object (as TerrainLookupB, 024F:5AB), from
; this program's probe table at $DA45.
; HOW: TerrainLookupB's code with this program's table, reading with the read at $96A1. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ProbeTable1CEF, zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A probe, X object. Exit: as TerrainLookupB.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookup1CEF:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable1CEF,y
    sta <zTemp0C
    sep #$20
.a8
    CLY_KEEP
    sty <zTemp0A
TerrainLookup1CEF_at1:
    iny
    lda (<zTemp0C),y            ; the X offset's high byte: $80 marks no offset
    dey
    cmp #$80
    beq TerrainLookup1CEF_at0
    phx
    txa
    asl a
    tax                         ; X the slot doubled for the words
    rep #$20
.a16
    lda (<zTemp0C),y            ; the X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00                ; the probe's X word
    iny
    iny
    lda (<zTemp0C),y            ; the Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02                ; the probe's Y word
    sep #$20
.a8
    plx
    iny
    iny
    phy
    CALL TerrainTileRead026F
TerrainLookup1CEF_at2:
    ldy <zTemp0A
    sta TileHit,y
    lda <zTemp00
    sta TileDepthX,y
    lda <zTemp02
    sta TileDepthY,y
    inc <zTemp0A
    ply
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookup1CEF_at1
:
    rts
TerrainLookup1CEF_at0:
    iny
    iny
    iny
    iny
    phy
    stz <zTemp00
    stz <zTemp02
    CLA_KEEP
    bra TerrainLookup1CEF_at2

; @original TerrainLookupAlt1CEF 6B:962D
; WHAT IT DOES: TerrainLookup1CEF, then a second look at each column that found floor (as TerrainLookupAltB, 024F:60B).
; HOW: TerrainLookupAltB's code with this program's table. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last). Also 16-bit: ProbeTable1CEF, zTemp0C, OBJ_X, zTemp00, OBJ_Y, zTemp02 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry and exit: as TerrainLookup1CEF.
; Nothing the game does loads this program (codemap.unloaded_programs), so nothing is known to reach it.
TerrainLookupAlt1CEF:
.a8
.i8
    pha
    jsr TerrainLookup1CEF
    pla
    asl a
    tay
    rep #$20
.a16
    lda ProbeTable1CEF,y
    sta <zTemp0C
    sep #$20
.a8
    xba
    CLY_KEEP
    sty <zTemp0A
TerrainLookupAlt1CEF_at2:
    phy
    ldy <zTemp0A
    lda TileHit,y
    ply
    and #$A1
    bpl :+
    jmp TerrainLookupAlt1CEF_at0
:
    bne :+
    jmp TerrainLookupAlt1CEF_at0
:
    phx
    txa
    asl a
    tax                         ; X the slot doubled for the words
    rep #$20
.a16
    lda (<zTemp0C),y            ; the X offset word
    clc
    adc OBJ_X,x
    sta <zTemp00                ; the probe's X word
    iny
    iny
    lda (<zTemp0C),y            ; the Y offset word
    clc
    adc OBJ_Y,x
    sta <zTemp02                ; the probe's Y word
    sep #$20
.a8
    plx
    iny
    iny
    lda #$F8
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$FF
    adc <zTemp02
    sta <zTemp02
    phy
    CALL TerrainTileRead026F
    ldy <zTemp0A
    and #$01
    beq TerrainLookupAlt1CEF_at1
    ldy <zTemp0A
    lda TileHit,y
    and #$5E
    sta TileHit,y
TerrainLookupAlt1CEF_at1:
    ply
TerrainLookupAlt1CEF_at3:
    inc <zTemp0A
    lda <zTemp0A
    cmp #$04
    beq :+
    jmp TerrainLookupAlt1CEF_at2
:
    rts
TerrainLookupAlt1CEF_at0:
    iny
    iny
    iny
    iny
    bra TerrainLookupAlt1CEF_at3

; ---- the tables ----
; the disc's bytes at $9CAD of the program at 1A2D: the list channel's list by section
StageListNumbers1A2E:
    .byte $80, $81, $82, $86, $00, $00, $00, $00
; the disc's bytes at $9CB5 of the program at 1A2D: the script by section and character
StageScriptNumbers1A2E:
    .byte $80, $87, $81, $88, $82, $89
; the disc's bytes at $9CBD of the program at 1A2D: the section record by the step through the stage
SectionOrder1A2D:
    .byte $00, $03, $04, $07, $00, $00, $00, $00
; the disc's bytes at $9CC5 of the program at 1A2D: the program's list record of each section, a word per section
StageListTable1A2F:
    .addr StageListData1A2D+$0
    .addr StageListData1A2D+$14
    .addr StageListData1A2D+$3A
    .addr StageListData1A2D+$53
; the disc's bytes at $9CCD of the program at 1A2D: the program's run list of each section, a word per section
StageVramRunTable1A2E:
    .addr StageRunData1A2D+$0
    .addr StageRunData1A2D+$1C
    .addr StageRunData1A2D+$4E
    .addr StageRunData1A2D+$6B
; the disc's bytes $9B19-$9CAC of the program at 1A2D (the lists the section tables above point to)
StageListData1A2D:
    .byte $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $21, $03, $04, $01, $03
    .byte $04, $01, $05, $FF, $FF, $00, $01, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $21
    .byte $03, $04, $01, $03, $04, $01, $05, $00, $00, $7E, $08, $03, $00, $19, $7E, $2B
    .byte $03, $01, $01, $01, $83, $01, $85, $01, $84, $FF, $FF, $00, $01, $FF, $FF, $FF
    .byte $FF, $FF, $00, $11, $7D, $21, $03, $04, $01, $03, $04, $01, $05, $00, $00, $7E
    .byte $08, $03, $FF, $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $1F, $03
    .byte $01, $04, $01, $05, $00, $33, $7D, $01, $03, $00, $35, $7D, $4F, $03, $09, $01
    .byte $01, $04, $01, $05, $FF, $BE, $9B, $EA, $9B, $BE, $9B, $EA, $9B, $BE, $9B, $EA
    .byte $9B, $D9, $9B, $EA, $9B, $0D, $9C, $4A, $9C, $1C, $9C, $4A, $9C, $33, $9C, $4A
    .byte $9C, $33, $9C, $4A, $9C, $6D, $9C, $8A, $9C, $6D, $9C, $8A, $9C, $6D, $9C, $8A
    .byte $9C, $6D, $9C, $8A, $9C, $8D, $9C, $92, $8C, $82, $C9, $82, $CD, $8F, $E6, $82
    .byte $E9, $82, $B1, $82, $C6, $82, $AA, $82, $C5, $82, $AB, $82, $E9, $82, $BC, $00
    .byte $93, $F7, $82, $F0, $8E, $E6, $82, $E8, $96, $59, $82, $EA, $82, $E9, $82, $C8
    .byte $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83
    .byte $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83
    .byte $85, $82, $E6, $00, $8F, $E0, $82, $F0, $95, $DA, $82, $C5, $82, $C8, $82, $E7
    .byte $82, $B9, $00, $90, $CE, $89, $BB, $82, $CD, $83, $4C, $81, $5B, $82, $C5, $89
    .byte $F0, $8F, $9C, $82, $C5, $82, $AB, $82, $E9, $00, $91, $E5, $8A, $5B, $8D, $9C
    .byte $82, $CC, $93, $AA, $82, $C9, $82, $E0, $8F, $E6, $82, $EA, $82, $E9, $82, $BC
    .byte $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83
    .byte $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83
    .byte $85, $82, $E6, $00, $83, $53, $81, $5B, $83, $58, $83, $67, $82, $CD, $82, $50
    .byte $95, $43, $82, $50, $95, $43, $93, $7C, $82, $B5, $82, $C4, $90, $69, $82, $DF
    .byte $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83
    .byte $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83
    .byte $85, $82, $E6, $00
; the disc's bytes $9CD5-$9DD4 of the program at 1A2D (the lists the section tables above point to)
StageRunData1A2D:
    .byte $01, $13, $94, $11, $16, $17, $06, $07, $08, $09, $0A, $8B, $21, $13, $14, $06
    .byte $07, $08, $09, $0A, $8B, $35, $01, $02, $03, $04, $05, $FF, $00, $1C, $1D, $0C
    .byte $0D, $0E, $0F, $10, $11, $12, $13, $14, $8C, $10, $1C, $1D, $1C, $00, $00, $00
    .byte $00, $00, $15, $16, $17, $8C, $20, $1C, $1D, $0C, $0D, $0E, $0F, $10, $11, $12
    .byte $13, $14, $8C, $31, $AC, $41, $AC, $50, $22, $AC, $60, $23, $2D, $FF, $00, $18
    .byte $19, $1A, $1B, $1C, $1D, $9C, $10, $1C, $1D, $1A, $1B, $1C, $1D, $9C, $20, $9E
    .byte $31, $AC, $41, $AC, $50, $22, $AC, $60, $23, $2D, $FF, $30, $A0, $40, $A1, $50
    .byte $A2, $60, $A3, $81, $24, $25, $26, $27, $28, $29, $2A, $2B, $FF, $6A, $9D, $78
    .byte $9D, $86, $9D, $94, $9D, $A2, $9D, $B0, $9D, $BE, $9D, $CC, $9D, $DA, $9D, $E8
    .byte $9D, $F6, $9D, $04, $9E, $05, $03, $00, $00, $00, $08, $05, $09, $03, $03, $20
    .byte $8A, $00, $00, $08, $01, $00, $00, $08, $10, $03, $08, $03, $03, $A0, $CA, $02
    .byte $00, $06, $03, $00, $00, $00, $08, $05, $09, $03, $03, $80, $0A, $00, $01, $0A
    .byte $01, $00, $00, $1A, $10, $02, $0A, $00, $01, $E0, $AA, $00, $01, $05, $00, $00
    .byte $00, $09, $08, $00, $05, $00, $00, $E0, $AA, $05, $01, $00, $02, $00, $00, $00
    .byte $08, $00, $00, $02, $02, $00, $C2, $00, $FF, $00, $00, $00, $00, $09, $08, $00
    .byte $05, $00, $00, $00, $0A, $05, $FF, $00, $06, $00, $00, $01, $08, $00, $00, $03
; the disc's bytes at $9CFD of the program at 1B8D: the list channel's list by section
StageListNumbers1B8E:
    .byte $80, $81, $82, $80, $80, $83, $81, $84
; the disc's bytes at $9D01 of the program at 1B8D: the script by section and character
StageScriptNumbers1B8E:
    .byte $80, $83, $81, $84, $82, $85
; the disc's bytes at $9D09 of the program at 1B8D: the section record by the step through the stage
SectionOrder1B8D:
    .byte $00, $10, $02, $12, $19, $9B, $59, $9B
; the disc's bytes at $9D0D of the program at 1B8D: the program's list record of each section, a word per section
StageListTable1B8F:
    .addr StageListData1B8D+$0
    .addr StageListData1B8D+$40
    .addr StageListData1B8D+$86
    .addr StageListData1B8D+$0
; the disc's bytes at $9D15 of the program at 1B8D: the program's run list of each section, a word per section
StageVramRunTable1B8E:
    .addr StageRunData1B8D+$0
    .addr StageRunData1B8D+$18
    .addr StageRunData1B8D+$34
    .addr StageRunData1B8D+$2C
; the disc's bytes $9B19-$9CFC of the program at 1B8D (the lists the section tables above point to)
StageListData1B8D:
    .byte $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $04, $03, $00, $41, $7D
    .byte $05, $03, $00, $4B, $7D, $04, $03, $00, $6D, $7D, $04, $03, $00, $79, $7D, $01
    .byte $03, $01, $05, $02, $03, $00, $7E, $7D, $01, $04, $02, $03, $00, $A5, $7D, $05
    .byte $03, $00, $DE, $7D, $06, $03, $01, $04, $00, $E6, $7D, $01, $05, $01, $03, $FF
    .byte $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $04, $03, $00, $41, $7D
    .byte $05, $03, $00, $4F, $7D, $04, $03, $00, $6E, $7D, $02, $03, $00, $87, $7D, $08
    .byte $03, $01, $24, $08, $03, $00, $A5, $7D, $03, $03, $00, $AC, $7D, $01, $03, $00
    .byte $C7, $7D, $02, $03, $00, $E1, $7D, $03, $03, $01, $24, $00, $E6, $7D, $01, $24
    .byte $00, $E9, $7D, $0D, $03, $FF, $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $11
    .byte $7D, $04, $03, $00, $41, $7D, $05, $03, $00, $4E, $7D, $01, $03, $00, $87, $7D
    .byte $08, $03, $00, $90, $7D, $08, $03, $00, $A5, $7D, $03, $03, $00, $AC, $7D, $01
    .byte $03, $00, $BA, $7D, $01, $04, $00, $CC, $7D, $04, $03, $00, $D4, $7D, $05, $03
    .byte $00, $DB, $7D, $01, $04, $00, $F0, $7D, $02, $03, $01, $05, $00, $FA, $7D, $01
    .byte $03, $FF, $2B, $9C, $4E, $9C, $2B, $9C, $4E, $9C, $2B, $9C, $4E, $9C, $2B, $9C
    .byte $4E, $9C, $71, $9C, $94, $9C, $71, $9C, $94, $9C, $71, $9C, $94, $9C, $71, $9C
    .byte $94, $9C, $B7, $9C, $DA, $9C, $B7, $9C, $DA, $9C, $B7, $9C, $DA, $9C, $B7, $9C
    .byte $DA, $9C, $B7, $9C, $DA, $9C, $B7, $9C, $DA, $9C, $B7, $9C, $DA, $9C, $B7, $9C
    .byte $DA, $9C, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5
    .byte $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56
    .byte $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81
    .byte $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83
    .byte $62, $83, $56, $83, $85, $82, $E6, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67
    .byte $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E
    .byte $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83
    .byte $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83
    .byte $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $E6, $00, $83, $5A
    .byte $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43
    .byte $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE
    .byte $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83
    .byte $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83
    .byte $85, $82, $E6, $00
; the disc's bytes $9D1D-$9E1C of the program at 1B8D (the lists the section tables above point to)
StageRunData1B8D:
    .byte $20, $01, $01, $02, $83, $30, $04, $05, $06, $07, $08, $09, $0A, $10, $91, $40
    .byte $0B, $0C, $0D, $0E, $0F, $29, $2A, $FF, $03, $1E, $1F, $14, $97, $15, $15, $98
    .byte $25, $16, $99, $35, $1A, $9B, $51, $10, $11, $12, $13, $FF, $41, $29, $2A, $2B
    .byte $2C, $2D, $2E, $AF, $01, $1C, $1D, $1E, $9F, $10, $20, $21, $22, $23, $24, $25
    .byte $26, $A7, $20, $28, $30, $FF, $8F, $9D, $9D, $9D, $AB, $9D, $B9, $9D, $C7, $9D
    .byte $D5, $9D, $E3, $9D, $F1, $9D, $FF, $9D, $0D, $9E, $1B, $9E, $29, $9E, $37, $9E
    .byte $45, $9E, $53, $9E, $61, $9E, $6F, $9E, $7D, $9E, $8B, $9E, $99, $9E, $A7, $9E
    .byte $B5, $9E, $01, $02, $00, $00, $00, $10, $01, $03, $02, $02, $20, $BA, $00, $00
    .byte $05, $02, $00, $00, $01, $8E, $05, $05, $00, $02, $08, $8A, $00, $00, $04, $00
    .byte $00, $00, $00, $08, $01, $04, $00, $00, $E0, $6A, $00, $01, $06, $03, $00, $00
    .byte $01, $08, $06, $06, $00, $03, $08, $9A, $00, $00, $05, $03, $00, $00, $01, $8A
    .byte $05, $05, $03, $03, $90, $0A, $00, $FF, $05, $03, $00, $00, $01, $8A, $05, $05
    .byte $03, $03, $F8, $9A, $00, $01, $05, $00, $00, $00, $01, $8E, $05, $05, $00, $02
    .byte $F0, $32, $00, $01, $06, $00, $00, $00, $01, $08, $06, $06, $00, $03, $08, $32
    .byte $00, $00, $00, $01, $00, $00, $00, $08, $00, $07, $01, $01, $67, $CA, $00, $01
    .byte $03, $00, $47, $00, $00, $08, $01, $04, $00, $00, $80, $0A, $00, $00, $03, $00
; the disc's bytes at $9C87 of the program at 1CED: the list channel's list by section
StageListNumbers1CEE:
    .byte $80, $81, $82, $84, $82, $84, $80, $83
; the disc's bytes at $9C8D of the program at 1CED: the script by section and character
StageScriptNumbers1CEE:
    .byte $80, $83, $81, $84, $82, $85
; the disc's bytes at $9C99 of the program at 1CED: the section record by the step through the stage
SectionOrder1CED:
    .byte $00, $01, $02, $06, $02, $07, $19, $9B
; the disc's bytes at $9C9F of the program at 1CED: the program's list record of each section, a word per section
StageListTable1CEF:
    .addr StageListData1CED+$0
    .addr StageListData1CED+$25
    .addr StageListData1CED+$41
    .addr StageListData1CED+$25
    .addr StageListData1CED+$41
    .addr StageListData1CED+$25
; the disc's bytes at $9CAB of the program at 1CED: the program's run list of each section, a word per section
StageVramRunTable1CEE:
    .addr StageRunData1CED+$0
    .addr StageRunData1CED+$10
    .addr StageRunData1CED+$22
    .addr StageRunData1CED+$2C
    .addr StageRunData1CED+$22
    .addr StageRunData1CED+$35
; the disc's bytes $9B19-$9C86 of the program at 1CED (the lists the section tables above point to)
StageListData1CED:
    .byte $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $12, $7D, $05, $03, $02, $01, $47
    .byte $03, $01, $05, $01, $04, $01, $90, $01, $91, $01, $92, $01, $93, $0A, $01, $00
    .byte $A0, $7D, $08, $08, $FF, $FF, $00, $01, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D
    .byte $1B, $03, $08, $01, $00, $37, $7D, $01, $05, $01, $04, $00, $B4, $7E, $01, $08
    .byte $FF, $FF, $00, $01, $FF, $FF, $FF, $FF, $FF, $00, $11, $7D, $07, $03, $00, $45
    .byte $7D, $07, $03, $00, $70, $7D, $06, $03, $00, $D7, $7D, $35, $08, $08, $03, $01
    .byte $05, $00, $16, $7E, $01, $04, $00, $18, $7E, $06, $08, $FF, $B5, $9B, $D8, $9B
    .byte $B5, $9B, $D8, $9B, $B5, $9B, $D8, $9B, $B5, $9B, $D8, $9B, $FB, $9B, $1E, $9C
    .byte $FB, $9B, $1E, $9C, $FB, $9B, $1E, $9C, $FB, $9B, $1E, $9C, $41, $9C, $64, $9C
    .byte $41, $9C, $64, $9C, $41, $9C, $64, $9C, $41, $9C, $64, $9C, $83, $5A, $83, $8C
    .byte $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65
    .byte $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE, $00, $83
    .byte $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83
    .byte $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82
    .byte $E6, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5
    .byte $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83, $62, $83, $56
    .byte $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67, $83, $4C, $81
    .byte $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E, $83, $89, $83
    .byte $62, $83, $56, $83, $85, $82, $E6, $00, $83, $5A, $83, $8C, $83, $4E, $83, $67
    .byte $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83, $80, $83, $4E
    .byte $83, $89, $83, $62, $83, $56, $83, $85, $82, $BE, $00, $83, $5A, $83, $8C, $83
    .byte $4E, $83, $67, $83, $4C, $81, $5B, $82, $C5, $83, $41, $83, $43, $83, $65, $83
    .byte $80, $83, $4E, $83, $89, $83, $62, $83, $56, $83, $85, $82, $E6, $00
; the disc's bytes $9CB7-$9DB6 of the program at 1CED (the lists the section tables above point to)
StageRunData1CED:
    .byte $00, $01, $02, $03, $04, $05, $06, $07, $08, $09, $8A, $10, $01, $02, $02, $FF
    .byte $00, $0B, $0C, $0D, $0E, $8F, $10, $10, $11, $12, $93, $20, $14, $15, $16, $17
    .byte $18, $FF, $00, $19, $1A, $1B, $1C, $1D, $1E, $1F, $20, $FF, $00, $21, $22, $23
    .byte $24, $25, $26, $27, $FF, $00, $28, $29, $2A, $2B, $2C, $2D, $2E, $2F, $FF, $06
    .byte $9D, $14, $9D, $22, $9D, $30, $9D, $3E, $9D, $4C, $9D, $5A, $9D, $68, $9D, $00
    .byte $00, $00, $00, $14, $08, $00, $09, $00, $00, $20, $6A, $0E, $00, $00, $00, $00
    .byte $00, $00, $08, $00, $04, $00, $00, $20, $5A, $00, $00, $00, $00, $00, $00, $0A
    .byte $08, $00, $07, $00, $00, $20, $5A, $06, $00, $00, $01, $00, $00, $00, $08, $00
    .byte $03, $01, $01, $20, $CA, $00, $00, $04, $00, $00, $00, $00, $08, $00, $04, $00
    .byte $00, $C0, $0A, $00, $01, $00, $02, $00, $00, $00, $08, $00, $04, $02, $02, $20
    .byte $0A, $00, $00, $00, $00, $00, $00, $00, $08, $00, $06, $00, $00, $20, $6A, $00
    .byte $00, $00, $00, $00, $00, $00, $08, $00, $07, $00, $00, $20, $AA, $00, $00, $36
    .byte $B7, $00, $01, $30, $B8, $00, $01, $60, $BA, $00, $01, $2A, $B9, $00, $00, $30
    .byte $B8, $00, $00, $AC, $B9, $00, $00, $BE, $BB, $00, $01, $B8, $BC, $00, $01, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
; the disc's bytes at $9B68 of the program at 14DD: the route's sound
StageRouteSounds14DD:
    .byte $80
; the disc's bytes at $9B69 of the program at 14DD: the route's scripts
StageRouteScripts14DD:
    .byte $80, $81
; the disc's bytes at $9B6B of the program at 14DD: the next stage by route
StageNextByRoute14DD:
    .byte $00
; the section list pointer (to the list records below), the disc's word at $9B6C
StageListPointers14DD:
    .addr StageListData14DD+$0
StageRowMapPointers14DD:
    .addr StageRowMapData14DD+$0
StageScreenPointers14DD:
    .addr StageScreenData14DD+$0
    .addr StageScreenData14DD+$E
; the level records: words that are the original's addresses into the stage program's data (another file): kept as the disc's bytes, a cross-file pointer not decided
StageLevelRecords14DD:
    .byte $F6, $A9, $00, $01, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
    .byte $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF, $FF
StageListData14DD:  ; the disc's bytes $9AD9-$9B67
    .byte $FF, $00, $FF, $FF, $FF, $FF, $FF, $FF, $00, $12, $7D, $02, $04, $29, $03, $FF
    .byte $F9, $9A, $0E, $9B, $F9, $9A, $1F, $9B, $F9, $9A, $34, $9B, $F9, $9A, $45, $9B
    .byte $92, $5B, $82, $C9, $92, $C7, $82, $A2, $82, $C2, $82, $DF, $82, $E7, $82, $EA
    .byte $82, $E9, $82, $C8, $00, $82, $50, $82, $95, $82, $90, $82, $B5, $82, $BD, $82
    .byte $C1, $82, $AF, $81, $48, $00, $97, $B4, $82, $AA, $82, $A0, $82, $EA, $82, $CE
    .byte $8A, $79, $8F, $9F, $82, $C8, $82, $CC, $82, $C9, $00, $82, $C8, $82, $F1, $82
    .byte $C5, $83, $4A, $83, $81, $82, $C8, $82, $CC, $82, $E6, $00, $82, $ED, $82, $BD
    .byte $82, $B5, $82, $E6, $82, $E8, $8D, $82, $82, $AD, $94, $F2, $82, $D4, $82, $C8
    .byte $82, $F1, $82, $C4, $82, $E4, $82, $E9, $82, $B9, $82, $C8, $82, $A2, $00
StageRowMapData14DD:
    .byte $00, $01, $02, $83, $12, $04, $FF
StageScreenData14DD:
    .byte $00, $00, $00, $00, $06, $10, $00, $01, $00, $00, $20, $5A, $00, $00, $02, $00
    .byte $00, $00, $06, $08, $02, $02, $00, $00, $20, $AA, $00, $00
; the disc's bytes at $8439 of the program at 14DD: the walk's scroll step by the side
StageWalkScrollSteps3CD:
    .byte $01, $FF
; the disc's bytes at $843B of the program at 14DD: the walking player's X step by the side
StageWalkXSteps3CD:
    .byte $FF, $01
; the disc's bytes at $886A of the program at 14DD: not zero when the section's raster effect has a second set-up, by effect
EffectSecondSetUp3CD:
    .byte $00, $00, $00, $01, $00, $01, $01, $01, $01, $01, $01, $00, $01, $01, $AD, $96
    .byte $3E, $85, $F8, $AD, $08, $3E, $85, $F9, $20, $09, $40, $F3, $03, $40
; the disc's bytes at $899A of the program at 14DD: the X added to the player's start for the second character by its state less 5
StageScreenXAdds3CD:
    .byte $F8, $08, $08, $F8, $20, $44, $80, $20


; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; ProbeTable1A2F (probe lists of the program at sector 1A2D)
; @disc load raw 1A39 71 12
; @disc ptrs ProbeTable1A2F 71:BCDF 17
; @disc bytes ProbeTable1A2FLists 71:BD01 256

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; ProbeTable1B8F (probe lists of the program at sector 1B8D)
; @disc load raw 1B9D 71 12
; @disc ptrs ProbeTable1B8F 71:D85F 14
; @disc bytes ProbeTable1B8FLists 71:D87B 208

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; ProbeTable1CEF (probe lists of the program at sector 1CED)
; @disc load raw 1CFD 71 12
; @disc ptrs ProbeTable1CEF 71:DA45 20
; @disc bytes ProbeTable1CEFLists 71:DA6D 304

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; StageProbeLists14DD (probe lists of the program at sector 14DD)
; @disc load raw 14ED 71 12
; @disc ptrs StageProbeLists14DD 71:C3B5 14
; @disc bytes StageProbeLists14DDLists 71:C3D1 208
