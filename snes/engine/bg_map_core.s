; bg_map: the background map on the SNES (snes/engine/bg_map_NOTES.txt). What the original does to the stage's 64 by 64 background table through the
; video chip's address and data ports (blocks drawn at the scroll's edge, tile scripts, masks, clears, the words the game reads back) is done here on two
; arrays and a queue:
;   TerrainMap   the table's PC Engine words (palette << 12 | tile), the game's own view of it (the terrain read and every ReadVramWord* take it from here);
;   BGM_SHADOW   the same table as BG1's SNES map words (bg_load's translation table turns a PC Engine word into the room's SNES word), 4 screens of
;                32 x 32 words in the SNES's order;
;   the dirty bits (a 4 x 4 block each) say which blocks of the shadow have to reach VRAM; FrameMapFlush (once a frame, after the lists) sends them
;   through the kernel's queues, rows or columns, whichever is the cheaper, inside the blank's budget (a refused record stays dirty for the next blank).
; Converted code calls these as `CALL Name` with the conventions of snes/game/CONVENTIONS.md (D = $3000, M = X = 1). No PC Engine VRAM address other than
; the table's own is interpreted: an address of $1000 or more (the PC Engine's pattern area) is not the map and its writes are dropped, its reads give 0.
; MODE3 (native rooms, snes/native/rooms.s): nothing is translated at run time; blocks are RoomBlockDraw's, the room's block table and collision words are RoomLoad's.
; See bg_map_NOTES.txt, MODE3 section, for the writes that have no native form yet.

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_load.inc"
.include "bg_map.inc"

.export FrameMapFlush, BgMapDirtyAll
.export CopyTileBlockToVram, CopyBlockToVram0D6C
.export SelectVdcRegister
.export SetVramAddresses, SetVramAddressesLong, SetVramWriteAddress12CF
.export AndVramData, AndVramDataLong, AndVramDataAt9350, AndVramDataAt9631, AndVramDataAt942A
.export OrVramData, OrVramDataLong, OrVramDataAt935F, OrVramDataAt9640, OrVramDataAt9439
.export AndVramWithMask088C
.export WriteTile, SetVramFromScript, NextVramLine, RunTileScript, WriteVramList
.export ClearScreenState, ResetGameState, StageClearVramRowsOn
.export ClearBannerArea093A, ClearBannerArea0ECC, ClearVramBlocks12CF
.export BlockDrawTiles0D53, DrawColumnCell0ECB, FillFourColumns161E
.export VramReadByArg161E, VramWriteByArg161E, VdcReadData, VdcWriteDataLow, VdcWriteDataHigh
.export MariaCopyVramWord, CopyEightVramRows0BFF
.export ReadVramWord093A, ReadVramNextWord093A, ReadVramWord0394_0BFF, ReadVramWord0418_0BFF, ReadVramWord05BE_0BFF, ReadVramWord05FB
.export ProbeTileRead3CD, StageRowRead3CD, StageOpeningWriteRow152D, StageClearWords152D, StageClearWords3CD
.export MaskVramRowsRandom, MaskVramRowsRandomLong
.export ClearStageBitRows, ClearStageBitRowsLong, ClearStageBitRows026F, ClearStageBitRows031F, ClearStageBitRowsFour
.export BossPhasesHurtFallAndTileWritesVdc, SoundAndTileWriteAtFrame24Vdc, HitCountdownThenTileRowsDraw161E, SwingSlotChain07DFWriteStrips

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
.if MODE3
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
.else
    ldx #0
    lda #0
@v:
    sta f:BGM_VARS,x
    inx
    inx
    cpx #$0100
    bcc @v
    ldx #0
@b:
    sta f:BGM_VALID,x
    inx
    inx
    cpx #$0040
    bcc @b
    jsr BgmZeroShadow
    lda #$FFFF
    sta f:V+V_MEMOKEY
    sta f:V+V_BLOBSTAGE
    lda #$A55A
    sta f:V+V_MAGIC
    rts
.endif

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
.if MODE3
    rts                         ; MODE3: the room is RoomLoad's (it clears the shadow and the dirty bits for its own room); no cache is keyed by bg_load's record
.else
    lda f:BgRoom+BgrValid
    cmp f:V+V_SEEN0
    bne @changed
    lda f:BgRoom+BgrStep
    cmp f:V+V_SEEN1
    bne @changed
    lda f:BgRoom+BgrRoomRec
    cmp f:V+V_SEEN2
    bne @changed
    lda f:BgRoom+BgrRoomRec+1
    cmp f:V+V_SEEN3
    bne @changed
    rts
@changed:
    lda f:BgRoom+BgrValid
    sta f:V+V_SEEN0
    lda f:BgRoom+BgrStep
    sta f:V+V_SEEN1
    lda f:BgRoom+BgrRoomRec
    sta f:V+V_SEEN2
    lda f:BgRoom+BgrRoomRec+1
    sta f:V+V_SEEN3
    ldx #0
    lda #0
@v:
    sta f:BGM_VALID,x
    inx
    inx
    cpx #$0040
    bcc @v
    ldx #0
@d:
    sta f:V+V_DIRTY,x
    inx
    inx
    cpx #$0020
    bcc @d
    sta f:V+V_ANY
    jsr BgmZeroShadow
    lda #$FFFF
    sta f:V+V_MEMOKEY
    rts
.endif

