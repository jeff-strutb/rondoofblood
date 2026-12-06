; bg_map: the background map on the SNES (snes/engine/bg_map_NOTES.txt). The map is BG1's: 64 x 64 cells held as SNES map words in BGM_SHADOW (4 screens of 32 x 32 in the
; SNES's order), with the dirty bits (a 4 x 4 block each) that say which blocks have to reach VRAM; FrameMapFlush (once a frame, after the lists) sends them through the kernel's
; queues, rows or columns, whichever is the cheaper, inside the blank's budget (a refused record stays dirty for the next blank).
; Every word the game's code puts into the map is a SNES word made at build time: blocks (RoomBlockDraw, snes/native/rooms.s), tile scripts (RoomRunScript), the lists' map
; runs (vlist_run.s MAPN), the objects' own writes (bg_map_site.s); the game's collision table TerrainMap holds the original's words beside them (ruling 2: the game's own form,
; terrain.s and the ReadVramWord* reads take it from there). What this file writes itself is the blank cell (SNES word 0) and the collision word of a blank: clears and fills.
; Converted code calls these as `CALL Name` with the conventions of snes/game/CONVENTIONS.md (D = $3000, M = X = 1). No PC Engine VRAM address is interpreted here: a cursor
; is a cell number of the game's 64 x 64 map (row * 64 + column); the sprite cells the original's health bar, gauge, fades and tally wrote are the sprite subsystem's.

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_load.inc"
.include "bg_map.inc"

.export FrameMapFlush, BgMapDirtyAll
.export CopyTileBlockToVram, CopyBlockToVram0D6C
.export ClearScreenState, ResetGameState
.export ClearBannerArea093A, ClearBannerArea0ECC
.export FillFourColumns161E
.export VramReadByArg161E, VramWriteByArg161E, VdcReadData
.export CopyEightVramRows0BFF
.export ReadVramWord093A, ReadVramNextWord093A, ReadVramWord0394_0BFF, ReadVramWord0418_0BFF, ReadVramWord05BE_0BFF, ReadVramWord05FB
.export ProbeTileRead3CD
.export ClearStageBitRowsFour
.export BossPhasesHurtFallAndTileWritesVdc

.segment "CODE"
.a8
.i8

V = BGM_VARS

; ======================================================================================================================================
; helpers: all .a16 .i16 unless said, called with `jsr` inside this file; A, X, Y are free unless said
; ======================================================================================================================================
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
.macro ENS8
    jsr BgmEns8
.endmacro

Bit16:
    .word $0001, $0002, $0004, $0008, $0010, $0020, $0040, $0080
    .word $0100, $0200, $0400, $0800, $1000, $2000, $4000, $8000

