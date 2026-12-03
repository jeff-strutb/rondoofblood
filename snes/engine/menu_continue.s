; The continue screen's drawing halves (snes/game/hw/continue_screen.txt): the letters' tile data, the menu's blanked line, the fade of the saved
; colours. The letters are tile data the screen writes while it runs: each lies in a text-tile region of the scene package (menu_defs.inc,
; MenuTileAt), sent by MenuFrame; a place is the original's word address of that tile memory, found through the scene's region table.
; SA-1 code, CONVENTIONS entry/exit. Variables: MenuVars + $E0 ... $FF.

.p816
.include "state.inc"
.include "menu_defs.inc"

.export ClearVramRows, SetVramAddressXY, WriteLetterColumn, MariaLetterReveal
.export ContinueFade, ContinueShowMenu, ContinueWaitMaria, CopyWordsToVdc0111

.segment "CODE"
.a8
.i8

SV      = $400000 + MenuVars + $E0

; The saved colours the fade works on are SNES colours in the area bg_pal's ColourSaveAll / ColourRestoreAll use (PalSaveArea, engine.inc); bg_pal's ColourFadeSaved
; steps them.

; Maria's eight letters' patterns, $80 bytes a letter (the disc's 78:BB54, tools/snes/engine/menu_scenes.py).
MenuMariaPatterns:
.include "menu_scene_data_a.inc"

; WHAT IT DOES: Clears A rows of $40 zero words of tile memory from place X (low) / Y (high). A 0 clears 256 rows.
; Exit: A 2, X 0, Y kept, N and Z clear.
ClearVramRows:
    sta <zTemp00
    phy
    phy
    txa
    plx                         ; X = the place's high byte
    CALL MenuTileAt
@row:
    lda #$00
    ldx #$00
    ldy #$40
    CALL MenuTileFill
    dec <zTemp00
    bne @row
    ply
    ldx #$00
    lda #$02
    rts

; WHAT IT DOES: Points the tile cursor at place X (low) / Y (high). Exit: A 2, X, Y kept.
SetVramAddressXY:
.a8
.i8
    phx
    phy
    txa
    phy
    plx
    CALL MenuTileAt
    ply
    plx
    lda #$02
    rts

; WHAT IT DOES: Writes one word of a stepping letter: place (zTemp00 + column - step, zTemp01), the word of the pattern at that index.
; The pattern is read through zTemp08 in the caller's bank.
; Entry: A the column, X the letter. Exit: A the word's high byte, X kept.
; @db caller
WriteLetterColumn:
.a8
.i8
    sta <zTemp10
    phx
    lda <zTemp00
    clc
    adc <zTemp10
    sec
    sbc OBJ_WORK_D,x
    ldx <zTemp01
    CALL MenuTileAt
    plx
    phx
    lda <zTemp10
    sec
    sbc OBJ_WORK_D,x
    asl a
    tay
    lda (<zTemp08),y
    pha
    iny
    lda (<zTemp08),y
    tax
    pla
    CALL MenuTileWriteWord
    txa
    plx
    rts

; WHAT IT DOES: One step of one of Maria's turning letters: its pattern into StageMaskBuffer's two planes, its step counted, the planes
; stretched and turned by eight times the count (not a multiple of 256), and the planes written to its tile place (zTemp00/01).
; Entry: X the letter, zTemp00-01 its place, zTemp08-09 its pattern (caller's bank). Exit: X kept.
; @db caller
MariaLetterReveal:
.a8
.i8
    phx
    ldy #$00
    ldx #$00
@copy:
    lda (<zTemp08),y
    sta StageMaskBuffer+16,x
    iny
    lda (<zTemp08),y
    sta StageMaskBuffer,x
    iny
    inx
    tya
    and #$1F
    bne @same
    txa
    clc
    adc #$10
    tax
@same:
    cpy #$80
    bne @copy
    plx
    phx
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    asl a
    asl a
    asl a
    beq @place
    pha
    CALL StretchLetterPlanes
    pla
    CALL TurnLetterPlanes
@place:
    lda <zTemp00
    ldx <zTemp01
    CALL MenuTileAt
    ldy #$00
@write:
    ldx StageMaskBuffer,y
    lda StageMaskBuffer+16,y
    CALL MenuTileWriteWord
    iny
    tya
    and #$0F
    bne @cont
    tya
    clc
    adc #$10
    tay
@cont:
    cpy #$80
    bne @write
    plx
    lda #$80
    rts

; WHAT IT DOES: Fades the screen out (the continue screen's sub-mode). The first frame clears the list channels and script slots and starts
; slot 0 as kind 6 (Y the script); then every fourth frame, nine times, every colour of the saved palette (PalSaveArea, but the game's sprite palette 5: the original's
; bytes $2A0-$2BF) loses one step of each of its three channels and slot 0 restarts as kind 7, script $20; the ninth goes on.
; Entry: X, Y the dispatch's. Exit: as the step leaves them.
ContinueFade:
.a8
.i8
    lda <zField80
    bne @running
    phy
    ldx #$7E
@lists:
    stz ListChannelKind,x
    dex
    bpl @lists
    ldx #$5F
@slots:
    stz ScriptSlotKind,x
    dex
    bpl @slots
    ply
    ldx #$00
    CALL StartScriptSlotKind6
    lda #$09
    sta OBJ_WORK_D
    lda #$01
    sta OBJ_WORK_E
    inc <zField80
@out:
    rts
@running:
    dec OBJ_WORK_E
    bne @out
    lda #$01
    CALL ColourFadeSaved        ; one step down of every saved colour but sprite palette 5's (bg_pal)
    ldx #$00
    ldy #$20
    CALL StartScriptSlotKind7
    lda #$04
    sta OBJ_WORK_E
    dec OBJ_WORK_D
    bne @out
    inc <zGameSubMode
    rts

; WHAT IT DOES: Shows the menu: its script and, with no third choice, the third choice's line blanked (32 cells of entry $0110 from map
; row 10, column 64). Exit: as the original's (N and Z from the sub-mode's INC).
ContinueShowMenu:
.a8
.i8
    lda #$0E
    CALL VecStartScriptSlot0Kind1
    lda <zStage
    beq @blank
    lda ProgressCharacter
    lsr a
    bcs @done
@blank:
    lda #21                     ; row 21, column 0: the continue picture is 64 cells wide (scenepic_NOTES.txt NEEDS 8)
    ldx #0
    CALL MenuCursor
    lda #$10
    ldx #$01
    ldy #$20
    CALL MenuFillCells
@done:
    inc <zGameSubMode
    rts

; WHAT IT DOES: Maria's message, a frame (the continue screen's sub-mode). RUN: once the last letter is done goes on; before, writes every
; letter whole at once and goes on. Otherwise, once the last letter is done the screen's timer runs; until then every letter steps.
ContinueWaitMaria:
.a8
.i8
    lda BiosJoyTrigger
    and #$08
    beq @step
    lda OBJ_STATE+7
    cmp #$02
    bne @whole
    stz <zField80
    inc <zGameSubMode
    rts
