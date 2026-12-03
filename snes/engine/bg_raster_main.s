; bg_raster: the raster effects and the display control of a frame, as HDMA (snes/engine/ENGINE.md sections 1, 3; docs/rondo/SNES_PLAN.md 13, 15, 19).
; SA-1 code in the game's conventions (snes/game/CONVENTIONS.md section 3): D = $3000, M = 1, X = 1 on entry and exit, reached with `CALL`.
; Notes, needs and the per-effect list: snes/engine/bg_raster_NOTES.txt.
;
; What the original did (asm/rondo/system/interrupt.s FrameInterrupt, raster.s): at the vertical blank it latched the frame's raster effect
; (zRasterEffect, zRasterArg), loaded the video chip's compare register with RasterLine + $40, copied the bands (RasterStart), wrote the control
; value and band 0's scroll; then at each compare line a raster interrupt ran RasterInterrupt: one STEP of the effect, which wrote one band's scroll
; (WriteBandScroll) and/or the control register and/or colours and the next compare value. The picture is the lines between those writes.
;
; What this does: FrameVideoSetup runs after the game's logic of a frame and builds the NEXT picture. It does the vertical blank's part (display
; control, the delay countdown, band copies, band 0), then runs the effect's steps one after another, exactly the interrupts' sequence: each
; step is the original's step (the converted ones in snes/game/raster.s, the ones that wrote the chip inline converted here), and the
; hardware halves a step calls (WriteBandScroll, RasterBandThenLine, RasterSetNextLine, the compare and control writes, the colour writes) do not
; touch the chip: they record, with the line the write shows from, into HDMA tables for the blank that follows. Rule for the line (SNES_PLAN 19,
; tools/snes/assets/bands.py, measured and proved for effect $0C): a step at compare count n shows from picture line n + 1, where the SNES scroll
; is HOFS = BXR mod 512, VOFS = (BYR - (n + 1)) mod 512; the blank's own write shows from line 0 with VOFS = BYR - 1.
; Channels (kernel records, channels 2-7; EngHdmaEn is rewritten whole by this file every frame):
;   2  BG1HOFS/BG1VOFS (mode 3, 4 bytes per run)                                  only when the effect changes the scroll
;   3  TM ($212C, mode 0): the sprite layer on/off at a line (the control register's bit 6; bit 7, the background, is BG1 + the HUD's BG2)
;   4  CGADD + colour  (mode 3 on $2121/$2122)   5, 6, 7  colour (mode 2 on $2122): the flattened sprite colours, 4 colours a line over 4 lines
; The colours: the original flattened the 15 colours of sprite palette 0 to one colour and put them back at line 225 (below the picture); here the
; HDMA flattens the CGRAM copy of palette 0 (the OBJ palette obj_ gave it, ObjPalSlotOf[0]) and the next blank's palette send puts it back.

.p816
.include "state.inc"
.include "engine.inc"

.export FrameVideoSetup, WriteBandScroll, RasterBandThenLine, RasterSetNextLine, RasterDone
.export RasterEffect6, RasterEffect7, RasterEffect8, RasterEffect8Step4, RasterEffect11, RasterEffect12, RasterEffect13, RasterEffect14
.export RasterEffect15, RasterEffect16, RasterEffect17, RasterEffect18, RasterEffect19, RasterEffect20, RasterEffect21, RasterEffect23
.export RasterEffect24, RasterEffect25, RasterEffect26, RasterEffect27, RasterEffect28, RasterEffect29, RasterEffect30, RasterEffect31

