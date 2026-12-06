; The stage programs' census copies: asm/rondo/system/stage_census.s converted for the SA-1 (nine stage programs at disc sectors
; 026E, 031E, 043E, 064E, 10DE, 122E, 1A2E, 1B8E and 1CEE, each with InitStage, LoadStageEntry, StageScrollStep, SetUpStageObjects,
; SpawnStageObjectsRows01 and StepStageFrame). Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head, huc.inc.
;
; No read the game makes loads these sectors, so no `@disc load` image holds their tables: each copy's tables (entry records, adds,
; second set-up flags, object records, the stream bank offset, the frame table) are written below as bytes taken from the
; disc sector run (sector + (address - $8800); the program's data past $A000 follows the three sectors) by the tool that wrote this file.
; The pointers of a table are the native addresses of the records in this file.
;
; The scroll clears of InitStage (the original's two block fills from KernelZeros) are CLEAR_SCROLL_A and CLEAR_SCROLL_B: the named
; arrays the fills cover (ram.inc $3E00-$3E2F and $3E66-$3EED) are not contiguous in the port's state.
; Bank mapping inside a routine (the original's TAM) is `CALL MapBankMprN`, N the mapping register the TAM named; hardware.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"


.export InitStage026E, LoadStageEntry026E, StageScrollStep026E, SetUpStageObjects026E, SpawnStageObjectsRows01026E, StepStageFrame026E
.export InitStage031E, LoadStageEntry031E, StageScrollStep031E, SetUpStageObjects031E, SpawnStageObjectsRows01031E, StepStageFrame031E
.export InitStage043E, LoadStageEntry043E, StageScrollStep043E, SetUpStageObjects043E, SpawnStageObjectsRows01043E, StepStageFrame043E
.export InitStage064E, LoadStageEntry064E, StageScrollStep064E, SetUpStageObjects064E, SpawnStageObjectsRows01064E, StepStageFrame064E
.export InitStage10DE, LoadStageEntry10DE, StageScrollStep10DE, SetUpStageObjects10DE, SpawnStageObjectsRows0110DE, StepStageFrame10DE
.export InitStage122E, LoadStageEntry122E, StageScrollStep122E, SetUpStageObjects122E, SpawnStageObjectsRows01122E, StepStageFrame122E
.export InitStage1A2E, LoadStageEntry1A2E, StageScrollStep1A2E, SetUpStageObjects1A2E, SpawnStageObjectsRows011A2E, StepStageFrame1A2E
.export InitStage1B8E, LoadStageEntry1B8E, StageScrollStep1B8E, SetUpStageObjects1B8E, SpawnStageObjectsRows011B8E, StepStageFrame1B8E
.export InitStage1CEE, LoadStageEntry1CEE, StageScrollStep1CEE, SetUpStageObjects1CEE, SpawnStageObjectsRows011CEE, StepStageFrame1CEE

.segment "CODE"
.a8
.i8

; DBL_Y: Y := 2 * X (the slot's word), the old Y on the stack for YKEEP; A and every flag kept.
.macro DBL_Y
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
.endmacro

; ZERO_BYTES addr, count: clears count bytes from addr (1 to 255); A, X, Y and every flag kept.
.macro ZERO_BYTES addr, count
.local loop
    php
    phx
    ldx #count
loop:
    stz addr-1,x
    dex
    bne loop
    plx
    plp
.endmacro

; CLEAR_SCROLL_A: the original's block fill of $0030 zero bytes from ScrollXFrac (ScrollXFrac, ScrollXLo, ScrollXHi, ScrollYFrac,
; ScrollYLo, ScrollYHi); A, X, Y and every flag kept.
.macro CLEAR_SCROLL_A
    php
    phx
    CLEAR_ORIG_3E00_48
    plx
    plp
.endmacro

; CLEAR_SCROLL_B: the block fill of $0088 zero bytes from ScrollColumnBlocks to ScrollStateClearEnd, as the arrays of the port's
; state that the range holds: ScrollColumnBlocks, the two step words, the high-screen bytes, speeds, CameraScreenByte, CameraMode,
; RasterWaterWanted/LevelYHi/ScrollYOffset/RasterWaterLine, CameraWavePhase, the limits and ScrollBandYFracStep.
.macro CLEAR_SCROLL_B
    php
    phx
    CLEAR_ORIG_3E66_136
    plx
    plp
.endmacro


; ---- the stage program at sector 026E (run at 6B:8800) ----
; Entry records of the sections: the words at 6B:9C93 (the pointers to the 14-byte records from 6B:9CA5).
StageEntryRecords026E:
    .addr StageEntryData026E, StageEntryData026E+$E, StageEntryData026E+$1C, StageEntryData026E+$2A, StageEntryData026E+$38, StageEntryData026E+$46, StageEntryData026E+$54, StageEntryData026E+$62
    .addr StageEntryData026E+$70
StageEntryData026E:                    ; 6B:9CA5, the records
    .byte $00, $00, $00, $00, $12, $08, $00, $03
    .byte $00, $00, $20, $B2, $15, $00, $00, $01
    .byte $00, $00, $00, $08, $00, $00, $01, $01
    .byte $20, $AA, $00, $00, $02, $01, $00, $00
    .byte $13, $08, $02, $06, $01, $01, $20, $9A
    .byte $0F, $00, $00, $00, $00, $00, $00, $08
    .byte $00, $03, $00, $00, $6F, $CA, $00, $01
    .byte $00, $01, $00, $00, $00, $08, $00, $00
    .byte $01, $01, $8F, $0A, $00, $00, $03, $01
    .byte $00, $00, $00, $08, $03, $03, $01, $01
    .byte $50, $0A, $00, $01, $02, $00, $F0, $00
    .byte $00, $08, $00, $03, $00, $00, $80, $CA
    .byte $00, $00, $00, $02, $F0, $00, $00, $08
    .byte $00, $01, $02, $02, $80, $0A, $00, $FF
    .byte $02, $01, $D0, $00, $00, $08, $01, $03
    .byte $01, $01, $80, $0A, $00, $01
LoadStageEntryXLoAdds026E:                    ; 6B:89E8, the X low byte added for the second character by OBJ_STATE - 5
    .byte $F8, $08, $08, $F8
EffectSecondSetUpCensus026E:                    ; 6B:8889, not zero when the raster effect has a second set-up, by effect
    .byte $00, $00, $00, $01, $00, $01, $01, $01
    .byte $01, $01, $01, $00, $01, $01, $01, $01
    .byte $01, $01, $00, $00, $00, $01, $01, $00
    .byte $01
StageObjectRecords026E:                    ; 6B:9D23, four bytes by section: the stream place (2), the axis, clear the flags
    .byte $AA, $B4, $00, $01, $2C, $B5, $00, $01
    .byte $10, $B8, $00, $01, $86, $B5, $00, $00
    .byte $2C, $B5, $00, $00, $BC, $B6, $00, $00
    .byte $86, $B5, $00, $00, $AC, $B7, $00, $00
    .byte $BC, $B6, $00, $00
StageStreamBankOffset026E:                    ; 6B:ADCE, the second bank pair's offset above the RAM base bank
    .byte $83
StepStageFrameTablesCensus026E:                    ; 6B:8BCF, slot $56's sprite frame by zField93
    .byte $00, $00, $0E, $11, $0F, $0D, $10, $13
    .byte $12

; @original InitStage026E 6B:88A2
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, maps the
; object bank and runs the overlay's set-up at $A8EC; when the section's effect byte has a second set-up, clears and
; loads again and runs the one at $A94D; then clears the scroll state once more and runs on into the entry loader.
; HOW: InitStageBody (stage_init.c) with this copy's return addresses and tables.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
InitStage026E:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStage026E_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStage026E_at0:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    jsr LoadStageEntry026E
    pla
    sta <zField8E
    CALL MapOverlayBank7At80A0
    CALL StageOverlayWindow_8EC
    ldy <zRasterEffect
    lda EffectSecondSetUpCensus026E,y
    bne :+
    brl InitStage026E_at1
:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    lda <zField8E
    pha
    jsr LoadStageEntry026E
    pla
    sta <zField8E
    CALL StageOverlayWindow_94D
InitStage026E_at1:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B

; @original LoadStageEntry026E 6B:8908
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and
; limits, the player's start position and the raster effect.
; HOW: LoadStageEntryBody (stage_entry.c); this copy's table of section records is at $9C93, its character offsets at.
; $89E8. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers
; zTemp00-01.
LoadStageEntry026E:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecords026E,y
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
    BBR_KEEP 1, <zField8E, LoadStageEntry026E_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntry026E_at1
LoadStageEntry026E_at0:
    lda (<zTemp00),y
    bne LoadStageEntry026E_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntry026E_at3
LoadStageEntry026E_at2:
    iny
    sta OBJ_X
LoadStageEntry026E_at3:
    lda (<zTemp00),y
    iny
    sta OBJ_Y
    stz OBJ_Y+1
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntry026E_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntry026E_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntry026E_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryXLoAdds026E,x
    sta OBJ_X
LoadStageEntry026E_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntry026E_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntry026E_at5
LoadStageEntry026E_at4:
    iny
LoadStageEntry026E_at5:
    rts

; @original StageScrollStep026E 6B:89EC
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base bank and the second at the
; offset the overlay keeps (the byte at $ADCE), into MPR5 and MPR6, then steps the stream with the scroll.
; HOW: ScrollStepBody (stage_scroll.c).
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStep026E:
.a8
.i8
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset026E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamScrollStep
    rts

; @original SetUpStageObjects026E 6B:8A15
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the
; section's record, clears the event flags when the record says to, maps the object banks, walks the whole stream once,
; and runs the first frame of objects.
; HOW: SetUpObjectsBody (stage_objects.c); this copy's section records are at $9D23; the tail jump goes to $8A05. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageObjectRecords026E, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects026E:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7At80A0
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageObjectRecords026E,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageObjectRecords026E+2,y
    sta LevelAxis
    lda StageObjectRecords026E+3,y
    beq SetUpStageObjects026E_at0
    ldx #$1F
SetUpStageObjects026E_at1:
    stz EventFlags,x
    dex
    bpl SetUpStageObjects026E_at1
SetUpStageObjects026E_at0:
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset026E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects026E

; @original SpawnStageObjectsRows01026E 6B:8B09
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Puts the stage's first two spawn rows in their slots, clears two stage state bytes (one to $C0), clears
; bit 5 of zField8E and starts list channel 4 with list $65.
; HOW: SpawnFirstPairBody (stage_spawn.c); the spawn code is SpawnStageObject's.
; Entry: nothing. Exit: A 2, X 4, Y the second row's slot, N 0, Z 0. C and V as the spawn left them.
SpawnStageObjectsRows01026E:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObject026F
    inx
    CALL SpawnStageObject026F
    stz StageShownStock
    lda #$C0
    sta StageSequenceDelay
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageFrame026E_off:
    rts

; @original StepStageFrame026E 6B:8B23
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three
; number blends, starts the wave's script, picks the frame the character shows, moves the health bar one step towards
; the health (with a sound each way), maps the stage banks and blends the two rows of the shown byte zField94 when it
; changed.
; HOW: StepStageFrameBody (stage_tick.c); this copy's health sounds are $0E and $4A; the bar's VRAM address routine is
; SetVramAddresses.
; Entry: X and Y as the blends take them; V as the caller left it. Exit: as the last step left it.
StepStageFrame026E:
.a8
.i8
    lda OBJ_FRAME+87
    beq StepStageFrame026E_off
    BBS_KEEP 1, <zPaused, StepStageFrame026E_at0
    lda StageSequenceDelay
    beq StepStageFrame026E_at1
    dec StageSequenceDelay
    bne StepStageFrame026E_at1
    SMB_KEEP 1, <zPaused
StepStageFrame026E_at0:
    CALL StepStageSequence026E
    bra StepStageFrame026E_at2
StepStageFrame026E_at1:
    CALL BlendStageStockRows026F
    CALL BlendStageScoreAddRows026F
    CALL BlendStageScoreRows026F
StepStageFrame026E_at2:
    CALL StageScriptByWave026E
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameTablesCensus026E,x
    ldx <zCharacter
    beq StepStageFrame026E_at3
    cmp #$0D
    beq StepStageFrame026E_at4
    cmp #$11
    bne StepStageFrame026E_at3
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrame026E_at3
StepStageFrame026E_at4:
    lda #$72
StepStageFrame026E_at3:
    sta OBJ_FRAME+86
    lda <zPlayerHealth
    cmp <zField99
    beq StepStageFrame026E_at5
    bcs StepStageFrame026E_at6
    lda <zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec <zField99
    bra StepStageFrame026E_x0
StepStageFrame026E_at6:
    BBR_KEEP 5, <zField8E, StepStageFrame026E_at7
    BBS_KEEP 6, <zField8E, StepStageFrame026E_at7
    lda #$0E
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrame026E_at7:
    inc <zField99
    lda <zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrame026E_at8
StepStageFrame026E_at5:
    SMB_KEEP 5, <zField8E
StepStageFrame026E_x0:
    BBR_KEEP 6, <zField8E, StepStageFrame026E_at8
    RMB_KEEP 6, <zField8E
    lda #$4A
    CALL VecSoundCommand
StepStageFrame026E_at8:
    CALL MapStageBanksAt9307
    stz StageBlendOn
    lda <zField94
    cmp <zField95
    beq StepStageFrame026E_at9
    sta <zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows026E
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows026E
StepStageFrame026E_at9:
    BBS_KEEP 2, <zField8E, StepStageFrame026E_at10
    rts
StepStageFrame026E_at10:
    JUMP RunStageGaugeFromFrameB026E

; ---- the stage program at sector 031E (run at 6B:8800) ----
; Entry records of the sections: the words at 6B:9E3F (the pointers to the 14-byte records from 6B:9E41).
StageEntryRecords031E:
    .addr StageEntryData031E
StageEntryData031E:                    ; 6B:9E41, the records
    .byte $00, $00, $00, $00, $10, $08, $00, $02
    .byte $00, $00, $20, $BA, $0D, $00
LoadStageEntryXLoAdds031E:                    ; 6B:89E8, the X low byte added for the second character by OBJ_STATE - 5
    .byte $F8, $08, $08, $F8
EffectSecondSetUpCensus031E:                    ; 6B:8889, not zero when the raster effect has a second set-up, by effect
    .byte $00, $00, $00, $01, $00, $01, $01, $01
    .byte $01, $01, $01, $00, $01, $01, $01, $01
    .byte $01, $01, $00, $00, $00, $01, $01, $00
    .byte $01
StageObjectRecords031E:                    ; 6B:9E4F, four bytes by section: the stream place (2), the axis, clear the flags
    .byte $E1, $AA, $00, $01
StageStreamBankOffset031E:                    ; 6B:AD12, the second bank pair's offset above the RAM base bank
    .byte $28
StepStageFrameTablesCensus031E:                    ; 6B:8BCF, slot $56's sprite frame by zField93
    .byte $00, $00, $0E, $11, $0F, $0D, $10, $13
    .byte $12

; @original InitStage031E 6B:88A2
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, maps the
; object bank and runs the overlay's set-up at $A8EC; when the section's effect byte has a second set-up, clears and
; loads again and runs the one at $A94D; then clears the scroll state once more and runs on into the entry loader.
; HOW: InitStageBody (stage_init.c) with this copy's return addresses and tables.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
InitStage031E:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStage031E_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStage031E_at0:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    jsr LoadStageEntry031E
    pla
    sta <zField8E
    CALL MapOverlayBank7At80A0
    CALL StageOverlayWindow_8EC
    ldy <zRasterEffect
    lda EffectSecondSetUpCensus031E,y
    bne :+
    brl InitStage031E_at1
:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    lda <zField8E
    pha
    jsr LoadStageEntry031E
    pla
    sta <zField8E
    CALL StageOverlayWindow_94D
InitStage031E_at1:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B

; @original LoadStageEntry031E 6B:8908
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and
; limits, the player's start position and the raster effect.
; HOW: LoadStageEntryBody (stage_entry.c); this copy's table of section records is at $9E3F, its character offsets at.
; $89E8. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers
; zTemp00-01.
LoadStageEntry031E:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecords031E,y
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
    BBR_KEEP 1, <zField8E, LoadStageEntry031E_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntry031E_at1
LoadStageEntry031E_at0:
    lda (<zTemp00),y
    bne LoadStageEntry031E_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntry031E_at3
LoadStageEntry031E_at2:
    iny
    sta OBJ_X
LoadStageEntry031E_at3:
    lda (<zTemp00),y
    iny
    sta OBJ_Y
    stz OBJ_Y+1
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntry031E_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntry031E_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntry031E_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryXLoAdds031E,x
    sta OBJ_X
LoadStageEntry031E_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntry031E_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntry031E_at5
LoadStageEntry031E_at4:
    iny
LoadStageEntry031E_at5:
    rts

; @original StageScrollStep031E 6B:89EC
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base bank and the second at the
; offset the overlay keeps (the byte at $AD12), into MPR5 and MPR6, then steps the stream with the scroll.
; HOW: ScrollStepBody (stage_scroll.c).
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStep031E:
.a8
.i8
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset031E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamScrollStep
    rts

; @original SetUpStageObjects031E 6B:8A15
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the
; section's record, clears the event flags when the record says to, maps the object banks, walks the whole stream once,
; and runs the first frame of objects.
; HOW: SetUpObjectsBody (stage_objects.c); this copy's section records are at $9E4F; the tail jump goes to $8A05. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageObjectRecords031E, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects031E:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7At80A0
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageObjectRecords031E,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageObjectRecords031E+2,y
    sta LevelAxis
    lda StageObjectRecords031E+3,y
    beq SetUpStageObjects031E_at0
    ldx #$1F
SetUpStageObjects031E_at1:
    stz EventFlags,x
    dex
    bpl SetUpStageObjects031E_at1
SetUpStageObjects031E_at0:
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset031E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects026E

; @original SpawnStageObjectsRows01031E 6B:8B09
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Puts the stage's first two spawn rows in their slots, clears two stage state bytes (one to $C0), clears
; bit 5 of zField8E and starts list channel 4 with list $65.
; HOW: SpawnFirstPairBody (stage_spawn.c); the spawn code is SpawnStageObjectLong's.
; Entry: nothing. Exit: A 2, X 4, Y the second row's slot, N 0, Z 0. C and V as the spawn left them.
SpawnStageObjectsRows01031E:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObject031F
    inx
    CALL SpawnStageObject031F
    stz StageShownStock
    lda #$C0
    sta StageSequenceDelay
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageFrame031E_off:
    rts

; @original StepStageFrame031E 6B:8B23
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three
; number blends, starts the wave's script, picks the frame the character shows, moves the health bar one step towards
; the health (with a sound each way), maps the stage banks and blends the two rows of the shown byte zField94 when it
; changed.
; HOW: StepStageFrameBody (stage_tick.c); this copy's health sounds are $0E and $4A; the bar's VRAM address routine is
; SetVramAddressesLong.
; Entry: X and Y as the blends take them; V as the caller left it. Exit: as the last step left it.
StepStageFrame031E:
.a8
.i8
    lda OBJ_FRAME+87
    beq StepStageFrame031E_off
    BBS_KEEP 1, <zPaused, StepStageFrame031E_at0
    lda StageSequenceDelay
    beq StepStageFrame031E_at1
    dec StageSequenceDelay
    bne StepStageFrame031E_at1
    SMB_KEEP 1, <zPaused
StepStageFrame031E_at0:
    CALL StepStageSequence031E
    bra StepStageFrame031E_at2
StepStageFrame031E_at1:
    CALL BlendStageStockRows031F
    CALL BlendStageScoreAddRows031F
    CALL BlendStageScoreRows031F
StepStageFrame031E_at2:
    CALL StageScriptByWave026E
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameTablesCensus031E,x
    ldx <zCharacter
    beq StepStageFrame031E_at3
    cmp #$0D
    beq StepStageFrame031E_at4
    cmp #$11
    bne StepStageFrame031E_at3
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrame031E_at3
StepStageFrame031E_at4:
    lda #$72
StepStageFrame031E_at3:
    sta OBJ_FRAME+86
    lda <zPlayerHealth
    cmp <zField99
    beq StepStageFrame031E_at5
    bcs StepStageFrame031E_at6
    lda <zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec <zField99
    bra StepStageFrame031E_x0
StepStageFrame031E_at6:
    BBR_KEEP 5, <zField8E, StepStageFrame031E_at7
    BBS_KEEP 6, <zField8E, StepStageFrame031E_at7
    lda #$0E
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrame031E_at7:
    inc <zField99
    lda <zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrame031E_at8
StepStageFrame031E_at5:
    SMB_KEEP 5, <zField8E
StepStageFrame031E_x0:
    BBR_KEEP 6, <zField8E, StepStageFrame031E_at8
    RMB_KEEP 6, <zField8E
    lda #$4A
    CALL VecSoundCommand
StepStageFrame031E_at8:
    CALL MapStageBanksAt95E8
    stz StageBlendOn
    lda <zField94
    cmp <zField95
    beq StepStageFrame031E_at9
    sta <zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows026E
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows026E
StepStageFrame031E_at9:
    BBS_KEEP 2, <zField8E, StepStageFrame031E_at10
    rts
StepStageFrame031E_at10:
    JUMP RunStageGaugeFromFrameB031E

; ---- the stage program at sector 043E (run at 6B:8800) ----
; Entry records of the sections: the words at 6B:9F02 (the pointers to the 14-byte records from 6B:9F06).
StageEntryRecords043E:
    .addr StageEntryData043E, StageEntryData043E+$E
StageEntryData043E:                    ; 6B:9F06, the records
    .byte $00, $01, $00, $00, $01, $10, $00, $00
    .byte $00, $01, $20, $9A, $00, $00, $01, $00
    .byte $00, $00, $11, $08, $01, $02, $00, $00
    .byte $20, $9A, $11, $00
LoadStageEntryXLoAdds043E:                    ; 6B:89E8, the X low byte added for the second character by OBJ_STATE - 5
    .byte $F8, $08, $08, $F8
EffectSecondSetUpCensus043E:                    ; 6B:8889, not zero when the raster effect has a second set-up, by effect
    .byte $00, $00, $00, $01, $00, $01, $01, $01
    .byte $01, $01, $01, $00, $01, $01, $01, $01
    .byte $01, $01, $00, $00, $00, $01, $01, $00
    .byte $01
StageObjectRecords043E:                    ; 6B:9F22, four bytes by section: the stream place (2), the axis, clear the flags
    .byte $29, $AB, $01, $01, $37, $AC, $00, $01
StageStreamBankOffset043E:                    ; 6B:AD1A, the second bank pair's offset above the RAM base bank
    .byte $00
StepStageFrameTablesCensus043E:                    ; 6B:8BCF, slot $56's sprite frame by zField93
    .byte $00, $00, $0E, $11, $0F, $0D, $10, $13
    .byte $12

; @original InitStage043E 6B:88A2
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, maps the
; object bank and runs the overlay's set-up at $A8EC; when the section's effect byte has a second set-up, clears and
; loads again and runs the one at $A94D; then clears the scroll state once more and runs on into the entry loader.
; HOW: InitStageBody (stage_init.c) with this copy's return addresses and tables.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
InitStage043E:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStage043E_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStage043E_at0:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    jsr LoadStageEntry043E
    pla
    sta <zField8E
    CALL MapOverlayBank7At80A0
    CALL StageOverlayWindow_8EC
    ldy <zRasterEffect
    lda EffectSecondSetUpCensus043E,y
    bne :+
    brl InitStage043E_at1
:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    lda <zField8E
    pha
    jsr LoadStageEntry043E
    pla
    sta <zField8E
    CALL StageOverlayWindow_94D
InitStage043E_at1:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B

; @original LoadStageEntry043E 6B:8908
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and
; limits, the player's start position and the raster effect.
; HOW: LoadStageEntryBody (stage_entry.c); this copy's table of section records is at $9F02, its character offsets at.
; $89E8. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers
; zTemp00-01.
LoadStageEntry043E:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecords043E,y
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
    BBR_KEEP 1, <zField8E, LoadStageEntry043E_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntry043E_at1
LoadStageEntry043E_at0:
    lda (<zTemp00),y
    bne LoadStageEntry043E_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntry043E_at3
LoadStageEntry043E_at2:
    iny
    sta OBJ_X
LoadStageEntry043E_at3:
    lda (<zTemp00),y
    iny
    sta OBJ_Y
    stz OBJ_Y+1
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntry043E_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntry043E_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntry043E_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryXLoAdds043E,x
    sta OBJ_X
LoadStageEntry043E_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntry043E_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntry043E_at5
LoadStageEntry043E_at4:
    iny
LoadStageEntry043E_at5:
    rts

; @original StageScrollStep043E 6B:89EC
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base bank and the second at the
; offset the overlay keeps (the byte at $AD1A), into MPR5 and MPR6, then steps the stream with the scroll.
; HOW: ScrollStepBody (stage_scroll.c).
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStep043E:
.a8
.i8
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset043E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamScrollStep
    rts

; @original SetUpStageObjects043E 6B:8A15
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the
; section's record, clears the event flags when the record says to, maps the object banks, walks the whole stream once,
; and runs the first frame of objects.
; HOW: SetUpObjectsBody (stage_objects.c); this copy's section records are at $9F22; the tail jump goes to $8A05. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageObjectRecords043E, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects043E:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7At80A0
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageObjectRecords043E,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageObjectRecords043E+2,y
    sta LevelAxis
    lda StageObjectRecords043E+3,y
    beq SetUpStageObjects043E_at0
    ldx #$1F
SetUpStageObjects043E_at1:
    stz EventFlags,x
    dex
    bpl SetUpStageObjects043E_at1
SetUpStageObjects043E_at0:
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset043E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects026E

; @original SpawnStageObjectsRows01043E 6B:8B09
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Puts the stage's first two spawn rows in their slots, clears two stage state bytes (one to $C0), clears
; bit 5 of zField8E and starts list channel 4 with list $65.
; HOW: SpawnFirstPairBody (stage_spawn.c); the spawn code is SpawnStageObjectLong's.
; Entry: nothing. Exit: A 2, X 4, Y the second row's slot, N 0, Z 0. C and V as the spawn left them.
SpawnStageObjectsRows01043E:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObject031F
    inx
    CALL SpawnStageObject031F
    stz StageShownStock
    lda #$C0
    sta StageSequenceDelay
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageFrame043E_off:
    rts

; @original StepStageFrame043E 6B:8B23
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three
; number blends, starts the wave's script, picks the frame the character shows, moves the health bar one step towards
; the health (with a sound each way), maps the stage banks and blends the two rows of the shown byte zField94 when it
; changed.
; HOW: StepStageFrameBody (stage_tick.c); this copy's health sounds are $0E and $4A; the bar's VRAM address routine is
; SetVramAddressesLong.
; Entry: X and Y as the blends take them; V as the caller left it. Exit: as the last step left it.
StepStageFrame043E:
.a8
.i8
    lda OBJ_FRAME+87
    beq StepStageFrame043E_off
    BBS_KEEP 1, <zPaused, StepStageFrame043E_at0
    lda StageSequenceDelay
    beq StepStageFrame043E_at1
    dec StageSequenceDelay
    bne StepStageFrame043E_at1
    SMB_KEEP 1, <zPaused
StepStageFrame043E_at0:
    CALL StepStageSequence031E
    bra StepStageFrame043E_at2
StepStageFrame043E_at1:
    CALL BlendStageStockRows031F
    CALL BlendStageScoreAddRows031F
    CALL BlendStageScoreRows031F
StepStageFrame043E_at2:
    CALL StageScriptByWave026E
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameTablesCensus043E,x
    ldx <zCharacter
    beq StepStageFrame043E_at3
    cmp #$0D
    beq StepStageFrame043E_at4
    cmp #$11
    bne StepStageFrame043E_at3
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrame043E_at3
StepStageFrame043E_at4:
    lda #$72
StepStageFrame043E_at3:
    sta OBJ_FRAME+86
    lda <zPlayerHealth
    cmp <zField99
    beq StepStageFrame043E_at5
    bcs StepStageFrame043E_at6
    lda <zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec <zField99
    bra StepStageFrame043E_x0
StepStageFrame043E_at6:
    BBR_KEEP 5, <zField8E, StepStageFrame043E_at7
    BBS_KEEP 6, <zField8E, StepStageFrame043E_at7
    lda #$0E
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrame043E_at7:
    inc <zField99
    lda <zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrame043E_at8
StepStageFrame043E_at5:
    SMB_KEEP 5, <zField8E
StepStageFrame043E_x0:
    BBR_KEEP 6, <zField8E, StepStageFrame043E_at8
    RMB_KEEP 6, <zField8E
    lda #$4A
    CALL VecSoundCommand
StepStageFrame043E_at8:
    CALL MapStageBanksAt95E8
    stz StageBlendOn
    lda <zField94
    cmp <zField95
    beq StepStageFrame043E_at9
    sta <zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows026E
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows026E
StepStageFrame043E_at9:
    BBS_KEEP 2, <zField8E, StepStageFrame043E_at10
    rts
StepStageFrame043E_at10:
    JUMP RunStageGaugeFromFrameB031E

; ---- the stage program at sector 064E (run at 6B:8800) ----
; Entry records of the sections: the words at 6B:9D8E (the pointers to the 14-byte records from 6B:9DA4).
StageEntryRecords064E:
    .addr StageEntryData064E, StageEntryData064E+$E, StageEntryData064E+$1C, StageEntryData064E+$2A, StageEntryData064E+$38, StageEntryData064E+$46, StageEntryData064E+$54, StageEntryData064E+$62
    .addr StageEntryData064E+$62, StageEntryData064E+$62, StageEntryData064E+$70
StageEntryData064E:                    ; 6B:9DA4, the records
    .byte $00, $00, $00, $00, $0A, $08, $00, $07
    .byte $00, $00, $20, $5A, $06, $00, $00, $00
    .byte $00, $00, $0B, $08, $00, $07, $00, $00
    .byte $20, $5A, $07, $00, $06, $02, $D0, $00
    .byte $0C, $08, $00, $07, $02, $02, $80, $0A
    .byte $08, $01, $06, $00, $F0, $00, $0B, $08
    .byte $00, $07, $00, $00, $80, $CA, $07, $00
    .byte $00, $02, $00, $00, $0C, $08, $00, $07
    .byte $02, $02, $20, $5A, $08, $00, $00, $00
    .byte $1F, $00, $0B, $08, $00, $07, $00, $00
    .byte $80, $CA, $07, $01, $00, $02, $3F, $00
    .byte $0C, $08, $00, $07, $02, $02, $80, $0A
    .byte $08, $00, $00, $02, $00, $00, $0C, $08
    .byte $00, $07, $02, $02, $00, $0A, $08, $FF
    .byte $0D, $04, $00, $00, $0C, $08, $00, $0D
    .byte $00, $00, $D8, $86, $08, $01
LoadStageEntryXLoAdds064E:                    ; 6B:89E8, the X low byte added for the second character by OBJ_STATE - 5
    .byte $F8, $08, $08, $F8
EffectSecondSetUpCensus064E:                    ; 6B:8889, not zero when the raster effect has a second set-up, by effect
    .byte $00, $00, $00, $01, $00, $01, $01, $01
    .byte $01, $01, $01, $00, $01, $01, $01, $01
    .byte $01, $01, $00, $00, $00, $01, $01, $00
    .byte $01
StageObjectRecords064E:                    ; 6B:9E22, four bytes by section: the stream place (2), the axis, clear the flags
    .byte $AA, $B5, $00, $01, $70, $B8, $00, $01
    .byte $A0, $BA, $00, $00, $70, $B8, $00, $00
    .byte $D4, $BD, $00, $01, $FE, $BB, $00, $00
    .byte $D4, $BD, $00, $00, $A0, $BA, $00, $00
    .byte $D4, $BD, $00, $00, $76, $B7, $00, $00
    .byte $16, $BF, $00, $00
StageStreamBankOffset064E:                    ; 6B:AD82, the second bank pair's offset above the RAM base bank
    .byte $03
StepStageFrameTablesCensus064E:                    ; 6B:8BCF, slot $56's sprite frame by zField93
    .byte $00, $00, $0E, $11, $0F, $0D, $10, $13
    .byte $12

; @original InitStage064E 6B:88A2
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, maps the
; object bank and runs the overlay's set-up at $A8EC; when the section's effect byte has a second set-up, clears and
; loads again and runs the one at $A94D; then clears the scroll state once more and runs on into the entry loader.
; HOW: InitStageBody (stage_init.c) with this copy's return addresses and tables.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
InitStage064E:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStage064E_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStage064E_at0:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    jsr LoadStageEntry064E
    pla
    sta <zField8E
    CALL MapOverlayBank7At80A0
    CALL StageOverlayWindow_8EC
    ldy <zRasterEffect
    lda EffectSecondSetUpCensus064E,y
    bne :+
    brl InitStage064E_at1
:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    lda <zField8E
    pha
    jsr LoadStageEntry064E
    pla
    sta <zField8E
    CALL StageOverlayWindow_94D
InitStage064E_at1:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B

; @original LoadStageEntry064E 6B:8908
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and
; limits, the player's start position and the raster effect.
; HOW: LoadStageEntryBody (stage_entry.c); this copy's table of section records is at $9D8E, its character offsets at.
; $89E8. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers
; zTemp00-01.
LoadStageEntry064E:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecords064E,y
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
    BBR_KEEP 1, <zField8E, LoadStageEntry064E_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntry064E_at1
LoadStageEntry064E_at0:
    lda (<zTemp00),y
    bne LoadStageEntry064E_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntry064E_at3
LoadStageEntry064E_at2:
    iny
    sta OBJ_X
LoadStageEntry064E_at3:
    lda (<zTemp00),y
    iny
    sta OBJ_Y
    stz OBJ_Y+1
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntry064E_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntry064E_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntry064E_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryXLoAdds064E,x
    sta OBJ_X
LoadStageEntry064E_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntry064E_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntry064E_at5
LoadStageEntry064E_at4:
    iny
LoadStageEntry064E_at5:
    rts

; @original StageScrollStep064E 6B:89EC
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base bank and the second at the
; offset the overlay keeps (the byte at $AD82), into MPR5 and MPR6, then steps the stream with the scroll.
; HOW: ScrollStepBody (stage_scroll.c).
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStep064E:
.a8
.i8
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset064E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamScrollStep
    rts

; @original SetUpStageObjects064E 6B:8A15
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the
; section's record, clears the event flags when the record says to, maps the object banks, walks the whole stream once,
; and runs the first frame of objects.
; HOW: SetUpObjectsBody (stage_objects.c); this copy's section records are at $9E22; the tail jump goes to $8A05. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageObjectRecords064E, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects064E:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7At80A0
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageObjectRecords064E,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageObjectRecords064E+2,y
    sta LevelAxis
    lda StageObjectRecords064E+3,y
    beq SetUpStageObjects064E_at0
    ldx #$1F
SetUpStageObjects064E_at1:
    stz EventFlags,x
    dex
    bpl SetUpStageObjects064E_at1
SetUpStageObjects064E_at0:
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset064E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects026E

; @original SpawnStageObjectsRows01064E 6B:8B09
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Puts the stage's first two spawn rows in their slots, clears two stage state bytes (one to $C0), clears
; bit 5 of zField8E and starts list channel 4 with list $65.
; HOW: SpawnFirstPairBody (stage_spawn.c); the spawn code is SpawnStageObject's.
; Entry: nothing. Exit: A 2, X 4, Y the second row's slot, N 0, Z 0. C and V as the spawn left them.
SpawnStageObjectsRows01064E:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObject026F
    inx
    CALL SpawnStageObject026F
    stz StageShownStock
    lda #$C0
    sta StageSequenceDelay
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageFrame064E_off:
    rts

; @original StepStageFrame064E 6B:8B23
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three
; number blends, starts the wave's script, picks the frame the character shows, moves the health bar one step towards
; the health (with a sound each way), maps the stage banks and blends the two rows of the shown byte zField94 when it
; changed.
; HOW: StepStageFrameBody (stage_tick.c); this copy's health sounds are $0E and $4A; the bar's VRAM address routine is
; SetVramAddresses.
; Entry: X and Y as the blends take them; V as the caller left it. Exit: as the last step left it.
StepStageFrame064E:
.a8
.i8
    lda OBJ_FRAME+87
    beq StepStageFrame064E_off
    BBS_KEEP 1, <zPaused, StepStageFrame064E_at0
    lda StageSequenceDelay
    beq StepStageFrame064E_at1
    dec StageSequenceDelay
    bne StepStageFrame064E_at1
    SMB_KEEP 1, <zPaused
StepStageFrame064E_at0:
    CALL StepStageSequence026E
    bra StepStageFrame064E_at2
StepStageFrame064E_at1:
    CALL BlendStageStockRows026F
    CALL BlendStageScoreAddRows026F
    CALL BlendStageScoreRows026F
StepStageFrame064E_at2:
    CALL StageScriptByWave026E
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameTablesCensus064E,x
    ldx <zCharacter
    beq StepStageFrame064E_at3
    cmp #$0D
    beq StepStageFrame064E_at4
    cmp #$11
    bne StepStageFrame064E_at3
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrame064E_at3
StepStageFrame064E_at4:
    lda #$72
StepStageFrame064E_at3:
    sta OBJ_FRAME+86
    lda <zPlayerHealth
    cmp <zField99
    beq StepStageFrame064E_at5
    bcs StepStageFrame064E_at6
    lda <zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec <zField99
    bra StepStageFrame064E_x0
StepStageFrame064E_at6:
    BBR_KEEP 5, <zField8E, StepStageFrame064E_at7
    BBS_KEEP 6, <zField8E, StepStageFrame064E_at7
    lda #$0E
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrame064E_at7:
    inc <zField99
    lda <zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrame064E_at8
StepStageFrame064E_at5:
    SMB_KEEP 5, <zField8E
StepStageFrame064E_x0:
    BBR_KEEP 6, <zField8E, StepStageFrame064E_at8
    RMB_KEEP 6, <zField8E
    lda #$4A
    CALL VecSoundCommand
StepStageFrame064E_at8:
    CALL MapStageBanksAt9307
    stz StageBlendOn
    lda <zField94
    cmp <zField95
    beq StepStageFrame064E_at9
    sta <zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows026E
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows026E
StepStageFrame064E_at9:
    BBS_KEEP 2, <zField8E, StepStageFrame064E_at10
    rts
StepStageFrame064E_at10:
    JUMP RunStageGaugeFromFrameB026E

; ---- the stage program at sector 10DE (run at 6B:8800) ----
; Entry records of the sections: the words at 6B:9EF0 (the pointers to the 14-byte records from 6B:9EF4).
StageEntryRecords10DE:
    .addr StageEntryData10DE, StageEntryData10DE+$E
StageEntryData10DE:                    ; 6B:9EF4, the records
    .byte $00, $00, $00, $00, $00, $08, $00, $02
    .byte $00, $00, $20, $BA, $00, $00, $03, $00
    .byte $00, $00, $0D, $08, $03, $04, $00, $00
    .byte $20, $B2, $00, $00
LoadStageEntryXLoAdds10DE:                    ; 6B:89E8, the X low byte added for the second character by OBJ_STATE - 5
    .byte $F8, $08, $08, $F8
EffectSecondSetUpCensus10DE:                    ; 6B:8889, not zero when the raster effect has a second set-up, by effect
    .byte $00, $00, $00, $01, $00, $01, $01, $01
    .byte $01, $01, $01, $00, $01, $01, $01, $01
    .byte $01, $01, $00, $00, $00, $01, $01, $00
    .byte $01
StageObjectRecords10DE:                    ; 6B:9F10, four bytes by section: the stream place (2), the axis, clear the flags
    .byte $A8, $AE, $00, $01, $FF, $FF, $FF, $FF
StageStreamBankOffset10DE:                    ; 6B:AE5B, the second bank pair's offset above the RAM base bank
    .byte $E2
StepStageFrameTablesCensus10DE:                    ; 6B:8BCF, slot $56's sprite frame by zField93
    .byte $00, $00, $0E, $11, $0F, $0D, $10, $13
    .byte $12

; @original InitStage10DE 6B:88A2
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, maps the
; object bank and runs the overlay's set-up at $A8EC; when the section's effect byte has a second set-up, clears and
; loads again and runs the one at $A94D; then clears the scroll state once more and runs on into the entry loader.
; HOW: InitStageBody (stage_init.c) with this copy's return addresses and tables.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
InitStage10DE:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStage10DE_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStage10DE_at0:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    jsr LoadStageEntry10DE
    pla
    sta <zField8E
    CALL MapOverlayBank7At80A0
    CALL StageOverlayWindow_8EC
    ldy <zRasterEffect
    lda EffectSecondSetUpCensus10DE,y
    bne :+
    brl InitStage10DE_at1
:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    lda <zField8E
    pha
    jsr LoadStageEntry10DE
    pla
    sta <zField8E
    CALL StageOverlayWindow_94D
InitStage10DE_at1:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B

; @original LoadStageEntry10DE 6B:8908
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and
; limits, the player's start position and the raster effect.
; HOW: LoadStageEntryBody (stage_entry.c); this copy's table of section records is at $9EF0, its character offsets at.
; $89E8. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers
; zTemp00-01.
LoadStageEntry10DE:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecords10DE,y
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
    BBR_KEEP 1, <zField8E, LoadStageEntry10DE_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntry10DE_at1
LoadStageEntry10DE_at0:
    lda (<zTemp00),y
    bne LoadStageEntry10DE_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntry10DE_at3
LoadStageEntry10DE_at2:
    iny
    sta OBJ_X
LoadStageEntry10DE_at3:
    lda (<zTemp00),y
    iny
    sta OBJ_Y
    stz OBJ_Y+1
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntry10DE_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntry10DE_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntry10DE_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryXLoAdds10DE,x
    sta OBJ_X
LoadStageEntry10DE_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntry10DE_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntry10DE_at5
LoadStageEntry10DE_at4:
    iny
LoadStageEntry10DE_at5:
    rts

; @original StageScrollStep10DE 6B:89EC
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base bank and the second at the
; offset the overlay keeps (the byte at $AE5B), into MPR5 and MPR6, then steps the stream with the scroll.
; HOW: ScrollStepBody (stage_scroll.c).
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStep10DE:
.a8
.i8
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset10DE
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamScrollStep
    rts

; @original SetUpStageObjects10DE 6B:8A15
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the
; section's record, clears the event flags when the record says to, maps the object banks, walks the whole stream once,
; and runs the first frame of objects.
; HOW: SetUpObjectsBody (stage_objects.c); this copy's section records are at $9F10; the tail jump goes to $8A05. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageObjectRecords10DE, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects10DE:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7At80A0
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageObjectRecords10DE,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageObjectRecords10DE+2,y
    sta LevelAxis
    lda StageObjectRecords10DE+3,y
    beq SetUpStageObjects10DE_at0
    ldx #$1F
SetUpStageObjects10DE_at1:
    stz EventFlags,x
    dex
    bpl SetUpStageObjects10DE_at1
SetUpStageObjects10DE_at0:
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset10DE
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects026E

; @original SpawnStageObjectsRows0110DE 6B:8B09
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Puts the stage's first two spawn rows in their slots, clears two stage state bytes (one to $C0), clears
; bit 5 of zField8E and starts list channel 4 with list $65.
; HOW: SpawnFirstPairBody (stage_spawn.c); the spawn code is SpawnStageObjectLong's.
; Entry: nothing. Exit: A 2, X 4, Y the second row's slot, N 0, Z 0. C and V as the spawn left them.
SpawnStageObjectsRows0110DE:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObject031F
    inx
    CALL SpawnStageObject031F
    stz StageShownStock
    lda #$C0
    sta StageSequenceDelay
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageFrame10DE_off:
    rts

; @original StepStageFrame10DE 6B:8B23
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three
; number blends, starts the wave's script, picks the frame the character shows, moves the health bar one step towards
; the health (with a sound each way), maps the stage banks and blends the two rows of the shown byte zField94 when it
; changed.
; HOW: StepStageFrameBody (stage_tick.c); this copy's health sounds are $0E and $4A; the bar's VRAM address routine is
; SetVramAddressesLong.
; Entry: X and Y as the blends take them; V as the caller left it. Exit: as the last step left it.
StepStageFrame10DE:
.a8
.i8
    lda OBJ_FRAME+87
    beq StepStageFrame10DE_off
    BBS_KEEP 1, <zPaused, StepStageFrame10DE_at0
    lda StageSequenceDelay
    beq StepStageFrame10DE_at1
    dec StageSequenceDelay
    bne StepStageFrame10DE_at1
    SMB_KEEP 1, <zPaused
StepStageFrame10DE_at0:
    CALL StepStageSequence031E
    bra StepStageFrame10DE_at2
StepStageFrame10DE_at1:
    CALL BlendStageStockRows031F
    CALL BlendStageScoreAddRows031F
    CALL BlendStageScoreRows031F
StepStageFrame10DE_at2:
    CALL StageScriptByWave026E
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameTablesCensus10DE,x
    ldx <zCharacter
    beq StepStageFrame10DE_at3
    cmp #$0D
    beq StepStageFrame10DE_at4
    cmp #$11
    bne StepStageFrame10DE_at3
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrame10DE_at3
StepStageFrame10DE_at4:
    lda #$72
StepStageFrame10DE_at3:
    sta OBJ_FRAME+86
    lda <zPlayerHealth
    cmp <zField99
    beq StepStageFrame10DE_at5
    bcs StepStageFrame10DE_at6
    lda <zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec <zField99
    bra StepStageFrame10DE_x0
StepStageFrame10DE_at6:
    BBR_KEEP 5, <zField8E, StepStageFrame10DE_at7
    BBS_KEEP 6, <zField8E, StepStageFrame10DE_at7
    lda #$0E
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrame10DE_at7:
    inc <zField99
    lda <zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrame10DE_at8
StepStageFrame10DE_at5:
    SMB_KEEP 5, <zField8E
StepStageFrame10DE_x0:
    BBR_KEEP 6, <zField8E, StepStageFrame10DE_at8
    RMB_KEEP 6, <zField8E
    lda #$4A
    CALL VecSoundCommand
StepStageFrame10DE_at8:
    CALL MapStageBanksAt95E8
    stz StageBlendOn
    lda <zField94
    cmp <zField95
    beq StepStageFrame10DE_at9
    sta <zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows026E
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows026E
StepStageFrame10DE_at9:
    BBS_KEEP 2, <zField8E, StepStageFrame10DE_at10
    rts
StepStageFrame10DE_at10:
    JUMP RunStageGaugeFromFrameB031E

; ---- the stage program at sector 122E (run at 6B:8800) ----
; Entry records of the sections: the words at 6B:9D08 (the pointers to the 14-byte records from 6B:9D30).
StageEntryRecords122E:
    .addr StageEntryData122E, StageEntryData122E+$E, StageEntryData122E+$1C, StageEntryData122E+$2A, StageEntryData122E+$38, StageEntryData122E+$46, StageEntryData122E+$54, StageEntryData122E+$62
    .addr StageEntryData122E+$70, StageEntryData122E+$7E, StageEntryData122E+$8C, StageEntryData122E+$9A, StageEntryData122E+$A8, StageEntryData122E+$B6, StageEntryData122E+$C4, StageEntryData122E+$D2
    .addr StageEntryData122E+$E0, StageEntryData122E+$EE, StageEntryData122E+$FC, StageEntryData122E+$10A
StageEntryData122E:                    ; 6B:9D30, the records
    .byte $0A, $00, $00, $00, $19, $08, $01, $0A
    .byte $00, $00, $E0, $8A, $10, $01, $04, $04
    .byte $00, $00, $18, $08, $04, $04, $02, $04
    .byte $E0, $6A, $00, $01, $05, $02, $00, $00
    .byte $18, $08, $05, $05, $02, $02, $10, $6A
    .byte $00, $00, $01, $01, $00, $00, $00, $08
    .byte $01, $01, $01, $01, $E0, $AA, $00, $01
    .byte $03, $02, $00, $00, $18, $08, $03, $03
    .byte $02, $04, $F0, $5A, $00, $01, $04, $02
    .byte $00, $00, $18, $08, $04, $04, $02, $04
    .byte $10, $5A, $00, $00, $02, $04, $00, $00
    .byte $18, $8E, $02, $02, $01, $04, $F0, $8A
    .byte $00, $01, $01, $04, $00, $00, $18, $08
    .byte $01, $01, $04, $04, $F0, $8A, $00, $01
    .byte $02, $04, $00, $00, $18, $8E, $02, $02
    .byte $01, $04, $18, $8A, $00, $00, $03, $04
    .byte $00, $00, $18, $08, $03, $03, $02, $04
    .byte $10, $8A, $00, $00, $07, $01, $00, $00
    .byte $00, $08, $05, $07, $01, $01, $E0, $6A
    .byte $00, $01, $07, $02, $00, $00, $00, $08
    .byte $01, $07, $02, $02, $80, $0A, $00, $01
    .byte $01, $04, $00, $00, $18, $08, $01, $01
    .byte $04, $04, $F0, $8A, $00, $01, $07, $02
    .byte $00, $00, $00, $08, $01, $07, $02, $02
    .byte $00, $0A, $00, $FF, $02, $01, $80, $00
    .byte $00, $08, $02, $04, $01, $01, $80, $CA
    .byte $00, $00, $04, $02, $00, $00, $18, $08
    .byte $04, $04, $02, $04, $E8, $6A, $00, $01
    .byte $04, $01, $00, $00, $00, $08, $02, $04
    .byte $01, $01, $C0, $CA, $00, $00, $04, $02
    .byte $20, $00, $00, $08, $01, $07, $02, $02
    .byte $80, $0A, $00, $01, $02, $02, $60, $00
    .byte $00, $08, $01, $07, $02, $02, $80, $0A
    .byte $00, $01, $07, $01, $00, $00, $00, $08
    .byte $05, $07, $01, $01, $A0, $CA, $00, $00
LoadStageEntryXLoAdds122E:                    ; 6B:89E8, the X low byte added for the second character by OBJ_STATE - 5
    .byte $F8, $08, $08, $F8
EffectSecondSetUpCensus122E:                    ; 6B:8889, not zero when the raster effect has a second set-up, by effect
    .byte $00, $00, $00, $01, $00, $01, $01, $01
    .byte $01, $01, $01, $00, $01, $01, $01, $01
    .byte $01, $01, $00, $00, $00, $01, $01, $00
    .byte $01
StageObjectRecords122E:                    ; 6B:9E48, four bytes by section: the stream place (2), the axis, clear the flags
    .byte $92, $B2, $00, $01, $86, $B4, $01, $01
    .byte $C6, $B5, $01, $00, $FA, $B8, $00, $00
    .byte $02, $B6, $01, $00, $86, $B4, $01, $00
    .byte $2E, $B7, $01, $00, $5A, $B8, $01, $00
    .byte $2E, $B7, $01, $00, $02, $B6, $01, $00
    .byte $FA, $B8, $00, $01, $26, $BA, $00, $00
    .byte $82, $B8, $01, $00, $26, $BA, $00, $00
    .byte $86, $B9, $00, $00, $86, $B4, $01, $00
    .byte $86, $B9, $00, $00, $26, $BA, $00, $00
    .byte $26, $BA, $00, $00, $FA, $B8, $00, $00
StageStreamBankOffset122E:                    ; 6B:AE33, the second bank pair's offset above the RAM base bank
    .byte $A7
StepStageFrameTablesCensus122E:                    ; 6B:8BCF, slot $56's sprite frame by zField93
    .byte $00, $00, $0E, $11, $0F, $0D, $10, $13
    .byte $12

; @original InitStage122E 6B:88A2
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, maps the
; object bank and runs the overlay's set-up at $A8EC; when the section's effect byte has a second set-up, clears and
; loads again and runs the one at $A94D; then clears the scroll state once more and runs on into the entry loader.
; HOW: InitStageBody (stage_init.c) with this copy's return addresses and tables.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
InitStage122E:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStage122E_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStage122E_at0:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    jsr LoadStageEntry122E
    pla
    sta <zField8E
    CALL MapOverlayBank7At80A0
    CALL StageOverlayWindow_8EC
    ldy <zRasterEffect
    lda EffectSecondSetUpCensus122E,y
    bne :+
    brl InitStage122E_at1
:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    lda <zField8E
    pha
    jsr LoadStageEntry122E
    pla
    sta <zField8E
    CALL StageOverlayWindow_94D
InitStage122E_at1:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B

; @original LoadStageEntry122E 6B:8908
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and
; limits, the player's start position and the raster effect.
; HOW: LoadStageEntryBody (stage_entry.c); this copy's table of section records is at $9D08, its character offsets at.
; $89E8. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers
; zTemp00-01.
LoadStageEntry122E:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecords122E,y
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
    BBR_KEEP 1, <zField8E, LoadStageEntry122E_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntry122E_at1
LoadStageEntry122E_at0:
    lda (<zTemp00),y
    bne LoadStageEntry122E_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntry122E_at3
LoadStageEntry122E_at2:
    iny
    sta OBJ_X
LoadStageEntry122E_at3:
    lda (<zTemp00),y
    iny
    sta OBJ_Y
    stz OBJ_Y+1
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntry122E_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntry122E_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntry122E_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryXLoAdds122E,x
    sta OBJ_X
LoadStageEntry122E_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntry122E_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntry122E_at5
LoadStageEntry122E_at4:
    iny
LoadStageEntry122E_at5:
    rts

; @original StageScrollStep122E 6B:89EC
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base bank and the second at the
; offset the overlay keeps (the byte at $AE33), into MPR5 and MPR6, then steps the stream with the scroll.
; HOW: ScrollStepBody (stage_scroll.c).
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStep122E:
.a8
.i8
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset122E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamScrollStep
    rts

; @original SetUpStageObjects122E 6B:8A15
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the
; section's record, clears the event flags when the record says to, maps the object banks, walks the whole stream once,
; and runs the first frame of objects.
; HOW: SetUpObjectsBody (stage_objects.c); this copy's section records are at $9E48; the tail jump goes to $8A05. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageObjectRecords122E, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects122E:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7At80A0
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageObjectRecords122E,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageObjectRecords122E+2,y
    sta LevelAxis
    lda StageObjectRecords122E+3,y
    beq SetUpStageObjects122E_at0
    ldx #$1F
SetUpStageObjects122E_at1:
    stz EventFlags,x
    dex
    bpl SetUpStageObjects122E_at1
SetUpStageObjects122E_at0:
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset122E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects026E

; @original SpawnStageObjectsRows01122E 6B:8B09
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Puts the stage's first two spawn rows in their slots, clears two stage state bytes (one to $C0), clears
; bit 5 of zField8E and starts list channel 4 with list $65.
; HOW: SpawnFirstPairBody (stage_spawn.c); the spawn code is SpawnStageObject's.
; Entry: nothing. Exit: A 2, X 4, Y the second row's slot, N 0, Z 0. C and V as the spawn left them.
SpawnStageObjectsRows01122E:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObject026F
    inx
    CALL SpawnStageObject026F
    stz StageShownStock
    lda #$C0
    sta StageSequenceDelay
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageFrame122E_off:
    rts

; @original StepStageFrame122E 6B:8B23
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three
; number blends, starts the wave's script, picks the frame the character shows, moves the health bar one step towards
; the health (with a sound each way), maps the stage banks and blends the two rows of the shown byte zField94 when it
; changed.
; HOW: StepStageFrameBody (stage_tick.c); this copy's health sounds are $0E and $4A; the bar's VRAM address routine is
; SetVramAddresses.
; Entry: X and Y as the blends take them; V as the caller left it. Exit: as the last step left it.
StepStageFrame122E:
.a8
.i8
    lda OBJ_FRAME+87
    beq StepStageFrame122E_off
    BBS_KEEP 1, <zPaused, StepStageFrame122E_at0
    lda StageSequenceDelay
    beq StepStageFrame122E_at1
    dec StageSequenceDelay
    bne StepStageFrame122E_at1
    SMB_KEEP 1, <zPaused
StepStageFrame122E_at0:
    CALL StepStageSequence026E
    bra StepStageFrame122E_at2
StepStageFrame122E_at1:
    CALL BlendStageStockRows026F
    CALL BlendStageScoreAddRows026F
    CALL BlendStageScoreRows026F
StepStageFrame122E_at2:
    CALL StageScriptByWave026E
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameTablesCensus122E,x
    ldx <zCharacter
    beq StepStageFrame122E_at3
    cmp #$0D
    beq StepStageFrame122E_at4
    cmp #$11
    bne StepStageFrame122E_at3
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrame122E_at3
StepStageFrame122E_at4:
    lda #$72
StepStageFrame122E_at3:
    sta OBJ_FRAME+86
    lda <zPlayerHealth
    cmp <zField99
    beq StepStageFrame122E_at5
    bcs StepStageFrame122E_at6
    lda <zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec <zField99
    bra StepStageFrame122E_x0
StepStageFrame122E_at6:
    BBR_KEEP 5, <zField8E, StepStageFrame122E_at7
    BBS_KEEP 6, <zField8E, StepStageFrame122E_at7
    lda #$0E
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrame122E_at7:
    inc <zField99
    lda <zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrame122E_at8
StepStageFrame122E_at5:
    SMB_KEEP 5, <zField8E
StepStageFrame122E_x0:
    BBR_KEEP 6, <zField8E, StepStageFrame122E_at8
    RMB_KEEP 6, <zField8E
    lda #$4A
    CALL VecSoundCommand
StepStageFrame122E_at8:
    CALL MapStageBanksAt9307
    stz StageBlendOn
    lda <zField94
    cmp <zField95
    beq StepStageFrame122E_at9
    sta <zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows026E
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows026E
StepStageFrame122E_at9:
    BBS_KEEP 2, <zField8E, StepStageFrame122E_at10
    rts
StepStageFrame122E_at10:
    JUMP RunStageGaugeFromFrameB026E

; ---- the stage program at sector 1A2E (run at 6B:8800) ----
; Entry records of the sections: the words at 6B:9D52 (the pointers to the 14-byte records from 6B:9D6A).
StageEntryRecords1A2E:
    .addr StageEntryData1A2E, StageEntryData1A2E+$E, StageEntryData1A2E+$1C, StageEntryData1A2E+$2A, StageEntryData1A2E+$38, StageEntryData1A2E+$46, StageEntryData1A2E+$54, StageEntryData1A2E+$62
    .addr StageEntryData1A2E+$70, StageEntryData1A2E+$7E, StageEntryData1A2E+$8C, StageEntryData1A2E+$9A
StageEntryData1A2E:                    ; 6B:9D6A, the records
    .byte $05, $03, $00, $00, $00, $08, $05, $09
    .byte $03, $03, $20, $8A, $00, $00, $08, $01
    .byte $00, $00, $08, $10, $03, $08, $03, $03
    .byte $A0, $CA, $02, $00, $06, $03, $00, $00
    .byte $00, $08, $05, $09, $03, $03, $80, $0A
    .byte $00, $01, $0A, $01, $00, $00, $1A, $10
    .byte $02, $0A, $00, $01, $E0, $AA, $00, $01
    .byte $05, $00, $00, $00, $09, $08, $00, $05
    .byte $00, $00, $E0, $AA, $05, $01, $00, $02
    .byte $00, $00, $00, $08, $00, $00, $02, $02
    .byte $00, $C2, $00, $FF, $00, $00, $00, $00
    .byte $09, $08, $00, $05, $00, $00, $00, $0A
    .byte $05, $FF, $00, $06, $00, $00, $01, $08
    .byte $00, $00, $03, $06, $F8, $AA, $00, $01
    .byte $01, $08, $00, $00, $00, $08, $01, $08
    .byte $08, $08, $3F, $CA, $00, $01, $00, $03
    .byte $00, $00, $01, $08, $00, $00, $03, $07
    .byte $1F, $0A, $00, $00, $01, $03, $00, $00
    .byte $01, $8A, $01, $01, $03, $06, $80, $10
    .byte $00, $FF, $05, $03, $00, $00, $00, $08
    .byte $05, $09, $03, $03, $80, $0A, $00, $FF
LoadStageEntryXLoAdds1A2E:                    ; 6B:89E8, the X low byte added for the second character by OBJ_STATE - 5
    .byte $F8, $08, $08, $F8
EffectSecondSetUpCensus1A2E:                    ; 6B:8889, not zero when the raster effect has a second set-up, by effect
    .byte $00, $00, $00, $01, $00, $01, $01, $01
    .byte $01, $01, $01, $00, $01, $01, $01, $01
    .byte $01, $01, $00, $00, $00, $01, $01, $00
    .byte $01
StageObjectRecords1A2E:                    ; 6B:9E12, four bytes by section: the stream place (2), the axis, clear the flags
    .byte $6A, $D8, $00, $01, $32, $D9, $00, $00
    .byte $6A, $D8, $00, $00, $04, $DA, $02, $01
    .byte $D0, $DB, $00, $01, $E8, $DC, $00, $00
    .byte $D0, $DB, $00, $00, $38, $DD, $01, $01
    .byte $E2, $DD, $00, $00, $38, $DD, $01, $00
    .byte $9E, $DB, $01, $01, $6A, $D8, $00, $00
StageStreamBankOffset1A2E:                    ; 6B:ADC9, the second bank pair's offset above the RAM base bank
    .byte $08
StepStageFrameTablesCensus1A2E:                    ; 6B:8BCF, slot $56's sprite frame by zField93
    .byte $00, $00, $0E, $11, $0F, $0D, $10, $13
    .byte $12

; @original InitStage1A2E 6B:88A2
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, maps the
; object bank and runs the overlay's set-up at $A8EC; when the section's effect byte has a second set-up, clears and
; loads again and runs the one at $A94D; then clears the scroll state once more and runs on into the entry loader.
; HOW: InitStageBody (stage_init.c) with this copy's return addresses and tables.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
InitStage1A2E:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStage1A2E_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStage1A2E_at0:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    jsr LoadStageEntry1A2E
    pla
    sta <zField8E
    CALL MapOverlayBank7At80A0
    CALL StageOverlayWindow_8EC
    ldy <zRasterEffect
    lda EffectSecondSetUpCensus1A2E,y
    bne :+
    brl InitStage1A2E_at1
:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    lda <zField8E
    pha
    jsr LoadStageEntry1A2E
    pla
    sta <zField8E
    CALL StageOverlayWindow_94D
InitStage1A2E_at1:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B

; @original LoadStageEntry1A2E 6B:8908
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and
; limits, the player's start position and the raster effect.
; HOW: LoadStageEntryBody (stage_entry.c); this copy's table of section records is at $9D52, its character offsets at.
; $89E8. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers
; zTemp00-01.
LoadStageEntry1A2E:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecords1A2E,y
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
    BBR_KEEP 1, <zField8E, LoadStageEntry1A2E_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntry1A2E_at1
LoadStageEntry1A2E_at0:
    lda (<zTemp00),y
    bne LoadStageEntry1A2E_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntry1A2E_at3
LoadStageEntry1A2E_at2:
    iny
    sta OBJ_X
LoadStageEntry1A2E_at3:
    lda (<zTemp00),y
    iny
    sta OBJ_Y
    stz OBJ_Y+1
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntry1A2E_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntry1A2E_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntry1A2E_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryXLoAdds1A2E,x
    sta OBJ_X
LoadStageEntry1A2E_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntry1A2E_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntry1A2E_at5
LoadStageEntry1A2E_at4:
    iny
LoadStageEntry1A2E_at5:
    rts

; @original StageScrollStep1A2E 6B:89EC
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base bank and the second at the
; offset the overlay keeps (the byte at $ADC9), into MPR5 and MPR6, then steps the stream with the scroll.
; HOW: ScrollStepBody (stage_scroll.c).
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStep1A2E:
.a8
.i8
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset1A2E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamScrollStep
    rts

; @original SetUpStageObjects1A2E 6B:8A15
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the
; section's record, clears the event flags when the record says to, maps the object banks, walks the whole stream once,
; and runs the first frame of objects.
; HOW: SetUpObjectsBody (stage_objects.c); this copy's section records are at $9E12; the tail jump goes to $8A05. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageObjectRecords1A2E, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects1A2E:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7At80A0
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageObjectRecords1A2E,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageObjectRecords1A2E+2,y
    sta LevelAxis
    lda StageObjectRecords1A2E+3,y
    beq SetUpStageObjects1A2E_at0
    ldx #$1F
SetUpStageObjects1A2E_at1:
    stz EventFlags,x
    dex
    bpl SetUpStageObjects1A2E_at1
SetUpStageObjects1A2E_at0:
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset1A2E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects026E

; @original SpawnStageObjectsRows011A2E 6B:8B09
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Puts the stage's first two spawn rows in their slots, clears two stage state bytes (one to $C0), clears
; bit 5 of zField8E and starts list channel 4 with list $65.
; HOW: SpawnFirstPairBody (stage_spawn.c); the spawn code is SpawnStageObject's.
; Entry: nothing. Exit: A 2, X 4, Y the second row's slot, N 0, Z 0. C and V as the spawn left them.
SpawnStageObjectsRows011A2E:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObject026F
    inx
    CALL SpawnStageObject026F
    stz StageShownStock
    lda #$C0
    sta StageSequenceDelay
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageFrame1A2E_off:
    rts

; @original StepStageFrame1A2E 6B:8B23
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three
; number blends, starts the wave's script, picks the frame the character shows, moves the health bar one step towards
; the health (with a sound each way), maps the stage banks and blends the two rows of the shown byte zField94 when it
; changed.
; HOW: StepStageFrameBody (stage_tick.c); this copy's health sounds are $0E and $4A; the bar's VRAM address routine is
; SetVramAddresses.
; Entry: X and Y as the blends take them; V as the caller left it. Exit: as the last step left it.
StepStageFrame1A2E:
.a8
.i8
    lda OBJ_FRAME+87
    beq StepStageFrame1A2E_off
    BBS_KEEP 1, <zPaused, StepStageFrame1A2E_at0
    lda StageSequenceDelay
    beq StepStageFrame1A2E_at1
    dec StageSequenceDelay
    bne StepStageFrame1A2E_at1
    SMB_KEEP 1, <zPaused
StepStageFrame1A2E_at0:
    CALL StepStageSequence026E
    bra StepStageFrame1A2E_at2
StepStageFrame1A2E_at1:
    CALL BlendStageStockRows026F
    CALL BlendStageScoreAddRows026F
    CALL BlendStageScoreRows026F
StepStageFrame1A2E_at2:
    CALL StageScriptByWave026E
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameTablesCensus1A2E,x
    ldx <zCharacter
    beq StepStageFrame1A2E_at3
    cmp #$0D
    beq StepStageFrame1A2E_at4
    cmp #$11
    bne StepStageFrame1A2E_at3
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrame1A2E_at3
StepStageFrame1A2E_at4:
    lda #$72
StepStageFrame1A2E_at3:
    sta OBJ_FRAME+86
    lda <zPlayerHealth
    cmp <zField99
    beq StepStageFrame1A2E_at5
    bcs StepStageFrame1A2E_at6
    lda <zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec <zField99
    bra StepStageFrame1A2E_x0
StepStageFrame1A2E_at6:
    BBR_KEEP 5, <zField8E, StepStageFrame1A2E_at7
    BBS_KEEP 6, <zField8E, StepStageFrame1A2E_at7
    lda #$0E
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrame1A2E_at7:
    inc <zField99
    lda <zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrame1A2E_at8
StepStageFrame1A2E_at5:
    SMB_KEEP 5, <zField8E
StepStageFrame1A2E_x0:
    BBR_KEEP 6, <zField8E, StepStageFrame1A2E_at8
    RMB_KEEP 6, <zField8E
    lda #$4A
    CALL VecSoundCommand
StepStageFrame1A2E_at8:
    CALL MapStageBanksAt9307
    stz StageBlendOn
    lda <zField94
    cmp <zField95
    beq StepStageFrame1A2E_at9
    sta <zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows026E
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows026E
StepStageFrame1A2E_at9:
    BBS_KEEP 2, <zField8E, StepStageFrame1A2E_at10
    rts
StepStageFrame1A2E_at10:
    JUMP RunStageGaugeFromFrameB026E

; ---- the stage program at sector 1B8E (run at 6B:8800) ----
; Entry records of the sections: the words at 6B:9D63 (the pointers to the 14-byte records from 6B:9D8F).
StageEntryRecords1B8E:
    .addr StageEntryData1B8E, StageEntryData1B8E+$E, StageEntryData1B8E+$1C, StageEntryData1B8E+$2A, StageEntryData1B8E+$38, StageEntryData1B8E+$46, StageEntryData1B8E+$54, StageEntryData1B8E+$62
    .addr StageEntryData1B8E+$70, StageEntryData1B8E+$7E, StageEntryData1B8E+$8C, StageEntryData1B8E+$9A, StageEntryData1B8E+$A8, StageEntryData1B8E+$B6, StageEntryData1B8E+$C4, StageEntryData1B8E+$D2
    .addr StageEntryData1B8E+$E0, StageEntryData1B8E+$EE, StageEntryData1B8E+$FC, StageEntryData1B8E+$10A, StageEntryData1B8E+$118, StageEntryData1B8E+$126
StageEntryData1B8E:                    ; 6B:9D8F, the records
    .byte $01, $02, $00, $00, $00, $10, $01, $03
    .byte $02, $02, $20, $BA, $00, $00, $05, $02
    .byte $00, $00, $01, $8E, $05, $05, $00, $02
    .byte $08, $8A, $00, $00, $04, $00, $00, $00
    .byte $00, $08, $01, $04, $00, $00, $E0, $6A
    .byte $00, $01, $06, $03, $00, $00, $01, $08
    .byte $06, $06, $00, $03, $08, $9A, $00, $00
    .byte $05, $03, $00, $00, $01, $8A, $05, $05
    .byte $03, $03, $90, $0A, $00, $FF, $05, $03
    .byte $00, $00, $01, $8A, $05, $05, $03, $03
    .byte $F8, $9A, $00, $01, $05, $00, $00, $00
    .byte $01, $8E, $05, $05, $00, $02, $F0, $32
    .byte $00, $01, $06, $00, $00, $00, $01, $08
    .byte $06, $06, $00, $03, $08, $32, $00, $00
    .byte $00, $01, $00, $00, $00, $08, $00, $07
    .byte $01, $01, $67, $CA, $00, $01, $03, $00
    .byte $47, $00, $00, $08, $01, $04, $00, $00
    .byte $80, $0A, $00, $00, $03, $00, $47, $00
    .byte $00, $08, $01, $04, $00, $00, $80, $CA
    .byte $00, $01, $00, $02, $00, $00, $00, $08
    .byte $00, $00, $02, $02, $24, $AA, $00, $00
    .byte $01, $02, $00, $00, $00, $10, $01, $03
    .byte $02, $02, $58, $0A, $00, $01, $00, $03
    .byte $00, $00, $00, $08, $00, $06, $03, $03
    .byte $18, $CA, $00, $00, $00, $04, $00, $00
    .byte $00, $08, $00, $04, $04, $04, $3F, $CA
    .byte $00, $01, $04, $03, $00, $00, $00, $08
    .byte $00, $06, $03, $03, $3F, $0A, $00, $00
    .byte $01, $05, $00, $00, $00, $08, $01, $04
    .byte $05, $05, $20, $8A, $00, $00, $01, $04
    .byte $00, $00, $00, $08, $01, $04, $04, $04
    .byte $E0, $0A, $00, $01, $01, $04, $00, $00
    .byte $00, $08, $01, $07, $04, $04, $24, $AA
    .byte $00, $00, $00, $02, $00, $00, $00, $08
    .byte $00, $00, $02, $02, $47, $0A, $00, $00
    .byte $01, $02, $00, $00, $00, $08, $01, $01
    .byte $02, $02, $C7, $CA, $00, $01, $02, $01
    .byte $67, $00, $00, $08, $00, $07, $01, $01
    .byte $80, $0A, $00, $00
LoadStageEntryXLoAdds1B8E:                    ; 6B:89E8, the X low byte added for the second character by OBJ_STATE - 5
    .byte $F8, $08, $08, $F8
EffectSecondSetUpCensus1B8E:                    ; 6B:8889, not zero when the raster effect has a second set-up, by effect
    .byte $00, $00, $00, $01, $00, $01, $01, $01
    .byte $01, $01, $01, $00, $01, $01, $01, $01
    .byte $01, $01, $00, $00, $00, $01, $01, $00
    .byte $01
StageObjectRecords1B8E:                    ; 6B:9EC3, four bytes by section: the stream place (2), the axis, clear the flags
    .byte $F2, $B8, $00, $01, $6C, $BC, $01, $01
    .byte $A2, $BD, $00, $01, $20, $BD, $01, $00
    .byte $EE, $BC, $01, $00, $EE, $BC, $01, $00
    .byte $6C, $BC, $01, $00, $20, $BD, $01, $00
    .byte $42, $BE, $00, $00, $A2, $BD, $00, $00
    .byte $A2, $BD, $00, $00, $3C, $BF, $00, $01
    .byte $F2, $B8, $00, $00, $88, $B9, $00, $00
    .byte $22, $BB, $00, $00, $88, $B9, $00, $00
    .byte $08, $BC, $00, $01, $08, $BC, $00, $01
    .byte $82, $BF, $00, $01, $3C, $BF, $00, $00
    .byte $64, $BF, $00, $00, $42, $BE, $00, $00
StageStreamBankOffset1B8E:                    ; 6B:AE25, the second bank pair's offset above the RAM base bank
    .byte $10
StepStageFrameTablesCensus1B8E:                    ; 6B:8BCF, slot $56's sprite frame by zField93
    .byte $00, $00, $0E, $11, $0F, $0D, $10, $13
    .byte $12

; @original InitStage1B8E 6B:88A2
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, maps the
; object bank and runs the overlay's set-up at $A8EC; when the section's effect byte has a second set-up, clears and
; loads again and runs the one at $A94D; then clears the scroll state once more and runs on into the entry loader.
; HOW: InitStageBody (stage_init.c) with this copy's return addresses and tables.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
InitStage1B8E:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStage1B8E_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStage1B8E_at0:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    jsr LoadStageEntry1B8E
    pla
    sta <zField8E
    CALL MapOverlayBank7At80A0
    CALL StageOverlayWindow_8EC
    ldy <zRasterEffect
    lda EffectSecondSetUpCensus1B8E,y
    bne :+
    brl InitStage1B8E_at1
:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    lda <zField8E
    pha
    jsr LoadStageEntry1B8E
    pla
    sta <zField8E
    CALL StageOverlayWindow_94D
InitStage1B8E_at1:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B

; @original LoadStageEntry1B8E 6B:8908
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and
; limits, the player's start position and the raster effect.
; HOW: LoadStageEntryBody (stage_entry.c); this copy's table of section records is at $9D63, its character offsets at.
; $89E8. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers
; zTemp00-01.
LoadStageEntry1B8E:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecords1B8E,y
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
    BBR_KEEP 1, <zField8E, LoadStageEntry1B8E_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntry1B8E_at1
LoadStageEntry1B8E_at0:
    lda (<zTemp00),y
    bne LoadStageEntry1B8E_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntry1B8E_at3
LoadStageEntry1B8E_at2:
    iny
    sta OBJ_X
LoadStageEntry1B8E_at3:
    lda (<zTemp00),y
    iny
    sta OBJ_Y
    stz OBJ_Y+1
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntry1B8E_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntry1B8E_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntry1B8E_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryXLoAdds1B8E,x
    sta OBJ_X
LoadStageEntry1B8E_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntry1B8E_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntry1B8E_at5
LoadStageEntry1B8E_at4:
    iny
LoadStageEntry1B8E_at5:
    rts

; @original StageScrollStep1B8E 6B:89EC
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base bank and the second at the
; offset the overlay keeps (the byte at $AE25), into MPR5 and MPR6, then steps the stream with the scroll.
; HOW: ScrollStepBody (stage_scroll.c).
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStep1B8E:
.a8
.i8
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset1B8E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamScrollStep
    rts

; @original SetUpStageObjects1B8E 6B:8A15
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the
; section's record, clears the event flags when the record says to, maps the object banks, walks the whole stream once,
; and runs the first frame of objects.
; HOW: SetUpObjectsBody (stage_objects.c); this copy's section records are at $9EC3; the tail jump goes to $8A05. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageObjectRecords1B8E, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects1B8E:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7At80A0
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageObjectRecords1B8E,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageObjectRecords1B8E+2,y
    sta LevelAxis
    lda StageObjectRecords1B8E+3,y
    beq SetUpStageObjects1B8E_at0
    ldx #$1F
SetUpStageObjects1B8E_at1:
    stz EventFlags,x
    dex
    bpl SetUpStageObjects1B8E_at1
SetUpStageObjects1B8E_at0:
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset1B8E
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects026E

; @original SpawnStageObjectsRows011B8E 6B:8B09
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Puts the stage's first two spawn rows in their slots, clears two stage state bytes (one to $C0), clears
; bit 5 of zField8E and starts list channel 4 with list $65.
; HOW: SpawnFirstPairBody (stage_spawn.c); the spawn code is SpawnStageObject's.
; Entry: nothing. Exit: A 2, X 4, Y the second row's slot, N 0, Z 0. C and V as the spawn left them.
SpawnStageObjectsRows011B8E:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObject026F
    inx
    CALL SpawnStageObject026F
    stz StageShownStock
    lda #$C0
    sta StageSequenceDelay
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageFrame1B8E_off:
    rts

; @original StepStageFrame1B8E 6B:8B23
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three
; number blends, starts the wave's script, picks the frame the character shows, moves the health bar one step towards
; the health (with a sound each way), maps the stage banks and blends the two rows of the shown byte zField94 when it
; changed.
; HOW: StepStageFrameBody (stage_tick.c); this copy's health sounds are $0E and $4A; the bar's VRAM address routine is
; SetVramAddresses.
; Entry: X and Y as the blends take them; V as the caller left it. Exit: as the last step left it.
StepStageFrame1B8E:
.a8
.i8
    lda OBJ_FRAME+87
    beq StepStageFrame1B8E_off
    BBS_KEEP 1, <zPaused, StepStageFrame1B8E_at0
    lda StageSequenceDelay
    beq StepStageFrame1B8E_at1
    dec StageSequenceDelay
    bne StepStageFrame1B8E_at1
    SMB_KEEP 1, <zPaused
StepStageFrame1B8E_at0:
    CALL StepStageSequence026E
    bra StepStageFrame1B8E_at2
StepStageFrame1B8E_at1:
    CALL BlendStageStockRows026F
    CALL BlendStageScoreAddRows026F
    CALL BlendStageScoreRows026F
StepStageFrame1B8E_at2:
    CALL StageScriptByWave026E
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameTablesCensus1B8E,x
    ldx <zCharacter
    beq StepStageFrame1B8E_at3
    cmp #$0D
    beq StepStageFrame1B8E_at4
    cmp #$11
    bne StepStageFrame1B8E_at3
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrame1B8E_at3
StepStageFrame1B8E_at4:
    lda #$72
StepStageFrame1B8E_at3:
    sta OBJ_FRAME+86
    lda <zPlayerHealth
    cmp <zField99
    beq StepStageFrame1B8E_at5
    bcs StepStageFrame1B8E_at6
    lda <zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec <zField99
    bra StepStageFrame1B8E_x0
StepStageFrame1B8E_at6:
    BBR_KEEP 5, <zField8E, StepStageFrame1B8E_at7
    BBS_KEEP 6, <zField8E, StepStageFrame1B8E_at7
    lda #$0E
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrame1B8E_at7:
    inc <zField99
    lda <zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrame1B8E_at8
StepStageFrame1B8E_at5:
    SMB_KEEP 5, <zField8E
StepStageFrame1B8E_x0:
    BBR_KEEP 6, <zField8E, StepStageFrame1B8E_at8
    RMB_KEEP 6, <zField8E
    lda #$4A
    CALL VecSoundCommand
StepStageFrame1B8E_at8:
    CALL MapStageBanksAt9307
    stz StageBlendOn
    lda <zField94
    cmp <zField95
    beq StepStageFrame1B8E_at9
    sta <zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows026E
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows026E
StepStageFrame1B8E_at9:
    BBS_KEEP 2, <zField8E, StepStageFrame1B8E_at10
    rts
StepStageFrame1B8E_at10:
    JUMP RunStageGaugeFromFrameB026E

; ---- the stage program at sector 1CEE (run at 6B:8800) ----
; Entry records of the sections: the words at 6B:9CF6 (the pointers to the 14-byte records from 6B:9D06).
StageEntryRecords1CEE:
    .addr StageEntryData1CEE, StageEntryData1CEE+$E, StageEntryData1CEE+$1C, StageEntryData1CEE+$2A, StageEntryData1CEE+$38, StageEntryData1CEE+$46, StageEntryData1CEE+$54, StageEntryData1CEE+$62
StageEntryData1CEE:                    ; 6B:9D06, the records
    .byte $00, $00, $00, $00, $14, $08, $00, $09
    .byte $00, $00, $20, $6A, $0E, $00, $00, $00
    .byte $00, $00, $00, $08, $00, $04, $00, $00
    .byte $20, $5A, $00, $00, $00, $00, $00, $00
    .byte $0A, $08, $00, $07, $00, $00, $20, $5A
    .byte $06, $00, $00, $01, $00, $00, $00, $08
    .byte $00, $03, $01, $01, $20, $CA, $00, $00
    .byte $04, $00, $00, $00, $00, $08, $00, $04
    .byte $00, $00, $C0, $0A, $00, $01, $00, $02
    .byte $00, $00, $00, $08, $00, $04, $02, $02
    .byte $20, $0A, $00, $00, $00, $00, $00, $00
    .byte $00, $08, $00, $06, $00, $00, $20, $6A
    .byte $00, $00, $00, $00, $00, $00, $00, $08
    .byte $00, $07, $00, $00, $20, $AA, $00, $00
LoadStageEntryXLoAdds1CEE:                    ; 6B:89E8, the X low byte added for the second character by OBJ_STATE - 5
    .byte $F8, $08, $08, $F8
EffectSecondSetUpCensus1CEE:                    ; 6B:8889, not zero when the raster effect has a second set-up, by effect
    .byte $00, $00, $00, $01, $00, $01, $01, $01
    .byte $01, $01, $01, $00, $01, $01, $01, $01
    .byte $01, $01, $00, $00, $00, $01, $01, $00
    .byte $01
StageObjectRecords1CEE:                    ; 6B:9D76, four bytes by section: the stream place (2), the axis, clear the flags
    .byte $36, $B7, $00, $01, $30, $B8, $00, $01
    .byte $60, $BA, $00, $01, $2A, $B9, $00, $00
    .byte $30, $B8, $00, $00, $AC, $B9, $00, $00
    .byte $BE, $BB, $00, $01, $B8, $BC, $00, $01
StageStreamBankOffset1CEE:                    ; 6B:AE38, the second bank pair's offset above the RAM base bank
    .byte $C0
StepStageFrameTablesCensus1CEE:                    ; 6B:8BCF, slot $56's sprite frame by zField93
    .byte $00, $00, $0E, $11, $0F, $0D, $10, $13
    .byte $12

; @original InitStage1CEE 6B:88A2
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Starts a stage: clears the screen and the scroll state, loads the section's entry record, maps the
; object bank and runs the overlay's set-up at $A8EC; when the section's effect byte has a second set-up, clears and
; loads again and runs the one at $A94D; then clears the scroll state once more and runs on into the entry loader.
; HOW: InitStageBody (stage_init.c) with this copy's return addresses and tables.
; Entry: X and Y as the block moves push them. Exit: as LoadStageEntry; X and V as the set-up code left them.
InitStage1CEE:
.a8
.i8
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
    CALL VecClearScreenState
    bra InitStage1CEE_at0
    lda ScrollXHiScreen
    sta <zBiosAl
    lda ScrollX
    sta <zBiosAh
InitStage1CEE_at0:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    stz OBJ_SPRITE_FLIP
    lda <zField8E
    pha
    jsr LoadStageEntry1CEE
    pla
    sta <zField8E
    CALL MapOverlayBank7At80A0
    CALL StageOverlayWindow_8EC
    ldy <zRasterEffect
    lda EffectSecondSetUpCensus1CEE,y
    bne :+
    brl InitStage1CEE_at1
:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B
    lda <zField8E
    pha
    jsr LoadStageEntry1CEE
    pla
    sta <zField8E
    CALL StageOverlayWindow_94D
InitStage1CEE_at1:
    CLEAR_SCROLL_A
    CLEAR_SCROLL_B

; @original LoadStageEntry1CEE 6B:8908
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Loads the stage section's entry record: the scroll slots' screen and position, the camera mode and
; limits, the player's start position and the raster effect.
; HOW: LoadStageEntryBody (stage_entry.c); this copy's table of section records is at $9CF6, its character offsets at.
; $89E8. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: zField83 the section. Exit: A the record's last byte, Y the record's length so far, N and Z from Y. Clobbers
; zTemp00-01.
LoadStageEntry1CEE:
.a8
.i8
    stz <zRasterStage
    lda <zField83
    asl a
    tay
    rep #$20
.a16
    lda StageEntryRecords1CEE,y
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
    BBR_KEEP 1, <zField8E, LoadStageEntry1CEE_at0
    RMB_KEEP 1, <zField8E
    iny
    iny
    bra LoadStageEntry1CEE_at1
LoadStageEntry1CEE_at0:
    lda (<zTemp00),y
    bne LoadStageEntry1CEE_at2
    lda <zBiosAl
    sta ScrollXHiScreen
    and #$01
    sta ScrollX+1
    lda <zBiosAh
    sta ScrollX
    iny
    bra LoadStageEntry1CEE_at3
LoadStageEntry1CEE_at2:
    iny
    sta OBJ_X
LoadStageEntry1CEE_at3:
    lda (<zTemp00),y
    iny
    sta OBJ_Y
    stz OBJ_Y+1
    stz OBJ_X+1
    lda <zCharacter
    beq LoadStageEntry1CEE_at1
    lda OBJ_STATE
    cmp #$05
    bcc LoadStageEntry1CEE_at1
    sec
    sbc #$05
    cmp #$04
    bcs LoadStageEntry1CEE_at1
    tax
    lda OBJ_X
    clc
    adc LoadStageEntryXLoAdds1CEE,x
    sta OBJ_X
LoadStageEntry1CEE_at1:
    lda (<zTemp00),y
    iny
    sta <zRasterEffect
    stz <zRasterArg
    lda (<zTemp00),y
    bmi LoadStageEntry1CEE_at4
    iny
    sta OBJ_FACING_LEFT
    bra LoadStageEntry1CEE_at5
LoadStageEntry1CEE_at4:
    iny
LoadStageEntry1CEE_at5:
    rts

; @original StageScrollStep1CEE 6B:89EC
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base bank and the second at the
; offset the overlay keeps (the byte at $AE38), into MPR5 and MPR6, then steps the stream with the scroll.
; HOW: ScrollStepBody (stage_scroll.c).
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStep1CEE:
.a8
.i8
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset1CEE
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamScrollStep
    rts

; @original SetUpStageObjects1CEE 6B:8A15
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the
; section's record, clears the event flags when the record says to, maps the object banks, walks the whole stream once,
; and runs the first frame of objects.
; HOW: SetUpObjectsBody (stage_objects.c); this copy's section records are at $9D76; the tail jump goes to $8A05. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: StageObjectRecords1CEE, LevelStreamLo handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects1CEE:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7At80A0
    lda <zField83
    asl a
    asl a
    tay
    rep #$20
.a16
    lda StageObjectRecords1CEE,y
    sta LevelStreamLo
    sep #$20
.a8
    lda StageObjectRecords1CEE+2,y
    sta LevelAxis
    lda StageObjectRecords1CEE+3,y
    beq SetUpStageObjects1CEE_at0
    ldx #$1F
SetUpStageObjects1CEE_at1:
    stz EventFlags,x
    dex
    bpl SetUpStageObjects1CEE_at1
SetUpStageObjects1CEE_at0:
    lda #$08
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    lda StageStreamBankOffset1CEE
    clc
    adc <zRamBaseBank
    CALL MapBankMpr5
    inc a
    CALL MapBankMpr6
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects026E

; @original SpawnStageObjectsRows011CEE 6B:8B09
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: Puts the stage's first two spawn rows in their slots, clears two stage state bytes (one to $C0), clears
; bit 5 of zField8E and starts list channel 4 with list $65.
; HOW: SpawnFirstPairBody (stage_spawn.c); the spawn code is SpawnStageObject's.
; Entry: nothing. Exit: A 2, X 4, Y the second row's slot, N 0, Z 0. C and V as the spawn left them.
SpawnStageObjectsRows011CEE:
.a8
.i8
    CLX_KEEP
    CALL SpawnStageObject026F
    inx
    CALL SpawnStageObject026F
    stz StageShownStock
    lda #$C0
    sta StageSequenceDelay
    RMB_KEEP 5, <zField8E
    lda #$65
    ldx #$04
    JUMP VecStartListChannelKind2
StepStageFrame1CEE_off:
    rts

; @original StepStageFrame1CEE 6B:8B23
; (a dead copy: no read the game makes loads this sector; converted as the original lists it.)
; WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three
; number blends, starts the wave's script, picks the frame the character shows, moves the health bar one step towards
; the health (with a sound each way), maps the stage banks and blends the two rows of the shown byte zField94 when it
; changed.
; HOW: StepStageFrameBody (stage_tick.c); this copy's health sounds are $0E and $4A; the bar's VRAM address routine is
; SetVramAddresses.
; Entry: X and Y as the blends take them; V as the caller left it. Exit: as the last step left it.
StepStageFrame1CEE:
.a8
.i8
    lda OBJ_FRAME+87
    beq StepStageFrame1CEE_off
    BBS_KEEP 1, <zPaused, StepStageFrame1CEE_at0
    lda StageSequenceDelay
    beq StepStageFrame1CEE_at1
    dec StageSequenceDelay
    bne StepStageFrame1CEE_at1
    SMB_KEEP 1, <zPaused
StepStageFrame1CEE_at0:
    CALL StepStageSequence026E
    bra StepStageFrame1CEE_at2
StepStageFrame1CEE_at1:
    CALL BlendStageStockRows026F
    CALL BlendStageScoreAddRows026F
    CALL BlendStageScoreRows026F
StepStageFrame1CEE_at2:
    CALL StageScriptByWave026E
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameTablesCensus1CEE,x
    ldx <zCharacter
    beq StepStageFrame1CEE_at3
    cmp #$0D
    beq StepStageFrame1CEE_at4
    cmp #$11
    bne StepStageFrame1CEE_at3
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrame1CEE_at3
StepStageFrame1CEE_at4:
    lda #$72
StepStageFrame1CEE_at3:
    sta OBJ_FRAME+86
    lda <zPlayerHealth
    cmp <zField99
    beq StepStageFrame1CEE_at5
    bcs StepStageFrame1CEE_at6
    lda <zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec <zField99
    bra StepStageFrame1CEE_x0
StepStageFrame1CEE_at6:
    BBR_KEEP 5, <zField8E, StepStageFrame1CEE_at7
    BBS_KEEP 6, <zField8E, StepStageFrame1CEE_at7
    lda #$0E
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrame1CEE_at7:
    inc <zField99
    lda <zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrame1CEE_at8
StepStageFrame1CEE_at5:
    SMB_KEEP 5, <zField8E
StepStageFrame1CEE_x0:
    BBR_KEEP 6, <zField8E, StepStageFrame1CEE_at8
    RMB_KEEP 6, <zField8E
    lda #$4A
    CALL VecSoundCommand
StepStageFrame1CEE_at8:
    CALL MapStageBanksAt9307
    stz StageBlendOn
    lda <zField94
    cmp <zField95
    beq StepStageFrame1CEE_at9
    sta <zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows026E
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows026E
StepStageFrame1CEE_at9:
    BBS_KEEP 2, <zField8E, StepStageFrame1CEE_at10
    rts
StepStageFrame1CEE_at10:
    JUMP RunStageGaugeFromFrameB026E

