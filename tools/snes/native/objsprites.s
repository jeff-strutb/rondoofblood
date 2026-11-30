; objsprites.s -- the frame's sprites, native (PLAN.md 4c): WriteObjectSprites and EmitObjectSprites (layer_draw.s,
; 00D1:000 and 066) hand-ported to write the SNES's OAM straight from the game's object state and the build's
; metasprites (tools/snes/port/sprgen.py, sprdata.inc). No PC Engine sprite table: each part's tests (on the picture,
; the 64-sprite budget) are the C's, and the RAM the C leaves (zTemp08-0F, zTemp10-12, $13-$17, $D9, $DA, zVdcReg) is
; left the same; zTemp00-07 (the SAT entry the C builds) are not written (ruling: the SAT buffer goes).
;
; Where an object's tiles are: set 0 (Richter) in his fixed cells of T2; sets 1, 3, 4, 8 (the input-driven objects)
; dynamic (design B, ANALYSIS-STAGE0.md; Jeff's "share loaded pieces"): each band has a common table of its own, T2
; for the top band and T4 for the lower (OBSEL's base switched at the band line), Richter's fixed cells in both; each
; 16 x 16 or 32 x 32 piece a shown object draws is given a place in its band's table (near the line: one index in
; both) the first time it is wanted and kept while any shown object uses it, its graphics (CellSrc) uploaded through
; the ring, held until its table is on the picture; sets 5 and 6 in T3 (the top band) and T5-T7 (the lower band, the
; table chosen per game frame),
; their tiles from the game frame's state (SdStateG / SdStatePh) and their cells loaded ahead by the schedule (SdLoads).
;
; The hand-over (scpu.s SprVblank): the table is built in OAM buffer SprSeq+1 AND 1 with its sprite colours, the
; lower band's OBSEL, the slots' wanted graphics; then SprSeq moves on. Cell uploads go into a ring (CellRing) the
; S-CPU empties as its vertical blanks allow.
.p816
.smart -
.include "native.inc"
.include "ram.inc"
.include "sprdata.inc"

.export Native_WriteObjectSprites, Native_loose_0261_000, SprInit, SprHomeUpload, SprCellDirty

; I-RAM, shared with the S-CPU (native.inc's $02D0 on)
SprSeq   = $02D0                ; the tables finished (8-bit, counting)
SprShown = $02D1                ; the S-CPU: the table on screen
RingTail = $02D2                ; 16-bit: the ring's next free entry (the SA-1)
RingHead = $02D4                ; 16-bit: the ring's next entry to move (the S-CPU)
SprG     = $02D6                ; 16-bit: the game frame of the last table finished
SprGOn   = $02D8                ; 1: g counts (game mode $05)
Ring2Tail = $02DA               ; 16-bit: the dynamic pieces' ring's next free entry (the SA-1)
Ring2Head = $02DC               ; 16-bit: its next entry to move (the S-CPU: before the build's ring)
; BW-RAM bank $42
CellRing = $420400              ; 256 x 8: source (3), due game frame (low byte), VRAM word (2), bytes (2)
CellRing2 = $425000             ; 256 x 8: the dynamic pieces' uploads, as CellRing; the bytes' high byte 1: held
                                ; until the table due by is on the picture
CellDirty = $420C00             ; 512: a cell the game edited this table (vram.s), its places to get it
DirtyList = $420E00             ; 64 x 2: those cells
DirtyN   = $420E80              ; 2
HandOver = $421400              ; 4 x 32 by buffer: OAM changed, the palettes changed (a bit each), OBSEL lower, g (low
                                ; byte), the OAM entries used (+4, 2 bytes), the palettes given (+6, a bit each)
OAMB     = $40E000              ; 4 x $220 by buffer: OAM (ANALYSIS-STAGE0.md 3.16)
CGB      = $40E900              ; 4 x $100 by buffer: the sprite colours (CGRAM $80-$FF)
SprCount = $421480              ; the counters (16-bit each): +0 vertical blanks ending with loads due not done,
                                ; +2 the most cells waiting then, +4 objects with no slot or a frame larger than it,
                                ; +6 sprite palettes past the 8 a table can give (PalSlot), +8 objects past
                                ; OAM's 128, +10 objects whose set or frame has no metasprite, +12 loads posted late,
                                ; +14 objects on the picture whose cell has no place in the state (sets 5, 6),
                                ; +16 vertical blanks ending with cells due by the table shown not loaded (late), +18
                                ; those cells, +20 and +22 the fewest and most cells moved in a vertical blank the line
                                ; limit ended, +24 the most cells late at once (scpu.s SprRing); +4 dynamic pieces with
                                ; no place in the pool (not drawn), +26 the most pool places in use, +28 the dynamic
                                ; cells uploaded (counting)
; the native direct page ($00:0400)
DP       = $0400
Rec      = $00                  ; 3: the frame's record
RecY     = $03                  ; 2: the read place in it
Obj      = $05                  ; 2: the object (high byte 0)
NParts   = $07
Part     = $08                  ; the part's index
Y16      = $09                  ; 2: the part's Y (biased +$40)
X16      = $0B                  ; 2: its X (biased +$20)
Attr     = $0D                  ; the part's attribute (the C's zTemp01)
OamI     = $0E                  ; 2: OAM index (objects)
OamP     = $10                  ; 3: the OAM buffer
Base     = $13                  ; 2: the tile base (slot sets)
Draw     = $15                  ; 0: the object is not drawn (no slot), else drawn
NObj     = $16
Desc     = $17                  ; 2: the frame description's address
Tmp      = $19                  ; 4
G        = $1D                  ; 2: the game frame
LastTick = $1F
GPart    = $20                  ; the part of the graphics (0-4)
State    = $21                  ; 3: the state's record (sets 5, 6)
Lower    = $24                  ; the lower band's table (0-2)
LoadP    = $25                  ; 3: the next load to post
Phase    = $28                  ; 2: the loop's phase
Buf      = $2A                  ; 0, 1
SetTab   = $2B                  ; 3: the set's frame table
PalUse   = $2E                  ; 2: the palettes drawn this table (bit n: PC Engine palette n)
ObjY     = $30                  ; 2
ObjX     = $32                  ; 2
SlotI    = $34                  ; the object's sprite slot
CgP      = $35                  ; 3
List     = $38                  ; 3: the object list
LoadPh   = $3B                  ; 3: the loop's loads' next
Cnt      = $3E                  ; 2
HiB      = $40                  ; OamHigh's bits
GfxP     = $41                  ; 3: the slot set's graphics table
FIx      = $44                  ; 2
Due      = $46                  ; 2: the game frame a load posted now is due by (its low byte goes into the ring)
Tile     = $48                  ; 2: a dynamic piece's tile (9 bits)
U        = $4A                  ; 2: a dynamic unit: its cell, + $8000 a 32 x 32 piece
Kq       = $4C                  ; 2
Src      = $4E                  ; 4: a cell's graphics (3)
Wd       = $52                  ; 2
HoldW    = $54                  ; 2: while posting held uploads, ($80 + the table's sequence AND $7F) x $100: the
                                ; ring entry's last byte; the S-CPU moves it once that table is shown (SprShown)
Band     = $56                  ; 2: the piece's band as a unit's bits: $1000 top (T2), $2000 lower (T4), $3000 both
Wd2      = $58                  ; 2
Ub       = $5A                  ; 2: the band bits of the uploads being posted
Wd3      = $5C                  ; 2: UnitIx's
Near     = $5E                  ; 2: the place the table's last 16 x 16 unit got ($FFFF none yet): a row run
Pk       = $60                  ; 2: DynAllocPend's and PatchOam's index
Lb       = $62                  ; 2: the list's offset in bank $42 (LIST0 + $1800 x buffer)
Nr       = $64                  ; 2: runs
No       = $66                  ; 2: entries placed in Ord
Ne       = $68                  ; 2: the table's held entries
Dst      = $6A                  ; 3: a staged half's place
Cum      = $6E                  ; 2: the cost so far / 8
Tot0     = $70                  ; 2: the first pair's halves
; the dynamic pool (BW-RAM bank $42). A unit: its cell (bits 0-8), its band (bits 12-13: 1 top, 2 lower, 3 both),
; bit 15 a 32 x 32 piece from the cell; its kind v = 3 x (32 x 32) + band - 1 (0-5) picks its row of the tables
DynTileB = $422400              ; 6 x 512 x 2: by kind and cell, the unit's tile (T2's and T4's tiles are the same
                                ; numbers: 0-255 of each band's base; $FFFF none)
DynGenB  = $423C00              ; 6 x 512: the table that last drew it (TabGen)
PlaceUnit = $424800             ; 128 x 2: each place's unit ($FFFF free, $FFFE fixed): 0-63 T2, 64-127 T4 (8 y + x)
DynList  = $424900              ; 128 x 2: the units placed
DynN     = $424A00              ; 2: how many
TabGen   = $424A02              ; 1: the tables made (counting)
DynUsed  = $424A04              ; 2: the places in use (both bands)
UpList   = $424C00              ; 128 x 4: this table's dynamic uploads (cell + band bits, tile), posted at its end
UpN      = $424E00              ; 2
TabPalSlot = $424F00            ; 16: this table's SNES sprite palette for each PC Engine one ($FF none yet)
TabPalOf = $424F10              ; 8: this table's PC Engine palette in each SNES one ($FF none)
PrevSlot = $424F18              ; 16: each PC Engine palette's SNES one in the table before (kept when free)
PendU    = $429400              ; 64 x 2: the units waiting for a place this table, in drawing order
PendN    = $429480              ; 2
PEND_MAX = 64
Patch    = $429500              ; 128 x 4: the OAM entries waiting for their unit's tile: OAM byte offset, unit
PatchN   = $429700              ; 2
; the table's upload list (ANALYSIS-STAGE0.md 3.10-3.15): one per buffer at LIST0 + $1800 x buffer: +0 starts,
; +2 the last start's channels ($03 one run, $0F two), +4 its cost (master clocks / 8, the starts' with the S-CPU's
; set-up), +6 1: left in the held ring (too many halves: scpu.s SprRing moves them), +8 the first pair's data,
; +10 the second's (BW-RAM bank $42 offsets); +$20 the starts, 6 bytes each (cumulative cost / 8, the two runs'
; sizes); +$1A0 the first pair's VRAM words, +$220 the second's; +$300 the staged halves, the first pair's runs then
; the second's
LIST0    = $42A000              ; 4 x LIST_SZ by buffer
LIST_SZ  = $1800
LIST_MAX = 80                   ; halves a table at most (more: left in the held ring, counted SprCount+36)
SlotE    = $429800              ; 256 x 2: a T2/T4 half's slot (128 a table: tile row x 8 + place column) -> its entry's
                                ; ring offset + 1 (0: none)
RowT     = $429A00              ; 32: the tile rows touched
RunW     = $429B00              ; 128 x 2: each run's first VRAM word
RunN     = $429C00              ; 128 x 2: its halves
RunE     = $429D00              ; 128 x 2: its first in Ord
Ord      = $429E00              ; 96 x 2: the entries' ring offsets in run order
LastN    = $429F00              ; 2: the table before's OAM entries used
RUN0_8   = 35                   ; a run's cost beyond its bytes / 8 (280: costs.txt, two a start)
HALF_8   = 66                   ; a half's bytes / 8 (528)

.segment "GAME"
.a8
.i8
Native_loose_0261_000:
Native_WriteObjectSprites:
    jsl WriteObjectSpritesFar
    rts

.segment "SPRBANK"

; The SA-1's state at boot (sa1.s): no table yet, the ring empty, g off.
SprInit:
    php
    rep #$30
    .a16
    .i16
    lda #$0000
    sta f:RingTail
    sta f:RingHead
    sta f:Ring2Tail
    sta f:Ring2Head
    sta f:SprG
    sep #$20
    .a8
    sta f:SprSeq
    sta f:SprShown
    sta f:SprGOn
    rep #$20
    .a16
    ldx #$003E
:   sta f:SprCount,x
    dex
    dex
    bpl :-
    sta f:DynN
    sta f:DynUsed
    sta f:UpN
    sta f:PendN
    sta f:PatchN
    lda #128
    sta f:LastN
    lda #$0000
    sta f:DP+HoldW
    sep #$20
    .a8
    sta f:TabGen
    rep #$20
    .a16
    ldx #$17FE                  ; the dynamic pool empty: no tiles, no uses
:   lda #$FFFF
    sta f:DynTileB,x
    dex
    dex
    bpl :-
    ldx #$0BFE
:   lda #$0000
    sta f:DynGenB,x
    dex
    dex
    bpl :-
    ldx #$000F                  ; no palette given before
    lda #$FFFF
:   sta f:PrevSlot,x
    dex
    dex
    bpl :-
    ldx #$00FE                  ; every place free but the fixed ones (Richter's, in T2 and T4 alike)
:   lda #$FFFF
    sta f:PlaceUnit,x
    dex
    dex
    bpl :-
    ldx #$003F
@fx:
    lda f:SdT2Fixed,x
    and #$00FF
    beq :+
    phx
    txa
    asl a
    tax
    lda #$FFFE
    sta f:PlaceUnit,x
    sta f:PlaceUnit+128,x
    plx
:   dex
    bpl @fx
    lda #$0000
    ldx #$003E
:   sta f:HandOver,x
    dex
    dex
    bpl :-
    sta f:DirtyN
    ldx #$01FE
:   sta f:CellDirty,x
    dex
    dex
    bpl :-
    plp
    rtl

.a8
.i8
WriteObjectSpritesFar:
    phb
    phd
    php
    rep #$30
    .a16
    .i16
    lda #DP
    tcd
    sep #$20
    .a8
:   lda f:SprSeq                ; at most three tables not yet shown (four buffers: this one's is the oldest's)
    sec
    sbc f:SprShown
    cmp #$03
    bcs :-
    jsr GameFrame
    lda f:TabGen                ; a new table: the dynamic pieces it draws marked with this
    inc a
    sta f:TabGen
    ldx #$0017                  ; and no SNES sprite palette given yet
    lda #$FF
:   sta f:TabPalSlot,x
    dex
    bpl :-
    ; the table's buffer, its OAM
    lda f:SprSeq
    inc a
    and #$03
    sta z:Buf                   ; four buffers (OAM, colours, hand-over, list) by the table's sequence AND 3
    rep #$20
    .a16
    and #$00FF
    sta z:Tmp
    xba
    lsr a                       ; $80 x buffer
    sta z:Tmp+2
    lsr a
    lsr a
    lsr a
    lsr a                       ; 8 x buffer
    clc
    adc z:Tmp+2
    asl a
    asl a                       ; $220 x buffer = 4 x ($80 + 8) x buffer
    clc
    adc #.loword(OAMB)
    sta z:OamP
    sep #$20
    .a8
    lda #^OAMB
    sta z:OamP+2
    rep #$20
    .a16
    stz z:OamI
    stz z:PalUse
    ldy #512                    ; the high table cleared (OamHigh ORs into it)
:   lda #$0000
    sta [OamP],y
    iny
    iny
    cpy #544
    bne :-
    sep #$20
    .a8
    ; the C's start: zVdcReg 2 (SelectVramData last); 63 sprites, 88 objects; the list by zRasterStage
    lda #$02
    sta f:zVdcReg
    lda #$3F
    sta f:$000017
    lda #$58
    sta f:$000015
    rep #$20
    .a16
    lda f:zRasterStage
    and #$00FF
    asl a
    tax
    lda f:SdListPtr,x
    sep #$20
    .a8
    sta f:zTemp12
    xba
    sta f:$000013
    rep #$20
    .a16
    txa
    lsr a
    sta z:Tmp
    asl a
    asl a
    asl a
    sta z:Tmp+2                 ; 8 x stage
    lda z:Tmp
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc z:Tmp+2
    clc
    adc z:Tmp+2
    clc
    adc z:Tmp+2                 ; 64 s + 24 s = 88 s
    clc
    adc #.loword(SdLists)
    sta z:List
    sep #$20
    .a8
    lda #^SdLists
    sta z:List+2
    ldy #$0000
@walk:
    lda [List],y
    iny
    rep #$20
    .a16
    and #$00FF
    sta z:Obj
    tya
    sep #$20
    .a8
    sta f:$0000DA
    ldx z:Obj
    lda a:OBJ_FRAME,x
    beq @next
    lda a:OBJ_SPRITE_ATTR,x
    and #$10
    beq :+
    txa
    eor f:zFrameTick
    and #$01
    beq @next
:   txa
    sta f:zRichterObject
    phy
    jsr Emit
    ply
    bcs @done                   ; the 64 sprites' room ran out: the C returns at once
@next:
    lda f:$000015
    dec a
    sta f:$000015
    bne @walk
@done:
    jsr Finish
    plp
    pld
    plb
    rtl

; ---- the game frame: g (zFrameTick unwrapped from the first frame in game mode $05), its part, the state of sets
; 5 and 6, the loads due by it posted into the ring.
GameFrame:
    .a8
    .i16
    lda f:zGameMode
    cmp #$05
    beq :+
    lda #$00
    sta f:SprGOn
    rts
:   lda f:SprGOn
    bne @on
    lda #$01
    sta f:SprGOn
    rep #$20
    .a16
    lda #$0001                  ; g 1: the timeline's g 0 is the stage's first frame in mode $05 (sprlayout.py
    sta z:G                     ; trace_frames), one tick before its first object write (the stage's loading between)
    lda #.loword(SdLoads)
    sta z:LoadP
    lda #.loword(SdLoadsPh)
    sta z:LoadPh
    sep #$20
    .a8
    lda #^SdLoads
    sta z:LoadP+2
    lda #^SdLoadsPh
    sta z:LoadPh+2
    lda f:zFrameTick
    sta z:LastTick
    bra @g
@on:
    lda f:zFrameTick
    sec
    sbc z:LastTick
    rep #$21
    .a16
    and #$00FF
    adc z:G
    sta z:G
    sep #$20
    .a8
    lda f:zFrameTick
    sta z:LastTick
@g:
    rep #$20
    .a16
    lda z:G
    sta f:SprG
    ; the part: SdParts' entries at or below g
    ldx #$0000
@pl:
    cpx #$0008
    beq @pd
    lda f:SdParts+2,x           ; the next part's first game frame
    cmp z:G
    beq @pi
    bcs @pd
@pi:
    inx
    inx
    bra @pl
@pd:
    txa
    lsr a
    sep #$20
    .a8
    sta z:GPart
    rep #$20
    .a16
    ; the state: by g before SdNAbs, else by the loop's phase
    lda z:G
    cmp #SdNAbs
    bcs @loop
    asl a
    tax
    lda f:SdStateG,x
    bra @st
@loop:
    sec
    sbc #SdLoop0
:   cmp #SdLoop
    bcc :+
    sbc #SdLoop
    bra :-
:   sta z:Phase
    asl a
    tax
    lda f:SdStatePh,x
@st:
    sta z:Tmp                   ; x 8
    asl a
    asl a
    asl a
    clc
    adc #.loword(SdState)
    sta z:State
    sep #$20
    .a8
    lda #^SdState
    sta z:State+2
    ldy #$0006
    lda [State],y
    sta z:Lower
    ; the loads due: the absolute list's entries with g at or below this one; in the loop, the phase list's
    rep #$20
    .a16
    lda z:G
    cmp #SdNAbs
    bcs @ph
@abs:
    lda [LoadP]
    cmp #$FFFF
    beq @ldone
    cmp z:G
    beq :+
    bcs @ldone
:   ldx z:LoadP
    jsr PostLoad
    lda z:LoadP
    clc
    adc #$0008
    sta z:LoadP
    bra @abs
@ph:
    lda [LoadPh]
    cmp #$FFFF
    bne :+
    lda z:Phase                 ; the list's end: from its start at phase 0
    bne @ldone
    lda #.loword(SdLoadsPh)
    sta z:LoadPh
    lda [LoadPh]
    cmp #$FFFF
    beq @ldone
:   cmp z:Phase
    bne @ldone
    ldx z:LoadPh
    phd
    jsr PostLoadPh
    pld
    lda z:LoadPh
    clc
    adc #$0008
    sta z:LoadPh
    bra @ph
@ldone:
    sep #$20
    .a8
    rts

; the load at [LoadP] (or [LoadPh]): its 64 bytes of the cell's top half and 64 of its bottom half into the ring
PostLoad:
    .a16
    ldy #$0007
    lda [LoadP],y               ; frames ahead of its due frame, from its own game frame
    and #$00FF
    clc
    adc [LoadP]
    sta z:Due
    ldy #$0002
    lda [LoadP],y               ; VRAM word
    sta z:Tmp
    ldy #$0004
    lda [LoadP],y               ; source low
    sta z:Tmp+2
    ldy #$0006
    lda [LoadP],y
    and #$00FF
    tax                         ; source bank
    bra PostCell
PostLoadPh:
    .a16
    ldy #$0007
    lda [LoadPh],y
    and #$00FF
    clc
    adc z:G
    sta z:Due
    ldy #$0002
    lda [LoadPh],y
    sta z:Tmp
    ldy #$0004
    lda [LoadPh],y
    sta z:Tmp+2
    ldy #$0006
    lda [LoadPh],y
    and #$00FF
    tax
; PostCell into the held ring (CellRing2): the fixed places' uploads (SprHomeUpload), held as HoldW says
PostCell2:
    .a16
    lda z:Tmp+2
    ldy z:Tmp
    jsr CellRing2Push
    lda z:Tmp
    clc
    adc #$0100
    tay
    lda z:Tmp+2
    clc
    adc #$0080
    jsr CellRing2Push
    rts

; HoldW for uploads belonging to the table being made: SprSeq + 1 (its sequence once handed over), as $80 + its
; seven low bits in the entry's last byte. 16-bit.
HoldSeq:
    .a16
    lda f:SprSeq
    inc a
    and #$007F
    ora #$0080
    xba
    sta z:HoldW
    rts

; a cell (Tmp: VRAM word of its top half; Tmp+2, X: its graphics' top half, the bottom half 128 bytes on) into the ring
PostCell:
    .a16
    lda z:Tmp+2
    ldy z:Tmp
    jsr CellRingPush
    lda z:Tmp
    clc
    adc #$0100                  ; the bottom half: 16 tiles on
    tay
    lda z:Tmp+2
    clc
    adc #$0080
    jsr CellRingPush
    rts

; A (16-bit): the source's low 16 bits, X its bank, Y the VRAM word: 64 bytes into the ring. Waits while it is full.
; X and Y kept.
CellRingPush:
    .a16
    .i16
    phx
    pha
:   lda f:RingTail
    sec
    sbc f:RingHead
    and #$00FF
    cmp #$00FF
    beq :-                      ; full: the S-CPU empties it at its vertical blank
    lda f:RingTail
    and #$00FF
    asl a
    asl a
    asl a
    tax
    pla
    sta f:CellRing,x
    lda 1,s                     ; the bank
    sta f:CellRing+2,x
    sep #$20
    .a8
    lda z:Due                   ; the due frame's low byte (the S-CPU's lateness count)
    sta f:CellRing+3,x
    rep #$20
    .a16
    tya
    sta f:CellRing+4,x
    lda #64                     ; the build's loads: never held (their places are not on the picture)
    sta f:CellRing+6,x
    lda f:RingTail
    inc a
    sta f:RingTail
    plx
    rts

; CellRingPush for the dynamic pieces' ring (CellRing2): A the source's low 16 bits, X its bank, Y the VRAM word;
; due Due, held by HoldW. X kept. 16-bit.
CellRing2Push:
    .a16
    .i16
    phx
    pha
:   lda f:Ring2Tail
    sec
    sbc f:Ring2Head
    and #$00FF
    cmp #$00FF
    beq :-                      ; full: the S-CPU empties it at its vertical blank
    lda f:Ring2Tail
    and #$00FF
    asl a
    asl a
    asl a
    tax
    pla
    sta f:CellRing2,x
    lda 1,s                     ; the bank
    sta f:CellRing2+2,x
    sep #$20
    .a8
    lda z:Due
    sta f:CellRing2+3,x
    rep #$20
    .a16
    tya
    sta f:CellRing2+4,x
    lda #64
    ora z:HoldW
    sta f:CellRing2+6,x
    lda f:Ring2Tail
    inc a
    sta f:Ring2Tail
    plx
    rts

; X (16-bit): a cell the game edited in place (vram.s): its fixed places get its graphics at the table's end.
; Every register kept.
SprCellDirty:
    php
    rep #$30
    .a16
    .i16
    pha
    phx
    lda f:CellDirty,x
    and #$00FF
    bne @out                    ; already listed
    sep #$20
    .a8
    lda #$01
    sta f:CellDirty,x
    rep #$20
    .a16
    lda f:DirtyN
    cmp #64
    bcs @out
    asl a
    tax
    lda 1,s                     ; the cell
    sta f:DirtyList,x
    lda f:DirtyN
    inc a
    sta f:DirtyN
@out:
    plx
    pla
    plp
    rtl

; A cell's fixed places (SdHome: Richter's in T2, the shared and streamed ones in T3-T6) given its graphics again:
; X the cell, A (16-bit) and Y the graphics' source (low 16 bits, bank). 16-bit A and X. Used by the lists' cell ops
; (vlist.s) and the in-place edits (vram.s). Every register kept.
SprHomeUpload:
    .a16
    .i16
    php
    phd
    pha
    phx
    phy
    pea DP
    pld
    sta z:Tmp+2
    tya
    sta z:Cnt
    txa
    asl a
    asl a
    asl a
    tax
    lda z:G                     ; due by the table being made
    sta z:Due
    jsr HoldSeq                 ; held until that table is on the picture (the game changes the cell for it)
    ldy #$0004
