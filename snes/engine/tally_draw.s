; tally_draw: the stage-clear tally board's drawing halves (snes/engine/tally_NOTES.txt).
; The board is SPRITE cells, not the background: 36 cells (board cell 0-13, 14-25, 26-35: the three runs of the original's pattern memory), drawn into by the reveal. A board
; cell is named by its number 0-35 and by the key TcKey gives (the sprite directory's index of that cell); no PC Engine word address exists here: the game says which board cell
; (0-35), which plane (the shade) and which rows, and the bytes go to the SNES cell's own byte offsets (TcOff, made below from the cell layout: the top two 8 x 8 tiles then
; the bottom two, two bitplane bytes a row; a plane's row is a left byte and, 32 on, a right byte). The cell is bound by obj2 (Obj2DynBind) and marked dirty for the sprite pass.
; The pictures are the tables of tools/snes/engine/tally_build.py (the same in every overlay that holds the tally).
; A small glyph is 8 bytes (one 8 x 8 picture), a big glyph 32 (16 left bytes, then 16 right bytes).
; SA-1 code, snes/game/CONVENTIONS.md section 3 (entry D = $3000, DB = this file's bank, M = X = 1, `CALL Name`; exit M = X = 1).

.p816
.include "state.inc"
.include "bg_map.inc"
.include "obj_defs.inc"

.export TallyCell12CF, TallyRevealDraw12CF, ClearVramBlocks12CF, StageClearWords152D, StageClearWords3CD, TallyClearCells
.export TcBind, TcBindKey, TcClearKeys, TcOff

.import Obj2DynBind, Obj2MarkDirty

V = BGM_VARS

.segment "CODE"
.a8
.i8

.include "tally_draw_data.inc"

; The sprite directory's key of each board cell: cells $140-$14D, $150-$15B, $176-$17F.
TcKey:
.repeat 14, I
    .word $140 + I
.endrepeat
.repeat 12, I
    .word $150 + I
.endrepeat
.repeat 10, I
    .word $176 + I
.endrepeat

; The byte of the cell's left tile for plane P row R (index P * 16 + R); the right tile's byte is 32 on.
TcOff:
.repeat 4, P
    .repeat 16, R
        .byte ((R & 8) * 8) + ((R & 7) * 2) + (P & 1) + ((P & 2) * 8)
    .endrepeat
.endrepeat

; (TcBindKey: the same with A the sprite directory's key itself, for the banner's cells.)
; WHAT IT DOES: Binds the board cell A (0-35) to a dynamic cell (a blank one when the cell has none and OV_DNEW says so).
; Entry: M16 X16, A the board cell, OV_DNEW 1 (a cell that is changed in part) or 2 (a cell that is written whole). Exit: C clear: X the dynamic cell's byte in OBJDYN (d * 128),
; the cell is marked dirty; C set: no cell. The direct page bytes $00-$05 are changed (the caller keeps them).
TcBind:
.a16
.i16
    asl a
    tax
    lda f:TcKey,x
TcBindKey:
.a16
.i16
    CALL Obj2DynBind
    bcs @none
    lda f:OV_D2
    xba
    lsr a
    tax
    CALL Obj2MarkDirty
    clc
    rts
@none:
    sec
    rts

; WHAT IT DOES FOR THE GAME: keeps zTemp00-05 and the mode word around a routine that binds a cell.
.macro TC_SAVE
    rep #$30
.a16
.i16
    lda <zTemp00
    pha
    lda <zTemp02
    pha
    lda <zTemp04
    pha
.endmacro
.macro TC_RESTORE
    rep #$30
.a16
.i16
    lda #0
    sta f:OV_DNEW
    pla
    sta <zTemp04
    pla
    sta <zTemp02
    pla
    sta <zTemp00
    sep #$30
.a8
.i8
.endmacro

; @original TallyCell12CF 6B:948E (and TallyCell3CD 03CF:22A, TallyCell031F 031F:41B, TallyCell152D: the other copies jump here)
; WHAT IT DOES: Draws one board cell from index $0A up: A the cell's index, zTemp00 its value (the top two bits the shade, the low six the glyph + 1). The cell's place gives the
; board cell and which of its two bytes it fills (the left 8 dots or the right); the 8 bytes of its glyph go into rows 8-15 of plane `shade` of that board cell.
; HOW: the original's shifts of the index into a place number u (bit 0 the byte, bits 1-2 the cell of four, bits 3-5 the group of four cells); board cell = (u >> 3) * 4 + (u >> 1 & 3).
; Entry: A the cell's index ($0A-$3D), zTemp00 the cell's value. Exit: Y 8, Z set, C set; zTemp01-03 and zTemp10-11 changed.
TallyCell12CF:
.a8
.i8
    sec
    sbc #$0A
    sta <zTemp01                                ; the cell's place number t = index - $0A
    lsr a
    and #$1C
    sta <zTemp02
    lda <zTemp01
    and #$04
    beq @a0
    lda <zTemp02
    ora #$20
    sta <zTemp02
@a0:
    lda <zTemp01
    and #$03
    ora <zTemp02
    sta <zTemp01                                ; u
    lsr a
    lsr a
    lsr a
    asl a
    asl a
    sta <zTemp02
    lda <zTemp01
    lsr a
    and #$03
    ora <zTemp02
    sta <zTemp02                                ; the board cell
    lda <zTemp01
    and #$01
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:V+V_S4                                ; the byte: 0 left, 32 right
    lda #$00
    sta f:V+V_S4+1
    lda <zTemp00
    and #$C0
    lsr a
    lsr a
    clc
    adc #$08                                    ; plane * 16 + row 8
    sta f:V+V_S2
    lda #$00
    sta f:V+V_S2+1
    lda <zTemp02
    sta f:V+V_S0
    lda #$00
    sta f:V+V_S0+1
    rep #$20
.a16
    lda <zTemp00
    dec a
    and #$003F
    asl a
    asl a
    asl a
    clc
    adc #.loword(TallyGlyphSmall)
    sta <zTemp10                                ; the glyph's 8 bytes
    sep #$20
.a8
    TC_SAVE
    lda #1
    sta f:OV_DNEW
    lda f:V+V_S0
    jsr TcBind
    bcs @skip
    txa
    sta f:V+V_S3
    ldy #$0000
@row:
    rep #$20
.a16
    tya
    clc
    adc f:V+V_S2
    tax
    sep #$20
.a8
    lda f:TcOff,x
    clc
    adc f:V+V_S4
    sta f:V+V_S5
    lda #$00
    sta f:V+V_S5+1
    rep #$20
.a16
    lda f:V+V_S3
    clc
    adc f:V+V_S5
    tax
    sep #$20
.a8
    lda (<zTemp10),y
    sta f:OBJDYN,x
    iny
    cpy #$0008
    bne @row
@skip:
    TC_RESTORE
    ldy #$08
    cpy #$08
    rts

; @original TallyRevealDraw12CF (the drawing half the converter split off TallyReveal12CF 6B:9403; TallyReveal3CD 03CF:19D has the same half)
; WHAT IT DOES: Draws the board cell X (zTemp00 its value before the shade step): a cell of the first ten columns as the whole 16-row glyph, a plane of board cell 26 + X, the
; plane the shade picks; the others (index $0A and up) by TallyCell12CF.
; HOW: the glyph's 32 bytes are TallyGlyphBig + 32 ((value - 1) & $3F): 16 left bytes, then 16 right bytes, one a row of the plane.
; Entry: X the cell ($00-$3D), zTemp00 the value. Exit: as TallyCell12CF for a cell from $0A; else Y 16, Z and C set.
TallyRevealDraw12CF:
.a8
.i8
    txa
    and #$3F
    cmp #$0A
    bcc @glyph
    jmp TallyCell12CF
@glyph:
    clc
    adc #26                                     ; the board cell
    sta f:V+V_S0
    lda #$00
    sta f:V+V_S0+1
    lda <zTemp00
    and #$C0
    lsr a
    lsr a
    sta f:V+V_S2                                ; plane * 16
    lda #$00
    sta f:V+V_S2+1
    rep #$20
.a16
    lda <zTemp00
    dec a
    and #$003F
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #.loword(TallyGlyphBig)
    sta <zTemp10
    sep #$20
.a8
    TC_SAVE
    lda #1
    sta f:OV_DNEW
    lda f:V+V_S0
    jsr TcBind
    bcs @skip
    txa
    sta f:V+V_S3
    ldy #$0000
@w:
    rep #$20
.a16
    tya
    clc
    adc f:V+V_S2
    tax
    sep #$20
.a8
    lda f:TcOff,x
    sta f:V+V_S5
    lda #$00
    sta f:V+V_S5+1
    rep #$20
.a16
    lda f:V+V_S3
    clc
    adc f:V+V_S5
    tax
    sep #$20
.a8
    lda (<zTemp10),y                            ; the left byte
    sta f:OBJDYN,x
    phy
    tya
    clc
    adc #$10
    tay
    lda (<zTemp10),y                            ; the right byte
    ply
    sta f:OBJDYN+32,x
    iny
    cpy #$0010
    bne @w
@skip:
    TC_RESTORE
    ldy #$10
    cpy #$10
    rts

; @original ClearVramBlocks12CF 12CF:671 (StageClearWords152D 152F:3F7 and StageClearWords3CD 03CF:3F2 are its copies)
; WHAT IT DOES: Clears A board cells from board cell X (0-35): each is one dynamic cell made blank. (The original's pattern address of the first cell was in X, Y; the board
; is 36 cells: the callers name the cell, 0 / 14 / 26 the runs' first cells, 15 and 19 the tens digits' cells.)
; Entry: A the number of cells, X the first board cell. Exit: A, X, Y kept.
ClearVramBlocks12CF:
StageClearWords152D:
StageClearWords3CD:
TallyClearCells:
    phx
    phy
    pha
    sta f:V+V_S2                                ; the count (low byte; the high byte is cleared below)
    lda #$00
    sta f:V+V_S2+1
    txa
    sta f:V+V_S0
    lda #$00
    sta f:V+V_S0+1
    TC_SAVE
@c:
    lda #2
    sta f:OV_DNEW
    lda f:V+V_S0
    jsr TcBind
    bcs @next
    lda #0
    ldy #0
@z:
    sta f:OBJDYN,x
    inx
    inx
    iny
    iny
    cpy #128
    bcc @z
@next:
    lda f:V+V_S0
    inc a
    sta f:V+V_S0
    lda f:V+V_S2
    dec a
    sta f:V+V_S2
    bne @c
    TC_RESTORE
    pla
    ply
    plx
    rts

; WHAT IT DOES: Blanks A sprite cells whose keys run from X (a key below $100: the banner's cells $30-$3F), each a blank dynamic cell.
; Entry: M8 X8, A the number of cells, X the first key. Exit: A, X, Y kept.
TcClearKeys:
    phx
    phy
    pha
    sta f:V+V_S2
    lda #$00
    sta f:V+V_S2+1
    txa
    sta f:V+V_S0
    lda #$00
    sta f:V+V_S0+1
    TC_SAVE
@c:
    lda #2
    sta f:OV_DNEW
    lda f:V+V_S0
    jsr TcBindKey
    bcs @next
    lda #0
    ldy #0
@z:
    sta f:OBJDYN,x
    inx
    inx
    iny
    iny
    cpy #128
    bcc @z
@next:
    lda f:V+V_S0
    inc a
    sta f:V+V_S0
    lda f:V+V_S2
    dec a
    sta f:V+V_S2
    bne @c
    TC_RESTORE
    pla
    ply
    plx
    rts
