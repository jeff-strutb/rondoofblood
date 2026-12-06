; bg_pal: palettes and colour effects (snes/engine/bg_pal_NOTES.txt says what it is and what it needs). Included by bg_pal_*.s and by any
; subsystem that reads the colours (obj_, hud_, menu_): plain `NAME = value` lines.
;
; Colours exist in SNES form only: every colour value is a BGR555 word, every colour place a CGRAM index. Background colours live in the CGRAM shadow
; (EngCgram, 0-127: the 8 BG palettes), sprite colours in ObjPalWork (the game's 16 sprite palettes of 16, kept as SNES words: obj_ lays them into the 8 OBJ
; palettes). The game's lists name a colour by the number it has in the game's own palette set (a key into the place map of the room, scene or HUD that
; says which CGRAM entries it is: bg_load's palette maps, bg_pal's BgPalMap); the colour data are SNES words made at build time (tools/snes/logic/colourconv.py).

.ifndef ENG
.include "engine.inc"
.endif

; ---- the subsystem's private block: ENG_BG + $3400 to its end (ENG = $410000, ENG_BG = ENG + $8000, 16 KB: bg_load and bg_map keep out of $B400-$BFFF) ----
BGPAL           = ENG_BG + $3400
ObjPalWork      = BGPAL + $0000     ; 256 words: the sprite colours as the game keeps them, SNES BGR555, index = the game's sprite palette P * 16 + entry E (obj_ reads it)
BgPalSnap       = BGPAL + $0200     ; 256 words: scratch, the background colours by the game's entry (a camera region's change of map), $FFFF none
BgPalFlashBg    = BGPAL + $0400     ; 128 words: the flash's saved background colours (CGRAM 0-127; the original's save areas inside each overlay)
BgPalFlashSpr   = BGPAL + $0600     ; 128 words: the flash's saved sprite colours (ObjPalWork 128-255: the game's sprite palettes 8-15)
BgPalVars       = BGPAL + $0700     ; 256 bytes of variables (below)
BgPalMap        = BGPAL + $0800     ; 1 KB: the current background map (below)
BGPAL_MAP_SIZE  = $0400             ; (the block ends at BGPAL + $0C00 = ENG_HUD: all of ENG + $B400-$BFFF is bg_pal's)

; BgPalMap: bytes 0-255 by the original's background entry P * 16 + E: 0 not drawn in the room; 1-$7F its one place (CGRAM colour number: SNES palette * 16 +
; position); $80 + n its several places, listed in record n. Byte 256 the number of records, then from byte 257 a word each, the record's offset from the start
; of BgPalMap; the records from byte 512: a count, then that many CGRAM colour numbers.