@h:
    lda f:SdHome,x
    beq @hdone
    sta z:Tmp
    phx
    phy
    ldx z:Cnt
    jsr PostCell2
    ply
    plx
    inx
    inx
    dey
    bne @h
@hdone:
    lda 5,s                     ; the cell's graphics into its dynamic places too, if it has any
    sta z:Src
    lda 1,s
    sta z:Src+2
    lda 3,s
    jsr DynReup
    stz z:HoldW
    ply
    plx
    pla
    pld
    plp
    rtl

; ---- one object (Obj): EmitObjectSprites. C set: the room for sprites ran out (the C's N).
Emit:
    .a8
    .i16
    ldx z:Obj
    ; zTemp08-09 Y + $40, zTemp0A-0B X + $20, zTemp0D facing, $14 the flip, zTemp0E-0F the palette byte
    lda a:OBJ_Y_LO,x
    clc
    adc #$40
    sta f:zTemp08
    lda a:OBJ_Y_HI,x
    adc #$00
    sta f:zTemp09
    lda a:OBJ_X_LO,x
    clc
    adc #$20
    sta f:zTemp0A
    lda a:OBJ_X_HI,x
    adc #$00
    sta f:zTemp0B
    lda a:OBJ_FACING_LEFT,x
    sta f:zTemp0D
    lda a:OBJ_SPRITE_FLIP,x
    sta f:$000014
    lda a:OBJ_SPRITE_ATTR,x
    sta f:zTemp0E
    and #$0F
    sta f:zTemp0F
    ; the set's frame table: sets 5 and 6 from the state
    lda a:OBJ_SPRITE_SET,x
    cmp #$09
    bcc :+
    jmp NoRecord
:   cmp #$05
    beq @s5
    cmp #$06
    beq @s6
    rep #$20
    .a16
    and #$00FF
    sta z:Tmp
    asl a
    adc z:Tmp
    tax
    lda f:SdSets,x
    sta z:SetTab
    lda f:SdSets+1,x
    sta z:SetTab+1
    bra @tab
@s5:
    rep #$20
    .a16
    lda [State]
    sta z:SetTab
    ldy #$0001
    lda [State],y
    sta z:SetTab+1
    bra @tab
@s6:
    rep #$20
    .a16
    ldy #$0003
    lda [State],y
    sta z:SetTab
    ldy #$0004
    lda [State],y
    sta z:SetTab+1
@tab:
    lda z:SetTab
    ora z:SetTab+1
    bne :+
    sep #$20
    .a8
    jmp NoRecord
:   .a16
    ldx z:Obj
    lda a:OBJ_FRAME,x
    and #$00FF
    sta z:Tmp
    asl a
    adc z:Tmp
    tay
    lda [SetTab],y
    sta z:Rec
    iny
    lda [SetTab],y
    sta z:Rec+1
    ora z:Rec
    bne :+
    sep #$20
    .a8
    jmp NoRecord
:   .a16                        ; the record: parts, the description's address
    lda [Rec]
    and #$00FF
    sta z:NParts
    ldy #$0001
    lda [Rec],y
    sta z:Desc
    lda #$0003
    sta z:RecY
    sep #$20
    .a8
    ; where its tiles are
    stz z:Base
    stz z:Base+1
    lda #$01
    sta z:Draw
    ldx z:Obj
    lda a:OBJ_SPRITE_SET,x
    cmp #$05
    beq @tiles
    cmp #$06
    beq @tiles
    lda #$02                    ; sets 0 (Richter), 1, 3, 4, 8: dynamic, each piece placed as it is drawn (Objects)
    sta z:Draw
@tiles:
    lda z:NParts
    bne :+
    ; no parts: zTemp10-11 the description's address, $16 0
    rep #$20
    .a16
    lda z:Desc
    sta f:zTemp10
    sep #$20
    .a8
    lda #$00
    sta f:$000016
    clc
    rts
:   sta f:$000016
    stz z:Part
@part:
    ; Y: zTemp08-09 + the part's dy (signed)
    ldy z:RecY
    lda [Rec],y
    rep #$20
    .a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:   clc
    adc f:zTemp08
    sta z:Y16
    sep #$20
    .a8
    ; shown: high 0; or high 1 and low below $30
    xba
    beq @yok
    cmp #$01
    bne @skip
    lda z:Y16
    cmp #$30
    bcs @skip
@yok:
    ; X: the facing's offset (right at +1, left at +2)
    ldy z:RecY
    iny
    lda f:zTemp0D
    beq :+
    iny
:   lda [Rec],y
    rep #$20
    .a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:   clc
    adc f:zTemp0A
    sta z:X16
    sep #$20
    .a8
    xba
    bne @xhi
    ; high 0: shown when low is at least the width's least ($81A1: 16 for 16 wide, 0 for 32)
    ldy z:RecY
    iny
    iny
    iny
    lda [Rec],y
    beq :+
    jmp @xok                    ; 32 wide: any low byte
:   lda z:X16
    cmp #$10
    bcs @xok
    bra @skip
@xhi:
    bmi @skip
    cmp #$01
    bne @skip
    lda z:X16
    cmp #$20
    bcs @skip
@xok:
    jsr Shown
    bcc @skip
    ; the room ran out after this part: zTemp10-11 the description + 1 + 5 x the part, $16 the parts left
    jsr LeftTen
    lda z:NParts
    sec
    sbc z:Part
    sta f:$000016
    sec
    rts
@skip:
    jsr NextPart
    inc z:Part
    lda z:Part
    cmp z:NParts
    beq :+
    jmp @part
:   jsr LeftTen
    lda #$00
    sta f:$000016
    clc
    rts

; zTemp10-11: the description's address + 1 + 5 x Part
LeftTen:
    .a8
    rep #$20
    .a16
    lda z:Part
    and #$00FF
    sta z:Tmp
    asl a
    asl a
    adc z:Tmp
    sec
    adc z:Desc
    sta f:zTemp10
    sep #$20
    .a8
    rts

; RecY past the part's record (7 bytes and 4 an object, both facings)
NextPart:
    .a8
    ldy z:RecY
    iny
    iny
    iny
    iny
    iny
    lda [Rec],y
    iny
    clc
    adc [Rec],y
    rep #$20
    .a16
    and #$00FF
    asl a
    asl a
    sta z:Tmp
    tya
    sec
    adc z:Tmp
    sta z:RecY
    sep #$20
    .a8
    rts

; an object on the picture whose flags (bit 2) say its cell has no place in the state (sets 5 and 6: off the picture
; wherever the build's timeline uses the state): counted (SprCount+14); Z clear. Y the object's tile byte; A 16-bit.
Unplaced:
    .a16
    iny
    lda [Rec],y
    dey
    and #$0004
    beq :+
    lda f:SprCount+14
    inc a
    sta f:SprCount+14
    lda #$0001
:   rts

; a set or frame with no metasprite: nothing drawn (counted); the C's RAM as far as it is known
NoRecord:
    .a8
    rep #$20
    .a16
    lda f:SprCount+10
    inc a
    sta f:SprCount+10
    sep #$20
    .a8
    clc
    rts

; the part shown: its attribute as the C makes it, its objects into OAM; then the room: C set when it ran out
Shown:
    .a8
    ldy z:RecY
    iny
    iny
    iny
    iny
    lda [Rec],y                 ; b4: priority, the pattern's bits, palette
    sta z:Tmp
    lda f:zTemp0E
    bpl @n80
    lda z:Tmp                   ; bit 7: the part's priority, the object's palette
    and #$80
    ora f:zTemp0F
    bra @a
@n80:
    and #$40
    beq @own
    lda z:Tmp                   ; bit 6: the part's byte plus the palette, AND $8F
    clc
    adc f:zTemp0F
    and #$8F
    bra @a
@own:
    lda z:Tmp
    and #$8F
@a:
    sta z:Attr
    lda f:$000014
    and #$80
    eor z:Attr
    sta z:Attr
    lda z:Draw
    beq @room
    jsr Objects
@room:
    lda f:$000017
    dec a
    sta f:$000017
    bmi :+
    clc
    rts
:   sec
    rts

; the part's objects for its facing into OAM: each on the picture, while OAM has room
Objects:
    .a8
    ; the SNES palette: SdPal by part and the palette nibble; the palette drawn noted
    lda z:Attr
    and #$0F
    sta z:Tmp+2
    rep #$20
    .a16
    and #$00FF
    asl a
    tax
    lda f:Bit16T,x
    tsb z:PalUse
    sep #$20
    .a8
    lda z:Tmp+2
    jsr PalSlot                 ; this table's SNES palette for it (given on its first use in the table)
    asl a
    sta z:Tmp+2                 ; ppp in bits 1-3
    lda z:Attr
    bmi :+
    lda #$10                    ; behind the background: priority 1
    bra :++
:   lda #$20                    ; in front: priority 2
:   ora z:Tmp+2
    sta z:Tmp+3                 ; the OAM attribute's priority and palette
    ; the facing's object list: after the part's 7 bytes, the right's, then the left's
    ldy z:RecY
    iny
    iny
    iny
    iny
    iny
    lda [Rec],y                 ; objects right
    sta z:NObj
    iny
    lda f:zTemp0D
    beq :+
    lda [Rec],y                 ; objects left
    pha
    dey
    lda [Rec],y
    rep #$20
    .a16
    and #$00FF
    asl a
    asl a
    sta z:Tmp
    tya
    clc
    adc z:Tmp
    tay
    iny
    sep #$20
    .a8
    pla
    sta z:NObj
:   iny
    lda z:NObj
    bne @o
    rts
@offj:
    jmp @off                    ; (a branch's reach)
@o:
    ; screen Y = Y16 - $40 + dy; X = X16 - $20 + dx (16-bit)
    lda [Rec],y
    rep #$20
    .a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:   clc
    adc z:Y16
    sec
    sbc #$0040
    sta z:ObjY
    sep #$20
    .a8
    iny
    lda [Rec],y
    rep #$20
    .a16
    and #$00FF
    cmp #$0080
    bcc :+
    ora #$FF00
:   clc
    adc z:X16
    sec
    sbc #$0020
    sta z:ObjX
    iny
    ; on the picture: Y in (-size, 224), X in (-size, 256)
    iny
    lda [Rec],y                 ; flags (low byte)
    dey
    and #$0002
    beq :+
    lda #$0020
    bra :++
:   lda #$0010
:   sta z:Cnt
    lda z:ObjY
    clc
    adc z:Cnt
    bmi @offj
    beq @offj
    lda z:ObjY
    cmp #224
    bpl @off
    lda z:ObjX
    clc
    adc z:Cnt
    bmi @off
    beq @off
    lda z:ObjX
    cmp #256
    bpl @off
    jsr Unplaced                ; a cell with no place in this state: not drawn (counted)
    bne @off
    lda z:OamI
    cmp #128
    bcc @put
    lda f:SprCount+8            ; past OAM's 128: counted
    inc a
    sta f:SprCount+8
    bra @off
@put:
    jsr DynPut                  ; a dynamic piece placed (Base); none: not drawn (counted)
    bcs @off
    asl a
    asl a
    tax                         ; 4 x OAM index
    phy
    lda z:ObjX
    sep #$20
    .a8
    txy
    sta [OamP],y                ; X low
    iny
    lda z:ObjY
    dec a                       ; OAM Y: the line before
    sta [OamP],y
    ply
    lda [Rec],y                 ; tile low
    clc
    adc z:Base
    sta z:Cnt
    iny
    lda [Rec],y                 ; flags
    dey
    sta z:Tmp+1
    and #$01
    adc z:Base+1
    and #$01
    ora z:Tmp+3
    sta z:Tmp
    lda z:Tmp+1
    and #$C0
    ora z:Tmp
    phy
    txy
    iny
    iny
    iny
    sta [OamP],y                ; attribute
    dey
    lda z:Cnt
    sta [OamP],y                ; tile low
    ply
    ; the high table: X bit 8, the size
    lda z:ObjX+1
    and #$01
    sta z:Tmp
    lda z:Tmp+1
    and #$02
    ora z:Tmp
    jsr OamHigh
    rep #$20
    .a16
    inc z:OamI
@off:
    .a16
    iny
    iny
    sep #$20
    .a8
    dec z:NObj
    beq :+
    jmp @o
:   rts

; A: the OAM index's two high bits (bit 0 X's ninth, bit 1 the large size) into the high table at OAM + 512.
; Y kept.
OamHigh:
    .a8
    sta z:HiB
    phy
    rep #$20
    .a16
    lda z:OamI
    and #$0003
    tax
    lda z:OamI
    lsr a
    lsr a
    clc
    adc #512
    tay
    sep #$20
    .a8
    lda z:HiB
    cpx #$0000
    beq :++
:   asl a
    asl a
    dex
    bne :-
:   ora [OamP],y
    sta [OamP],y
    ply
    rts

; A dynamic object's piece (Draw 2) given its place: Base the tile less the cell, so Objects' tile comes out as the
; place's. Its band from its lines (ObjY, the size in Cnt): the top band's if it ends SPR_MARGIN lines above the band
; line, the lower's if it starts SPR_MARGIN lines below, else both (the PPU reads a line's object tiles on the line
; before, so a piece at the line may be read with either OBSEL). C set: no place (counted, not drawn). A (OAM index)
; and Y kept. 16-bit.
SPR_CUT    = 120                ; sprgen.py CUT
SPR_MARGIN = 2
DynPut:
    .a16
    pha
    lda z:Draw
    and #$00FF
    cmp #$0002
    bne @ok
    lda #$3000                  ; both, unless wholly above or below
    sta z:Band
    lda z:ObjY
    clc
    adc z:Cnt
    bmi @top
    cmp #SPR_CUT - SPR_MARGIN + 1
    bcs :+
@top:
    lda #$1000
    sta z:Band
    bra @placed
:   lda z:ObjY
    bmi @placed
    cmp #SPR_CUT + SPR_MARGIN
    bcc @placed
    lda #$2000
    sta z:Band
@placed:
    jsr DynPlace
    bcc :+
    lda f:SprCount+4
    inc a
    sta f:SprCount+4
    pla
    sec
    rts
:   lda z:Tile
    cmp #$FFFE
    bne :+
    jsr PatchAdd                ; its place given at the table's end (DynAllocPend): the entry's tile then
:   lda [Rec],y
    and #$01FF
    sta z:Wd
    lda z:Tile
    sec
    sbc z:Wd
    and #$01FF
    sta z:Base
@ok:
    pla
    clc
    rts

; ---- dynamic pieces. DynPlace: the unit of the piece at [Rec],Y in the band Band: placed already (or waiting for
; its place this table), its tile ($FFFE: waiting), marked drawn by this table. A unit not placed waits (PendU) for
; the table's end, where the units this table does not draw have given their places up first (DynFree, then
; DynAllocPend: the old frame's places free for the new one, ANALYSIS-STAGE0.md 3.10; its uploads held until the
; table is shown). Exit: C clear, Tile; C set: no room to wait (counted). A, X changed; Y kept. 16-bit.
DynPlace:
    .a16
    .i16
    phy
    lda [Rec],y                 ; tile low (the cell's low byte), flags (bit 0 the cell's bit 8, bit 1 32 x 32)
    sta z:Kq
    and #$01FF
    ora z:Band
    sta z:U
    lda z:Kq
    and #$0200
    beq :+
    lda z:U
    ora #$8000
    sta z:U