.if !MODE3
; WHAT IT DOES: The SNES map word of a PC Engine word in the room (bg_load's table BgrXlat, 4 bytes an entry, sorted by the PC Engine word): a binary
; search; a word the table does not hold is blank (0). The last answer is remembered.
; Entry: A the PC Engine word. Exit: A the SNES word. X, Y changed.
BgmXlat:
.a16
.i16
    cmp f:V+V_MEMOKEY
    bne @search
    lda f:V+V_MEMOVAL
    rts
@search:
    sta f:V+V_MEMOKEY
    lda #0
    sta f:V+V_MEMOVAL
    lda f:BgRoom+BgrValid
    and #$00FF
    beq @out                    ; no room loaded: every word is blank
    lda f:BgRoom+BgrPairs
    beq @out
    tax                         ; hi
    phb
    sep #$20
.a8
    lda f:BgRoom+BgrXlat+2
    pha
    plb
    rep #$20
.a16
    lda f:BgRoom+BgrXlat
    pha                         ; the table's address at 3,s once hi is pushed
    phx                         ; hi at 1,s
    ldx #0                      ; lo
@loop:
    txa
    clc
    adc 1,s
    lsr a                       ; mid
    pha
    asl a
    asl a
    tay                         ; its entry's byte offset
    lda (5,s),y
    cmp f:V+V_MEMOKEY
    bcc @lower
    pla
    sta 1,s                     ; hi = mid
    bra @next
@lower:
    pla
    inc a
    tax                         ; lo = mid + 1
@next:
    txa
    cmp 1,s
    bcc @loop
    txa
    cmp f:BgRoom+BgrPairs
    bcs @miss
    asl a
    asl a
    tay
    lda (3,s),y
    cmp f:V+V_MEMOKEY
    bne @miss
    iny
    iny
    lda (3,s),y
    sta f:V+V_MEMOVAL
@miss:
    pla
    pla
    plb
@out:
    lda f:V+V_MEMOVAL
    rts
.endif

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

; WHAT IT DOES: Writes the PC Engine word A at the map address X: the table's word, the room's SNES word in the shadow, the block dirty.
; Entry: A the word, X the address (< $1000). Exit: X kept, A, Y changed.
BgmPutAt:
.a16
.i16
.if MODE3
; MODE3: no word is translated. The game's word goes to TerrainMap in its own form, as the original keeps it. The shadow takes the word's SNES form only where
; the room's data gives one without a table: the zero word and the blank word PCE_BLANK are the room's slot 0 (the blank tile; format_rooms.md, RoomLoad), and
; they go through the native RoomMapPut (shadow, TerrainMap, dirty bit). Any other word has no native form here yet: it reaches TerrainMap only (the callers
; are listed in bg_map_NOTES.txt, MODE3 section), and the shadow cell keeps what the room's blocks and scripts drew.
    sta f:V+V_T1
    txa
    sta f:V+V_T0
    lda f:V+V_T1
    beq @native
    cmp #PCE_BLANK
    beq @native
    lda f:V+V_T0
    asl a
    tax
    lda f:V+V_T1
    sta f:TerrainMap,x
    bra @done
@native:
    lda f:V+V_T0
    tax                         ; X the cell
    lda f:V+V_T1
    tay                         ; Y the collision word (the original's)
    lda #$0000                  ; A the SNES word: slot 0
    CALL RoomMapPut             ; X kept
@done:
    lda f:V+V_T0
    tax
    rts
.else
    sta f:V+V_T1
    txa
    sta f:V+V_T0
    asl a
    tax
    lda f:V+V_T1
    sta f:TerrainMap,x
    jsr BgmXlat
    pha
    lda f:V+V_T0
    jsr BgmShOff
    tax
    pla
    sta f:BGM_SHADOW,x
    lda f:V+V_T0
    jsr BgmDirty
    lda f:V+V_T0
    tax
    rts

.endif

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
.if MODE3
    lda #$5000                  ; MODE3_NOTES.txt section 2: GENERAL's BG1 map (bg_load_room.s BgrVramMap; $3000 is BG1 tile memory there)
.else
    lda #$3000
.endif
    bra @base
@stage0:
.if MODE3
    lda #$3000                  ; STAGE0's BG1 map in MODE3 ($1000 is BG1 tile memory there)
.else
    lda #$1000
.endif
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

; WHAT IT DOES: The word in V_T1 at the write cursor; keeps A, X, Y.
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

; WHAT IT DOES: A tile in the low byte and zTemp04 as the high byte, at the write cursor; keeps A, X, Y.
BgmPutW8:
.a8
.i8
    sta f:V+V_T1
    pha
    lda <zTemp04
    sta f:V+V_T1+1
    pla
    jmp BgmPutRaw

; ---- the video chip's address registers ----
; @original SelectVdcRegister 69:5B66
; WHAT IT DOES: Selects a video chip register: nothing to select here, the map has no registers.
; Entry: A the register. Exit: A, X, Y and the flags kept.
SelectVdcRegister:
.a8
.i8
    rts

; @original SetVramAddresses 6B:937D
; WHAT IT DOES: Both cursors at the map word (X low, Y high), so a word can be read and written back in place.
; Entry: X, Y. Exit: A 2, N 0, Z 0; X, Y kept.
SetVramAddresses:
SetVramAddressesLong:
SetVramWriteAddress12CF:
    ENS8
    txa
    sta f:V+V_WR
    sta f:V+V_RD
    tya
    sta f:V+V_WR+1
    sta f:V+V_RD+1
    lda #$02
    rts

.a16
.i16
; WHAT IT DOES: The word under the read cursor ANDed (ORed) with V_T1, written back at the write cursor, both cursors one on. The new word to V_T2.
BgmAndWord:
.a16
.i16
.if MODE3
    lda f:V+V_WR
    cmp #$1000
    bcc @map
    lda #$0000                  ; AND
    jmp BgmObjWord
@map:
.endif
    lda f:V+V_RD
    tax
    jsr BgmGetAt
    and f:V+V_T1
    sta f:V+V_T2
    lda f:V+V_WR
    tax
    cpx #$1000
    bcs @pattern
    lda f:V+V_T2
    jsr BgmPutAt
    bra BgmAdvance
@pattern:                       ; the AND of a pattern word at $7E00-$7FFF is the boss gauge's flash: hud2_NOTES.txt NEEDS 5
    cpx #$7E00
    bcc BgmAdvance
    cpx #$8000
    bcs BgmAdvance
    txa
    sta f:ENG_HUD + $1630
    lda f:V+V_T1
    sta f:ENG_HUD + $1632
    SEP30
    CALL Hud2BarMaskWord
    REP30
.if MODE3
; MODE3 (MODE3_NOTES.txt section 5.5): a word at $1000 and up is the original's sprite pattern memory (the HUD's health bar and the boss gauge are sprites):
; read at the read cursor and written at the write cursor through obj2's word writers, as the original's VDC data port did; the new word to V_T2.
; Entry: A 0 AND, 1 OR (with V_T1); M = 0, X = 0. Exit: both cursors one on (BgmAdvance); M = 0, X = 0.
BgmObjWord:
.a16
.i16
    pha
    lda f:V+V_RD
    sep #$30
.a8
.i8
    sta f:zBiosCl
    xba
    sta f:zBiosCh
    CALL ObjVramReadWord        ; A the low byte, X the high
    sta f:V+V_T2
    txa
    sta f:V+V_T2+1
    rep #$30
.a16
.i16
    pla
    bne @or
    lda f:V+V_T2
    and f:V+V_T1
    bra @put
@or:
    lda f:V+V_T2
    ora f:V+V_T1
@put:
    sta f:V+V_T2
    lda f:V+V_WR
    sep #$30
.a8
.i8
    sta f:zBiosCl
    xba
    sta f:zBiosCh
    lda f:V+V_T2+1
    tax
    lda f:V+V_T2
    CALL ObjVramWriteWord
    rep #$30
.a16
.i16
    jmp BgmAdvance
.endif
BgmAdvance:
    lda f:V+V_WR
    inc a
    sta f:V+V_WR
    lda f:V+V_RD
    inc a
    sta f:V+V_RD
    rts
BgmOrWord:
.a16
.i16
.if MODE3
    lda f:V+V_WR
    cmp #$1000
    bcc @map
    lda #$0001                  ; OR
    jmp BgmObjWord
@map:
.endif
    lda f:V+V_RD
    tax
    jsr BgmGetAt
    ora f:V+V_T1
BgmAndOrTail:
    sta f:V+V_T2
    lda f:V+V_WR
    tax
    cpx #$1000
    bcs @skip
    lda f:V+V_T2
    jsr BgmPutAt
@skip:
    lda f:V+V_WR
    inc a
    sta f:V+V_WR
    lda f:V+V_RD
    inc a
    sta f:V+V_RD
    rts
.a8
.i8

; @original AndVramData 6B:9392
; WHAT IT DOES: Clears bits of the map word under the cursors: X the low byte's mask, Y the high byte's.
; Entry: X, Y the masks. Exit: A the new high byte, N and Z from it; X, Y kept.
AndVramData:
AndVramDataLong:
AndVramDataAt9350:
AndVramDataAt9631:
AndVramDataAt942A:
    ENS8
    txa
    sta f:V+V_T1
    tya
    sta f:V+V_T1+1
    phx
    phy
    REP30
    jsr BgmAndWord
    SEP30
    ply
    plx
    lda f:V+V_T2+1
    rts

; @original OrVramData 6B:93A1
; WHAT IT DOES: Sets bits of the map word under the cursors: X the low byte's mask, Y the high byte's.
; Entry: X, Y the masks. Exit: A the new high byte, N and Z from it; X, Y kept.
OrVramData:
OrVramDataLong:
OrVramDataAt935F:
OrVramDataAt9640:
OrVramDataAt9439:
    ENS8
    txa
    sta f:V+V_T1
    tya
    sta f:V+V_T1+1
    phx
    phy
    REP30
    jsr BgmOrWord
    SEP30
    ply
    plx
    lda f:V+V_T2+1
    rts

; @original AndVramWithMask088C 088C:4DB
; WHAT IT DOES: ANDs the map word at zBiosCl-Ch with StageMaskBuffer's byte X on both halves, in place.
; Entry: X the mask's index. Exit: A the new high byte; X, Y kept.
AndVramWithMask088C:
.a8
.i8
    ENS8
    lda f:StageMaskBuffer,x
    sta f:V+V_T1
    sta f:V+V_T1+1
    lda <zBiosCl
    sta f:V+V_WR
    sta f:V+V_RD
    lda <zBiosCh
    sta f:V+V_WR+1
    sta f:V+V_RD+1
    phx
    phy
    REP30
    jsr BgmAndWord
    SEP30
    ply
    plx
    lda f:V+V_T2+1
    rts

; @original WriteTile 6A:6513
; WHAT IT DOES: One map word at the write cursor: A the tile (low byte), zTemp04 the attribute (high byte).
; Entry: A tile. Exit: A kept, N and Z from it; X, Y, C, V kept.
WriteTile:
.a8
.i8
    ENS8
    php
    pha
    phx
    phy
    sta f:V+V_T1
    lda <zTemp04
    sta f:V+V_T1+1
    REP30
    lda f:V+V_T1
    jsr BgmPutCur
    SEP30
    ply
    plx
    pla
    plp
    ora #$00
    rts

; @original NextVramLine 6A:6538
; WHAT IT DOES: Drawing moves to the start of the next line: zTemp00-01 + $40 becomes the line start and the write cursor.
; Entry: zTemp00-01 the line start. Exit: A 2, N 0, Z 0, C and V from the high byte's add; X, Y kept.
NextVramLine:
.a8
.i8
    ENS8
    lda <zTemp00
    clc
    adc #$40
    sta <zTemp00
    sta f:V+V_WR
    lda #$00
    adc <zTemp01
    sta <zTemp01
    sta f:V+V_WR+1
    lda #$02
    rts

; @original SetVramFromScript 6A:651E
; WHAT IT DOES: The write cursor and the line start (zTemp00-01) from the script's next two bytes (zTemp02-03 the pointer, moved on past them).
; HOW: the script is in the overlay's bank (OverlayTileScriptsBank), which the original's mapping reached.
; Entry: zTemp02-03 the script. Exit: A 2, N 0, Z 0; X, Y, C, V kept.
SetVramFromScript:
.a8
.i8
    ENS8
    php
    phb
    lda f:OverlayTileScriptsBank
    pha
    plb
    jsr BgmScriptAddress
    plb
    plp
    lda #$02
    rts

BgmScriptAddress:
.a8
.i8
    lda (<zTemp02)
    sta <zTemp00
    sta f:V+V_WR
    INC16DP zTemp02, zTemp03
    lda (<zTemp02)
    sta <zTemp01
    sta f:V+V_WR+1
    INC16DP zTemp02, zTemp03
    rts

; @original RunTileScript 6A:6476
; WHAT IT DOES: Runs a tile script until op $FF: $00 a literal word; $01-$1F a tile repeated; $20-$3F ascending; $40-$7F alternating (up first, or
; down); $80-$BF literal tiles; $C0-$CF the palette (the attribute's high nibble); $D0-$DF the attribute's low nibble; $E0 a jump; $F0 the next line;
; $FE a new address; each tile a word with zTemp04 as its high byte, written at the cursor.
; HOW: the original's loop with its zero-page use (zTemp00-01 the line, zTemp02-03 the script, zTemp04 the attribute), the writes into the map.
; Entry: zTemp02-03 the script (in OverlayTileScriptsBank), zTemp04 the attribute. Exit: A $FF, N 0, Z 1, C 1; X kept, Y as the last op left it.
RunTileScript:
.a8
.i8
    ENS8
    phb
    lda f:OverlayTileScriptsBank
    pha
    plb
@loop:
    lda (<zTemp02)
    INC16DP zTemp02, zTemp03
    cmp #$FF
    bne @n1
    jmp @done
@n1:
    cmp #$FE
    bne @n2
    jsr BgmScriptAddress
    jmp @loop
@n2:
    cmp #$F0
    bne @n3
    lda <zTemp00
    clc
    adc #$40
    sta <zTemp00
    sta f:V+V_WR
    lda #$00
    adc <zTemp01
    sta <zTemp01
    sta f:V+V_WR+1
    jmp @loop
@n3:
    cmp #$E0
    bne @n4
    lda (<zTemp02)
    tay
    INC16DP zTemp02, zTemp03
    lda (<zTemp02)
    sty <zTemp02
    sta <zTemp03
    jmp @loop
@n4:
    cmp #$D0
    bcc @n5
    and #$0F                    ; the attribute's low nibble
    tay
    lda <zTemp04
    and #$F0
    bra @attr
@n5:
    cmp #$C0
    bcc @n6
    asl a                       ; the palette: the op's low nibble up
    asl a
    asl a
    asl a
    tay
    lda <zTemp04
    and #$0F
@attr:
    sta <zTemp04
    tya
    ora <zTemp04
    sta <zTemp04
    jmp @loop
@n6:
    cmp #$00
    bne @n7
    lda (<zTemp02)              ; a literal word
    sta f:V+V_T1
    INC16DP zTemp02, zTemp03
    lda (<zTemp02)
    sta f:V+V_T1+1
    INC16DP zTemp02, zTemp03
    jsr BgmPutRaw
    jmp @loop
@n7:
    cmp #$20
    bcs @n8
    and #$1F                    ; a tile repeated
    tay
    lda (<zTemp02)
    INC16DP zTemp02, zTemp03
@rep:
    jsr BgmPutW8
    dey
    bne @rep
    jmp @loop
@n8:
    cmp #$40
    bcs @n9
    and #$1F                    ; ascending
    tay
    lda (<zTemp02)
    INC16DP zTemp02, zTemp03
@asc:
    jsr BgmPutW8
    inc a
    dey
    bne @asc
    jmp @loop
@n9:
    cmp #$60
    bcs @n10
    and #$1F                    ; up and back
    tay
    lda (<zTemp02)
    INC16DP zTemp02, zTemp03
@up:
    jsr BgmPutW8
    inc a
    dey
    beq @upend
    jsr BgmPutW8
    dec a
    dey
    bne @up
@upend:
    jmp @loop
@n10:
    cmp #$80
    bcs @n11
    and #$1F                    ; down and back
    tay
    lda (<zTemp02)
    INC16DP zTemp02, zTemp03
@dn:
    jsr BgmPutW8
    dec a
    dey
    beq @dnend
    jsr BgmPutW8
    inc a
    dey
    bne @dn
@dnend:
    jmp @loop
@n11:
    and #$3F                    ; literal tiles
    tay
@lit:
    lda (<zTemp02)
    INC16DP zTemp02, zTemp03
    jsr BgmPutW8
    dey
    bne @lit
    jmp @loop
@done:
    plb
    lda #$FF
    cmp #$FF
    rts

; @original WriteVramList 69:5BCD
; WHAT IT DOES: Writes a list of map words: a cursor address (two bytes), then bytes each one word (the byte low, the held high byte X); $FF ends,
; $FE is followed by a new address, $FD by a new high byte; with carry set at entry every word is the blank tile.
; Entry: zTemp00-01 the list (in the caller's bank), X the first high byte, C erase. Exit: A $FF, N 0, Z 1, C 1; X the high byte held, Y past the end.
; @db caller
WriteVramList:
.a8
.i8
    ENS8
    lda #$00
    rol a
    sta <zTemp02
    ldy #$00
@addr:
    lda (<zTemp00),y
    sta f:V+V_WR
    iny
    lda (<zTemp00),y
    sta f:V+V_WR+1
    iny
@next:
    lda (<zTemp00),y
    iny
    cmp #$FF
    beq @end
    cmp #$FE
    beq @addr
    cmp #$FD
    beq @high
    sta f:V+V_T1
    txa
    sta f:V+V_T1+1
    lda <zTemp02
    lsr a
    bcc @put
    lda #$10
    sta f:V+V_T1
    lda #$01
    sta f:V+V_T1+1
@put:
    jsr BgmPutRaw
    bra @next
@high:
    lda (<zTemp00),y
    iny
    tax
    bra @next
@end:
    rts

; @original StageClearVramRowsOn 6B:9364
; WHAT IT DOES: zTemp00 rows of $40 zero words written at the write cursor.
; Entry: zTemp00 the rows. Exit: X 0, N 0, Z 1; A, Y, C, V kept.
StageClearVramRowsOn:
.a8
.i8
    ENS8
    php
    pha
    phy
@row:
    REP30
    ldx #64
    lda #0
    jsr BgmFillCur
    SEP30
    dec <zTemp00
    bne @row
    ply
    pla
    plp
    ldx #$00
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

; @original ClearVramBlocks12CF 12CF:671
; WHAT IT DOES: Clears A blocks of $40 map words from the address X (low), Y (high).
; Entry: A the blocks, X, Y the address. Exit: X, Y kept.
ClearVramBlocks12CF:
StageClearWords152D:
StageClearWords3CD:
    cpy #$20                    ; an address from $2000 up is a sprite pattern cell (the tally board's): tally_NOTES.txt NEEDS 2
    bcc @map
    JUMP TallyClearCells
@map:
    ENS8
    sta <zTemp00
    txa
    sta f:V+V_WR
    tya
    sta f:V+V_WR+1
    phx
    phy
@blk:
    REP30
    ldx #64
    lda #0
    jsr BgmFillCur
    SEP30
    dec <zTemp00
    bne @blk
    ply
    plx
    rts

; @original MariaCopyVramWord 01DF:728
; WHAT IT DOES: Copies one map word: read from zTemp01:zTemp00, written to zTemp03:zTemp00 (address high:low).
; Entry: zTemp00-03. Exit: nothing read.
MariaCopyVramWord:
.a8
.i8
    ENS8
    phx
    phy
    REP30
    lda <zTemp00                ; the read address: zTemp01:zTemp00
    tax
    jsr BgmGetAt
    pha
    lda <zTemp02                ; the write address: zTemp03:zTemp00
    and #$FF00
    sta f:V+V_T3
    lda <zTemp00
    and #$00FF
    ora f:V+V_T3
    tax
    pla
    cpx #$1000
    bcs @no
    jsr BgmPutAt
@no:
    SEP30
    ply
    plx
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

; WHAT IT DOES: A is the low byte of the word the next VdcWriteDataHigh completes. Keeps A, X, Y.
VdcWriteDataLow:
.a8
.i8
    sta f:V+V_WLO
    rts

; WHAT IT DOES: The word (VdcWriteDataLow's byte, A) at the write cursor, the cursor one on. Keeps A, X, Y.
VdcWriteDataHigh:
.a8
.i8
    ENS8
    sta f:V+V_T1+1
    pha
    lda f:V+V_WLO
    sta f:V+V_T1
    pla
    jmp BgmPutRaw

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

; @original DrawColumnCell0ECB 0ECB:595
; WHAT IT DOES: Map words down a column (a row of the table is $40 words on), from zTemp07:zTemp05, the words at (zTemp00) until a low byte $FF.
; Entry: zTemp00 the words (the caller's bank), zTemp05, zTemp07 the address. Exit: A 0, Y past the $FF, C set.
; @db caller
DrawColumnCell0ECB:
.a8
.i8
    ENS8
    lda <zTemp05
    sta f:V+V_T3
    lda <zTemp07
    sta f:V+V_T3+1
    ldy #$00
@next:
    lda (<zTemp00),y
    iny
    cmp #$FF
    beq @end
    sta f:V+V_T1
    lda (<zTemp00),y
    iny
    sta f:V+V_T1+1
    phy
    REP30
    lda f:V+V_T3
    tax
    cpx #$1000
    bcs @skip
    lda f:V+V_T1
    jsr BgmPutAt
@skip:
    lda f:V+V_T3
    clc
    adc #64
    sta f:V+V_T3
    SEP30
    ply
    bra @next
@end:
    lda #$00
    sec
    rts

; @original BlockDrawTiles0D53 0D53:358
; WHAT IT DOES: The words $01CF and $017E at the map address the object's start argument names (a table of 11).
; Entry: X the object. Exit: nothing read.
; @disc load stage 8
; @disc words BlockTileAddresses0D53 6C:938F 11
BlockDrawTiles0D53:
.a8
.i8
    ENS8
    lda f:OBJ_START_ARG,x
    asl a
    tay
    lda BlockTileAddresses0D53,y
    sta <zTemp10
    sta f:V+V_WR
    lda BlockTileAddresses0D53+1,y
    sta <zTemp11
    sta f:V+V_WR+1
    lda #$CF
    sta f:V+V_T1
    lda #$01
    sta f:V+V_T1+1
    jsr BgmPutRaw
    lda #$7E
    sta f:V+V_T1
    lda #$01
    sta f:V+V_T1+1
    jmp BgmPutRaw

; ======================================================================================================================================
; blocks
; ======================================================================================================================================
.if !MODE3                      ; MODE3: the room's block table is RoomLoad's data (BGM_BLK, BGM_SET) and RoomBlockDraw draws from it
; The far pointer of each stage's block set (tools/snes/engine/bg_map_data.py): 3 bytes by zStage (bit 7 the secret stages), 0 none.
; BgmBlockDir is bg_map_dir.s (made by the tool).

.a16
.i16
; WHAT IT DOES: V_BLOB = the block set of the stage now in zStage.
BgmBlobEnsure:
.a16
.i16
    lda <zStage
    and #$00FF
    cmp f:V+V_BLOBSTAGE
    beq @ok
    sta f:V+V_BLOBSTAGE
    sta f:V+V_T4
    asl a
    clc
    adc f:V+V_T4
    tax
    lda f:BgmBlockDir,x
    sta f:V+V_BLOB
    sep #$20
.a8
    lda f:BgmBlockDir+2,x
    sta f:V+V_BLOB+2
    ; the stage's set (16 KB) is MSU data (bg_map_blk_NN are MSU units): the S-CPU copies it to BGM_SET in BW-RAM now, and V_BLOB points there (the set's bank is read by the block draw)
    lda f:V+V_BLOB
    bne @have
    lda f:V+V_BLOB+2
    and #$00FF
    beq @none
@have:
    sep #$30
.a8
.i8
    lda f:V+V_BLOB+2
    sta f:EngMsuArg
    lda f:V+V_BLOB
    sta f:EngMsuArg+1
    lda f:V+V_BLOB+1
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
    lda #.lobyte(BGM_SET)
    sta f:V+V_BLOB
    lda #.hibyte(BGM_SET)
    sta f:V+V_BLOB+1
    lda #.bankbyte(BGM_SET)
    sta f:V+V_BLOB+2
    rep #$30
.a16
.i16
@ok:
    rts
@none:                          ; (the branch comes with a 8-bit accumulator: both exits leave M = X = 0, as the callers expect)
.a8
.i16
    rep #$30
.a16
.i16
    rts

; WHAT IT DOES: Draws block V_T2 (0 to 511) at the map address in zTemp10-11: its 16 PC Engine words into the table, its 16 SNES words (made from
; them by the room's translation on first use) into the shadow, 4 rows of 4 cells; the block dirty.
BgmBlockDraw:
.a16
.i16
    lda <zTemp10
    and #$0FFF
    sta f:V+V_T0                ; the address
    jsr BgmBlobEnsure
    lda f:V+V_T2
    and #$01FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:V+V_T3                ; the block's byte offset: 32 a block
    lda f:V+V_BLOB+1            ; the bank is the high byte of this word's low... (bank in V_BLOB+2)
    xba
    and #$00FF
    bne @blob
    ldx #0                      ; no block set: blank words
    lda #0
@zero:
    sta f:BGM_VARS+V_BT,x
    inx
    inx
    cpx #32
    bcc @zero
    bra @have
@blob:
    lda f:V+V_BLOB
    clc
    adc f:V+V_T3
    pha                         ; the address of the block's words (the set's bank holds it)
    phb
    sep #$20
.a8
    lda f:V+V_BLOB+2
    pha
    plb
    rep #$20
.a16
    ldx #0
    ldy #0
@cp:
    lda (2,s),y
    sta f:BGM_VARS+V_BT,x
    inx
    inx
    iny
    iny
    cpy #32
    bcc @cp
    plb
    pla
@have:
    lda f:V+V_T2                ; made yet?
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tax
    lda f:V+V_T2
    and #$000F
    asl a
    tay
    phx
    tyx
    lda f:Bit16,x
    plx
    sta f:V+V_T5
    and f:BGM_VALID,x
    bne @made
    lda f:V+V_T5
    ora f:BGM_VALID,x
    sta f:BGM_VALID,x
    ldx #0
@mk:
    phx
    lda f:BGM_VARS+V_BT,x
    jsr BgmXlat
    sta f:V+V_T4
    plx
    phx
    txa
    clc
    adc f:V+V_T3
    tax
    lda f:V+V_T4
    sta f:BGM_BLK,x
    plx
    inx
    inx
    cpx #32
    bcc @mk
@made:
    lda #0
    sta f:V+V_T7                ; the row
@rows:
    lda f:V+V_T7
    xba
    lsr a
    lsr a                       ; row * 64
    clc
    adc f:V+V_T0
    and #$0FFF
    sta f:V+V_T6                ; its first cell's address
    asl a
    clc
    adc #.loword(TerrainMap)
    tay
    lda f:V+V_T7
    asl a
    asl a
    asl a
    clc
    adc #.loword(BGM_VARS)+V_BT
    tax
    lda #7
    phb
    mvn BGM_VARS, TerrainMap          ; (the operands name the banks: source bank $43, destination TerrainMap's)
    plb
    lda f:V+V_T6
    jsr BgmShOff
    clc
    adc #.loword(BGM_SHADOW)
    tay
    lda f:V+V_T7
    asl a
    asl a
    asl a
    clc
    adc f:V+V_T3
    clc
    adc #.loword(BGM_BLK)
    tax
    lda #7
    phb
    mvn BGM_BLK, BGM_SHADOW
    plb
    lda f:V+V_T7
    inc a
    sta f:V+V_T7
    cmp #4
    bcc @rows
    lda f:V+V_T0
    jmp BgmDirty
.endif                          ; !MODE3


.a8
.i8
; @original CopyTileBlockToVram 6F:A000
; WHAT IT DOES: One 4 x 4 block of the table: A the block number (carry the block set's second half) at the map address zTemp10-11, the 16 words in 4
; rows of 4, rows $40 apart; zTemp10-11 left at the next block row (a column of blocks is drawn by calling it again).
; HOW: the stage's block set (bg_map_data.py) gives the PC Engine words, the room's translation (bg_load) the SNES words, cached per block.
; Entry: A block, C bank bit, zTemp10-11 the address. Exit: A $10, Z 1, C 1, N 0, Y $20; X kept.
CopyTileBlockToVram:
CopyBlockToVram0D6C:
.if MODE3
    JUMP RoomBlockDraw          ; MODE3: the room's block table (SNES words) and its collision words, same entry and exit (snes/native/rooms.s)
.else
    phx
    ldx #$00
    bcc @c0
    ldx #$01
@c0:
    sta f:V+V_T2
    txa
    sta f:V+V_T2+1
    ENS8
    REP30
    jsr BgmEnsure
    jsr BgmBlockDraw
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
.endif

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
.if MODE3
    lda #0                      ; MODE3: the blank word's SNES form is the room's slot 0 (no translation; see BgmPutAt)
.else
    lda #PCE_BLANK
    jsr BgmXlat
.endif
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

; WHAT IT DOES: The 64 words of the row at zTemp10-11 into the buffer at OBJ_HITBOX_DX+80, last word first with each word's high byte below its low
; byte (the original's loop from X = $80 down by 2 stores them so); the write cursor at the row, the read cursor past it. Exit: X 0.
StageRowRead3CD:
.a8
.i8
    ENS8
    lda <zTemp10
    sta f:V+V_WR
    sta f:V+V_RD
    lda <zTemp11
    sta f:V+V_WR+1
    sta f:V+V_RD+1
    ldx #$80
@l:
    phx
    jsr VdcReadData
    plx
    sta f:OBJ_HITBOX_DX+79,x
    tya
    sta f:OBJ_HITBOX_DX+78,x
    dex
    dex
    bne @l
    rts

; @original StageOpeningWriteRow152D 6B:8DB8
; WHAT IT DOES: The row's 64 words from the buffer at OBJ_HITBOX_DX+80 (as StageRowRead3CD fills it) at the write cursor.
; Entry: the write cursor at the row. Exit: X 0, Z 1; A the last high byte; Y, C, V kept.
StageOpeningWriteRow152D:
.a8
.i8
    ENS8
    php
    phy
    ldx #$80
@l:
    lda f:OBJ_HITBOX_DX+79,x
    sta f:V+V_T1
    lda f:OBJ_HITBOX_DX+78,x
    sta f:V+V_T1+1
    phx
    jsr BgmPutRaw
    plx
    dex
    dex
    bne @l
    ply
    plp
    ldx #$00
    lda f:V+V_T1+1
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

; WHAT IT DOES: The word $518F twice at row 6, column A (0 to 63).
SoundAndTileWriteAtFrame24Vdc:
.a8
.i8
    ENS8
    pha
    clc
    adc #$80
    sta f:V+V_WR
    lda #$01
    adc #$00
    sta f:V+V_WR+1
    lda #$8F
    sta f:V+V_T1
    lda #$51
    sta f:V+V_T1+1
    jsr BgmPutRaw
    jsr BgmPutRaw
    pla
    rts

; WHAT IT DOES: Two words $0111 at the address the table gives for the object's OBJ_WORK_D (0 to 6).
; @disc load stage 14
; @disc words HitCountdownTileAddresses 71:D02C 7
HitCountdownThenTileRowsDraw161E:
.a8
.i8
    ENS8
    lda f:OBJ_WORK_D,x
    asl a
    tay
    lda HitCountdownTileAddresses,y
    sta f:V+V_WR
    lda HitCountdownTileAddresses+1,y
    sta f:V+V_WR+1
    lda #$11
    sta f:V+V_T1
    lda #$01
    sta f:V+V_T1+1
    jsr BgmPutRaw
    jmp BgmPutRaw

; WHAT IT DOES: When the swing ends, two strips of 16 map words at $062C and $066C: the low bytes from the table, the high byte $73.
; @disc load stage 4
; @disc bytes SwingSlotChain07DFTiles 71:D845 32
SwingSlotChain07DFWriteStrips:
.a8
.i8
    ENS8
    ldy #$00
    lda #$2C
    sta f:V+V_WR
    lda #$06
    sta f:V+V_WR+1
@a:
    lda SwingSlotChain07DFTiles,y
    sta f:V+V_T1
    lda #$73
    sta f:V+V_T1+1
    jsr BgmPutRaw
    iny
    cpy #$10
    bcc @a
    lda #$6C
    sta f:V+V_WR
    lda #$06
    sta f:V+V_WR+1
@b:
    lda SwingSlotChain07DFTiles,y
    sta f:V+V_T1
    lda #$73
    sta f:V+V_T1+1
    jsr BgmPutRaw
    iny
    cpy #$20
    bcc @b
    rts

; @original MaskVramRowsRandom 6B:90B1
; WHAT IT DOES: Fades a row of the table out in a random pattern: the 64 words at zTemp10-11 into StageMaskBuffer (last word first), as many rows of
; the buffer masked with the random bytes as the fade's level (SpritesLeft) says (all cleared at $10 or more), the words written back.
; HOW: the original's loops over the port's reads and writes; the masks are MaskStageRowCopy and MaskStageRow (stage_mask.s, converted).
; Entry: zTemp10-11 the row, SpritesLeft the level. Exit: X 0, as the original.
MaskVramRowsRandom:
MaskVramRowsRandomLong:
    ENS8
    lda <zTemp10
    sta f:V+V_RD
    sta f:V+V_WR
    lda <zTemp11
    sta f:V+V_RD+1
    sta f:V+V_WR+1
    ldx #$80
@r:
    phx
    jsr VdcReadData
    plx
    sta f:StageMaskBuffer-1,x
    tya
    sta f:StageMaskBuffer-2,x
    dex
    dex
    bne @r
    ldy <SpritesLeft
    cpy #$10
    bcc @one
    ldx #$7F
@z:
    lda #$00
    sta f:StageMaskBuffer,x
    dex
    bpl @z
    bra @wb
@one:
    dey
    beq @four
    ldx #$00
@five:
    lda <zRandom2
    sec
    ror a
    ora <zRandom2
    sta <zTemp00
    CALL MaskStageRowCopy
    inx
    inx
    dey
    bne @five
@four:
    ldy <SpritesLeft
    ldx #$00
@six:
    lda <zRandom2
    ora <zRandom3
    sta <zTemp00
    CALL MaskStageRow
    inx
    inx
    dey
    bne @six
@wb:
    ldx #$80
@w:
    lda f:StageMaskBuffer-1,x
    sta f:V+V_T1
    lda f:StageMaskBuffer-2,x
    sta f:V+V_T1+1
    phx
    jsr BgmPutRaw
    plx
    dex
    dex
    bne @w
    rts

; @original ClearStageBitRows 6B:92DF (the 024F program; ClearStageBitRowsLong, 026F and 031F are its copies)
; WHAT IT DOES: Masks four map words $10 apart by the stage's cleared bit (the stage select picture's marks) and moves zTemp0F on to the next stage's
; entry: zTemp0F's low nibble the stage, its high nibble + zTemp08 the first word's address low byte (zTemp09 the high byte).
; Entry: zTemp08-09 the base, zTemp0F the entry. Exit: A the new zTemp0F, Y the stage index, C and V from that add; X kept.
; @disc load stage 0
; @disc bytes StageClearBitLo 6B:9327 16
; @disc bytes StageClearBitHi 6B:932F 16
ClearStageBitRows:
ClearStageBitRowsLong:
ClearStageBitRows026F:
ClearStageBitRows031F:
    ENS8
    phx
    lda <zTemp0F
    and #$0F
    tay
    lda <zTemp0F
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc <zTemp08
    sta <zTemp0A
    lda <zTemp09
    sta <zTemp0B
    lda #$04
    sta <zTemp0E
@w:
    lda <zTemp0A
    sta f:V+V_WR
    sta f:V+V_RD
    lda <zTemp0B
    sta f:V+V_WR+1
    sta f:V+V_RD+1
    lda StageClearBitLo,y
    sta f:V+V_T1
    lda StageClearBitHi,y
    sta f:V+V_T1+1
    phy
    REP30
    jsr BgmAndWord
    SEP30
    ply
    lda <zTemp0A
    clc
    adc #$10
    sta <zTemp0A
    dec <zTemp0E
    bne @w
    lda <zTemp0F
    clc
    adc #$23
    sta <zTemp0F
    plx
    rts

; @original ClearStageBitRowsFour 6B:92D9
; WHAT IT DOES: ClearStageBitRows four times, for four stages' entries.
; MODE3: its only callers are Richter's and Maria's death sweep on the player's sprite cells $182-$187 (measure_addresses.md 1.5): the native form is
; snes/native/sprites.s SprDeathRows4 (X = the callers' points left, kept: the point's cell is the build's SprDeathSlot[6 - X]; same exit).
ClearStageBitRowsFour:
.a8
.i8
.if MODE3
    JUMP SprDeathRows4
.endif
    jsr ClearStageBitRows
    jsr ClearStageBitRows
    jsr ClearStageBitRows
    jmp ClearStageBitRows
