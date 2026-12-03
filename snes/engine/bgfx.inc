; bgfx: the background pattern effects (snes/engine/bgfx_NOTES.txt). Included by bgfx_*.s; any other subsystem may include it.
; BW-RAM bank $43 from $E000 on is bgfx's own (bg_map has $4000-$C8FF of the bank, BackupFile $0000-$0FFF).

RR_DYN          = 33                ; the room record's field: ptr3 of the room's dynamic tiles (bg_load_build.py writes it; 0 none), in the record's last three bytes

; ---- the room's dynamic tiles in ROM (tools/snes/engine/bgfx_data.py dyn_tables, bg_load_build.py): ----
;   +0 word  n variants (at most 64)         +2 four ptr3: the class tables (0 absent)       +14 four bytes: the variants of each class
;   +18, 6 bytes a variant, in the order of their SNES tile numbers: class, m (its index among its class's variants), d (the effect's index of the tile), 0; word SNES tile number
;   a class table: state-major, 32 bytes a (state, m): the tile the effect leaves there, in the variant's palette
DR_N            = 0
DR_TABLES       = 2
DR_COUNTS       = 14
DR_VARIANTS     = 18
DR_SIZE         = 6

BGFX_BANK       = $43
BGFX_VARS       = $43E000           ; 256 bytes of variables (VX_*)
BGFX_CLS        = $43E100           ; 64 bytes: the variant's class 0-3
BGFX_M          = $43E140           ; 64 bytes: m
BGFX_D          = $43E180           ; 64 bytes: d
BGFX_STATE      = $43E1C0           ; 64 bytes: the state the variant's tile is to hold ($FF the room's own start)
BGFX_DIRTY      = $43E200           ; 64 bytes: nonzero = to send
BGFX_TILEL      = $43E240           ; 64 bytes: the variant's SNES tile number, low byte
BGFX_TILEH      = $43E280           ; 64 bytes: high byte
BGFX_END        = $43E2C0

BGFX_MAGIC      = $B6F5
VX_MAGIC        = $00               ; word
VX_SEEN         = $02               ; 3 bytes: the room record (BgrRoomRec) the variables were made for ($FFFFFF none)
VX_SEENV        = $05               ; byte: BgrValid then
VX_N            = $06               ; word: variants (the high byte 0)
VX_TBL          = $08               ; 4 ptr3 (12 bytes): the class tables
VX_NVC          = $14               ; 4 bytes: variants of each class
VX_VRAM         = $18               ; word: VRAM word address of the room's BG1 tiles
VX_PC           = $1A               ; byte: the op's class
VX_PD           = $1B               ; byte: its d ($FF all)
VX_PS           = $1C               ; byte: its state
VX_T0           = $1E               ; words of scratch
VX_T1           = $20
VX_T2           = $22
VX_T3           = $24
VX_T4           = $26
VX_T5           = $28
VX_T6           = $2A