BgPalNo         = BgPalVars + $00   ; word  scratch of one routine: the number of the colour being written (a list's colours go on from its first)
BgPalMapOn      = BgPalVars + $03   ; byte  0 the identity map (palette P of 0-7 is SNES palette P, same position); 1 a room's map in BgPalMap;
                                    ;       2 a palette-to-palette table (BgPalPalMap): scenes that are not rooms
BgPalPend       = BgPalVars + $04   ; word  bit n: CGRAM palette n changed and PalDirty refused it (no budget): BgPalFlush asks again
BgPalObjChg     = BgPalVars + $06   ; word  bit P: the original's sprite palette P was written since obj_ last cleared this word
BgPalCtx        = BgPalVars + $08   ; byte  which EffectStep FrameEffectStep runs (BgPalSetVideoOverlay sets it; 0 = the stage's script slots)
BgPalHudN       = BgPalVars + $09   ; byte  entries in BgPalHud: 0 the HUD is not shown (scenes)
BgPalS          = BgPalVars + $0A   ; word  scratch: the colour being written (BGR555)
BgPalN          = BgPalVars + $0C   ; word  scratch: a count
BgPalMask       = BgPalVars + $0E   ; word  scratch: a palette's bit
BgPalPal        = BgPalVars + $10   ; word  scratch: a palette number
BgPalTmp        = BgPalVars + $12   ; word  scratch
BgPalTmp2       = BgPalVars + $14   ; word  scratch
BgPalPalM       = BgPalVars + $16   ; word  scratch: the palette PalMarkPal is marking
BgPalLoop       = BgPalVars + $18   ; word  scratch: a loop's count
BgPalLoop2      = BgPalVars + $1A   ; word  scratch
BgPalMapSrc     = BgPalVars + $1C   ; 3 bytes: the ROM address of the room map BgPalMap was made from (BgrPceToSnes of the room)
; ---- the stage's native colour data (MODE3: snes/native/colours.s, tools/snes/native/colours.py; bg_pal_core.s StageColoursSelect) ----
BgPalStOk       = BgPalVars + $B0   ; byte  1 when BgPalStData was chosen for the stage in BgPalStId / BgPalStCh (BgPalSetVideoOverlay clears it: a new overlay, a new stage)
BgPalStId       = BgPalVars + $B1   ; byte  the zStage the data was chosen for
BgPalStCh       = BgPalVars + $B2   ; byte  the zCharacter it was chosen for
BgPalStOn       = BgPalVars + $B3   ; byte  1 when the stage has colour data (ColStageTab), else the stage's colour effects do nothing
BgPalStData     = BgPalVars + $B4   ; 16 bytes: the ColStageTab record: ptr3 K1Low, K1High, K2High, K4, K5 (one bank), one pad byte
BgPalStUnits    = BgPalVars + $C4   ; 3 bytes: ptr3 of the stage's unit records (ColSSC_Units: 16 bytes a unit, the same layout as BgPalStData)
BgPalStUnitOf   = BgPalVars + $C7   ; 3 bytes: ptr3 of the stage's room-to-unit table (ColSSC_UnitOf: byte steps, byte entries, a unit byte a room load)
BgPalStStep     = BgPalVars + $CA   ; byte  the room's zField82 the unit was chosen for ($FF none)
BgPalStEnt      = BgPalVars + $CB   ; byte  and its zField83
BgPalHud        = ENG + $8000       ; 64 pairs of bytes: (the original's sprite colour number P * 16 + E, the CGRAM colour number 0-127 it is shown at on the HUD's palettes):
                                    ; the core's (palette 7, from hud.json) first, then hud2's (the gauge's palette 4, the item box's 5 and 6: Hud2HudPairs). $41:8000-$807F
BGPAL_HUD_MAX   = 64
BgPalHudCore    = BgPalVars + $AA   ; byte  the core's pairs at the start of BgPalHud (BgPalHudInit); hud2's follow them
BgPalPalMap     = BgPalVars + $60   ; 16 bytes: the original's background palette P -> SNES palette 0-7 (>= 8: not drawn), for BgPalMapOn = 2
BgPalLst        = BgPalVars + $70   ; 32 bytes scratch: one list of a room map being made
BgPalPoolAt     = BgPalVars + $90   ; word  scratch: the next free byte of the records
BgPalRi         = BgPalVars + $92   ; word  scratch
BgPalMenuSeen   = BgPalVars + $94   ; byte  whether a menu scene was showing at the last FrameEffectStep (0/1)
BgPalRegSrc     = BgPalVars + $95   ; 3 bytes: the region table (BgRoom+BgrRegion) of the room BgPalMap was made for ($000000 none)
BgPalTr         = BgPalVars + $98   ; byte  1 while a map change is a camera region's (colours move from the old places to the new)
BgPalK32        = BgPalVars + $9A   ; word  scratch: 32 * the levels a colour effect takes off (the row of the shade table)
BgPalW          = BgPalVars + $9C   ; word  scratch: a colour being passed
BgPalShBg       = BgPalVars + $A0   ; word  ColourShadeBlock: which background place the block's rows take: 0 none fast (every colour through PalPut), 1 the menu's palette table,
                                    ;       2 BgPalPalMap, 3 the identity (set once per block from BgPalMenuOn/BgPalMapOn)
BgPalShSpr      = BgPalVars + $A2   ; word  ColourShadeBlock: 1 when SpritePut's HUD loop does nothing (a menu shows or BgPalHudN is 0), so a sprite row may be done by rows
BgPalShPal      = BgPalVars + $A4   ; word  ColourShadeBlock: the row's CGRAM palette (background) or the OBJ palette slot (sprite)
BgPalShRow      = BgPalVars + $A6   ; word  ColourShadeBlock: the address of the end of the row being done (the block pointer after it)
BgPalShChg      = BgPalVars + $A8   ; word  ColourShadeBlock: 1 when a colour of the sprite row's OBJ palette changed (the palette is then marked)
; ColourShadeBlock's three tables of 32 words, the shade (ShadeTab row zTemp06) of each 5-bit channel value c, already in place in the colour: red = ShadeTab[c], green =
; ShadeTab[c] << 5, blue = ShadeTab[c] << 10. BGPAL + $0500-$05FF lies between BgPalFlashBg ($0400-$04FF) and BgPalFlashSpr ($0600) and holds nothing else.
BgPalShR        = BGPAL + $0500     ; 32 words
BgPalShG        = BGPAL + $0540     ; 32 words
BgPalShB        = BGPAL + $0580     ; 32 words

; ---- menu_'s side (menu_defs.inc: MenuVars = $5000 of bank $40; mvOn = MenuVars + $09, the table at MenuVars + $10): while mvOn is not zero a menu scene shows and
; the original's background palette P (0-15) is the SNES palette of the table's byte P (0-7; 8 and up not drawn: scenes.s copies the set's ScSetPal row there), every entry keeping its position ----
BgPalMenuOn     = $400000 + $5009
BgPalMenuPal    = $400000 + $5010

; ---- the colours the converted code's save/restore of ALL colours (kinds 6 and 7, the file menu and continue screens' fades) work on ----
; 768 bytes of SNES colours of the 1,024 the area has, shared with menu_continue.s (its default is this address, `.ifndef PalSaveArea`; engine.inc names it once):
; the background CGRAM 0-127 (128 words) and ObjPalWork (256 words), the saved copies the fades work on.
.ifndef PalSaveArea
PalSaveArea     = $400000 + $6D00
.endif
PalSaveBg       = PalSaveArea            ; 128 words: EngCgram 0-127 as saved
PalSaveSpr      = PalSaveArea + $0100    ; 256 words: ObjPalWork as saved

; ---- obj_'s side (snes/engine/obj_NOTES.txt section 0): the SNES OBJ palette (0-7) the original's sprite palette P (0-15) has now ($FF none), and the
; colour indices of P (bit i of the word) the frame's drawn cells use ----
.ifndef ObjPalSlot
ObjPalSlot      = ENG_OBJ + $0000   ; 16 bytes
.endif
.ifndef ObjPalUsed
ObjPalUsed      = ENG_OBJ + $0020   ; 16 words
.endif

; ---- FrameEffectStep's contexts (BgPalSetVideoOverlay picks one from the disc sector of the overlay mapped at bank $6C) ----
BGPAL_STEP_STAGE = 0                ; RunScriptSlotsByPause: the stage overlays
BGPAL_STEP_NONE  = 1                ; nothing runs
