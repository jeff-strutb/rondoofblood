; rooms: the native Mode 3 stage room (snes/native_plan/format_rooms.md; data made by tools/snes/native/rooms.py). SA-1 code, game conventions (D = $3000, M = X = 1 on entry).
; No run-time conversion: every value this file moves is SNES-form data the build made (8bpp tiles, SNES map words, a CGRAM image, prepared effect frames) or the
; game's own collision words; it only chooses which prepared piece goes where, and when.
;   RoomFind          the room record of (zStage, zField82, zField83, zCharacter)
;   RoomLoad          tiles, map clear, CGRAM, block table, collision set, effect and region state, for that record (the screen off)
;   RoomMapPut        one SNES map word and its collision word into the map shadow and the terrain table
;   RoomBlockDraw     the original's CopyTileBlockToVram on SNES words: a block of 16 words and 16 collision words
;   RoomRunScript     the original's DrawTileScript on the room's script data
;   RoomFxWater / RoomFxWave / RoomFxRows   the tile effects: the prepared frame of the state, sent on the original's timing (each frame the object calls it)
;   RoomRegionFrame   a room with shared tile slots: the tiles the camera key shows are sent when the key changes

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_load.inc"
.include "bg_map.inc"

.export RoomFind, RoomLoad, RoomMapPut, RoomBlockDraw, RoomRunScript
.export RoomFxWater, RoomFxWave, RoomFxRows, RoomRegionFrame
.export RoomRecPtr

.ifndef TerrainMap
TerrainMap      = $424000       ; the game's collision table: 64 x 64 words in the original's form (snes/game/terrain.s)
.endif
.ifndef TerrainList
TerrainList     = $426000
.endif

; ---- BW-RAM bank $40 free areas ($40:7500-$77FF, ENGINE.md section 2): this file's variables ----
RM_VARS         = $407500       ; 256 bytes
RmRec           = RM_VARS + $00 ; ptr3  the room record (ROM)
RmFx            = RM_VARS + $03 ; ptr3  the effects descriptor, 0 none
RmRegion        = RM_VARS + $06 ; ptr3  the region descriptor, 0 none
RmScripts       = RM_VARS + $09 ; ptr3  the script data
RmKeyX          = RM_VARS + $0C ; word  the camera key the shared slots hold ($FFFF none)
RmKeyY          = RM_VARS + $0E ; word
RmNShared       = RM_VARS + $10 ; word  shared slots
RmKeyBytes      = RM_VARS + $12 ; word  bytes of a key's entry
RmKx0           = RM_VARS + $14 ; word  signed first key
RmKy0           = RM_VARS + $16 ; word
RmNkx           = RM_VARS + $18 ; word
RmNky           = RM_VARS + $1A ; word
RmPool          = RM_VARS + $1C ; ptr3  the pool's chunk table (ROM)
RmRows          = RM_VARS + $1F ; ptr3  the key rows' table (ROM)
RmT0            = RM_VARS + $30 ; words of scratch
RmT1            = RM_VARS + $32
RmT2            = RM_VARS + $34
RmT3            = RM_VARS + $36
RmT4            = RM_VARS + $38
RmT5            = RM_VARS + $3A
RmT6            = RM_VARS + $3C
RmT7            = RM_VARS + $3E
RmCur           = RM_VARS + $40 ; 64 bytes: the tile (0 A, 1 B) each shared slot holds
RmSlots         = RM_VARS + $80 ; 64 words: the VRAM slot number of each shared slot
RM_MAX_SHARED   = 64
RmCgTmp         = $407600       ; 512 bytes: the room's CGRAM image on its way to EngCgram

; the room record (RN_*) is in bg_load.inc (format_rooms.md section 3)
; the region descriptor
RG_KX0          = 0             ; word signed
RG_KY0          = 2             ; word signed
RG_NKX          = 4             ; byte
RG_NKY          = 5             ; byte
RG_NSHARED      = 6             ; word
RG_KEYBYTES     = 8             ; byte
RG_STARTX       = 9             ; word (the start key less KX0)
RG_STARTY       = 11            ; word
RG_SHARED       = 13            ; ptr3  ROM: a word per shared slot, its slot number
RG_POOL         = 16            ; ptr3  ROM: table of ptr3, a chunk of 256 tiles each (tile 2 i = A, 2 i + 1 = B of shared slot i)
RG_ROWS         = 19            ; ptr3  ROM: table of ptr3, a key row each: nkx entries of KEYBYTES, 2 bits a shared slot (0 neither, 1 A, 2 B)

.segment "CODE"
.a8
.i8

.macro REP30
    rep #$30
.a16
.i16
.endmacro
.macro SEP30
    sep #$30
.a8
.i8
.endmacro

; Save / restore zTemp00-05 (the descriptors are read through them).
.macro SAVE6
    lda <zTemp00
    pha
    lda <zTemp01
    pha
    lda <zTemp02
    pha
    lda <zTemp03
    pha
    lda <zTemp04
    pha
    lda <zTemp05
    pha
.endmacro
.macro REST6
    pla
    sta <zTemp05
    pla
    sta <zTemp04
    pla
    sta <zTemp03
    pla
    sta <zTemp02
    pla
    sta <zTemp01
    pla
    sta <zTemp00
