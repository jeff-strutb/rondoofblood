; menu_ / hud_: the names and BW-RAM places of the picture, text and HUD subsystem (notes: snes/engine/menu_NOTES.txt, snes/engine/hud_NOTES.txt).
; Included by every menu_*.s and hud_*.s file. Plain `NAME = value` lines.
.ifndef MENU_DEFS_INC
MENU_DEFS_INC = 1
.include "engine.inc"

; ---- the scene picture layer (outside stage play) ----------------------------------------------------------------------------------------------------
; The shadow MenuMap is BG1's map as it is in VRAM: the SNES map image, 64 x 64 words as four 32 x 32 screens (MenuMap + 2 * (the cell's index in VRAM word - $4000)), 8 KB = all of
; ENG_HUD. Every entry the text routines write is an SNES map word (slot | palette << 10) computed from the build's constants (build/snes/native/scenes/scenes_text.inc); the dirty
; cells are sent as they are by MenuFrame. A cell is (row, column) of the scene's own table.
MenuMap         = ENG_HUD           ; 8192 bytes, cell (row, col) at MenuMap + (row * 128 + col) * 2

; Bank $40 (offsets below; DB = MENU_BANK in the routines) beyond the game's state window and the MSU block ($40:2000-$40:6FFF: listed under NEEDS in menu_NOTES.txt)
MENU_BANK       = $40               ; the data bank of this subsystem's routines while they run (each entry sets it, each exit restores it)
MENU_RAM        = $2000
MenuSlotRam     = MENU_RAM          ; 5 text-tile slots of $800 bytes: 1024 words = 64 tiles each, the tile data as the scene's text draws it
MENU_SLOT_SIZE  = $0800
MENU_SLOTS      = 5
MenuVars        = $5000           ; 256 bytes (below)
MenuStage       = $5100           ; the layer's tables below ($5100-$51EF); the extra glyph regions' shadow follows at $5200 (MenuSlotRam + $3200)

; MenuVars
mvPalMap        = MenuVars + $10    ; 16 bytes: a copy of the loaded set's ScSetPal row, read by bg_pal's menu path only (BgPalMenuPal)
mvTile          = MenuVars + $02    ; word  byte offset in MenuSlotRam of the tile cursor, $FFFF none
mvScene         = MenuVars + $08    ; byte  the scene set up by MenuSceneInit, $FF none
mvOn            = MenuVars + $09    ; byte  nonzero: MenuFrame sends the map
mvNRegions      = MenuVars + $0A    ; byte  text-tile regions of the scene (at most MENU_SLOTS)
mvT             = MenuVars + $0C    ; 4 bytes scratch
mvFlush         = MenuVars + $94    ; byte  a flush ran out of budget: the rest waits
mvSceneKind     = MenuVars + $95    ; byte  the SNES profile the scene set (ENG_PROFILE_*)
mvNRow          = MenuVars + $9D    ; byte  native cursor row (0-63) -- mvNCol must follow it
mvNCol          = MenuVars + $9E    ; byte  native cursor column (0-63)
mvNDirtyLo      = MenuStage         ; 64 bytes: per row, the first column changed since it was sent ($FF clean) -- native form only
mvNDirtyHi      = MenuStage + $40   ; 64 bytes: per row, the last column changed
; the native front end's glyph / text regions (up to 8: the five GlyphPlaces regions of a menu set, then the set's own glyph string regions), described by the build (scenes.py's ScSetX
; descriptors): the SNES VRAM word, the length in words, the shadow's offset from MenuSlotRam, and what changed since it was sent
NREG_MAX        = 8
nRegSnes        = MenuStage + $80   ; 8 words
nRegLen         = MenuStage + $90   ; 8 words
nRegOff         = MenuStage + $A0   ; 8 words
nSlotLo         = MenuStage + $B0   ; 8 words: the first word changed ($FFFF clean)
nSlotHi         = MenuStage + $C0   ; 8 words: the last word changed
mvCurReg        = MenuStage + $D0   ; byte  the region the tile cursor is in
nGlyphPlaces    = MenuStage + $E0   ; 5 words: the glyph objects' tile places of the loaded set (the build's, per screen: SNES region words in a menu set, the sprite cells' places in the others)
mvSprOn         = MenuVars + $A0    ; byte  1: the tile cursor is on a SPRITE pattern place (no text-tile region holds it, a sprite frame names the cell): writes go to the sprite cells
mvSprAt         = MenuVars + $A1    ; word  that place's original VRAM word address, stepped on a word a write
mvFree          = MenuVars + $A8    ; $A8-$FF free for the files of this subsystem (their own names)
mvU             = MenuVars + $D0    ; 16 bytes scratch (mvT is 4 bytes)

; The text/glyph regions, the scenes' own tile memory the original writes while it runs (name rows, glyphs): the SNES word address is
; where the scene's package put the same tiles. A region is written in the shadow (MenuSlotRam) and sent by MenuFrame.

.macro MENU_STUB name
name:
    phb
    pha
    lda #MENU_BANK
    pha
    plb
    pla
    jsr .ident(.concat(.string(name), "_"))
    plb
    rts
.endmacro
.endif
