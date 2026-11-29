; sprites.s -- the sprite table writer's hardware acts, native (native.py, SPLICES): its logic (the object walk, each
; object's frame and parts, the screen tests) stays the game's translated code, which builds each sprite table entry
; in zp $00-$07 as the original does; these put it into the SNES's OAM.
;
; The entry (layer_draw.s, EmitObjectSprites): $07/$06 Y + 64, $05/$04 X + 32, $03/$02 the pattern word (the 16 x
; 16 cell in bits 1-10), $01 the attribute's low byte (palette in bits 0-3, bit 7 in front of the background),
; $00 its high byte (bit 0 32 wide, bits 4-5 the height 16/32/64, bit 3 the horizontal flip, bit 7 the vertical).
;
; The SNES's objects are 16 x 16 and 32 x 32 (OBSEL $62, scpu.s; CENSUS.md: the pair that builds all six PC
; Engine shapes). A 16-wide sprite is 16 x 16 objects down its height; a 32-wide one 32 x 32 objects (two for 32 x
; 64), or two 16 x 16 side by side for 32 x 16. OAM Y is the PC Engine's line less one: the SNES draws an object
; from the line after its Y.
;
; Each finished table goes up whole (ruling 3: the OAM never shows a cell not uploaded yet). The tables are built in
; two OAM buffers by turns, each with its own sprite colours (SprCg); at the table's end (NativeSatDone, where the
; original starts the VDC's SAT DMA) its buffer, the cell uploads it needs (PendMark: the upload count at its end)
; and its frame (PendSpr) are handed to the S-CPU (OamSeq). In a vertical blank where the uploads up to the mark are
; done, the S-CPU moves that OAM and its 256 colours (scpu.s, OamPart) and says which table is shown (ShownSpr).
;
; Cell slots: 128 slots of a 16 x 16 cell in the 512 object tiles (32 quads of four, a 32 x 32 object's). A cell
; keeps its slot while it is used. A slot is free when neither the table being built, nor the last one finished
; (the one the S-CPU shows next), nor the one on screen uses it (SlotUse, ShownUse), so an upload never changes a cell
; a shown or pending table draws; free slots last used more than three tables ago are taken first. With none free the
; SA-1 waits for the S-CPU to show the last table finished; a 32 x 32 sprite with no quad free and nothing to wait for
; is drawn as four 16 x 16 objects.
;
; Sprite palettes: a PC Engine palette keeps its SNES palette while used. A table with more than eight (the prologue
; has nine in two frames: CENSUS.md) merges each extra one into a SNES palette whose colours agree with it on every
; index both use (the indices from the cells drawn: ncart.py CELL_MASKS), so every pixel shows the original's
; colour; the extra palette's colours fill the indices only it uses. No agreeing palette: the SA-1 stops ($FFF4).

.p816
.smart -
.include "native.inc"
.include "ram.inc"

.export NativeSatOpen, NativeSatEntry, NativeSatClear, NativeSatDone

ObjPal  = $421200               ; 128: each OAM object's PC Engine palette
ObjCell = $421280               ; 128 x 2: each OAM object's first PC Engine cell, bit 15 a 32 x 32 object's
ObjHi   = $421480               ; 128: each OAM object's high-table bits (bit 0 X's ninth, bit 1 32 x 32)
SlotMask = $421380              ; 8 x 2: the colour indices each SNES palette's colours serve this table (merge)
SPRBANK = SprCg & $FF0000
.import CELL_MASKS, VLISTS_BANK, SPRPLAN ; SPRPLAN: tools/snes/spriteplan.py's loads (ncart.py) ; ncart.py (layout.py): 2 bytes for each 64 of the VRAM lists' blob; its first bank
; the sprite writer's own variables: a direct page in I-RAM (SprDP; D is SprDP inside the routines below, set by the
; entries from the game: NativeSatOpen, NativeSatEntry, NativeSatDone)
SprDP   = $0400
OamIdx  = $00
SX      = $02
SY      = $04
SCell   = $06
SAttr   = $08
SBig    = $09
SH      = $0A
SFl     = $0C
SlotTmp = $0E
SlotTmp2= $10
CellTmp = $12
QuadCell= $14
QuadSlot= $16
PalQ    = $18
PalP    = $1A
PalN    = $1C
OamW    = $1E
PalOver = $20
SPal    = $22
MI2     = $24
Cand    = $26
MI3     = $28
MQ      = $2A
MP      = $2C
MSlot   = $2E
MI      = $30
MBuf    = $32
TableOn = $34
MSnes   = $36
MSh     = $38
OamHigh = $3C
PT      = $40
FlatLine = $42                  ; the first SNES line sprite palette 0 is flat on ($FFFF none: raster.s RasterFlatLine)
FlatSlot = $44                  ; the SNES palette of the flat colours this table ($FF none yet)
Ovl     = $46                   ; 1: an object of the flat overlay (as given); 2: and its slot is OvlSlot
OvlSlot = $48
ClipNext = $4A                  ; the next clip buffer (0-15)
ClipSrc = $4C                   ; 3: a cell's graphics (ClipCell)
ClipRows = $50                  ; the top rows of the overlay piece above the flat line
ClipFlip = $52                  ; $0F: the object flipped down
CgVer   = $54                   ; the sprite colours' version: one on whenever a table's differ from the last's
NoQueue = $56                   ; 1: TakeSlot queues nothing (SlotQuad queues the quad's cells together)
Win     = $58                   ; the window the slot routines work on (SetWin): 0 A, 1 B
WOffC   = $5A                   ; 512 Win: CellSlotW's
WOffS   = $5C                   ; 256 Win: SlotCellW's
WOffF   = $5E                   ; 128 Win: SlotFrameW's
WOffU   = $60                   ; 16 Win: SlotUseW's and ShownUseW's
WVram   = $62                   ; $2000 Win: the window's VRAM
Need    = $64                   ; the windows a piece needs: 1 A, 2 B, 3 both (PieceNeed)
MBuf32  = $66                   ; 32 x this table's buffer (its SlotUseW)
QHit    = $68                   ; the windows a quad is in already (QuadHit)
QHitSlot = $6A
QNew    = $6C                   ; the quad's cells new to their slots (QuadTake)
CandV   = $6E                   ; how little the candidate slot is to prefer (SlotFree)
KeyOk   = $70                   ; the windows whose KeyW this table has built (bit 0 A, bit 1 B: BuildKeys)
KI      = $72                   ; BuildKeys: the SlotUseW byte
KM      = $74                   ; BuildKeys: its busy bits (16-bit, the high byte 0)
KSpr    = $76                   ; BuildKeys: SprFrame
KBest   = $78                   ; FreeScan: the best key so far (8-bit)
KBestS  = $7A                   ; FreeScan: its slot
PlanOn  = $7C                   ; the plan (PlanStep): 1 once a table in game mode $05 has been seen
PlanG   = $7E                   ; this table's game frame, zFrameTick unwrapped from the stage's first
PlanLast = $80                  ; zFrameTick at the last table
PlanIdx = $82                   ; the next load's place in SPRPLAN (bytes)
PlanC   = $84                   ; the load's cell | window B << 15
PlanV   = $86                   ; the cell it replaces ($FFFF none)
QHitTmp = $94                   ; OtherUses: the slot
Placed  = $8C                   ; EmitCell: 1 when its caller made its bounds and flat tests
TallY   = $8E                   ; SatEntry's 16-wide path: the sprite's Y, its cell, its last piece's cell offset
TallC   = $90
TallF   = $92
AltBase = $8A                   ; Rehome: this window's AltSlot (its low 16 bits)
AltSlotA = $420200              ; 512, by cell: the slot it had before its last, window A (Rehome; bit 7 and garbage:
AltSlotB = $420D00              ; checked before use), window B
PoolSnapAt = $88                ; diagnosis (SatDone): the next pool cell snapshot's place in bank $43
PLAN_AHEAD = 1                  ; the run's game frame at a table's end is the cart's plus 1 (measured: SAT-matched
                                ; tables at cart g 855-2391 equal the run's at g + 1): loads up to it are due
KeyW    = $420C00               ; 2 x 128, by window: each slot's key for the free slot searches (FreeScan): $FF
                                ; empty, 0 busy (used by this table, the last finished or the one on screen), else
                                ; the tables since its last use (1-254: the more, the better)
SPLIT   = 160                   ; window B from this picture row down (scpu.s: the line interrupt switches OBSEL)
.macro DCOUNT n
.ifdef DIAG
    php
    rep #$20
    pha
    lda f:$421710 + 2 * n
    inc a
    sta f:$421710 + 2 * n
    pla
    plp
.endif
.endmacro
; diagnosis (nsat.py reads them from a BW-RAM dump): the sprite table's entries as the PC Engine's SAT would hold them
VSatLog = $420000               ; 64 x 8: this table's entries so far (zp $00-$07 at each NativeSatEntry)
VSatN   = $420F00               ; 2: entries so far
ClipMark = $421780              ; 16 x 2: the upload count each clip buffer's upload is done at
ClipBuf = $425000               ; 16 x 256: row-clipped copies of cells for the flat overlay (FlatOverlay), each as the
                                ; lists' cells are (quad rows): its top half, and 128 bytes on its bottom half
CLIPBANK = ClipBuf & $FF0000
FLAT_COLOUR = $7C00             ; the PC Engine's $007 (blue 7) as the SNES's
CELL_LIST = 128                 ; the ready list's entries (native.inc CellUpList)
RasterFlatLineAt = RasterPal    ; raster.s RasterFlatLine (16-bit)
VSatDone = $423000              ; 4 x $800, by SprFrame AND 3: the whole tables' entries (64 x 8), at + $200 its OAM, at
                                ; + $420 each object's cell and its graphics then (5 bytes: cell, CellSrc), at
                                ; + $700 its entries' count (2) and SprFrame (2)
VTabLog = $421500               ; 64 x 4 by SprFrame AND 63: uploads the table queued (2), NmiCount at its hand-over
VShownLog = $421600             ; 64 x 2 by SprFrame AND 63: NmiCount when the S-CPU showed it (scpu.s)

; The sprite writer has its own bank ($C3: cart.cfg SPRBANK); the game's code and frame.s call it through these.
.segment "GAME"
.a8
.i8
NativeSatOpen:
    jsl SatOpenFar
    rts
NativeSatEntry:
    jsl SatEntryFar
    rts
NativeSatClear:
    jsl SatClearFar
    rts
NativeSatDone:
    jsl SatDoneFar
    rts

.segment "SPRBANK"
.a8
.i8
SatOpenFar:
    jsr SatOpen
    rtl
SatEntryFar:
    jsr SatEntry
    rtl
SatClearFar:
    jsr SatClear
    rtl
SatDoneFar:
    jsr SatDone
    rtl

.a8
.i8

; jsr VecSelectVdcControl, st2 #0, jsr VecSelectVramWriteAddress, st1 #0, st2 #$10, jsr VecSelectVramData: the
; table opened at its first entry. Exit: A 2 (the data port's number), zVdcReg 2.
.a8
.i8
SatOpen:
    phd
    pea SprDP
    pld
    lda #$00                    ; diagnosis: the entries this table gets, as the PC Engine's SAT would hold them
    sta f:VSatN
    sta f:VSatN+1
    lda f:SprFrame              ; a new frame for the cell slots and sprite palettes
    inc a
    sta f:SprFrame
    lda #$01
    sta z:TableOn
    rep #$20
    .a16
    lda #$0000
    sta z:OamIdx
    sta z:PalOver
    sta z:Ovl
    dec a
    sta z:Win                   ; no window set yet (SetWin)
    stz z:KeyOk                 ; no free slot keys for this table yet
    lda #$00FF
    sta z:FlatSlot
.ifdef FLATTEST
    lda #FLATTEST               ; a test build (ncart.py --flattest LINE): the flat line forced
.else
    lda f:RasterFlatLineAt      ; where sprite palette 0 is flat this frame (raster.s, set before the sprite writer)
.endif
    sta z:FlatLine
    lda f:OamSeq                ; this table's buffer: the other one from the last handed over
    inc a
    and #$0001
    sta z:MBuf
    beq :+
    lda #$0220
:   sta z:OamW
    lda z:MBuf                  ; 32 x the buffer
    xba
    lsr a
    lsr a
    lsr a
    sta z:MBuf32
    ; the slots the table on screen uses (ShownUseW): the S-CPU shows only the last table finished, so the shown
    ; one is that (the other buffer's, whose SlotUseW stands: none here), or this buffer's last (kept here before
    ; this table takes its SlotUseW), or one older, kept when its buffer was taken (X 8-bit here)
    sep #$20
    .a8
    lda z:MBuf
    eor #$01
    tax
    lda f:ShownSpr
    cmp f:PendSpr,x
    bne @notother
    rep #$20                    ; the other buffer's: protected by its SlotUseW
    .a16
    ldx #$00
    lda #$0000
@sz:
    sta f:ShownUseW,x
    inx
    inx
    cpx #32
    bne @sz
    bra @shown
@notother:
    .a8
    ldx z:MBuf
    cmp f:PendSpr,x
    rep #$20
    .a16
    bne @shown                  ; an older one's: kept as it was
    ldx z:MBuf32                ; this buffer's last: kept
@sc:
    lda f:SlotUseW,x
    pha
    txa
    sec
    sbc z:MBuf32
    tax
    pla
    sta f:ShownUseW,x
    txa
    clc
    adc z:MBuf32
    tax
    inx
    inx
    txa
    sec
    sbc z:MBuf32
    cmp #32
    bne @sc
@shown:
    ; this table's slots used, in both windows: none yet
    ldx z:MBuf32
    lda #$0000
    ldy #16
:   sta f:SlotUseW,x
    inx
    inx
    dey
    bne :-
    sep #$20
    .a8
    pld
    lda #$02
    sta z:zVdcReg
    rts

; ldy #7, then the eight bytes $2007 down to $2000 to the data port: one entry. Exit: A zp $00, Y $FF, N 1, Z 0;
; X kept.
.a8
.i8
SatEntry:
    phx
    phd
    pea SprDP
    pld
    rep #$30
    .a16
    .i16
.ifdef DIAG
    lda f:VSatN                 ; diagnosis: the entry (zp $00-$07) into VSatLog
    cmp #64
    bcs :+
    asl a
    asl a
    asl a
    tax
    lda f:$000000
    sta f:VSatLog,x
    lda f:$000002
    sta f:VSatLog+2,x
    lda f:$000004
    sta f:VSatLog+4,x
    lda f:$000006
    sta f:VSatLog+6,x
    lda f:VSatN
    inc a
    sta f:VSatN
:
.endif
    lda f:$000006                   ; Y + 64, high byte first in zp
    xba
    sec
    sbc #64
    sta z:SY
    lda f:$000004
    xba
    sec
    sbc #32
    sta z:SX
    lda f:$000002
    xba
    lsr a
    and #$03FF
    sta z:SCell
    sep #$20
    .a8
    lda f:$000000
    sta z:SFl
    ; OAM attribute: V flip bit 7, H flip bit 6, priority 2 (in front of BG1) or 1 (behind), the SNES sprite
    ; palette the PC Engine's has this frame
    lda f:$000001
    jsr PalSlot
    asl a
    sta z:SAttr
    lda f:$000001
    bmi :+
    lda #$10
    bra :++
:   lda #$20
:   ora z:SAttr
    sta z:SAttr
    lda f:$000000
    and #$08
    beq :+
    lda #$40
    ora z:SAttr
    sta z:SAttr
:   lda f:$000000
    bpl :+
    lda #$80
    ora z:SAttr
    sta z:SAttr
:   ; the height
    rep #$20
    .a16
    lda z:SFl
    and #$0030
    beq @h16
    cmp #$0010
    beq @h32
    lda #64
    bra @hset
@h16:
    lda #16
    bra @hset
@h32:
    lda #32
@hset:
    sta z:SH
    sep #$20
    .a8
    lda z:SFl
    and #$01
    beq :+
    jmp @wide
:   ; 16 wide: 16 x 16 pieces down the height, cells c, c+2, c+4, c+6 (the height's low cell bits ignored)
    lda #$00
    sta z:SBig
    rep #$20
    .a16
    lda z:SH
    cmp #16
    beq :++
    cmp #32
    bne :+
    lda z:SCell
    and #$FFFD                  ; 32 tall: bit 1 ignored
    sta z:SCell
    bra :++
:   lda z:SCell
    and #$FFF9                  ; 64 tall: bits 1-2 ignored
    sta z:SCell
:   lda z:FlatLine              ; sprite palette 0 flattened on the picture: each piece as before (EmitCell)
    cmp #224
    bcs @tallfast
    lda z:Ovl
    bne @tallfast
    lda z:SPal
    and #$00FF
.ifdef FLATPAL
    cmp #FLATPAL
.endif
    bne @tallfast
    ldx #$0000                  ; the piece's offset down
@tall:
    jsr Piece16Tall
    txa
    clc
    adc #16
    tax
    cpx z:SH
    bcc @tall
    brl @out
@tallfast:
    ; the sprite's tests once (EmitCell's X bounds and flat test), then each piece's Y bounds and OAM room here and
    ; the rest of EmitCell from its slot (Placed): the same objects as piece by piece
    lda z:SX
    cmp #256
    bpl @tallout
    cmp #$FFE0
    bmi @tallout
    lda z:SY
    sta z:TallY
    lda z:SCell
    sta z:TallC
    lda z:SH
    lsr a
    lsr a
    lsr a
    sec
    sbc #2
    sta z:TallF                 ; the last piece's cell offset (2 x pieces - 2)
    lda #$0001
    sta z:Placed
    ldx #$0000                  ; the piece's offset down; PT 2 x (X / 16)
@tf:
    txa
    clc
    adc z:TallY
    cmp #224
    bpl @tfnext                 ; below the picture
    cmp #$FFE0
    bmi @tfnext                 ; above it by more than an object
    sta z:SY
    lda z:OamIdx
    cmp #128
    bcs @tfdone
    txa
    lsr a
    lsr a
    lsr a                       ; 2 x (X / 16)
    sta z:PT
    lda z:SAttr
    and #$0080
    beq :+
    lda z:TallF
    sec
    sbc z:PT
    sta z:PT
:   lda z:TallC
    clc
    adc z:PT
    sta z:SCell
    jsr EmitCell
@tfnext:
    txa
    clc
    adc #16
    tax
    cpx z:SH
    bcc @tf
@tfdone:
    stz z:Placed
    lda z:TallY
    sta z:SY
    lda z:TallC
    sta z:SCell
@tallout:
    brl @out
@wide:
    rep #$20
    .a16
    lda z:SCell
    and #$FFFE                  ; 32 wide: bit 0 ignored
    sta z:SCell
    lda z:SH
    cmp #16
    bne @big
    ; 32 x 16: two 16 x 16, c and c+1 (swapped when flipped)
    sep #$20
    .a8
    lda #$00
    sta z:SBig
    rep #$20
    .a16
    lda z:SAttr
    and #$0040
    beq :+
    lda z:SX
    clc
    adc #16
    sta z:SX
    jsr EmitCell
    lda z:SX
    sec
    sbc #16
    sta z:SX
    inc z:SCell
    jsr EmitCell
    brl @out
:   jsr EmitCell
    lda z:SX
    clc
    adc #16
    sta z:SX
    inc z:SCell
    jsr EmitCell
    brl @out
@big:
    ; 32 x 32 (one) or 32 x 64 (two: c, c+4)
    sep #$20
    .a8
    lda #$01
    sta z:SBig
    rep #$20
    .a16
    lda z:SCell
    and #$FFFC
    sta z:SCell
    lda z:SH
    cmp #32
    bne :+
    jsr EmitCell
    brl @out
:   lda z:SCell
    and #$FFF8
    sta z:SCell
    lda z:SAttr
    and #$0080                  ; vertically flipped: the lower half first
    beq :+
    lda z:SCell
    clc
    adc #4
    sta z:SCell
    jsr EmitCell
    lda z:SY
    clc
    adc #32
    sta z:SY
    lda z:SCell
    sec
    sbc #4
    sta z:SCell
    jsr EmitCell
    brl @out
:   jsr EmitCell
    lda z:SY
    clc
    adc #32
    sta z:SY
    lda z:SCell
    clc
    adc #4
    sta z:SCell
    jsr EmitCell
@out:
    sep #$30
    .a8
    .i8
    pld
    plx
    lda z:$00
    ldy #$FF                    ; N 1, Z 0
    rts

; one 16 x 16 piece of a 16-wide sprite, X its offset down (0, 16, 32, 48); cell c + 2 (X / 16), counted from
; the bottom when vertically flipped. 16-bit.
.a8
.i8
Piece16Tall:
    .a16
    .i16
    phx
    lda z:SCell
    pha
    lda z:SY
    pha
    txa
    lsr a
    lsr a
    lsr a                       ; 2 x (X / 16)
    sta z:PT
    lda z:SAttr
    and #$0080
    beq :+
    lda z:SH                    ; flipped: the cell from the other end
    lsr a
    lsr a
    lsr a
    sec
    sbc #2
    sec
    sbc z:PT
    sta z:PT
:   lda z:SCell
    clc
    adc z:PT
    sta z:SCell
    txa
    clc
    adc z:SY
    sta z:SY
    jsr EmitCell
    pla
    sta z:SY
    pla
    sta z:SCell
    plx
    rts

; one object: SCell at SX, SY, SBig its size. Off the screen, or past 128 objects, nothing. 16-bit.
.a8
.i8
EmitCell:
    .a16
    .i16
    phx
    lda z:Placed                ; the caller made the bounds and flat tests (SatEntry's 16-wide path)
    beq :+
    jmp @plain
:   lda z:SY
    cmp #224
    bmi :+
    jmp @skip                   ; below the picture
:   cmp #$FFE0
    bpl :+
    jmp @skip                   ; above it by more than an object
:   lda z:SX
    cmp #256
    bmi :+
    jmp @skip
:   cmp #$FFE0
    bpl :+
    jmp @skip
:   lda z:OamIdx
    cmp #128
    bcc :+
    jmp @skip
:   lda z:FlatLine              ; sprite palette 0 below the flat line (the raster effects 8, 14, 23, 25, 29)
    cmp #224
    bcs @plain                  ; no flat line on the picture
    lda z:Ovl
    bne @plain
    lda z:SPal
    and #$00FF
.ifdef FLATPAL
    cmp #FLATPAL                ; a test build: another palette flattened in place of 0
.endif
    bne @plain
    lda z:SBig
    and #$00FF
    beq :+
    lda #16
:   clc
    adc #16
    adc z:SY                    ; the line below the object
    sec
    sbc z:FlatLine
    beq @plain
    bmi @plain                  ; wholly above the flat line
    lda z:SY
    sec
    sbc z:FlatLine
    bmi @cross
    ; wholly on or below it: in the flat colours
    jsr FlatSlotGet
    asl a
    sta z:MI2
    lda z:SAttr
    pha
    lda z:SPal
    pha
    sep #$20
    .a8
    lda z:SAttr
    and #$F1
    ora z:MI2
    sta z:SAttr
    lda #$10
    sta z:SPal
    rep #$20
    .a16
    jsr EmitCell
    pla
    sta z:SPal
    pla
    sta z:SAttr
    jmp @skip
@cross:
    jsr FlatOverlay             ; crossing it: its pieces from the line down, flat, in front of it
@plain:
    ; the cell's OAM slot (one 16 x 16 cell, or a 32 x 32 object's four in a quad) in the windows its rows need, its
    ; graphics queued for upload when the slot is new to it
    jsr PieceNeed
    lda z:Ovl
    cmp #$0002
    bne :+
    lda z:OvlSlot               ; a clipped copy's slot
    bra @tile
:   lda z:Need                  ; one window, the cell (or the quad) there unchanged: its slot used again inline
    cmp #$0003
    beq @slow
    lsr a
    lda z:SBig
    and #$00FF
    beq @fs
    bcc @fqb
    jsr FastQuadA
    bcc @tile
    bra @slow
@fqb:
    jsr FastQuadB
    bcc @tile
    bra @slow
@fs:
    bcc @fsb
    jsr FastSingleA
    bcc @tile
    bra @slow
@fsb:
    jsr FastSingleB
    bcc @tile
@slow:
    lda z:SBig
    and #$00FF
    beq @single
    lda z:SCell
    jsr SlotQuad
    bcc @tile
    jsr EmitFour                ; no quad: four 16 x 16 objects
    jmp @skip
@single:
    lda z:SCell
    jsr SlotSingle
@tile:
    jsr SlotTile
    sta z:MI3                   ; the tile (its ninth bit the attribute's bit 0)
    lda z:OamIdx
    asl a
    asl a
    clc
    adc z:OamW
    tax                         ; OAM byte offset in this table's buffer
    lda z:SY                    ; Y (the SNES draws an object from the line after it) and X
    dec a
    xba
    and #$FF00
    sta z:MI2
    lda z:SX
    and #$00FF
    ora z:MI2
    sta f:OamBuf,x
    lda z:SAttr                 ; the tile and the attribute
    and #$00FF
    xba
    ora z:MI3
    sta f:OamBuf+2,x
    ldx z:OamIdx                ; what the table's end needs of the object: its PC Engine palette and cell
    sep #$20
    .a8
    lda z:SPal
    sta f:ObjPal,x
    rep #$20
    .a16
    txa
    asl a
    tax
    lda z:SBig
    and #$00FF
    beq :+
    lda #$8000
:   ora z:SCell
    sta f:ObjCell,x
    ; the object's two high-table bits, X's ninth and the size (the table's end packs them: SatDone)
    ldx z:OamIdx
    lda z:SX
    xba
    and #$0001                  ; X's ninth bit
    sta z:MI2
    lda z:SBig
    and #$0001
    asl a                       ; + 2 if 32 x 32
    ora z:MI2
    sep #$20
    .a8
    sta f:ObjHi,x
    rep #$20
    .a16
    lda z:OamIdx
    inc a
    sta z:OamIdx
@skip:
    plx
    rts

; a 32 x 32 sprite with no quad free: its cells c, c+1 over c+2, c+3 as four 16 x 16 objects (the columns swapped when
; flipped across, the rows when flipped down). SX, SY, SCell and SBig as they came. 16-bit.
.a8
.i8
EmitFour:
    .a16
    .i16
    lda z:SX
    pha
    lda z:SY
    pha
    lda z:SCell
    pha
    sep #$20
    .a8
    lda #$00
    sta z:SBig
    rep #$20
    .a16
    ldy #$0000
@one:
    tya                         ; piece y: column y AND 1, row y >> 1; on the screen flipped as the object is
    and #$0001
    sta z:CellTmp
    lda z:SAttr
    and #$0040
    beq :+
    lda z:CellTmp
    eor #$0001
    sta z:CellTmp
:   lda z:CellTmp
    asl a
    asl a
    asl a
    asl a
    clc
    adc 5,s
    sta z:SX
    tya
    lsr a
    sta z:CellTmp
    lda z:SAttr
    and #$0080
    beq :+
    lda z:CellTmp
    eor #$0001
    sta z:CellTmp
:   lda z:CellTmp
    asl a
    asl a
    asl a
    asl a
    clc
    adc 3,s
    sta z:SY
    tya
    clc
    adc 1,s
    sta z:SCell
    phy
    jsr EmitCell
    ply
    iny
    cpy #$0004
    bne @one
    pla
    sta z:SCell
    pla
    sta z:SY
    pla
    sta z:SX
    sep #$20
    .a8
    lda #$01
    sta z:SBig
    rep #$20
    .a16
    rts

; ------------------------------------------------------------------------------------------- the cell slots

; A (16-bit): a slot -> its first tile: 4 (q AND 3) + 64 (q >> 2) + 2 (s AND 1) + 32 (s >> 1 AND 1). 16-bit.
SlotTile:
    .a16
    .i16
    asl a
    tax
    lda f:SlotTileTab,x
    rts

; diagnosis: the SA-1's waits for the S-CPU in lines, by kind (X 0: a table shown, 2: room in the upload ring), at
; VWait. WaitStart: 8-bit A, kept; WaitEnd: 16-bit A, X the kind.
WaitStart:
    .a8
    pha
    lda f:$002302               ; latch
    lda f:$002305
    sta f:VWaitT+1
    lda f:$002304
    sta f:VWaitT
    pla
    rts
WaitEnd:
    .a16
    .i16
    sep #$20
    .a8
    lda f:$002302
    lda f:$002305
    xba
    lda f:$002304
    rep #$20
    .a16
    and #$01FF
    sec
    sbc f:VWaitT
    bpl :+
    clc
    adc #262
:   clc
    adc f:VWait,x
    sta f:VWait,x
    rts
VWaitT = $421704
VWait  = $421700                ; 2 x 2: lines waited for a table shown, for room in the ring (diagnosis)

Bit8T:
    .byte $01, $02, $04, $08, $10, $20, $40, $80
HiBits:                         ; by 4 x (OAM index AND 3) + bits: the bits in their place in the high table byte
    .byte $00, $01, $02, $03, $00, $04, $08, $0C, $00, $10, $20, $30, $00, $40, $80, $C0
HiMask:
    .byte $FC, $F3, $CF, $3F
SlotTileTab:                    ; by slot: its first tile, 4 (q AND 3) + 64 (q >> 2) + 2 (s AND 1) + 32 (s >> 1 AND 1)
.repeat 128, sl
    .word 4 * ((sl >> 2) & 3) + 64 * (sl >> 4) + 2 * (sl & 1) + 32 * ((sl >> 1) & 1)
.endrepeat

; ------------------------------------------------------------------------------------------- the plan
; The prologue's cell loads planned at build time (tools/snes/spriteplan.py; PLAN.md 5.1.5, 2b): at each table's end
; (after its hand-over, so its upload mark does not include them),
; this table's game frame (zFrameTick unwrapped from the first table in game mode $05) and the loads whose g (the
; run's) is at most it plus PLAN_AHEAD, each into the slot of the cell it replaces when that holds it and nothing shown,
; finished or being built uses it (SlotFree), into the first free slot when it replaces none; else none (the cell then
; comes on demand when drawn). 16-bit A, X, Y; D SprDP.
PlanStep:
    .a16
    .i16
    sep #$20
    .a8
    lda f:$000000 + zGameMode
    cmp #$05
    beq :+
    stz z:PlanOn                ; not the stage: the plan waits for its first frame
    rep #$20
    .a16
    rts
:   .a8
    lda z:PlanOn
    bne :+
    inc z:PlanOn                ; the stage's first table: g 0
    lda f:$000000 + zFrameTick
    sta z:PlanLast
    rep #$20
    .a16
    stz z:PlanG
    stz z:PlanIdx
    bra @due
:   .a8
    lda f:$000000 + zFrameTick
    sec
    sbc z:PlanLast              ; the game frames since the last table
    sta z:PlanV                 ; (as work)
    stz z:PlanV+1
    lda f:$000000 + zFrameTick
    sta z:PlanLast
    rep #$20
    .a16
    lda z:PlanV
    clc
    adc z:PlanG
    sta z:PlanG
@due:
    rep #$20
    .a16
@next:
    ldx z:PlanIdx
    lda f:SPRPLAN,x
    cmp #$FFFF
    beq @done
    sec
    sbc #PLAN_AHEAD
    bcc :+                      ; (g 0)
    cmp z:PlanG
    beq :+
    bcs @done                   ; not due yet
:   lda f:SPRPLAN+2,x
    sta z:PlanC
    lda f:SPRPLAN+4,x
    sta z:PlanV
    txa
    clc
    adc #6
    sta z:PlanIdx
    jsr PlanLoad
    bra @next
@done:
    rts

PlanLoad:
    .a16
    .i16
    lda z:PlanC                 ; its window
    asl a
    lda #$0000
    rol a
    jsr SetWin
    lda z:PlanC
    and #$03FF
    sta z:CellTmp
    jsr CellHit                 ; there already: nothing
    bcs :+
    rts
:   lda z:PlanV
    cmp #$FFFF
    beq @empty
    sta z:CellTmp               ; the slot of the cell it replaces, if that is there and free
    jsr CellHit
    bcs @no
    tax
    jsr SlotFree
    bcs @no
    stx z:SlotTmp
@take:
    DCOUNT 0
    lda z:PlanC
    and #$03FF
    sta z:CellTmp
    jmp TakeSlot                ; the cell's graphics queued; the slot this table's (UseSlot)
@empty:
    jsr FreeScan1               ; none replaced: the free slot SlotSingle would take
    bcs @no
    stx z:SlotTmp
    txa
    inc a
    and #$007F
    sta f:SlotCursor
    bra @take
@no:
    DCOUNT 1
    rts


; DCOUNT (diagnosis, BW-RAM $42:1710): 0 plan loads made, 1 plan loads not made, 2 new slots in one window (SlotSingle),
; 3 a slot taken in the other window for a piece on the split, 4 new slots in both windows, 5 a changed cell's slot
; left to the table on screen (Rehome), 6 its slot before taken back

;The common case inline (EmitCell): a piece needing one window whose cell, or 32 x 32 quad, is in its slot there
; unchanged (CellSlotW's bit 7 clear). Each does what SlotSingle or SlotQuad does then (CellHit, then HitUse or
; QuadUse: UseSlot on each slot), with the window's tables at constant offsets: C clear and A the slot (a quad's
; first); C set: not so, SlotSingle or SlotQuad decides. UseSlot's test (the slot used by this table already) is left
; out: it guards only SlotFrameW's store of the same SprFrame. 16-bit.
.macro USE_SLOTS w, mask
    sep #$20
    .a8
    lda f:SprFrame
    sta f:SlotFrameW + 128 * w,x
    lda #$00
    sta f:KeyW + 128 * w,x      ; busy for this table's searches
.if mask = 0
    lda f:SlotBitT,x
.endif
    sta z:MI2
    rep #$20
    .a16
    txa
    lsr a
    lsr a
    lsr a
    ora z:MBuf32
    tax
    sep #$20
    .a8
.if mask <> 0
    lda z:QuadSlot              ; the quad's four bits: $0F or $F0
    and #$04
    beq :+
    lda #$F0
    bra :++
:   lda #$0F
:
.else
    lda z:MI2
.endif
    ora f:SlotUseW + 16 * w,x
    sta f:SlotUseW + 16 * w,x
    rep #$20
    .a16
.endmacro

.macro FAST_SINGLE w
    .local miss
    .a16
    .i16
    lda z:SCell
    tax
    lda f:CellSlotW + 512 * w,x
    and #$00FF
    cmp #$0080
    bcs miss                    ; none ($FF), or its graphics changed (bit 7)
    sta z:SlotTmp
    asl a
    tax
    lda f:SlotCellW + 256 * w,x
    cmp z:SCell
    bne miss
    ldx z:SlotTmp
    USE_SLOTS w, 0
    lda z:SlotTmp
    clc
    rts
miss:
    sec
    rts
.endmacro

.macro FAST_QUAD w
    .local miss, hit
    .a16
    .i16
    lda z:SCell
    tax
    lda f:CellSlotW + 512 * w,x ; c's and c+1's slots: s, s + 1 (s a quad's first, bit 7 clear)
    bit #$0083
    bne miss
    sta z:MI2
    and #$00FF
    sta z:QuadSlot
    xba
    ora z:QuadSlot
    clc
    adc #$0100
    cmp z:MI2
    bne miss
    clc
    adc #$0202                  ; c + 2's and c + 3's: s + 2, s + 3
    cmp f:CellSlotW + 512 * w + 2,x
    bne miss
    lda z:QuadSlot
    asl a
    tax
    lda z:SCell                 ; each slot still its cell's
    cmp f:SlotCellW + 256 * w,x
    bne miss
    inc a
    cmp f:SlotCellW + 256 * w + 2,x
    bne miss
    inc a
    cmp f:SlotCellW + 256 * w + 4,x
    bne miss
    inc a
    cmp f:SlotCellW + 256 * w + 6,x
    beq hit
miss:
    sec
    rts
hit:
    ldx z:QuadSlot
    sep #$20
    .a8
    lda f:SprFrame
    sta f:SlotFrameW + 128 * w + 1,x
    sta f:SlotFrameW + 128 * w + 2,x
    sta f:SlotFrameW + 128 * w + 3,x
    lda #$00
    sta f:KeyW + 128 * w + 1,x
    sta f:KeyW + 128 * w + 2,x
    sta f:KeyW + 128 * w + 3,x
    rep #$20
    .a16
    USE_SLOTS w, 1
    lda z:QuadSlot
    clc
    rts
.endmacro

FastSingleA:
    FAST_SINGLE 0
FastSingleB:
    FAST_SINGLE 1
FastQuadA:
    FAST_QUAD 0
FastQuadB:
    FAST_QUAD 1

;The free slot searches from keys (KeyW): SlotSingle's search runs SlotFree on each of the 128 slots from the cursor,
; taking the first empty one, else the first whose last use is longest ago. Those measures change within a table
; only for the slots the table uses (busy from then on), so each window's are worked out once a table, at its first
; search (BuildKeys), and a slot's key is zeroed when the table uses it (UseSlot, USE_SLOTS). The choice is
; SlotFree's but for two cases: a slot unused for 255 or more tables counts as 254 (SlotFree's age is the frame
; count's difference, 8-bit: such slots tie), and one whose last use was exactly 256 tables ago counts as busy
; (SlotFree takes its bit). The keys are bytes in bank $42: the data bank is $42 inside these.

; BuildKeys: the window Win's keys, unless built this table. 16-bit, DBR $42.
.macro BUILD_KEYS w
    .local outer, inner, notbusy, empty, put, next
    stz z:KI
outer:
    ldx z:KI
    sep #$20
    .a8
    lda a:.loword(SlotUseW) + 16 * w,x
    ora a:.loword(SlotUseW) + 32 + 16 * w,x
    ora f:ShownUseW + 16 * w,x
    sta z:KM
    stz z:KM + 1
    rep #$20
    .a16
    txa
    asl a
    asl a
    asl a
    tax                         ; slot 8 i
    asl a
    tay                         ; its SlotCellW word
inner:
    lsr z:KM                    ; C: busy (its bit in one of the three tables)
    lda a:.loword(SlotCellW) + 256 * w,y
    sep #$20
    .a8
    bcc notbusy
    cmp #$FF                    ; empty: $FFFF ($FFFE is a clipped copy's)
    bne :+
    xba
    cmp #$FF
    beq empty
:   lda #$00
    bra put
notbusy:
    cmp #$FF
    bne :+
    xba
    cmp #$FF
    beq empty
:   lda z:KSpr
    sec
    sbc a:.loword(SlotFrameW) + 128 * w,x
    beq put                     ; used this table (or 256 tables ago): busy
    cmp #$FF
    bne put
    dec a
    bra put
empty:
    lda #$FF
put:
    sta a:.loword(KeyW) + 128 * w,x
    rep #$20
    .a16
    inx
    iny
    iny
    txa
    and #$0007
    bne inner
    inc z:KI
    lda z:KI
    cmp #$0010
    bne outer
.endmacro

BuildKeysA:
    BUILD_KEYS 0
    rts
BuildKeysB:
    BUILD_KEYS 1
    rts

; Window w's keys (w 0, 1; 16-bit), built if this table has not. DBR $42. A, X, Y changed.
Keys:
    .a16
    .i16
    inc a
    bit z:KeyOk
    bne @have
    tsb z:KeyOk
    pha
    sep #$20
    .a8
    lda f:SprFrame
    sta z:KSpr
    rep #$20
    .a16
    pla
    lsr a
    bcc :+
    jmp BuildKeysA
:   jmp BuildKeysB
@have:
    rts

; FreeScan1: SlotSingle's one-window search (the window Win) from the keys: C clear, X the slot; C set none free.
; FreeScan2: its search for a slot free in both (the worse of the two keys). 16-bit.
.macro FREE_SCAN both, w
    .local loop, next, keep, done
    lda f:SlotCursor
    and #$007F
    tax
    ldy #128
    stz z:KBest
    sep #$20
    .a8
loop:
.if both
    lda a:.loword(KeyW),x
    cmp a:.loword(KeyW) + 128,x
    bcc keep
    lda a:.loword(KeyW) + 128,x
keep:
.else
    lda a:.loword(KeyW) + 128 * w,x
.endif
    cmp z:KBest
    bcc next
    beq next
    sta z:KBest                 ; the first best from the cursor on
    stx z:KBestS
    cmp #$FF
    beq done                    ; empty: taken at once, as SlotFree's search does
next:
    inx
    cpx #128
    bne :+
    ldx #$0000
:   dey
    bne loop
done:
    rep #$20
    .a16
.endmacro

FreeScan1:
    .a16
    .i16
    phb
    pea $4242
    plb
    plb
    lda z:Win
    beq :+
    jmp FS1B
:   jsr Keys
    FREE_SCAN 0, 0
    jmp FS1End
FS1B:
    jsr Keys
    FREE_SCAN 0, 1
FS1End:
    plb
    lda z:KBest
    and #$00FF
    beq :+
    ldx z:KBestS
    clc
    rts
:   sec
    rts

FreeScan2:
    .a16
    .i16
    phb
    pea $4242
    plb
    plb
    lda #$0000
    jsr Keys
    lda #$0001
    jsr Keys
    FREE_SCAN 1, 0
    plb
    lda z:KBest
    and #$00FF
    beq :+
    ldx z:KBestS
    clc
    rts
:   sec
    rts

SlotBitT:                       ; by slot: its bit in its SlotUseW byte
.repeat 128, sl
    .byte 1 << (sl & 7)
.endrepeat

; ------------------------------------------------------------------------------------------- the two windows
;
; The objects' tiles come from two windows of VRAM (OBSEL's base switched at a line: scpu.s, the S-CPU's line
; interrupt): window A at word $4000 for picture rows above SPLIT, window B at $6000 from SPLIT down. Each window
; has 128 slots; slot s is the same tiles in both. A piece drawn wholly above the line needs its cell in A, one
; wholly below in B, one on or near the line (rows SPLIT - 2 to SPLIT + 1: a margin for when the PPU fetches the
; line's tiles) in both, at the same slot. Each window's tables: CellSlotW (the slot each cell has, 512), SlotCellW
; (the cell each slot holds, 128 x 2), SlotFrameW (each slot's last table, 128), SlotUseW (the slots each buffer's
; table uses, a bit each) and ShownUseW (the shown table's, the S-CPU's copy).

; A (16-bit): window 0 (A) or 1 (B) for the routines below. A changed. 16-bit.
SetWin:
    .a16
    .i16
    and #$0001
    cmp z:Win
    bne :+
    rts                         ; the window already set (SatOpen sets none: $FFFF)
:   phx
    sta z:Win
    cmp #$0000                  ; (the flags were the compare's)
    beq :+
    ldx #$0200
    stx z:WOffC                 ; 512 w
    ldx #$0100
    stx z:WOffS                 ; 256 w
    ldx #$0080
    stx z:WOffF                 ; 128 w
    ldx #$0010
    stx z:WOffU                 ; 16 w
    ldx #$2000
    stx z:WVram                 ; $2000 w: the window's VRAM words
    plx
    rts
:   stz z:WOffC
    stz z:WOffS
    stz z:WOffF
    stz z:WOffU
    stz z:WVram
    plx
    rts

; The windows the piece at SY (SBig: 32 tall) needs: Need 1 A, 2 B, 3 both. 16-bit.
PieceNeed:
    .a16
    .i16
    stz z:Need
    lda z:SY
    sec
    sbc #SPLIT + 2
    bpl :+
    lda #$0001                  ; a row above SPLIT + 2: A
    tsb z:Need
:   lda z:SBig
    and #$0001
    beq :+
    lda #16
:   clc
    adc #15
    adc z:SY                    ; its last row
    sec
    sbc #SPLIT - 2
    bmi :+
    lda #$0002                  ; a row from SPLIT - 2 down: B
    tsb z:Need
:   rts

; X (16-bit): a slot of the window. C clear: free, A how little to prefer it (0, Z set: empty; else 256 less the
; tables since its last use: the slots unused longest are taken first, so cells used now and then stay); C set:
; busy, because the table being built, the last one finished (which the S-CPU may
; show next) or the one on screen uses it in this window. A changed; X kept. 16-bit.
SlotFree:
    .a16
    .i16
    phx
    txa
    asl a
    clc
    adc z:WOffS
    tax
    lda f:SlotCellW,x
    plx
    cmp #$FFFF
    beq @prefer
    txa
    and #$0007
    sta z:MI2                   ; its bit
    txa
    lsr a
    lsr a
    lsr a
    clc
    adc z:WOffU
    phx
    tax                         ; its byte
    sep #$20
    .a8
    lda f:SlotUseW,x
    ora f:SlotUseW+32,x
    ora f:ShownUseW,x
    pha
    lda z:MI2
    tax
    pla
    and f:Bit8T,x
    sta z:MI2
    plx
    rep #$20
    .a16
    lda z:MI2
    and #$00FF
    bne @busy
    phx
    txa
    clc
    adc z:WOffF
    tax
    sep #$20
    .a8
    lda f:SprFrame
    sec
    sbc f:SlotFrameW,x          ; its age
    plx
    rep #$20
    .a16
    and #$00FF
    eor #$FFFF
    sec
    adc #$0100                  ; free: 256 - its age (the longer unused, the lower), Z clear
    clc
    rts
@prefer:
    lda #$0000                  ; empty: 0, Z set
    clc
    rts
@busy:
    sec
    rts

; X (16-bit): a slot of the window this table uses: SlotFrameW, and its bit in this table's SlotUseW. 8-bit A; X, Y
; kept.
UseSlot:
    .a8
    .i16
    phy
    phx
    rep #$20
    .a16
    txa
    and #$0007
    sta z:MI2
    txa
    lsr a
    lsr a
    lsr a
    ora z:MBuf32                ; + 32 x the buffer
    clc
    adc z:WOffU
    tay
    lda z:MI2
    tax
    sep #$20
    .a8
    lda f:Bit8T,x
    tyx
    sta z:MI2
    and f:SlotUseW,x
    bne @done                   ; used by this table already
    lda z:MI2
    ora f:SlotUseW,x
    sta f:SlotUseW,x
    rep #$20
    .a16
    lda 1,s
    clc
    adc z:WOffF
    tax
    sep #$20
    .a8
    lda f:SprFrame
    sta f:SlotFrameW,x
    lda #$00
    sta f:KeyW,x                ; busy for this table's searches (KeyW's window offset is SlotFrameW's)
@done:
    plx
    ply
    rts

; The SA-1 waits for the S-CPU to show the last table finished, whose slots it then holds as the shown one's. C set:
; it is on screen already, so nothing frees more: nothing waited. 16-bit.
WaitShown:
    .a16
    .i16
    lda f:OamSeq
    and #$0001
    tax
    sep #$20
    .a8
    lda f:PendSpr,x
    cmp f:ShownSpr
    beq @none
    jsr WaitStart
:   cmp f:ShownSpr
    bne :-
    rep #$20
    .a16
    ldx #$0000
    jsr WaitEnd
    clc
    rts
@none:
    rep #$20
    .a16
    sec
    rts

; A (16-bit): a cell -> in the window, C clear and A its slot if the slot still holds it (SlotTmp2 bit 7: its
; graphics changed, to go up again); C set if not. 16-bit.
CellHit:
    .a16
    .i16
    clc
    adc z:WOffC
    tax
    lda f:CellSlotW,x
    and #$00FF
    cmp #$00FF
    beq @no
    sta z:SlotTmp2
    and #$007F
    sta z:MI3
    asl a
    clc
    adc z:WOffS
    tax
    lda f:SlotCellW,x
    cmp z:CellTmp
    bne @no
    lda z:MI3
    clc
    rts
@no:
    sec
    rts

; Slot SlotTmp of the window holds the cell CellTmp again or now: used by this table, and its graphics up when it is
; new to the slot or they changed (SlotTmp2 bit 7 from CellHit; X kept). 16-bit.
HitUse:
    .a16
    .i16
    phx
    lda z:SlotTmp
    tax
    sep #$20
    .a8
    jsr UseSlot
    rep #$20
    .a16
    lda z:SlotTmp2
    bit #$0080
    beq :+
    jsr TakeSlot                ; the same slot, its graphics up again
:   plx
    rts

; A (16-bit): a PC Engine cell -> its slot this table, in the windows Need says (both: one slot holding it in each).
; 16-bit.
SlotSingle:
    .a16
    .i16
    sta z:CellTmp
    jsr Rehome
    lda z:Need
    cmp #$0003
    beq @both
    dec a                       ; one window
    jsr SetWin
    lda z:CellTmp
    jsr CellHit
    bcs @new1
    sta z:SlotTmp
    jsr HitUse
    lda z:SlotTmp
    rts
@new1:
    jsr FreeScan1               ; the same choice from this table's keys (C set: none free; the search below
    bcc @found1                 ; then waits for the S-CPU, as it would)
    lda #$FFFF                  ; a free slot from the cursor on: the first to prefer, else the first free
    sta z:Cand
    ldy #$0080
    lda f:SlotCursor
    tax
    lda #$FFFF
    sta z:CandV
@look1:
    jsr SlotFree
    bcs @next1
    beq @found1
    cmp z:CandV
    bcs @next1
    sta z:CandV                 ; the best so far: the lowest
    txa
    sta z:Cand
@next1:
    inx
    txa
    and #$007F
    tax
    dey
    bne @look1
    lda z:Cand
    bmi :+
    tax
    bra @found1
:   jsr WaitShown               ; none free: the next table shown frees the shown one's
    bcs :+
    jmp @new1
:   jsl NativeTrap              ; more cells in one table than the 128 slots
    .word $FFF6
@found1:
    DCOUNT 2
    txa
    sta z:SlotTmp
    inc a
    and #$007F
    sta f:SlotCursor
    jsr TakeSlot
    lda z:SlotTmp
    rts
@both:
    lda #$0000                  ; in both: already at one slot in each?
    jsr SetWin
    lda z:CellTmp
    jsr CellHit
    bcs @tryb
    sta z:MSlot
    lda #$0001
    jsr SetWin
    lda z:CellTmp
    jsr CellHit
    bcs :+
    cmp z:MSlot
    bne :+
    sta z:SlotTmp               ; the same slot in both
    jsr HitUse
    lda #$0000
    jsr SetWin
    lda z:CellTmp
    jsr CellHit
    sta z:SlotTmp
    jsr HitUse
    lda z:SlotTmp
    rts
:   lda z:MSlot                 ; A's slot, if free in B
    tax
    jsr SlotFree
    bcs @tryb
    txa
    sta z:SlotTmp
    DCOUNT 3
    jsr TakeSlot                ; B now
    lda #$0000
    jsr SetWin
    lda z:CellTmp
    jsr CellHit
    sta z:SlotTmp
    jsr HitUse
    lda z:SlotTmp
    rts
@tryb:
    lda #$0001                  ; B's slot, if free in A
    jsr SetWin
    lda z:CellTmp
    jsr CellHit
    bcs @new2
    sta z:MSlot
    lda #$0000
    jsr SetWin
    lda z:MSlot
    tax
    jsr SlotFree
    bcs @new2
    txa
    sta z:SlotTmp
    DCOUNT 3
    jsr TakeSlot                ; A now
    lda #$0001
    jsr SetWin
    lda z:CellTmp
    jsr CellHit
    sta z:SlotTmp
    jsr HitUse
    lda z:SlotTmp
    rts
@new2:
    jsr FreeScan2
    bcc @found2
    lda #$FFFF                  ; a slot free in both: the first to prefer in both, else the first free in both
    sta z:Cand
    ldy #$0080
    lda f:SlotCursor
    tax
    lda #$FFFF
    sta z:CandV
@look2:
    jsr SlotFreeNeedBoth
    bcs @next2
    beq @found2
    cmp z:CandV
    bcs @next2
    sta z:CandV
    txa
    sta z:Cand
@next2:
    inx
    txa
    and #$007F
    tax
    dey
    bne @look2
    lda z:Cand
    bmi :+
    tax
    bra @found2
:   jsr WaitShown
    bcs :+
    jmp @new2
:   jsl NativeTrap              ; no slot free in both windows
    .word $FFF1
@found2:
    DCOUNT 4
    txa
    sta z:SlotTmp
    inc a
    and #$007F
    sta f:SlotCursor
    lda #$0000
    jsr SetWin
    jsr TakeSlot
    lda #$0001
    jsr SetWin
    jsr TakeSlot
    lda z:SlotTmp
    rts

; CellTmp a cell. In each window Need asks for: when its slot there holds it with graphics changed since (CellSlotW
; bit 7) and a table other than the one being built uses the slot (the other buffer's SlotUseW, or ShownUseW), the slot
; is given up to that table: it keeps the old graphics as no cell's ($FFFE: SlotFree frees it once no table uses it)
; and the cell has no slot there, so SlotSingle takes it a new one: a shown table never sees a cell's new graphics.
; 16-bit.
Rehome:
    .a16
    .i16
    ldx z:CellTmp               ; nothing changed in either window (the common case): nothing to do
    sep #$20
    .a8
    lda f:CellSlotW,x
    cmp #$80
    bcc :+
    cmp #$FF
    bne @some
:   lda f:CellSlotW+512,x
    cmp #$80
    bcc :+
    cmp #$FF
    bne @some
:   rep #$20
    .a16
    rts
@some:
    rep #$20
    .a16
    lda z:Need
    lsr a
    bcc :+
    lda #$0000
    jsr RehomeW
:   lda z:Need
    and #$0002
    beq :+
    lda #$0001
    jsr RehomeW
:   rts
RehomeW:
    .a16
    .i16
    jsr SetWin
    lda #.loword(AltSlotA)      ; this window's AltSlot
    ldx z:Win
    beq :+
    lda #.loword(AltSlotB)
:   sta z:AltBase
    lda z:CellTmp
    clc
    adc z:WOffC
    tax
    lda f:CellSlotW,x
    and #$00FF
    cmp #$0080
    bcs :+
    jmp @out                    ; none changed
:   cmp #$00FF
    bne :+
    jmp @out                    ; none ($FF)
:
    and #$007F
    sta z:MI3                   ; its slot
    asl a
    adc z:WOffS
    tax
    lda f:SlotCellW,x
    cmp z:CellTmp
    beq :+
    jmp @out
:
    lda z:MI3                   ; the slot's byte in the use bits
    lsr a
    lsr a
    lsr a
    clc
    adc z:WOffU
    sta z:MI2
    lda z:MBuf32
    eor #$0020                  ; the other buffer's table
    clc
    adc z:MI2
    tax
    sep #$20
    .a8
    lda f:SlotUseW,x
    ldx z:MI2
    ora f:ShownUseW,x
    ldx z:MI3
    and f:SlotBitT,x
    rep #$20
    .a16
    bne :+
    jmp @out                    ; no other table uses it: re-uploaded in place (HitUse)
:
    lda z:MI3
    asl a
    adc z:WOffS
    tax
    lda #$FFFE                  ; the old graphics, no cell's
    sta f:SlotCellW,x
    lda z:CellTmp
    clc
    adc z:WOffC
    tax
    sep #$20
    .a8
    lda #$FF
    sta f:CellSlotW,x
    rep #$20
    .a16
    DCOUNT 5
    ; the slot the cell had before this one (AltSlot), if it still holds old graphics of no cell's and no table uses
    ; it, is the cell's again (a cell changed every frame goes between two slots, with no search)
    lda z:CellTmp
    clc
    adc z:AltBase
    tax
    lda f:AltSlotA & $FF0000,x
    pha
    lda z:MI3
    sep #$20
    .a8
    sta f:AltSlotA & $FF0000,x  ; the slot given up: the cell's next other slot
    rep #$20
    .a16
    pla
    and #$007F
    tax
    asl a
    adc z:WOffS
    tay
    phx
    tyx
    lda f:SlotCellW,x
    plx
    cmp #$FFFE
    bne @out
    cpx z:MI3
    beq @out
    jsr SlotFree
    bcs @out
    stx z:SlotTmp
    jsr TakeSlot                ; its graphics up into it
    DCOUNT 6
@out:
    rts

; A (16-bit): a slot of the window (SetWin). Z clear when a table other than the one being built uses it there (the
; other buffer's SlotUseW, ShownUseW). A changed; X, Y kept. 16-bit.
OtherUses:
    .a16
    .i16
    phx
    sta z:QHitTmp
    lsr a
    lsr a
    lsr a
    clc
    adc z:WOffU
    sta z:MI2
    lda z:MBuf32
    eor #$0020
    clc
    adc z:MI2
    tax
    sep #$20
    .a8
    lda f:SlotUseW,x
    ldx z:MI2
    ora f:ShownUseW,x
    ldx z:QHitTmp
    and f:SlotBitT,x
    rep #$20
    .a16
    plx
    and #$00FF
    rts

; A (16-bit): a 32 x 32 sprite's first PC Engine cell (a multiple of four) -> the first slot of its quad, in the
; windows Need says, C clear; C set: no quad free and none to wait for. 16-bit.
SlotQuad:
    .a16
    .i16
    sta z:QuadCell
    stz z:QHit                  ; the windows where the quad is there already, at QHitSlot
    lda #$FFFF
    sta z:QHitSlot
    lda z:Need
    and #$0001
    beq :+
    lda #$0000
    jsr QuadHit
:   lda z:Need
    and #$0002
    beq :+
    lda #$0001
    jsr QuadHit
:   lda z:QHit                  ; there in every window it needs: used again
    cmp z:Need
    bne @new
    lda z:QHitSlot
    sta z:QuadSlot
    lda z:Need
    lsr a
    bcc :+
    lda #$0000
    jsr SetWin
    jsr QuadUse
:   lda z:Need
    and #$0002
    beq :+
    lda #$0001
    jsr SetWin
    jsr QuadUse
:   lda z:QuadSlot
    clc
    rts
@new:
    sec                         ; not there as a quad: drawn as four 16 x 16 objects, their cells as the plan has
    rts                         ; them (spriteplan.py plans by cell: no new quads)
    lda #$FFFF                  ; a quad free in every window needed (or holding the quad there already)
    sta z:Cand
    ldy #$0020
    lda f:SlotCursor
    and #$007C
    tax
    lda #$FFFF
    sta z:CandV
@look:
    stz z:MI                    ; the quad's worst slot (SlotFree's measure) in the windows needed
    lda z:Need
    lsr a
    bcc :+
    lda #$0000
    jsr QuadFree
    bcs @next
:   lda z:Need
    and #$0002
    beq :+
    lda #$0001
    jsr QuadFree
    bcs @next
:   lda z:MI
    beq @found
    cmp z:CandV
    bcs @next
    sta z:CandV
    txa
    sta z:Cand
@next:
    txa
    clc
    adc #$0004
    and #$007F
    tax
    dey
    bne @look
    lda z:Cand
    bmi :+
    tax
    bra @found
:   jsr WaitShown
    bcs :+
    jmp @new
:   sec                         ; none: four 16 x 16 objects
    rts
@found:
    txa
    sta z:QuadSlot
    clc
    adc #$0004
    and #$007F
    sta f:SlotCursor
    lda z:Need
    lsr a
    bcc :+
    lda #$0000
    jsr SetWin
    jsr QuadTake
:   lda z:Need
    and #$0002
    beq :+
    lda #$0001
    jsr SetWin
    jsr QuadTake
:   lda z:QuadSlot
    clc
    rts

; A: a window. The quad QuadCell there at one quad of slots, each slot still its cell's: QHit gets the window's bit and
; QHitSlot the quad (a quad at another place than the other window's is no hit). 16-bit; X, Y kept.
QuadHit:
    .a16
    .i16
    phx
    phy
    jsr SetWin
    lda z:QuadCell
    sta z:CellTmp
    jsr CellHit
    bcs @no
    bit #$0003
    bne @no
    sta z:MSlot
    lda z:SlotTmp2              ; a cell of it changed whose slot another table draws: no hit (its four go as 16 x
    bit #$0080                  ; 16 objects, Rehome's way: a table on screen never sees a cell's new graphics)
    beq :+
    lda z:MSlot
    jsr OtherUses
    bne @no
:   ldy #$0001
@chk:
    tya
    clc
    adc z:QuadCell
    sta z:CellTmp
    jsr CellHit
    bcs @no
    sta z:MI3
    lda z:SlotTmp2
    bit #$0080
    beq :+
    lda z:MI3
    jsr OtherUses
    bne @no
:   lda z:MI3
    tya
    clc
    adc z:MSlot
    cmp z:MI3
    bne @no
    iny
    cpy #$0004
    bne @chk
    lda z:QHitSlot
    bmi :+
    cmp z:MSlot
    bne @no
:   lda z:MSlot
    sta z:QHitSlot
    lda z:Win
    inc a
    tsb z:QHit
@no:
    ply
    plx
    rts

; The quad QuadSlot holds QuadCell.. in the window: each slot used, the ones whose graphics changed up again. 16-bit.
QuadUse:
    .a16
    .i16
    ldy #$0000
@use:
    tya
    clc
    adc z:QuadCell
    sta z:CellTmp
    jsr CellHit
    sta z:SlotTmp
    jsr HitUse
    iny
    cpy #$0004
    bne @use
    rts

; A: a window; X a quad's first slot. C clear if all four slots are free there (or hold the quad's cells there
; already), MI non-zero if one is not to prefer; C set: busy. X, Y kept. 16-bit.
QuadFree:
    .a16
    .i16
    phy
    jsr SetWin
    ldy #$0004
@q:
    phx                         ; the slot holding the quad's own cell there counts as free
    txa
    asl a
    clc
    adc z:WOffS
    tax
    lda f:SlotCellW,x
    plx
    sec
    sbc z:QuadCell
    cmp #$0004
    bcs :+
    txa                         ; ... at its place in the quad
    and #$0003
    clc
    adc z:QuadCell
    phx
    pha
    txa
    asl a
    clc
    adc z:WOffS
    tax
    pla
    cmp f:SlotCellW,x
    plx
    beq @ok
:   jsr SlotFree
    bcs @busy
    cmp z:MI
    bcc @ok
    sta z:MI                    ; the worst so far
@ok:
    inx
    dey
    bne @q
    dex
    dex
    dex
    dex
    ply
    clc
    rts
@busy:
    txa
    and #$007C
    tax
    ply
    sec
    rts

; The quad QuadSlot to QuadCell.. in the window: each slot taken (or kept, already its cell's), the four's graphics
; up together (QueueQuad) where any is new. 16-bit.
QuadTake:
    .a16
    .i16
    lda #$0001                  ; the four cells' graphics go up together below
    sta z:NoQueue
    stz z:QNew
    ldy #$0000
@take:
    tya
    clc
    adc z:QuadCell
    sta z:CellTmp
    tya
    clc
    adc z:QuadSlot
    sta z:SlotTmp
    asl a
    clc
    adc z:WOffS
    tax
    lda f:SlotCellW,x
    cmp z:CellTmp
    bne :+
    lda z:SlotTmp               ; its cell there already: used
    tax
    sep #$20
    .a8
    jsr UseSlot
    rep #$20
    .a16
    bra @n
:   inc z:QNew
    phy
    jsr TakeSlot
    ply
@n:
    iny
    cpy #$0004
    bne @take
    stz z:NoQueue
    lda z:QNew
    beq :+
    jsr QueueQuad
:   rts

; The quad QuadSlot's four cells QuadCell.. new to it: when their graphics are one group of the lists' blob (quad rows:
; CellSrc c, c + 64, c + 256, c + 320), four transfers of 128 bytes, one a row of the 32 x 32 object; else each cell
; with graphics as two. 16-bit.
QueueQuad:
    .a16
    .i16
    lda z:QuadCell
    asl a
    adc z:QuadCell
    tax
    lda f:CellSrc+2,x           ; all four in the same bank, at the group's places
    and #$00FF
    beq @toeach
    sta z:ClipSrc+2
    cmp f:CellSrc+5,x
    bne @each0
    cmp f:CellSrc+8,x
    bne @each0
    cmp f:CellSrc+11,x
    bne @each0
    bra :+
@toeach:
    jmp @each
@each0:
    and #$00FF                  ; (the compares took the high byte too: again on the bank alone)
    sta z:MI
    lda f:CellSrc+5,x
    and #$00FF
    cmp z:MI
    bne @toeach
    lda f:CellSrc+8,x
    and #$00FF
    cmp z:MI
    bne @toeach
    lda f:CellSrc+11,x
    and #$00FF
    cmp z:MI
    bne @toeach
:   lda f:CellSrc,x
    sta z:ClipSrc
    clc
    adc #64
    cmp f:CellSrc+3,x
    bne @toeach
    lda z:ClipSrc
    clc
    adc #256
    cmp f:CellSrc+6,x
    bne @toeach
    adc #64
    cmp f:CellSrc+9,x
    bne @toeach
    lda z:QuadSlot
    asl a
    tax
    lda f:SlotTileTab,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc #$4000
    adc z:WVram                 ; window B: $6000
    sta z:MI3                   ; the quad's first VRAM word
    lda #4
    jsr ListRoom
    ldy #$0000
@row:
    lda f:CellUpCount
    and #CELL_LIST - 1
    asl a
    asl a
    asl a
    tax
    lda z:ClipSrc
    sta f:CellUpList,x
    clc
    adc #128
    sta z:ClipSrc
    lda z:ClipSrc+2
    and #$00FF
    sta f:CellUpList+2,x
    lda z:MI3
    sta f:CellUpList+4,x
    clc
    adc #$0100                  ; the next row of tiles
    sta z:MI3
    lda #128
    sta f:CellUpList+6,x
    lda f:CellUpCount
    inc a
    sta f:CellUpCount
    iny
    cpy #4
    bne @row
    rts
@each:
    ldy #$0000
@one:
    tya
    clc
    adc z:QuadCell
    sta z:MI
    asl a
    adc z:MI
    tax
    lda f:CellSrc+2,x
    and #$00FF
    beq @none
    sta z:ClipSrc+2
    lda f:CellSrc,x
    sta z:ClipSrc
    tya
    clc
    adc z:QuadSlot
    phy
    jsr QueueCell
    ply
@none:
    iny
    cpy #4
    bne @one
    rts

; A (16-bit): entries the ready list must have room for: waited on until the S-CPU has made room. 16-bit; X, Y kept.
ListRoom:
    .a16
    .i16
    sta z:MI
    lda #CELL_LIST
    sec
    sbc z:MI
    sta z:MI                    ; the count may be at most this far ahead
    lda f:CellUpCount
    sec
    sbc f:CellUpDone
    cmp z:MI
    beq :+
    bcs @wait
:   rts
@wait:
    phx
    sep #$20
    .a8
    jsr WaitStart
    rep #$20
    .a16
:   lda f:CellUpCount
    sec
    sbc f:CellUpDone
    cmp z:MI
    beq :+
    bcs :-
:   ldx #$0002
    jsr WaitEnd
    plx
    rts

; Slot SlotTmp of the window to cell CellTmp: the cell it held there loses it, the cell's graphics queued for upload
; into the window (unless NoQueue: QuadTake queues the quad's together). 16-bit; Y kept.
TakeSlot:
    .a16
    .i16
    phy
    lda z:SlotTmp
    asl a
    clc
    adc z:WOffS
    tax
    lda f:SlotCellW,x
    cmp #$0200
    bcs @free                   ; none, or a clipped copy (FlatOverlay): no cell's
    cmp z:CellTmp
    beq @free                   ; the same cell (its graphics again)
    clc                         ; the cell it held, if it still says so, has no slot in the window now
    adc z:WOffC
    tax
    lda f:CellSlotW,x
    and #$007F
    cmp z:SlotTmp
    bne @free
    sep #$20
    .a8
    lda #$FF
    sta f:CellSlotW,x
    rep #$20
    .a16
@free:
    lda z:SlotTmp
    asl a
    clc
    adc z:WOffS
    tax
    lda z:CellTmp
    sta f:SlotCellW,x
    clc
    adc z:WOffC
    tax
    sep #$20
    .a8
    lda z:SlotTmp
    sta f:CellSlotW,x
    rep #$20
    .a16
    lda z:SlotTmp
    tax
    sep #$20
    .a8
    jsr UseSlot
    rep #$20
    .a16
    lda z:CellTmp               ; its graphics, if a list has loaded the cell
    asl a
    adc z:CellTmp
    tax
    lda f:CellSrc+2,x
    and #$00FF
    beq @none
    lda z:NoQueue
    bne @none                   ; a quad's cells: QueueQuad
    lda f:CellSrc,x
    sta z:ClipSrc
    lda f:CellSrc+2,x
    sta z:ClipSrc+2
    lda z:SlotTmp
    jsr QueueCell
@none:
    ply
    rts

; A (16-bit): a slot whose graphics (the SNES's four tiles: the top two at ClipSrc, the bottom two 128 bytes on) go
; up: two transfers in the S-CPU's ready list (CellUpList: source 3, unused 1, VRAM word 2, bytes 2), its top two
; tiles to the slot's first tile and its bottom two sixteen tiles on; the S-CPU only loads them into the DMA registers (scpu.s MoveCells). A
; full list is waited on. 16-bit.
QueueCell:
    .a16
    .i16
    asl a
    tax
    lda f:SlotTileTab,x
    asl a
    asl a
    asl a
    asl a                       ; x 16 words
    clc
    adc #$4000
    adc z:WVram                 ; window B: $6000
    sta z:MI3                   ; the top two tiles' VRAM word
    lda f:CellUpCount           ; room for two entries: else wait for the S-CPU
    sec
    sbc f:CellUpDone
    cmp #CELL_LIST - 1
    bcc @room
    sep #$20
    .a8
    jsr WaitStart
    rep #$20
    .a16
:   lda f:CellUpCount
    sec
    sbc f:CellUpDone
    cmp #CELL_LIST - 1
    bcs :-
    ldx #$0002
    jsr WaitEnd
@room:
    lda f:CellUpCount
    and #CELL_LIST - 1
    asl a
    asl a
    asl a
    tax
    lda z:ClipSrc
    sta f:CellUpList,x
    lda z:ClipSrc+2
    and #$00FF
    sta f:CellUpList+2,x
    lda z:MI3
    sta f:CellUpList+4,x
    lda #64
    sta f:CellUpList+6,x
    lda f:CellUpCount
    inc a
    and #CELL_LIST - 1
    asl a
    asl a
    asl a
    tax
    lda z:ClipSrc
    clc
    adc #128                    ; the bottom half, 128 bytes on (quad rows)
    sta f:CellUpList,x
    lda z:ClipSrc+2
    and #$00FF
    sta f:CellUpList+2,x
    lda z:MI3
    clc
    adc #$0100                  ; sixteen tiles on
    sta f:CellUpList+4,x
    lda #64
    sta f:CellUpList+6,x
    lda f:CellUpCount           ; both entries ready: the count last (the S-CPU reads up to it)
    inc a
    inc a
    sta f:CellUpCount
    rts

; A (8-bit): a PC Engine sprite palette (its low four bits) -> the SNES sprite palette it has this table (0-7), SPal
; the PC Engine one. A new one takes a palette no object used this table. When all eight are used this table the
; extra one is marked in PalOver and given 0 for now: the table's end merges it (MergeExtra). 8-bit A, 16-bit X.
PalSlot:
    .a8
    .i16
    and #$0F
    sta z:PalQ
    sta z:SPal
    rep #$20
    .a16
    and #$000F
    tax
    sep #$20
    .a8
    lda f:PalSlotOf,x
    cmp #$08
    bcs @new
    rep #$20
    .a16
    and #$0007
    tax
    sep #$20
    .a8
    lda f:SprFrame
    sta f:SlotPalFrame,x
    txa
    rts
@new:
    ldx #$0000
@look:
    lda f:SlotPalFrame,x
    cmp f:SprFrame
    bne @take
    inx
    cpx #$0008
    bne @look
    rep #$20                    ; none: merged at the table's end
    .a16
    lda z:PalQ
    and #$000F
    tax
    lda z:PalOver
    ora f:Bit16,x
    sta z:PalOver
    sep #$20
    .a8
    lda #$00
    rts
@take:
    stx z:PalP
    lda f:SlotPal,x             ; the PC Engine palette it held has none now
    cmp #$10
    bcs :+
    rep #$20
    .a16
    and #$000F
    tax
    sep #$20
    .a8
    lda #$FF
    sta f:PalSlotOf,x
    ldx z:PalP
:   lda z:PalQ
    sta f:SlotPal,x
    lda f:SprFrame
    sta f:SlotPalFrame,x
    rep #$20
    .a16
    lda z:PalQ
    and #$000F
    tax
    sep #$20
    .a8
    lda z:PalP
    sta f:PalSlotOf,x
    rts

Bit16:
    .word $0001, $0002, $0004, $0008, $0010, $0020, $0040, $0080
    .word $0100, $0200, $0400, $0800, $1000, $2000, $4000, $8000

; ldx zMultiplierHi; beq; st1/st2 zero words, four a sprite, X + 1 times: the room left emptied (natively nothing:
; NativeSatDone ends the OAM). Exit X $FF, N 1, Z 0; A kept.
.a8
.i8
SatClear:
    ldx #$FF
    rts

; ------------------------------------------------------------------------------------------- the flat overlay
;
; Raster effects 8, 14, 23, 25 and 29 turn sprite palette 0's fifteen colours into $007 from a line down (raster.s
; gives the first SNES line wholly flat, RasterFlatLine). An object in palette 0 wholly on or below it is drawn in a
; SNES palette of those flat colours (FlatSlot); one crossing it gets, in front of it in OAM, its pieces from the line
; down in the flat palette: a piece wholly below with its own cell, the piece the line crosses with a copy of its
; cell whose rows above the line are clear (ClipBuf, uploaded like a changed cell).

; A (16-bit): this table's flat SNES palette, taken the first time (one no object used this table). 16-bit.
FlatSlotGet:
    .a16
    .i16
    lda z:FlatSlot
    and #$00FF
    cmp #$0008
    bcc @have
    ldx #$0000
@look:
    sep #$20
    .a8
    lda f:SlotPalFrame,x
    cmp f:SprFrame
    bne @take
    rep #$20
    .a16
    inx
    cpx #$0008
    bne @look
    jsl NativeTrap              ; all eight SNES sprite palettes used this table: none for the flat colours
    .word $FFF3
@take:
    .a8
    lda f:SlotPal,x             ; the PC Engine palette it held has none now
    cmp #$10
    bcs :+
    phx
    rep #$20
    .a16
    and #$000F
    tax
    sep #$20
    .a8
    lda #$FF
    sta f:PalSlotOf,x
    plx
:   lda #$10
    sta f:SlotPal,x
    lda f:SprFrame
    sta f:SlotPalFrame,x
    txa
    sta z:FlatSlot
    rep #$20
    .a16
    txa
@have:
    rts

; The object at SX, SY (SBig: 32 x 32), cell SCell, which the flat line crosses: its pieces from the line down as
; overlay objects, flat. Everything about the object kept. 16-bit.
FlatOverlay:
    .a16
    .i16
    lda z:SX
    pha
    lda z:SY
    pha
    lda z:SCell
    pha
    lda z:SAttr                 ; SAttr and SBig
    pha
    lda z:SPal
    pha
    jsr FlatSlotGet
    asl a
    sta z:MI2
    sep #$20
    .a8
    lda z:SAttr
    and #$F1
    ora z:MI2
    sta z:SAttr
    stz z:ClipFlip+1
    and #$80
    beq :+
    lda #$0F                    ; flipped down: cell row 15 - k on screen row k
:   sta z:ClipFlip
    lda #$10
    sta z:SPal
    lda #$00
    sta z:SBig
    rep #$20
    .a16
    lda #$0001
    sta z:Ovl
    ldy #$0000                  ; piece y: column y AND 1, row y >> 1 (one piece for a 16 x 16 object)
@piece:
    tya
    and #$0001
    sta z:MI3
    lda 3,s                     ; one piece of a 16 x 16 object: in its place
    and #$0100
    beq :+
    lda z:SAttr
    and #$0040
    beq :+
    lda z:MI3
    eor #$0001
    sta z:MI3
:   lda z:MI3
    asl a
    asl a
    asl a
    asl a
    clc
    adc 9,s                     ; the object's SX
    sta z:SX
    tya
    lsr a
    sta z:MI3
    lda 3,s
    and #$0100
    beq :+
    lda z:SAttr
    and #$0080
    beq :+
    lda z:MI3
    eor #$0001
    sta z:MI3
:   lda z:MI3
    asl a
    asl a
    asl a
    asl a
    clc
    adc 7,s                     ; the object's SY
    sta z:SY
    tya
    clc
    adc 5,s
    sta z:SCell
    lda z:SY                    ; wholly above the line: nothing
    clc
    adc #16
    sec
    sbc z:FlatLine
    beq @next
    bmi @next
    phy
    lda z:SY
    sec
    sbc z:FlatLine
    bpl @whole
    eor #$FFFF                  ; the piece's top rows above the line
    inc a
    sta z:ClipRows
    lda z:SCell
    jsr ClipCell
    sta z:OvlSlot
    lda #$0002
    sta z:Ovl
    jsr EmitCell
    lda #$0001
    sta z:Ovl
    bra @done1
@whole:
    jsr EmitCell
@done1:
    ply
@next:
    iny
    lda 3,s                     ; SAttr/SBig as they came: 32 x 32 has four pieces
    and #$0100
    beq @out
    cpy #$0004
    beq @out
    jmp @piece
@out:
    lda #$0000
    sta z:Ovl
    pla
    sta z:SPal
    pla
    sta z:SAttr
    pla
    sta z:SCell
    pla
    sta z:SY
    pla
    sta z:SX
    rts

; X (16-bit): a slot. C clear if it is free in every window Need says (SlotFree), Z set as well if to prefer in all;
; C set: busy in one. X kept. 16-bit.
SlotFreeNeed:
    .a16
    .i16
    stz z:MI
    lda z:Need
    lsr a
    bcc :+
    lda #$0000
    jsr SetWin
    jsr SlotFree
    bcs @busy
    sta z:MI
:   lda z:Need
    and #$0002
    beq :+
    lda #$0001
    jsr SetWin
    jsr SlotFree
    bcs @busy
    cmp z:MI
    bcc :+
    sta z:MI                    ; the worse of the two
:   lda z:MI
    clc
    rts
@busy:
    sec
    rts

; X: a slot. As SlotFreeNeed for both windows. 16-bit.
SlotFreeNeedBoth:
    .a16
    .i16
    lda z:Need
    pha
    lda #$0003
    sta z:Need
    jsr SlotFreeNeed
    pla                         ; (PLA sets N and Z: C and A as SlotFreeNeed left them below)
    sta z:Need
    lda z:MI
    rts

; A: a window. Slot SlotTmp there to the clip copy at ClipSrc: the cell it held loses it, the slot is no cell's
; ($FFFE), used by this table, and the copy queued into the window. 16-bit.
ClipSlot:
    .a16
    .i16
    jsr SetWin
    lda z:SlotTmp
    asl a
    clc
    adc z:WOffS
    tax
    lda f:SlotCellW,x
    cmp #$0200
    bcs :+
    clc
    adc z:WOffC
    tax
    lda f:CellSlotW,x
    and #$007F
    cmp z:SlotTmp
    bne :+
    sep #$20
    .a8
    lda #$FF
    sta f:CellSlotW,x
    rep #$20
    .a16
:   lda z:SlotTmp
    asl a
    clc
    adc z:WOffS
    tax
    lda #$FFFE                  ; no cell's: a copy
    sta f:SlotCellW,x
    lda z:SlotTmp
    tax
    sep #$20
    .a8
    jsr UseSlot
    rep #$20
    .a16
    lda z:SlotTmp
    jmp QueueCell

; A (16-bit): a PC Engine cell -> A a slot holding a copy of its graphics whose top ClipRows rows on the screen are
; clear (bottom rows of the cell when ClipFlip), queued for upload; the slot is this table's. 16-bit.
ClipCell:
    .a16
    .i16
    sta z:MI
    asl a
    adc z:MI
    tax
    lda f:CellSrc,x
    sta z:ClipSrc
    lda f:CellSrc+2,x
    and #$00FF
    sta z:ClipSrc+2
    lda z:ClipNext              ; the next clip buffer, once its last upload is done
    asl a
    tax
:   lda f:CellUpDone
    sec
    sbc f:ClipMark,x
    bmi :-
    lda z:ClipNext
    xba                         ; x 256
    clc
    adc #.loword(ClipBuf)
    sta z:MSnes                 ; the buffer
    tax
    ldy #$0000
:   lda [ClipSrc],y             ; the top half, then the bottom (128 bytes on in both)
    sta f:CLIPBANK,x
    inx
    inx
    iny
    iny
    cpy #64
    bne :-
    txa
    clc
    adc #64
    tax
    ldy #128
:   lda [ClipSrc],y
    sta f:CLIPBANK,x
    inx
    inx
    iny
    iny
    cpy #192
    bne :-
    ldy #$0000                  ; screen rows 0 .. ClipRows - 1 clear
@row:
    cpy z:ClipRows
    bcs @rowsdone
    tya
    eor z:ClipFlip              ; flipped down: cell row 15 - k
    sta z:MI
    and #$0008
    asl a
    asl a
    asl a
    asl a                       ; the bottom tiles: + 128
    sta z:MI3
    lda z:MI
    and #$0007
    asl a
    ora z:MI3
    clc
    adc z:MSnes
    tax
    lda #$0000
    sta f:CLIPBANK,x   ; left tile: planes 0-1, then 2-3
    sta f:CLIPBANK+16,x
    sta f:CLIPBANK+32,x ; right tile
    sta f:CLIPBANK+48,x
    iny
    bra @row
@rowsdone:
    jsr PieceNeed               ; the windows the piece needs
@again:
    lda #$FFFF                  ; a slot free in them: the first to prefer, else the first free
    sta z:Cand
    ldy #$0080
    lda f:SlotCursor
    tax
    lda #$FFFF
    sta z:CandV
@look:
    jsr SlotFreeNeed
    bcs @nx
    beq @found
    cmp z:CandV
    bcs @nx
    sta z:CandV
    txa
    sta z:Cand
@nx:
    inx
    txa
    and #$007F
    tax
    dey
    bne @look
    lda z:Cand
    bmi :+
    tax
    bra @found
:   jsr WaitShown               ; none free: the next table shown frees the shown one's
    bcs :+
    jmp @again
:   jsl NativeTrap              ; no slot for the copy
    .word $FFF2
@found:
    txa
    sta z:SlotTmp
    inc a
    and #$007F
    sta f:SlotCursor
    lda z:MSnes                 ; queued from the clip buffer
    sta z:ClipSrc
    lda #^ClipBuf
    sta z:ClipSrc+2
    lda z:Need
    lsr a
    bcc :+
    lda #$0000
    jsr ClipSlot
:   lda z:Need
    and #$0002
    beq :+
    lda #$0001
    jsr ClipSlot
:
    lda f:CellUpCount
    pha
    lda z:ClipNext
    asl a
    tax
    pla
    sta f:ClipMark,x            ; the buffer free again once this upload is done
    lda z:ClipNext
    inc a
    and #$000F
    sta z:ClipNext
    lda z:SlotTmp
    rts

; ------------------------------------------------------------------------------------------- the table's end

; Where the original starts the VDC's sprite table DMA (frame.s, after the sprite writer): the rest of this table's
; OAM emptied, its extra palettes merged, its sprite colours built, and the table handed to the S-CPU. A table not
; opened since the last: nothing. 8-bit A, X and Y on entry and exit; registers kept.
.a8
.i8
SatDone:
    php
    rep #$30
    .a16
    .i16
    pha
    phx
    phy
    phd
    pea SprDP
    pld
    lda z:TableOn
    and #$00FF
    bne :+
    jmp @out
:   lda z:MBuf                  ; the objects past the table's, up to those this buffer's last table filled: below
    asl a                       ; the picture
    tax
    lda z:OamHigh,x
    sta z:MI3
    lda z:OamIdx
    sta z:OamHigh,x
@clr:
    cmp z:MI3
    bcs @cleared
    pha
    asl a
    asl a
    clc
    adc z:OamW
    tax
    sep #$20
    .a8
    lda #$E0
    sta f:OamBuf+1,x
    rep #$20
    .a16
    pla
    inc a
    bra @clr
@cleared:
    ; the high table, four objects a byte, from ObjHi; the bytes past the table's objects 0 (they are below the
    ; picture anyway)
    lda z:OamIdx
    tax
    lda #$0000
    sta f:ObjHi,x               ; the last byte's objects past the table: 0
    sta f:ObjHi+2,x
    lda z:OamW
    clc
    adc #.loword(OamBuf) + $200
    tay                         ; this buffer's high table
    ldx #$0000
    sep #$20
    .a8
@hi:
    cpx z:OamIdx
    bcs @hizero
    lda f:ObjHi+3,x
    asl a
    asl a
    ora f:ObjHi+2,x
    asl a
    asl a
    ora f:ObjHi+1,x
    asl a
    asl a
    ora f:ObjHi,x
    phx
    tyx
    sta f:OamBuf & $FF0000,x
    plx
    iny
    inx
    inx
    inx
    inx
    bra @hi
@hizero:
    lda #$00
:   cpx #128
    bcs :+
    phx
    tyx
    sta f:OamBuf & $FF0000,x
    plx
    iny
    inx
    inx
    inx
    inx
    bra :-
:   rep #$20
    .a16
    ; the table's sprite colours: each SNES palette used this table, the PC Engine one's sixteen from SprPalShadow
    lda z:MBuf
    xba
    clc
    adc #.loword(SprCg)
    sta z:MSnes                 ; this table's SprCg
    ldy #$0000
@pal:
    tya
    tax
    sep #$20
    .a8
    lda f:SlotPalFrame,x
    cmp f:SprFrame
    bne @palnext
    lda f:SlotPal,x
    cmp #$10
    bcc @pce
    bne @palnext
    rep #$20                    ; the flat colours (FlatOverlay)
    .a16
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc z:MSnes
    tax
    lda #$0000
    sta f:SPRBANK,x
    lda #FLAT_COLOUR
    ldy #15
:   inx
    inx
    sta f:SPRBANK,x
    dey
    bne :-
    txa                         ; Y back: the palette (x - MSnes - 30) / 32
    sec
    sbc z:MSnes
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    bra @palnext
@pce:
    rep #$20
    .a16
    and #$000F
    xba
    lsr a
    lsr a
    lsr a                       ; 32 x the PC Engine palette
    clc
    adc #.loword(SprPalShadow)
    tax
    phy
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc z:MSnes
    tay
    lda #$001F
    phb
    mvn #^SprPalShadow, #^SprCg
    plb
    ply
@palnext:
    rep #$20
    .a16
    iny
    cpy #$0008
    bne @pal
    lda z:MBuf                  ; the table's map of PC Engine palettes to SNES ones, for the raster effects
    asl a
    asl a
    asl a
    asl a
    clc
    adc #.loword(TablePalOf)
    tay
    ldx #.loword(PalSlotOf)
    lda #$000F
    phb
    mvn #^PalSlotOf, #^TablePalOf
    plb
    lda z:PalOver
    beq :+
    jsr MergeExtra
:   lda z:MSnes                 ; the colours as the last table's (the other buffer): the same version, which the
    tax                         ; S-CPU does not move again; else a new one (TableCgVer, scpu.s OamPart)
    eor #$0100
    tay
    lda #$0080
    sta z:MI
:   lda f:SPRBANK,x
    phx
    tyx
    cmp f:SPRBANK,x
    plx
    bne @cgnew
    inx
    inx
    iny
    iny
    dec z:MI
    bne :-
    bra @cgver
@cgnew:
    inc z:CgVer
@cgver:
    lda z:MBuf
    tax
    sep #$20
    .a8
    lda z:CgVer
    sta f:TableCgVer,x
    rep #$20
    .a16
.ifdef DIAG
    lda f:SprFrame              ; diagnosis: the table whole, its entries and its OAM, by SprFrame AND 3 (VSatDone)
    and #$0003
    xba
    asl a
    asl a
    asl a
    sta z:MI
    clc
    adc #.loword(VSatDone)
    tay
    ldx #.loword(VSatLog)
    lda #$01FF
    phb
    mvn #^VSatLog, #^VSatDone
    plb
    lda z:MI
    clc
    adc #.loword(VSatDone) + $200
    tay
    lda z:OamW
    clc
    adc #.loword(OamBuf)
    tax
    lda #$021F
    phb
    mvn #^OamBuf, #^VSatDone
    plb
    lda z:MI
    tax
    lda f:VSatN
    sta f:VSatDone + $700,x
    lda f:SprFrame
    and #$00FF
    sta f:VSatDone + $702,x
    ; and each OAM object's cell with its graphics as they are now (CellSrc), 5 bytes an object at + $420: a
    ; checker draws the table from these, not from CellSrc later (a list may reload a cell after the table)
    txa
    clc
    adc #.loword(VSatDone) + $420
    tay                         ; Y: the record
    lda f:SprFrame
    and #$0003
    xba
    asl a
    asl a
    asl a
    asl a
    asl a                       ; x $2000
    sta z:PoolSnapAt
    ldx #$0000                  ; X: the object x 2
@rec:
    txa
    lsr a
    cmp z:OamIdx
    bcc :+
    jmp @recd
:   lda f:ObjCell,x
    phx
    tyx
    sta f:VSatDone & $FF0000,x
    and #$03FF
    sta z:MI
    asl a
    adc z:MI
    tax                         ; 3 x the cell
    lda f:CellSrc+1,x
    and #$FF00
    cmp #$4100                  ; a cell the game changes in place (vram.s CellPool, bank $41): its graphics
    bne @rom                    ; copied as they are now (PoolSnap), the record pointing there
    phy
    lda f:CellSrc,x
    pha
    lda z:PoolSnapAt
    tay                         ; its place: $43:(SprFrame AND 3) x $2000 + 256 k
    clc
    adc #$0100
    sta z:PoolSnapAt
    plx
    phx
    lda #$003F
    phb
    mvn #$41, #$43              ; the top half
    plb
    pla
    clc
    adc #$0080
    tax
    tya
    clc
    adc #$0040
    tay
    lda #$003F
    phb
    mvn #$41, #$43              ; the bottom half, 128 bytes on
    plb
    tya
    sec
    sbc #$00C0
    ply
    tyx
    sta f:VSatDone & $FF0000 + 2,x
    lda #$0043
    sta f:VSatDone & $FF0000 + 4,x
    bra @recn
@rom:
    lda f:CellSrc,x
    pha
    lda f:CellSrc+1,x
    tyx
    sta f:VSatDone & $FF0000 + 3,x
    pla
    sta f:VSatDone & $FF0000 + 2,x
@recn:
    plx
    iny
    iny
    iny
    iny
    iny
    inx
    inx
    jmp @rec
@recd:
.endif
    lda f:SprFrame
    and #$003F                  ; diagnosis: the uploads this table queued, the vertical blanks so far
    asl a
    asl a
    tax
    lda z:MBuf
    eor #$0001
    asl a
    tay
    phx
    tyx
    lda f:PendMark,x            ; the last table's mark
    plx
    eor #$FFFF
    sec
    adc f:CellUpCount
    sta f:VTabLog,x
    lda f:NmiCount
    sta f:VTabLog+2,x
    ; the hand-over: this table's upload mark and frame, then its number (OamSeq last: the S-CPU reads it first)
    lda z:MBuf
    asl a
    tax
    lda f:CellUpCount
    sta f:PendMark,x
    lda z:MBuf
    tax
    sep #$20
    .a8
    lda f:SprFrame
    sta f:PendSpr,x
    lda #$00
    sta z:TableOn
    lda f:OamSeq
    inc a
    sta f:OamSeq
    rep #$20
    .a16
    jsr PlanStep                ; the plan's loads due by this table, queued after its mark: it waits for none
@out:
    pld
    ply
    plx
    pla
    plp
    rts

; Each PC Engine palette in PalOver into a SNES palette used this table whose colours agree with it on every index
; both serve; its colours put at the indices only it uses, its objects' OAM palette set to that one. 16-bit.
MergeExtra:
    .a16
    .i16
    ldy #$0000                  ; each SNES palette's indices: those its PC Engine palette's cells use
@m0:
    tya
    tax
    sep #$20
    .a8
    lda f:SlotPalFrame,x
    cmp f:SprFrame
    bne :+
    lda f:SlotPal,x
    cmp #$10
    bcs :+
    rep #$20
    .a16
    and #$00FF
    bra :++
:   rep #$20
    .a16
    lda #$FFFF                  ; not used this table: no PC Engine palette's objects
:   jsr PalCellMask
    tya
    asl a
    tax
    lda z:MQ
    sta f:SlotMask,x
    iny
    cpy #$0008
    bne @m0
    ldy #$0000                  ; each extra palette
@q:
    tya
    asl a
    tax
    lda z:PalOver
    and f:Bit16,x
    bne :+
    jmp @qnext
:   tya
    jsr PalCellMask             ; MQ: the indices its objects' cells use
    tya
    xba
    lsr a
    lsr a
    lsr a
    sta z:MSh                   ; its colours in SprPalShadow
    lda #$0000
    sta z:MSlot
@try:
    lda z:MSlot                 ; SNES palette MSlot: used this table, and agreeing on the indices both serve
    tax
    sep #$20
    .a8
    lda f:SlotPalFrame,x
    cmp f:SprFrame
    bne @no8
    lda f:SlotPal,x
    cmp #$10                    ; the flat colours: never merged into
    beq @no8
    rep #$20
    .a16
    bra @yes
@no8:
    rep #$20
    .a16
    jmp @no
@yes:
    txa
    asl a
    tax
    lda f:SlotMask,x
    and z:MQ
    sta z:MI                    ; the shared indices
    lda z:MSlot
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc z:MSnes
    sta z:PalP                  ; the SNES palette's colours in SprCg
    phy
    ldy #$0000
@agree:
    tyx
    lda f:Bit16,x
    and z:MI
    beq @agreenext
    tya
    clc
    adc z:PalP
    tax
    lda f:SPRBANK,x
    pha
    tya
    clc
    adc z:MSh
    tax
    pla
    cmp f:SprPalShadow,x
    bne @disagree
@agreenext:
    iny
    iny
    cpy #$0020
    bne @agree
    ply
    bra @merge
@disagree:
    ply
@no:
    lda z:MSlot
    inc a
    sta z:MSlot
    cmp #$0008
    bne @try
    jsl NativeTrap              ; no SNES palette agrees with it: not merged (PLAN.md)
    .word $FFF4
@merge:
    phy
    ldy #$0000                  ; its colours at the indices only it uses
@put:
    tyx
    lda f:Bit16,x
    and z:MQ
    beq @putnext
    tya
    clc
    adc z:MSh
    tax
    lda f:SprPalShadow,x
    pha
    tya
    clc
    adc z:PalP
    tax
    pla
    sta f:SPRBANK,x
@putnext:
    iny
    iny
    cpy #$0020
    bne @put
    ply
    lda z:MSlot                 ; the SNES palette serves its indices too
    asl a
    tax
    lda f:SlotMask,x
    ora z:MQ
    sta f:SlotMask,x
    lda z:MBuf                  ; the table's map
    asl a
    asl a
    asl a
    asl a
    sta z:MI
    tya
    clc
    adc z:MI
    tax
    sep #$20
    .a8
    lda z:MSlot
    sta f:TablePalOf,x
    rep #$20
    .a16
    ldx #$0000                  ; its objects' OAM palette
@obj:
    txa
    cmp z:OamIdx
    bcs @qnext
    sep #$20
    .a8
    tya
    cmp f:ObjPal,x
    bne @objnext
    rep #$20
    .a16
    phx
    txa
    asl a
    asl a
    clc
    adc z:OamW
    tax
    sep #$20
    .a8
    lda z:MSlot
    asl a
    sta z:MI
    lda f:OamBuf+3,x
    and #$F1
    ora z:MI
    sta f:OamBuf+3,x
    rep #$20
    .a16
    plx
@objnext:
    rep #$20
    .a16
    inx
    bra @obj
@qnext:
    rep #$20
    .a16
    iny
    cpy #$0010
    beq :+
    jmp @q
:   rts

; A (16-bit): a PC Engine palette ($FFFF none) -> MQ: the colour indices the cells of this table's objects drawn with
; it use (a cell changed in place, in CellPool: all fifteen). X, Y kept. 16-bit.
PalCellMask:
    .a16
    .i16
    phx
    phy
    sta z:MP
    lda #$0000
    sta z:MQ
    ldx #$0000
@obj:
    txa
    cmp z:OamIdx
    bcs @out
    sep #$20
    .a8
    lda f:ObjPal,x
    cmp z:MP
    rep #$20
    .a16
    bne @next
    lda z:MP+1
    and #$00FF
    bne @next
    phx
    txa
    asl a
    tax
    lda f:ObjCell,x
    ldy #$0001
    bit #$8000
    beq :+
    ldy #$0004                  ; a 32 x 32 object: its four cells
:   and #$03FF
@cell:
    pha
    jsr CellMaskOf
    ora z:MQ
    sta z:MQ
    pla
    inc a
    dey
    bne @cell
    plx
@next:
    inx
    bra @obj
@out:
    ply
    plx
    rts

; A (16-bit): a PC Engine cell -> A its colour index mask: from CELL_MASKS for graphics in the lists' blob, all
; fifteen for graphics in CellPool or none loaded. X changed. 16-bit.
CellMaskOf:
    .a16
    .i16
    sta z:MI
    asl a
    adc z:MI
    tax
    lda f:CellSrc+2,x
    and #$00FF
    cmp #VLISTS_BANK
    bcc @all
    sec
    sbc #VLISTS_BANK
    xba
    asl a
    asl a
    asl a                       ; (bank - the blob's first) << 11 ...
    sta z:MI
    lda f:CellSrc,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; ... | address >> 5: the 64-byte half's mask, 2 bytes each
    ora z:MI
    tax
    lda f:CELL_MASKS,x          ; the top half's, and the bottom half's 128 bytes on
    ora f:CELL_MASKS+4,x
    rts
@all:
    lda #$FFFE
    rts
