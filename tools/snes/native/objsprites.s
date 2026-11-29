; objsprites.s -- the frame's sprites, native (PLAN.md 4c): WriteObjectSprites and EmitObjectSprites (layer_draw.s,
; 00D1:000 and 066) hand-ported to write the SNES's OAM straight from the game's object state and the build's
; metasprites (tools/snes/port/sprgen.py, sprdata.inc). No PC Engine sprite table: each part's tests (on the picture,
; the 64-sprite budget) are the C's, and the RAM the C leaves (zTemp08-0F, zTemp10-12, $13-$17, $D9, $DA, zVdcReg) is
; left the same; zTemp00-07 (the SAT entry the C builds) are not written (ruling: the SAT buffer goes).
;
; Where an object's tiles are: set 0 (Richter) in his fixed cells of T2; sets 1, 3, 4, 8 in the object slot's sprite
; slot in T2 (SdSlotOf), its frame's graphics DMA'd there by the S-CPU when they change (one DMA a frame for a
; full-width slot); sets 5 and 6 in T3 (the top band) and T4-T6 (the lower band, the table chosen per game frame),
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
; BW-RAM bank $42
CellRing = $420400              ; 256 x 8: source (3), due game frame (low byte), VRAM word (2), bytes (2)
CellDirty = $420C00             ; 512: a cell the game edited this table (vram.s), its places to get it
DirtyList = $420E00             ; 64 x 2: those cells
DirtyN   = $420E80              ; 2
HandOver = $421400              ; 2 x 32 by buffer: OAM changed, CG changed, OBSEL lower, g (low byte); 6 x 4 slot wants
SprCount = $421480              ; the counters (16-bit each): +0 vertical blanks ending with loads due not done,
                                ; +2 the most cells waiting then, +4 objects with no slot or a frame larger than it,
                                ; +6 frames with both palettes 3 and 4 (part 4's shared SNES palette), +8 objects past
                                ; OAM's 128, +10 objects whose set or frame has no metasprite, +12 loads posted late,
                                ; +14 objects on the picture whose cell has no place in the state (sets 5, 6),
                                ; +16 vertical blanks ending with cells due by the table shown not loaded (late), +18
                                ; those cells, +20 and +22 the fewest and most cells moved in a vertical blank the line
                                ; limit ended, +24 the most cells late at once (scpu.s SprRing)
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
    sta f:SprG
    sep #$20
    .a8
    sta f:SprSeq
    sta f:SprShown
    sta f:SprGOn
    rep #$20
    .a16
    ldx #$001E
:   sta f:SprCount,x
    dex
    dex
    bpl :-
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
    jsr GameFrame
    ; the table's buffer, its OAM
    lda f:SprSeq
    inc a
    and #$01
    sta z:Buf
    rep #$20
    .a16
    and #$00FF
    beq :+
    lda #.loword(OamBuf2)
    bra :++
:   lda #.loword(OamBuf)
:   sta z:OamP
    sep #$20
    .a8
    lda #^OamBuf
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
    lda #64
    sta f:CellRing+6,x
    lda f:RingTail
    inc a
    sta f:RingTail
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
    ldy #$0004
@h:
    lda f:SdHome,x
    beq @hdone
    sta z:Tmp
    phx
    phy
    ldx z:Cnt
    jsr PostCell
    ply
    plx
    inx
    inx
    dey
    bne @h
@hdone:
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
    cmp #$00
    beq @tiles
    cmp #$05
    beq @tiles
    cmp #$06
    beq @tiles
    jsr SlotFor                 ; sets 1, 3, 4, 8: the object's slot, its graphics wanted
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
    lda z:GPart
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    ora z:Tmp+2
    and #$00FF
    tax
    sep #$20
    .a8
    lda f:SdPal,x
    cmp #$FF
    bne :+
    lda #$00
:   asl a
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
    bmi @off
    beq @off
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

; ---- the slot of a set 1, 3, 4 or 8 object: its tile base; its frame's graphics wanted (by the part); not drawn
; (counted) when the object slot has none or the frame has no graphics or more rows than the slot
SlotFor:
    .a8
    ldx z:Obj
    lda f:SdSlotOf,x
    cmp #$FF
    bne :+
    jmp @none
:   sta z:SlotI
    rep #$20
    .a16
    and #$00FF
    asl a
    asl a
    asl a
    tax
    lda f:SdSlot,x              ; base tile
    sta z:Base
    lda f:SdSlot+5,x            ; rows (low byte)
    and #$00FF
    sta z:Cnt
    ; the graphics: SdSlotGfx's table for the set (1, 3, 4, 8 -> 0-3), entry (frame x 5 + part) x 4
    ldx z:Obj
    lda a:OBJ_SPRITE_SET,x
    and #$00FF
    tax
    lda f:SetSlotIx,x
    and #$00FF
    sta z:Tmp
    asl a
    adc z:Tmp
    tax
    lda f:SdSlotGfx,x
    sta z:GfxP
    lda f:SdSlotGfx+1,x
    sta z:GfxP+1
    ldx z:Obj
    lda a:OBJ_FRAME,x
    and #$00FF
    sta z:FIx                   ; frame x 5 + part, x 4
    asl a
    asl a
    adc z:FIx
    sta z:FIx
    lda z:GPart
    and #$00FF
    clc
    adc z:FIx
    asl a
    asl a
    tay
    lda [GfxP],y                ; the graphics (3), the rows
    sta z:CgP
    iny
    lda [GfxP],y
    sta z:CgP+1
    iny
    iny
    lda [GfxP],y
    and #$00FF
    beq @none16
    cmp z:Cnt
    beq :+
    bcs @none16
:   ; the wanted graphics into the hand-over: buffer x 32 + 4 + 4 x slot
    sta z:Tmp+2
    lda z:Buf
    and #$00FF
    xba
    lsr a
    lsr a
    lsr a                       ; 32 x buffer
    sta z:Tmp
    lda z:SlotI
    and #$00FF
    asl a
    asl a
    clc
    adc z:Tmp
    tax
    lda z:CgP
    sta f:HandOver+4,x
    sep #$20
    .a8
    lda z:CgP+2
    sta f:HandOver+6,x
    lda z:Tmp+2
    sta f:HandOver+7,x
    rts
@none16:
    sep #$20
    .a8
@none:
    stz z:Draw
    rep #$20
    .a16
    lda f:SprCount+4
    inc a
    sta f:SprCount+4
    sep #$20
    .a8
    rts

SetSlotIx:
    .byte 0, 0, 0, 1, 2, 0, 0, 0, 3     ; set 1 -> 0, 3 -> 1, 4 -> 2, 8 -> 3

Bit16T:
    .word $0001, $0002, $0004, $0008, $0010, $0020, $0040, $0080
    .word $0100, $0200, $0400, $0800, $1000, $2000, $4000, $8000

; ---- the table finished: the rest of OAM off the picture, its high table, the colours, OBSEL, handed over
Finish:
    .a8
    .i16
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
    ; the sprite colours: SNES palette s from the PC Engine palette the part maps to it (SprPalShadow), into
    ; SprCg's buffer; part 4's palettes 3 and 4 share SNES 7 (the one drawn; both drawn: counted)
    lda z:Buf
    and #$00FF
    xba
    clc
    adc #.loword(SprCg)
    sta z:CgP
    sep #$20
    .a8
    lda #^SprCg
    sta z:CgP+2
    lda #$00
    sta z:Cnt                   ; changed
    ldx #$0000
@pal:
    ; the PC Engine palette whose SdPal entry is this SNES one (X: 0-15 PC Engine)
    rep #$20
    .a16
    lda z:GPart
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    sta z:Tmp
    txa
    ora z:Tmp
    tax
    sep #$20
    .a8
    lda f:SdPal,x
    sta z:FIx
    rep #$20
    .a16
    txa
    and #$000F
    tax
    sep #$20
    .a8
    lda z:FIx
    cmp #$FF
    beq @pnext
    cmp #$07
    bne @copy
    ; SNES 7 in part 4: palette 3 or 4, whichever this table draws
    cpx #$0004
    bne :+
    lda z:PalUse
    and #$10
    beq @pnext                  ; 4 not drawn: 3 has it
    lda z:PalUse
    and #$08
    beq @copy4
    rep #$20
    .a16
    lda f:SprCount+6
    inc a
    sta f:SprCount+6
    sep #$20
    .a8
@copy4:
    lda #$07
    bra @copy
:   cpx #$0003
    bne @copy7
    lda z:PalUse
    and #$10
    beq @copy7
    lda z:PalUse
    and #$08
    beq @pnext                  ; 4 drawn and 3 not: 4 has it
@copy7:
    lda #$07
@copy:
    ; SNES palette A <- PC Engine palette X: 32 bytes
    phx
    rep #$20
    .a16
    and #$0007
    xba
    lsr a
    lsr a
    lsr a                       ; 32 x SNES
    tay
    txa
    xba
    lsr a
    lsr a
    lsr a
    tax                         ; 32 x PC Engine
    lda #$0010
    sta z:Tmp
:   lda f:SprPalShadow,x
    cmp [CgP],y
    beq :+
    sta [CgP],y
    inc z:Cnt
:   inx
    inx
    iny
    iny
    dec z:Tmp
    bne :--
    sep #$20
    .a8
    plx
@pnext:
    inx
    cpx #$0010
    beq :+
    jmp @pal
:
    ; the hand-over: CG changed, OAM changed (always), OBSEL of the lower band
    rep #$20
    .a16
    lda z:Buf
    and #$00FF
    xba
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
    .a8
    lda #$01
    sta f:HandOver,x
    lda z:Cnt
    sta f:HandOver+1,x
    lda z:Lower                 ; T4 $69, T5 $71, T6 $79
    asl a
    asl a
    asl a
    clc
    adc #$69
    sta f:HandOver+2,x
    lda z:G                     ; the table's game frame (low byte: the S-CPU's lateness count)
    sta f:HandOver+3,x
    lda f:SprSeq                ; handed over (SprSeq's low bit: this buffer)
    inc a
    sta f:SprSeq
    rts
