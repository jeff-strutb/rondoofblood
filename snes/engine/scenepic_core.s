; scenepic_core: the scene pictures' run-time half (notes: snes/engine/scenepic_NOTES.txt; the data is tools/snes/engine/scenepic_build.py's scenepic_d*.s and scenepic_idx.s).
; SA-1 code, CONVENTIONS entry/exit (D $3000, M = X = 1). Every access to BW-RAM is long (`f:`); ROM data is read with the data bank set to the data's bank
; (`phb`/`plb` around it) and the 16-bit index registers as the pointer.
;
; WHAT A PICTURE IS HERE. A scene's picture is built from UNITS (one for each list of the scene's overlay that writes background cells, scenepic_build.py) and SETS (the
; tiles, tile-number table and palette table that several units share). ScenePicList draws a unit: its set is loaded first when it is not the loaded one (screen off,
; the kernel's bulk queue), then each record of its cells, baked at build time as SNES map words, goes to the BG1 map at VRAM $4000 (64 x 64: four 32 x 32 screens).
; A unit that is small (SCENE_SMALL cells) and in the loaded set is drawn with the screen on, through queue 0; anything else puts the screen off first.

.p816
.include "state.inc"
.include "scenepic_defs.inc"

.import ScenePicWorldTab, ScenePicSceneWorld, ScenePicZero, ScenePicContWorld

.export ScenePicLoadWorld, ScenePicList, ScenePicBand, ScenePicClear, MenuSceneInit, MenuSceneLoad

.segment "CODE"
.a8
.i8

; LDX/LDY have no long mode: these load a 16-bit BW-RAM variable into X or Y (A is clobbered, the flags and widths kept).
.macro LDXF var
    php
    rep #$20
    lda f:var
    tax
    plp
.endmacro
.macro LDYF var
    php
    rep #$20
    lda f:var
    tay
    plp
.endmacro

; The text regions of the file menu (menu_text_NOTES.txt NEEDS 3): the original's tile-memory word, the SNES word its tiles are at (tile 704 + 64 * n), length in words.
RegionPce:
    .word $1400, $45C0, $4C00, $49C0, $7000
RegionSnes:
    .word $2C00, $3000, $3400, $3800, $3C00

; WHAT IT DOES: Sets a scene's picture world up (the scene's load hook calls it through MenuSceneLoad_NN): the screen is put off, the SNES's scene profile is set
; (mode 1, BG1 tiles $0000, BG1 map $4000 64 x 64), the menu layer is cleared and given the world's mode, the BG1 map is cleared, no set is loaded yet.
; Entry: A the world's number (the order of scenepic_build.py's WORLDS). Exit: A, X, Y changed; the screen stays off (bg_raster turns it on).
ScenePicLoadWorld:
.a8
.i8
    and #$7F
    sta f:spWorld
    lda #$00
    sta f:BgRoomValid           ; the scene's pictures replace the room's tiles and map: the next stage entry loads its room again (bg_load_room.s BgEnsureRoom)
    sta f:spStaged              ; the staging area may have been overwritten since (the stage's stream image is there)
    CALL WaitVblankDisplayOff
    lda f:spWorld
    jsr SelectWorld
    lda #ENG_PROFILE_SCENE
    sta f:EngSceneKind
    lda #$01
    sta f:EngPpu + PPU_BGMODE
    lda #SCENE_BG1SC
    sta f:EngPpu + PPU_BG1SC
    lda #SCENE_BG2SC
    sta f:EngPpu + PPU_BG2SC
    lda #$00
    sta f:EngPpu + PPU_BG12NBA
    lda #$01
    sta f:EngPpuDirty
    lda #$FF
    sta f:spSet
    sta f:MV + (mvTile - MenuVars)
    sta f:MV + (mvTile - MenuVars) + 1
    lda #$00
    sta f:MV + (mvNRegions - MenuVars)
    lda f:spWorld
    sta f:MV + (mvScene - MenuVars)
    lda f:spShadow
    sta f:MV + (mvOn - MenuVars)
    CALL MenuClearMap
    ; the shadow's slots clean, the palette map the identity, the tile-number table empty
    rep #$30
.a16
.i16
    ldx #$0000
    lda #$FFFF
@slots:
    sta f:MV + (mvSlotLo - MenuVars),x
    inx
    inx
    cpx #$000A
    bcc @slots
    ldx #$0000
    lda #$0000
@slotshi:
    sta f:MV + (mvSlotHi - MenuVars),x
    inx
    inx
    cpx #$000A
    bcc @slotshi
    sta f:MV + (mvCur - MenuVars)
    lda #SCENE_MAP_WORD
    sta f:MV + (mvMapSnes - MenuVars)
    ldx #$0000
    lda #$0000
@lut:
    sta f:MLUT,x
    inx
    inx
    cpx #MENU_LUT_SIZE
    bcc @lut
    sep #$30
.a8
.i8
    lda #ENG_PROFILE_SCENE
    sta f:MV + (mvSceneKind - MenuVars)
    lda #$00
    sta f:MV + (mvFlush - MenuVars)
    lda #$5A
    sta f:spMagic
    ldx #$00
@pal:
    txa
    sta f:MV + (mvPalMap - MenuVars),x
    inx
    cpx #$08
    bcc @pal
    lda #$FF
@pal2:
    sta f:MV + (mvPalMap - MenuVars),x
    inx
    cpx #$10
    bcc @pal2
    jmp ClearBg1Map

; The BG1 map blanked: four bulk records of $400 words from the zero blob (the screen is off). M = X = 8.
ClearBg1Map:
.a8
.i8
    ldx #$00
@clr:
    phx
    rep #$20
.a16
    txa
    xba
    asl a
    asl a
    clc
    adc #SCENE_MAP_WORD
    sta f:EngVqArg
    lda #.loword(ScenePicZero)
    sta f:EngVqArg+2
    lda #$0800
    sta f:EngVqArg+5
    sep #$20
.a8
    lda #^ScenePicZero
    sta f:EngVqArg+4
    CALL MenuBulkAdd
    plx
    inx
    cpx #$04
    bcc @clr
    jsl BulkSubmit__L
    rts

; WHAT IT DOES: The scene profile's ClearScreenState half: the BG1 map blanked (the original fills its table with the blank tile $0110) and the menu layer's shadow cleared.
; Does nothing outside the scene profile. Entry: none (bg_map's ClearScreenState calls it at its end, the screen already off). Exit: A, X, Y changed.
ScenePicClear:
.a8
.i8
    lda f:EngSceneKind
    cmp #ENG_PROFILE_SCENE
    bne @out
    lda f:EngBlankAck
    bne @off
    CALL WaitVblankDisplayOff
@off:
    jsr ClearBg1Map
    CALL MenuClearMap
@out:
    rts

; WHAT IT DOES: Fills spUnits, spSets, spShadow, spBlocks and spUsz from the world table (12 bytes a world). Entry: A the world. Exit: A, X changed.
SelectWorld:
.a8
.i8
    sta f:spTmp
    asl a
    asl a
    sta f:spTmp+1               ; 4 * world
    lda f:spTmp
    asl a
    asl a
    asl a
    clc
    adc f:spTmp+1               ; 12 * world: the table's row (12 bytes a world)
    tax
    lda f:ScenePicWorldTab,x
    sta f:spUnits
    lda f:ScenePicWorldTab+1,x
    sta f:spUnits+1
    lda f:ScenePicWorldTab+2,x
    sta f:spUnits+2
    lda f:ScenePicWorldTab+3,x
    sta f:spSets
    lda f:ScenePicWorldTab+4,x
    sta f:spSets+1
    lda f:ScenePicWorldTab+5,x
    sta f:spSets+2
    lda f:ScenePicWorldTab+6,x
    sta f:spShadow
    lda f:ScenePicWorldTab+8,x
    sta f:spBlocks
    lda f:ScenePicWorldTab+9,x
    sta f:spUsz
    lda f:ScenePicWorldTab+10,x
    sta f:spUsz+1
    lda f:ScenePicWorldTab+11,x
    sta f:spUsz+2
    rts

; WHAT IT DOES: The scene load's hook: sets the picture world of scene A up when A is the first scene of a group, does nothing for the group's others.
; Entry: A the scene number. Exit: A, X, Y changed.
MenuSceneInit:
MenuSceneLoad:
    tax
    lda f:ScenePicSceneWorld,x
    cmp #$FF
    beq @none
    and #$80
    beq @rest
    lda f:ScenePicSceneWorld,x
    jmp ScenePicLoadWorld
@rest:
    rts
@none:
    lda #$FF
    sta f:MV + (mvScene - MenuVars)
    lda #$00
    sta f:MV + (mvOn - MenuVars)
    rts

; WHAT IT DOES: Draws the picture of the original's list number A (a list of the scene overlay's table that writes background cells): its set loaded if needed, its cells
; written to the BG1 map. A list with no cells is not drawn here.
; Entry: A the list number. Exit: C clear: drawn (A nonzero: the list also writes sprite patterns, which are the sprite subsystem's); C set: this subsystem has no unit for the
; list (the caller goes on as it did). X and Y kept.
ScenePicList:
.a8
.i8
    phx
    phy
    sta f:spLst
    lda f:EngSceneKind
    cmp #ENG_PROFILE_SCENE
    beq @insc
    ; outside the scene profile the only list of this subsystem is the continue screen's ($6C of the stage overlays): it sets its world up first
    lda f:spLst
    cmp #$6C
    bne @notmine
    lda f:ScenePicContWorld
    jsr ScenePicLoadWorld
@insc:
    rep #$20
.a16
    lda f:spLst
    and #$00FF
    sta f:spIdx
    sep #$20
.a8
    jsr DrawIndex
    ply
    plx
    rts
@notmine:
    ply
    plx
    sec
    rts

; WHAT IT DOES: The same for band X of an oversize picture (a list cut into bands of rows: scenepic_NOTES.txt lists them): unit 256 * X + A. Exit as ScenePicList.
ScenePicBand:
.a8
.i8
    phx
    phy
    sta f:spIdx
    txa
    sta f:spIdx+1
    jsr DrawIndex
    ply
    plx
    rts

; Looks the unit spIdx up and draws it. Exit as ScenePicList (A, C).
DrawIndex:
.a8
.i8
    lda f:spMagic
    cmp #$5A
    bne @none
    lda f:spWorld
    cmp #$FF
    beq @none
    lda f:spIdx+1
    cmp f:spBlocks
    bcs @none
    ; the unit's size (the fetch length): the world's table of words
    rep #$30
.a16
.i16
    lda f:spIdx
    asl a
    clc
    adc f:spUsz
    tax
    sep #$20
.a8
    phb
    lda f:spUsz+2
    pha
    plb
    rep #$20
.a16
    lda a:0,x
    sta f:spUsize
    sep #$20
.a8
    plb
    ; entry = units + 3 * idx
    rep #$30
.a16
.i16
    lda f:spIdx
    asl a
    clc
    adc f:spIdx
    clc
    adc f:spUnits
    tax
    sep #$20
.a8
    phb
    lda f:spUnits+2
    pha
    plb
    lda a:0,x
    sta f:spUnit
    lda a:1,x
    sta f:spUnit+1
    lda a:2,x
    sta f:spUnit+2
    plb
    sep #$10
.i8
    lda f:spUnit
    ora f:spUnit+1
    ora f:spUnit+2
    beq @none
    jmp DrawUnit
@none:
    sep #$30
.a8
.i8
    sec
    rts

; WHAT IT DOES: Brings the unit spUnit (its MSU-1 address: virtual bank, offset) into BW-RAM, SPS_UNIT, unless that one is there already (the cache: the animation lists
; draw the same few units over and over), and makes spUnit name the copy: spUnit := SPS_UNIT, spDelta := SPS_UNIT's word - the unit's offset (every address inside the unit,
; the records' sources, is the unit's own, so adding spDelta gives the copy's). The fetch is the S-CPU's main loop's (MsuFetch, about a frame; EngWait keeps it from being late).
; Entry: spUnit, spUsize. Exit: spUnit, spUnitMsu, spDelta, spStaged. M = X = 8.
StageUnit:
.a8
.i8
    lda f:spStaged
    beq @fetch
    lda f:spUnit
    cmp f:spUnitMsu
    bne @fetch
    lda f:spUnit+1
    cmp f:spUnitMsu+1
    bne @fetch
    lda f:spUnit+2
    cmp f:spUnitMsu+2
    beq @have
@fetch:
    lda f:spUnit+2
    sta f:EngMsuArg             ; the virtual bank
    lda f:spUnit
    sta f:EngMsuArg+1
    lda f:spUnit+1
    sta f:EngMsuArg+2           ; the offset
    lda #<SPS_UNIT_W
    sta f:EngMsuArg+3
    lda #>SPS_UNIT_W
    sta f:EngMsuArg+4
    lda #^SPS_UNIT
    sta f:EngMsuArg+5
    lda f:spUsize
    sta f:EngMsuArg+6
    lda f:spUsize+1
    sta f:EngMsuArg+7
    jsl MsuFetch__L
    lda f:spUnit
    sta f:spUnitMsu
    lda f:spUnit+1
    sta f:spUnitMsu+1
    lda f:spUnit+2
    sta f:spUnitMsu+2
    lda #$01
    sta f:spStaged
@have:
    rep #$20
.a16
    lda #SPS_UNIT_W
    sec
    sbc f:spUnitMsu
    sta f:spDelta
    lda #SPS_UNIT_W
    sta f:spUnit
    sep #$20
.a8
    lda #^SPS_UNIT
    sta f:spUnit+2
    rts

; Draws the unit at spUnit. M = X = 8 on entry.
DrawUnit:
.a8
.i8
    jsr StageUnit               ; the unit's bytes from rondo.msu into SPS_UNIT; spUnit names the copy from here, spDelta turns the unit's own addresses into the copy's
    ; the unit's header
    rep #$10
.i16
    phb
    lda f:spUnit+2
    pha
    plb
    LDXF spUnit
    lda a:0,x
    sta f:spUSet
    lda a:3,x
    sta f:spUFlags
    lda a:6,x
    sta f:spUSpr
    lda a:7,x
    sta f:spShP
    lda a:8,x
    sta f:spShP+1
    lda a:9,x
    sta f:spShP+2
    rep #$20
.a16
    lda a:1,x
    sta f:spNrec
    lda a:4,x
    sta f:spCells
    sep #$20
.a8
    plb
    sep #$10
.i8
    ; the screen: a set that is not the loaded one, or a big unit, needs it off
    lda f:spUSet
    cmp f:spSet
    bne @needoff
    rep #$20
.a16
    lda f:spCells
    cmp #SCENE_SMALL + 1
    sep #$20
.a8
    bcs @needoff
    lda f:EngBlankAck
    sta f:spBulk
    bra @loaded
@needoff:
    lda f:EngBlankAck
    bne @isoff
    CALL WaitVblankDisplayOff
@isoff:
    lda #$01
    sta f:spBulk
    lda f:spUSet
    cmp f:spSet
    beq @loaded
    jsr LoadSet
@loaded:
@restart:
    rep #$30
.a16
.i16
    lda f:spUnit
    clc
    adc #10
    sta f:spRec
    lda f:spNrec
    sta f:spRecN
@rec:
    lda f:spRecN
    bne @more
    jmp @records_done
@more:
    ; the record's fields
    sep #$20
.a8
    phb
    lda f:spUnit+2
    pha
    plb
    rep #$20
.a16
    LDXF spRec
    lda a:0,x
    sta f:spMap
    lda a:2,x
    sta f:spCnt
    lda a:4,x
    sta f:spSrc
    lda a:6,x
    sta f:spPsrc
    lda a:8,x
    sta f:spShOff
    lda f:spSrc                 ; the record's addresses are the unit's own (its place in rondo.msu): into the staged copy
    clc
    adc f:spDelta
    sta f:spSrc
    lda f:spPsrc
    beq :+
    clc
    adc f:spDelta
    sta f:spPsrc
:   sep #$20
.a8
    plb
    ; the VRAM record: map word, ROM source, bank, bytes
    rep #$20
.a16
    lda f:spMap
    clc
    adc #SCENE_MAP_WORD
    sta f:EngVqArg
    lda f:spSrc
    sta f:EngVqArg+2
    lda f:spCnt
    asl a
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    lda f:spUnit+2
    sta f:EngVqArg+4
    lda f:spBulk
    beq @small
    CALL MenuBulkAdd
    bra @queued
@small:
    ldx #VQ_BG
    jsl VqAdd__L
    bcc @queued
    ; refused: the screen goes off and the unit is drawn again through the bulk queue
    lda f:EngBlankAck
    bne @alreadyoff
    CALL WaitVblankDisplayOff
@alreadyoff:
    lda #$01
    sta f:spBulk
    lda f:spUSet
    cmp f:spSet
    bne @loadagain
    jmp @restart
@loadagain:
    jsr LoadSet
    jmp @restart
@queued:
    ; the menu shadow (cells as the original's code reads and writes them)
    jsr ShadowRecord
    rep #$30
.a16
.i16
    lda f:spRec
    clc
    adc #10
    sta f:spRec
    lda f:spRecN
    dec a
    sta f:spRecN
    jmp @rec
@records_done:
.a16
.i16
    sep #$30
.a8
.i8
    lda f:spUFlags
    and #$01
    beq @noshadow
    jsr ShadowFull
@noshadow:
    lda f:spBulk
    beq @fin
    jsl BulkSubmit__L
@fin:
    lda f:spUSpr
    clc
    rts

; Copies the record's PC Engine words (spPsrc, in the unit's bank) into the menu shadow at spShOff, row by row (a record of whole rows is 32 cells a row, the rows 256 bytes
; apart in the shadow). M = X = 8 on entry and exit.
ShadowRecord:
.a8
.i8
    lda f:spUFlags
    and #$02
    bne @shadow
    rts
@shadow:
    rep #$30
.a16
.i16
    lda f:spPsrc
    bne @shgo
    jmp @back
@shgo:
    ; rows: a record of whole 32-cell rows (count a multiple of 32 and starting at column 0) copies row by row, any other is one row
    lda f:spCnt
    and #$001F
    bne @one
    lda f:spMap
    and #$001F
    bne @one
    lda f:spCnt
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta f:spRows
    lda #$0020
    sta f:spW
    bra @go
@one:
    lda #$0001
    sta f:spRows
    lda f:spCnt
    sta f:spW
@go:
    sep #$20
.a8
    phb
    lda f:spUnit+2
    pha
    plb
    rep #$20
.a16
    LDYF spPsrc
    LDXF spShOff
@row:
    lda f:spW
    sta f:spN
@cell:
    lda a:0,y
    sta f:MenuMap,x
    iny
    iny
    inx
    inx
    lda f:spN
    dec a
    sta f:spN
    bne @cell
    ; the next row: back to the row's start, one row (256 bytes) down
    txa
    sec
    sbc f:spW
    sbc f:spW
    clc
    adc #$0100
    tax
    lda f:spRows
    dec a
    sta f:spRows
    bne @row
    sep #$20
.a8
    plb
    rep #$20                    ; (the jump into @back arrives 16-bit)
.a16
@back:
    sep #$30
.a8
.i8
@out:
    rts

; The folded title's whole shadow image (128 x 32 words, 8,192 bytes, an item of rondo.msu: spShP) fetched straight into the menu layer's shadow, MenuMap. M = X = 8.
ShadowFull:
.a8
.i8
    lda f:spShP+2
    sta f:EngMsuArg
    lda f:spShP
    sta f:EngMsuArg+1
    lda f:spShP+1
    sta f:EngMsuArg+2
    lda #<.loword(MenuMap)
    sta f:EngMsuArg+3
    lda #>.loword(MenuMap)
    sta f:EngMsuArg+4
    lda #.bankbyte(MenuMap)
    sta f:EngMsuArg+5
    lda #$00
    sta f:EngMsuArg+6
    lda #$20
    sta f:EngMsuArg+7
    jsl MsuFetch__L
    rts

; Loads the set number spUSet of the world: its tiles (and the text regions' tiles) into VRAM through the bulk queue, the tile-number table of the menu layer, the
; regions, the palettes. The screen is off. M = X = 8.
LoadSet:
.a8
.i8
    ; the set header's address: spSets + 3 * set
    rep #$30
.a16
.i16
    lda f:spUSet
    and #$00FF
    sta f:spTmp
    asl a
    clc
    adc f:spTmp
    clc
    adc f:spSets
    tax
    sep #$20
.a8
    phb
    lda f:spSets+2
    pha
    plb
    lda a:0,x
    sta f:spHdr
    lda a:1,x
    sta f:spHdr+1
    lda a:2,x
    sta f:spHdr+2
    plb
    ; the header (an item of rondo.msu: 12 + 7 bytes a part, at most 54; 64 are fetched) into SPS_SET; spHdr names the copy from here (spHdrMsu the original)
    lda f:spHdr
    sta f:spHdrMsu
    lda f:spHdr+1
    sta f:spHdrMsu+1
    lda f:spHdr+2
    sta f:spHdrMsu+2
    sta f:EngMsuArg             ; the virtual bank
    lda f:spHdr
    sta f:EngMsuArg+1
    lda f:spHdr+1
    sta f:EngMsuArg+2
    lda #<SPS_SET_W
    sta f:EngMsuArg+3
    lda #>SPS_SET_W
    sta f:EngMsuArg+4
    lda #^SPS_SET
    sta f:EngMsuArg+5
    lda #64
    sta f:EngMsuArg+6
    lda #$00
    sta f:EngMsuArg+7
    sep #$10
.i8
    jsl MsuFetch__L
    rep #$10
.i16
    rep #$20
.a16
    lda #SPS_SET_W
    sta f:spHdr
    sep #$20
.a8
    lda #^SPS_SET
    sta f:spHdr+2
    ; the header's fields
    phb
    lda f:spHdr+2
    pha
    plb
    LDXF spHdr
    lda a:2,x
    sta f:spNparts
    lda a:3,x
    sta f:spSFlags
    rep #$20
.a16
    lda a:4,x
    sta f:spNlut
    sep #$20
.a8
    lda a:6,x
    sta f:spLut
    lda a:7,x
    sta f:spLut+1
    lda a:8,x
    sta f:spLut+2
    lda a:9,x
    sta f:spPal
    lda a:10,x
    sta f:spPal+1
    lda a:11,x
    sta f:spPal+2
    plb
    ; the parts: tiles (and regions) to VRAM
    rep #$20
.a16
    lda f:spHdr
    clc
    adc #12
    sta f:spPartAt
    sep #$20
.a8
    lda f:spNparts
    sta f:spPartN
@part:
    lda f:spPartN
    beq @parts_done
    rep #$30
.a16
.i16
    sep #$20
.a8
    phb
    lda f:spHdr+2
    pha
    plb
    rep #$20
.a16
    LDXF spPartAt
    lda a:0,x
    ora #$8000                  ; bit 15: the bytes are in rondo.msu (the part's bank byte is its virtual bank, its address word the offset; kernel_scpu_main.s BulkRun)
    sta f:EngVqArg
    lda a:2,x
    sta f:EngVqArg+2
    lda a:5,x
    sta f:EngVqArg+5
    sep #$20
.a8
    lda a:4,x
    sta f:EngVqArg+4
    plb
    rep #$20
.a16
    lda f:spPartAt
    clc
    adc #7
    sta f:spPartAt
    sep #$30
.a8
.i8
    CALL MenuBulkAdd
    lda f:spPartN
    dec a
    sta f:spPartN
    rep #$10                    ; (@part is entered with 16-bit X the first time too)
.i16
    bra @part
@parts_done:
.a8
.i16
    sep #$10                    ; (the routines below are entered with 8-bit X)
.i8
    jsl BulkSubmit__L
    ; the tile-number table (the menu layer's cells convert through it) and the palettes
    lda f:spShadow
    beq @nolut
    jsr LoadLut
@nolut:
    jsr LoadPalettes
    jsr LoadRegions
    lda f:spUSet
    sta f:spSet
    rts

; MenuLut := the set's pairs (PC Engine tile number, SNES tile number).
LoadLut:
.a8
.i8
    rep #$30
.a16
.i16
    ldx #$0000
    lda #$0000
@clr:
    sta f:MLUT,x
    inx
    inx
    cpx #MENU_LUT_SIZE
    bcc @clr
    lda f:spNlut
    beq @out
    sta f:spN
    asl a
    asl a
    sta f:EngMsuArg+6           ; the table: 4 bytes a pair, an item of rondo.msu (spLut): fetched into SPS_LUT
    sep #$30
.a8
.i8
    lda f:spLut+2
    sta f:EngMsuArg
    lda f:spLut
    sta f:EngMsuArg+1
    lda f:spLut+1
    sta f:EngMsuArg+2
    lda #<SPS_LUT_W
    sta f:EngMsuArg+3
    lda #>SPS_LUT_W
    sta f:EngMsuArg+4
    lda #^SPS_LUT
    sta f:EngMsuArg+5
    jsl MsuFetch__L
    rep #$30
.a16
.i16
    lda #SPS_LUT_W
    sta f:spLut
    sep #$20
.a8
    lda #^SPS_LUT
    sta f:spLut+2
    phb
    lda f:spLut+2
    pha
    plb
    rep #$20
.a16
    LDYF spLut
@pair:
    lda a:0,y
    asl a
    tax
    lda a:2,y
    sta f:MLUT,x
    iny
    iny
    iny
    iny
    lda f:spN
    dec a
    sta f:spN
    bne @pair
    sep #$20
.a8
    plb
    rep #$20                    ; (the branch into @out arrives 16-bit)
.a16
@out:
    sep #$30
.a8
.i8
    rts

; The set's palette table or blob: bg_pal's map for the scene (BgPalMapPalettes: a table of 16 bytes, the PC Engine palette to the SNES palette; BgPalMapSet: a 1 KB map of
; the PC Engine entries to CGRAM colours), and the menu layer's copy of the table. zTemp00-02 are saved around the call.
LoadPalettes:
.a8
.i8
    lda f:spPal+2               ; the table (16 bytes) or the map blob (1,024) is an item of rondo.msu: fetched into SPS_PAL
    sta f:EngMsuArg
    lda f:spPal
    sta f:EngMsuArg+1
    lda f:spPal+1
    sta f:EngMsuArg+2
    lda #<SPS_PAL_W
    sta f:EngMsuArg+3
    lda #>SPS_PAL_W
    sta f:EngMsuArg+4
    lda #^SPS_PAL
    sta f:EngMsuArg+5
    lda f:spSFlags
    and #$02
    bne @big
    lda #16
    sta f:EngMsuArg+6
    lda #$00
    sta f:EngMsuArg+7
    bra @go
@big:
    lda #$00
    sta f:EngMsuArg+6
    lda #$04
    sta f:EngMsuArg+7
@go:
    jsl MsuFetch__L
    lda #<SPS_PAL_W
    sta f:spPal
    lda #>SPS_PAL_W
    sta f:spPal+1
    lda #^SPS_PAL
    sta f:spPal+2
    lda <zTemp00
    pha
    lda <zTemp01
    pha
    lda <zTemp02
    pha
    lda f:spPal
    sta <zTemp00
    lda f:spPal+1
    sta <zTemp01
    lda f:spPal+2
    sta <zTemp02
    lda f:spSFlags
    and #$02
    bne @blob
    ; the 16-byte table also goes to mvPalMap
    rep #$10
.i16
    phb
    lda f:spPal+2
    pha
    plb
    LDYF spPal
    ldx #$0000
@c:
    lda a:0,y
    sta f:MV + (mvPalMap - MenuVars),x
    iny
    inx
    cpx #$0010
    bcc @c
    plb
    sep #$10
.i8
    CALL BgPalMapPalettes
    bra @done
@blob:
    CALL BgPalMapSet
@done:
    pla
    sta <zTemp02
    pla
    sta <zTemp01
    pla
    sta <zTemp00
    rts

; The text regions of the menu layer: the five regions' places, and their tiles (the last five parts of the set) copied into the slot RAM so that the glyph overlays OR into
; what the picture has there. Sets without the regions clear the count.
LoadRegions:
.a8
.i8
    lda f:spSFlags
    and #$01
    bne @yes
    lda #$00
    sta f:MV + (mvNRegions - MenuVars)
    rts
@yes:
    rep #$30
.a16
.i16
    ldx #$0000
@r:
    lda f:RegionPce,x
    sta f:MV + (mvRegPce - MenuVars),x
    lda f:RegionSnes,x
    sta f:MV + (mvRegSnes - MenuVars),x
    lda #$0400
    sta f:MV + (mvRegLen - MenuVars),x
    lda #$FFFF
    sta f:MV + (mvSlotLo - MenuVars),x
    lda #$0000
    sta f:MV + (mvSlotHi - MenuVars),x
    inx
    inx
    cpx #SCENE_REGIONS * 2
    bcc @r
    sep #$20
.a8
    lda #SCENE_REGIONS
    sta f:MV + (mvNRegions - MenuVars)
    ; the regions' parts are the set's last five: part i of the header (SPS_SET) is at 12 + 7 * i; each is an item of rondo.msu (2,048 bytes), fetched into its slot of the
    ; menu layer's slot RAM ($800 bytes a slot) so that the glyph overlays OR into what the picture has there
    sep #$30
.a8
.i8
    lda f:spNparts
    sec
    sbc #SCENE_REGIONS
    sta f:spTmp                 ; the first region part
    lda #$00
    sta f:spTmp+2               ; region number
@copy:
    lda f:spTmp
    clc
    adc f:spTmp+2
    sta f:spTmp+4               ; part number
    asl a
    asl a
    asl a
    sec
    sbc f:spTmp+4               ; 7 * part
    clc
    adc #12
    tax                         ; the part's record in SPS_SET: vram word, address word, bank byte, length word
    lda f:SPS_SET+4,x
    sta f:EngMsuArg
    lda f:SPS_SET+2,x
    sta f:EngMsuArg+1
    lda f:SPS_SET+3,x
    sta f:EngMsuArg+2
    lda #$00
    sta f:EngMsuArg+3
    lda f:spTmp+2
    asl a
    asl a
    asl a                       ; region * 8 = the high byte of region * $800
    clc
    adc #>MenuSlotRam
    sta f:EngMsuArg+4
    lda #$40
    sta f:EngMsuArg+5
    lda #$00
    sta f:EngMsuArg+6
    lda #$08
    sta f:EngMsuArg+7
    jsl MsuFetch__L
    lda f:spTmp+2
    inc a
    sta f:spTmp+2
    cmp #SCENE_REGIONS
    bcc @copy
    rts
