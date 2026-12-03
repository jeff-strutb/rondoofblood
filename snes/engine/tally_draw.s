; tally_draw: the stage-clear tally board's drawing halves (snes/engine/tally_NOTES.txt).
; The board is SPRITE pattern memory, not the background: TallyBoard clears video words $5000 (14 cells of $40 words), $5400 (12) and $5D80 (10) and the reveal writes
; into them, and the board's pieces are the sprite objects of spawn rows 5 to 7 (nothing in any stage's tile blocks names a tile there). A sprite pattern cell is 64 words:
; plane p (0-3) = words 16 p ... 16 p + 15, one word a pixel row, the HIGH byte the row's left 8 dots, the LOW byte its right 8. The reveal draws one plane (the shade, 0-3)
; of a cell at a time, so a cell's colour index builds up over four steps. The native cells are obj2_dyn.s's dynamic sprite cells: ObjVramReadWord / ObjVramWriteWord
; take the original's own word address in zBiosCl-Ch; the pictures are the tables of tools/snes/engine/tally_build.py (the same in every overlay that holds the tally).
; SA-1 code, snes/game/CONVENTIONS.md section 3 (entry D = $3000, DB = this file's bank, M = X = 1, `CALL Name`; exit M = X = 1).

.p816
.include "state.inc"
.include "bg_map.inc"

.export TallyCell12CF, TallyRevealDraw12CF, TallyCellWrite3CD, TallyCellWrite031F, TallyRevealWrite3CD, TallyRevealWrite031F, TallyClearCells

.segment "CODE"
.a8
.i8

.include "tally_draw_data.inc"

; The word address of the cell's rows is held in zBiosCl-Ch while the obj2 pixel routines run (their own address register); the routines here keep it as it was.

; WHAT IT DOES: The 8 rows of one small glyph into one byte of one plane's rows 8-15 of a sprite cell: row y's word at zBiosCl-Ch + y keeps the byte the cell does not fill
; (zTemp01 bit 0 clear: the glyph is the HIGH byte, the left 8 dots; set: the LOW byte, the right 8) and takes glyph byte y in the other.
; Entry: zBiosCl-Ch the first word's address, zTemp10-11 the glyph's 8 bytes (this file's bank), zTemp01 bit 0 the half. Exit: Y 8, Z and C set; zBiosCl-Ch as it was.
TallyCellRows:
.a8
.i8
    ldy #$00
@row:
    CALL ObjVramReadWord                        ; A the word's low byte, X its high byte; the address stays
    pha
    lda <zTemp01
    lsr a
    bcs @right
    lda (<zTemp10),y                            ; the left 8 dots: the high byte
    tax
    pla                                         ; the low byte as it was
    bra @put
@right:
    pla
    lda (<zTemp10),y                            ; the right 8 dots: the low byte (X the word's high byte, kept)
@put:
    CALL ObjVramWriteWord                       ; A low, X high; the address steps on one
    iny
    cpy #$08
    bne @row
    rts

; WHAT IT DOES: The 16 words of one big glyph (32 bytes at zTemp10-11: 16 high bytes, then 16 low bytes) to the 16 words at zBiosCl-Ch (one plane of a cell).
; Entry: zBiosCl-Ch the plane's first word, zTemp10-11 the glyph (this file's bank). Exit: Y 16, Z and C set; zBiosCl-Ch $10 on (as the video chip's address was).
TallyRevealWords:
.a8
.i8
    ldy #$00
@w:
    lda (<zTemp10),y                            ; the high byte: the left 8 dots
    tax
    phy
    tya
    clc
    adc #$10
    tay
    lda (<zTemp10),y                            ; the low byte
    ply
    CALL ObjVramWriteWord
    iny
    cpy #$10
    bne @w
    rts

; @original TallyCell12CF 6B:948E (and TallyCell3CD 03CF:22A, TallyCell031F 031F:41B, TallyCell152D: the other copies' code is the same; only 12CF's is ever loaded)
; WHAT IT DOES: Draws one board cell from index $0A up: A the cell's index, zTemp00 its value (the top two bits the shade, the low six the glyph + 1). The cell's place gives the
; sprite cell (rows of eight cells from $5000), and which byte it fills (the left 8 dots or the right); the 8 bytes of its glyph go into rows 8-15 of plane `shade` of the cell
; (video words $5008 + shade 16 + place), the other byte of each word written back as it was.
; HOW: the original's shifts of the cell number into zTemp01-02 and the word address; the loop of eight reads and writes is TallyCellRows (obj2's dynamic cell).
; Entry: A the cell's index ($0A-$3D), zTemp00 the cell's value. Exit: Y 8, Z set, C set; zTemp01-02 and zTemp10-11 changed (zTemp08-09 as the original leaves them are
; not kept: nothing reads them).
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
    sta <zTemp01                                ; u: bit 0 the byte, bits 1-2 the cell of four, bits 3-5 the group of four cells
    ; the word address: $5008 + shade 16 + (u >> 3) $100 + (u & 6) << 5
    lda <zBiosCl
    pha
    lda <zBiosCh
    pha
    rep #$20
.a16
    lda <zTemp01
    and #$00FF
    pha
    lsr a
    lsr a
    lsr a
    xba                                         ; (u >> 3) $100
    sta <zBiosCl
    pla
    and #$0006
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zBiosCl
    adc #$5008
    sta <zBiosCl
    lda <zTemp00
    and #$00C0                                  ; the shade: value bits 6-7
    lsr a
    lsr a
    clc
    adc <zBiosCl
    sta <zBiosCl
    ; the glyph: (value - 1) & $3F, 8 bytes each, in TallyGlyphSmall
    lda <zTemp00
    dec a
    and #$003F
    asl a
    asl a
    asl a
    clc
    adc #.loword(TallyGlyphSmall)
    sta <zTemp10
    sep #$20
.a8
    jsr TallyCellRows
    pla
    sta <zBiosCh
    pla
    sta <zBiosCl
    ldy #$08
    cpy #$08
    rts

; @original TallyRevealDraw12CF (the drawing half the converter split off TallyReveal12CF 6B:9403; TallyReveal3CD 03CF:19D has the same half)
; WHAT IT DOES: Draws the board cell X (zTemp00 its value before the shade step): a cell of the first ten columns as the whole 16-word glyph, a plane of the cell at sprite cell
; $5D80 + 64 X, the plane the shade picks (words $5D80 + 64 X + 16 shade); the others (index $0A and up) by TallyCell12CF.
; HOW: the original's dispatch on X & $3F; the glyph's 32 bytes are TallyGlyphBig + 32 ((value - 1) & $3F); the 16 writes are TallyRevealWords (obj2's dynamic cell).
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
    lda <zBiosCl
    pha
    lda <zBiosCh
    pha
    rep #$20
.a16
    txa
    and #$003F
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a                                       ; 64 X
    clc
    adc #$5D80
    sta <zBiosCl
    lda <zTemp00
    and #$00C0
    lsr a
    lsr a
    clc
    adc <zBiosCl
    sta <zBiosCl                                ; + 16 shade
    lda <zTemp00
    dec a
    and #$003F
    asl a
    asl a
    asl a
    asl a
    asl a                                       ; 32 g
    clc
    adc #.loword(TallyGlyphBig)
    sta <zTemp10
    sep #$20
.a8
    jsr TallyRevealWords
    pla
    sta <zBiosCh
    pla
    sta <zBiosCl
    ldy #$10
    cpy #$10
    rts

; ---- the other copies' halves: the tally of the programs that no read of the game loads (3CD's six copies, 031F's three): the same drawing from the cursor and the pointer the
; ---- converted code hands over, kept so that a name the converted files call exists and does what the original's half does.
; @original TallyCellWrite3CD (split off TallyCell3CD 03CF:22A; TallyCellWrite031F the 031F copy's)
; WHAT IT DOES: The cell's 8 glyph rows into the byte of the word the video chip is pointed at (SetVramAddresses3CD: the write cursor of bg_map), the other byte written
; back as it was; zTemp01 bit 0 picks the byte.
; Entry: the cursor at the first word, zTemp10-11 the original's glyph address ($BF54 + 8 g), zTemp01. Exit: as TallyCellRows.
TallyCellWrite3CD:
TallyCellWrite031F:
    lda <zBiosCl
    pha
    lda <zBiosCh
    pha
    rep #$20
.a16
    lda f:BGM_VARS+V_WR
    sta <zBiosCl
    lda <zTemp10
    sec
    sbc #$BF54
    and #$01FF
    clc
    adc #.loword(TallyGlyphSmall)
    sta <zTemp10
    sep #$20
.a8
    jsr TallyCellRows
    pla
    sta <zBiosCh
    pla
    sta <zBiosCl
    rts

; @original TallyRevealWrite3CD (split off TallyReveal3CD 03CF:19D; TallyRevealWrite031F the 031F copy's)
; WHAT IT DOES: 16 words of the glyph at zTemp10-11 into video memory at the address in X (low) and Y (high).
; Entry: X, Y the address, zTemp10-11 the original's glyph address ($C034 + 32 g). Exit: Y 16, Z and C set.
TallyRevealWrite3CD:
TallyRevealWrite031F:
    lda <zBiosCl
    pha
    lda <zBiosCh
    pha
    txa
    sta <zBiosCl
    tya
    sta <zBiosCh
    rep #$20
.a16
    lda <zTemp10
    sec
    sbc #$C034
    and #$07FF
    clc
    adc #.loword(TallyGlyphBig)
    sta <zTemp10
    sep #$20
.a8
    jsr TallyRevealWords
    pla
    sta <zBiosCh
    pla
    sta <zBiosCl
    rts

; @original (the pattern half of ClearVramBlocks12CF 12CF:671 / StageClearWords3CD 03CF:3F2 / StageClearWords152D 152F:3F7: bg_map_core.s keeps their map half)
; WHAT IT DOES: A blocks of $40 video words zero from the address in X (low) and Y (high), the addresses that are sprite pattern cells ($2000 and up: the board's $5000,
; $5400, $5D80 and the tens digits' $5440, $5540): each block is one dynamic cell made blank.
; Entry: A the blocks, X, Y the address. Exit: A, X, Y kept.
TallyClearCells:
.a8
.i8
    phx
    phy
    pha
    rep #$20
.a16
    lda <zBiosCl
    pha
    sep #$20
.a8
    stx <zBiosCl
    sty <zBiosCh
    lda $03,s                                   ; the blocks
    CALL ObjVramClearCells
    rep #$20
.a16
    pla
    sta <zBiosCl
    sep #$20
.a8
    pla
    ply
    plx
    rts
