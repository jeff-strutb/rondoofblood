; obj2_dyn: dynamic sprite cells, the run-time-edited sprite patterns (snes/engine/obj2_NOTES.txt section 2).
; SA-1 code in the game's conventions (snes/game/CONVENTIONS.md section 3): entry D = $3000, M = 1, X = 1, reached with `CALL`; exit M = 1, X = 1.
;
; The original edits pattern memory in place (the pickups' erosion: each word's low byte shifted left, its high byte right; the dissolves: every fourth word ANDed with a
; mask). A sprite cell on the SNES is a ROM cell named by a local id in the directory (OD_DIR, obj_defs.inc). Editing it makes it DYNAMIC: its 128 bytes (SNES 4bpp, the top
; two tiles then the bottom two, as the loader sends them) are copied into BW-RAM ($43:1000, OBJDYN) as a dynamic cell d (0-31), the directory names it with the local
; id OBJDYN_ID0 + d from then on (until a list rewrites the pattern cell), and the original's own pixel operation is applied to those bytes (the PC Engine's word is
; the plane's row: its HIGH byte is the left 8 pixels = the SNES left tile's byte, its LOW byte the right 8 pixels = the right tile's byte; bit 7 / bit 15 the leftmost).
; The cell is marked dirty. A cell in video memory is sent again by Obj2Reloads (obj_sprites.s ObjPass, after the frame's loads): in place, the old pixels staying on
; screen until the send fits the blank (never a missing sprite); a cell not in video memory is loaded from BW-RAM when a frame first draws it (ObjQueueLoads).

.p816
.include "state.inc"
.include "obj_defs.inc"

.export Obj2WordsShift, Obj2WordsAnd, Obj2DynReset, ObjCopyVram, ObjVramWriteWord, ObjVramOrWord, ObjVramOrRun16, ObjVramPatternPlace, ObjVramReadWord, ObjVramWriteCell, ObjVramClearCells
.export Obj2DynBind, Obj2MarkDirty          ; added for tally_draw.s / tally_banner.s (the board's and banner's cells by logical key, no PC Engine address)

.import ObjGChunks, SCpuIrq

.segment "CODE"
.a8
.i8

.macro ANDX m
    lda f:OBJDYN,x
    and f:m
    sta f:OBJDYN,x
.endmacro

; ---- the words routines: 64 words of the pattern memory from zBiosCl-Ch (a pattern cell's address, a multiple of $40) -------------------------------------------------
; @original ErodeVramWords05CA43C (and its 11 copies that shift: obj2_tabs.s names them)
; WHAT IT DOES: The pattern cell at the address in zBiosCl-Ch is eroded: every pixel row's left 8 pixels move one right, its right 8 pixels one left, a 0 shifting in.
; Entry: zBiosCl-Ch the PC Engine VRAM word address of the cell. Exit: zBiosCl-Ch $40 on, C set, A changed, X and Y kept (the original's).
Obj2WordsShift:
.a8
.i8
    phx
    phy
    rep #$30
.a16
.i16
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
    lda <zBiosCl
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr Obj2DynBind
    bcs @skip
    xba
    lsr a                       ; d << 7
    tax
    ldy #0
@w:
    tya
    and #$0010
    bne @right
    lda f:OBJDYN,x
    lsr a
    and #$7F7F
    bra @st
@right:
    lda f:OBJDYN,x
    asl a
    and #$FEFE
@st:
    sta f:OBJDYN,x
    inx
    inx
    iny
    cpy #64
    bcc @w
    jsr Obj2MarkDirty
@skip:
    pla
    clc
    adc #$40
    sta <zBiosCl
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    ply
    plx
    sec
    rts

; @original DissolveWords0E0A260 70:AA60 (and its copies: ErodeVramWords05CC09F, 072C541, 0B4D1BD, DissolveWords093F, 10CA29D, 12DA365, 13FA365, 16CA260, MaskVramWords0AA0)
; WHAT IT DOES: Of the 64 words of the pattern cell at zBiosCl-Ch, every fourth one from the row zTemp00 names (the rows r with r & 3 = zTemp00, in each of the four
; planes) is ANDed: its low byte (the right 8 pixels) with zTemp01, its high byte (the left 8 pixels) with zTemp02.
; Entry: zBiosCl-Ch the cell's address, zTemp00-02 the row and masks. Exit: zBiosCl-Ch $40 on, C set, X and Y kept; zTemp00-02 kept.
Obj2WordsAnd:
.a8
.i8
    phx
    phy
    rep #$30
.a16
.i16
    lda <$00
    sta f:OV_D4                 ; row | mask low << 8
    pha
    lda <$02
    sta f:OV_D5                 ; mask high
    pha
    lda <$04
    pha
    lda <zBiosCl
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr Obj2DynBind
    LBCS @skip
    xba
    lsr a
    sta f:OV_D6                 ; the cell's offset
    tax
    lda f:OV_D4
    and #$00FF
    cmp #4
    LBCS @done   ; a row number no word has: nothing is masked
    ldy #0                      ; j: the row t + 4 j
@row:
    tya
    asl a
    asl a
    clc
    adc f:OV_D4
    and #$00FF
    sta f:OV_D7                 ; r
    and #$0007
    asl a
    sta f:OV_D1                 ; (r & 7) * 2
    lda f:OV_D7
    and #$0008
    asl a
    asl a
    asl a                       ; (r & 8) * 8 = 64 for the bottom tiles
    clc
    adc f:OV_D1
    clc
    adc f:OV_D6
    tax
    sep #$20
.a8
    ANDX OV_D5                  ; left tile, plane 0: the high byte's mask
    inx
    ANDX OV_D5                  ; plane 1
    txa
    clc
    adc #15
    tax
    ANDX OV_D5                  ; plane 2 (+16)
    inx
    ANDX OV_D5                  ; plane 3 (+17)
    txa
    clc
    adc #15
    tax
    ANDX OV_D4+1                ; right tile (+32): the low byte's mask
    inx
    ANDX OV_D4+1
    txa
    clc
    adc #15
    tax
    ANDX OV_D4+1                ; (+48)
    inx
    ANDX OV_D4+1                ; (+49)
    rep #$20
.a16
    iny
    cpy #4
    LBCC @row
    jsr Obj2MarkDirty
@done:
@skip:
    pla
    clc
    adc #$40
    sta <zBiosCl
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    ply
    plx
    sec
    rts

; WHAT IT DOES: Marks the dynamic cell Obj2DynBind last returned (OV_D2) as changed. 16-bit M and X.
Obj2MarkDirty:
.a16
.i16
    lda f:OV_D2
    tax
    sep #$20
.a8
    lda #1
    sta f:Obj2DynDirty,x
    rep #$20
.a16
    rts

; WHAT IT DOES: The dynamic cell for the pattern cell A (0-511): the one the directory already names, else a free one made from the ROM cell the directory names
; (its 128 bytes copied to OBJDYN, the colour mask kept, marked dirty). A blank pattern cell has none.
; Entry: A = pattern cell (16-bit M and X); the direct page bytes $00-$05 are free (the callers save them). Exit: C clear: A = OV_D2 = d; C set: no cell.
Obj2DynBind:
.a16
.i16
    and #$01FF
    sta f:OV_D0                 ; p
    asl a
    tax
    lda f:OD_DIR,x
    beq @none
    sta f:OV_D1                 ; the directory's id
    cmp #OBJDYN_ID0
    bcc @new
    sec
    sbc #OBJDYN_ID0
    sta f:OV_D2
    clc
    rts
@none:
    lda f:OV_DNEW
    beq @nocell
    lda #0
    sta f:OV_D1                 ; a blank pattern cell written to: a zeroed dynamic cell
    bra @new
@nocell:
    sec
    rts
@new:
    lda f:OV_DNEW
    cmp #2
    bne @fetchit
    lda #0
    sta f:OV_D1                 ; DNEW 2: the caller overwrites the whole cell (ObjVramClearCells): a zeroed one, no ROM copy, no S-CPU fetch
@fetchit:
    ; the search runs over cells SprNSlots .. OBJDYN_N-1: the cells below SprNSlots are the profile's native slots (snes/native/sprites.s SprProfileLoad), bound
    ; by their own binder and never free for this one (format_sprites.md 7.2: two binders share Obj2DynP)
    lda f:OV_DYNNEXT
    cmp #OBJDYN_N
    bcs @low
    cmp f:SprNSlots
    bcs @start
@low:
    lda f:SprNSlots             ; (OV_DYNNEXT is kept inside the range; the checks keep the search there whatever it holds)
@start:
    sta f:OV_D2
    lda #OBJDYN_N
    sec
    sbc f:SprNSlots
    sta f:OV_D3                 ; the cells to try
    bne @try
    sec                         ; no cell outside the native slots
    rts
@try:
    lda f:OV_D2
    asl a
    tax
    lda f:Obj2DynP,x
    cmp #$FFFF
    beq @free
    asl a
    tax
    lda f:OD_DIR,x
    sec
    sbc #OBJDYN_ID0
    cmp f:OV_D2
    bne @free                   ; the pattern cell it was bound to names something else now: free
    lda f:OV_D2
    inc a
    cmp #OBJDYN_N
    bcc @nw
    lda f:SprNSlots
@nw:
    sta f:OV_D2
    lda f:OV_D3
    dec a
    sta f:OV_D3
    bne @try
    sec                         ; every dynamic cell in use
    rts
@free:
    lda f:OV_D2
    inc a
    cmp #OBJDYN_N
    bcc @fw
    lda f:SprNSlots
@fw:
    sta f:OV_DYNNEXT
    lda f:OV_D1
    LBEQ @zero
    ; the pixels: id -> global cell -> its 128 bytes
    lda f:OV_CELLSP
    sta <T_P0
    sep #$20
.a8
    lda f:OV_CELLSP+2
    sta <T_P0+2
    rep #$20
.a16
    lda f:OV_D1
    dec a
    asl a
    tay
    lda [T_P0],y                ; the global id
    GCELL                       ; T_P1 = its table entry
    ldy #3
    lda [T_P1],y
    pha                         ; the colour mask
    lda f:OV_D2
    asl a
    tax
    pla
    sta f:Obj2DynMask,x
    lda [T_P1]
    sta <T_P0
    ldy #2
    sep #$20
.a8
    lda [T_P1],y
    sta <T_P0+2
    rep #$20
.a16
    lda f:OV_D2
    xba
    lsr a                       ; d << 7
    clc
    adc #OBJDYN & $FFFF
    jsr Obj2CellFetch           ; the cell is PAGED: the S-CPU copies its 128 bytes to OBJDYN + d * 128 (the SA-1 never reads paged ROM)
    bra @bind
@zero:
    lda f:OV_D2
    asl a
    tax
    lda #$FFFE
    sta f:Obj2DynMask,x
    lda f:OV_D2
    xba
    lsr a
    tax
    ldy #0
    lda #0
@zl:
    sta f:OBJDYN,x
    inx
    inx
    iny
    iny
    cpy #128
    bcc @zl
@bind:
    ; bind it: the cell remembers its pattern cell, the directory names the cell
    lda f:OV_D2
    asl a
    tax
    lda f:OV_D0
    sta f:Obj2DynP,x
    lda f:OV_D0
    asl a
    tax
    lda f:OV_D2
    clc
    adc #OBJDYN_ID0
    sta f:OD_DIR,x
    OBJ_AGEN_BUMP
    lda f:OV_D2
    clc
    rts

; WHAT IT DOES: Has the S-CPU copy the 128 bytes of a PAGED ROM cell into BW-RAM and waits until it has (kernel_scpu_main.s SCpuIrq, ENGINE.md section 6: the SA-1 never reads paged ROM).
; The kernel IRQ is raised through SIV/SCNT; the S-CPU's copy takes about 0.4 ms, so a bind costs the SA-1 that long (a frame that binds many cells waits for each).
; Entry: 16-bit M and X; T_P0 the cell's far address (the paged form, from ObjGCells); A the destination's low word in bank $43. Exit: A changed; X, Y kept.
Obj2CellFetch:
.a16
.i16
    sta f:EngCellDst
    lda <T_P0
    sta f:EngCellSrc
    sep #$20
.a8
    lda <T_P0+2
    sta f:EngCellSrc+2
    lda #^OBJDYN
    sta f:EngCellDst+2
    lda #1
    sta f:EngCellReq
    rep #$20
.a16
    lda #.loword(SCpuIrq)
    sta f:$00220E               ; SIV: the S-CPU's IRQ vector while SCNT bit 6 is set
    sep #$20
.a8
    lda #$C0
    sta f:$002209               ; SCNT: bit 7 interrupts the S-CPU, bit 6 takes SIV as its vector
@wait:
    lda f:EngCellReq
    bne @wait
    rep #$20
.a16
    rts

; ---- forget everything dynamic (ObjSelectProfile) ------------------------------------------------------------------------------------------------------------------
; WHAT IT DOES: No dynamic cell, nothing dirty, no pending load-ahead, no object alive. Entry/Exit: 8-bit M and X; A, X changed.
Obj2DynReset:
.a8
.i8
    rep #$30
.a16
.i16
    lda #$FFFF
    ldx #0
@p:
    sta f:Obj2DynP,x
    inx
    inx
    cpx #OBJDYN_N*2
    bcc @p
    lda #0
    ldx #0
@d:
    sta f:Obj2DynDirty,x
    inx
    inx
    cpx #OBJDYN_N               ; (even: two bytes a store)
    bcc @d
    ldx #0
@q:
    sta f:OV_PEND,x
    inx
    inx
    cpx #64
    bcc @q
    sta f:OV_DYNNEXT
    sta f:SprNSlots             ; no native slots until SprSelectObj binds the profile's (obj_cells.s ObjSelectProfile, after this)
    sta f:OV_DNEW
    sta f:OV_ALIVE
    sta f:OV_NAHEAD
    sep #$30
.a8
.i8
    rts

; ---- VRAM-to-VRAM copy lists of the list channels (kind 3) ------------------------------------------------------------------------------------------------------
; @original (the copy step of RunListChannelXXXX, kind 3)
; WHAT IT DOES: One copy entry of a list channel's copy list, when it copies whole sprite pattern cells: the directory names the destination cells as the source cells
; (a copy of 64 words is a copy of the cell, whose pixels the directory does not hold). The cells are marked for the load-ahead (display on). An entry that is not whole cells
; at cell-aligned addresses is a background tile copy: nothing is done (bg_load's).
; Entry: zTemp00-01 the source word address, zTemp02-03 the destination word address, zTemp04 the count of words (1-255). Exit: C set when it did the copy, else clear; A, X, Y changed.
ObjCopyVram:
.a8
.i8
    rep #$30
.a16
.i16
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
    lda <$00
    sta f:OV_CPSRC
    lda <$02
    sta f:OV_CPDST
    lda <$04
    and #$00FF
    sta f:OV_CPN
    lda #0
    sta f:OV_D7                 ; the carry's answer: 1 once it is done
    lda f:OV_CPSRC
    ora f:OV_CPDST
    ora f:OV_CPN
    and #$003F
    LBNE @no
    lda f:OV_CPN
    LBEQ @no
    lda f:OV_CPSRC
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$01FF
    sta f:OV_D0                 ; the first source cell
    lda f:OV_CPDST
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$01FF
    sta f:OV_D1                 ; the first destination cell
    lda f:OV_CPN
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta f:OV_D2                 ; cells
    ; EngBlankAck: the display is off while a scene loads: no load-ahead is wanted then
    lda f:EngBlankAck
    and #$00FF
    sta f:OV_D3
@c:
    lda f:OV_D0
    asl a
    tax
    lda f:OD_DIR,x
    pha
    lda f:OV_D1
    asl a
    tax
    pla
    sta f:OD_DIR,x
    OBJ_AGEN_BUMP
    lda f:OV_D3
    bne @nop
    lda f:OV_D1
    jsr ObjPendBit
@nop:
    lda f:OV_D0
    inc a
    sta f:OV_D0
    lda f:OV_D1
    inc a
    sta f:OV_D1
    lda f:OV_D2
    dec a
    sta f:OV_D2
    bne @c
    lda #1
    sta f:OV_D7
@no:
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    lda f:OV_D7
    bne @done
    clc
    rts
@done:
    sec
    rts

; WHAT IT DOES: Sets the pending bit of pattern cell A (0-511) when it names a cell (id not 0). 16-bit M and X; A, X changed.
ObjPendBit:
.a16
.i16
    and #$01FF
    sta f:OV_D4
    asl a
    tax
    lda f:OD_DIR,x
    beq @out
    lda f:OV_D4
    lsr a
    lsr a
    lsr a
    tax                         ; the byte
    lda f:OV_D4
    and #$0007
    tay
    sep #$20
.a8
    lda #1
@sh:
    cpy #0
    beq @sd
    asl a
    dey
    bra @sh
@sd:
    ora f:OV_PEND,x
    sta f:OV_PEND,x
    rep #$20
.a16
@out:
    rts

; ---- the pixel writers: what the scene text and letters write into sprite pattern memory --------------------------------------------------------------------------------
; The scene 58/5A text lines ($7000-$7BFF = cells $1C0-$1EF), their five pattern rows ($7000), Maria's and Richter's continue letters ($6E00 = cell $1B8) are sprite cells whose
; pixels the game's routines write at run time (menu_scene.s / menu_continue.s write them as background tiles: obj2_NOTES.txt OPEN 4). These four are the writers for a
; sprite pattern cell, by the original's own word: the PC Engine's word i (0-63) of a cell is plane i >> 4, row i & 15; its HIGH byte is the left 8 pixels (the SNES left tile's byte),
; its LOW byte the right 8. The cell becomes dynamic; the sprite pass sends it when a frame draws it.
;   ObjVramWriteWord   A = low byte, X = high byte, zBiosCl-Ch = the word's VRAM address; the address steps on one (the video chip's auto-increment).
;   ObjVramReadWord    zBiosCl-Ch = the address; returns A = low byte, X = high byte; the address is not changed (a blank cell reads 0).
;   ObjVramWriteCell   zBiosCl-Ch = the cell's address (a multiple of $40), zTemp00-02 = the far pointer of 64 words (128 bytes, the PC Engine's form); the address steps on $40.
;   ObjVramClearCells  zBiosCl-Ch = the first cell's address, A = the number of cells (1-255); every word 0; the address steps on $40 a cell.
; All keep X and Y (except where they return X); zTemp00-05 are kept.
ObjVramWriteWord:
.a8
.i8
    sta f:OV_D6                 ; the low byte
    txa
    sta f:OV_D6+1               ; the high byte
    phy
    rep #$30
.a16
.i16
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
    lda <zBiosCl
    pha
    and #$003F
    sta f:OV_D5                 ; the word's index in its cell
    lda #1
    sta f:OV_DNEW
    lda <zBiosCl
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr Obj2DynBind
    bcs @skip
    jsr Obj2WordPlace           ; X = the dynamic cell's byte of the word's left tile
    sep #$20
.a8
    lda f:OV_D6+1
    sta f:OBJDYN,x
    lda f:OV_D6
    sta f:OBJDYN+32,x
    rep #$20
.a16
    jsr Obj2MarkDirty
@skip:
    lda #0
    sta f:OV_DNEW
    pla
    inc a
    sta <zBiosCl
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    ply
    lda f:OV_D6+1
    tax
    lda f:OV_D6
    rts

; WHAT IT DOES: X = the byte of the left tile in OBJDYN for the PC Engine word whose index in its cell is OV_D5 (0-63), of the dynamic cell OV_D2: d * 128 + (row & 8) * 8 +
; (row & 7) * 2 + (plane & 1) + (plane & 2) * 8, row = i & 15, plane = i >> 4. 16-bit M and X. Exit: X; A changed.
Obj2WordPlace:
.a16
.i16
    lda f:OV_D5
    and #$0008
    asl a
    asl a
    asl a
    sta f:OV_D7
    lda f:OV_D5
    and #$0007
    asl a
    clc
    adc f:OV_D7
    sta f:OV_D7
    lda f:OV_D5
    and #$0010
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc f:OV_D7
    sta f:OV_D7
    lda f:OV_D5
    and #$0020
    lsr a
    clc
    adc f:OV_D7
    sta f:OV_D7
    lda f:OV_D2
    xba
    lsr a
    clc
    adc f:OV_D7
    tax
    rts

; WHAT IT DOES: Whether a PC Engine word address is in sprite pattern memory that some sprite frame of the profile names: the cell (address / 64) has a bit in the profile's PH_PSETS.
; The glyph and text writers of menu_ use it to tell a sprite pattern place from a background tile place.
; Entry: A = the address low byte, X = its high byte. Exit: C clear a sprite pattern place, C set not. X and Y kept; zTemp00-02 kept.
ObjVramPatternPlace:
.a8
.i8
    sta f:OV_D6
    txa
    sta f:OV_D6+1
    phx
    phy
    rep #$30
.a16
.i16
    lda <$00
    pha
    lda <$02
    pha
    lda f:OV_PSETSP
    sta <$00
    sep #$20
.a8
    lda f:OV_PSETSP+2
    sta <$02
    rep #$20
.a16
    lda <$00
    sep #$20
.a8
    ora <$02
    rep #$20
.a16
    beq @no
    lda f:OV_D6
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$01FF
    asl a
    tay
    lda [$00],y
    bra @have
@no:
    lda #0
@have:
    sta f:OV_D7
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    ply
    plx
    lda f:OV_D7
    ora f:OV_D7+1
    beq @none
    clc
    rts
@none:
    sec
    rts

; WHAT IT DOES: ORs 16 consecutive words of sprite pattern memory from the glyph buffer (StageMaskBuffer) in one pass: what the glyph overlays do with 16 consecutive MenuTileOrLow
; calls (the word at zBiosCl-Ch and the 15 after it, which cross into the next cell when the first is index 49 or more of its cell), with the cell found once and marked dirty once, and no
; per-word bookkeeping: each word's place in the cell is a table lookup (Obj2PlaceTab).
; Entry: A = the mode: 0 the low bytes from the buffer's even bytes; 1 the high bytes from the odd bytes; 2 the low bytes from the odd bytes and the high bytes from the even bytes
; (word k takes the buffer's bytes 2k and 2k + 1). zBiosCl-Ch = the first word's address. Exit: the address is not stepped (the caller steps it 16); X, Y and zTemp00-05 kept.
ObjVramOrRun16:
.a8
.i8
    sta f:OV_D6
    phx
    phy
    rep #$30
.a16
.i16
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
    lda #1
    sta f:OV_DNEW
    lda <zBiosCl
    sta f:OV_D3                 ; the word's address
    and #$003F
    sta f:OV_D5                 ; its index in its cell
    lda f:OV_D3
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr Obj2DynBind
    LBCS @skip
    lda f:OV_D2
    xba
    lsr a
    sta f:OV_D4                 ; the dynamic cell's first byte
    ldy #0                      ; the buffer's byte index
    lda #16
    sta f:OV_D7                 ; words left
@w:
    lda f:OV_D5
    cmp #64
    bcc @in
    jsr Obj2MarkDirty           ; the cell is full: on to the next pattern cell
    lda f:OV_D3
    and #$FFC0
    clc
    adc #$0040
    sta f:OV_D3
    lda #0
    sta f:OV_D5
    lda f:OV_D3
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    phy
    jsr Obj2DynBind
    ply
    bcs @skip
    lda f:OV_D2
    xba
    lsr a
    sta f:OV_D4
@in:
    lda f:OV_D5
    asl a
    tax
    lda f:Obj2PlaceTab,x
    clc
    adc f:OV_D4
    tax
    sep #$20
.a8
    lda f:OV_D6
    beq @m0
    cmp #1
    beq @m1
    lda StageMaskBuffer,y
    ora f:OBJDYN,x
    sta f:OBJDYN,x
    lda StageMaskBuffer+1,y
    ora f:OBJDYN+32,x
    sta f:OBJDYN+32,x
    bra @adv
@m0:
    lda StageMaskBuffer,y
    ora f:OBJDYN+32,x
    sta f:OBJDYN+32,x
    bra @adv
@m1:
    lda StageMaskBuffer+1,y
    ora f:OBJDYN,x
    sta f:OBJDYN,x
@adv:
    rep #$20
.a16
    iny
    iny
    lda f:OV_D5
    inc a
    sta f:OV_D5
    lda f:OV_D7
    dec a
    sta f:OV_D7
    LBNE @w
    jsr Obj2MarkDirty
@skip:
    lda #0
    sta f:OV_DNEW
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    ply
    plx
    rts

; The place of word i (0-63) of a pattern cell in its dynamic cell's 128 bytes (the left tile's byte; the right tile's is 32 on): Obj2WordPlace's arithmetic, by table.
Obj2PlaceTab:
.repeat 64, I
    .word ((I & 8) << 3) + ((I & 7) << 1) + ((I & $10) >> 4) + ((I & $20) >> 1)
.endrepeat

; WHAT IT DOES: As ObjVramWriteWord, but ORs the low and high bytes into the word's (the glyph overlays draw a letter over what is there).
; Entry: A = low byte, X = high byte, zBiosCl-Ch = the address; the address steps on one. Exit: A, X as given.
ObjVramOrWord:
.a8
.i8
    sta f:OV_D6
    txa
    sta f:OV_D6+1
    phy
    rep #$30
.a16
.i16
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
    lda <zBiosCl
    pha
    and #$003F
    sta f:OV_D5
    lda #1
    sta f:OV_DNEW
    lda <zBiosCl
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr Obj2DynBind
    bcs @skip
    jsr Obj2WordPlace
    sep #$20
.a8
    lda f:OBJDYN,x
    ora f:OV_D6+1
    sta f:OBJDYN,x
    lda f:OBJDYN+32,x
    ora f:OV_D6
    sta f:OBJDYN+32,x
    rep #$20
.a16
    jsr Obj2MarkDirty
@skip:
    lda #0
    sta f:OV_DNEW
    pla
    inc a
    sta <zBiosCl
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    ply
    lda f:OV_D6+1
    tax
    lda f:OV_D6
    rts

; @original (VecSelectVramReadAddress / VecSelectVramData: the read of a word of a sprite pattern cell)
ObjVramReadWord:
.a8
.i8
    phy
    rep #$30
.a16
.i16
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
    lda <zBiosCl
    and #$003F
    sta f:OV_D5
    lda <zBiosCl
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$01FF
    sta f:OV_D0
    asl a
    tax
    lda f:OD_DIR,x
    sta f:OV_D1
    lda #0
    sta f:OV_D6                 ; the word read: 0
    lda f:OV_D1
    LBEQ @out
    cmp #OBJDYN_ID0
    bcc @rom
    sec
    sbc #OBJDYN_ID0
    sta f:OV_D2
    jsr Obj2WordPlace
    sep #$20
.a8
    lda f:OBJDYN+32,x
    sta f:OV_D6
    lda f:OBJDYN,x
    sta f:OV_D6+1
    rep #$20
.a16
    bra @out
@rom:
    lda f:OV_CELLSP
    sta <T_P0
    sep #$20
.a8
    lda f:OV_CELLSP+2
    sta <T_P0+2
    rep #$20
.a16
    lda f:OV_D1
    dec a
    asl a
    tay
    lda [T_P0],y
    GCELL
    lda [T_P1]
    sta <T_P0
    ldy #2
    sep #$20
.a8
    lda [T_P1],y
    sta <T_P0+2
    rep #$20
.a16
    lda #0
    sta f:OV_D2
    jsr Obj2WordPlace           ; X = the offset (with d = 0)
    phx
    lda #OBJSCR & $FFFF
    jsr Obj2CellFetch           ; the cell is PAGED: the S-CPU copies its 128 bytes to the scratch cell OBJSCR
    plx
    sep #$20
.a8
    lda f:OBJSCR,x
    sta f:OV_D6+1
    lda f:OBJSCR+32,x
    sta f:OV_D6
    rep #$20
.a16
@out:
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    ply
    lda f:OV_D6+1
    tax
    lda f:OV_D6
    rts

ObjVramWriteCell:
.a8
.i8
    phy
    rep #$30
.a16
.i16
    lda <$00
    sta f:OV_SRC
    sep #$20
.a8
    lda <$02
    sta f:OV_SRC+2
    rep #$20
.a16
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
    lda <zBiosCl
    pha
    lda #1
    sta f:OV_DNEW
    lda <zBiosCl
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr Obj2DynBind
    LBCS @skip
    lda f:OV_SRC
    sta <T_P0
    sep #$20
.a8
    lda f:OV_SRC+2
    sta <T_P0+2
    rep #$20
.a16
    lda #0
    sta f:OV_D5
@w:
    jsr Obj2WordPlace
    lda f:OV_D5
    asl a
    tay
    sep #$20
.a8
    lda [T_P0],y
    sta f:OBJDYN+32,x           ; the low byte: the right tile
    iny
    lda [T_P0],y
    sta f:OBJDYN,x              ; the high byte: the left tile
    rep #$20
.a16
    lda f:OV_D5
    inc a
    sta f:OV_D5
    cmp #64
    bcc @w
    jsr Obj2MarkDirty
@skip:
    lda #0
    sta f:OV_DNEW
    pla
    clc
    adc #$40
    sta <zBiosCl
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    ply
    rts

ObjVramClearCells:
.a8
.i8
    phy
    rep #$30
.a16
.i16
    and #$00FF
    sta f:OV_D6                 ; cells left
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
@c:
    lda #2
    sta f:OV_DNEW
    lda <zBiosCl
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr Obj2DynBind
    bcs @next
    lda f:OV_D2
    xba
    lsr a
    tax
    ldy #0
    lda #0
@z:
    sta f:OBJDYN,x
    inx
    inx
    iny
    iny
    cpy #128
    bcc @z
    jsr Obj2MarkDirty
@next:
    lda <zBiosCl
    clc
    adc #$40
    sta <zBiosCl
    lda f:OV_D6
    dec a
    sta f:OV_D6
    bne @c
    lda #0
    sta f:OV_DNEW
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    ply
    rts
