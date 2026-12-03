; The name entry screen's routines and the glyph reveal's object handlers: asm/rondo/menu/name_entry.s converted for the SA-1. Conventions:
; snes/game/CONVENTIONS.md and snes/game/player_input.s's head. The tile writes to the video chip are the hardware halves named in
; snes/game/hw/name_entry.txt (CALL); the choice of character, the count and the buffer are converted. MenuName and MenuNameLength are in
; BW-RAM bank $42 (24-bit, `f:`), reached through X where the original used Y.

.p816
.include "state.inc"
.include "huc.inc"

.export NameTypeCharacter, ShowNameCursor, NameBackspace, NameCursorTarget

.segment "CODE"
.a8
.i8

; @disc load scene
; @disc bytes NameGrid 6B:9645 32
; @disc bytes NameColumnPlaces 6B:9696 8
; @disc bytes NameRowPlaces 6B:969E 5


; @original NameTypeCharacter 6B:95D2
; WHAT IT DOES: Types the character the cursor is on: it is drawn at the next place, put in the
; buffer, the count goes up by one, and unless the name is full the cursor tile follows it.
; HOW: The grid character is read as the original does (row * 8 + column, the carry of the third shift added); the tile write is the hardware half NameTypeCharacterDraw (A the character); the buffer byte is stored through X (pushed), the buffer being in BW-RAM bank $42.
; Entry: nothing. Exit: name full: A 8, Z and C set, N clear, Y the count before, V from the
; grid index add; else as ShowNameCursor.
NameTypeCharacter:
.a8
.i8
    lda OBJ_WORK_H+2
    asl a
    asl a
    asl a
    adc OBJ_WORK_D+2
    tay
    lda NameGrid,y
    CALL NameTypeCharacterDraw  ; the tile of the character, palette 1, at the place of the count
    phx
    pha
    lda f:MenuNameLength
    tax
    pla
    sta f:MenuName,x
    plx
    lda f:MenuNameLength
    tay                         ; the original's Y (the count before)
    inc a
    sta f:MenuNameLength
    cmp #$08
    beq ShowNameCursor_end

; @original ShowNameCursor 6B:9605
; WHAT IT DOES: Draws the blank tile where the next character of the name will go, and keeps a
; space in the name buffer there.
; HOW: The blank tile is the hardware half ShowNameCursorDraw; the space is stored through X (pushed).
; Entry: nothing. Exit: A $20, N and Z clear, C and V from the add of the place, Y the count; X
; kept.
ShowNameCursor:
.a8
.i8
    CALL ShowNameCursorDraw     ; the blank tile at the place of the count
    lda f:MenuNameLength
    tay
    phx
    tyx
    lda #$20
    sta f:MenuName,x
    plx
    lda #$20                    ; A $20, N and Z clear, as the original's last load
ShowNameCursor_end:
    rts


; @original NameBackspace 6B:9623
; WHAT IT DOES: Takes back the last character of the name: its tile is redrawn as the erased
; tile, the count goes down by one, and the cursor tile goes where the character was.
; HOW: The erased tile is the hardware half NameBackspaceDraw (the place of the last character, before the count goes down); then the count, the space and a jump to ShowNameCursor as the original.
; Entry: the count at least 1. Exit: as ShowNameCursor.
NameBackspace:
.a8
.i8
    CALL NameBackspaceDraw      ; the erased tile at the place of the last character
    lda f:MenuNameLength
    dec a
    sta f:MenuNameLength
    tay
    lda #$20
    phx
    tyx
    sta f:MenuName,x
    plx
    bra ShowNameCursor


; @original NameCursorTarget 6B:9665
; WHAT IT DOES: Sends the name cursor object (and its pair, the next object) to the place of the
; grid character it is on: the last row, the "end" key, is wide, from $60 to $A0.
; HOW: Straight from the original: the object and the next one (X+1) by their bytes.
; Entry: X the object. Exit: A 1, N and Z clear, Y the row or the column; X kept; C as the last
; compare left it.
NameCursorTarget:
.a8
.i8
    ldy OBJ_WORK_H,x
    lda NameRowPlaces,y
    sta OBJ_WORK_G,x
    sta OBJ_WORK_G+1,x
    cpy #$04
    bne @at1
    lda #$60
    sta OBJ_WORK_F,x
    lda #$A0
    sta OBJ_WORK_F+1,x
    bra @at0
@at1:
    ldy OBJ_WORK_D,x
    lda NameColumnPlaces,y
    sta OBJ_WORK_F,x
    sta OBJ_WORK_F+1,x
@at0:
    lda #$01
    sta OBJ_WORK_E,x
    sta OBJ_WORK_E+1,x
    rts
