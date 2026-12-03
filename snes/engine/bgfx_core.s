; bgfx: the background pattern effects that change the pixels of tiles the room's map shows (snes/engine/bgfx_NOTES.txt).
; In the original the water of Stage 02, the wave of Stage 05 and the moving rows of Stage 07 rewrite words of the tile patterns in the video chip's memory.
; Natively the room's tile set (tools/snes/assets/room.py `dynamic`, tools/snes/engine/bg_load_build.py) holds a tile of its own for every map word whose tile
; such an effect writes, one VARIANT for each palette the word is used with; the build has worked the effect out for every state it can leave the tile in
; (tools/snes/engine/bgfx_data.py: the original's pixel operation on the PC Engine pattern words, then the room's colour re-indexing), so a call only
; records the state each variant is to hold; BgfxFrame (once a frame, after FrameMapFlush) sends the variants whose state changed, runs of consecutive tiles
; in one record, straight from ROM through the kernel's queue 0.
; Converted code calls these as `CALL Name` (snes/game/CONVENTIONS.md section 3: D = $3000, M = X = 1). No video address is interpreted.

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_load.inc"
.include "bgfx.inc"

.export BgfxFrame, BgfxRoomLoaded
.export CopyEightWordsToVram051B, MergeEightWordsToVram051B, CopyWaveColumns093A, BgfxRows0BFF, DrawWaterTiles051B_BankMapping

.segment "CODE"
.a8
.i8

V = BGFX_VARS

.macro REPX
    rep #$10
.i16
.endmacro
.macro SEPX
    sep #$10
.i8
.endmacro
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

; WHAT IT DOES: Makes bgfx's variables right for the room bg_load has loaded: when the room record is not the one they were made for, the room's dynamic tiles
; (its ROM table, RR_DYN of the record) are read into the arrays, every variant in the room's own start state ($FF).
; Entry/Exit: M = X = 1. A, X, Y changed.
BgfxEnsure:
.a8
.i8
    REPX
    lda f:V+VX_MAGIC
    cmp #<BGFX_MAGIC
    bne @reset
    lda f:V+VX_MAGIC+1
    cmp #>BGFX_MAGIC
    beq @made
@reset:
    jsr BgfxReset
@made:
    lda f:BgRoom+BgrRoomRec
    cmp f:V+VX_SEEN
    bne @load
    lda f:BgRoom+BgrRoomRec+1
    cmp f:V+VX_SEEN+1
    bne @load
    lda f:BgRoom+BgrRoomRec+2
    cmp f:V+VX_SEEN+2
    bne @load
    lda f:BgRoom+BgrValid
    cmp f:V+VX_SEENV
    bne @load
    SEPX
    rts
@load:
.a8
.i16
    jsr BgfxLoad
    SEPX
    rts

; WHAT IT DOES: Clears the variables and the arrays and says they are made, for no room.
; Entry: M = 1, X = 16 bits. Exit: A, X changed.
BgfxReset:
.a8
.i16
    ldx #0
    lda #0
@z:
    sta f:BGFX_VARS,x
    inx
    cpx #BGFX_END - BGFX_VARS
    bne @z
    lda #<BGFX_MAGIC
    sta f:V+VX_MAGIC
    lda #>BGFX_MAGIC
    sta f:V+VX_MAGIC+1
    lda #$FF
    sta f:V+VX_SEEN
    sta f:V+VX_SEEN+1
    sta f:V+VX_SEEN+2
    sta f:V+VX_SEENV
    rts
.i8

; WHAT IT DOES: Reads the loaded room's dynamic tiles. DB is not used (every access is long); the direct page bytes zTemp0C-0E, which hold the ROM pointer, are
; kept on the stack meanwhile.
; Entry: M = 1, X = 16 bits. Exit: A, X, Y changed.
BgfxLoad:
.a8
.i16
    ldx #$0100
    lda #0
@c:
    sta f:BGFX_VARS,x
    inx
    cpx #BGFX_END - BGFX_VARS
    bne @c
    lda #0
    sta f:V+VX_N
    sta f:V+VX_N+1
    lda f:BgRoom+BgrRoomRec
    sta f:V+VX_SEEN
    lda f:BgRoom+BgrRoomRec+1
    sta f:V+VX_SEEN+1
    lda f:BgRoom+BgrRoomRec+2
    sta f:V+VX_SEEN+2
    lda f:BgRoom+BgrValid
    sta f:V+VX_SEENV
    bne @some
    rts
