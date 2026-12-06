; story: the native run-time half of scene worlds 1-9 (the opening's world, scenes 7/8/9; the story scenes 02 0A 0C 0E 58 5A 5C; the continue screen's list $6C).
; The data is tools/snes/native/story.py's (build/snes/native/story/: story_top.inc tables, story_rec.inc records and rewritten palette lists, the sty* FIXED and
; stm* MSU units): SNES tile slots (4bpp mode 1 sets, 8bpp mode 3 sets), SNES BG1 map words and 7-byte queue records, all made at build time.
;
; WRITTEN TO. The original: VramListFromIndex / the list channels' kind 2 (one list run, the channel freed) and kind 3 (a copy list: hold n / copy / restart / end, paused
; by zPaused bit 0; asm/rondo/system/list_channels.s:18-151, RunListChannel0111 in snes/game/front_end_copies.s), ClearScreenState's fill of the background table with
; the blank cell $0110 (asm/rondo/system/video.s:183), EndingEffectList's palette loads (asm/rondo/menu/ending.s, 6C:82E9). The contracts: scenepic_core.s's
; ScenePicLoadWorld / ScenePicList / ScenePicBand / ScenePicClear (same entry and exit). The hardware (snes/native_plan/snes_facts.md, MODE3_NOTES.txt section 1):
; mode 1 BG1 4bpp (a tile 16 words, map word = slot | palette << 10), mode 3 BG1 8bpp (a tile 32 words, the pixel its CGRAM entry, the map word's palette bits
; unused), BGnSC = map base >> 10 << 2 | 3 (64 x 64), VRAM written by the engine's DMA queues (VqAdd: queue 0 in the blank, the bulk queue with the screen off; a
; bulk record with VMADD bit 15 reads rondo.msu), CGRAM through the shadow EngCgram and PalDirty. Nothing here reads or writes a PC Engine address, map word, pattern
; word, colour number or command stream: every value sent is an SNES VRAM address, an SNES colour or a CGRAM entry the build made.
;
; SA-1 code, the engine's conventions (scenes.s, scenepic_core.s): D = $3000, M = X = 1 on entry and exit; BW-RAM long (`f:`), the game's channel arrays absolute
; (`a:`), as the game's own code reads them. The build (gamegen) puts `.include "call.inc"` in front of the file and makes the long entries (name__L).

.p816
.include "state.inc"
.include "menu_defs.inc"                ; (it includes engine.inc)
.include "bg_pal.inc"

.import StWorldTab, StUnitTab, StSetTab, StBandTab, StQuadTab, StSteps, StNoPal, StFadeTab, sty_fill_0000

.export StoryLoadWorld, StoryList, StoryBand, StoryClear, StoryBandUpdate, StoryChannelStep, StoryPaletteLoad, StoryMapBlank, StoryLeave
.export StoryFadeLoad, StoryEffectHead
.export StObjRes, StWorld, StFadeDone

.segment "CODE"
.a8
.i8

.ifndef ENG_PROFILE_SCENE
ENG_PROFILE_SCENE = 2               ; scenepic_defs.inc's value (engine.inc NEEDS 1 of scenepic_NOTES.txt)
.endif
ST_ROOMVALID    = $422400           ; bg_load.inc BgRoom + BgrValid (a scene's tiles replace the room's: the next stage entry loads its room again)
ST_MVON         = $400000 + mvOn    ; menu_'s mvOn: 0 keeps MenuFrame from sending the menu layer's shadow (the story worlds have none)
ST_MAGIC        = $A5