.endmacro

Bit16:
    .word $0001, $0002, $0004, $0008, $0010, $0020, $0040, $0080
    .word $0100, $0200, $0400, $0800, $1000, $2000, $4000, $8000

RmZero:
    .res 2048, 0

; ======================================================================================================================================
; RoomFind
; WHAT IT DOES: Finds the room record of the game's (zStage, zField82 step, zField83 entry, zCharacter) in the build's index (RoomStageSlotOf, RoomStageIndex,
; RoIdx_*: a byte steps, a byte entries, then a ptr3 a (step, entry)).
; Entry: none. Exit: A 0 found (RoomRecPtr, RmRec, hold the record), A 1 no such room; X, Y changed.
; ======================================================================================================================================
RoomFind:
.a8
.i8
    SAVE6
    ldx zStage
    lda f:RoomStageSlotOf,x
    cmp #$FF
    bne @slot
    brl @none
@slot:
    asl a
    ora zCharacter              ; 0 or 1
    sta f:RmT0
    asl a
    clc
    adc f:RmT0
    tax
    lda f:RoomStageIndex,x
    sta <zTemp00
    lda f:RoomStageIndex+1,x
    sta <zTemp01
    lda f:RoomStageIndex+2,x
    sta <zTemp02
    ora <zTemp00
    ora <zTemp01
    bne @have
    brl @none
@have:
    ldy #$01
    lda [<zTemp00],y
    sta f:RmT0                  ; entries a step
    lda #$00
    sta f:RmT0+1
    lda zField82
    dey
    cmp [<zTemp00],y
    bcc @step
    brl @none
@step:
    lda zField83
    cmp f:RmT0
    bcc @entry
    brl @none
@entry:
    rep #$30
.a16
.i16
    lda zField83
    and #$00FF
    sta f:RmT2
    lda zField82
    and #$00FF
    tax
    lda f:RmT2
@m:
    cpx #$0000
    beq @m0
    clc
    adc f:RmT0
    dex
    bra @m
@m0:
    sta f:RmT1                  ; the cell: step * entries + entry
    asl a
    clc
    adc f:RmT1
    clc
    adc #$0002
    tay
    sep #$20
.a8
    lda [<zTemp00],y
    sta f:RmRec
    iny
    lda [<zTemp00],y
    sta f:RmRec+1
    iny
    lda [<zTemp00],y
    sta f:RmRec+2
    sep #$10
.i8
    ora f:RmRec
    ora f:RmRec+1
    beq @none
    REST6
    lda #$00
    rts
@none:
    lda #$00                    ; no room: RmRec 0 (vlist_run.s reads a nonzero RoomRecPtr as a room loaded)
    sta f:RmRec
    sta f:RmRec+1
    sta f:RmRec+2
    REST6
    lda #$01
    rts

RoomRecPtr = RmRec

