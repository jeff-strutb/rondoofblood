; The sprite subsystem's names (snes/engine/obj_NOTES.txt): its private BW-RAM block (ENG_OBJ, 8 KB of bank $41), the draw list's entry,
; the profile header's fields. Included by obj_*.s. Plain `NAME = value` lines.

.ifndef ENG
.include "engine.inc"
.endif

; ---- what bg_pal reads (obj_NOTES.txt section 0; these three are bg_pal.inc's assumed places) ----
ObjPalSlot      = ENG_OBJ + $0000   ; 16 bytes by original sprite palette: the OBJ palette 0-7 it lives in now, $FF none
ObjPalMembers   = ENG_OBJ + $0010   ; 8 words by OBJ palette: bit mask (bit P) of the original palettes in it
ObjPalUsed      = ENG_OBJ + $0020   ; 16 words by original palette: the colour indices the frame's cells use with it
ObjPalOver      = ENG_OBJ + $1740   ; byte: frames that needed more than 8 groups (saturating)
ObjPalPending   = ENG_OBJ + $1742   ; word: OBJ palettes whose send PalDirty refused (bit n), retried next frame
ObjPalHeld      = ENG_OBJ + $1700   ; 8 words: the colour indices each OBJ palette holds this frame (union of its members' used indices)
ObjPalOld       = ENG_OBJ + $1710   ; 16 bytes: the assignment of the frame before
OV_TMP0         = ENG_OBJ + $1744   ; words of scratch for obj_cells.s
OV_TMP1         = ENG_OBJ + $1746
OP_BASE         = ENG_OBJ + $1720   ; words of the palette assignment's scratch
OP_K            = OP_BASE + $00
OP_P            = OP_BASE + $02
OP_M            = OP_BASE + $04
OP_B            = OP_BASE + $06
OP_C            = OP_BASE + $08
OP_BITS         = OP_BASE + $0A
OP_T            = OP_BASE + $0C
OP_N            = OP_BASE + $0E
OP_BEST         = OP_BASE + $10
OP_BESTN        = OP_BASE + $12
OP_CHG          = OP_BASE + $14
OP_I            = OP_BASE + $16
OP_T2           = OP_BASE + $18
OP_CF           = OP_BASE + $1A
OP_LIM          = OP_BASE + $1C     ; word: the OBJ palettes obj_ may give out this frame, 0 .. OP_LIM - 1 (8; MODE3: 8 - the room's BgrObjRes, MODE3_NOTES.txt section 3)

; ---- the sprite pass's variables ----
OV_STAMP        = ENG_OBJ + $0040   ; byte  the frame's stamp (never 0)
OV_PROF         = ENG_OBJ + $0041   ; byte  the profile in use ($FF none)
OV_NDRAW        = ENG_OBJ + $0042   ; word  entries in the draw list
OV_OAMPREV      = ENG_OBJ + $0044   ; word  OBJ entries the OAM shadow showed one frame back
OV_RINGPOS      = ENG_OBJ + $0046   ; word  the cell ring's next slot
OV_RINGN        = ENG_OBJ + $0048   ; word  slots of the ring (64 or 128)
OV_NPIN         = ENG_OBJ + $004A   ; word  pinned cells (local ids 1..NPIN)
OV_TABLES       = ENG_OBJ + $004C   ; byte  OBJ tables in VRAM in use (2 or 4)
OV_PAIRH        = ENG_OBJ + $004D   ; byte  the pinned table drawn from this frame (1-3), 0 when none
OV_BASEW        = ENG_OBJ + $004E   ; word  VRAM word address of OBJ table 0
OV_NIDS         = ENG_OBJ + $0050   ; word  local ids of the profile
OV_MODE         = ENG_OBJ + $0052   ; byte  0 the game's lists (WriteObjectSprites), 1 slots in order (the old card's DrawSprites)
OV_NLOADQ       = ENG_OBJ + $0053   ; byte  cells queued for loading this frame
OV_MAXR         = ENG_OBJ + $0054   ; byte  the most tile weight any 8-line row holds
OV_NLISTS       = ENG_OBJ + $0055   ; byte  lists of the profile
OV_MAGIC        = ENG_OBJ + $0056   ; word  $B15A once ObjSelectProfile has run (BW-RAM is not cleared at power on)
OBJ_MAGIC       = $B15A
OV_PHPTR        = ENG_OBJ + $0058   ; 3 bytes: the profile header's far address
OV_PININ        = ENG_OBJ + $005C   ; 3 bytes: the profile's pin table (PH_PININFO)
OV_CELLSP       = ENG_OBJ + $0060   ; 3 bytes: local id - 1 -> global id words (PH_CELLS)
OV_LISTSP       = ENG_OBJ + $0064   ; 3 bytes: PH_LISTS
OV_PINLOAD      = ENG_OBJ + $0068   ; 3 bytes: PH_PINLOAD
OV_SETS         = ENG_OBJ + $0070   ; 9 x 3 bytes: the sprite sets' far addresses (0 absent)
OV_ROWS         = ENG_OBJ + $0090   ; 32 bytes: tile weight by 8-line row
OV_LOADQ        = ENG_OBJ + $00B0   ; 24 entries of 4 bytes: slot word, id word
OV_LOADQ_MAX    = 24
OD_DIR          = ENG_OBJ + $0200   ; 512 words: pattern cell -> local cell id (0 blank)
OD_SLOT         = ENG_OBJ + $0600   ; 2048 bytes: local id -> ring slot ($FF not in VRAM)
OD_OWNER        = ENG_OBJ + $0E00   ; 128 words: ring slot -> local id (0 free)
OD_STAMP        = ENG_OBJ + $0F00   ; 128 bytes: ring slot -> the frame stamp that last needed it
OD_DRAW         = ENG_OBJ + $0F80   ; the draw list: OD_MAX entries of 8 bytes
OD_MAX          = 144
OD_LINES        = ENG_OBJ + $1400   ; 224 words: the exact line count (tiles biased, OBJ count biased), made only for crowded frames
OD_DIFF         = ENG_OBJ + $1B40   ; 225 words ($1B40-$1D01, past SPR_VARS): the line rule's first test, by line the change of the packed count (tiles | OBJ << 8) there
OV_AGEN         = ENG_OBJ + $1D04   ; word: the residency generation: moved on whenever a cell may leave video memory or a pattern cell may name another id (eviction,
                                    ;   a refused load, a profile, a list, a directory rebind), so a load-ahead memo taken under an older value is void
OV_ASTATE       = ENG_OBJ + $1D06   ; word: 1 when this frame's load-ahead found every near object unchanged and stamped nothing (ObjAheadStamp stamps before an allocation)
OV_AKEY         = ENG_OBJ + $1D10   ; 88 words ($1D10-$1DBF): by object slot, the frame | sprite set << 8 whose two frames' cells were all resident (0 none)
OV_AKG          = ENG_OBJ + $1DC0   ; 88 words ($1DC0-$1E6F): by object slot, OV_AGEN when that was so
OD_SMASK        = ENG_OBJ + $1E70   ; 128 words ($1E70-$1F6F): by ring slot, the colour mask of the ROM cell it holds (written when its load is queued, ObjQueueLoads; ObjResidentLoad)

; a draw list entry
DE_OX           = 0                 ; word  the cell's X on the picture (-15..255)
DE_OY           = 2                 ; word  the cell's Y (-15..223)
DE_ID           = 4                 ; word  local cell id (0 = left out)
DE_FL           = 6                 ; byte  OAM attribute bits 7-4: vertical flip, horizontal flip, priority (bits 5-4: 1 behind, 2 in front)
DE_PAL          = 7                 ; byte  the original's sprite palette 0-15
DE_SIZE         = 8

; the profile header (snes/engine/obj_prof.s, made by tools/snes/engine/obj_build.py)
PH_SETS         = 0                 ; 9 far addresses of the sprite sets' data
PH_CELLS        = 27                ; far address: by local id - 1 a word, the global cell id
PH_INIT         = 30                ; far address: (pattern cell word, local id word) pairs, $FFFF
PH_LISTS        = 33                ; far address: by list number a far address of pairs (0 none)
PH_NLISTS       = 36                ; byte
PH_NPIN         = 37                ; byte
PH_TABLES       = 38                ; byte
PH_RING         = 39                ; byte
PH_PININFO      = 40                ; far address: per pinned id a mask (bit t: in OBJ table t + 1) and the slots in tables 1-3
PH_PINLOAD      = 43                ; far address: count, then (VRAM word address, far address, bytes)
PH_NIDS         = 46                ; word
PH_PSETS        = 48                ; far address: by pattern cell 0-511 a word, the bit mask of the profile's sprite sets (bit s) whose frames name the cell (obj2_)
PH_RES          = 51                ; byte: 1 = every cell of the profile is resident (ids 1..NIDS in ring slots id - 1, loaded with the display off), 0 streamed (obj2_)
PH_SIZE         = 52

; the global cell table: 5 bytes by global id: far address of the 128 bytes (64 top tiles, 64 bottom tiles), mask word
GC_SIZE         = 5

; the draw pass's direct page scratch (D = $3000: zTemp00-zTemp12, zProduct0-2, zMultiplierLo/Hi, free while the sprite pass runs)
T_P0            = $00               ; 3 bytes: far pointer into a set / frame (dp indirect long)
T_P1            = $03               ; 3 bytes: second far pointer
T_SLOT          = $06               ; word
T_PX            = $08               ; word
T_PY            = $0A               ; word
T_FACE          = $0C               ; word
T_ATTR          = $0E               ; word
T_FLIP          = $10               ; word
T_PO            = $12               ; word  the part's offset in its frame record
T_PCNT          = $14               ; word  parts left
T_F             = $16               ; word  the part's flags
; the second half of the scratch: BW-RAM words (ENG_OBJ + $1500...), reached with f:
OS_BASE         = $3700             ; the sprite pass's scratch: SA-1 internal RAM, the bottom 70 bytes of the stack area ($3700-$3745; the stack grows down from $37FF and was seen to use under 100 bytes). Absolute addressing (banks $00-$3F and $80-$BF show $3000-$37FF); it was BW-RAM reached with f:
OS_YY           = OS_BASE + $00     ; the part's Y + $40 + dy
OS_XX           = OS_BASE + $02
OS_P            = OS_BASE + $04     ; the first pattern cell
OS_LOW          = OS_BASE + $06     ; the part's attribute low byte
OS_PAL          = OS_BASE + $08
OS_COLS         = OS_BASE + $0A
OS_ROWS         = OS_BASE + $0C
OS_CY           = OS_BASE + $0E
OS_CX           = OS_BASE + $10
OS_OX           = OS_BASE + $12
OS_OY           = OS_BASE + $14
OS_FL           = OS_BASE + $16
OS_PATTR        = OS_BASE + $18
OS_SX           = OS_BASE + $1A
OS_SY           = OS_BASE + $1C
OS_W            = OS_BASE + $1E
OS_X0           = OS_BASE + $20
OS_Y0           = OS_BASE + $22
OS_AHEAD        = OS_BASE + $24     ; word: the load-ahead walk's mode (ObjAheadList): 0 full (touch, allocate, keep the memo), 1 the memo scan, 2 stamp only, 3 the scan's probe of one object
OS_TMP0         = OS_BASE + $26
OS_TMP1         = OS_BASE + $28
OS_TMP2         = OS_BASE + $2A
OS_Y1           = OS_BASE + $2C
OS_G            = OS_BASE + $2E
OS_XE           = OS_BASE + $30     ; word: the end of the object list's place range (the slot skip)
OS_AFAIL        = OS_BASE + $32     ; word: not 0 when a touch of the object's walk found no slot (its memo is not kept)
OS_AG0          = OS_BASE + $34     ; word: OV_AGEN when the object's walk began
OS_AHITS        = OS_BASE + $36     ; word: near objects the memo scan found unchanged
OS_AKEYT        = OS_BASE + $38     ; word: the object's memo key (frame | sprite set << 8)
OS_DXO          = OS_BASE + $3A     ; word: the object's dx byte in a part: 2 facing right, 3 facing left (ObjEmitObject)
OS_FEOR         = OS_BASE + $3C     ; word: 8 facing left (a part's horizontal flip, flags bit 3, turned), else 0
OS_ATM          = OS_BASE + $3E     ; word: the object's attribute rule: $8000 bit 7 (the part's priority, the object's palette), $40 bit 6 (the part's attribute plus the palette), 0 neither
OS_XMIN0        = OS_BASE + $40     ; word: X_MIN of a one-column part (ObjConsts + 2), for the pass (ObjPassConsts)
OS_XMIN1        = OS_BASE + $42     ; word: X_MIN of a two-column part (ObjConsts + 3)
OS_BEHIND       = OS_BASE + $44     ; word: the entry flags' priority for a part behind the playfield (ObjPassConsts)

; Moves the residency generation on (OV_AGEN): every load-ahead memo is void. 16-bit M; A kept.
.macro OBJ_AGEN_BUMP
    pha
    lda f:OV_AGEN
    inc a
    sta f:OV_AGEN
    pla
.endmacro

; long branches (the file's code is longer than a short branch reaches in places); unnamed labels, so the cheap local labels' scope is kept
.macro LBNE target
    beq :+
    brl target
:
.endmacro
.macro LBEQ target
    bne :+
    brl target
:
.endmacro
.macro LBCC target
    bcs :+
    brl target
:
.endmacro
.macro LBCS target
    bcc :+
    brl target
:
.endmacro

; GCELL: A = a global cell id (16-bit A and X) -> T_P1 = the far address of its entry in the global cell table (5 bytes: the far address of the cell's 128 bytes,
; then the colour mask word); the table is in chunks of 4,096 cells (ObjGChunks, 4 bytes each). Clobbers A, X, OS_G.
.macro GCELL
    pha
    and #$0FFF
    sta OS_G
    asl a
    asl a
    clc
    adc OS_G
    sta OS_G
    pla
    xba
    and #$00F0
    lsr a
    lsr a
    tax
    lda f:ObjGChunks,x
    clc
    adc OS_G
    sta <T_P1
    sep #$20
.a8
    lda f:ObjGChunks+2,x
    sta <T_P1+2
    rep #$20
.a16
.endmacro


; ---- obj2_: dynamic cells, the event-driven load-ahead, the resident profiles (snes/engine/obj2_NOTES.txt) ----
OBJDYN          = $431000           ; BW-RAM bank $43 $1000-$3FFF (obj2_NOTES NEEDS 1, OPEN 4): 96 dynamic cells x 128 bytes, in the cell's SNES form (top two tiles, then the bottom two)
OBJDYN_N        = 96                ; the original's scene text keeps six lines of 16 cells live at once (obj2_NOTES.txt OPEN 4)
OBJSCR          = $438540           ; BW-RAM bank $43 $8540-$85BF (ENGINE.md section 2; was $3000, now OBJDYN's): one scratch cell, where ObjVramReadWord has the S-CPU copy a PAGED ROM cell to read a word of it
OBJDYN_ID0      = $07A0             ; the local ids of the dynamic cells: OBJDYN_ID0 + d, $07A0-$07FF (OD_SLOT holds 2,048 ids; a profile's own ids reach 1,115 at most)
OV_PEND         = ENG_OBJ + $1800   ; 64 bytes: a bit for each pattern cell 0-511 a list has rewritten whose cell is not yet in video memory (load-ahead pending)
OV_ALIVE        = ENG_OBJ + $1750   ; word: bit s set when an object of sprite set s has a frame this frame
OV_PSETSP       = ENG_OBJ + $1752   ; 3 bytes: PH_PSETS far address (0 none)
OV_RES          = ENG_OBJ + $1756   ; byte: the profile is resident
OV_NAHEAD       = ENG_OBJ + $1757   ; byte: cells the event load-ahead queued this frame
OV_FULL         = ENG_OBJ + $1758   ; byte: 1 once this frame's ObjCellAlloc has scanned the whole ring and found every slot stamped this frame (cleared by ObjPass)
OV_DYNNEXT      = ENG_OBJ + $175C   ; word: where the search for a free dynamic cell starts
OV_RELCOUNT     = ENG_OBJ + $175E   ; word: scratch of the reload pass
OV_CPSRC        = ENG_OBJ + $1760   ; words: the copy lists' source, destination and count (ObjCopyVram's scratch)
OV_CPDST        = ENG_OBJ + $1762
OV_CPN          = ENG_OBJ + $1764
OV_D0           = ENG_OBJ + $1768   ; 16 words of scratch for obj2_*.s
OV_D1           = ENG_OBJ + $176A
OV_D2           = ENG_OBJ + $176C
OV_D3           = ENG_OBJ + $176E
OV_D4           = ENG_OBJ + $1770
OV_D5           = ENG_OBJ + $1772
OV_D6           = ENG_OBJ + $1774
OV_D7           = ENG_OBJ + $1776
Obj2DynP        = ENG_OBJ + $1900   ; OBJDYN_N words ($1900-$19BF): the pattern cell dynamic cell d is bound to ($FFFF free)
Obj2DynMask     = ENG_OBJ + $19C0   ; OBJDYN_N words ($19C0-$1A7F): the colour indices the dynamic cell's pixels may use (the mask of the cell it was made from)
Obj2DynDirty    = ENG_OBJ + $1A80   ; OBJDYN_N bytes ($1A80-$1ADF): 1 = dynamic cell d's pixels changed since they were last sent to video memory
SPR_VARS        = ENG_OBJ + $1B00   ; 64 bytes ($1B00-$1B3F): snes/native/sprites.s's variables (format_sprites.md 7.1; past it OD_DIFF $1B40-$1D01, the load-ahead memo $1D04-$1E6F, OD_SMASK $1E70-$1F6F; $1F70-$1FFF has no user)
SprNSlots       = SPR_VARS + $26    ; word: the dynamic cells 0 .. SprNSlots-1 are the profile's native slots (SprProfileLoad); Obj2DynBind takes only cells from SprNSlots up
OV_DNEW         = ENG_OBJ + $1778   ; word: 1 = Obj2DynBind makes a zeroed dynamic cell for a blank pattern cell (the pixel writers), 0 = a blank cell has none
OV_SRC          = ENG_OBJ + $177A   ; 3 bytes: the pixel writers' source pointer