:   jsr UnitIx
    lda f:DynTileB,x
    cmp #$FFFF
    bne @have
    lda f:PendN                 ; not placed: it waits
    cmp #PEND_MAX
    bcc :+
    ply
    sec
    rts
:   asl a
    phx
    tax
    lda z:U
    sta f:PendU,x
    plx
    lda f:PendN
    inc a
    sta f:PendN
    lda #$FFFE
    sta f:DynTileB,x
@have:
    sta z:Tile
    txa
    lsr a
    tax
    sep #$20
    .a8
    lda f:TabGen
    sta f:DynGenB,x
    rep #$21
    .a16
    ply
    rts

; the OAM entry being written (z:OamI) waits for its unit's place (z:U): noted for PatchOam. A changed; X, Y kept.
PatchAdd:
    .a16
    phx
    lda f:PatchN
    cmp #128
    bcs @out
    asl a
    asl a
    tax
    lda z:OamI
    asl a
    asl a
    sta f:Patch,x
    lda z:U
    sta f:Patch+2,x
    lda f:PatchN
    inc a
    sta f:PatchN
@out:
    plx
    rts

; the table's end: the units waiting get their places (Alloc; in drawing order, a table's singles in row runs), their
; cells' uploads queued (UpHeld); one with no place counted (SprCount+4) and left unplaced ($FFFF). 16-bit.
DynAllocPend:
    php
    rep #$30
    .a16
    .i16
    lda #$FFFF
    sta z:Near
    stz z:Pk
