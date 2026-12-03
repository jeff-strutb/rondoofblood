; The file menu's, name entry's and glyph objects' drawing routines (menu_text.s, menu_glyph.s): shared names. Notes: snes/engine/menu_text_NOTES.txt.
.ifndef MENU_B_DEFS_INC
MENU_B_DEFS_INC = 1
.include "menu_defs.inc"
.include "state.inc"

FB              = $400000           ; `f:FB + name` reaches the 16-bit offsets of menu_defs.inc in bank $40
; This file group's variables: MenuVars + $A0 .. $CF (menu_font*.s keep $F0-$FF)
mbT             = MenuVars + $A0    ; 8 bytes scratch
mbRow           = MenuVars + $A8
mbCol           = MenuVars + $A9

; The file menu's map is 64 cells wide (its entries' places are 64 apart): a place (word address of the original's map) is row = place >> 6,
; column = place & 63. Changing this one number changes every conversion below.
MENU_PLACE_SHIFT = 6

; Puts the map cursor on the cell of a constant place of the original's map. A, X changed.
.macro CELL place
    lda #((place) >> MENU_PLACE_SHIFT)
    ldx #((place) & ((1 << MENU_PLACE_SHIFT) - 1))
    CALL MenuCursor
.endmacro

; Puts the map cursor on the cell the byte pair at table,Y names (row, column). A, X changed, Y kept.
.macro CELL_TABLE table
    lda table+1,y
    tax
    lda table,y
    CALL MenuCursor
.endmacro
.endif