; ======================================================================================================================================
; RoomLoad
; WHAT IT DOES: Puts the room RmRec names where the game reads it, with the screen forced off (the caller waited for the blank): the slots' tiles to VRAM from
; word 0 (BULK records of 256 tiles, from rondo.msu), BG1's 64 x 64 map cleared (tile 0), the CGRAM image into EngCgram (colours 0-127, the eight 128 + 16 p,
; the whole sprite groups the stage's layout takes) and marked, the block table into BGM_BLK, the collision words into BGM_SET, TerrainMap and the map shadow
; cleared; the effect, script and region state set up (the effect tiles' first frames are the tiles' own images: the section's start).
; Entry: RmRec set (RoomFind). Exit: A 0; X, Y changed.
; ======================================================================================================================================
RoomLoad:
.a8
.i8
    SAVE6
    lda f:RmRec
    sta <zTemp00
    lda f:RmRec+1
    sta <zTemp01
    lda f:RmRec+2
    sta <zTemp02
    ; the record's facts
    ldy #RN_FX
    lda [<zTemp00],y
    sta f:RmFx
    iny
    lda [<zTemp00],y
    sta f:RmFx+1
    iny
    lda [<zTemp00],y
    sta f:RmFx+2
    ldy #RN_SCRIPTS
    lda [<zTemp00],y
    sta f:RmScripts
    iny
    lda [<zTemp00],y
    sta f:RmScripts+1
    iny
    lda [<zTemp00],y
    sta f:RmScripts+2
    ldy #RN_REGION
    lda [<zTemp00],y
    sta f:RmRegion
    iny
    lda [<zTemp00],y
    sta f:RmRegion+1
    iny
    lda [<zTemp00],y
    sta f:RmRegion+2
    ldy #RN_OBJRES
    lda [<zTemp00],y
    sta f:BgRoom+BgrObjRes
    ; ---- the tiles: BULK records of at most 256 tiles (16 KB) ----
    ldy #RN_TILES_LEN
    lda [<zTemp00],y
    sta f:RmT0
    iny
    lda [<zTemp00],y
    sta f:RmT0+1                ; bytes still to send
    ldy #RN_TILES
    lda [<zTemp00],y
    sta f:RmT2
    iny
    lda [<zTemp00],y
    sta f:RmT2+1                ; the source word
    iny
    lda [<zTemp00],y
    sta f:RmT3                  ; the source bank
    rep #$20
.a16
    lda #$8000                  ; VMADD: bit 15 = the source is rondo.msu; tile base word 0
    sta f:RmT1
@tiles:
    lda f:RmT0
    beq @tilesdone
    cmp #$4001
    bcc @len
    lda #$4000
@len:
    sta f:RmT4                  ; this record's bytes
    lda #ENG_UNITS_OFF
    sta f:EngBudget
    lda f:RmT1
    sta f:EngVqArg
    lda f:RmT2
    sta f:EngVqArg+2
    sep #$20
.a8
    lda f:RmT3
    sta f:EngVqArg+4
    rep #$20
.a16
    lda f:RmT4
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    ldx #VQ_BULK
    CALL VqAdd
    rep #$20
.a16
    lda f:RmT0
    sec
    sbc f:RmT4
    sta f:RmT0
    lda f:RmT2
    clc
    adc f:RmT4
    sta f:RmT2
    lda f:RmT1
    clc
    adc #$2000                  ; 256 tiles of 32 words
    sta f:RmT1
    bra @tiles
@tilesdone:
    sep #$20
.a8
    ; ---- BG1's map cleared: the map base of the profile ($3000 stage 0, $5000 the others), four records of 2,048 bytes ----
    rep #$20
.a16
    lda #$5000
    ldx zStage
    bne @mapbase
    lda #$3000
@mapbase:
    sta f:RmT1
    lda #$0000
    sta f:RmT0
@clr:
    lda #ENG_UNITS_OFF
    sta f:EngBudget
    lda f:RmT1
    sta f:EngVqArg
    lda #.loword(RmZero)
    sta f:EngVqArg+2
    lda #$0800
    sta f:EngVqArg+5
    sep #$20
.a8
    lda #.bankbyte(RmZero)
    sta f:EngVqArg+4
    sep #$30
    ldx #VQ_BULK
    CALL VqAdd
    rep #$20
.a16
    lda f:RmT1
    clc
    adc #$0400
    sta f:RmT1
    lda f:RmT0
    inc a
    sta f:RmT0
    cmp #$0004
    bcc @clr
    sep #$30
.a8
.i8
    CALL BulkSubmit
    ; ---- the CGRAM image: MSU -> RmCgTmp -> EngCgram ----
    ldy #RN_CGRAM
    lda [<zTemp00],y
    sta f:RmT2
    iny
    lda [<zTemp00],y
    sta f:RmT2+1
    iny
    lda [<zTemp00],y
    sta f:EngMsuArg             ; virtual bank
    lda f:RmT2
    sta f:EngMsuArg+1
    lda f:RmT2+1
    sta f:EngMsuArg+2
    lda #$00
    sta f:EngMsuArg+3
    lda #$76
    sta f:EngMsuArg+4           ; RmCgTmp = $40:7600
    lda #$40
    sta f:EngMsuArg+5
    lda #$00
    sta f:EngMsuArg+6
    lda #$02
    sta f:EngMsuArg+7
    CALL MsuFetch
    rep #$30
.a16
.i16
    ldx #$0000                  ; colours 0-127
@cg0:
    lda f:RmCgTmp,x
    sta f:EngCgram,x
    inx
    inx
    cpx #$0100
    bcc @cg0
    ldy #$0000                  ; the eight entries 128 + 16 p: image word 128 + 16 p
@cg1:
    tya
    asl a
    asl a
    asl a
    asl a
    asl a                       ; p * 32 bytes
    clc
    adc #$0100
    tax
    lda f:RmCgTmp,x
    sta f:EngCgram,x
    iny
    cpy #$0008
    bcc @cg1
    sep #$20
.a8
    lda f:BgRoom+BgrObjRes      ; the whole groups p = 7 down to 8 - groups: 15 colours from entry 129 + 16 p
    and #$0F
    sta f:RmT0
    lda #$00
    sta f:RmT0+1
    rep #$20
.a16
    lda #$0007
    sta f:RmT1                  ; p
@cgg:
    lda f:RmT0
    beq @cgdone
    lda f:RmT1
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #$0102                  ; entry 129 + 16 p
    tax
    ldy #$0000
@cgc:
    lda f:RmCgTmp,x
    sta f:EngCgram,x
    inx
    inx
    iny
    cpy #$000F
    bcc @cgc
    lda f:RmT1
    dec a
    sta f:RmT1
    lda f:RmT0
    dec a
    sta f:RmT0
    bra @cgg
@cgdone:
    sep #$30
.a8
.i8
    rep #$20
.a16
    lda #ENG_UNITS_OFF
    sta f:EngBudget
    sep #$20
.a8
    lda #$00
    sta f:RmT7
@pal:
    lda f:RmT7
    CALL PalDirty
    lda f:RmT7
    inc a
    sta f:RmT7
    cmp #$10
    bcc @pal
    ; ---- the block table (SNES words) into BGM_BLK, the collision words into BGM_SET: 16 KB each from rondo.msu ----
    ldy #RN_BLOCKS
    lda [<zTemp00],y
    sta f:RmT2
    iny
    lda [<zTemp00],y
    sta f:RmT2+1
    iny
    lda [<zTemp00],y
    sta f:EngMsuArg
    lda f:RmT2
    sta f:EngMsuArg+1
    lda f:RmT2+1
    sta f:EngMsuArg+2
    lda #.lobyte(BGM_BLK)
    sta f:EngMsuArg+3
    lda #.hibyte(BGM_BLK)
    sta f:EngMsuArg+4
    lda #.bankbyte(BGM_BLK)
    sta f:EngMsuArg+5
    lda #$00
    sta f:EngMsuArg+6
    lda #$40
    sta f:EngMsuArg+7
    CALL MsuFetch
    ldy #RN_COLL
    lda [<zTemp00],y
    sta f:RmT2
    iny
    lda [<zTemp00],y
    sta f:RmT2+1
    iny
    lda [<zTemp00],y
    sta f:EngMsuArg
    lda f:RmT2
    sta f:EngMsuArg+1
    lda f:RmT2+1
    sta f:EngMsuArg+2
    lda #.lobyte(BGM_SET)
    sta f:EngMsuArg+3
    lda #.hibyte(BGM_SET)
    sta f:EngMsuArg+4
    lda #.bankbyte(BGM_SET)
    sta f:EngMsuArg+5
    lda #$00
    sta f:EngMsuArg+6
    lda #$40
    sta f:EngMsuArg+7
    CALL MsuFetch
    ; ---- the collision table, the list buffer and the map shadow start empty (the game's set-up draws the first screens through RoomBlockDraw) ----
    rep #$30
.a16
.i16
    ldx #$0000
    lda #$0000
@tm:
    sta f:TerrainMap,x
    sta f:BGM_SHADOW,x
    inx
    inx
    cpx #$2000
    bcc @tm
    ldx #$0000
@tl:
    sta f:TerrainList,x
    inx
    inx
    cpx #$0300
    bcc @tl
    ldx #$0000
@dirty:
    sta f:BGM_VARS+V_DIRTY,x
    inx
    inx
    cpx #$0020
    bcc @dirty
    sta f:BGM_VARS+V_ANY
    ; ---- the region state ----
    lda #$FFFF
    sta f:RmKeyX
    sta f:RmKeyY
    sep #$30
.a8
.i8
    lda f:RmRegion
    ora f:RmRegion+1
    ora f:RmRegion+2
    beq @noreg
    brl RoomLoadRegion
@noreg:
    REST6
    lda #$00
    rts

; the region descriptor's facts into RM_VARS, the shared slots' numbers and what each holds at the start key
RoomLoadRegion:
.a8
.i8
    lda f:RmRegion
    sta <zTemp00
    lda f:RmRegion+1
    sta <zTemp01
    lda f:RmRegion+2
    sta <zTemp02
    rep #$30
.a16
.i16
    ldy #RG_KX0
    lda [<zTemp00],y
    sta f:RmKx0
    ldy #RG_KY0
    lda [<zTemp00],y
    sta f:RmKy0
    ldy #RG_NSHARED
    lda [<zTemp00],y
    sta f:RmNShared
    ldy #RG_STARTX
    lda [<zTemp00],y
    sta f:RmT6
    ldy #RG_STARTY
    lda [<zTemp00],y
    sta f:RmT7
    sep #$20
.a8
    ldy #RG_NKX
    lda [<zTemp00],y
    sta f:RmNkx
    lda #$00
    sta f:RmNkx+1
    ldy #RG_NKY
    lda [<zTemp00],y
    sta f:RmNky
    lda #$00
    sta f:RmNky+1
    ldy #RG_KEYBYTES
    lda [<zTemp00],y
    sta f:RmKeyBytes
    lda #$00
    sta f:RmKeyBytes+1
    ldy #RG_POOL
    lda [<zTemp00],y
    sta f:RmPool
    iny
    lda [<zTemp00],y
    sta f:RmPool+1
    iny
    lda [<zTemp00],y
    sta f:RmPool+2
    ldy #RG_ROWS
    lda [<zTemp00],y
    sta f:RmRows
    iny
    lda [<zTemp00],y
    sta f:RmRows+1
    iny
    lda [<zTemp00],y
    sta f:RmRows+2
    ldy #RG_SHARED              ; the shared slots' numbers into RmSlots
    lda [<zTemp00],y
    sta f:RmT0
    iny
    lda [<zTemp00],y
    sta f:RmT0+1
    iny
    lda [<zTemp00],y
    sta f:RmT2
    rep #$30
.a16
.i16
    lda f:RmT0
    sta <zTemp03
    sep #$20
.a8
    lda f:RmT2
    sta <zTemp05
    rep #$30
.a16
.i16
    ldy #$0000
@s:
    tya
    cmp f:RmNShared
    bcs @sd
    tya
    asl a
    tax
    phy
    tay
    lda [<zTemp03],y
    sta f:RmSlots,x
    ply
    iny
    bra @s
@sd:
    ; RmCur from the start key's row: A (0) unless only B is shown there
    lda f:RmRows
    sta <zTemp03
    sep #$20
.a8
    lda f:RmRows+2
    sta <zTemp05
    rep #$30
.a16
.i16
    lda f:RmT7                  ; the row's pointer: RmRows + 3 * startY
    asl a
    clc
    adc f:RmT7
    tay
    lda [<zTemp03],y
    sta <zTemp00
    iny
    iny
    sep #$20
.a8
    lda [<zTemp03],y
    sta <zTemp02
    rep #$20
.a16
    lda f:RmT6                  ; startX * keybytes
    tax
    lda #$0000
@mk:
    cpx #$0000
    beq @mk0
    clc
    adc f:RmKeyBytes
    dex
    bra @mk
@mk0:
    sta f:RmT0                  ; the key's entry in the row
    ldx #$0000
@c:
    txa
    cmp f:RmNShared
    bcs @cd
    txa
    lsr a
    lsr a
    clc
    adc f:RmT0
    tay
    sep #$20
.a8
    lda [<zTemp00],y
    sta f:RmT2
    rep #$20
.a16
    txa
    and #$0003
    asl a
    tay
    lda f:RmT2
    and #$00FF
@sh:
    cpy #$0000
    beq @sh0
    lsr a
    dey
    bra @sh
@sh0:
    and #$0003
    cmp #$0002
    lda #$0000
    bcc @a
    lda #$0001
@a:
    sep #$20
.a8
    sta f:RmCur,x
    rep #$20
.a16
    inx
    bra @c
@cd:
    sep #$30
.a8
.i8
    REST6
    lda #$00
    rts

; ======================================================================================================================================
; Map shadow helpers (the layout of bg_map.inc: BGM_SHADOW 4 screens of 32 x 32 words, TL TR BL BR; BGM_VARS V_DIRTY a block row each, bit = block column)
; ======================================================================================================================================
; A cell number (row * 64 + column, < $1000) -> A the byte offset in BGM_SHADOW. .a16 .i16, X changed.
RmShOff:
.a16
.i16
    tax
    and #$0800
    asl a
    sta f:RmT5
    txa
    and #$0020
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:RmT5
    sta f:RmT5
    txa
    and #$07C0
    clc
    adc f:RmT5
    sta f:RmT5
    txa
    and #$001F
    asl a
    clc
    adc f:RmT5
    rts

; Marks the 4 x 4 block of the cell A dirty. .a16 .i16, X, A changed.
RmDirty:
.a16
.i16
    pha
    xba
    and #$000F
    asl a
    tax
    pla
    lsr a
    lsr a
    and #$000F
    asl a
    tay
    phx
    tyx
    lda f:Bit16,x
    plx
    ora f:BGM_VARS+V_DIRTY,x
    sta f:BGM_VARS+V_DIRTY,x
    lda #$0001
    sta f:BGM_VARS+V_ANY
    rts

; ======================================================================================================================================
; RoomMapPut
; WHAT IT DOES: Writes one cell of the 64 x 64 map: the SNES map word into the shadow (the block marked for the flush), the collision word (the original's
; word) into TerrainMap.
; Entry (16-bit): A the SNES word, X the cell (row * 64 + column), Y the collision word. Exit: X kept; A, Y changed.
; ======================================================================================================================================
; @db caller
RoomMapPut:
.a16
.i16
    sta f:RmT0
    tya
    sta f:RmT1
    txa
    and #$0FFF
    sta f:RmT2
    asl a
    tax
    lda f:RmT1
    sta f:TerrainMap,x
    lda f:RmT2
    jsr RmShOff
    tax
    lda f:RmT0
    sta f:BGM_SHADOW,x
    lda f:RmT2
    jsr RmDirty
    lda f:RmT2
    tax
    rts

; ======================================================================================================================================
; RoomBlockDraw   (the original's CopyTileBlockToVram 6F:A000; asm/rondo/system/vram_update.s)
; WHAT IT DOES: One 4 x 4 block of the map: A the block number, carry its bank bit, at the cell zTemp10-11 (row * 64 + column): the block's 16 SNES words
; (BGM_BLK, 4 rows of 4) into the shadow, its 16 collision words (BGM_SET) into TerrainMap, the block marked; zTemp11 left at the next block row.
; Entry: A block, C bank bit, zTemp10-11 the cell. Exit: A $10, Z 1, C 1, N 0, Y $20; X kept (the original's).
; ======================================================================================================================================
RoomBlockDraw:
.a8
.i8
    phx
    ldx #$00
    bcc @c0
    ldx #$01
@c0:
    sta f:RmT0
    txa
    sta f:RmT0+1
    rep #$30
.a16
.i16
    lda f:RmT0
    and #$01FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:RmT1                  ; the block's byte offset: 32 a block
    lda <zTemp10
    and #$0FFF
    sta f:RmT2                  ; the cell
    lda #$0000
    sta f:RmT3                  ; the row
@rows:
    lda f:RmT3
    xba
    lsr a
    lsr a                       ; row * 64
    clc
    adc f:RmT2
    and #$0FFF
    sta f:RmT4                  ; the row's first cell
    jsr RmShOff
    clc
    adc #.loword(BGM_SHADOW)
    tay
    lda f:RmT3
    asl a
    asl a
    asl a
    clc
    adc f:RmT1
    sta f:RmT6                  ; the row's words in the block (8 bytes)
    clc
    adc #.loword(BGM_BLK)
    tax
    lda #$0007
    phb
    mvn BGM_BLK, BGM_SHADOW
    plb
    lda f:RmT4
    asl a
    clc
    adc #.loword(TerrainMap)
    tay
    lda f:RmT6
    clc
    adc #.loword(BGM_SET)
    tax
    lda #$0007
    phb
    mvn BGM_SET, TerrainMap
    plb
    lda f:RmT3
    inc a
    sta f:RmT3
    cmp #$0004
    bcc @rows
    lda f:RmT2
    jsr RmDirty
    SEP30
    lda <zTemp11
    and #$0F
    inc a
    and #$0F
    sta <zTemp11
    plx
    ldy #$20
    lda #$10
    cmp #$10
    rts

; ======================================================================================================================================
; RoomRunScript   (the original's DrawTileScript 6A:644D: a group, an item)
; WHAT IT DOES: Draws one of the room's tile scripts: the stream the build made (a cell, then ops: $01-$7F n pairs of (SNES word, original word) written at the
; cursor, the cursor stepping on; $80 the next line, $40 cells on from the line's start; $81 + word a new cell; $00 the end).
; Entry: A item, Y group. Exit: A, X, Y changed.
; ======================================================================================================================================
RoomRunScript:
.a8
.i8
    SAVE6
    sta f:RmT0
    tya
    sta f:RmT0+1
    lda f:RmScripts
    sta <zTemp00
    lda f:RmScripts+1
    sta <zTemp01
    lda f:RmScripts+2
    sta <zTemp02
    ora <zTemp00
    ora <zTemp01
    bne @have
    brl @out
@have:
    rep #$30
.a16
.i16
    ldy #$0000
    lda [<zTemp00],y            ; groups
    and #$00FF
    sta f:RmT1
    lda f:RmT0+1
    and #$00FF
    cmp f:RmT1
    bcc @g
    brl @out16
@g:
    asl a
    clc
    adc #$0002
    tay
    lda [<zTemp00],y            ; the group's table (offset in the data)
    sta f:RmT1
    lda f:RmT0
    and #$00FF
    asl a
    clc
    adc f:RmT1
    tay
    lda [<zTemp00],y            ; the item's stream
    tay                         ; Y = its offset in the data (the data is below 64 KB)
    lda [<zTemp00],y            ; the first cell
    and #$0FFF
    sta f:RmT6                  ; the cursor
    sta f:RmT7                  ; the line's start
    iny
    iny
@op:
    sep #$20
.a8
    lda [<zTemp00],y
    iny
    rep #$20
.a16
    and #$00FF
    beq @out16
    cmp #$0080
    bcc @words
    beq @line
    lda [<zTemp00],y            ; $81: a new cell
    and #$0FFF
    sta f:RmT6
    sta f:RmT7
    iny
    iny
    bra @op
@line:
    lda f:RmT7
    clc
    adc #$0040
    and #$0FFF
    sta f:RmT7
    sta f:RmT6
    bra @op
@words:
    sta f:RmT3                  ; the pairs left
@w:
    lda [<zTemp00],y            ; the SNES word
    iny
    iny
    sta f:RmT4
    lda [<zTemp00],y            ; the original word
    iny
    iny
    phy                         ; the script's place
    tay                         ; Y the collision word
    lda f:RmT6                  ; X the cell
    tax
    lda f:RmT4                  ; A the SNES word
    jsr RoomMapPut
    ply
    lda f:RmT6
    inc a
    and #$0FFF
    sta f:RmT6
    lda f:RmT3
    dec a
    sta f:RmT3
    bne @w
    brl @op
@out16:
    SEP30
@out:
    REST6
    rts

; ======================================================================================================================================
; effects
; ======================================================================================================================================
; RoomFxClass: the frame of the class X in the state A (8-bit) of this room, one BG record a run. A, X, Y changed; C set when a record was refused.
; The class descriptor: word runs, word states, runs x (word slot, word tiles, word byte offset in the state's block), states x ptr3 (the block's address).
RoomFxClass:
.a8
.i8
    sta f:RmT0                  ; the state
    txa
    sta f:RmT0+1                ; the class
    SAVE6
    lda f:RmFx
    ora f:RmFx+1
    ora f:RmFx+2
    bne @fx
    brl @none
@fx:
    lda f:RmFx
    sta <zTemp00
    lda f:RmFx+1
    sta <zTemp01
    lda f:RmFx+2
    sta <zTemp02
    lda f:RmT0+1
    asl a
    clc
    adc f:RmT0+1                ; class * 3
    tay
    lda [<zTemp00],y
    sta <zTemp03
    iny
    lda [<zTemp00],y
    sta <zTemp04
    iny
    lda [<zTemp00],y
    sta <zTemp05
    ora <zTemp03
    ora <zTemp04
    bne @cls
    brl @none
@cls:
    ; zTemp03-05 the class descriptor
    rep #$30
.a16
.i16
    ldy #$0000
    lda [<zTemp03],y
    sta f:RmT1                  ; runs
    lda f:RmT1                  ; the state's ptr3 at 4 + 6 * runs + 3 * state
    asl a
    sta f:RmT2
    asl a
    clc
    adc f:RmT2                  ; 6 * runs
    clc
    adc #$0004
    sta f:RmT2
    lda f:RmT0
    and #$00FF
    sta f:RmT3
    asl a
    clc
    adc f:RmT3
    clc
    adc f:RmT2
    tay
    lda [<zTemp03],y
    sta f:RmT4                  ; the state's block: low word
    iny
    iny
    sep #$20
.a8
    lda [<zTemp03],y
    sta f:RmT5                  ; bank
    rep #$20
.a16
    lda #$0000                  ; run counter
    sta f:RmT6
@run:
    lda f:RmT6
    cmp f:RmT1
    bcs @done
    asl a
    sta f:RmT7
    asl a
    clc
    adc f:RmT7                  ; 6 * run
    clc
    adc #$0004
    tay
    lda [<zTemp03],y            ; slot
    asl a
    asl a
    asl a
    asl a
    asl a                       ; VRAM word address of the slot's tile
    sta f:EngVqArg
    iny
    iny
    lda [<zTemp03],y            ; tiles
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a                       ; bytes
    sta f:EngVqArg+5
    iny
    iny
    lda [<zTemp03],y            ; offset in the state's block
    clc
    adc f:RmT4
    sta f:EngVqArg+2
    sep #$20
.a8
    lda f:RmT5
    sta f:EngVqArg+4
    sep #$30
.a8
.i8
    ldx #VQ_BG
    CALL VqAdd
    bcs @refused
    rep #$30
.a16
.i16
    lda f:RmT6
    inc a
    sta f:RmT6
    bra @run
@done:
    sep #$30
.a8
.i8
@none:
    REST6
    clc
    rts
@refused:
    REST6
    sec
    rts

; WHAT IT DOES (CopyEightWordsToVram051B and MergeEightWordsToVram051B, asm/rondo/object/stage02_objects_d.s, one call a frame): the water's 10 moving rows
; in the phase's frame and the 5 merged rows in the frame of phase & 3.
; Entry: A the phase 0-15 (the original's (OBJ_PIECE_NEXT, random) >> 1 & $0F ^ $0F of DrawWaterTiles051B). Exit: C set a record was refused; A, X, Y changed.
RoomFxWater:
.a8
.i8
    pha
    ldx #$00
    jsr RoomFxClass
    pla
    and #$03
    ldx #$01
    jmp RoomFxClass

; WHAT IT DOES (CopyWaveColumns093A, asm/rondo/object/stage05_objects_a.s:613): the wave's 12 tiles in the frame of the argument.
; Entry: A the original's argument ((scroll step and position) + 8 & $1F: bits 0-2 the source list, bits 3-4 the turn). Exit: as RoomFxWater.
RoomFxWave:
.a8
.i8
    and #$1F
    ldx #$02
    jmp RoomFxClass

; WHAT IT DOES (CopyEightVramRows0BFF, asm/rondo/object/stage07_calls_c.s:3408): Stage 07's 6 tiles in the frame of the argument, and the 8 map words at row 63,
; columns 48-55 the second of its runs leaves there (as SNES words, with the original words for the collision table).
; Entry: A the argument & $1F. Exit: as RoomFxWater.
RoomFxRows:
.a8
.i8
    and #$1F
    pha
    ldx #$03
    jsr RoomFxClass
    pla
    sta f:RmT0
    SAVE6
    lda f:RmFx
    sta <zTemp00
    lda f:RmFx+1
    sta <zTemp01
    lda f:RmFx+2
    sta <zTemp02
    ora <zTemp00
    ora <zTemp01
    beq @out
    ldy #$0C                    ; the map words' table: 32 states x (8 SNES words, 8 original words)
    lda [<zTemp00],y
    sta <zTemp03
    iny
    lda [<zTemp00],y
    sta <zTemp04
    iny
    lda [<zTemp00],y
    sta <zTemp05
    ora <zTemp03
    ora <zTemp04
    beq @out
    rep #$30
.a16
.i16
    lda f:RmT0
    and #$001F
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:RmT4                  ; the state's 32 bytes
    lda #$0000
    sta f:RmT3                  ; word 0-7
@w:
    lda f:RmT3
    asl a
    clc
    adc f:RmT4
    tay
    lda [<zTemp03],y            ; the SNES word
    pha
    tya
    clc
    adc #$0010
    tay
    lda [<zTemp03],y            ; the original word
    tay                         ; Y the collision word
    lda f:RmT3
    clc
    adc #$0FF0
    tax                         ; X the cell: row 63, columns 48-55
    pla
    jsr RoomMapPut
    lda f:RmT3
    inc a
    sta f:RmT3
    cmp #$0008
    bcc @w
    SEP30
@out:
    REST6
    clc
    rts


; ======================================================================================================================================
; RoomRegionFrame
; WHAT IT DOES: A room whose tiles do not all fit its profile shares slots between pairs of tiles no camera position shows together. Once a frame, the camera key
; (ScrollX >> 6, ScrollY >> 6 in the level's pixels, less the first key, clamped: the key of room2_region.s) is looked up; when it is not the one the slots were
; sent for, every shared slot whose wanted tile (2 bits in the key's table: 0 neither shown, 1 A, 2 B) is not the one it holds gets that tile (64 bytes of the
; pool) in a BG record. A refused record ends the pass: the key stays unsent and the pass runs again next frame.
; Entry: none (D = $3000). Exit: A, X, Y changed.
; ======================================================================================================================================
RoomRegionFrame:
.a8
.i8
    lda f:RmRegion
    ora f:RmRegion+1
    ora f:RmRegion+2
    bne @go
    rts
@go:
    SAVE6
    rep #$30
.a16
.i16
    lda ScrollXHiScreen
    and #$00FF
    asl a
    asl a
    sta f:RmT0
    lda ScrollX
    and #$00FF
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    ora f:RmT0
    sec
    sbc f:RmKx0
    bpl @xp
    lda #$0000
@xp:
    sta f:RmT0                  ; the key's column
    lda f:RmNkx
    dec a
    cmp f:RmT0
    bcs @xc
    sta f:RmT0
@xc:
    lda ScrollYHiScreen
    and #$00FF
    asl a
    asl a
    sta f:RmT1
    lda ScrollY
    and #$00FF
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    ora f:RmT1
    sec
    sbc f:RmKy0
    bpl @yp
    lda #$0000
@yp:
    sta f:RmT1                  ; the key's row
    lda f:RmNky
    dec a
    cmp f:RmT1
    bcs @yc
    sta f:RmT1
@yc:
    lda f:RmT0
    cmp f:RmKeyX
    bne @change
    lda f:RmT1
    cmp f:RmKeyY
    bne @change
    brl @out
@change:
    lda f:RmRows                ; the key row's pointer: RmRows + 3 * row
    sta <zTemp03
    sep #$20
.a8
    lda f:RmRows+2
    sta <zTemp05
    rep #$20
.a16
    lda f:RmT1
    asl a
    clc
    adc f:RmT1
    tay
    lda [<zTemp03],y
    sta <zTemp00
    iny
    iny
    sep #$20
.a8
    lda [<zTemp03],y
    sta <zTemp02
    rep #$20
.a16
    lda f:RmT0                  ; the key's entry: column * keybytes
    tax
    lda #$0000
@mk:
    cpx #$0000
    beq @mk0
    clc
    adc f:RmKeyBytes
    dex
    bra @mk
@mk0:
    sta f:RmT2
    lda f:RmPool                ; zTemp03-05 the pool's chunk table
    sta <zTemp03
    sep #$20
.a8
    lda f:RmPool+2
    sta <zTemp05
    rep #$20
.a16
    ldx #$0000                  ; the shared slot
@i:
    txa
    cmp f:RmNShared
    bcc @look
    brl @alldone
@look:
    txa
    lsr a
    lsr a
    clc
    adc f:RmT2
    tay
    sep #$20
.a8
    lda [<zTemp00],y
    sta f:RmT3
    rep #$20
.a16
    txa
    and #$0003
    asl a
    tay
    lda f:RmT3
    and #$00FF
@sh:
    cpy #$0000
    beq @sh0
    lsr a
    dey
    bra @sh
@sh0:
    and #$0003
    bne @want
    brl @next                   ; neither tile is shown: leave the slot
@want:
    dec a
    sta f:RmT4                  ; the tile wanted: 0 A, 1 B
    sep #$20
.a8
    lda f:RmCur,x
    rep #$20
.a16
    and #$00FF
    cmp f:RmT4
    bne @swap
    brl @next
@swap:
    txa
    asl a
    clc
    adc f:RmT4
    sta f:RmT5                  ; the pool's tile 2 i + wanted
    xba
    and #$00FF
    sta f:RmT6                  ; its chunk
    asl a
    clc
    adc f:RmT6
    tay
    lda [<zTemp03],y
    sta f:RmT6
    iny
    iny
    sep #$20
.a8
    lda [<zTemp03],y
    sta f:RmT7
    rep #$20
.a16
    lda f:RmT5
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:RmT6
    sta f:EngVqArg+2
    sep #$20
.a8
    lda f:RmT7
    sta f:EngVqArg+4
    rep #$20
.a16
    lda #$0040
    sta f:EngVqArg+5
    txa
    asl a
    phx
    tax
    lda f:RmSlots,x             ; the shared slot's VRAM slot
    plx
    asl a
    asl a
    asl a
    asl a
    asl a                       ; its VRAM word address
    sta f:EngVqArg
    phx
    sep #$30
.a8
.i8
    ldx #VQ_BG
    CALL VqAdd
    rep #$30
.a16
.i16
    plx
    bcs @out
    sep #$20
.a8
    lda f:RmT4
    sta f:RmCur,x
    rep #$20
.a16
@next:
    inx
    brl @i
@alldone:
    lda f:RmT0
    sta f:RmKeyX
    lda f:RmT1
    sta f:RmKeyY
@out:
    SEP30
    REST6
    rts
