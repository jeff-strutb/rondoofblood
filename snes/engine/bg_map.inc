; bg_map's names (snes/engine/bg_map_NOTES.txt says what each is). Included by bg_map_*.s; any other subsystem may include it.

; ---- BW-RAM bank $43, bg_map's own (the engine's bank $41 has no room left for it; see NOTES, NEEDS) ----
BGM_BANK_B      = $43               ; the bank number (for MVN)
BGM_BLK         = $434000           ; 16 KB   512 tile blocks as SNES map words (16 words, 32 bytes a block), made on first use per room
BGM_VALID       = $438000           ; 64 B    bit n set: block n of BGM_BLK is made (512 bits)
BGM_SHADOW      = $43A000           ; 8 KB    the BG1 map as the SNES holds it: 4 screens of 32 x 32 words (top-left, top-right, bottom-left, bottom-right)
BGM_SET         = $408000           ; 16 KB    the stage's block set, copied from rondo.msu when the stage's first block is drawn (BgmBlobEnsure); bank $40 $8000-$BFFF
BGM_VARS        = $43C000           ; 256 B   bg_map's variables (V_* offsets below)
BGM_STAGE       = $43C100           ; 2 KB    the column strips the flush gathers (queue sources, valid for one blank)
BGM_STAGE_SIZE  = $0800

; ---- variables (offsets in BGM_VARS) ----
V_MAGIC         = $00               ; word  $A55A once the area is initialised
V_WR            = $02               ; word  the write cursor: a map word address of the original's 64 x 64 table (row * 64 + column); >= $1000 is not the map
V_RD            = $04               ; word  the read cursor
V_SEEN0         = $06               ; word  bg_load's BgrValid | BgrStage << 8 when the caches were last made
V_SEEN1         = $08               ; word  BgrStep | BgrEntry << 8
V_SEEN2         = $0A               ; word  the room record pointer's low word (BgrRoomRec)
V_SEEN3         = $50               ; word  its high word (BgrRoomRec + 1)
V_MEMOKEY       = $0C               ; word  the last PC Engine word translated
V_MEMOVAL       = $0E               ; word  and its SNES word
V_ANY           = $10               ; word  nonzero: something is dirty
V_BASESEEN      = $12               ; word  the map's VRAM base the flush last used
V_T0            = $14               ; word  scratch
V_T1            = $16
V_T2            = $18
V_T3            = $1A
V_T4            = $1C
V_T5            = $1E
V_QV            = $20               ; word  queue argument: VMADD
V_QS            = $22               ; word  source address
V_QL            = $24               ; word  length
V_QB            = $26               ; word  source bank (low byte)
V_QQ            = $28               ; word  queue number
V_BLOBSTAGE     = $2A               ; word  the zStage the block set pointer was made for ($FFFF none)
V_BLOB          = $2C               ; 3 bytes: far pointer of the stage's block set (PC Engine words), 0 none
V_WLO           = $30               ; word  the low byte VdcWriteDataLow holds for the cell VdcWriteDataHigh completes
V_QUSED         = $32               ; word  bytes of BGM_STAGE used this frame
V_QBASE         = $34               ; word  map VRAM base
V_QV0           = $36               ; word  VMADD of the screen being flushed
V_QS0           = $38               ; word  shadow address of the screen being flushed
V_QSCR          = $3A               ; word  screen number
V_T6            = $3C               ; word  scratch
V_T7            = $3E               ; word  scratch
V_MASKS         = $40               ; 8 words: the dirty block columns of the screen's 8 block rows
V_DIRTY         = $60               ; 16 words: a block row each, bit n = block column n (a block is 4 x 4 cells)
V_BT            = $80               ; 16 words: the PC Engine words of the block being drawn
V_S0            = $A0               ; 8 words: bg_map_site.s's scratch
V_S1            = $A2
V_S2            = $A4
V_S3            = $A6
V_S4            = $A8
V_S5            = $AA
V_S6            = $AC
V_S7            = $AE
V_END           = $B0

; ---- PC Engine blank tile word ----
PCE_BLANK       = $0110

; ---- the sites: words the objects' code writes into the map itself (bg_map_site.s; built by tools/snes/native/lists.py, format_lists.md section 6) ----
; Each room's list record ends in a ptr3 to its site image: word length, then the image copied to SITE_IMG (word NT, NT x word offset of the table in the image, 0 none; a
; table is a word count and the words: a "pairs" table (SNES map word, the game's collision word) per word of the original's data, a "pointers" table pair indices).
SITE_IMG        = $41B000           ; 1 KB, the loaded room's image
SITE_KEYV       = $407100           ; 6 bytes: the room record (ptr3) the image was copied for
SITE_BLOCK      = 0                 ; pairs: the two words of BlockDrawTiles0D53 (stage 8)
SITE_COLDN_P    = 1                 ; pointers: per column the pair index of its sequence in SITE_COLDN_D (stage 9, ColumnDown0ECB)
SITE_COLDN_D    = 2                 ; pairs: sequences ended by the pair $FFFF, $FFFF
SITE_COLUP_P    = 3
SITE_COLUP_D    = 4
SITE_COLDNB_P   = 5
SITE_COLDNB_D   = 6
SITE_COLUPB_P   = 7
SITE_COLUPB_D   = 8
SITE_COLTILE    = 9                 ; pairs: DrawColumnWhenReady161E's 20 tiles (stage 0E)
SITE_HIT        = 10                ; pairs: HitCountdown's word (stage 0E)
SITE_SOUND      = 11                ; pairs: the word SoundAndTileWriteAtFrame24Vdc writes (stage 86)
SITE_SWING      = 12                ; pairs: the 32 words of SwingSlotChain07DF's strips (stage 4)