@whole:
    ldx #$07
@letter:
    CALL LetterPlace
    phx
    lda <zTemp00
    ldx <zTemp01
    CALL MenuTileAt
    rep #$20
.a16
    lda <zTemp08
    sta f:SV
    sep #$20
.a8
    ldy #$40
@word:
    rep #$30
.a16
.i16
    lda f:SV
    tax
    inx
    inx
    txa
    sta f:SV
    lda f:MenuMariaPatterns-2,x
    sep #$30
.a8
.i8
    xba
    tax
    xba
    CALL MenuTileWriteWord
    dey
    bne @word
    plx
    dex
    bpl @letter
    stz <zField80
    inc <zGameSubMode
    rts
@step:
    lda OBJ_STATE+7
    cmp #$02
    bne @letters
    dec OBJ_WORK_E
    bne @out
    dec OBJ_WORK_F
    bne @out
    stz <zField80
    inc <zGameSubMode
    rts
@letters:
    ldx #$07
@one:
    CALL MariaLetterStep
    dex
    bpl @one
@out:
    rts

; WHAT IT DOES: Copies X blocks of 16 words from the pointer zTemp12 (high byte zProduct0, the caller's bank) to the tile cursor, the pointer
; moving on a block each. Exit: X 0.
; @db caller
CopyWordsToVdc0111:
.a8
.i8
    phx
@block:
    ldy #$00
@word:
    lda (<zTemp12),y
    pha
    iny
    lda (<zTemp12),y
    tax
    pla
    CALL MenuTileWriteWord
    iny
    cpy #$20
    bne @word
    tya
    clc
    adc <zTemp12
    sta <zTemp12
    lda #$00
    adc <zProduct0
    sta <zProduct0
    plx
    dex
    phx
    bne @block
    plx
    rts
