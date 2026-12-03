; scenepic_: the scene pictures' own names (notes: snes/engine/scenepic_NOTES.txt). Included by scenepic_core.s. Plain `NAME = value` lines.
.ifndef SCENEPIC_DEFS_INC
SCENEPIC_DEFS_INC = 1
.include "menu_defs.inc"

.ifndef ENG_PROFILE_SCENE
ENG_PROFILE_SCENE = 2               ; BG1 tiles $0000-$3FFF (1024 tiles), BG1 map $4000-$4FFF (64 x 64), BG2 map $5000, OBJ $6000-$7FFF (NEEDS: engine.inc names it)
.endif

SCENE_MAP_WORD  = $4000             ; VRAM word address of the BG1 map: four 32 x 32 screens TL TR BL BR
SCENE_BG1SC     = $43               ; ($4000 >> 10) << 2 | 3: base $4000, 64 x 64
SCENE_BG2SC     = $50               ; ($5000 >> 10) << 2: base $5000, 32 x 32 (unused)
SCENE_SMALL     = 192               ; cells a unit may have and be drawn with the screen on (more: the screen goes off and the unit is bulk loaded)
SCENE_REGIONS   = 5                 ; the file menu's text regions (menu_text_NOTES.txt: MenuTileAt keys)

; The scenepic variables: BW-RAM bank $40 $4800-$4FFF (NEEDS: nobody else uses it; MENU_RAM ends its slots at $4800 and MenuVars begin at $5000)
SPV             = $404800
spWorld         = SPV + $00         ; byte  the world now set up, $FF none
spSet           = SPV + $01         ; byte  the set loaded into VRAM, $FF none
spUnits         = SPV + $02         ; 3     the world's table of unit headers (3 bytes a unit, 256 a block)
spSets          = SPV + $05         ; 3     the world's table of set headers
spShadow        = SPV + $08         ; byte  1: the world keeps cells in the menu shadow (MenuFrame sends runtime writes)
spBlocks        = SPV + $09         ; byte  256-unit blocks of the units table (bands of an oversize picture are blocks 1-3)
spUnit          = SPV + $0A         ; 3     the unit header being drawn
spHdr           = SPV + $0D         ; 3     the set header being loaded
spIdx           = SPV + $10         ; word  unit number being looked up
spUSet          = SPV + $12         ; byte  the unit's set
spUFlags        = SPV + $13         ; byte  unit flags: bit 0 the folded title (whole shadow image), bit 1 per-record shadow copy
spUSpr          = SPV + $14         ; byte  the list also writes sprite patterns
spNrec          = SPV + $15         ; word  records of the unit
spCells         = SPV + $17         ; word  cells of the unit
spShP           = SPV + $19         ; 3     the folded title's shadow image
spRec           = SPV + $1C         ; word  offset of the next record in the unit's bank
spRecN          = SPV + $1E         ; word  records left
spMap           = SPV + $20         ; word  SNES map word index of the record
spCnt           = SPV + $22         ; word  cells of the record
spSrc           = SPV + $24         ; word  address (unit bank) of the record's SNES words
spPsrc          = SPV + $26         ; word  address of the record's PC Engine words (0 none)
spShOff         = SPV + $28         ; word  shadow offset of the record
spN             = SPV + $2A         ; word  loop count
spW             = SPV + $2C         ; word  row width
spBulk          = SPV + $2E         ; byte  1: the unit goes through the bulk queue (screen off)
spLen           = SPV + $2F         ; word
spTmp           = SPV + $31         ; 8 bytes scratch
spNlut          = SPV + $39         ; word
spNparts        = SPV + $3B         ; byte
spSFlags        = SPV + $3C         ; byte  set flags: bit 0 text regions, bit 1 palettes by entry (a map blob)
spPal           = SPV + $3D         ; 3     the set's palette table or blob
spLut           = SPV + $40         ; 3
spPartAt        = SPV + $43         ; word  offset of the next part in the set header
spPartN         = SPV + $45         ; byte  parts left
spSaveZ         = SPV + $46         ; 3     zTemp00-02 saved
spRows          = SPV + $4A         ; word  rows of a record being copied to the shadow
spLst           = SPV + $4C         ; byte  the list number ScenePicList was called with
spMagic         = SPV + $49         ; byte  $5A once a world has been set up (BW-RAM is cleared by KernelStart, so a stale $5A cannot be there)
spStaged        = SPV + $4D         ; byte  1: SPS_UNIT holds the unit spUnitMsu (the unit cache; cleared when a world is set up)
spUnitMsu       = SPV + $4E         ; 3     the MSU-1 address (virtual bank, offset) of the unit staged in SPS_UNIT
spDelta         = SPV + $51         ; word  SPS_UNIT's word - the unit's MSU offset: added to every address inside the unit (record sources)
spUsz           = SPV + $53         ; 3     the world's table of unit sizes (a word a unit number)
spUsize         = SPV + $56         ; word  the size of the unit being drawn
spHdrMsu        = SPV + $58         ; 3     the MSU-1 address of the set header being loaded

; The staging areas: scenepic's data (units, set headers, tables, tiles) is in rondo.msu (ENGINE.md section 6); the loader fetches what it needs into BW-RAM with MsuFetch
; (the S-CPU's main loop copies it; about a frame each) and reads it there. Bank $42 $6300-$FFFF is free of the game while a scene runs: the stage's own copies in it (the
; object stream image at $A000) are loaded again at the next stage entry (ScenePicLoadWorld clears BgRoom's valid byte, so bg_load_room.s BgEnsureRoom loads the room).
SPS_UNIT        = $426300           ; 16,640 bytes ($6300-$A3FF): the unit being drawn (scenepic_build.py STAGE_UNIT_MAX)
SPS_SET         = $42A400           ; 64 bytes: the set header
SPS_LUT         = $42A440           ; 4,096 bytes: the set's tile-number table
SPS_PAL         = $42B440           ; 1,024 bytes: the set's palette table or map blob
SPS_UNIT_W      = $6300
SPS_SET_W       = $A400
SPS_LUT_W       = $A440
SPS_PAL_W       = $B440
BgRoomValid     = $422400           ; bg_load.inc BgRoom + BgrValid

MV              = $400000 + MenuVars
MLUT            = $400000 + MenuLut
MSLOT           = $400000 + MenuSlotRam

.endif