; ---- this file's BW-RAM variables: bank $40, $7700-$773F (ENGINE.md section 2: $40:7500-$77FF free; NEEDS in the report) ----
ST_VARS         = $407700
stWorld         = ST_VARS + $00     ; byte  the world set up (1-9); 0 none (StoryLeave)
StWorld         = stWorld           ; (exported: the channel and palette paths ask whether a story world is up)
stSetP1         = ST_VARS + $01     ; word  the set in VRAM + 1 (0 none)
stBandP1        = ST_VARS + $03     ; byte  the banded list on screen + 1 (0 none)
stBand          = ST_VARS + $04     ; byte  its band in VRAM
stMode          = ST_VARS + $05     ; byte  0 queue 0 (the screen is on), 1 the bulk queue (the screen is off)
stNew           = ST_VARS + $06     ; byte  1: the draw loaded a new set
stUnit          = ST_VARS + $07     ; word  the unit being drawn (global)
stUFlags        = ST_VARS + $09     ; byte  its flags
stUSpr          = ST_VARS + $0A     ; byte  1: its list also writes sprite cells (obj's)
stUN            = ST_VARS + $0B     ; word  its record count
stUPtr          = ST_VARS + $0D     ; 3     its records
stN             = ST_VARS + $10     ; word  records left of the run being sent
stPtr           = ST_VARS + $12     ; 3     the next record of that run
stSet           = ST_VARS + $15     ; word  the set being loaded or used
stCh            = ST_VARS + $17     ; byte  the channel being stepped
stList          = ST_VARS + $18     ; byte  a list number being looked up
stWant          = ST_VARS + $19     ; byte  the band wanted
stTmp           = ST_VARS + $1A     ; 4     scratch
stSave          = ST_VARS + $1E     ; 3     zTemp00-02 kept across the entries that promise it
stMagic         = ST_VARS + $21     ; byte  ST_MAGIC once a world is set up (BW-RAM is not cleared at boot)
StObjRes        = ST_VARS + $22     ; byte  sprite groups the mode 3 picture on screen takes (OBJ palettes 7 down): obj_pal's limit is 8 - StObjRes (NEEDS)
stCnt           = ST_VARS + $23     ; word  scratch count
stK             = ST_VARS + $25     ; word  scratch index
stRow           = ST_VARS + $27     ; byte  StoryMapBlank's row
stCol           = ST_VARS + $28     ; byte  its column
stQuadOn        = ST_VARS + $29     ; byte  1: a quadrant picture is on screen (StQuadTab)
stQuadOff       = ST_VARS + $2A     ; byte  its entry's offset in StQuadTab
stQuadQ         = ST_VARS + $2B     ; byte  the quadrant whose set is in VRAM (column bit 5 + 2 * row bit 5 of the map)
stQuadMask      = ST_VARS + $2C     ; byte  bit m: member m of the picture has been drawn (in the member order: the draw order)
stQuadM         = ST_VARS + $2D     ; byte  a member index
stQuadN         = ST_VARS + $2E     ; byte  the members
stCol16         = ST_VARS + $2F     ; word  a colour being faded
stOut16         = ST_VARS + $31     ; word  its faded value
StFadeDone      = ST_VARS + $33     ; byte  1: the last StoryFadeLoad faded the list's background palettes (EndingEffectFade then skips them), 0: it did not

UF_BULK         = $01               ; unit flag: the screen goes off and the bulk queue sends it (its sources may be MSU)
UF_BAND0        = $04               ; band 0 of a banded picture

; the table layouts (story.py write_data)
WT_LISTMAP      = 0                 ; StWorldTab: 16 bytes a world
WT_COPYMAP      = 3
WT_EFFMAP       = 6
WT_FADEMAP      = 9
UT_SET          = 0                 ; StUnitTab: 16 bytes a unit
UT_FLAGS        = 2
UT_SPR          = 3
UT_NREC         = 4
UT_REC          = 6
STB_MODE        = 0                 ; StSetTab: 32 bytes a set
STB_OBJRES      = 1
STB_NREC        = 2
STB_REC         = 4
STB_FILL        = 7
STB_FILLBLOB    = 9
STB_COL         = 12
STB_MAP         = 15
STB_BG1SC       = 17
STB_BGMODE      = 18
STB_IMG         = 19

STEP_HOLD       = $00               ; step streams (StSteps): $00 n hold
STEP_COPY       = $01               ; + a 7-byte queue record, sent through queue 0
STEP_RESTART    = $02
STEP_END        = $80               ; bit 7

; ================================================================================================================================================================
; WHAT IT DOES: Sets a story world up (ScenePicLoadWorld's contract for worlds 1-9): the screen goes off, the scene profile in mode 1 (BG1 tiles $0000, map $4000
; 64 x 64), the menu layer kept off, no set loaded, the BG1 map blank in both places a set may put it ($4000 for mode 1, $5000 for mode 3). The mode of each set is set
; when the set is loaded (StLoadSet).
; Entry: A the world (1-9; bit 7 ignored). Exit: A, X, Y changed; the screen stays off (bg_raster's FrameVideoSetup turns it on).
StoryLoadWorld:
.a8
.i8
    and #$7F
    sta f:stWorld
    lda #$00
    sta f:ST_ROOMVALID
    sta f:ST_MVON
    sta f:$400000 + mvNRegions  ; the front end's glyph regions are not this world's: the menu layer has none (its MenuTileAt then finds only sprite places)
    sta f:stBandP1
    sta f:stBand
    sta f:stQuadOn
    sta f:StObjRes
    sta f:stSetP1
    sta f:stSetP1+1
    CALL WaitVblankDisplayOff
    lda #ENG_PROFILE_SCENE
    sta f:EngSceneKind
    lda #$01
    sta f:EngPpu + PPU_BGMODE
    lda #$43                    ; ($4000 >> 10) << 2 | 3: 64 x 64
    sta f:EngPpu + PPU_BG1SC
    lda #$50
    sta f:EngPpu + PPU_BG2SC
    lda #$00
    sta f:EngPpu + PPU_BG12NBA
    lda #$01
    sta f:EngPpuDirty
    lda #ST_MAGIC
    sta f:stMagic
    rep #$20
.a16
    lda #$4000
    jsr StZeroMap
    lda #$5000
    jsr StZeroMap
    sep #$20
.a8
    jsl BulkSubmit__L
    rts

; WHAT IT DOES: Forgets the story world: called when another picture world (the front end's world 0) or a room takes the screen, so StWorld reads 0 and nothing here
; draws until StoryLoadWorld. Entry: none. Exit: A changed.
StoryLeave:
.a8
.i8
    lda #$00
    sta f:stWorld
    sta f:stMagic
    sta f:stBandP1
    sta f:stQuadOn
    sta f:StObjRes
    rts

; Adds four bulk records of the blank map (1,024 zero words each, sty_fill_0000) at the map base in A (16-bit). M = 0 on entry and exit, X = 1.
StZeroMap:
.a16
    sta f:EngVqArg+0
    lda #.loword(sty_fill_0000)
    sta f:EngVqArg+2
    lda #$0800
    sta f:EngVqArg+5
    sep #$20
.a8
    lda #^sty_fill_0000
    sta f:EngVqArg+4
    jsr StAdd4
    rep #$20
.a16
    rts

; Adds the record in EngVqArg to the bulk queue four times, VMADD + $400 each time (the map's four 32 x 32 screens). Exit: A, X, Y changed. M = X = 1.
StAdd4:
.a8
.i8
    ldy #$04
@screen:
    phy
    jsr StBulkAdd
    rep #$20
.a16
    lda f:EngVqArg+0
    clc
    adc #$0400
    sta f:EngVqArg+0
    sep #$20
.a8
    ply
    dey
    bne @screen
    rts

; Adds the record in EngVqArg to the bulk queue; when the queue refuses (full) what it holds is handed to the S-CPU (BulkSubmit) and the record added again. The
; screen must be off. Exit: A, X, Y changed.
StBulkAdd:
.a8
.i8
@again:
    rep #$20
.a16
    lda #ENG_UNITS_OFF
    sta f:EngBudget
    sep #$20
.a8
    ldx #VQ_BULK
    jsl VqAdd__L
    bcc @done
    jsl BulkSubmit__L
    bra @again
@done:
    rts

; The screen off, if it is not. Exit: A, X, Y changed.
StScreenOff:
.a8
.i8
    lda f:EngBlankAck           ; off now, and staying off (no display-on request pending from this frame's FrameVideoSetup): nothing to wait for
    beq @wait
    lda f:EngDisplayWant
    bmi @off
@wait:
    CALL WaitVblankDisplayOff   ; (re)asks for the forced blank and waits until the blank has applied it: BulkSubmit's S-CPU side runs only then
@off:
    rts

; zTemp00-02 kept in stSave / given back (the entries that keep them). A changed.
StSaveZ:
.a8
    lda <zTemp00
    sta f:stSave
    lda <zTemp01
    sta f:stSave+1
    lda <zTemp02
    sta f:stSave+2
    rts
StLoadZ:
.a8
    lda f:stSave
    sta <zTemp00
    lda f:stSave+1
    sta <zTemp01
    lda f:stSave+2
    sta <zTemp02
    rts

; ================================================================================================================================================================
; WHAT IT DOES: Draws the picture of the original's list A in the world set up (ScenePicList's contract): the list's unit (its cells as SNES map words, and the tiles it
; rewrites); its set is loaded first when it is not the one in VRAM (screen off). A unit flagged BULK, or any unit while the screen is off, goes through the bulk queue
; (screen off); a small one through queue 0 with the screen on, and if the queue refuses a record the whole unit is sent again with the screen off (the records are plain
; writes: sending one twice changes nothing).
; Entry: A the list number. Exit: C clear drawn, A nonzero when the list also writes sprite cells (the caller gives the list to ObjLoadList), A zero otherwise;
; C set the world has no unit for the list. X, Y and zTemp00-02 kept.
StoryList:
.a8
.i8
    phx
    phy
    sta f:stList
    jsr StSaveZ
    jsr StQuadList              ; a quadrant picture or one of its lists: drawn there
    bcc @drawn
    jsr StLookup
    bcs @none
    jsr StDrawUnit
@drawn:
    jsr StLoadZ
    lda f:stUSpr
    ply
    plx
    clc
    rts
@none:
    jsr StLoadZ
    ply
    plx
    sec
    rts

; stUnit := the unit of list stList in the world set up (its list map). Exit: C clear found, C set none (no world, list $80 or above, no unit). A, X, Y, zTemp00-02 changed.
StLookup:
.a8
.i8
    lda f:stMagic
    cmp #ST_MAGIC
    bne @no
    lda f:stList
    bmi @no
    jsr StWorldPtr              ; X = the world's row in StWorldTab (16-bit X on return, M = 1)
    lda f:StWorldTab+WT_LISTMAP+2,x
    sta <zTemp02
    rep #$20
.a16
    lda f:StWorldTab+WT_LISTMAP,x
    sta <zTemp00
    lda f:stList
    and #$007F
    asl a
    tay
    lda [<zTemp00],y
    cmp #$FFFF
    beq @no16
    sta f:stUnit
    sep #$30
.a8
.i8
    clc
    rts
@no16:
    sep #$30
.a8
.i8
@no:
    sec
    rts

; X := 16 * world (the world's row in StWorldTab), X 16-bit on return, M = 1. A changed. Entry M = X = 1.
StWorldPtr:
.a8
.i8
    rep #$30
.a16
.i16
    lda f:stWorld
    and #$000F
    asl a
    asl a
    asl a
    asl a
    tax
    sep #$20
.a8
    rts

; ----------------------------------------------------------------------------------------------------------------------------------------------------------------
; Draws unit stUnit: the screen, the set, the records. Exit: A, X, Y, zTemp00-02 changed. M = X = 1.
StDrawUnit:
.a8
.i8
    rep #$30
.a16
.i16
    lda f:stUnit
    asl a
    asl a
    asl a
    asl a
    tax                         ; the unit's entry (16 bytes)
    lda f:StUnitTab+UT_SET,x
    sta f:stSet
    lda f:StUnitTab+UT_NREC,x
    sta f:stUN
    lda f:StUnitTab+UT_REC,x
    sta f:stUPtr
    sep #$20
.a8
    lda f:StUnitTab+UT_REC+2,x
    sta f:stUPtr+2
    lda f:StUnitTab+UT_FLAGS,x
    sta f:stUFlags
    lda f:StUnitTab+UT_SPR,x
    sta f:stUSpr
    sep #$10
.i8
    lda #$00
    sta f:stNew
    lda f:stUFlags
    and #UF_BULK
    sta f:stMode                ; a big unit (or one with MSU sources): the bulk queue, the screen off
    lda f:EngBlankAck
    beq :+
    lda f:EngDisplayWant
    bpl :+                      ; the blank applied is the last frame's: this frame's FrameVideoSetup already asked for the display, so queue 0 goes before the display-on
    lda #$01
    sta f:stMode                ; the screen is off, and stays off (a forced blank requested this frame)
:   rep #$20
.a16
    lda f:stSet
    inc a
    cmp f:stSetP1
    sep #$20
.a8
    beq @screen                 ; its set is in VRAM
    lda #$01
    sta f:stNew
    sta f:stMode
    jsr StScreenOff
    jsr StLoadSet
    bra @send
@screen:
    lda f:stMode
    beq @send
    jsr StScreenOff
@send:
    rep #$20
.a16
    lda f:stUN
    sta f:stN
    lda f:stUPtr
    sta f:stPtr
    sep #$20
.a8
    lda f:stUPtr+2
    sta f:stPtr+2
    jsr StSend
    bcc @done
    lda #$01                    ; queue 0 refused a record: the screen goes off and the unit is sent whole through the bulk queue
    sta f:stMode
    jsr StScreenOff
    bra @send
@done:
    lda f:stUFlags
    and #UF_BAND0
    beq @out
    lda f:stList                ; a banded picture's band 0 is on screen
    inc a
    sta f:stBandP1
    lda #$00
    sta f:stBand
@out:
    rts

; Sends stN records from stPtr (7-byte queue records) in the mode stMode: queue 0 (0) or the bulk queue (1, handed to the S-CPU at the end).
; Exit: C clear all sent; C set queue 0 refused one (mode 0 only; the records before it went). A, X, Y, zTemp00-02 changed.
StSend:
.a8
.i8
@next:
    rep #$20
.a16
    lda f:stN
    beq @finished
    lda f:stPtr
    sta <zTemp00
    sep #$20
.a8
    lda f:stPtr+2
    sta <zTemp02
    ldy #$00
@copy:
    lda [<zTemp00],y
    tyx
    sta f:EngVqArg,x
    iny
    cpy #VQ_RECORD
    bne @copy
    lda f:stMode
    bne @bulk
    ldx #VQ_BG
    jsl VqAdd__L
    bcs @refused
    bra @advance
@bulk:
    jsr StBulkAdd
@advance:
    rep #$20
.a16
    lda f:stPtr
    clc
    adc #VQ_RECORD
    sta f:stPtr
    lda f:stN
    dec a
    sta f:stN
    sep #$20
.a8
    bra @next
@finished:
    sep #$20
.a8
    lda f:stMode
    beq @ok
    jsl BulkSubmit__L
@ok:
    clc
    rts
@refused:
    sec
    rts

; ----------------------------------------------------------------------------------------------------------------------------------------------------------------
; Loads set stSet into VRAM with the screen off: its mode (BGMODE, BG1SC: mode 1 map $4000, mode 3 map $5000; BG1 tiles at $0000), its tiles from slot 0 (its
; records: bulk, MSU), the map filled with its blank cell, its CGRAM image (StImage), bg_pal's palette map (mode 1 the set's, as the front end's sets; mode 3 the map
; that draws no original palette, StNoPal: its colours are SNES entries, its image and StoryPaletteLoad), StObjRes. The banded picture is forgotten.
; Exit: A, X, Y, zTemp00-02 changed. M = X = 1.
StLoadSet:
.a8
.i8
    jsr StSetPtr                ; X = the set's entry (16-bit), M = 1
    lda f:StSetTab+STB_BGMODE,x
    sta f:EngPpu + PPU_BGMODE
    lda f:StSetTab+STB_BG1SC,x
    sta f:EngPpu + PPU_BG1SC
    lda #$00
    sta f:EngPpu + PPU_BG12NBA
    lda #$01
    sta f:EngPpuDirty
    lda f:StSetTab+STB_OBJRES,x
    sta f:StObjRes
    rep #$20
.a16
    lda f:StSetTab+STB_REC,x
    sta f:stPtr
    lda f:StSetTab+STB_NREC,x
    sta f:stN
    sep #$20
.a8
    lda f:StSetTab+STB_REC+2,x
    sta f:stPtr+2
    sep #$10
.i8
    lda #$01
    sta f:stMode
    jsr StSend                  ; the tiles (bulk; handed to the S-CPU)
    jsr StFillMap               ; the map: the set's blank cell everywhere
    jsl BulkSubmit__L
    jsr StSetPtr
    jsr StImage                 ; the set's CGRAM image
    jsr StSetPtr
    lda f:StSetTab+STB_COL,x    ; bg_pal's palette map: mode 1 the set's (original palette P -> SNES palette, $FF not drawn), mode 3 StNoPal
    sta <zTemp00
    lda f:StSetTab+STB_COL+1,x
    sta <zTemp01
    lda f:StSetTab+STB_COL+2,x
    sta <zTemp02
    sep #$10
.i8
    CALL BgPalMapPalettes
    rep #$20
.a16
    lda f:stSet
    inc a
    sta f:stSetP1
    sep #$20
.a8
    lda #$00
    sta f:stBandP1
    rts

; X := 32 * stSet (the set's entry in StSetTab), X 16-bit on return, M = 1. A changed.
StSetPtr:
    rep #$30
.a16
.i16
    lda f:stSet
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    sep #$20
.a8
    rts

; The set's CGRAM image (the colours the palette lists have put when its first picture is drawn, made at build time) into EngCgram: entries 0-127 (mode 1: the
; 8 BG palettes; its image is 256 bytes); mode 3 also the eight entries 128 + 16p (never shown by a sprite) and the whole sprite groups p = 7 down to 8 - objres
; (its image is 512 bytes). Then the palettes written are marked for the blank (mode 1: 0-7; mode 3: all 16; the screen is off: the budget is the bulk one).
; Entry: X the set's entry (16-bit), M = 1. Exit: M = X = 1; A, X, Y, zTemp00-02 changed.
StImage:
.a8
.i16
    lda f:StSetTab+STB_IMG,x
    sta <zTemp00
    lda f:StSetTab+STB_IMG+1,x
    sta <zTemp01
    lda f:StSetTab+STB_IMG+2,x
    sta <zTemp02
    lda f:StSetTab+STB_OBJRES,x
    sta f:stTmp                 ; groups taken
    lda f:StSetTab+STB_MODE,x
    sta f:stTmp+1
    rep #$20
.a16
    ldy #$0000                  ; entries 0-127
@low:
    lda [<zTemp00],y
    tyx
    sta f:EngCgram,x
    iny
    iny
    cpy #$0100
    bcc @low
    lda f:stTmp+1
    and #$00FF
    cmp #$0003
    beq :+
    lda #$0008                  ; mode 1: palettes 0-7
    sta f:stCnt
    bra @mark
:   ldy #$0100                  ; the eight entries 128 + 16p
@one:
    lda [<zTemp00],y
    tyx
    sta f:EngCgram,x
    tya
    clc
    adc #$0020
    tay
    cpy #$0200
    bcc @one
    lda f:stTmp                 ; the groups: p = 7 down to 8 - objres, entries 128 + 16p + 1 .. 15
    and #$00FF
    sta f:stCnt
    lda #$01E2                  ; byte offset of entry 241 (group 7's first)
    sta f:stK
@group:
    lda f:stCnt
    beq @all
    dec a
    sta f:stCnt
    lda f:stK
    tay
    ldx #$000F
@g:
    lda [<zTemp00],y
    phx
    tyx
    sta f:EngCgram,x
    plx
    iny
    iny
    dex
    bne @g
    lda f:stK
    sec
    sbc #$0020
    sta f:stK
    bra @group
@all:
    lda #$0010                  ; mode 3: all 16 palettes
    sta f:stCnt
@mark:
    sep #$30
.a8
.i8
    ldy #$00
@pal:
    phy
    rep #$20
.a16
    lda #ENG_UNITS_OFF
    sta f:EngBudget
    sep #$20
.a8
    tya
    CALL PalDirty
    ply
    iny
    tya
    cmp f:stCnt
    bcc @pal
    rts

; Adds the four fill records of set stSet (its fill blob, 1,024 words of its blank cell) at its map base to the bulk queue. The screen must be off.
; Exit: A, X, Y changed. M = X = 1.
StFillMap:
.a8
.i8
    jsr StSetPtr
    rep #$20
.a16
    lda f:StSetTab+STB_MAP,x
    sta f:EngVqArg+0
    lda f:StSetTab+STB_FILLBLOB,x
    sta f:EngVqArg+2
    lda #$0800
    sta f:EngVqArg+5
    sep #$20
.a8
    lda f:StSetTab+STB_FILLBLOB+2,x
    sta f:EngVqArg+4
    sep #$10
.i8
    jmp StAdd4

; ================================================================================================================================================================
; WHAT IT DOES: The story worlds' half of ClearScreenState (ScenePicClear's contract): the BG1 map blanked, as the original fills its whole table with the blank cell
; $0110: the loaded set's blank cell at its map base (no set yet: zeros at $4000), with the screen off (put off when it is not). Does nothing outside the scene profile or
; before a world is set up. Entry: none. Exit: A, X, Y changed; zTemp00-02 kept.
StoryClear:
.a8
.i8
    lda f:EngSceneKind
    cmp #ENG_PROFILE_SCENE
    bne @out
    lda f:stMagic
    cmp #ST_MAGIC
    bne @out
    lda #$00
    sta f:stQuadOn              ; a new screen: the quadrant picture is gone
    jsr StScreenOff
    rep #$20
.a16
    lda f:stSetP1
    beq @none
    dec a
    sta f:stSet
    sep #$20
.a8
    jsr StFillMap
    jsl BulkSubmit__L
    rts
@none:
.a16
    lda #$4000
    jsr StZeroMap
    sep #$20
.a8
    jsl BulkSubmit__L
@out:
    rts

; ================================================================================================================================================================
; WHAT IT DOES: Draws band X of the banded picture of list A (ScenePicBand's contract; scene 0A's list 6, story.py BAND_LISTS: rows 0 .. cut - 1 band 0, the rest band 1,
; each its own set, the switch with the screen off). Band 0 is the list's own unit, band k >= 1 the unit StBandTab names + k - 1.
; Entry: A the list, X the band. Exit: as StoryList (C set: the list has no bands in this world). X, Y, zTemp00-02 kept.
StoryBand:
.a8
.i8
    phx
    phy
    sta f:stList
    txa
    sta f:stWant
    jsr StSaveZ
    jsr StBandEntry             ; X = the entry's offset (C set: not banded)
    bcs @gone
    lda f:stWant
    beq @band0
    cmp f:StBandTab+4,x
    bcs @gone                   ; no such band
    rep #$20
.a16
    and #$00FF
    clc
    adc f:StBandTab+2,x
    dec a
    sta f:stUnit
    sep #$20
.a8
    bra @draw
@band0:
    jsr StLookup
    bcs @gone
@draw:
    jsr StDrawUnit
    lda f:stList
    inc a
    sta f:stBandP1
    lda f:stWant
    sta f:stBand
    jsr StLoadZ
    lda f:stUSpr
    ply
    plx
    clc
    rts
@gone:
    jsr StLoadZ
    ply
    plx
    sec
    rts

; Finds (stWorld, stList) in StBandTab (8-byte entries; a world byte $FF ends). Exit: X the entry's offset, C clear found; C set not banded. A, X changed.
StBandEntry:
.a8
.i8
    ldx #$00
@next:
    lda f:StBandTab,x
    cmp #$FF
    beq @no
    cmp f:stWorld
    bne @skip
    lda f:StBandTab+1,x
    cmp f:stList
    beq @yes
@skip:
    txa
    clc
    adc #$08
    tax
    bra @next
@yes:
    clc
    rts
@no:
    sec
    rts

; WHAT IT DOES: The scroll's half of the band switch: A is the map row at the top of the screen (scroll Y >> 3, 0-63). When the banded picture on screen has the other
; band for that row (band 1 from StBandTab's first row of band 1), the band is drawn. A quadrant picture on screen: StQuadUpdate. Nothing when neither is on screen.
; Entry: A the top row. Exit: A, X, Y changed; zTemp00-02 kept.
StoryBandUpdate:
.a8
.i8
    sta f:stTmp
    lda f:stQuadOn
    beq :+
    jmp StQuadUpdate
:   lda f:stBandP1
    beq @out
    dec a
    sta f:stList
    jsr StBandEntry
    bcs @out
    ldy #$00
    lda f:stTmp
    cmp f:StBandTab+5,x
    bcc @have
    iny
@have:
    tya
    cmp f:stBand
    beq @out
    tax
    lda f:stList
    jmp StoryBand
@out:
    rts

; ----------------------------------------------------------------------------------------------------------------------------------------------------------------
; Quadrant pictures (story.py QUAD_LISTS: scene 0E's list $0D with $12 and $13 over it, more tiles on the map at once than a set holds; the script shows one 32 x 32
; quadrant at a time with its SetScroll commands). Each member list is four units, one per quadrant, quadrant q's in quadrant q's set. The quadrant on screen is the
; scroll's: column bit = the game's ScrollX high byte bit 0 (256 pixels = 32 columns), row bit = the top map row's bit 5.

; The quadrant of the game's scroll now, from the scroll bytes (ScrollX / ScrollY high bytes, bit 0 each). Exit: A the quadrant (0-3). M = X = 1.
StQuadNow:
.a8
.i8
    lda a:ScrollY+1
    and #$01
    asl a
    sta f:stTmp+3
    lda a:ScrollX+1
    and #$01
    ora f:stTmp+3
    rts

; Draws list stList if it is a quadrant picture (StQuadTab's list for this world: the picture starts, member 0 drawn) or a member of the one on screen (its bit set,
; drawn): its unit of the quadrant in VRAM (the picture's start: the scroll's quadrant). Exit: C clear drawn (stUSpr as StDrawUnit leaves it), C set neither (a
; quadrant picture on screen is forgotten when another list is drawn over it). A, X, Y, zTemp00-02 changed.
StQuadList:
.a8
.i8
    lda f:stQuadOn
    beq @base
    lda f:stQuadOff
    tax
    jsr StQuadFind              ; member of the picture on screen?
    bcs @notmember
    lda f:stQuadM
    tay
    lda #$01                    ; its bit
    cpy #$00
    beq @bit
@sh:
    asl a
    dey
    bne @sh
@bit:
    ora f:stQuadMask
    sta f:stQuadMask
    jmp StQuadDrawM
@notmember:
    lda #$00
    sta f:stQuadOn
@base:
    ldx #$00                    ; a quadrant picture of this world?
@next:
    lda f:StQuadTab,x
    cmp #$FF
    beq @no
    cmp f:stWorld
    bne @skip
    lda f:StQuadTab+1,x
    cmp f:stList
    beq @start
@skip:
    lda f:StQuadTab+2,x         ; next entry: 4 + 10 * members
    asl a
    sta f:stTmp+3
    asl a
    asl a
    clc
    adc f:stTmp+3
    clc
    adc #$04
    sta f:stTmp+3
    txa
    clc
    adc f:stTmp+3
    tax
    bra @next
@no:
    sec
    rts
@start:
    txa
    sta f:stQuadOff
    lda f:StQuadTab+2,x
    sta f:stQuadN
    lda #$01
    sta f:stQuadOn
    sta f:stQuadMask            ; member 0, the picture
    lda #$00
    sta f:stQuadM
    jsr StQuadNow
    sta f:stQuadQ
    jmp StQuadDrawM

; Finds stList among the members of the entry at X. Exit: C clear found, stQuadM its index; C set not a member. A, Y changed; X kept.
StQuadFind:
.a8
.i8
    lda #$00
    sta f:stQuadM
    txa
    clc
    adc #$04
    tay                         ; Y = the member's offset
@m:
    lda f:stQuadM
    cmp f:stQuadN
    bcs @no
    phx
    tyx
    lda f:StQuadTab,x
    plx
    cmp f:stList
    beq @yes
    tya
    clc
    adc #$0A
    tay
    lda f:stQuadM
    inc a
    sta f:stQuadM
    bra @m
@yes:
    clc
    rts
@no:
    sec
    rts

; Draws member stQuadM's unit of quadrant stQuadQ (the entry at stQuadOff). Exit: C clear; A, X, Y, zTemp00-02 changed.
StQuadDrawM:
.a8
.i8
    lda f:stQuadM               ; offset = entry + 4 + 10 * m + 2 + 2 * q
    asl a
    sta f:stTmp+3
    asl a
    asl a
    clc
    adc f:stTmp+3
    clc
    adc f:stQuadOff
    clc
    adc #$06
    sta f:stTmp+3
    lda f:stQuadQ
    asl a
    clc
    adc f:stTmp+3
    tax
    lda f:StQuadTab,x
    sta f:stUnit
    lda f:StQuadTab+1,x
    sta f:stUnit+1
    jsr StDrawUnit
    clc
    rts

; The scroll's half for a quadrant picture: A the top map row. When the scroll's quadrant is not the one in VRAM, its set is loaded (screen off) and every member
; drawn so far is drawn again in that quadrant, in the draw order. Exit: A, X, Y changed; zTemp00-02 kept.
StQuadUpdate:
.a8
.i8
    lda f:stTmp
    and #$20                    ; row bit 5 -> quadrant bit 1
    lsr a
    lsr a
    lsr a
    lsr a
    sta f:stTmp+3
    lda a:ScrollX+1
    and #$01
    ora f:stTmp+3
    cmp f:stQuadQ
    beq @out
    sta f:stQuadQ
    jsr StSaveZ
    jsr StScreenOff
    lda #$00
    sta f:stQuadM
@m:
    lda f:stQuadM
    cmp f:stQuadN
    bcs @done
    tay
    lda f:stQuadMask
@sh:
    cpy #$00
    beq @bit
    lsr a
    dey
    bra @sh
@bit:
    lsr a
    bcc @skip
    jsr StQuadDrawM
@skip:
    lda f:stQuadM
    inc a
    sta f:stQuadM
    bra @m
@done:
    jsr StLoadZ
@out:
    rts

; ================================================================================================================================================================
; WHAT IT DOES: One frame of list channel X in a story world: the native form of RunListChannel0111 (front_end_copies.s; list_channels.s:18-151) for kinds 2 and 3.
;   Kind 2: the channel's list (ListChannelList) is drawn (StoryList) and the channel freed.
;   Kind 3: the channel steps copy list ListChannelList (the world's copy map: its step stream in StSteps). Nothing while zPaused bit 0 is set. The first frame (Place 0)
;   puts Place 1 and the stream's first command at ListWord; a stream made for another set than the one in VRAM frees the channel (its records name that set's slots).
;   A frame with Hold not 0 only counts it down. Otherwise the commands run until one ends the frame: HOLD sets Hold to n (the next command runs n + 1 frames later) and
;   returns, COPY sends its record (the SNES tile frame the build made) through queue 0 and goes on, RESTART goes back to the first command in the same frame, END frees
;   the channel. A refused record: the channel stays on it and tries again next frame.
;   Kind 1 (a sequence of lists): no script of these worlds starts one: C set.
; Entry: A the kind (not 0), X the channel (0-7). Exit: C clear handled, C set kind 1; A, Y, zTemp00-02 changed, X the channel.
StoryChannelStep:
.a8
.i8
    cmp #$03
    beq @kind3
    cmp #$01
    bne @kind2
    sec
    rts
@kind2:
    lda a:ListChannelList,x
    jsr StoryList               ; X kept
    jsr StFreeChannel
    clc
    rts
@kind3:
    txa
    sta f:stCh
    lda <zPaused
    lsr a
    bcs @ret
    lda a:ListChannelPlace,x
    bne @placed
    inc a:ListChannelPlace,x
    jsr StFirstWord             ; C set: no stream for this list on this set
    bcc @exec
    lda f:stCh
    tax
    jsr StFreeChannel
    clc
    rts
@placed:
    lda a:ListChannelHold,x
    beq @exec
    dec a:ListChannelHold,x
@ret:
    clc
    rts
@exec:
    rep #$30
.a16
.i16
    lda f:stCh
    and #$00FF
    asl a
    tay                         ; Y = 2 * channel: ListWord's element
    lda a:ListWord,y
    tax                         ; X = the command's offset in StSteps
    sep #$20
.a8
    lda f:StSteps,x
    bpl :+
    jmp @end
:   bne :+
    jmp @hold
:   cmp #STEP_RESTART
    bne @copy
    jmp @restart
@copy:
    lda f:StSteps+1,x           ; COPY: the record after the command byte
    sta f:EngVqArg+0
    lda f:StSteps+2,x
    sta f:EngVqArg+1
    lda f:StSteps+3,x
    sta f:EngVqArg+2
    lda f:StSteps+4,x
    sta f:EngVqArg+3
    lda f:StSteps+5,x
    sta f:EngVqArg+4
    lda f:StSteps+6,x
    sta f:EngVqArg+5
    lda f:StSteps+7,x
    sta f:EngVqArg+6
    sep #$10
.i8
    ldx #VQ_BG
    jsl VqAdd__L
    bcs @refused
    rep #$30
.a16
.i16
    lda f:stCh
    and #$00FF
    asl a
    tay
    lda a:ListWord,y
    clc
    adc #VQ_RECORD + 1
    sta a:ListWord,y            ; the next command
    sep #$30
.a8
.i8
    jmp @exec
@refused:
    lda f:stCh
    tax
    clc
    rts
@hold:
    lda f:StSteps+1,x           ; HOLD n
    sep #$10
.i8
    pha
    lda f:stCh
    tax
    pla
    sta a:ListChannelHold,x
    rep #$20
.a16
    lda a:ListWord,y
    clc
    adc #$0002
    sta a:ListWord,y
    sep #$20
.a8
    clc
    rts
@restart:
    sep #$10
.i8
    jsr StFirstWord
    bcs @end                    ; the set in VRAM changed under the channel: its records no longer name it
    jmp @exec
@end:
    sep #$10
.i8
    lda f:stCh
    tax
    jsr StFreeChannel
    clc
    rts

; ListWord of channel stCh := the first command of its copy list's stream (the world's copy map by ListChannelList; the stream's set word skipped).
; Exit: C clear; C set the world has no stream for the list, or it was made for another set than the one in VRAM. X the channel; A, Y, zTemp00-02 changed. M = X = 1.
StFirstWord:
.a8
.i8
    jsr StWorldPtr
    lda f:StWorldTab+WT_COPYMAP+2,x
    sta <zTemp02
    rep #$20
.a16
    lda f:StWorldTab+WT_COPYMAP,x
    sta <zTemp00
    sep #$30
.a8
.i8
    lda f:stCh
    tax
    lda a:ListChannelList,x
    cmp #$08
    bcs @no
    rep #$30
.a16
.i16
    and #$0007
    asl a
    tay
    lda [<zTemp00],y
    cmp #$FFFF
    beq @no16
    tax                         ; the stream's offset
    lda f:StSteps,x             ; the set it was made for
    inc a
    cmp f:stSetP1
    bne @no16
    inx
    inx
    lda f:stCh
    and #$00FF
    asl a
    tay
    txa
    sta a:ListWord,y
    sep #$30
.a8
.i8
    lda f:stCh
    tax
    clc
    rts
@no16:
    sep #$30
.a8
.i8
@no:
    lda f:stCh
    tax
    sec
    rts

; Frees channel X as the original does: Kind, List, Hold and Place cleared.
StFreeChannel:
.a8
.i8
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    rts

; ================================================================================================================================================================
; WHAT IT DOES: Finds the SNES form of palette list stList for the set in VRAM: the list the build rewrote for that set (StEffTab: .byte timer, rounds, then one word a
; load, the load's run list in the same bank, $FFFF ends). The timer, the rounds and the loads are the original list's (palettes.py loads: its first byte, its second,
; and one load per 4-byte entry up to the entry that starts $FF); only the colours are SNES runs.
; Entry: stList the list. M = X = 1. Exit: C clear found, zTemp00-02 the list (long); C set none (no world, a negative list, or no form for the set in VRAM), zTemp00-02
; changed. A, X changed; M = X = 1.
StEffFind:
.a8
.i8
    lda f:stMagic
    cmp #ST_MAGIC
    beq :+
    jmp @no8
:   lda f:stList
    bpl :+
    jmp @no8
:   jsr StWorldPtr
.i16                                ; StWorldPtr returns X 16-bit (M = 1): the index immediates below are words
    lda f:StWorldTab+WT_EFFMAP+2,x
    sta <zTemp02
    sta f:stTmp+2               ; the effect map's bank: its entries are in the same bank
    rep #$20
.a16
    lda f:StWorldTab+WT_EFFMAP,x
    sta <zTemp00
    lda f:stList
    and #$007F
    asl a
    tay
    lda [<zTemp00],y
    bne :+
    jmp @no16
:   sta <zTemp00                ; the list's entries: (set word, ptr3) until a set word $FFFF
    ldy #$0000
@find:
    lda [<zTemp00],y
    cmp #$FFFF
    bne :+
    jmp @no16
:   inc a
    cmp f:stSetP1
    beq @found
    iny
    iny
    iny
    iny
    iny
    bra @find
@found:
    iny
    iny
    lda [<zTemp00],y            ; the rewritten list (ptr3)
    sta f:stTmp
    iny
    lda [<zTemp00],y
    sta f:stTmp+1
    lda f:stTmp
    sta <zTemp00
    sep #$20
.a8
    lda f:stTmp+2
    sta <zTemp02                ; zTemp00-02: .byte timer, rounds, then a word (same bank) a load, $FFFF ends
    sep #$30
.a8
.i8
    clc
    rts
@no16:
    sep #$30
.a8
.i8
@no8:
    sec
    rts

; ================================================================================================================================================================
; WHAT IT DOES: The SNES form of a palette list's head, for EndingEffectList (ending.s 6C:82E9) while a story world is up: the world's own list for the set in VRAM, in
; place of the stage overlay's copy (gamedata.py ENDING: sector $0251's tables, which are not the world's: the opening's overlay holds other lists under the same numbers).
; Entry: A the palette list. Exit: C clear: zTemp00-02 the list (long: .byte timer, rounds, then a word a load, $FFFF ends; StoryPaletteLoad makes load k); C set: no
; SNES form, zTemp00-02 kept. X and Y kept; A changed.
StoryEffectHead:
.a8
.i8
    phx
    phy
    sta f:stList
    jsr StSaveZ
    jsr StEffFind
    bcc @found
    jsr StLoadZ
    ply
    plx
    sec
    rts
@found:
    ply
    plx
    clc
    rts

; ================================================================================================================================================================
; WHAT IT DOES: One palette load of a palette list in SNES form: the native form of EndingEffectList's LoadPackedPalette call (ending.s; the original loaded the packed
; block's colours from the VCE colour address its entry names). The build rewrote every palette list the world's scripts start, for the set of the picture it is started
; with, as runs of CGRAM entries with SNES colours (StEffTab); this routine finds the list for the set in VRAM and puts load Y's runs into EngCgram, each changed palette
; marked (PalDirty; a refusal goes to bg_pal's BgPalPend, which asks again each frame).
; Entry: A the palette list (0-$7F), Y the load (0 ..). Exit: C clear loaded; C set no SNES form for this list and set, or no load Y (the list's end: the caller's $FF).
; X, Y and zTemp00-02 kept; A changed.
StoryPaletteLoad:
.a8
.i8
    phx
    phy
    sta f:stList
    tya
    sta f:stWant
    jsr StSaveZ
    jsr StEffFind
    bcc :+
    jmp @no
:   rep #$30
.a16
.i16
    lda f:stWant
    and #$00FF
    asl a
    clc
    adc #$0002
    tay
    lda [<zTemp00],y
    cmp #$FFFF
    beq @no16
    sta <zTemp00                ; the load's run list (same bank)
    ldy #$0000
@run:
    lda [<zTemp00],y            ; count
    beq @done16
    sta f:stCnt
    iny
    iny
    lda [<zTemp00],y            ; first CGRAM entry
    sta f:stK
    iny
    iny
    asl a
    tax
@col:
    lda [<zTemp00],y
    sta f:EngCgram,x
    inx
    inx
    iny
    iny
    lda f:stCnt
    dec a
    sta f:stCnt
    bne @col
    phy
    jsr StMarkRun               ; palettes stK >> 4 .. (X / 2 - 1) >> 4
    ply
    bra @run
@done16:
    sep #$30
.a8
.i8
    jsr StLoadZ
    ply
    plx
    clc
    rts
@no16:
    sep #$30
.a8
.i8
@no:
    jsr StLoadZ
    ply
    plx
    sec
    rts

; ================================================================================================================================================================
; WHAT IT DOES: One step of a fade list in SNES form: the native form of EndingEffectFade's background part (ending.s 6C:8371: every colour of the list's palettes one
; level down in each channel, ColourReadPalette / ColourFadeBuffer / ColourWritePalette). The build rewrote every fade list the scripts start, for the set of the screen
; it runs over, as runs of the CGRAM entries those palettes have in that set (StFadeMap); each entry's colour in EngCgram goes one original step lower per channel
; (StFadeTab: the SNES level of the original's level one lower), and the palettes are marked. The list's sprite palettes are not touched here: they stay the game's.
; Entry: A the fade list (0-$7F). Exit: C clear faded (the caller skips the list's background palettes), C set no SNES form for this list and set; StFadeDone the same
; (1 / 0, for the caller's loop, whose X and zTemp change). X, Y, zTemp00-02 kept; A changed.
StoryFadeLoad:
.a8
.i8
    phx
    phy
    sta f:stList
    jsr StSaveZ
    lda f:stMagic
    cmp #ST_MAGIC
    beq :+
    jmp @no
:   lda f:stList
    bpl :+
    jmp @no
:   jsr StWorldPtr
.i16                                ; StWorldPtr returns X 16-bit (M = 1): the index immediates below are words
    lda f:StWorldTab+WT_FADEMAP+2,x
    sta <zTemp02
    rep #$20
.a16
    lda f:StWorldTab+WT_FADEMAP,x
    sta <zTemp00
    lda f:stList
    and #$007F
    asl a
    tay
    lda [<zTemp00],y
    bne :+
    jmp @no16
:   sta <zTemp00                ; (set word, ptr3) entries until a set word $FFFF
    ldy #$0000
@find:
    lda [<zTemp00],y
    cmp #$FFFF
    bne :+
    jmp @no16
:   inc a
    cmp f:stSetP1
    beq @found
    iny
    iny
    iny
    iny
    iny
    bra @find
@found:
    iny
    iny
    lda [<zTemp00],y
    sta f:stTmp
    iny
    lda [<zTemp00],y
    sta f:stTmp+1               ; stTmp: the list (ptr3): .byte timer, .addr runs
    lda f:stTmp
    sta <zTemp00
    sep #$20
.a8
    lda f:stTmp+2
    sta <zTemp02
    rep #$20
.a16
    ldy #$0001
    lda [<zTemp00],y            ; the runs (same bank)
    sta <zTemp00
    ldy #$0000
@run:
    lda [<zTemp00],y            ; count
    beq @done16
    sta f:stCnt
    iny
    iny
    lda [<zTemp00],y            ; first CGRAM entry
    sta f:stK
    iny
    iny
    asl a
    tax
@col:
    lda f:EngCgram,x
    sta f:stCol16
    jsr StFadeColour
    lda f:stOut16
    sta f:EngCgram,x
    inx
    inx
    lda f:stCnt
    dec a
    sta f:stCnt
    bne @col
    phy
    jsr StMarkRun
    ply
    bra @run
@done16:
    sep #$30
.a8
.i8
    lda #$01
    sta f:StFadeDone
    jsr StLoadZ
    ply
    plx
    clc
    rts
@no16:
    sep #$30
.a8
.i8
@no:
    lda #$00
    sta f:StFadeDone
    jsr StLoadZ
    ply
    plx
    sec
    rts

; stOut16 := the colour stCol16 with each channel (red bits 0-4, green 5-9, blue 10-14) one original level lower (StFadeTab). M = 0, X = 0 in and out; X kept, A
; changed.
StFadeColour:
.a16
.i16
    phx
    lda f:stCol16
    and #$001F
    tax
    lda f:StFadeTab,x
    and #$001F
    sta f:stOut16
    lda f:stCol16
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$001F
    tax
    lda f:StFadeTab,x
    and #$001F
    asl a
    asl a
    asl a
    asl a
    asl a
    ora f:stOut16
    sta f:stOut16
    lda f:stCol16
    xba
    lsr a
    lsr a
    and #$001F
    tax
    lda f:StFadeTab,x
    and #$001F
    xba
    asl a
    asl a
    ora f:stOut16
    sta f:stOut16
    plx
    rts

; Marks the palettes of a run: from entry stK's palette to the palette of the entry before X / 2. Entry M = 0, X = 0. Exit M = 0, X = 0; A, X changed.
StMarkRun:
.a16
.i16
    txa
    lsr a
    dec a
    lsr a
    lsr a
    lsr a
    lsr a
    sta f:stCnt                 ; the last palette
    lda f:stK
    lsr a
    lsr a
    lsr a
    lsr a
    sta f:stK                   ; the first
@p:
    sep #$30
.a8
.i8
    lda f:stK
    CALL PalDirty
    bcc @taken
    rep #$30                    ; no budget this frame: bg_pal's BgPalFlush asks again (BgPalPend bit n)
.a16
.i16
    lda f:stK
    and #$000F
    tax
    lda #$0001
@sh:
    cpx #$0000
    beq @bit
    asl a
    dex
    bra @sh
@bit:
    ora f:BgPalPend
    sta f:BgPalPend
@taken:
    rep #$30
.a16
.i16
    lda f:stK
    cmp f:stCnt
    beq @end
    inc a
    sta f:stK
    bra @p
@end:
    rts

; ================================================================================================================================================================
; WHAT IT DOES: Blanks Y cells of one map row from (row A, column X) with the loaded set's blank cell (the original's $0110 words: the continue screen's third-choice
; line, ContinueShowMenu writes 32 cells of $0110 at its VRAM $0540 = row 21, column 0; menu_continue.s:205), one queue-0 record from the set's fill blob. The cells
; must not cross a 32-column screen (column + Y <= 32 inside a screen half). Nothing before a set is loaded.
; Entry: A the row (0-63), X the column (0-63), Y the cells (1-32). Exit: C clear queued, C set refused (no set, or no blank budget: the caller asks again); A, X, Y
; changed.
StoryMapBlank:
.a8
.i8
    sta f:stRow
    txa
    sta f:stCol
    tya
    sta f:stCnt
    lda #$00
    sta f:stCnt+1
    rep #$20
.a16
    lda f:stSetP1
    bne :+
    sep #$20
.a8
    sec
    rts
:
.a16
    dec a
    sta f:stSet
    sep #$20
.a8
    jsr StSetPtr                ; X = the set's entry (16-bit)
    rep #$20
.a16
    lda f:stRow                 ; map word = base + (row >> 5) * $800 + (col >> 5) * $400 + (row & 31) * 32 + (col & 31)
    and #$0020
    beq :+
    lda #$0800
:   sta f:stK
    lda f:stCol
    and #$0020
    beq :+
    lda #$0400
:   clc
    adc f:stK
    sta f:stK
    lda f:stRow
    and #$001F
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:stK
    sta f:stK
    lda f:stCol
    and #$001F
    clc
    adc f:stK
    clc
    adc f:StSetTab+STB_MAP,x
    sta f:EngVqArg+0
    lda f:StSetTab+STB_FILLBLOB,x
    sta f:EngVqArg+2
    lda f:stCnt
    asl a
    sta f:EngVqArg+5
    sep #$20
.a8
    lda f:StSetTab+STB_FILLBLOB+2,x
    sta f:EngVqArg+4
    sep #$10
.i8
    ldx #VQ_BG
    jsl VqAdd__L
    rts