; WHAT IT DOES: First use of bg_map's BW-RAM (the battery RAM comes up with whatever it held): every variable, the made-block bits and the shadow zero.
.a16
.i16
BgmInitAll:
.a16
.i16
; MODE3 (native rooms, snes/native/rooms.s): RoomLoad owns the shadow, the dirty bits and V_ANY (it clears them for its room before any game call reaches bg_map),
; so the first-use init zeroes every other variable and leaves those three alone; the made-block bits are not used (the room's block table is data).
    ldx #0
    lda #0
@v:
    cpx #V_ANY
    beq @keep
    cpx #V_DIRTY
    bcc @zero
    cpx #V_DIRTY+$20
    bcc @keep
@zero:
    sta f:BGM_VARS,x
@keep:
    inx
    inx
    cpx #$0100
    bcc @v
    lda #$A55A
    sta f:V+V_MAGIC
    rts

BgmZeroShadow:
.a16
.i16
    ldx #0
    lda #0
@z:
    sta f:BGM_SHADOW,x
    sta f:BGM_SHADOW+2,x
    sta f:BGM_SHADOW+4,x
    sta f:BGM_SHADOW+6,x
    inx
    inx
    inx
    inx
    inx
    inx
    inx
    inx
    cpx #$2000
    bcc @z
    rts

; WHAT IT DOES: Makes the caches right for the room bg_load has loaded: when its room record names another room than the one the caches were made for,
; the made-block bits, the shadow (bg_load has cleared the VRAM map), the dirty bits and the last translation are cleared.
BgmEnsure:
.a16
.i16
    lda f:V+V_MAGIC
    cmp #$A55A
    beq @magic
    jsr BgmInitAll
@magic:
    rts                         ; MODE3: the room is RoomLoad's (it clears the shadow and the dirty bits for its own room); no cache is keyed by bg_load's record


; WHAT IT DOES: The byte offset in the shadow of the map cell at address A (< $1000: row * 64 + column): its screen of 2 KB, then (row mod 32) * 64 +
; (column mod 32) * 2.
; Entry: A the address. Exit: A the offset. X changed.
BgmShOff:
.a16
.i16
    tax
    and #$0800
    asl a                       ; screen row: 2 screens of 2 KB down
    sta f:V+V_T5
    txa
    and #$0020
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a                       ; screen column: 1 screen of 2 KB... bit 5 -> bit 11
    clc
    adc f:V+V_T5
    sta f:V+V_T5
    txa
    and #$07C0
    clc
    adc f:V+V_T5
    sta f:V+V_T5
    txa
    and #$001F
    asl a
    clc
    adc f:V+V_T5
    rts

; WHAT IT DOES: Marks the 4 x 4 block of the cell at address A dirty.
; Entry: A the address (< $1000). Exit: X, A changed.
BgmDirty:
.a16
.i16
    pha
    xba
    and #$000F
    asl a
    tax                         ; the block row's word
    pla
    lsr a
    lsr a
    and #$000F
    asl a
    tay                         ; block column * 2
    phx
    tyx
    lda f:Bit16,x
    plx
    ora f:V+V_DIRTY,x
    sta f:V+V_DIRTY,x
    lda #1
    sta f:V+V_ANY
    rts

; WHAT IT DOES: A blank cell: the SNES word 0 (the room's slot 0, the blank tile) into the shadow, the block dirty, and the collision word A (the original's word of the
; blank: 0 or PCE_BLANK, the game's own form) into TerrainMap. The only map write this file makes (clears and fills); every other word is a build-time SNES word (RoomMapPut).
; Entry: A the collision word, X the cell (< $1000). Exit: X kept, A, Y changed.
BgmPutAt:
.a16
.i16
    tay                         ; Y the collision word
    lda #$0000                  ; A the SNES word: slot 0
    CALL RoomMapPut             ; X kept
    rts

; WHAT IT DOES: The PC Engine word of the table at address X (0 outside the map).
; Entry: X the address. Exit: A the word; X kept.
BgmGetAt:
.a16
.i16
    cpx #$1000
    bcs @none
    phx
    txa
    asl a
    tax
    lda f:TerrainMap,x
    plx
    rts
@none:
    lda #0
    rts

; WHAT IT DOES: Writes the word A at the write cursor and moves the cursor on one word (as the video chip does after the high byte).
; Entry: A the PC Engine word. Exit: A, X, Y changed.
BgmPutCur:
.a16
.i16
    pha
    lda f:V+V_WR
    tax
    pla
    cpx #$1000
    bcs @skip
    jsr BgmPutAt
@skip:
    lda f:V+V_WR
    inc a
    sta f:V+V_WR
    rts

; WHAT IT DOES: Reads the word at the read cursor and moves the cursor on.
; Exit: A the word; X, Y changed.
BgmGetCur:
.a16
.i16
    lda f:V+V_RD
    tax
    jsr BgmGetAt
    pha
    lda f:V+V_RD
    inc a
    sta f:V+V_RD
    pla
    rts

; WHAT IT DOES: Writes the word A at the write cursor X times (X 0: none).
BgmFillCur:
.a16
.i16
    cpx #0
    beq @done
    sta f:V+V_T2
    txa
    sta f:V+V_T3
@n:
    lda f:V+V_T2
    jsr BgmPutCur
    lda f:V+V_T3
    dec a
    sta f:V+V_T3
    bne @n
@done:
    rts

; WHAT IT DOES: Everything dirty (the map's VRAM was replaced under the shadow).
BgmDirtyAllW:
.a16
.i16
    ldx #0
    lda #$FFFF
@d:
    sta f:V+V_DIRTY,x
    inx
    inx
    cpx #$0020
    bcc @d
    lda #1
    sta f:V+V_ANY
    rts

; Exported for the other bg_ files: every block of the map dirty again.
; Entry: none. Exit: A, X, Y changed.
BgMapDirtyAll:
.a8
.i8
    REP30
    jsr BgmEnsure
    jsr BgmDirtyAllW
    SEP30
    rts

; ======================================================================================================================================
; the flush: the dirty blocks of the shadow into the kernel's queues
; ======================================================================================================================================
.define VA(off) .loword(BGM_VARS)+off

; WHAT IT DOES: One record into queue V_QQ: VMADD V_QV, source V_QB:V_QS, V_QL bytes. DB = $43.
; Exit: C set = refused (over the blank's budget or the queue full): the caller keeps the blocks dirty.
.a16
.i16
BgmQ:
.a16
.i16
    lda VA(V_QV)
    sta f:EngVqArg
    lda VA(V_QS)
    sta f:EngVqArg+2
    sep #$20
.a8
    lda VA(V_QB)
    sta f:EngVqArg+4
    rep #$20
.a16
    lda VA(V_QL)
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    ldx VA(V_QQ)
    CALL VqAdd
    REP30
    rts

; WHAT IT DOES: Sends the dirty blocks of screen X (0 to 3) of the map. The screen's dirty block rows give a mask each (V_MASKS, bit n the block
; column n); with fewer dirty columns than rows the cells go as columns (queue 1, gathered into BGM_STAGE), else as rows (queue 0, straight from the
; shadow; consecutive rows full across go as one record).
; Entry: X the screen, DB = $43. Exit: C clear: sent (its dirty bits cleared); C set: refused.
BgmFlushScreen:
.a16
.i16
    stx VA(V_QSCR)
    txa
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta VA(V_T0)
    clc
    adc VA(V_QBASE)
    sta VA(V_QV0)
    lda VA(V_T0)
    asl a
    clc
    adc #.loword(BGM_SHADOW)
    sta VA(V_QS0)
    lda VA(V_QSCR)
    and #1
    sta VA(V_T4)                ; the screen's column: 0 left, 1 right
    lda VA(V_QSCR)
    lsr a
    asl a
    asl a
    asl a
    asl a
    tax                         ; the screen row's first dirty word * 2... (screen row * 16 bytes)
    ldy #0
    lda #0
    sta VA(V_T0)                ; dirty block rows
    sta VA(V_T1)                ; union of their columns
@mk:
    lda VA(V_DIRTY),x
    pha
    lda VA(V_T4)
    beq @low
    pla
    xba
    bra @sel
@low:
    pla
@sel:
    and #$00FF
    sta VA(V_MASKS),y
    beq @zero
    inc VA(V_T0)
    ora VA(V_T1)
    sta VA(V_T1)
@zero:
    inx
    inx
    iny
    iny
    cpy #16
    bcc @mk
    lda VA(V_T0)
    bne @some
    clc
    rts
@some:
    lda VA(V_T1)                ; the columns: how many
    ldy #0
@pc:
    lsr a
    bcc @nb
    iny
    cmp #0
@nb:
    bne @pc
    cpy VA(V_T0)
    bcs @rows                   ; as many columns as rows or more: rows
    tya                         ; the staging for the columns: 256 bytes a block column at most
    xba
    clc
    adc VA(V_QUSED)
    cmp #BGM_STAGE_SIZE + 1
    bcs @rows
    jmp @cols
; ---- rows ----
@rows:
    ldx #0
@rr:
    cpx #16
    bcc @rr1
    jmp @ok
@rr1:
    lda VA(V_MASKS),x
    bne @rr2
    inx
    inx
    bra @rr
@rr2:
    cmp #$00FF
    bne @part
    jmp @full
@part:
    stx VA(V_T2)                ; r * 2
    sta VA(V_T3)                ; the mask
    ldx #0
@f1:
    lsr a
    bcs @f2
    inx
    bra @f1
@f2:
    stx VA(V_T5)                ; first block column
    lda VA(V_T3)
    xba
    and #$FF00
    ldy #7
@l1:
    asl a
    bcs @l2
    dey
    bra @l1
@l2:
    tya                         ; last block column
    sec
    sbc VA(V_T5)
    inc a
    asl a
    asl a
    asl a                       ; (last - first + 1) blocks of 4 words
    sta VA(V_QL)
    lda VA(V_T2)                ; r * 2: the block row's first cell row, * 32 words = r * 128 = (r*2) * 64
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc VA(V_QV0)
    sta VA(V_T4)
    lda VA(V_T5)
    asl a
    asl a
    clc
    adc VA(V_T4)
    sta VA(V_T4)                ; VMADD of the first of 4 rows
    lda VA(V_T2)
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc VA(V_QS0)
    sta VA(V_T6)
    lda VA(V_T5)
    asl a
    asl a
    asl a
    clc
    adc VA(V_T6)
    sta VA(V_T6)                ; its source
    lda #4
    sta VA(V_T7)
@r4:
    lda VA(V_T4)
    sta VA(V_QV)
    lda VA(V_T6)
    sta VA(V_QS)
    lda #$0043
    sta VA(V_QB)
    lda #0
    sta VA(V_QQ)
    jsr BgmQ
    bcc @r4a
    jmp @refuse
@r4a:
    lda VA(V_T4)
    clc
    adc #32
    sta VA(V_T4)
    lda VA(V_T6)
    clc
    adc #64
    sta VA(V_T6)
    dec VA(V_T7)
    bne @r4
    ldx VA(V_T2)
    inx
    inx
    jmp @rr
@full:
    stx VA(V_T2)
@fl:
    inx
    inx
    cpx #16
    bcs @fe
    lda VA(V_MASKS),x
    cmp #$00FF
    beq @fl
@fe:
    stx VA(V_T3)                ; the end, exclusive (* 2)
    txa
    sec
    sbc VA(V_T2)
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    sta VA(V_QL)                ; 256 bytes a block row
    lda VA(V_T2)
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc VA(V_QV0)
    sta VA(V_QV)
    lda VA(V_T2)
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc VA(V_QS0)
    sta VA(V_QS)
    lda #$0043
    sta VA(V_QB)
    lda #0
    sta VA(V_QQ)
    jsr BgmQ
    bcc @fa
    jmp @refuse
@fa:
    ldx VA(V_T3)
    jmp @rr
; ---- columns ----
@cols:
    ldx #0                      ; block column * 2
@cc:
    cpx #16
    bcc @cc1
    jmp @ok
@cc1:
    lda f:Bit16,x
    and VA(V_T1)
    bne @cc2
    inx
    inx
    bra @cc
@cc2:
    stx VA(V_T2)                ; c * 2
    lda f:Bit16,x
    sta VA(V_T3)
    lda #$FFFF
    sta VA(V_T4)                ; first block row * 2, $FFFF none
    ldy #0
@rs:
    lda VA(V_MASKS),y
    and VA(V_T3)
    beq @rs1
    lda VA(V_T4)
    cmp #$FFFF
    bne @rs2
    sty VA(V_T4)
@rs2:
    sty VA(V_T5)                ; last
@rs1:
    iny
    iny
    cpy #16
    bcc @rs
    lda VA(V_T5)
    sec
    sbc VA(V_T4)
    lsr a
    inc a
    asl a
    asl a                       ; cell rows
    sta VA(V_T6)
    asl a
    sta VA(V_QL)                ; bytes
    lda #4
    sta VA(V_T7)                ; the block column's 4 cell columns (counted down)
@kk:
    lda VA(V_T4)                ; first block row * 2: first cell row * 64 = * 128 bytes of source, * 32 words of VMADD
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc VA(V_QS0)
    sta VA(V_T0)
    lda VA(V_T2)
    asl a
    asl a                       ; c * 8 bytes
    clc
    adc VA(V_T0)
    sta VA(V_T0)
    lda #4
    sec
    sbc VA(V_T7)                ; k = 0..3
    asl a
    clc
    adc VA(V_T0)
    tax                         ; the source of the column's first cell
    lda VA(V_QUSED)
    clc
    adc #.loword(BGM_STAGE)
    tay                         ; the staging place
    sty VA(V_QS)
    lda VA(V_T6)
    sta VA(V_T5)
@g:
    lda a:0,x
    sta a:0,y
    iny
    iny
    txa
    clc
    adc #64
    tax
    dec VA(V_T5)
    bne @g
    lda VA(V_T4)
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc VA(V_QV0)
    sta VA(V_QV)
    lda VA(V_T2)
    asl a
    clc
    adc VA(V_QV)
    sta VA(V_QV)
    lda #4
    sec
    sbc VA(V_T7)
    clc
    adc VA(V_QV)
    sta VA(V_QV)
    lda #$0043
    sta VA(V_QB)
    lda #1
    sta VA(V_QQ)
    jsr BgmQ
    bcc @ka
    jmp @refuse
@ka:
    lda VA(V_QUSED)
    clc
    adc VA(V_QL)
    sta VA(V_QUSED)
    dec VA(V_T7)
    beq @kd
    jmp @kk
@kd:
    ldx VA(V_T2)
    inx
    inx
    jmp @cc
@ok:
    lda VA(V_QSCR)              ; clear this screen's bits
    lsr a
    asl a
    asl a
    asl a
    asl a
    tax
    lda VA(V_T4)                ; (T4 was reused: take the column from the screen number)
    lda VA(V_QSCR)
    and #1
    beq @keepR
    lda #$00FF
    bra @keepw
@keepR:
    lda #$FF00
@keepw:
    sta VA(V_T0)
    ldy #8
@cl:
    lda VA(V_DIRTY),x
    and VA(V_T0)
    sta VA(V_DIRTY),x
    inx
    inx
    dey
    bne @cl
    clc
    rts
@refuse:
    sec
    rts

; WHAT IT DOES: The frame's map flush (ENGINE.md: called by Sa1GameFrame after FrameRunListChannels): every dirty block of the shadow to the
; blank's queues, the first refused record ending it (the rest stays dirty for the next blank).
; Entry/Exit: M = X = 1. A, X, Y changed.
FrameMapFlush:
.a8
.i8
    REP30
    jsr BgmEnsure
    lda f:EngSceneKind
    and #$00FF
    cmp #1
    beq @stage0
    lda #$5000                  ; MODE3_NOTES.txt section 2: GENERAL's BG1 map (bg_load_room.s BgrVramMap; $3000 is BG1 tile memory there)
    bra @base
@stage0:
    lda #$3000                  ; STAGE0's BG1 map in MODE3 ($1000 is BG1 tile memory there)
@base:
    sta f:V+V_QBASE
    cmp f:V+V_BASESEEN
    beq @same
    sta f:V+V_BASESEEN
    jsr BgmDirtyAllW
@same:
    lda f:V+V_ANY
    beq @out
    lda #0
    sta f:V+V_QUSED
    phb
    sep #$20
.a8
    lda #$43
    pha
    plb
    rep #$20
.a16
    ldx #0
@scr:
    phx
    jsr BgmFlushScreen
    plx
    bcs @refused
    inx
    cpx #4
    bcc @scr
@refused:
    ldx #0
    lda #0
@a:
    ora VA(V_DIRTY),x
    inx
    inx
    cpx #$0020
    bcc @a
    sta VA(V_ANY)
    plb
@out:
    SEP30
    rts

; ======================================================================================================================================
; the routines the game calls (M = X = 1 on entry and exit)
; ======================================================================================================================================
.macro INC16DP lo, hi
    inc <lo
    bne :+
    inc <hi
:
.endmacro

; WHAT IT DOES: Makes sure bg_map's BW-RAM has been initialised, keeping A, X, Y and the flags.
BgmEns8:
.a8
.i8
    php
    sep #$30
.a8
.i8
    pha
    phx
    phy
    rep #$30                    ; (X 16-bit on both paths into @ok: BgmInitAll is entered 16-bit)
.a16
.i16
    lda f:V+V_MAGIC
    cmp #$A55A
    beq @ok
    jsr BgmInitAll
@ok:
    sep #$30
.a8
.i8
    ply
    plx
    pla
    plp
    rts

; WHAT IT DOES: The blank cell with the collision word V_T1 at the write cursor, the cursor one on; keeps A, X, Y.
BgmPutRaw:
.a8
.i8
    pha
    phx
    phy
    REP30
    lda f:V+V_T1
    jsr BgmPutCur
    SEP30
    ply
    plx
    pla
    rts

; @original ClearBannerArea093A 6F:... (093B:001; ClearBannerArea0ECC is its copy in stage 9's overlay)
; WHAT IT DOES: Clears $400 map words from $0C00.
; Entry: none. Exit: X kept, Y 0.
ClearBannerArea093A:
ClearBannerArea0ECC:
    ENS8
    phx
    lda #$00
    sta f:V+V_WR
    lda #$0C
    sta f:V+V_WR+1
    REP30
    ldx #$0400
    lda #0
    jsr BgmFillCur
    SEP30
    CALL TallyClearBanner       ; the banner's sprite cells (tally_NOTES.txt NEEDS 1; keeps X, Y)
    plx
    ldy #$00
    rts

; @original VramReadByArg161E 161E:5AE
; WHAT IT DOES: The read cursor at the map cell of the object's start argument and zTemp08: low byte ((5 - arg) & 15) * 4 | zTemp08, high byte 4.
; Entry: X the object. Exit: nothing read.
VramReadByArg161E:
.a8
.i8
    ENS8
    lda #$05
    sec
    sbc f:OBJ_START_ARG,x
    and #$0F
    asl a
    asl a
    ora <zTemp08
    sta f:V+V_RD
    lda #$04
    sta f:V+V_RD+1
    rts

; WHAT IT DOES: As VramReadByArg161E for the write cursor.
VramWriteByArg161E:
.a8
.i8
    ENS8
    lda #$05
    sec
    sbc f:OBJ_START_ARG,x
    and #$0F
    asl a
    asl a
    ora <zTemp08
    sta f:V+V_WR
    lda #$04
    sta f:V+V_WR+1
    rts

; WHAT IT DOES: The map word under the read cursor, the cursor one on. Exit: A its low byte, Y its high byte; X kept.
VdcReadData:
ReadVramNextWord093A:
    ENS8
    phx
    REP30
    jsr BgmGetCur
    sta f:V+V_T1
    SEP30
    plx
    lda f:V+V_T1+1
    tay
    lda f:V+V_T1
    rts

; @original FillFourColumns161E 161E:53C
; WHAT IT DOES: Four rows of four cells of the blank tile word $0110 from the cell the object's start argument gives, rows $40 apart.
; Entry: X the object. Exit: nothing read.
FillFourColumns161E:
.a8
.i8
    ENS8
    lda #$04
    sta <zTemp00
    stz <zTemp08
@row:
    jsr VramWriteByArg161E
    ldy #$04
@cell:
    lda #<PCE_BLANK
    sta f:V+V_T1
    lda #>PCE_BLANK
    sta f:V+V_T1+1
    jsr BgmPutRaw
    dey
    bne @cell
    lda <zTemp08
    clc
    adc #$40
    sta <zTemp08
    dec <zTemp00
    bne @row
    rts

; @original CopyTileBlockToVram 6F:A000
; WHAT IT DOES: One 4 x 4 block of the table: A the block number (carry the block set's second half) at the map address zTemp10-11, the 16 words in 4
; rows of 4, rows $40 apart; zTemp10-11 left at the next block row (a column of blocks is drawn by calling it again).
; HOW: the stage's block set (bg_map_data.py) gives the PC Engine words, the room's translation (bg_load) the SNES words, cached per block.
; Entry: A block, C bank bit, zTemp10-11 the address. Exit: A $10, Z 1, C 1, N 0, Y $20; X kept.
CopyTileBlockToVram:
CopyBlockToVram0D6C:
    JUMP RoomBlockDraw          ; MODE3: the room's block table (SNES words) and its collision words, same entry and exit (snes/native/rooms.s)

; @original CopyEightVramRows0BFF 0BFF:4F8
; WHAT IT DOES: Copies eight runs of 8 words inside the video memory at the pattern area ($2000 up: stage 7's water): pattern data, which the
; room's tile set holds fixed (see NOTES, OPEN); nothing to copy in the map.
CopyEightVramRows0BFF:
.a8
.i8
    JUMP BgfxRows0BFF           ; stage 7's rows are bgfx's (bgfx_NOTES.txt NEEDS 2)

; ======================================================================================================================================
; clears
; ======================================================================================================================================
.a16
.i16
; WHAT IT DOES: The whole table the blank tile ($0110) in both arrays, the cursor at $1000 (past the end, as the video chip's is), all dirty.
BgmClearMap:
.a16
.i16
    jsr BgmEnsure
    lda #0                      ; MODE3: the blank word's SNES form is the room's slot 0 (no translation; see BgmPutAt)
    sta f:V+V_T2
    ldx #0
@l:
    lda #PCE_BLANK
    sta f:TerrainMap,x
    sta f:TerrainMap+2,x
    sta f:TerrainMap+4,x
    sta f:TerrainMap+6,x
    lda f:V+V_T2
    sta f:BGM_SHADOW,x
    sta f:BGM_SHADOW+2,x
    sta f:BGM_SHADOW+4,x
    sta f:BGM_SHADOW+6,x
    txa
    clc
    adc #8
    tax
    cpx #$2000
    bcc @l
    lda #$1000
    sta f:V+V_WR
    jmp BgmDirtyAllW

; WHAT IT DOES: Zeroes the runs of a table (address, length words, ended by 0, 0) of the game's state in internal RAM and the BW-RAM window.
.macro CLEARRUNS label
.local next, done, byte
    REP30
    ldx #0
next:
    lda f:label,x
    beq done
    phx
    tay
    lda f:label+2,x
    tax
    sep #$20
.a8
    lda #0
byte:
    sta a:0,y
    iny
    dex
    bne byte
    rep #$20
.a16
    plx
    inx
    inx
    inx
    inx
    bra next
done:
    SEP30
.endmacro

.a8
.i8
; @original ClearScreenState 69:5BA0
; WHAT IT DOES: Blanks the screen for a new scene: display off at the next blank, no raster effect, the scroll and band tables zero, the whole table
; the blank tile, a delay of 4 frames before the display comes on.
; HOW: zDisplayDelay, zRasterEffect, zVideoMode; the scroll state is the bytes of ScrollXFrac up to ScrollStateClearEnd in the original's layout
; (bg_map_runs.s: the port's addresses of them, from state.map); the table through BgmClearMap (and its VRAM through the flush).
; Entry: none. Exit: A 2, X 0, Y $FF.
ClearScreenState:
.a8
.i8
    ENS8
    CALL WaitVblankDisplayOff
    lda #$04
    sta <zDisplayDelay
    stz <zRasterEffect
    stz <zVideoMode
    CLEARRUNS BgmRunsScroll
    REP30
    jsr BgmClearMap
    SEP30
    CALL ScenePicClear          ; scene profile only (scenepic_NOTES.txt NEEDS 9)
    lda #$02
    ldx #$00
    ldy #$FF
    rts

; @original ResetGameState 69:5B75
; WHAT IT DOES: Starts over from nothing: display off, the first colours black, the level pointer's bytes and all game RAM zero, then a blank screen.
; HOW: the original's two block fills are the runs of bg_map_runs.s (LevelStreamLo to LevelAxis + 1, GameRamStart to GameRamClearEnd: state.map puts
; the original's bytes apart); colours 0 and $100 are CGRAM's backdrop and OBJ colour 0.
; Entry: none. Exit: as ClearScreenState.
ResetGameState:
.a8
.i8
    ENS8
    CALL WaitVblankDisplayOff
    lda #$00
    sta f:EngCgram
    sta f:EngCgram+1
    sta f:EngCgram+$100
    sta f:EngCgram+$101
    lda #$00
    CALL PalDirty
    lda #$08
    CALL PalDirty
    CLEARRUNS BgmRunsLevel
    CLEARRUNS BgmRunsGame
    jmp ClearScreenState

; ======================================================================================================================================
; the halves the converters split off (snes/game/hw/*.txt)
; ======================================================================================================================================
; WHAT IT DOES: The table's word at address A (low) Y (high), the read cursor one past it. Exit: A its low byte, Y its high byte; X kept.
; @original (hardware half of BreakableWallBroken093A and CrumbleColumnByTile093A) ReadVramWord093A
ReadVramWord093A:
.a8
.i8
    ENS8
    sta f:V+V_RD
    tya
    sta f:V+V_RD+1
    jmp VdcReadData

; WHAT IT DOES: The table's word at a fixed address (stage 7's wall-redraw, partner check and secret wall; stage 0C's mark): A low, Y high; X kept.
ReadVramWord0394_0BFF:
.a8
.i8
    ENS8
    lda #$94
    sta f:V+V_RD
    lda #$03
    sta f:V+V_RD+1
    jmp VdcReadData
ReadVramWord0418_0BFF:
.a8
.i8
    ENS8
    lda #$18
    sta f:V+V_RD
    lda #$04
    sta f:V+V_RD+1
    jmp VdcReadData
ReadVramWord05BE_0BFF:
.a8
.i8
    ENS8
    lda #$BE
    sta f:V+V_RD
    lda #$05
    sta f:V+V_RD+1
    jmp VdcReadData
ReadVramWord05FB:
.a8
.i8
    ENS8
    lda #$FB
    sta f:V+V_RD
    lda #$05
    sta f:V+V_RD+1
    jmp VdcReadData

; WHAT IT DOES: The map word at zTemp07:zTemp05: zTemp08 its low byte, zTemp09 its high byte's low three bits, A the latter.
ProbeTileRead3CD:
.a8
.i8
    ENS8
    lda <zTemp05
    sta f:V+V_RD
    lda <zTemp07
    sta f:V+V_RD+1
    jsr VdcReadData
    sta <zTemp08
    tya
    and #$07
    sta <zTemp09
    rts

; WHAT IT DOES: The word 0 at $0F00 plus OBJ_WORK_E of the object X.
BossPhasesHurtFallAndTileWritesVdc:
.a8
.i8
    ENS8
    lda f:OBJ_WORK_E,x
    sta f:V+V_WR
    lda #$0F
    sta f:V+V_WR+1
    lda #$00
    sta f:V+V_T1
    sta f:V+V_T1+1
    jmp BgmPutRaw

; @original ClearStageBitRowsFour 6B:92D9
; WHAT IT DOES: ClearStageBitRows four times, for four stages' entries.
; MODE3: its only callers are Richter's and Maria's death sweep on the player's sprite cells $182-$187 (measure_addresses.md 1.5): the native form is
; snes/native/sprites.s SprDeathRows4 (X = the callers' points left, kept: the point's cell is the build's SprDeathSlot[6 - X]; same exit).
ClearStageBitRowsFour:
.a8
.i8
    JUMP SprDeathRows4