@u:
    lda z:Pk
    cmp f:PendN
    bcs @done
    asl a
    tax
    lda f:PendU,x
    sta z:U
    jsr Alloc
    bcs @none
    jsr UnitUpload
    bra @next
@none:
    jsr UnitIx
    lda #$FFFF
    sta f:DynTileB,x
    lda f:SprCount+4
    inc a
    sta f:SprCount+4
@next:
    inc z:Pk
    bra @u
@done:
    lda #$0000
    sta f:PendN
    plp
    rts

; the unit U given the tile Tile: its tile kept (DynTileB), its cells' uploads queued (cell + k at the tile + 2 (k AND
; 1) + 32 (k / 2); one for a 16 x 16). 16-bit; Tile kept.
UnitUpload:
    .a16
    lda z:Tile
    pha
    stz z:Kq
@c:
    lda z:Kq
    and #$0001
    asl a
    sta z:Wd
    lda z:Kq
    and #$0002
    asl a
    asl a
    asl a
    asl a
    clc
    adc z:Wd
    clc
    adc 1,s
    sta z:Tile
    lda z:U
    and #$01FF
    clc
    adc z:Kq
    jsr UpHeld
    inc z:Kq
    lda z:U
    bpl @one
    lda z:Kq
    cmp #$0004
    bne @c