@some:
    lda f:BgRoom+BgrVramTiles
    sta f:V+VX_VRAM
    lda f:BgRoom+BgrVramTiles+1
    sta f:V+VX_VRAM+1
    lda <zTemp0C
    pha
    lda <zTemp0D
    pha
    lda <zTemp0E
    pha
    lda f:BgRoom+BgrRoomRec
    sta <zTemp0C
    lda f:BgRoom+BgrRoomRec+1
    sta <zTemp0D
    lda f:BgRoom+BgrRoomRec+2
    sta <zTemp0E
    ldy #RR_DYN
    lda [<zTemp0C],y
    sta f:V+VX_T0
    iny
    lda [<zTemp0C],y
    sta f:V+VX_T0+1
    iny
    lda [<zTemp0C],y
    sta f:V+VX_T0+2
    lda f:V+VX_T0
    ora f:V+VX_T0+1
    ora f:V+VX_T0+2
    beq @out
    lda f:V+VX_T0
    sta <zTemp0C
    lda f:V+VX_T0+1
    sta <zTemp0D
    lda f:V+VX_T0+2
    sta <zTemp0E
    ldy #DR_N
    lda [<zTemp0C],y
    cmp #65
    bcc @cnt
    lda #64
@cnt:
    sta f:V+VX_N
    ldy #DR_TABLES
    ldx #0
@t:
    lda [<zTemp0C],y
    sta f:V+VX_TBL,x
    iny
    inx
    cpx #16
    bne @t                      ; the 12 table bytes and the 4 counts
    ldy #DR_VARIANTS
    ldx #0
@v:
    txa
    cmp f:V+VX_N
    bcs @out
    lda [<zTemp0C],y
    sta f:BGFX_CLS,x
    iny
    lda [<zTemp0C],y
    sta f:BGFX_M,x
    iny
    lda [<zTemp0C],y
    sta f:BGFX_D,x
    iny
    iny
    lda [<zTemp0C],y
    sta f:BGFX_TILEL,x
    iny
    lda [<zTemp0C],y
    sta f:BGFX_TILEH,x
    iny
    lda #$FF
    sta f:BGFX_STATE,x
    inx
    bra @v
@out:
    pla
    sta <zTemp0E
    pla
    sta <zTemp0D
    pla
    sta <zTemp0C
    rts
.i8

