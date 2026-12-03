; menu_ / hud_: the names and BW-RAM places of the picture, text and HUD subsystem (notes: snes/engine/menu_NOTES.txt, snes/engine/hud_NOTES.txt).
; Included by every menu_*.s and hud_*.s file. Plain `NAME = value` lines.
.ifndef MENU_DEFS_INC
MENU_DEFS_INC = 1
.include "engine.inc"

; ---- the scene picture layer (outside stage play): BG1 shows a 128 x 32 map of the original's own entries -------------------------------------
; The shadow MenuMap is the game's tile map as the game writes it (a word per cell, tile number in bits 0-11, palette in bits 12-15), row by
; row, 128 cells a row, 32 rows: 8 KB = all of ENG_HUD. The blank's picture is made from it by MenuFrame: each cell is converted (the
; scene's tile table MenuLut, the palette map MenuPalMap) into the SNES's 64 x 32 ring (cell column c shows in ring column c and 63), sent
; through the VRAM queues. Nothing in it is a PC Engine VRAM address: a cell is (row, column) of the scene's own map.
MenuMap         = ENG_HUD           ; 8192 bytes, cell (row, col) at MenuMap + (row * 128 + col) * 2

; Bank $40 (offsets below; DB = MENU_BANK in the routines) beyond the game's state window and the MSU block ($40:2000-$40:6FFF: listed under NEEDS in menu_NOTES.txt)
MENU_BANK       = $40               ; the data bank of this subsystem's routines while they run (each entry sets it, each exit restores it)
MENU_RAM        = $2000
MenuSlotRam     = MENU_RAM          ; 5 text-tile slots of $800 bytes: 1024 words = 64 tiles each, the tile data as the scene's text draws it
MENU_SLOT_SIZE  = $0800
MENU_SLOTS      = 5
MenuVars        = $5000           ; 256 bytes (below)
MenuStage       = $5100           ; 3 KB: converted rows and columns waiting for the blank (valid until the next frame's MenuFrame)
MENU_STAGE_SIZE = $0C00
MenuLut         = $5D00           ; 4 KB: the scene's tile table, 2048 words: the original's tile number -> the SNES's tile number
MENU_LUT_SIZE   = $1000
MENU_RAM_END    = $6D00

; MenuVars
mvCur           = MenuVars + $00    ; word  byte offset in MenuMap of the map cursor
mvTile          = MenuVars + $02    ; word  byte offset in MenuSlotRam of the tile cursor, $FFFF none
mvCol0          = MenuVars + $04    ; word  first column shown (scroll X / 8, 0-127), $FFFF = nothing sent yet
mvMapSnes       = MenuVars + $06    ; word  VRAM word address of the BG1 map (64 x 32: two screens of $400 words)
mvScene         = MenuVars + $08    ; byte  the scene set up by MenuSceneInit, $FF none
mvOn            = MenuVars + $09    ; byte  nonzero: MenuFrame sends the map
mvNRegions      = MenuVars + $0A    ; byte  text-tile regions of the scene (at most MENU_SLOTS)
mvT             = MenuVars + $0C    ; 4 bytes scratch
mvPalMap        = MenuVars + $10    ; 16 bytes: the original's background palette 0-15 -> the SNES's palette 0-7
mvDirtyLo       = MenuVars + $20    ; 32 bytes: per row, the first column changed since it was sent ($FF clean)
mvDirtyHi       = MenuVars + $40    ; 32 bytes: per row, the last column changed
mvSlotLo        = MenuVars + $60    ; 5 words: per slot, the first word offset changed ($FFFF clean)
mvSlotHi        = MenuVars + $6A    ; 5 words: per slot, the last word offset changed
mvRegPce        = MenuVars + $74    ; 5 words: the original's VRAM word address of a region (its first word)
mvRegSnes       = MenuVars + $7E    ; 5 words: the SNES's VRAM word address of it
mvRegLen        = MenuVars + $88    ; 5 words: length in words
mvHofs          = MenuVars + $92    ; word  the layer's scroll X the last MenuFrame saw
mvFlush         = MenuVars + $94    ; byte  a flush ran out of budget: the rest waits
mvSceneKind     = MenuVars + $95    ; byte  the SNES profile the scene set (ENG_PROFILE_*)
mvSprOn         = MenuVars + $A0    ; byte  1: the tile cursor is on a SPRITE pattern place (no text-tile region holds it, a sprite frame names the cell): writes go to the sprite cells
mvSprAt         = MenuVars + $A1    ; word  that place's original VRAM word address, stepped on a word a write
mvFree          = MenuVars + $A8    ; $A8-$FF free for the files of this subsystem (their own names)
mvU             = MenuVars + $D0    ; 16 bytes scratch of MenuSendRow (mvT is 4 bytes; its locals are here, not on mvPalMap)

; The scene package a generated scene file hands MenuSceneInit (tools/snes/engine/menu_scenes.py): in ROM, in the file's own bank
SCENE_REC_MAP   = 0                 ; word  VRAM word address of the BG1 map
SCENE_REC_PAL   = 2                 ; 16 bytes palette map
SCENE_REC_NREG  = 18                ; byte
SCENE_REC_REGS  = 20                ; per region 8 bytes: PCE word, SNES word, length in words, slot (byte), pad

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