; ObjPalSlotOf (obj_'s, exported as a long address): the OBJ palette (0-7) the original's sprite palette p lives in this frame, $FF none, by p
; (snes/engine/obj_NOTES.txt 0 (b)); read here as `lda f:ObjPalSlotOf` (palette 0).

; ---- this file's private bytes: the tail of HDMA set 0 (a set's tables end below $0F00; ENG + $4000 is bg_raster's) ----
RS          = EngHdmaSet0 + $0F00
RS_N        = RS + $00              ; word  the compare count of the step being run (the line it interrupts at)
RS_RCR      = RS + $02              ; word  the compare value the step wrote (the video chip's RCR: count + $40)
RS_RCRSET   = RS + $04              ; byte  1 when the step wrote one
RS_CR       = RS + $05              ; byte  the display control value of this frame (bit 7 background, bit 6 sprites)
RS_TBASE    = RS + $06              ; byte  TM of this frame
RS_TMPA     = RS + $07              ; byte
RS_WF       = RS + $08              ; word  the write being recorded: first line it shows on
RS_WH       = RS + $0A              ;       its HOFS
RS_WV       = RS + $0C              ;       its VOFS
RS_WT       = RS + $0E              ;       its TM
RS_SFIRST   = RS + $10              ; word  the scroll run pending (not yet written to the table): first line, HOFS, VOFS
RS_SH       = RS + $12
RS_SV       = RS + $14
RS_SPTR     = RS + $16              ; word  next free byte of the scroll table (an ENG offset)
RS_SRUNS    = RS + $18              ; word  runs closed (0: one run all frame, no channel)
RS_TFIRST   = RS + $1A              ; word  the TM run pending
RS_TVAL     = RS + $1C
RS_TPTR     = RS + $1E
RS_TRUNS    = RS + $20
RS_BASE     = RS + $22              ; word  the building set's ENG offset ($4000 or $5000)
RS_CFIRST   = RS + $24              ; word  first line of the colour flattening ($FFFF none)
RS_CSLOT    = RS + $26              ; word  the OBJ palette flattened
RS_CP       = RS + $28              ; word  colour table write pointer
RS_CK       = RS + $2A              ; word  colour number being written
RS_CV       = RS + $2C              ; word  its value
RS_CG       = RS + $2E              ; word  the colour line group being written
RS_COLOK    = RS + $30              ; word  1 when the colour tables were built
RS_EN       = RS + $32              ; byte  the channels in use
RS_CLEAR    = $40                   ; bytes cleared at the start of every frame
RS_FLAT     = RS + $80              ; byte  persists: 8 + OBJ palette + 1 of last frame's flattening (restore it in this frame's blank), 0 none

TM_LAYERS   = $13                   ; BG1, BG2 and OBJ
COLOUR_FLAT = $7C00                 ; the original's $0007 (full blue) in BGR555

; One channel's record (kernel: DMAP, BBAD, table address, bank) for the table at RS_BASE + off.
.macro HDMA_REC n, dmap, bbad, off
    lda #dmap
    sta f:EngHdmaCh + (n - 2) * 8
    lda #bbad
    sta f:EngHdmaCh + (n - 2) * 8 + 1
    rep #$20
.a16
    lda f:RS_BASE
    clc
    adc #off
    sta f:EngHdmaCh + (n - 2) * 8 + 2
    sep #$20
.a8
    lda #$41
    sta f:EngHdmaCh + (n - 2) * 8 + 4
.endmacro

.segment "CODE"
.a8
.i8

; The original's tables (tools/snes/engine/bg_raster_data.py).
.include "bg_raster_tables.inc"

; ---------------------------------------------------------------------------------------------------------------------------------------------
; The frame's video part
; ---------------------------------------------------------------------------------------------------------------------------------------------

; @original FrameInterrupt 69:4177 (the video part: display control, raster latch, bands) with ResetDisplayControl's delay and the forced blank
; WHAT IT DOES: Builds what the next picture's video needs: EngPpu's scroll and TM, the screen on or off (EngDisplayWant bit 7), and the
; raster effect as HDMA tables in the set the blank will show (EngHdmaBuild), their channel records and EngHdmaEn.
; HOW: the original's order (zVdcCrLo and #$FB, RasterEffectNow := zRasterEffect, RasterLine, RasterStep, RasterStart, zVdcCrLo or #$04, the
; zDisplayDelay countdown, VdcCrShadow, band 0 := the game's scroll), then the effect's steps one by one (see the head of this file). The layers
; follow the control value after the delay (bit 7: BG1 and the HUD's BG2, bit 6: sprites); with neither the screen is forced off, with either the
; forced blank is cleared (the load that turned it off, WaitVblankDisplayOff, is over). The sprite palette flattened by the last picture is marked
; dirty first, so this blank restores it.
; Entry: after the sprite pass, once a frame (Sa1GameFrame, Sa1Boot). Exit: A, X, Y changed.
FrameVideoSetup:
.a8
.i8
    lda f:RS_FLAT
    beq @restored
    cmp #17
    bcs @clear
    dec a
    CALL PalDirty
    bcs @restored                       ; refused for lack of budget: tried again next frame
@clear:
    lda #$00
    sta f:RS_FLAT
@restored:
    ; the registers of RS the frame starts from
    ldx #$00
    lda #$00
@zero:
    sta f:RS,x
    inx
    cpx #RS_CLEAR
    bne @zero
    lda #$FF
    sta f:RS_CFIRST
    sta f:RS_CFIRST+1
    lda f:EngHdmaBuild
    and #$01
    beq @set0
    lda #$50
    bra @setb
@set0:
    lda #$40
@setb:
    sta f:RS_BASE+1
    ; ---- the vertical blank's part of the original's frame interrupt ----
    lda <zVdcCrLo
    and #$FB
    sta <zVdcCrLo
    lda <zRasterEffect
    sta RasterEffectNow
    beq @at4
    lda <zRasterArg
    sta RasterLine
    stz RasterStep
    CALL RasterStart
    lda <zVdcCrLo
    ora #$04
    sta <zVdcCrLo
@at4:
    lda <zVdcCrLo
    ldx <zDisplayDelay
    beq @at5
    dec <zDisplayDelay
    beq @at5
    and #$3F
@at5:
    ora #$08
    sta VdcCrShadow
    sta f:RS_CR
    lda ScrollXFrac
    sta ScrollBandFirst
    lda ScrollYFrac
    sta ScrollBandFourth
    rep #$20
.a16
    lda ScrollX
    sta ScrollBgx
    lda ScrollY
    sta ScrollBgy
    sep #$20
.a8
    ; ---- display: the layers, TM, forced blank ----
    lda f:EngPpu+PPU_TM
    and #(TM_LAYERS ^ $FF)
    sta f:RS_TBASE
    lda f:RS_CR
    bpl @nobg
    lda f:EngSceneKind
    cmp #ENG_PROFILE_SCENE
    bne @bgboth
    lda f:RS_TBASE              ; the scene profile: BG1 and OBJ, no BG2 (scenepic_NOTES.txt NEEDS 7)
    ora #$01
    bra @bgset
@bgboth:
    lda f:RS_TBASE
.if MODE3
    ora #$01                    ; MODE3_NOTES.txt section 5.6: BG1 only; the HUD is sprites and BG2 (4 bits a pixel in mode 3) holds nothing
.else
    ora #$03
.endif
@bgset:
    sta f:RS_TBASE
@nobg:
    lda f:RS_CR
    and #$40
    beq @noobj
    lda f:RS_TBASE
    ora #$10
    sta f:RS_TBASE
@noobj:
    lda f:RS_TBASE
    sta f:EngPpu+PPU_TM
    lda f:RS_CR
    and #$C0
    beq @blank
    lda f:EngDisplayWant
    and #$7F
    sta f:EngDisplayWant
    bra @shown
@blank:
    lda f:EngDisplayWant
    ora #$80
    sta f:EngDisplayWant
@shown:
    lda f:StWorld               ; a story world: its banded picture follows the scroll (snes/native/story.s StoryBandUpdate; nothing when none is on screen)
    beq @nostb
    rep #$20
.a16
    lda ScrollBgy
    dec a                       ; the top line shown (VOFS below)
    lsr a
    lsr a
    lsr a
    sep #$20
.a8
    and #$3F                    ; its map row, 0-63
    CALL StoryBandUpdate
@nostb:
    ; ---- band 0: the blank's write, shown from line 0 (HOFS = BXR, VOFS = BYR - 1, both mod 512) ----
    rep #$30
.a16
.i16
    lda ScrollBgx
    and #$01FF
    sta f:EngScroll+PPU_BG1HOFS
    sta f:RS_SH
    lda ScrollBgy
    dec a
    and #$01FF
    sta f:EngScroll+PPU_BG1VOFS
    sta f:RS_SV
    lda f:RS_BASE
    sta f:RS_SPTR
    clc
    adc #$0500
    sta f:RS_TPTR
    lda f:RS_TBASE
    and #$00FF
    sta f:RS_TVAL
    sep #$30
.a8
.i8
    ; ---- the effect's steps ----
    lda RasterEffectNow
    beq @finish
    cmp #32
    bcs @finish                         ; the original read code past its table here; the game stores 0 to $1D
    lda RasterLine
    sta f:RS_N
@step:
    lda #$00
    sta f:RS_RCRSET
    CALL RasterInterrupt
    lda f:RS_RCRSET
    beq @finish
    rep #$20
.a16
    lda f:RS_RCR
    sec
    sbc #$0040
    bcc @stop                           ; a compare below $40 never matches
    cmp f:RS_N
    bcc @stop                           ; the counter only goes up: a line not past this one never comes
    beq @stop
    cmp #262
    bcs @stop
    sta f:RS_N
    sep #$20
.a8
    bra @step
@stop:
.a16
    sep #$20
.a8
@finish:
    jsr FinishFrame
    rts

; WHAT IT DOES: Closes the tables, writes the channels' records and EngHdmaEn, notes the sprite palette to put back.
; Entry: after the steps. Exit: A, X, Y changed.
FinishFrame:
.a8
.i8
    rep #$30
.a16
.i16
    lda f:RS_SRUNS
    beq @noscroll
    lda #224
    sec
    sbc f:RS_SFIRST
    jsr EmitScroll
    lda f:RS_SPTR
    tax
    sep #$20
.a8
    lda #$00
    sta f:ENG,x
    rep #$20
.a16
@noscroll:
    lda f:RS_TRUNS
    beq @notm
    lda #224
    sec
    sbc f:RS_TFIRST
    jsr EmitTm
    lda f:RS_TPTR
    tax
    sep #$20
.a8
    lda #$00
    sta f:ENG,x
    rep #$20
.a16
@notm:
    jsr BuildColour                     ; A = 1 when it built the colour tables (RS_CSLOT the OBJ palette), else 0
    sta f:RS_COLOK
    sep #$30
.a8
.i8
    lda #$00
    sta f:RS_EN
    lda f:RS_SRUNS
    beq @c3
    HDMA_REC 2, $03, $0D, $0000
    lda f:RS_EN
    ora #$04
    sta f:RS_EN
@c3:
    lda f:RS_TRUNS
    beq @c4
    HDMA_REC 3, $00, $2C, $0500
    lda f:RS_EN
    ora #$08
    sta f:RS_EN
@c4:
    lda f:RS_COLOK
    bne @colours
    jmp @done
@colours:
    HDMA_REC 4, $03, $21, $0540
    HDMA_REC 5, $02, $22, $0580
    HDMA_REC 6, $02, $22, $05C0
    HDMA_REC 7, $02, $22, $0600
    lda f:RS_EN
    ora #$F0
    sta f:RS_EN
    lda f:RS_CSLOT                      ; the palette to put back in the next blank (8 + slot, kept plus one)
    clc
    adc #9
    sta f:RS_FLAT
@done:
    lda f:RS_EN
    sta f:EngHdmaEn
    rts

; ---------------------------------------------------------------------------------------------------------------------------------------------
; The tables: runs of the scroll and of TM, as they close
; ---------------------------------------------------------------------------------------------------------------------------------------------

; WHAT IT DOES: Records one scroll write (RS_WF the first line it shows on, RS_WH, RS_WV) in the scroll table: a write on a line already taken
; replaces it, a write that changes nothing is dropped, a later line closes the run before it.
; Entry: A 16, X 16. Exit: A, X changed.
.a16
.i16
PutScroll:
.a16
.i16
    lda f:RS_WF
    cmp #224
    bcc @visible
    rts                                 ; below the picture
@visible:
    cmp f:RS_SFIRST
    beq @replace
    lda f:RS_WH
    cmp f:RS_SH
    bne @new
    lda f:RS_WV
    cmp f:RS_SV
    bne @new
    rts
@new:
    lda f:RS_WF
    sec
    sbc f:RS_SFIRST
    jsr EmitScroll
    lda f:RS_SRUNS
    inc a
    sta f:RS_SRUNS
@replace:
    lda f:RS_WF
    sta f:RS_SFIRST
    lda f:RS_WH
    sta f:RS_SH
    lda f:RS_WV
    sta f:RS_SV
    rts

; WHAT IT DOES: Writes the pending scroll run, A lines long, into the table: entries of at most 127 lines (count, HOFS word, VOFS word: the
; transfer mode 3 of BG1HOFS, BG1HOFS, BG1VOFS, BG1VOFS).
; Entry: A 16 = the lines (1 or more). Exit: A, X changed.
EmitScroll:
.a16
.i16
    cmp #128
    bcc @last
    pha
    lda #127
    jsr @one
    pla
    sec
    sbc #127
    bra EmitScroll
@last:
@one:
    pha
    lda f:RS_SPTR
    and #$0FFF
    cmp #$04F0
    bcc @room
    pla
    rts                                 ; table full (not reachable: 224 lines at most)
@room:
    lda f:RS_SPTR
    tax
    pla
    sep #$20
.a8
    sta f:ENG,x
    rep #$20
.a16
    lda f:RS_SH
    sta f:ENG+1,x
    lda f:RS_SV
    sta f:ENG+3,x
    txa
    clc
    adc #5
    sta f:RS_SPTR
    rts

; WHAT IT DOES: Records one TM write (RS_WF first line, RS_WT the value) in the TM table, as PutScroll does for the scroll.
; Entry: A 16, X 16. Exit: A, X changed.
PutTm:
.a16
.i16
    lda f:RS_WF
    cmp #224
    bcc @visible
    rts
@visible:
    cmp f:RS_TFIRST
    beq @replace
    lda f:RS_WT
    cmp f:RS_TVAL
    bne @new
    rts
@new:
    lda f:RS_WF
    sec
    sbc f:RS_TFIRST
    jsr EmitTm
    lda f:RS_TRUNS
    inc a
    sta f:RS_TRUNS
@replace:
    lda f:RS_WF
    sta f:RS_TFIRST
    lda f:RS_WT
    sta f:RS_TVAL
    rts

; WHAT IT DOES: Writes the pending TM run, A lines long, as entries of at most 127 lines (count, TM).
; Entry: A 16 = the lines (1 or more). Exit: A, X changed.
EmitTm:
.a16
.i16
    cmp #128
    bcc @last
    pha
    lda #127
    jsr @one
    pla
    sec
    sbc #127
    bra EmitTm
@last:
@one:
    pha
    lda f:RS_TPTR
    and #$0FFF
    cmp #$0530
    bcc @room
    pla
    rts
@room:
    lda f:RS_TPTR
    tax
    pla
    sep #$20
.a8
    sta f:ENG,x
    lda f:RS_TVAL
    sta f:ENG+1,x
    rep #$20
.a16
    inx
    inx
    txa
    sta f:RS_TPTR
    rts

; WHAT IT DOES: When a step flattened the sprite colours (RS_CFIRST below 224) and obj_ gave the original's sprite palette 0 an OBJ palette, writes
; the four colour channels' tables: for each of 4 lines from RS_CFIRST, 4 colours (colours 1-4, 5-8, 9-12, then 12-15 of the palette) set to
; COLOUR_FLAT; before that line each channel rewrites the colours of its first group with their own values (a channel's first transfer is at line 0).
; Channel 4 (mode 3) writes the CGRAM address twice and its colour, channels 5-7 (mode 2) the next colours: HDMA runs the channels in order, so the
; four colours of a line are consecutive.
; Entry: A 16, X 16. Exit: A = 1 tables built (RS_CSLOT the OBJ palette), 0 none. X, Y changed.
BuildColour:
.a16
.i16
    lda f:RS_CFIRST
    cmp #224
    bcc @some
    lda #$0000
    rts
@some:
    sep #$20
.a8
    lda f:ObjPalSlotOf
    rep #$20
.a16
    and #$00FF
    cmp #8
    bcc @slot
    lda #$0000
    rts
@slot:
    sta f:RS_CSLOT
    ldy #$0000                          ; the channel, 0-3
@chan:
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:RS_BASE
    clc
    adc #$0540
    sta f:RS_CP
    tya
    inc a
    sta f:RS_CK
    jsr ColourTrue
    lda f:RS_CFIRST
@before:
    cmp #128
    bcc @bl
    pha
    lda #127
    jsr ColEntry
    pla
    sec
    sbc #127
    bra @before
@bl:
    jsr ColEntry
    lda #$0000
    sta f:RS_CG
@group:
    lda f:RS_CG
    clc
    adc f:RS_CFIRST
    cmp #224
    bcs @tail                           ; lines past the picture are not written
    lda f:RS_CG
    asl a
    asl a
    inc a                               ; 1 + 4 * group
    cmp #13
    bcc @kb
    lda #12
@kb:
    sta f:RS_CK
    tya
    clc
    adc f:RS_CK
    sta f:RS_CK
    lda #COLOUR_FLAT
    sta f:RS_CV
    lda #$0001
    jsr ColEntry
    lda f:RS_CG
    inc a
    sta f:RS_CG
    cmp #$0004
    bne @group
@tail:
    lda f:RS_CP
    tax
    sep #$20
.a8
    lda #$00
    sta f:ENG,x
    rep #$20
.a16
    iny
    cpy #$0004
    beq @built
    jmp @chan
@built:
    lda #$0001
    rts

; WHAT IT DOES: RS_CV := the colour RS_CK of the flattened OBJ palette as the shadow holds it.
; Entry: A 16, X 16. Exit: A, X changed.
ColourTrue:
.a16
.i16
    lda f:RS_CSLOT
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:RS_CK
    adc f:RS_CK
    tax
    lda f:EngCgram + $100,x
    sta f:RS_CV
    rts

; WHAT IT DOES: Adds one entry to channel Y's colour table at RS_CP: the line count (A), for channel 0 the CGRAM address twice (128 + 16 * the
; OBJ palette + the colour RS_CK), then the colour RS_CV.
; Entry: A 16 = count, Y = the channel 0-3 (16). Exit: A, X changed, RS_CP moved on.
ColEntry:
.a16
.i16
    pha
    lda f:RS_CP
    tax
    pla
    sep #$20
.a8
    sta f:ENG,x
    inx
    cpy #$0000
    bne @mode2
    lda f:RS_CSLOT
    asl a
    asl a
    asl a
    asl a                               ; 16 * the palette
    clc
    adc #128
    clc
    adc f:RS_CK
    sta f:ENG,x
    inx
    sta f:ENG,x
    inx
@mode2:
    rep #$20
.a16
    lda f:RS_CV
    sta f:ENG,x
    inx
    inx
    txa
    sta f:RS_CP
    rts

.a8
.i8
; ---------------------------------------------------------------------------------------------------------------------------------------------
; The hardware halves of the raster interrupt, as records
; ---------------------------------------------------------------------------------------------------------------------------------------------

; @original WriteBandScroll 69:42F9
; WHAT IT DOES: One raster band's background scroll is written at the step's line: here it is recorded as the scroll from picture line n + 1
; (n = the step's compare count), HOFS = BXR mod 512, VOFS = (BYR - (n + 1)) mod 512.
; HOW: PutScroll (above). The game's band words are the 9-word arrays ScrollBgx / ScrollBgy.
; Entry: X band (0-8). Exit: A BYR's high byte, N and Z from it; X, Y and C kept.
WriteBandScroll:
.a8
.i8
    php
    phy
    phx
    txa
    asl a
    tay
    lda ScrollBgy+1,y
    sta f:RS_TMPA
    rep #$30
.a16
.i16
    lda ScrollBgx,y
    and #$01FF
    sta f:RS_WH
    lda f:RS_N
    inc a
    sta f:RS_WF
    lda ScrollBgy,y
    sec
    sbc f:RS_WF
    and #$01FF
    sta f:RS_WV
    jsr PutScroll
    sep #$30
.a8
.i8
    plx
    ply
    plp
    lda f:RS_TMPA
    rts

; @original RasterBandThenLine 45:0F0
; WHAT IT DOES: The usual step: the band's scroll, then the next compare line is set and the step counted.
; Entry: X band, A the next compare value (the chip's RCR, low byte; high byte 0). Exit: as RasterDone.
RasterBandThenLine:
.a8
.i8
    pha
    jsr WriteBandScroll
    pla
    ; falls into RasterSetNextLine

; @original RasterSetNextLine 45:0ED
; WHAT IT DOES: Counts the step and sets the next compare value (high byte 0).
; Entry: A the next compare value. Exit: as RasterDone.
RasterSetNextLine:
    inc RasterStep
    clc
    jsr RasterRcrC
    ; falls into RasterDone

; @original RasterDone 45:52E
; WHAT IT DOES: Ends a step. (The interrupt's CLI and exit have nothing here to do: the driver goes on with the next step if one set a compare.)
; Entry: from a step. Exit: to the step's caller.
RasterDone:
    rts

; WHAT IT DOES: The step writes the compare register: A low byte, C the high byte (0 or 1). The next step runs at count RCR - $40.
; Entry: A, C. Exit: A changed; X, Y kept.
RasterRcrC:
.a8
.i8
    sta f:RS_RCR
    lda #$00
    rol a
    sta f:RS_RCR+1
    lda #$01
    sta f:RS_RCRSET
    rts

; WHAT IT DOES: The compare value A + $40 (low byte, high byte 0): effect 20's `RasterEffect20_at0`, the line from a band's Y.
; Entry: A. Exit: A changed.
RasterRcrPlus40:
.a8
.i8
    clc
    adc #$40
    clc
    jmp RasterRcrC

; WHAT IT DOES: The step writes the video chip's control register with A as the value: the layers (bit 7 the background = BG1 and the HUD's BG2,
; bit 6 the sprites) are TM from the step's line, n + 1, on.
; Entry: A the control value. Exit: A, X, Y kept (flags changed).
RasterControl:
.a8
.i8
    pha
    phx
    phy
    php
    sta f:RS_TMPA
    lda f:RS_TBASE
    and #(TM_LAYERS ^ $FF)
    sta f:RS_WT
    lda f:RS_TMPA
    bpl @nobg
    lda f:RS_WT
    ora #$03
    sta f:RS_WT
@nobg:
    lda f:RS_TMPA
    and #$40
    beq @noobj
    lda f:RS_WT
    ora #$10
    sta f:RS_WT
@noobj:
    rep #$30
.a16
.i16
    lda f:RS_N
    inc a
    sta f:RS_WF
    lda f:RS_WT
    and #$00FF
    sta f:RS_WT
    jsr PutTm
    sep #$30
.a8
.i8
    plp
    ply
    plx
    pla
    rts

; WHAT IT DOES: The step flattens the sprite colours of the original's palette 0 (to one colour) from line n + 1: notes the first line; the
; colour tables are built when the frame is closed.
; Entry: nothing. Exit: all kept.
RasterFlatten:
.a8
.i8
    pha
    php
    rep #$20
.a16
    lda f:RS_CFIRST
    cmp #$FFFF
    bne @have
    lda f:RS_N
    inc a
    sta f:RS_CFIRST
@have:
    plp
.a8
    pla
    rts

; ---------------------------------------------------------------------------------------------------------------------------------------------
; The effects that wrote the chip inline (asm/rondo/system/raster.s). Band b of ScrollBgx/ScrollBgy: the word at +2b, low byte first; the working
; band is band 8 (+16, +17). A compare value is the chip's RCR: the step it sets runs at count RCR - $40.
; ---------------------------------------------------------------------------------------------------------------------------------------------

; The band in X (already doubled) goes to the working band.
.macro COPY_X_TO_WORK
    lda ScrollBgx,x
    sta ScrollBgx+16
    lda ScrollBgx+1,x
    sta ScrollBgx+17
.endmacro

; The working band's Y := band X's Y + a byte of a table (the carry into the high byte).
.macro WORK_Y_ADD8 table
    lda ScrollBgy,x
    clc
    adc table,y
    sta ScrollBgy+16
    lda #$00
    adc ScrollBgy+1,x
    sta ScrollBgy+17
.endmacro

; A table step: band and Y offset by the step, the next compare $40 + the line by the step.
.macro TABLE_STEP bands, adds, lines
    tay
    lda bands,y
    asl a
    tax
    COPY_X_TO_WORK
    WORK_Y_ADD8 adds
    ldx #$08
    jsr WriteBandScroll
    inc RasterStep
    lda #$40
    clc
    adc lines,y
    jsr RasterRcrC
    rts
.endmacro

; The working band := band 0's X.
.macro WORK_X_FROM_BAND0
    lda ScrollBgx
    sta ScrollBgx+16
    lda ScrollBgx+1
    sta ScrollBgx+17
.endmacro

; @original RasterEffect6 43:643
; WHAT IT DOES: Raster effect 6: seven bands from tables.
; HOW: Band 4 to line $27, five steps from the tables, then band 1 at Y $DB.
; Entry: a step. Exit: to the step's caller (RasterDone).
RasterEffect6:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$06
    bne @at1
    lda ScrollBgx+2
    sta ScrollBgx+16
    lda ScrollBgx+3
    sta ScrollBgx+17
    lda #$DB
    sta ScrollBgy+16
    JUMP RasterEndWorkBand
@at0:
    ldx #$04
    lda #$67
    jmp RasterBandThenLine
@at1:
    TABLE_STEP Effect6Bands, Effect6YAdds, Effect6Lines

; @original RasterEffect7 43:6B6
; WHAT IT DOES: Raster effect 7: seven bands from tables, with word Y offsets.
; HOW: Band 4, five steps from the tables, then band 1 at Y $11B.
RasterEffect7:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$06
    bne @at1
    lda ScrollBgx+2
    sta ScrollBgx+16
    lda ScrollBgx+3
    sta ScrollBgx+17
    lda #$1B
    sta ScrollBgy+16
    lda #$01
    sta ScrollBgy+17
    JUMP RasterEndWorkBand
@at0:
    ldx #$04
    lda #$67
    jmp RasterBandThenLine
@at1:
    tay
    lda Effect6Bands,y
    asl a
    tax
    tya
    asl a
    tay
    COPY_X_TO_WORK
    lda ScrollBgy,x
    clc
    adc Effect7YAdds,y
    sta ScrollBgy+16
    lda ScrollBgy+1,x
    adc Effect7YAdds+1,y
    sta ScrollBgy+17
    ldx #$08
    jsr WriteBandScroll
    tya
    lsr a
    tay
    inc RasterStep
    lda #$40
    clc
    adc Effect6Lines,y
    jsr RasterRcrC
    rts

; @original RasterEffect8 43:76A
; WHAT IT DOES: Raster effect 8: the most elaborate of the splits. Two bands from tables, a third, the sprites off, then the sprite colours
; flattened below a line and put back at the screen's end.
; HOW: a step per band; the converted steps 0 and 3 (snes/game/raster.s), step 4 below, step 5 flattens (RasterFlattenStep), later ones restore.
RasterEffect8:
.a8
.i8
    lda RasterStep
    bne @s1
    JUMP RasterEffect8Step0
@s1:
    cmp #$03
    bcs @s2
    tay
    lda Effect8Bands,y
    asl a
    tax
    tya
    asl a
    tay
    COPY_X_TO_WORK
    lda ScrollBgy,x
    clc
    adc Effect8YAdds,y
    sta ScrollBgy+16
    lda ScrollBgy+1,x
    adc Effect8YAdds+1,y
    sta ScrollBgy+17
    ldx #$08
    jsr WriteBandScroll
    tya
    lsr a
    tay
    inc RasterStep
    lda #$40
    clc
    adc Effect8Lines,y
    jsr RasterRcrC
    rts
@s2:
    bne @s3
    JUMP RasterEffect8Step3
@s3:
    cmp #$04
    bne @s4
    jmp RasterEffect8Step4
@s4:
    cmp #$05
    bne @at5
    jmp RasterFlattenStep
@at5:
    jmp RasterRestoreStep

; The step that flattens the sprite colours (effect 8's step 5; effects 14, 23, 25 and 29 end in it): the colours of sprite palette 0 become one
; colour from line n + 1, the sprites' bit of the control value is cut by the frame's flicker mask (even frames off, odd on), the compare is
; $0121 (count 225, below the picture) where the original put the colours back.
RasterFlattenStep:
.a8
.i8
    jsr RasterFlatten
    lda <zFrameCount
    and #$01
    tax
    lda <zVdcCrLo
    and FlickerMasks,x
    jsr RasterControl
    inc RasterStep
    lda #$21
    sec
    jsr RasterRcrC
    rts

; The step that puts the colours back (count 225): nothing to do here, the next blank's palette send does (FrameVideoSetup, RS_FLAT).
RasterRestoreStep:
.a8
.i8
    rts

; @original RasterEffect8Step4 43:730
; WHAT IT DOES: Effect 8's fifth step: the sprites off below the band; the next compare is line $E0.
RasterEffect8Step4:
.a8
.i8
    lda <zVdcCrLo
    and #$BF
    jsr RasterControl
    lda #$E0
    jmp RasterSetNextLine

; @original RasterEffect11 44:0C1
; WHAT IT DOES: Raster effect 11: the sprites off below the line.
RasterEffect11:
.a8
.i8
    lda <zVdcCrLo
    and #$BF
    jsr RasterControl
    rts

; @original RasterEffect12 44:0CE
; WHAT IT DOES: Raster effect 12: five bands from tables (Stage 0's, proved: SNES_PLAN 19).
; HOW: Band 2 to line $3F, three steps from the tables, then band 5 at Y $B8 (the working band's Y high as step 3 left it).
RasterEffect12:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$04
    bne @at1
    lda ScrollBgx+10
    sta ScrollBgx+16
    lda ScrollBgx+11
    sta ScrollBgx+17
    lda #$B8
    sta ScrollBgy+16
    JUMP RasterEndWorkBand
@at0:
    ldx #$02
    lda #$7F
    jmp RasterBandThenLine
@at1:
    TABLE_STEP Effect12Bands, Effect12YAdds, Effect12Lines

; @original RasterEffect13 44:139
; WHAT IT DOES: Raster effect 13: six bands from tables, the first scrolled one line further for the one band, the last with the sprites off at
; the game's say (ScrollX band 7's low byte not 0).
RasterEffect13:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$05
    bne @at1
    WORK_X_FROM_BAND0
    lda #$CF
    sta ScrollBgy+16
    ldx #$08
    jsr WriteBandScroll
    lda ScrollX+14
    beq @at2
    lda <zVdcCrLo
    and #$BF
    jsr RasterControl
@at2:
    rts
@at0:
    inc ScrollBgy+9
    ldx #$04
    jsr WriteBandScroll
    dec ScrollBgy+9
    lda #$5F
    jmp RasterSetNextLine
@at1:
    tay
    lda Effect13Bands,y
    asl a
    tax
    tya
    asl a
    tay
    COPY_X_TO_WORK
    lda ScrollBgy,x
    clc
    adc Effect13YAdds,y
    sta ScrollBgy+16
    lda ScrollBgy+1,x
    adc Effect13YAdds+1,y
    sta ScrollBgy+17
    ldx #$08
    jsr WriteBandScroll
    tya
    lsr a
    tay
    inc RasterStep
    lda #$40
    clc
    adc Effect13Lines,y
    jsr RasterRcrC
    rts

; @original RasterEffect14 44:1D1
; WHAT IT DOES: Raster effect 14: band 4, band 0, then the sprite colours flattened and put back.
RasterEffect14:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$02
    bne @n2
    jmp RasterFlattenStep
@n2:
    cmp #$03
    bne @at1
    jmp RasterRestoreStep
@at1:
    WORK_X_FROM_BAND0
    lda ScrollBgy+1
    sta ScrollBgy+17
    lda #$2F
    sta ScrollBgy+16
    ldx #$08
    jsr WriteBandScroll
    inc RasterStep
    lda #$11
    sec
    jsr RasterRcrC
    rts
@at0:
    ldx #$04
    lda #$6F
    jmp RasterBandThenLine

; @original RasterEffect15 44:216
; WHAT IT DOES: Raster effect 15: a water wave: each line pair of band 1 shifted sideways by a table that moves with the frame tick, 20 steps,
; the water's top line from RasterWaterLine; then band 0 at Y $1B7.
RasterEffect15:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$15
    bcc @at1
    WORK_X_FROM_BAND0
    lda #$01
    sta ScrollBgy+17
    lda #$B7
    sta ScrollBgy+16
    JUMP RasterEndWorkBand
@at0:
    ldx #$02
    lda #$CF
    sec
    sbc RasterWaterLine
    jmp RasterBandThenLine
@at1:
    lda RasterStep
    dec a
    asl a
    adc ScrollBgy+2
    clc
    adc #$8F
    sta ScrollBgy+16
    lda #$00
    adc ScrollBgy+3
    sta ScrollBgy+17
    lda <zFrameTick
    lsr a
    lsr a
    lsr a
    clc
    adc RasterStep
    and #$07
    asl a
    tay
    lda WaterWave,y
    clc
    adc ScrollBgx+2
    sta ScrollBgx+16
    lda WaterWave+1,y
    adc ScrollBgx+3
    sta ScrollBgx+17
    ldx #$08
    jsr WriteBandScroll
    lda RasterStep
    asl a
    sta ScrollBgy+16
    lda #$CF
    sec
    sbc RasterWaterLine
    clc
    adc ScrollBgy+16
    jsr RasterRcrC
    inc RasterStep
    rts

; @original RasterEffect16 44:2B1
; WHAT IT DOES: Raster effect 16: six bands from tables. HOW: Band 5 to line $17, four steps from the tables, then band 1 at Y $BF.
RasterEffect16:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$05
    bne @at1
    lda ScrollBgx+2
    sta ScrollBgx+16
    lda ScrollBgx+3
    sta ScrollBgx+17
    lda #$BF
    sta ScrollBgy+16
    JUMP RasterEndWorkBand
@at0:
    ldx #$05
    lda #$57
    jmp RasterBandThenLine
@at1:
    TABLE_STEP Effect16Bands, Effect16YAdds, Effect16Lines

; @original RasterEffect17 44:321
; WHAT IT DOES: Raster effect 17: six bands from tables. HOW: Band 4 to line $27, four steps from the tables, then band 2 at Y $D7.
RasterEffect17:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$05
    bne @at1
    lda ScrollBgx+4
    sta ScrollBgx+16
    lda ScrollBgx+5
    sta ScrollBgx+17
    lda #$D7
    sta ScrollBgy+16
    JUMP RasterEndWorkBand
@at0:
    ldx #$04
    lda #$67
    jmp RasterBandThenLine
@at1:
    TABLE_STEP Effect17Bands, Effect17YAdds, Effect17Lines

; @original RasterEffect18 44:38F
; WHAT IT DOES: Raster effect 18: a band whose height the game sets (band 2's Y low byte), then the rest of the screen following it.
; HOW: The fixed band (X from band 0, X high 1, Y $168) to the line in band 2's Y, then band 1 built from band 0 moved down by that height, then
; the fixed band again.
RasterEffect18:
.a8
.i8
    lda RasterStep
    beq @at0
    dec a
    beq @at1
    lda ScrollBgx
    sta ScrollBgx+16
    lda #$01
    sta ScrollBgx+17
    lda #$68
    sta ScrollBgy+16
    lda #$01
    sta ScrollBgy+17
    JUMP RasterEndWorkBand
@at0:
    lda ScrollBgx
    sta ScrollBgx+16
    lda #$01
    sta ScrollBgx+17
    lda #$68
    sta ScrollBgy+16
    lda #$01
    sta ScrollBgy+17
    ldx #$08
    jsr WriteBandScroll
    inc RasterStep
    lda ScrollBgy+4
    jmp RasterRcrPlus40
@at1:
    lda ScrollBgx
    sta ScrollBgx+2
    lda ScrollBgx+1
    sta ScrollBgx+3
    lda ScrollBgy
    clc
    adc ScrollBgy+4
    sta ScrollBgy+2
    lda #$00
    adc #$00
    sta ScrollBgy+3
    ldx #$01
    jsr WriteBandScroll
    inc RasterStep
    lda #$E0
    sec
    sbc ScrollBgy+4
    clc
    adc #$40
    jsr RasterRcrC
    rts

; @original RasterEffect19 44:415
; WHAT IT DOES: Raster effect 19: a stretch of screen with the sprites off, its edges set by two bytes the game moves (band 5's and band 6's Y low
; bytes). HOW: Band 0 with the sprites off to the first edge; band 1 with the sprites on to the second; band 2, the sprites off again if band 6's
; Y high byte is 0.
RasterEffect19:
.a8
.i8
    lda RasterStep
    beq @at0
    dec a
    beq @at1
    lda ScrollBgy+13
    bne @at2
    lda <zVdcCrLo
    and #$BF
    jsr RasterControl
@at2:
    ldx #$02
    jsr WriteBandScroll
    rts
@at0:
    ldx #$00
    jsr WriteBandScroll
    lda <zVdcCrLo
    and #$BF
    jsr RasterControl
    inc RasterStep
    lda ScrollBgy+10
    jmp RasterRcrPlus40
@at1:
    ldx #$01
    jsr WriteBandScroll
    lda <zVdcCrLo
    ora #$40
    jsr RasterControl
    inc RasterStep
    lda ScrollBgy+12
    clc
    adc #$40
    jsr RasterRcrC
    rts

; @original RasterEffect20 44:479
; WHAT IT DOES: Raster effect 20: as effect 19 with the edges allowed to meet: steps skip when a moving edge passes a fixed line at $60, $77, $A7
; or $BF. HOW: Band 3, band 0 and band 6 up to those lines, band 1 sprites off, band 4 sprites on.
RasterEffect20:
.a8
.i8
    lda RasterStep
    beq @at1
    dec a
    beq @at2
    dec a
    beq @at3
    dec a
    beq @at4
    lda <zVdcCrLo
    ora #$40
    jsr RasterControl
    ldx #$04
    jsr WriteBandScroll
    rts
@at1:
    ldx #$03
    jsr WriteBandScroll
    inc RasterStep
    lda ScrollBgy+10
    cmp #$60
    bcs @at5
    inc RasterStep
    bra @at6
@at5:
    lda #$5F
@at6:
    jmp RasterRcrPlus40
@at2:
    ldx #$00
    jsr WriteBandScroll
    lda ScrollBgy+10
    cmp #$77
    bcs @at7
    inc RasterStep
    lda ScrollBgy+10
    jmp RasterRcrPlus40
@at7:
    lda #$04
    sta RasterStep
    lda #$A7
    jmp RasterRcrPlus40
@at4:
    ldx #$06
    jsr WriteBandScroll
    lda <zVdcCrLo
    ora #$40
    jsr RasterControl
    inc RasterStep
    lda ScrollBgy+12
    cmp #$A8
    bcs @at8
    lda #$A7
@at8:
    jmp RasterRcrPlus40
@at3:
    ldx #$01
    jsr WriteBandScroll
    lda <zVdcCrLo
    and #$BF
    jsr RasterControl
    inc RasterStep
    lda ScrollBgy+12
    cmp #$BF
    beq @at9
    cmp #$A7
    bcc @at0
    inc RasterStep
@at0:
    jmp RasterRcrPlus40
@at9:
    rts

; @original RasterEffect21 44:532
; WHAT IT DOES: Raster effect 21: five bands split at $7F, $87 and $FF, then a late compare ($0107), the sprites off in the last at a stage value
; (zRasterStage 3). HOW: Bands 2, 1, 3, then band 0 twice.
RasterEffect21:
.a8
.i8
    lda RasterStep
    beq @at0
    dec a
    beq @at1
    dec a
    beq @at2
    dec a
    beq @at3
    lda <zRasterStage
    cmp #$03
    bne @at4
    lda <zVdcCrLo
    and #$BF
    jsr RasterControl
@at4:
    WORK_X_FROM_BAND0
    lda #$C7
    sta ScrollBgy+16
    stz ScrollBgy+17
    JUMP RasterEndWorkBand
@at0:
    ldx #$02
    lda #$7F
    jmp RasterBandThenLine
@at1:
    ldx #$01
    lda #$87
    jmp RasterBandThenLine
@at2:
    ldx #$03
    lda #$FF
    jmp RasterBandThenLine
@at3:
    WORK_X_FROM_BAND0
    lda #$BF
    sta ScrollBgy+16
    stz ScrollBgy+17
    ldx #$08
    jsr WriteBandScroll
    inc RasterStep
    lda #$07
    sec
    jsr RasterRcrC
    rts

; @original RasterEffect23 44:5E1
; WHAT IT DOES: Raster effect 23: the sprite colours flattened from line $C1's compare ($0101) and put back after.
RasterEffect23:
.a8
.i8
    lda RasterStep
    beq @at0
    dec a
    bne @at1
    jmp RasterFlattenStep
@at1:
    jmp RasterRestoreStep
@at0:
    inc RasterStep
    lda #$01
    sec
    jsr RasterRcrC
    rts

; @original RasterEffect25 44:5FE
; WHAT IT DOES: Raster effect 25: the sprite colours flattened at once and put back after.
RasterEffect25:
.a8
.i8
    lda RasterStep
    bne @at0
    jmp RasterFlattenStep
@at0:
    jmp RasterRestoreStep

; @original RasterEffect29 44:609
; WHAT IT DOES: Raster effect 29: the sprite colours flattened from a later compare ($0118) than effect 23's, and put back after.
RasterEffect29:
.a8
.i8
    lda RasterStep
    beq @at0
    dec a
    bne @at1
    jmp RasterFlattenStep
@at1:
    jmp RasterRestoreStep
@at0:
    inc RasterStep
    lda #$18
    sec
    jsr RasterRcrC
    rts

; @original RasterEffect24 44:626
; WHAT IT DOES: Raster effect 24: water under a line with a wave that moves on its own counter (zWaveCounter), for 16 steps; each step the
; background moves further down, two or three lines by a slower wave.
; HOW: Band 0, then each step's X from band 1 plus the wave. The next compare is kept in band 2's X word, itself moved on at each step.
RasterEffect24:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$11
    bcc @at1
    JUMP RasterEndBand1
@at1:
    lda RasterStep
    dec a
    asl a
    adc ScrollBgy+2
    sta ScrollBgy+16
    stz ScrollBgy+17
    lda <zWaveCounter
    lsr a
    lsr a
    lsr a
    clc
    adc RasterStep
    and #$07
    asl a
    tay
    lda DeepWave,y
    clc
    adc ScrollBgx+2
    sta ScrollBgx+16
    lda DeepWave+1,y
    adc ScrollBgx+3
    sta ScrollBgx+17
    ldx #$08
    jsr WriteBandScroll
    lda <zWaveCounter
    lsr a
    lsr a
    lsr a
    clc
    adc RasterStep
    lsr a
    lsr a
    lsr a
    and #$01
    clc
    adc #$02
    adc ScrollBgx+4
    sta ScrollBgx+4
    sta f:RS_RCR
    lda #$00
    adc ScrollBgx+5
    sta ScrollBgx+5
    sta f:RS_RCR+1
    lda #$01
    sta f:RS_RCRSET
    inc RasterStep
    rts
@at0:
    ldx #$00
    lda #$FF
    sta ScrollBgx+4
    stz ScrollBgx+5
    jmp RasterBandThenLine

; @original RasterEffect26 44:6B0
; WHAT IT DOES: Raster effect 26: a marked band every two lines, for $70 steps (RasterMarks: bit 7 a wavy band, the low bits an X offset).
RasterEffect26:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$71
    bcc @at1
    JUMP RasterEndBand1
@at1:
    lda RasterStep
    tay
    dec a
    asl a
    inc a
    sta ScrollBgy+16
    lda RasterMarks,y
    bmi @at2
    stz ScrollBgx+16
    stz ScrollBgy+17
    lda #$01
    sta ScrollBgx+17
    bra @at3
@at2:
    lda #$01
    sta ScrollBgy+17
    lda <zWaveCounter
    lsr a
    lsr a
    clc
    adc RasterStep
    and #$07
    asl a
    tax
    lda DeepWave,x
    sta ScrollBgx+16
    lda DeepWave+1,x
    sta ScrollBgx+17
@at3:
    lda RasterMarks,y
    and #$7F
    clc
    adc ScrollBgx+16
    sta ScrollBgx+16
    ldx #$08
    jsr WriteBandScroll
    lda RasterStep
    asl a
    clc
    adc #$41
    jsr RasterRcrC
    inc RasterStep
    rts
@at0:
    ldx #$00
    lda #$41
    jmp RasterBandThenLine

; @original RasterEffect27 44:726
; WHAT IT DOES: Raster effect 27: a marked band every eight lines, for $1C steps.
RasterEffect27:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$1D
    bcc @at1
    JUMP RasterEndBand1
@at1:
    lda RasterStep
    tay
    dec a
    asl a
    asl a
    asl a
    inc a
    sta ScrollBgy+16
    lda RasterMarks,y
    bmi @at2
    stz ScrollBgx+16
    stz ScrollBgy+17
    lda #$01
    sta ScrollBgx+17
    bra @at3
@at2:
    lda #$01
    sta ScrollBgy+17
    lda <zWaveCounter
    lsr a
    lsr a
    clc
    adc RasterStep
    and #$07
    asl a
    tax
    lda DeepWave,x
    sta ScrollBgx+16
    lda DeepWave+1,x
    sta ScrollBgx+17
@at3:
    lda RasterMarks,y
    and #$7F
    clc
    adc ScrollBgx+16
    sta ScrollBgx+16
    ldx #$08
    jsr WriteBandScroll
    lda RasterStep
    asl a
    asl a
    asl a
    clc
    adc #$41
    jsr RasterRcrC
    inc RasterStep
    rts
@at0:
    ldx #$00
    lda #$41
    jmp RasterBandThenLine

; @original RasterEffect28 44:7A0
; WHAT IT DOES: Raster effect 28: a band every two lines from line $A7, each shaking a pixel or two sideways now and then, at random.
; HOW: Band 3, then steps with band 3's X; when the frame tick and step land on zero, the top of the random byte is added. Then band 0 at Y $7F.
RasterEffect28:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$0C
    bcc @at1
    WORK_X_FROM_BAND0
    lda #$7F
    sta ScrollBgy+16
    stz ScrollBgy+17
    JUMP RasterEndWorkBand
@at0:
    ldx #$03
    lda #$A7
    jmp RasterBandThenLine
@at1:
    lda RasterStep
    asl a
    clc
    adc #$67
    sta ScrollBgy+16
    lda RasterStep
    cmp #$01
    bne @at2
    dec ScrollBgy+16
    dec ScrollBgy+16
@at2:
    stz ScrollBgy+17
    lda ScrollBgx+6
    sta ScrollBgx+16
    lda ScrollBgx+7
    sta ScrollBgx+17
    lda <zFrameTick
    lsr a
    lsr a
    lsr a
    clc
    adc RasterStep
    lsr a
    and #$0F
    bne @at3
    lda <zRandom3
    and #$01
    inc a
    clc
    adc ScrollBgx+16
    sta ScrollBgx+16
    lda #$00
    adc ScrollBgx+17
    sta ScrollBgx+17
@at3:
    ldx #$08
    jsr WriteBandScroll
    lda RasterStep
    asl a
    clc
    adc #$A9
    jsr RasterRcrC
    inc RasterStep
    rts

; @original RasterEffect30 45:02D
; WHAT IT DOES: Raster effect 30: five bands from tables. HOW: Band 1 to line $4F, three steps from the tables, then band 0 at Y $AF.
RasterEffect30:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$04
    bne @at1
    WORK_X_FROM_BAND0
    lda #$AF
    sta ScrollBgy+16
    stz ScrollBgy+17
    JUMP RasterEndWorkBand
@at0:
    ldx #$01
    lda #$8F
    jmp RasterBandThenLine
@at1:
    TABLE_STEP Effect30Bands, Effect30YAdds, Effect30Lines

; @original RasterEffect31 45:09B
; WHAT IT DOES: Raster effect 31: the sprites off from one line and back on at another, with band 1's Y set for the second.
; HOW: Sprites off and compare $57; sprites on, band 1's Y low byte $17, band 1 and compare $E7; then band 0 at Y $A7.
RasterEffect31:
.a8
.i8
    lda RasterStep
    beq @at0
    cmp #$02
    bne @at1
    WORK_X_FROM_BAND0
    lda #$A7
    sta ScrollBgy+16
    stz ScrollBgy+17
    JUMP RasterEndWorkBand
@at0:
    lda <zVdcCrLo
    and #$BF
    jsr RasterControl
    inc RasterStep
    lda #$57
    clc
    jsr RasterRcrC
    rts
@at1:
    lda <zVdcCrLo
    ora #$40
    jsr RasterControl
    lda #$17
    sta ScrollBgy+2
    ldx #$01
    lda #$E7
    jmp RasterBandThenLine
