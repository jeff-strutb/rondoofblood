; scenes: the native front end world's run-time half (scenes 4 and 6: title, file menu, name entry). Data and format: snes/native_plan/format_scenes.md; the data is
; tools/snes/native/scenes.py's scenes_data.s (SNES-form tile slots, map words and queue records, all made at build time).
;
; WRITTEN TO. The original: RunListChannel00C5 (asm/rondo/system/list_channels.s:18-151: kind 2 runs one VRAM list and frees the channel, kind 3 steps a copy list:
; hold n / copy / restart / end, paused by zPaused bit 0, a hold of n runs the next command n + 1 frames later) and VramListFromIndex (the original's list number is the
; index). The hardware: SNES mode 1, BG1 4bpp (a PC Engine pattern tile and an SNES 4bpp tile are the same 32 bytes), BG1 tiles at VRAM word $0000 (1,024 slots), BG1 map at
; word $4000 as four 32 x 32 screens (BG1SC $43), VRAM written by the engine's DMA queues (VqAdd: queue 0 inside the blank, the bulk queue with the screen off). Nothing here
; reads or writes a PC Engine address, map word, pattern word, command stream or video port: every value it sends is an SNES VRAM word address and ROM bytes the build made.
;
; SA-1 code, the engine's conventions (scenepic_core.s, vlist_run.s): called with JSR from the engine's code, D = $3000, DB = 0, M = X = 1 on entry and exit. Every access to the
; engine's BW-RAM is long (`f:`); the game's channel arrays are absolute (`a:`, DB = 0) as the game's own code reads them. Scratch: zTemp00-02 only inside ScSend.

.p816
.include "state.inc"
.include "menu_defs.inc"        ; (it includes engine.inc)
SC_NLISTS       = 29                ; the overlay's list table $9802 holds lists $00-$1C (scenes.py NLISTS; scenes_tab.inc says the same)

.import ScUnitTab, ScSetTab, ScSetPal, ScSetX, ScCopyTab, ScSteps, ScBandTab

.export ScStartList, ScChannelStep, ScBandSwitch, ScBandUpdate, ScClearMap, ScReset

.segment "CODE"
.a8
.i8

MAP_BASE        = $4000             ; VRAM word of BG1's map (BG1SC $43: 64 x 64, TL TR BL BR)