@one:
    pla
    sta z:Tile
    jsr UnitIx
    lda z:Tile
    sta f:DynTileB,x
    rts

; the waiting pieces' OAM entries: the tile their unit got; a unit with none: the entry off the picture (Y 224)
PatchOam:
    php
    rep #$30
    .a16
    .i16
    stz z:Pk
@p:
    lda z:Pk
    cmp f:PatchN
    bcs @done
    asl a
    asl a
    tax
    lda f:Patch+2,x
    sta z:U
    lda f:Patch,x
    sta z:Wd
    jsr UnitIx
    lda f:DynTileB,x
    cmp #$FFFF
    sep #$20
    .a8
    bne @tile
    ldy z:Wd
    iny
    lda #$E0
    sta [OamP],y                ; Y: below the picture
    bra @next
@tile:
    ldy z:Wd
    iny
    iny
    sta [OamP],y                ; the tile (0-255 of the band's common table)
    iny
    lda [OamP],y
    and #$FE                    ; the name's bit 8: 0
    sta [OamP],y
@next:
    rep #$20
    .a16
    inc z:Pk
    bra @p
@done:
    lda #$0000
    sta f:PatchN
    plp
    rts

; X: the unit U's word index in DynTileB (kind x $400 + 2 x cell; half of it DynGenB's). 16-bit.
UnitIx:
    .a16
    lda z:U
    and #$3000
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    dec a                       ; band - 1
    bit z:U
    bpl :+
    clc
    adc #$0003
:   xba
    asl a
    asl a                       ; x $400
    sta z:Wd3
    lda z:U
    and #$01FF
    asl a
    clc
    adc z:Wd3
    tax
    rts