; WHAT IT DOES: bg_load calls it when it has loaded a room (the room's tiles are in VRAM as the build made them): every variant is in its start state again.
; Entry/Exit: M = X = 1. A, X, Y changed.
BgfxRoomLoaded:
.a8
.i8
.if MODE3
    rts                         ; MODE3: no variants; rooms.s RoomLoad has put the room's effect state in its start (format_rooms.md section 6)
.endif
    REPX
    lda f:V+VX_MAGIC
    cmp #<BGFX_MAGIC
    bne @out
    lda f:V+VX_MAGIC+1
    cmp #>BGFX_MAGIC
    bne @out
    lda #$FF
    sta f:V+VX_SEEN
    sta f:V+VX_SEEN+1
    sta f:V+VX_SEEN+2
@out:
    SEPX
    rts

; WHAT IT DOES: Gives every variant of class V+VX_PC (and d V+VX_PD unless $FF) the state V+VX_PS; a variant that holds another state is to be sent.
; Entry: M = 1, X = 16 bits. Exit: A, X changed.
BgfxSet:
.a8
.i16
    ldx #0
@l:
    txa
    cmp f:V+VX_N
    bcs @done
    lda f:BGFX_CLS,x
    cmp f:V+VX_PC
    bne @n
    lda f:V+VX_PD
    cmp #$FF
    beq @hit
    cmp f:BGFX_D,x
    bne @n
@hit:
    lda f:V+VX_PS
    cmp f:BGFX_STATE,x
    beq @n
    sta f:BGFX_STATE,x
    lda #1
    sta f:BGFX_DIRTY,x
@n:
    inx
    bra @l
@done:
    rts
.i8

; @original CopyEightWordsToVram051B 71:C56B
; WHAT IT DOES: Row Y (0-9) of the water's moving tiles: the tile $180 + Y gets the eight words of its page; the page is the phase, zTemp09 = $80 + phase.
; The words are not read: the build has made the tile for each of the 16 phases.
; Entry: Y the row, zTemp09 the page. Exit: A changed; X, Y kept.
CopyEightWordsToVram051B:
.a8
.i8
.if MODE3
; MODE3: DrawWaterTiles051B calls this ten times a frame (Y = 0-7, then 8-9) and MergeEightWordsToVram051B five; the room's prepared water frame is one call of
; rooms.s RoomFxWater (A the phase 0-15 = zTemp09 - $80, the 10 rows and the 5 merged rows of phase & 3), made at the first call (Y = 0) of the frame. A refused
; record (C set) is not repeated: the next frame's call sends its own frame (format_rooms.md section 6).
    cpy #0
    bne @rest
    phx
    phy
    lda <zTemp09
    sec
    sbc #$80
    and #$0F
    CALL RoomFxWater
    ply
    plx
@rest:
    rts
.endif
    phx
    phy
    jsr BgfxEnsure
    lda #0
    sta f:V+VX_PC
    lda 1,s
    sta f:V+VX_PD
    lda <zTemp09
    sec
    sbc #$80
    and #$0F
    sta f:V+VX_PS
    REPX
    jsr BgfxSet
    SEPX
    ply
    plx
    rts

; @original MergeEightWordsToVram051B 71:C58F
; WHAT IT DOES: Row Y (0-4) of the water surface's tiles ($18A + Y): the low bytes of its eight words from zTemp08 (32 bytes a phase & 3 from $9000), the high
; bytes kept.
; Entry: Y the row, zTemp08 the source's low byte. Exit: A changed; X, Y kept.
MergeEightWordsToVram051B:
.a8
.i8
.if MODE3
    rts                         ; MODE3: the merged rows went out with the frame RoomFxWater queued at row 0 of CopyEightWordsToVram051B
.endif
    phx
    phy
    jsr BgfxEnsure
    lda #1
    sta f:V+VX_PC
    lda 1,s
    sta f:V+VX_PD
    lda <zTemp08
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$03
    sta f:V+VX_PS
    REPX
    jsr BgfxSet
    SEPX
    ply
    plx
    rts

; @original CopyWaveColumns093A 70:B24C
; WHAT IT DOES: The wave of Stage 05: twelve eight-word runs from the source list the phase's low three bits pick into the tiles $176-$181, the destinations
; turned within each group of four by the phase's bits 3 and 4. The build has made each tile for every (list, turn).
; Entry: A the phase. Exit: A changed; X, Y kept.
CopyWaveColumns093A:
.a8
.i8
.if MODE3
    phx                         ; MODE3: one call a frame (WavingBackdrop093A): rooms.s RoomFxWave with the argument as it is (it keeps A & $1F)
    phy
    CALL RoomFxWave
    ply
    plx
    rts
.endif
    phx
    phy
    pha
    jsr BgfxEnsure
    pla
    pha
    and #$07
    asl a
    asl a
    sta f:V+VX_PS
    pla
    lsr a
    lsr a
    lsr a
    and #$03
    ora f:V+VX_PS
    sta f:V+VX_PS
    lda #2
    sta f:V+VX_PC
    lda #$FF
    sta f:V+VX_PD
    REPX
    jsr BgfxSet
    SEPX
    ply
    plx
    rts

; CopyEightVramRows0BFF 71:D4F8 (the name is bg_map_core.s's: its body is to be `JUMP BgfxRows0BFF`, bgfx_NOTES.txt NEEDS 2)
; WHAT IT DOES: Stage 07's eight runs of eight words into the tiles $200-$205 (and a dummy), the list A's low three bits pick, the destinations turned by A's
; bits 3 and 4: the build has made each tile for every (list, turn).
; Entry: A the list and turn. Exit: A changed; X, Y kept.
BgfxRows0BFF:
.a8
.i8
.if MODE3
    phx                         ; MODE3: one call a frame (AnimateTilesByScroll0BFF): rooms.s RoomFxRows with the argument (the 6 tiles and the 8 map words)
    phy
    CALL RoomFxRows
    ply
    plx
    rts
.endif
    phx
    phy
    pha
    jsr BgfxEnsure
    pla
    pha
    and #$07
    asl a
    asl a
    sta f:V+VX_PS
    pla
    lsr a
    lsr a
    lsr a
    and #$03
    ora f:V+VX_PS
    sta f:V+VX_PS
    lda #3
    sta f:V+VX_PC
    lda #$FF
    sta f:V+VX_PD
    REPX
    jsr BgfxSet
    SEPX
    ply
    plx
    rts

; @original DrawWaterTiles051B_BankMapping
; The original maps the bank that holds the water's pictures round the three loops: the pictures are in the build's tables, nothing to map.
DrawWaterTiles051B_BankMapping:
.a8
.i8
    rts

; WHAT IT DOES: The frame's flush of the variants (ENGINE.md: after FrameMapFlush): every variant whose state changed goes to VRAM, consecutive tiles of one class
; and state as ONE record (VMADD the room's tile base + the SNES tile * 16, the source in ROM). A refused record (over the blank's budget or the queue full) ends
; the flush; the rest stays to send. At most the room's variants (64); bgfx_NOTES.txt section 3 says what that costs.
; Entry/Exit: M = X = 1. A, X, Y changed.
BgfxFrame:
.a8
.i8
.if MODE3
    rts                         ; MODE3: nothing of bgfx's to send (rooms.s RoomFx* queue their prepared frames as they are called, VQ_BG)
.endif
    jsr BgfxEnsure
    REP30
    lda f:V+VX_N
    and #$00FF
    bne @go
    brl @out
@go:
    ldx #0
@loop:
    txa
    cmp f:V+VX_N
    bcc @in
    brl @out
@in:
    lda f:BGFX_DIRTY,x
    and #$00FF
    bne @found
    inx
    bra @loop
@found:
    txa
    sta f:V+VX_T0                   ; the first variant of the run
    lda f:BGFX_CLS,x
    and #$00FF
    sta f:V+VX_T1
    lda f:BGFX_STATE,x
    and #$00FF
    sta f:V+VX_T2
    lda f:BGFX_M,x
    and #$00FF
    sta f:V+VX_T3
    lda f:BGFX_TILEH,x
    and #$00FF
    xba
    sta f:V+VX_T4
    lda f:BGFX_TILEL,x
    and #$00FF
    ora f:V+VX_T4
    sta f:V+VX_T4                   ; its SNES tile
    inx                             ; the candidate that goes on the run
@ext:
    txa
    cmp f:V+VX_N
    bcs @endrun
    lda f:BGFX_DIRTY,x
    and #$00FF
    beq @endrun
    lda f:BGFX_CLS,x
    and #$00FF
    cmp f:V+VX_T1
    bne @endrun
    lda f:BGFX_STATE,x
    and #$00FF
    cmp f:V+VX_T2
    bne @endrun
    txa
    sec
    sbc f:V+VX_T0                   ; the count of the run if it goes on
    sta f:V+VX_T5
    clc
    adc f:V+VX_T3
    sta f:V+VX_T6
    lda f:BGFX_M,x
    and #$00FF
    cmp f:V+VX_T6
    bne @endrun
    lda f:V+VX_T5
    clc
    adc f:V+VX_T4
    sta f:V+VX_T6
    lda f:BGFX_TILEH,x
    and #$00FF
    xba
    sta f:V+VX_T5
    lda f:BGFX_TILEL,x
    and #$00FF
    ora f:V+VX_T5
    cmp f:V+VX_T6
    bne @endrun
    inx
    bra @ext
@endrun:
    txa
    sec
    sbc f:V+VX_T0
    sta f:V+VX_T5                   ; the count
    ; VMADD = the tile base + tile * 16
    lda f:V+VX_T4
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:V+VX_VRAM
    sta f:EngVqArg
    ; the source: the class table + state * (variants of the class * 32) + m * 32
    lda f:V+VX_T1
    tax
    lda f:BGFX_VARS+VX_NVC,x
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:V+VX_T6                   ; the stride of a state
    lda f:V+VX_T2
    tax
    lda #0
    cpx #0
    beq @nostate
@mul:
    clc
    adc f:V+VX_T6
    dex
    bne @mul
@nostate:
    sta f:V+VX_T6
    lda f:V+VX_T3
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:V+VX_T6
    sta f:V+VX_T6                   ; the offset in the class table
    lda f:V+VX_T1
    asl a
    clc
    adc f:V+VX_T1
    tax                             ; the class's ptr3
    lda f:BGFX_VARS+VX_TBL,x
    clc
    adc f:V+VX_T6
    sta f:EngVqArg+2
    sep #$20
.a8
    lda f:BGFX_VARS+VX_TBL+2,x
    adc #0
    sta f:EngVqArg+4
    rep #$20
.a16
    lda f:V+VX_T5
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    ldx #VQ_BG
    CALL VqAdd
    REP30
    bcs @out
    lda f:V+VX_T0                   ; sent: the run's variants are clean
    tax
    lda f:V+VX_T0
    clc
    adc f:V+VX_T5
    sta f:V+VX_T6
@clr:
    sep #$20
.a8
    lda #0
    sta f:BGFX_DIRTY,x
    rep #$20
.a16
    inx
    txa
    cmp f:V+VX_T6
    bcc @clr
    brl @loop
@out:
    SEP30
    rts