; ---- this file's BW-RAM variables: bank $40, 32 bytes at $40:7800 (NEEDS: nobody uses it; engine.inc says $7500-$FFFF is free) ----
SC_VARS         = $407800
scSetP1         = SC_VARS + $00     ; byte  the set in VRAM + 1 (0 none)
scBandP1        = SC_VARS + $01     ; byte  the banded list on screen + 1 (0 none)
scBand          = SC_VARS + $02     ; byte  its band now in VRAM
scMode          = SC_VARS + $03     ; byte  0: queue 0 (the screen is on), 1: the bulk queue (the screen is off)
scUSet          = SC_VARS + $04     ; byte  the unit being drawn: its set ($FF none)
scUFlags        = SC_VARS + $05     ; byte  its flags
scUN            = SC_VARS + $06     ; word  its record count
scUPtr          = SC_VARS + $08     ; 3     its records
scN             = SC_VARS + $0B     ; word  records left of the run being sent
scPtr           = SC_VARS + $0D     ; 3     the next record of that run
scUnit          = SC_VARS + $10     ; byte  the unit being drawn
scCh            = SC_VARS + $11     ; byte  the channel being stepped
scNew           = SC_VARS + $12     ; byte  1: the draw changed the set (the map is filled with the new set's blank cell)
scList          = SC_VARS + $13     ; byte  the banded list a switch or an update is about
scWant          = SC_VARS + $14     ; byte  the band it wants
scTop           = SC_VARS + $15     ; byte  the scroll's top row
scTxt           = SC_VARS + $16     ; byte  1: the set in VRAM is a text set (the menu layer's shadow mirrors its cells)
scMd            = SC_VARS + $17     ; word  ScMirror: the shadow offset being written
scMn            = SC_VARS + $19     ; word  ScMirror: bytes of the run
scSet           = SC_VARS + $1B     ; byte  ScInstall: the set
MVB             = $400000 + MenuVars
MSLOTL          = $400000 + MenuSlotRam

SCF_BULK        = $01               ; unit flag: the screen goes off, the bulk queue sends it (more than 192 cells)
SCF_TILEONLY    = $02               ; the list draws no cells (a loader or a patch of tiles)
SCF_BAND0       = $04               ; band 0 of a banded list
SCF_LOADER      = $08               ; its set's tiles are loaded whenever it is started
SCF_SHADOW      = $10               ; its cells are mirrored in the text layer's shadow (menu_core.s MenuMap, the SNES map image)

; Step stream commands (ScSteps; one stream per copy list, ScCopyTab[list] = its byte offset):
STEP_HOLD       = $00               ; byte n: Hold = n, the channel returns
STEP_COPY       = $01               ; 7 bytes: a queue record (VMADD word, source word, bank byte, length word), sent through queue 0
STEP_RESTART    = $02               ; the list starts over in the same frame
STEP_END        = $80               ; bit 7: the channel is freed

; ----------------------------------------------------------------------------------------------------------------------------------------------------------------
; WHAT IT DOES: Forgets the loaded set and the banded picture: called when the front end world is set up (the scene profile's start), before the first list.
; Exit: A changed.
ScReset:
.a8
.i8
    lda #$00
    sta f:scSetP1
    sta f:scBandP1
    sta f:scBand
    sta f:scTxt
    rts

; ----------------------------------------------------------------------------------------------------------------------------------------------------------------
; WHAT IT DOES: Starts the original's list A (the plain index of ScUnitTab, $00-$1C) as one picture. The list's set is loaded first when it is not the one in VRAM (screen
; off, the bulk queue: the tiles, then the map filled with the set's blank cell); then the list's records, baked SNES BG1 map words (or tile patches), go to VRAM. A unit of more
; than 192 cells goes with the screen off; a small one in the loaded set goes through queue 0 with the screen on, and if the queue refuses a record the whole unit is sent again
; with the screen off (the records are plain writes: sending one twice changes nothing). A list that is a set's loader (the file menu's list $0D) writes its set's tiles whenever it
; is started. The screen stays off when it went off (bg_raster's FrameVideoSetup turns it on).
; Entry: A the list number. Exit: C clear drawn (or nothing to draw: the list has no cells and no tiles); C set not a front end list number. X, Y kept.
ScStartList:
.a8
.i8
    cmp #SC_NLISTS
    bcs @none
    phx
    phy
    jsr ScDrawUnit
    ply
    plx
    clc
    rts
@none:
    sec
    rts

; WHAT IT DOES: Switches the banded picture to band X of list A (list $0A: rows 0-23 and 24-63, each with its own tile set): the band's set is loaded with the screen off and its
; rows drawn. Band 0 is the list's own unit, band k >= 1 the unit ScBandTab names.
; Entry: A the list, X the band. Exit: C clear switched, C set the list has no bands. X, Y kept.
ScBandSwitch:
.a8
.i8
    phx
    phy
    sta f:scList
    txa
    sta f:scWant
    jsr ScBandEntry             ; X = the entry's offset in ScBandTab (C set: not banded)
    bcs @gone
    lda f:scWant
    beq @band0
    clc
    adc f:ScBandTab+1,x         ; the first band unit + band - 1
    dec a
    bra @draw
@band0:
    lda f:scList
@draw:
    jsr ScDrawUnit
    lda f:scList
    inc a
    sta f:scBandP1
    lda f:scWant
    sta f:scBand
    ply
    plx
    clc
    rts
@gone:
    ply
    plx
    sec
    rts

; Finds list scList in ScBandTab (8-byte entries, $FF ends). Exit: X = the entry's offset, C clear found; C set not banded. A, X changed.
ScBandEntry:
.a8
.i8
    ldx #$00
@next:
    lda f:ScBandTab,x
    cmp #$FF
    beq @no
    cmp f:scList
    beq @yes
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

; WHAT IT DOES: The scroll's half of the band switch: A is the map row at the top of the screen (the scroll Y >> 3, 0-63). When the banded picture on screen has another band for
; that row (the bands start at the rows ScBandTab names), the band is switched. Nothing happens when no banded list is on screen.
; Entry: A the top row. Exit: A, X, Y changed.
ScBandUpdate:
.a8
.i8
    sta f:scTop
    lda f:scBandP1
    beq @out
    dec a
    sta f:scList
    jsr ScBandEntry
    bcs @out
    ldy #$00                    ; Y = the band the top row is in
    lda f:ScBandTab+2,x
    cmp #$02
    bcc @have
    lda f:scTop
    cmp f:ScBandTab+3,x
    bcc @have
    iny
    lda f:ScBandTab+2,x
    cmp #$03
    bcc @have
    lda f:scTop
    cmp f:ScBandTab+4,x
    bcc @have
    iny
    lda f:ScBandTab+2,x
    cmp #$04
    bcc @have
    lda f:scTop
    cmp f:ScBandTab+5,x
    bcc @have
    iny
@have:
    tya
    cmp f:scBand
    beq @out
    tax
    lda f:scList
    jmp ScBandSwitch
@out:
    rts

; ----------------------------------------------------------------------------------------------------------------------------------------------------------------
; WHAT IT DOES: Blanks the BG1 map: ClearScreenState's fill of the whole table with the original's blank tile ($0110 at every cell), as the loaded set's blank cell in all four
; screens, with the screen off (put off when it is not). Nothing is sent when no set is in VRAM yet (a set load fills the map itself). Exit: A, X, Y changed.
ScClearMap:
.a8
.i8
    lda f:scSetP1
    beq @out
    jsr ScScreenOff
    lda f:scSetP1
    dec a
    jsr ScFillMap
    jsl BulkSubmit__L
    lda f:scTxt
    beq @out
    lda f:scSetP1
    dec a
    jsr ScFillShadow
@out:
    rts

; The text layer's shadow (MenuMap) filled with set A's blank cell, as the map in VRAM was. Exit: A, X, Y changed.
ScFillShadow:
.a8
.i8
    rep #$30
.a16
.i16
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    tax
    lda f:ScSetTab+8,x          ; the fill word
    ldx #$1FFE
@f:
    sta f:MenuMap,x
    dex
    dex
    bpl @f
    sep #$30
.a8
.i8
    rts

; WHAT IT DOES: Mirrors the map words of the record at scPtr (7 bytes: VMADD, source word, bank, bytes) into the shadow when the record writes the map ($4000-$4FFF): the shadow is the
; map image, so the words go to MenuMap + 2 * (VMADD - $4000). Records that write tiles are not mirrored. Exit: A, X, Y changed; zTemp00-02 changed.
ScMirror:
.a8
.i8
    rep #$30
.a16
.i16
    lda f:scPtr
    sta <zTemp00
    sep #$20
.a8
    lda f:scPtr+2
    sta <zTemp02
    rep #$20
.a16
    ldy #$0000
    lda [<zTemp00],y            ; VMADD
    cmp #$4000
    bcc @out
    cmp #$5000
    bcs @out
    sec
    sbc #$4000
    asl a
    sta f:scMd
    ldy #$0005
    lda [<zTemp00],y            ; bytes
    sta f:scMn
    ldy #$0004
    lda [<zTemp00],y            ; (bank byte, then the next byte)
    and #$00FF
    pha
    ldy #$0002
    lda [<zTemp00],y            ; source word
    sta <zTemp00
    pla
    sep #$20
.a8
    sta <zTemp02
    rep #$20
.a16
    lda f:scMd
    tax
    ldy #$0000
@w:
    lda [<zTemp00],y
    sta f:MenuMap,x
    inx
    inx
    iny
    iny
    tya
    cmp f:scMn
    bcc @w
@out:
    sep #$30
.a8
.i8
    rts

; The screen off, if it is not: the kernel waits for the vertical blank and forces it. Exit: A, X, Y changed.
ScScreenOff:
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

; Adds the four 1,024-word fill records of set A (ScSetTab: the blob of the set's blank cell) to the bulk queue, one for each screen of the map. Exit: A, X, Y changed.
ScFillMap:
.a8
.i8
    rep #$30
.a16
.i16
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    tax                         ; X = the set's entry (16 bytes)
    lda f:ScSetTab+10,x
    sta f:EngVqArg+2            ; the blob's address word
    lda #$0800
    sta f:EngVqArg+5            ; its length in bytes: 1,024 words
    lda #MAP_BASE
    sta f:EngVqArg+0            ; VMADD
    sep #$20
.a8
    lda f:ScSetTab+12,x
    sta f:EngVqArg+4            ; its bank
    sep #$10
.i8
    ldy #$04
@screen:
    phy
    jsr ScBulkAdd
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

; Adds the record in EngVqArg to the bulk queue. When the queue refuses (full, or over the budget) the S-CPU's main loop is handed what the queue holds (BulkSubmit) and the
; record is added again. The screen must be off. Exit: A, X, Y changed.
ScBulkAdd:
.a8
.i8
@again:
    rep #$20
.a16
    lda #ENG_UNITS_OFF          ; the screen is off: the bulk queue has no blank to share (a refusal here is a full queue)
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

; ----------------------------------------------------------------------------------------------------------------------------------------------------------------
; Loads set A into VRAM with the screen already off: its tiles from slot 0 (the records of ScSetTab), then, when scNew is 1, the map filled with the set's blank cell. The loaded set
; is noted and the banded picture forgotten (its tiles are gone). Exit: A, X, Y changed.
ScLoadSet:
.a8
.i8
    pha
    rep #$30
.a16
.i16
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    tax
    lda f:ScSetTab+0,x          ; the tile records: ptr3
    sta f:scPtr
    lda f:ScSetTab+3,x          ; their count
    sta f:scN
    sep #$20
.a8
    lda f:ScSetTab+2,x
    sta f:scPtr+2
    sep #$10
.i8
    lda #$01
    sta f:scMode
    jsr ScSend
    lda f:scNew
    beq @nofill
    lda 1,s
    jsr ScFillMap
    jsl BulkSubmit__L
@nofill:
    lda 1,s
    jsr ScInstall
    lda f:scNew
    beq @noshadow
    lda f:scTxt
    beq @noshadow
    lda 1,s
    jsr ScFillShadow
@noshadow:
    pla
    inc a
    sta f:scSetP1
    lda #$00
    sta f:scBandP1
    rts

; The loaded set's palettes and glyph regions (screen off): the set's row of ScSetPal (PC Engine palette -> SNES palette) is handed to bg_pal (BgPalMapPalettes); the set's region
; descriptors (ScSetX: SNES VRAM word, length, shadow offset of each glyph / text region, made by the build) are installed in the menu layer's region tables, the shadow of the extra
; regions blanked, and for a menu set the five GlyphPlaces regions' tiles as the lists leave them are copied into the slot RAM. Nothing is converted here: every value is the build's.
; Entry: A the set. Exit: A, X, Y changed; zTemp00-02 kept.
ScInstall:
.a8
.i8
    sta f:scSet
    lda <zTemp00
    pha
    lda <zTemp01
    pha
    lda <zTemp02
    pha
    rep #$30
.a16
.i16
    lda f:scSet
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc #.loword(ScSetPal)
    sta <zTemp00
    sep #$30
.a8
.i8
    lda #^ScSetPal
    sta <zTemp02
    ldx #$00                    ; bg_pal's menu path (BgPalMenuPal, bg_pal.inc) reads the same 16 bytes at $40:5010 while the layer is on: a copy of the set's row of ScSetPal
@pm:                            ; (NEEDS in bg_pal_core.s: use BgPalPalMap, installed below, for the layer too; then this copy and mvPalMap go)
    txa
    tay
    lda [<zTemp00],y
    sta f:MVB + (mvPalMap - MenuVars),x
    inx
    cpx #$10
    bne @pm
    CALL BgPalMapPalettes       ; zTemp00-02: the set's row
    lda f:scSet
    asl a
    asl a
    asl a
    tax
    lda f:ScSetX+6,x
    and #$01
    sta f:scTxt
    lda f:ScSetX+0,x
    sta <zTemp00
    lda f:ScSetX+1,x
    sta <zTemp01
    lda f:ScSetX+2,x
    sta <zTemp02
    lda f:ScSetX+3,x
    sta f:scPtr
    lda f:ScSetX+4,x
    sta f:scPtr+1
    lda f:ScSetX+5,x
    sta f:scPtr+2
    ; the descriptors: a count byte, then 3 words a region
    lda [<zTemp00]
    sta f:MVB + (mvNRegions - MenuVars)
    sta f:scMn
    rep #$30
.a16
.i16
    lda f:scMn
    and #$00FF
    sta f:scMn
    beq @noregs
    ldx #$0000
    ldy #$0001
@r:
    lda [<zTemp00],y
    sta f:$400000 + nRegSnes,x
    iny
    iny
    lda [<zTemp00],y
    sta f:$400000 + nRegLen,x
    iny
    iny
    lda [<zTemp00],y
    sta f:$400000 + nRegOff,x
    iny
    iny
    lda #$FFFF
    sta f:$400000 + nSlotLo,x
    lda #$0000
    sta f:$400000 + nSlotHi,x
    inx
    inx
    txa
    lsr a
    cmp f:scMn
    bcc @r
    ; the extra regions' shadow (from $3200 of the slot RAM) blank
    ldx #$0000
    lda #$0000
@z:
    sta f:MSLOTL + $3200,x
    inx
    inx
    cpx #$1000
    bcc @z
@noregs:
    lda f:scMn                  ; the glyph objects' tile places of this screen: 5 words after the regions' descriptors
    asl a
    sta f:scMd
    asl a
    clc
    adc f:scMd                  ; 6 * count
    inc a
    tay
    ldx #$0000
@g:
    lda [<zTemp00],y
    sta f:$400000 + nGlyphPlaces,x
    iny
    iny
    inx
    inx
    cpx #$000A
    bcc @g
    lda f:scTxt
    and #$00FF
    beq @out
    lda f:scPtr                 ; a menu set: the five GlyphPlaces regions' tiles as the lists leave them
    sta <zTemp00
    sep #$20
.a8
    lda f:scPtr+2
    sta <zTemp02
    rep #$20
.a16
    ldy #$0000
@i:
    lda [<zTemp00],y
    tyx
    sta f:MSLOTL,x
    iny
    iny
    cpy #10240
    bcc @i
@out:
    sep #$30
.a8
.i8
    pla
    sta <zTemp02
    pla
    sta <zTemp01
    pla
    sta <zTemp00
    rts

; Sends scN records from scPtr (7-byte queue records) in the mode scMode: queue 0 (mode 0) or the bulk queue (mode 1, handed to the S-CPU at the end).
; Exit: C clear all sent; C set queue 0 refused one (mode 0 only; the records before it went). A, X, Y changed.
ScSend:
.a8
.i8
@next:
    rep #$20
.a16
    lda f:scN
    beq @finished
    lda f:scPtr
    sta <zTemp00
    sep #$20
.a8
    lda f:scPtr+2
    sta <zTemp02
    ldy #$00
@copy:
    lda [<zTemp00],y
    tyx
    sta f:EngVqArg,x
    iny
    cpy #VQ_RECORD
    bne @copy
    lda f:scMode
    bne @bulk
    ldx #VQ_BG
    jsl VqAdd__L
    bcs @refused
    bra @advance
@bulk:
    jsr ScBulkAdd
@advance:
    rep #$20
.a16
    lda f:scPtr
    clc
    adc #VQ_RECORD
    sta f:scPtr
    lda f:scN
    dec a
    sta f:scN
    sep #$20
.a8
    bra @next
@finished:
.a16
    sep #$20
.a8
    lda f:scMode
    beq @ok
    jsl BulkSubmit__L
@ok:
    clc
    rts
@refused:
    sec
    rts

; Draws unit A (a list number or a band unit): the screen, the set, the records. Exit: A, X, Y changed.
ScDrawUnit:
.a8
.i8
    sta f:scUnit
    rep #$30
.a16
.i16
    and #$00FF
    asl a
    asl a
    asl a
    tax                         ; the unit's entry (8 bytes)
    sep #$20
.a8
    lda f:ScUnitTab+0,x
    sta f:scUSet
    lda f:ScUnitTab+1,x
    sta f:scUFlags
    rep #$20
.a16
    lda f:ScUnitTab+2,x
    sta f:scUN
    lda f:ScUnitTab+4,x
    sta f:scUPtr
    sep #$20
.a8
    lda f:ScUnitTab+6,x
    sta f:scUPtr+2
    sep #$10
.i8
    lda #$00
    sta f:scNew
    lda f:scUFlags
    and #SCF_BULK
    sta f:scMode                ; a big unit: the bulk queue, the screen off
    lda f:EngBlankAck
    beq :+
    lda f:EngDisplayWant
    bpl :+                      ; the blank applied is the last frame's: this frame already asked for the display, so queue 0 goes before the display-on
    lda #$01
    sta f:scMode                ; the screen is off, and stays off (a forced blank requested this frame)
:   lda f:scUSet
    cmp #$FF
    beq @screen                 ; no set (a list that names no tiles)
    inc a
    cmp f:scSetP1
    bne @newset
    lda f:scUFlags
    and #SCF_LOADER
    beq @screen                 ; the set is in VRAM
    lda #$01                    ; a loader started again: its tiles are written again (the original rewrote them), the map stays
    sta f:scMode
    jsr ScScreenOff
    lda f:scUSet
    jsr ScLoadSet
    bra @send
@newset:
    lda #$01
    sta f:scNew
    sta f:scMode
    jsr ScScreenOff
    lda f:scUSet
    jsr ScLoadSet
    bra @send
@screen:
    lda f:scMode
    beq @send
    jsr ScScreenOff
@send:
    lda f:scUFlags
    and #SCF_LOADER
    bne @done                   ; a loader has no cells of its own
@resend:
    rep #$20
.a16
    lda f:scUN
    sta f:scN
    lda f:scUPtr
    sta f:scPtr
    sep #$20
.a8
    lda f:scUPtr+2
    sta f:scPtr+2
    jsr ScSend
    bcc @done
    lda #$01                    ; queue 0 refused a record: the screen goes off and the unit is sent whole through the bulk queue
    sta f:scMode
    jsr ScScreenOff
    bra @resend
@done:
    lda f:scUFlags
    and #SCF_SHADOW
    beq @nomirror
    rep #$20                    ; the unit's cells go to the text layer's shadow as well (RecolorTextRun and the text writes read and write cells of the picture)
.a16
    lda f:scUN
    sta f:scN
    lda f:scUPtr
    sta f:scPtr
    sep #$20
.a8
    lda f:scUPtr+2
    sta f:scPtr+2
@mir:
    rep #$20
.a16
    lda f:scN
    sep #$20
.a8
    beq @nomirror
    jsr ScMirror
    rep #$20
.a16
    lda f:scPtr
    clc
    adc #VQ_RECORD
    sta f:scPtr
    lda f:scN
    dec a
    sta f:scN
    sep #$20
.a8
    bra @mir
@nomirror:
    lda f:scUFlags
    and #SCF_BAND0
    beq @out
    lda f:scUnit
    inc a
    sta f:scBandP1              ; the banded picture is on screen, band 0
    lda #$00
    sta f:scBand
@out:
    rts

; ----------------------------------------------------------------------------------------------------------------------------------------------------------------
; WHAT IT DOES: One frame of list channel X for the front end world: the native form of RunListChannel00C5 (list_channels.s:18-151) for kinds 2 and 3.
;   Kind 2: the channel's list (ListChannelList) is started (ScStartList) and the channel freed.
;   Kind 3: the channel steps copy list ListChannelList. Nothing at all while zPaused bit 0 is set. The first frame (Place 0) puts Place 1 and the list's step stream at ListWord (its
;   byte offset in ScSteps, ScCopyTab). A frame with Hold not 0 only counts it down. Otherwise the commands run until one ends the frame: STEP_HOLD sets Hold to n (the next
;   command runs n + 1 frames later) and returns, STEP_COPY sends its queue record (a wave's tile frame, a map run) through queue 0 and goes on, STEP_RESTART goes back to the
;   list's first command in the same frame, STEP_END (bit 7) frees the channel. When queue 0 refuses a record the step stays on it and the channel returns: the next frame
;   tries again. Kind 1 (a sequence of lists, no caller in the game) is not handled.
; Entry: A the kind (not 0), X the channel (0-7). Exit: C clear handled, C set kind 1; A, Y changed, X the channel.
ScChannelStep:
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
    jsr ScStartList             ; X kept
    jsr ScFreeChannel
    clc
    rts
@kind3:
    txa
    sta f:scCh
    lda <zPaused
    lsr a
    bcs @ret
    lda a:ListChannelPlace,x
    bne @placed
    inc a:ListChannelPlace,x
    jsr ScRestartWord
    bra @exec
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
    lda f:scCh
    and #$00FF
    asl a
    tay                         ; Y = 2 * channel: ListWord's element
    lda a:ListWord,y
    tax                         ; X = the command's offset in ScSteps
    sep #$20
.a8
    lda f:ScSteps,x
    bpl :+
    jmp @end
:   bne :+
    jmp @hold
:   cmp #STEP_RESTART
    bne @copy
    jmp @restart
@copy:
    lda f:ScSteps+1,x           ; STEP_COPY: the record that follows the command is the queue's record
    sta f:EngVqArg+0
    lda f:ScSteps+2,x
    sta f:EngVqArg+1
    lda f:ScSteps+3,x
    sta f:EngVqArg+2
    lda f:ScSteps+4,x
    sta f:EngVqArg+3
    lda f:ScSteps+5,x
    sta f:EngVqArg+4
    lda f:ScSteps+6,x
    sta f:EngVqArg+5
    lda f:ScSteps+7,x
    sta f:EngVqArg+6
    sep #$10
.i8
    ldx #VQ_BG
    jsl VqAdd__L
    bcs @refused
    lda f:scTxt
    beq @nomir
    rep #$30                    ; a map record of the file screen's highlight copies: its words go to the text layer's shadow too
.a16
.i16
    lda f:scCh
    and #$00FF
    asl a
    tay
    lda a:ListWord,y
    clc
    adc #.loword(ScSteps) + 1
    sta f:scPtr
    sep #$20
.a8
    lda #^ScSteps
    sta f:scPtr+2
    sep #$10
.i8
    jsr ScMirror
@nomir:
    rep #$30
.a16
.i16
    lda f:scCh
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
    lda f:scCh
    tax
    clc
    rts
@hold:
    lda f:ScSteps+1,x           ; STEP_HOLD n
    sep #$10
.i8
    pha
    lda f:scCh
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
    jsr ScRestartWord
    jmp @exec
@end:
    sep #$10
.i8
    lda f:scCh
    tax
    jsr ScFreeChannel
    clc
    rts

; ListWord of channel scCh := the first command of its copy list (ScCopyTab by ListChannelList). Exit: X the channel, A, Y changed.
ScRestartWord:
.a8
.i8
    lda f:scCh
    tax
    lda a:ListChannelList,x
    rep #$30
.a16
.i16
    and #$00FF
    asl a
    tax
    lda f:ScCopyTab,x
    pha
    lda f:scCh
    and #$00FF
    asl a
    tay
    pla
    sta a:ListWord,y
    sep #$30
.a8
.i8
    lda f:scCh
    tax
    rts

; Frees channel X as the original does: Kind, List, Hold and Place cleared.
ScFreeChannel:
.a8
.i8
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    rts
