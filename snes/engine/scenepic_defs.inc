; scenepic_: the scene pictures' own names (notes: snes/engine/scenepic_NOTES.txt). Included by scenepic_core.s. Plain `NAME = value` lines.
.ifndef SCENEPIC_DEFS_INC
SCENEPIC_DEFS_INC = 1
.include "menu_defs.inc"

.ifndef ENG_PROFILE_SCENE
ENG_PROFILE_SCENE = 2               ; BG1 tiles $0000-$3FFF (1024 tiles), BG1 map $4000-$4FFF (64 x 64), BG2 map $5000, OBJ $6000-$7FFF (engine.inc names it)
.endif

SCENE_MAP_WORD  = $4000             ; VRAM word address of the BG1 map: four 32 x 32 screens TL TR BL BR
SCENE_BG1SC     = $43               ; ($4000 >> 10) << 2 | 3: base $4000, 64 x 64
SCENE_BG2SC     = $50               ; ($5000 >> 10) << 2: base $5000, 32 x 32 (unused)

; The scenepic variables: BW-RAM bank $40 $4800-$480F
SPV             = $404800
spWorld         = SPV + $00         ; byte  the world now set up (0 front end, 1-9 story)
spLst           = SPV + $0C         ; byte  the list number ScenePicList was called with
spMagic         = SPV + $09         ; byte  $5A once a world has been set up (BW-RAM is cleared by KernelStart, so a stale $5A cannot be there)

BgRoomValid     = $422400           ; bg_load.inc BgRoom + BgrValid

MV              = $400000 + MenuVars
.endif