; a free place for the unit U in its band (T2's 0-63, T4's 64-127; both: an index free in both). A 32 x 32 piece an
; aligned 2 x 2 (QuadCand, from the top); a 16 x 16 one beside the table's last single (Near) or from the bottom up
; (ANALYSIS-STAGE0.md 3.10). Exit: C clear, Tile (the place's top left), the places given U, counted, listed; C set:
; none. 16-bit; X, Y changed.
Alloc:
    .a16
    lda z:U
    bmi @quad
    lda z:Near                  ; a 16 x 16 piece: beside the table's last one in its place row if free (a row run),
    bmi @scan                   ; else from the bottom (63) up; Near the place given
    and #$0007
    beq :+
    lda z:Near
    dec a
    sta z:Wd
    jsr PlFreeBand
    bcc @single
:   lda z:Near
    inc a
    bit #$0007
    beq @scan
    sta z:Wd
    jsr PlFreeBand
    bcc @single
@scan:
    ldy #63
:   sty z:Wd
    jsr PlFreeBand
    bcc @single
    dey
    bpl :-
    bra @none
@single:
    jsr Own
    lda z:Wd
    sta z:Near
    bra @got
@quad:
    ldy #$0000
@c:
    cpy #64                     ; a 32 x 32 piece: QuadCand's sixteen in turn, from the top
    bcs @none
    tyx
    lda f:QuadCand,x
    and #$00FF
    sta z:Wd
    jsr PlFreeBand
    bcs @n4
    lda f:QuadCand+1,x
    and #$00FF
    sta z:Wd
    jsr PlFreeBand
    bcs @n4
    lda f:QuadCand+2,x
    and #$00FF
    sta z:Wd
    jsr PlFreeBand
    bcs @n4
    lda f:QuadCand+3,x
    and #$00FF
    sta z:Wd
    jsr PlFreeBand
    bcs @n4
    ldx #$0000
@own:
    phx
    tya
    clc
    adc 1,s
    tax
    lda f:QuadCand,x
    and #$00FF
    sta z:Wd
    jsr Own
    plx
    inx
    cpx #$0004
    bne @own
    tyx
    lda f:QuadCand,x
    and #$00FF
    bra @got
@n4:
    iny
    iny
    iny
    iny
    jmp @c
@none:
    sec
    rts
@got:
    jsr PlaceTile
    sta z:Tile
    jsr ListAdd
    clc
    rts

; whether the place Wd (0-63) is free in U's band(s). C clear: free. A changed; X, Y kept.
PlFreeBand:
    .a16
    phx
    lda z:Wd
    asl a
    tax
    lda z:U
    and #$1000
    beq :+
    lda f:PlaceUnit,x
    cmp #$FFFF
    bne @busy
:   lda z:U
    and #$2000
    beq :+
    lda f:PlaceUnit+128,x
    cmp #$FFFF
    bne @busy
:   plx
    clc
    rts
@busy:
    plx
    sec
    rts

; the place Wd (0-63) given U in its band(s), counted. A changed; X, Y kept.
Own:
    .a16
    phx
    lda z:Wd
    asl a
    tax
    lda z:U
    and #$1000
    beq :+
    lda z:U
    sta f:PlaceUnit,x
    jsr Used1
:   lda z:U
    and #$2000
    beq :+
    lda z:U
    sta f:PlaceUnit+128,x
    jsr Used1
:   plx
    rts

; a place's use counted, the most kept (SprCount+26)
Used1:
    .a16
    lda f:DynUsed
    inc a
    sta f:DynUsed
    cmp f:SprCount+26
    bcc :+
    sta f:SprCount+26
:   rts

; U into the list of placed units
ListAdd:
    .a16
    phx
    lda f:DynN
    asl a
    tax
    lda z:U
    sta f:DynList,x
    lda f:DynN
    inc a
    sta f:DynN
    plx
    rts

; A: a place 0-63 (column A AND 7, row A / 8) -> A its tile (0-255, the same in T2 and T4). Wd2 changed.
PlaceTile:
    .a16
    pha
    and #$0007
    asl a
    sta z:Wd2
    pla
    and #$0038
    asl a
    asl a
    ora z:Wd2
    rts

; A: a cell; Src: its graphics (CellSrc: the top half, the bottom half 128 bytes on). 16-bit; X changed.
SrcOf:
    .a16
    sta z:Wd
    asl a
    adc z:Wd
    tax
    lda f:CellSrc,x
    sta z:Src
    lda f:CellSrc+2,x
    and #$00FF
    sta z:Src+2
    rts

; the cell A's upload to the tile Tile in U's band(s), queued for this table's end (UpPost); 128 a table at most
; (more: counted in SprCount+4)
UpHeld:
    .a16
    pha
    lda z:U                     ; the cell and the band bits
    and #$3000
    ora 1,s
    sta 1,s
    lda f:UpN
    cmp #128
    bcs @full
    asl a
    asl a
    tax
    pla
    sta f:UpList,x
    lda z:Tile
    sta f:UpList+2,x
    lda f:UpN
    inc a
    sta f:UpN
    rts
@full:
    pla
    lda f:SprCount+4
    inc a
    sta f:SprCount+4
    rts

; the table's queued dynamic uploads into the ring, held until the table is on the picture (due by it); then none
UpPost:
    php
    rep #$30
    .a16
    .i16
    lda z:G
    sta z:Due
    jsr HoldSeq
    stz z:Kq
@u:
    lda z:Kq
    cmp f:UpN
    bcs @done
    asl a
    asl a
    tax
    lda f:UpList+2,x
    sta z:Tile
    lda f:UpList,x
    pha
    and #$3000
    sta z:Ub
    pla
    and #$01FF
    jsr SrcOf
    jsr UpCell
    inc z:Kq
    bra @u
@done:
    stz z:HoldW
    lda #$0000
    sta f:UpN
    plp
    rts

; the cell graphics Src into the tile Tile of the band(s) Ub: T2 (the top band's common table) and/or T4 (the lower
; band's); each two 64-byte halves (the bottom half 16 tiles on) into the dynamic pieces' ring (due Due, held by
; HoldW). 16-bit; X, Y changed.
UpCell:
    .a16
    lda z:Tile
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    sta z:Wd
    lda z:Ub
    and #$1000
    beq :+
    lda z:Wd
    clc
    adc #$2000
    jsr UpHalves
:   lda z:Ub
    and #$2000
    beq :+
    lda z:Wd
    clc
    adc #$4000
    jsr UpHalves
:   rts

UpHalves:
    .a16
    pha
    tay
    ldx z:Src+2
    lda z:Src
    jsr CellRing2Push
    pla
    clc
    adc #$0100
    tay
    ldx z:Src+2
    lda z:Src
    clc
    adc #128
    jsr CellRing2Push
    lda f:SprCount+28
    inc a
    sta f:SprCount+28
    rts

; A: a cell whose graphics changed (Src: the new ones; the lists' cell ops and the in-place edits, SprHomeUpload):
; each dynamic unit holding it gets them now (not held): as a 16 x 16 piece in any band, and in the 32 x 32 pieces it is
; part of. 16-bit.
DynReup:
    .a16
    sta z:Wd2
    pha
    lda #$1000                  ; the three bands' 16 x 16 units
@s:
    sta z:Ub
    ora 1,s
    sta z:U
    jsr UnitIx
    lda f:DynTileB,x
    cmp #$FFFE
    bcs :+                      ; none, or waiting for its place
    sta z:Tile
    jsr UpCell
:   lda z:Ub
    clc
    adc #$1000
    cmp #$4000
    bne @s
    stz z:Kq                    ; the 32 x 32 units from cell - k (k 0-3) holding it
@q:
    lda 1,s
    sec
    sbc z:Kq
    bmi @qd
    sta z:Wd2
    lda #$1000
@qb:
    sta z:Ub
    ora z:Wd2
    ora #$8000
    sta z:U
    jsr UnitIx
    lda f:DynTileB,x
    cmp #$FFFE
    bcs @qn
    sta z:Tile
    lda z:Kq
    and #$0001
    asl a
    clc
    adc z:Tile
    sta z:Tile
    lda z:Kq
    and #$0002
    asl a
    asl a
    asl a
    asl a
    clc
    adc z:Tile
    sta z:Tile
    jsr UpCell
@qn:
    lda z:Ub
    clc
    adc #$1000
    cmp #$4000
    bne @qb
    inc z:Kq
    lda z:Kq
    cmp #$0004
    bne @q
@qd:
    pla
    rts

; the table's end: each placed unit this table did not draw loses its places (the table on the picture still drawing
; it is replaced before any upload into them: those are held until their own table is shown)
DynFree:
    php
    rep #$30
    .a16
    .i16
    stz z:Kq
@l:
    lda z:Kq
    lsr a
    cmp f:DynN
    bcc :+
    plp
    rts
:   ldx z:Kq
    lda f:DynList,x
    sta z:U
    jsr UnitIx
    txa
    lsr a
    tax
    sep #$20
    .a8
    lda f:DynGenB,x
    cmp f:TabGen
    rep #$20
    .a16
    bne @free
    inc z:Kq
    inc z:Kq
    bra @l
@free:
    jsr UnitIx
    lda #$FFFF
    sta f:DynTileB,x
    ldx #$0000
@p:
    lda f:PlaceUnit,x
    cmp z:U
    bne :+
    lda #$FFFF
    sta f:PlaceUnit,x
    lda f:DynUsed
    dec a
    sta f:DynUsed
:   inx
    inx
    cpx #256
    bne @p
    lda f:DynN                  ; the list's last into this entry
    dec a
    sta f:DynN
    asl a
    tax
    lda f:DynList,x
    ldx z:Kq
    sta f:DynList,x
    jmp @l

; the 32 x 32 pieces' places in a table: top left, top right, bottom left, bottom right; sixteen aligned 2 x 2s
QuadCand:
.repeat 4, yy
.repeat 4, xx
    .byte 16 * yy + 2 * xx, 16 * yy + 2 * xx + 1, 16 * yy + 2 * xx + 8, 16 * yy + 2 * xx + 9
.endrepeat
.endrepeat

; A (8-bit): a PC Engine sprite palette -> A this table's SNES sprite palette for it: given on its first use in the
; table (the one it had in the table before when free there, else the first free); more than 8 in a table: counted
; (SprCount+6) and SNES 0. X kept.
PalSlot:
    .a8
    phx
    rep #$20
    .a16
    and #$000F
    sta z:Wd2
    tax
    sep #$20
    .a8
    lda f:TabPalSlot,x
    cmp #$FF
    bne @out
    lda f:PrevSlot,x
    cmp #$08
    bcs @find
    rep #$20
    .a16
    and #$00FF
    tax
    sep #$20
    .a8
    lda f:TabPalOf,x
    cmp #$FF
    beq @take
@find:
    ldx #$0000
:   lda f:TabPalOf,x
    cmp #$FF
    beq @take
    inx
    cpx #$0008
    bne :-
    rep #$20
    .a16
    lda f:SprCount+6
    inc a
    sta f:SprCount+6
    sep #$20
    .a8
    lda #$00
    bra @out
@take:
    lda z:Wd2
    sta f:TabPalOf,x
    txa
    pha
    ldx z:Wd2
    sta f:TabPalSlot,x
    sta f:PrevSlot,x
    pla
@out:
    plx
    rts

Bit16T:
    .word $0001, $0002, $0004, $0008, $0010, $0020, $0040, $0080
    .word $0100, $0200, $0400, $0800, $1000, $2000, $4000, $8000

; ---- the table finished: the rest of OAM off the picture, its high table, the colours, OBSEL, handed over
Finish:
    .a8
    .i16
    jsr DynFree                 ; the dynamic pieces this table does not draw: their places free
    jsr DynAllocPend            ; then the waiting ones placed (in the old frame's places too)
    jsr PatchOam                ; their OAM entries given the tiles
    jsr UpPost                  ; this table's new pieces' uploads into the ring, held until it is shown
    rep #$20
    .a16
    lda z:Buf
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    lda z:OamI                  ; the entries this table uses (the S-CPU sends those and the table before's)
    sta f:HandOver+4,x
@fill:
    rep #$20
    .a16
    lda z:OamI
    cmp #128
    bcs @high
    asl a
    asl a
    tay
    sep #$20
    .a8
    lda #$E0                    ; below the picture, small
    iny
    sta [OamP],y
    lda #$00
    jsr OamHigh
    rep #$20
    .a16
    inc z:OamI
    bra @fill
@high:
    .a16
    ; the cells the game edited: their places get the graphics CellSrc gives (CellPool)
    rep #$30
    .a16
    .i16
@dirty:
    lda f:DirtyN
    beq @nodirty
    dec a
    sta f:DirtyN
    asl a
    tax
    lda f:DirtyList,x
    tax
    sep #$20
    .a8
    lda #$00
    sta f:CellDirty,x
    rep #$20
    .a16
    txa
    sta z:Tmp
    asl a
    adc z:Tmp
    tay                         ; 3 x cell
    phx
    tyx
    lda f:CellSrc+2,x
    and #$00FF
    tay
    lda f:CellSrc,x
    plx
    jsl SprHomeUpload
    bra @dirty
@nodirty:
    ; the sprite colours: each SNES palette this table gave a PC Engine palette (PalSlot) gets its colours
    ; (SprPalShadow), into SprCg's buffer
    lda z:Buf
    and #$00FF
    xba
    clc
    adc #.loword(CGB)
    sta z:CgP                   ; this table's colours
    lda z:Buf
    dec a
    and #$0003
    xba
    clc
    adc #.loword(CGB)
    sta z:Dst                   ; the table before's (on the picture when this one is shown next)
    sep #$20
    .a8
    lda #^CGB
    sta z:CgP+2
    sta z:Dst+2
    stz z:Cnt                   ; the palettes changed from the table before's, a bit each
    stz z:Cnt+1                 ; the palettes given, a bit each
    lda #$01
    sta z:Wd                    ; this palette's bit
    ldx #$0000
@pal:
    lda f:TabPalOf,x            ; SNES palette X: the PC Engine palette this table gave it
    cmp #$FF
    beq @pnext
    stx z:FIx
    pha
    lda z:Cnt+1
    ora z:Wd
    sta z:Cnt+1
    pla
    rep #$20
    .a16
    and #$00FF
    xba
    lsr a
    lsr a
    lsr a
    tax                         ; 32 x PC Engine
    lda z:FIx
    xba
    lsr a
    lsr a
    lsr a
    tay                         ; 32 x SNES
    lda #$0010
    sta z:Tmp
:   lda f:SprPalShadow,x
    sta [CgP],y
    cmp [Dst],y
    beq :+
    sep #$20
    .a8
    lda z:Cnt
    ora z:Wd
    sta z:Cnt
    rep #$20
    .a16
:   inx
    inx
    iny
    iny
    dec z:Tmp
    bne :--
    sep #$20
    .a8
    ldx z:FIx
@pnext:
    asl z:Wd
    inx
    cpx #$0008
    beq :+
    jmp @pal
:
    ; the hand-over: CG changed, OAM changed (always), OBSEL of the lower band
    rep #$20
    .a16
    lda z:Buf
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    tax
    sep #$20
    .a8
    lda #$01
    sta f:HandOver,x
    lda z:Cnt                   ; the palettes changed from the table before's (made with the copy)
    sta f:HandOver+1,x
    lda z:Cnt+1                 ; the palettes given (all sent when tables were skipped)
    sta f:HandOver+6,x
    lda z:Lower                 ; the lower band: base T4, second T5-T7
    asl a
    asl a
    asl a
    clc
    adc #$62                    ; base T4 (the lower band's common table), second T5 $62, T6 $6A, T7 $72
    sta f:HandOver+2,x
    lda z:G                     ; the table's game frame (low byte: the S-CPU's lateness count)
    sta f:HandOver+3,x
    phx
    jsr BuildList               ; this table's held uploads as its list
    plx
    phx
    jsr Prepare                 ; the S-CPU's values and costs for showing it
    plx
    sep #$20
    .a8
    lda f:SprSeq                ; handed over (SprSeq's low bit: this buffer)
    inc a
    sta f:SprSeq
    rts

; ---- the table's list (ANALYSIS-STAGE0.md 3.15): its held uploads (the held ring, all this table's) as runs of
; consecutive halves in T2/T4 (each tile row's), the others one each; the runs given to the two channel pairs in
; turn; their halves staged by the SA-1's DMA (ROM; BW-RAM sources copied) in each pair's run order; each start's
; cumulative cost; the ring then emptied. More than LIST_MAX halves: left in the ring (counted).
BuildList:
    php
    rep #$30
    .a16
    .i16
    lda z:Buf
    and #$00FF
    xba
    sta z:Wd
    lsr a                       ; $80 x buffer
    lsr a
    lsr a
    lsr a
    lsr a                       ; 8 x
    sta z:Wd2
    lda z:Wd
    asl a
    asl a
    asl a
    asl a                       ; $1000 x
    clc
    adc z:Wd
    adc z:Wd
    adc z:Wd
    adc z:Wd
    adc z:Wd
    adc z:Wd
    adc z:Wd
    adc z:Wd                    ; $1800 x buffer
    clc
    adc #.loword(LIST0)
    sta z:Lb
    tax
    lda #$0000
    sta f:LIST0 & $FF0000 + 0,x
    sta f:LIST0 & $FF0000 + 4,x
    sta f:LIST0 & $FF0000 + 6,x
    lda f:Ring2Tail
    sec
    sbc f:Ring2Head
    and #$00FF
    sta z:Ne
    bne :+
    plp
    rts
:   cmp #LIST_MAX + 1
    bcc @fit
    lda #$0001                  ; too many: left in the ring for SprRing
    sta f:LIST0 & $FF0000 + 6,x
    lda f:SprCount+36
    inc a
    sta f:SprCount+36
    plp
    rts
@fit:
    ; the halves into their slots (T2: 0-127, T4: 128-255; a slot's entry kept as its ring offset + 1) or, elsewhere,
    ; straight into Ord as runs of one
    stz z:Nr
    stz z:No
    stz z:Pk
@e:
    lda z:Pk
    cmp z:Ne
    bcc :+
    jmp @scan
:   clc
    adc f:Ring2Head
    and #$00FF
    asl a
    asl a
    asl a
    tax                         ; the entry's ring offset
    lda f:CellRing2+4,x         ; its VRAM word
    sta z:Wd
    and #$F000
    cmp #$2000
    beq @t2
    cmp #$4000
    bne @other
    lda #$0080                  ; T4: slots 128-255
    bra @slot
@t2:
    lda #$0000
@slot:
    sta z:Wd2
    stx z:Wd3                   ; the ring offset
    lda z:Wd
    and #$0FFF
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; (word AND $FFF) / 32: tile row x 8 + column
    ora z:Wd2
    pha
    asl a
    tax
    lda z:Wd3
    inc a
    sta f:SlotE,x               ; the slot's entry
    pla
    lsr a
    lsr a
    lsr a
    tax                         ; its tile row (0-31)
    sep #$20
    .a8
    lda #$01
    sta f:RowT,x
    rep #$20
    .a16
    bra @enext
@other:
    jsr RunNew                  ; a run of its own (X: the ring offset)
    jsr OrdAdd
@enext:
    inc z:Pk
    jmp @e
@scan:
    ; the slots' tile rows in order: each row's consecutive halves one run
    ldx #$0000
@row:
    sep #$20
    .a8
    lda f:RowT,x
    beq @rskip
    lda #$00
    sta f:RowT,x
    rep #$20
    .a16
    phx
    txa
    asl a
    asl a
    asl a
    sta z:Wd3                   ; the row's first slot
    stz z:Kq                    ; 1: in a run
    ldy #$0000
@col:
    tya
    clc
    adc z:Wd3
    asl a
    tax
    lda f:SlotE,x
    beq @gap
    pha
    lda #$0000
    sta f:SlotE,x
    pla
    dec a
    tax                         ; the entry's ring offset
    lda z:Kq
    bne :+
    jsr RunNew
    inc z:Kq
    bra :++
:   jsr RunMore
:   jsr OrdAdd
    bra @cn
@gap:
    stz z:Kq
@cn:
    iny
    cpy #$0008
    bne @col
    plx
@rskip:
    rep #$20
    .a16
    inx
    cpx #$0020
    bne @row
    ; the pairs: runs 0, 2, 4 ... the first pair's, 1, 3, 5 ... the second's; the first's halves, the data's places
    stz z:Tot0
    ldx #$0000
@tot:
    txa
    cmp z:Nr
    bcs @totd
    asl a
    tay
    tyx
    lda f:RunN,x
    clc
    adc z:Tot0
    sta z:Tot0
    txa
    lsr a
    inc a
    inc a
    tax
    bra @tot
@totd:
    ldx z:Lb
    txa
    clc
    adc #$0300
    sta f:LIST0 & $FF0000 + 8,x  ; the first pair's data
    lda z:Tot0
    xba
    lsr a
    lsr a                       ; x 64
    clc
    adc #$0300
    adc z:Lb
    sta f:LIST0 & $FF0000 + 10,x ; the second's
    ; the starts and the VRAM words, then the staging
    stz z:Cum
    stz z:Pk                    ; the run
@run:
    lda z:Pk
    cmp z:Nr
    bcc :+
    jmp @runs
:   asl a
    tax
    lda f:RunN,x
    sta z:Cnt
    lda f:RunW,x
    pha
    lda z:Pk
    lsr a                       ; the start
    sta z:Wd
    asl a
    clc
    adc z:Wd
    asl a                       ; 6 x start
    clc
    adc z:Lb
    tax
    lda z:Pk
    and #$0001
    bne @second
    lda z:Cnt                   ; the first pair's run: its size; the second's 0 until it comes
    xba
    lsr a
    lsr a
    sta f:LIST0 & $FF0000 + $22,x
    lda #$0000
    sta f:LIST0 & $FF0000 + $24,x
    bra @cost
@second:
    lda z:Cnt
    xba
    lsr a
    lsr a
    sta f:LIST0 & $FF0000 + $24,x
@cost:
    lda z:Cnt                   ; 35 + 66 a half (/ 8)
    asl a
    sta z:Wd2
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc z:Wd2                   ; 66 x
    clc
    adc #RUN0_8
    adc z:Cum
    sta z:Cum
    sta f:LIST0 & $FF0000 + $20,x
    lda z:Pk                    ; the VRAM word into its pair's list: the first's at +$1A0, the second's at +$220
    lsr a
    asl a
    clc
    adc z:Lb
    tax
    lda z:Pk
    and #$0001
    beq :+
    txa
    clc
    adc #$0080
    tax
:   pla
    sta f:LIST0 & $FF0000 + $1A0,x
    inc z:Pk
    jmp @run
@runs:
    ldx z:Lb
    lda z:Nr
    inc a
    lsr a
    sta f:LIST0 & $FF0000 + 0,x  ; starts
    lda z:Nr
    and #$0001
    beq :+
    lda #$0003
    bra :++
:   lda #$000F
:   sta f:LIST0 & $FF0000 + 2,x
    lda z:Cum
    sta f:LIST0 & $FF0000 + 4,x
    ; the staging: each pair's runs in order, their halves from the entries
    lda #$0000
@pair:
    sta z:Wd3                   ; 0: the first pair, 1: the second
    ldx z:Lb
    lda f:LIST0 & $FF0000 + 8,x
    ldy z:Wd3
    beq :+
    lda f:LIST0 & $FF0000 + 10,x
:   sta z:Dst
    sep #$20
    .a8
    lda #^LIST0
    sta z:Dst+2
    rep #$20
    .a16
    lda z:Wd3
    sta z:Pk
@sr:
    lda z:Pk
    cmp z:Nr
    bcs @pdone
    asl a
    tax
    lda f:RunN,x
    sta z:Cnt
    lda f:RunE,x
    sta z:Kq
@sh:
    lda z:Kq
    asl a
    tax
    lda f:Ord,x
    tax                         ; the entry's ring offset
    jsr StageHalf
    lda z:Dst
    clc
    adc #64
    sta z:Dst
    inc z:Kq
    dec z:Cnt
    bne @sh
    inc z:Pk
    inc z:Pk
    bra @sr
@pdone:
    lda z:Wd3
    bne :+
    lda #$0001
    bra @pair
:   lda f:Ring2Tail             ; the ring emptied: its entries are this list's
    sta f:Ring2Head
    plp
    rts

; ---- the values the S-CPU stores to show this table, and their costs (ANALYSIS-STAGE0.md 3.17): +$10 its OAM's
; first M entries' source (bank $40) and +$12 their bytes (M the most of its entries and the table before's); +$16
; the cost / 8 of showing it alone (its list, OAM and the high table, its changed palettes, the S-CPU's own), +$18
; with every palette it gives and all of OAM (a table skipped before it); +$2A0 its changed palettes' DMAs and +$2C0
; all its given ones' (a count word, then CGRAM address, source, bytes: 5 bytes each). 16-bit; X (the hand-over)
; kept.
SHOW_FIX8 = 200                 ; the S-CPU's own work showing a table / 8 (scpu.s SprShow; measured, 3.17)
Prepare:
    .a16
    php
    rep #$30
    .a16
    .i16
    phx
    lda f:HandOver+4,x          ; M
    cmp f:LastN
    bcs :+
    lda f:LastN
:   sta z:Wd
    lda f:HandOver+4,x
    sta f:LastN
    ldx z:Lb
    lda z:OamP
    sta f:LIST0 & $FF0000 + $10,x
    lda z:Wd
    asl a
    asl a
    sta f:LIST0 & $FF0000 + $12,x
    clc
    adc #32
    jsr Bytes8                  ; the OAM's bytes and the high table's
    clc
    adc #88 + SHOW_FIX8         ; two DMA starts, the S-CPU's own
    adc f:LIST0 & $FF0000 + 4,x ; the list's
    sta z:Wd2
    plx
    phx
    sep #$20
    .a8
    lda f:HandOver+1,x          ; the changed palettes
    rep #$20
    .a16
    ldy #$02A0
    jsr CgRuns
    clc
    adc z:Wd2
    ldx z:Lb
    sta f:LIST0 & $FF0000 + $16,x
    lda #544 + 32                ; skipped before: every OAM byte and every palette given
    jsr Bytes8
    clc
    adc #88 + SHOW_FIX8
    adc f:LIST0 & $FF0000 + 4,x
    sta z:Wd2
    plx
    phx
    sep #$20
    .a8
    lda f:HandOver+6,x          ; the given palettes
    rep #$20
    .a16
    ldy #$02C0
    jsr CgRuns
    clc
    adc z:Wd2
    ldx z:Lb
    sta f:LIST0 & $FF0000 + $18,x
    plx
    plp
    rts

; A: bytes -> A their DMA's clocks / 8 (8.25 a byte: x 33 / 32). 16-bit.
Bytes8:
    .a16
    sta z:Wd3
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc z:Wd3
    rts

; A (low byte): palettes a bit each -> their DMAs at Lb + Y (a count, then CGRAM address, source, bytes: a run of
; consecutive palettes each) and A their cost / 8 (33 a palette, 44 a run). 16-bit; X changed.
CgRuns:
    .a16
    and #$00FF
    sta z:Kq                    ; the bits left
    tya
    clc
    adc z:Lb
    tax                         ; the count's place
    phx
    lda #$0000
    sta f:LIST0 & $FF0000,x     ; the count (a word), the DMAs after it
    inx
    inx
    stz z:Wd3                   ; the cost
    ldy #$0000                  ; the palette
@p:
    cpy #$0008
    bcs @done
    lsr z:Kq
    bcs @run
    iny
    bra @p
@run:
    tya                         ; CGRAM $80 + 16 p
    asl a
    asl a
    asl a
    asl a
    ora #$0080
    sep #$20
    .a8
    sta f:LIST0 & $FF0000,x
    rep #$20
    .a16
    lda z:Buf                   ; the source: CGB + $100 x buffer + 32 p
    and #$00FF
    xba
    sta z:Wd
    tya
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc z:Wd
    adc #.loword(CGB)
    sta f:LIST0 & $FF0000 + 1,x
    lda #$0020
    sta z:Wd
    iny
@m:
    cpy #$0008
    bcs @end
    lsr z:Kq
    bcc @gap
    lda z:Wd
    clc
    adc #$0020
    sta z:Wd
    iny
    bra @m
@gap:
    iny
@end:
    lda z:Wd
    sta f:LIST0 & $FF0000 + 3,x
    jsr Bytes8
    clc
    adc #44
    adc z:Wd3
    sta z:Wd3
    txa
    clc
    adc #5
    tax
    lda 1,s
    phx
    tax
    lda f:LIST0 & $FF0000,x     ; the count + 1
    inc a
    sta f:LIST0 & $FF0000,x
    plx
    bra @p
@done:
    plx
    lda z:Wd3
    rts

; a new run (Nr): its first VRAM word the entry at ring offset X's, one half; X kept. 16-bit.
RunNew:
    .a16
    phx
    lda f:CellRing2+4,x
    pha
    lda z:Nr
    asl a
    tax
    pla
    sta f:RunW,x
    lda #$0001
    sta f:RunN,x
    lda z:No
    sta f:RunE,x
    inc z:Nr
    plx
    rts

; the run being made one half longer. X kept.
RunMore:
    .a16
    phx
    lda z:Nr
    dec a
    asl a
    tax
    lda f:RunN,x
    inc a
    sta f:RunN,x
    plx
    rts

; the entry at ring offset X next in Ord. X kept.
OrdAdd:
    .a16
    phx
    txa
    pha
    lda z:No
    asl a
    tax
    pla
    sta f:Ord,x
    inc z:No
    plx
    rts

; the 64 bytes of the entry at ring offset X into Dst: from ROM by the SA-1's DMA (ROM -> BW-RAM, starting on the
; destination's bank byte), from BW-RAM (an edited cell) a word at a time. 16-bit.
StageHalf:
    .a16
    lda f:CellRing2,x
    sta z:Src
    lda f:CellRing2+2,x
    and #$00FF
    sta z:Src+2
    cmp #$0040
    bcc @rom
    cmp #$0044
    bcs @rom
    ldy #62                     ; BW-RAM: copied
:   lda [Src],y
    sta [Dst],y
    dey
    dey
    bpl :-
    rts
@rom:
    sep #$20
    .a8
    lda #$84                    ; DMA on, ROM to BW-RAM
    sta f:$002230
    rep #$20
    .a16
    lda z:Src
    sta f:$002232
    sep #$20
    .a8
    lda z:Src+2
    sta f:$002234
    rep #$20
    .a16
    lda #64
    sta f:$002238
    lda z:Dst
    sta f:$002235
    sep #$20
    .a8
    lda z:Dst+2
    sta f:$002237               ; the transfer (the SA-1 waits for it)
    rep #$20
    .a16
    rts
