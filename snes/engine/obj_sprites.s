; obj_sprites: the sprite pass (snes/engine/obj_NOTES.txt). WriteObjectSprites, EmitObjectSprites and the old card's DrawSprites, DrawObjectSprite.
; SA-1 code in the game's conventions (snes/game/CONVENTIONS.md section 3): entry D = $3000, M = 1, X = 1, reached with `CALL`; every routine here that
; is called from another file returns with M = 1, X = 1. The engine's BW-RAM is reached with long addresses; the game's objects ($3100-$36FF, $63C0) with
; absolute ones (any data bank sees them).
;
; WHAT THE PASS DOES (one video frame, after the game's logic: Sa1GameFrame step 5):
;   1 walks the game's object list (the original's WriteObjectSprites order: the 88 slots of the list zRasterStage picks, a slot counts when its
;     frame is not 0 and, with attribute bit 4, only on the frames its parity matches), and for each object its frame's parts as EmitObjectSprites
;     does (same screen position from OBJ_X/OBJ_Y, same part tests, mirror, palette and priority rules), but each part is cut into 16 x 16 cells
;     (a draw list entry each: place, the cell's local id from the pattern directory, flips, priority, original palette);
;   2 leaves out the rearmost cells where a line would hold more than 34 tiles / 32 OBJ (only computed for frames where some 8-line row holds
;     more than 34 tiles: the exact line count then runs);
;   3 chooses the pinned OBJ table the frame draws from (Stage 0's horses);
;   4 makes the cells resident (ObjResolve/ObjAhead: ring slots, the cells of objects near the screen too), queues the loads (ObjQueueLoads, two
;     VQ_OBJ records a cell straight from ROM, only within the budget), and leaves out an entry whose cell did not get in;
;   5 assigns the 8 OBJ palettes (obj_pal.s: ObjPalAssign) and builds EngOam (ObjBuildOam): 16 x 16 OBJ, priority 2 in front of the playfield and
;     1 behind, the entries in the original's order (the lower the more in front), the rest hidden (Y $E0), and EngObsel.
; The original's room limit (63 PC Engine sprites) is not reproduced; the draw list holds OD_MAX cells, OAM 128.

.p816
.include "state.inc"
.include "obj_defs.inc"
.include "bg_load.inc"
.include "prof.inc"

.export WriteObjectSprites, EmitObjectSprites, DrawSprites, DrawObjectSprite, ObjCellAlloc, ObjFrameTail

.import ObjConsts, ObjLists, ObjGChunks

.segment "CODE"
.a8
.i8

ObjRowsTab:
    .byte 1, 2, 4, 4

; @original WriteObjectSprites 00D1:000
; WHAT IT DOES: Fills the frame's sprite table: every object of the section's list with a frame that shows this frame (see the file head).
; HOW: native; the sprite table is EngOam, built whole each frame. The VDC's room (63 sprites) is not reproduced: the SNES draws up to 128 cells.
; Entry: nothing. Exit: A, X, Y changed; M = 1, X = 1; the OBJ palettes assigned, the cell loads queued.
WriteObjectSprites:
.a8
.i8
    lda #0
    sta f:OV_MODE
    bra ObjPass

; @original DrawSprites 0023:2E8
; WHAT IT DOES: The old card's sprite pass: the 88 slots in order (no list), every one with a frame; otherwise as WriteObjectSprites.
; Entry/Exit: as WriteObjectSprites.
DrawSprites:
.a8
.i8
    lda #1
    sta f:OV_MODE

ObjPass:
    lda f:OV_STAMP
    inc a
    bne @st
    inc a
@st:
    sta f:OV_STAMP
    rep #$30
.a16
.i16
    lda #0
    sta f:OV_NDRAW
    sta OS_AHEAD
    sta f:OV_NLOADQ             ; the word: OV_NLOADQ and OV_MAXR
    sta f:OV_ALIVE              ; obj2_: the sprite sets of the objects that have a frame this frame (set by ObjAhead)
    sep #$20
.a8
    sta f:OV_NAHEAD             ; obj2_: cells the event load-ahead has queued this frame
    rep #$20
.a16
    ldx #30
@clr:
    sta f:OV_ROWS,x
    dex
    dex
    bpl @clr
    lda f:OV_MAGIC
    cmp #OBJ_MAGIC
    LBNE @out                    ; nothing loaded yet: nothing to draw
    sep #$20
.a8
    lda f:OV_PROF
    cmp #$FF
    rep #$20
.a16
    LBEQ @walked                ; no profile for this load: nothing to draw
    ; the first slot index of the list: zRasterStage * 88
    lda zRasterStage
    and #$00FF
    cmp #5
    bcc @rs
    lda #0
@rs:
    asl a
    asl a
    asl a                       ; * 8
    sta OS_TMP1
    asl a                       ; * 16
    sta OS_TMP0
    asl a
    asl a                       ; * 64
    clc
    adc OS_TMP0
    adc OS_TMP1
    sta OS_X0                 ; the list's first byte
    lda #0
    sta OS_Y0                 ; i
@obj:
    lda f:OV_MODE
    and #$0001
    bne @seq
    lda OS_X0
    clc
    adc OS_Y0
    tax                         ; X = the list place of slot i
    lda OS_X0
    clc
    adc #88
    sta OS_XE
@sk:                            ; on to the next slot with a frame
    lda f:ObjLists,x
    and #$00FF
    tay
    lda OBJ_FRAME,y
    and #$00FF
    bne @got
    inx
    cpx OS_XE
    bne @sk
    lda #88                     ; none left: i past the end
    sta OS_Y0
    brl @next
@got:
    txa
    sec
    sbc OS_X0
    sta OS_Y0                   ; i
    tyx                         ; X = the slot
    bra @have
@seq:
    lda OS_Y0
    tax
    lda OBJ_FRAME,x
    and #$00FF
    LBEQ @next
@have:
    ; hud2_NOTES NEEDS 4: while the HUD shows (EngHudOn), hud2 draws its objects on BG2, so they are not sprites too: slot 87 and slot 86 (the item box), and
    ; slot 85 when it is the boss gauge (set 5, frame 21; Stage 0's horses in slot 85 stay sprites). Slot 86's frame 113 (Maria's 32 x 32 sub-weapon icon,
    ; three BG palettes' worth of colours: hud2 shows the empty box for it) stays a sprite, as the original draws it.
    lda f:EngHudOn
    and #$00FF
    beq @nohud
    cpx #87
    beq @next
    cpx #86
    bne @n85
    lda OBJ_FRAME,x
    and #$00FF
    cmp #113
    bne @next
    bra @nohud
@n85:
    cpx #85
    bne @nohud
    lda OBJ_SPRITE_SET,x
    and #$00FF
    cmp #5
    bne @nohud
    lda OBJ_FRAME,x
    and #$00FF
    cmp #21
    beq @next
@nohud:
    lda OBJ_SPRITE_ATTR,x
    and #$0010
    beq @emit
    txa
    eor zFrameTick
    and #$0001
    beq @next
@emit:
    jsr ObjEmitObject
@next:
    lda OS_Y0
    inc a
    sta OS_Y0
    cmp #88
    bcs @walked
    jmp @obj                    ; (out of a branch's reach)
@walked:
    PROFX16 20
    sep #$20
.a8
    lda f:OV_MAXR
    cmp #35
    rep #$20
.a16
    bcc @nolines
    jsr ObjLineRule
@nolines:
    PROFX16 21
    jsr ObjPinChoose
    PROFX16 22
    jsr ObjResolve
    PROFX16 23
    jsr ObjAhead
    PROFX16 24
    jsr Obj2Ahead
    PROFX16 25
    jsr ObjQueueLoads
    PROFX16 26
    jsr Obj2Reloads
    PROFX16 27
    sep #$30
.a8
.i8
    CALL ObjPalAssign
    PROFX8 28
    rep #$30
.a16
.i16
    jsr ObjBuildOam
    sep #$30
.a8
.i8
    rts
@out:
.a16
.i16
    sep #$30
.a8
.i8
    rts

; WHAT IT DOES (obj2_): The frame's tail, once the list channels have run (Sa1GameFrame after FrameRunListChannels; NEEDS in obj2_NOTES.txt): the cells the lists
; have just written (ObjLoadList's pending bits) are queued for the blank that follows at once, so an event reaches video memory one blank before the first frame that can show
; it (the frame after the logic that follows). Only what the frame's own loads left of the blank's budget is used.
; Entry: M = 1, X = 1. Exit: M = 1, X = 1; A, X, Y changed.
ObjFrameTail:
.a8
.i8
    sep #$20
.a8
    lda #0
    sta f:OV_NLOADQ
    sta f:OV_NAHEAD
    rep #$30
.a16
.i16
    jsr Obj2Ahead
    jsr ObjQueueLoads
    sep #$30
.a8
.i8
    rts

; @original EmitObjectSprites 00D1:066
; WHAT IT DOES: Adds the cells of one object's frame to the frame's draw list, as the original wrote the object's sprites into the table.
; Entry: X the object (as EmitObjectSprites has it). Exit: N set when the draw list is full, else Z set; M = 1, X = 1.
; @original DrawObjectSprite 0023:321 (the old card's: the same)
EmitObjectSprites:
DrawObjectSprite:
    rep #$30
.a16
.i16
    jsr ObjEmitObject
    lda f:OV_NDRAW
    cmp #OD_MAX
    sep #$30
.a8
.i8
    bcs @full
    lda #0
    rts
@full:
    lda #$80
    rts

; WHAT IT DOES: One object, its frame's parts, into the draw list. Entry: X = the slot (16-bit). Exit: registers changed. M = 0, X = 0 throughout.
ObjEmitObject:
.a16
.i16
    stx <T_SLOT
    lda OBJ_SPRITE_SET,x
    and #$00FF
    cmp #9
    bcc @set
@none:
    rts
@set:
    sta <T_PO
    asl a
    clc
    adc <T_PO
    tax                         ; set * 3
    lda f:OV_SETS,x
    sta <T_P0
    sep #$20
.a8
    lda f:OV_SETS+2,x
    sta <T_P0+2
    rep #$20
.a16
    sep #$20
.a8
    lda <T_P0+2
    rep #$20
.a16
    beq @none                   ; no such set in this profile
    ldx <T_SLOT
    lda OBJ_FRAME,x
    and #$00FF
    beq @none
    jsr ObjFrameSetup
    bcs @none
    ; the object's place and attributes
    ldx <T_SLOT
    txa
    asl a
    tay
    lda OBJ_X,y
    sta <T_PX
    lda OBJ_Y,y
    sta <T_PY
    lda OBJ_FACING_LEFT,x
    and #$00FF
    sta <T_FACE
    lda OBJ_SPRITE_ATTR,x
    and #$00FF
    sta <T_ATTR
    lda OBJ_SPRITE_FLIP,x
    and #$0080
    sta <T_FLIP
    jmp ObjPartLoop

; WHAT IT DOES: Points T_P1 at frame A of the set at T_P0, sets the part count and offset. Entry: A = the frame (1..), T_P0. Exit: C set when the
; set has no such frame or the frame no parts; else T_P1, T_PCNT, T_PO = 1.
ObjFrameSetup:
.a16
.i16
    sta <T_F
    lda [T_P0]                  ; the set's frame count
    cmp <T_F
    bcc @no
    lda <T_F
    asl a
    clc
    adc #2
    tay
    lda [T_P0],y                ; the frame's offset in the set's data
    clc
    adc <T_P0
    sta <T_P1
    sep #$20
.a8
    lda <T_P0+2
    sta <T_P1+2
    rep #$20
.a16
    lda [T_P1]
    and #$00FF
    beq @no
    sta <T_PCNT
    lda #1
    sta <T_PO
    clc
    rts
@no:
    sec
    rts

; WHAT IT DOES: The part loop: each part of the frame at T_P1 (T_PCNT parts of 7 bytes from T_PO), with the object's place in T_PX/T_PY, facing, attribute
; and flip mask. OS_AHEAD nonzero: only the cells every part names are made resident (no position tests, nothing drawn).
; Part bytes: flags, dy, dx facing right, dx facing left, attribute, cell low, cell high (obj_build.py's set_data).
ObjPartLoop:
.a16
.i16
@part:
    ldy <T_PO
    lda [T_P1],y                ; flags | dy << 8
    sta OS_SY
    and #$00FF
    sta <T_F
    ; the first cell
    lda <T_PO
    clc
    adc #4
    tay
    lda [T_P1],y                ; attribute | cell low << 8
    sta OS_P
    and #$00FF
    sta OS_PATTR
    iny
    iny
    lda [T_P1],y
    and #$00FF
    xba
    sta OS_TMP0
    lda OS_P
    xba
    and #$00FF
    ora OS_TMP0
    sta OS_P                  ; the first pattern cell (0-$1FF)
    lda OS_AHEAD
    beq @norm
    lda <T_F
    and #$0031                  ; one column (bit 0 clear) and one row (bits 4-5 clear): the part is one cell, whatever its flips
    bne @general
    lda OS_P                    ; the one cell, as the loops below find it (column 0, row 0)
    and #$01FF
    asl a
    tax
    lda f:OD_DIR,x
    beq @gone
    jsr ObjTouch
@gone:
    jmp @nextpart
@general:
    jmp @cells
@norm:
    ; the part's Y: the object's Y + $40 + dy must lie in 0 to $12F
    lda OS_SY
    xba
    and #$00FF
    cmp #$0080
    bcc @dyp
    ora #$FF00
@dyp:
    clc
    adc <T_PY
    adc #$0040
    cmp #$0130
    bcc @yok
    jmp @nextpart
@yok:
    sta OS_YY
    ; X: facing right dx at +2, facing left at +3 (flags bit 3 flipped)
    lda <T_PO
    clc
    adc #2
    tay
    lda <T_FACE
    beq @right
    iny
    lda <T_F
    eor #$0008
    sta <T_F
@right:
    lda [T_P1],y
    and #$00FF
    cmp #$0080
    bcc @dxp
    ora #$FF00
@dxp:
    clc
    adc <T_PX
    adc #$0020
    cmp #$0120
    bcc @xok
    jmp @nextpart
@xok:
    sta OS_XX
    lda <T_F
    and #$0001
    tax
    lda f:ObjConsts+2,x         ; X_MIN of the width
    and #$00FF
    sta OS_TMP0
    lda OS_XX
    cmp OS_TMP0
    bcs @xmin
    jmp @nextpart
@xmin:
    sec
    sbc #32
    sta OS_SX                 ; the part's left on the picture
    lda OS_YY
    sec
    sbc #64
    sta OS_SY                 ; the part's top
    ; the attribute low byte: bit 7 of the object's attribute: the part's priority and the object's palette; bit 6: the part's attribute plus the
    ; palette; neither: the part's attribute (the original's EmitObjectSprites_at14/at16/at15), then the flip mask on bit 7
    lda <T_ATTR
    and #$000F
    sta OS_PAL
    lda <T_ATTR
    and #$0080
    bne @a80
    lda <T_ATTR
    and #$0040
    bne @a40
    lda OS_PATTR
    and #$008F
    bra @low
@a80:
    lda OS_PATTR
    and #$0080
    ora OS_PAL
    bra @low
@a40:
    lda OS_PATTR
    clc
    adc OS_PAL
    and #$008F
@low:
    eor <T_FLIP
    sta OS_LOW
    ; the entries' attribute flags: vertical flip (bit 7), horizontal flip (bit 6 from flags bit 3), priority 2 (bit 5) in front or 1 (bit 4) behind
    lda <T_F
    and #$0080
    sta OS_TMP0
    lda <T_F
    and #$0008
    asl a
    asl a
    asl a
    ora OS_TMP0
    sta OS_TMP0
    lda OS_LOW
    and #$0080
    beq @behind
    lda #$0020
    bra @prio
@behind:
.if MODE3
    lda f:EngSceneKind          ; a scene's picture is Mode 1: priority 1, as there
    and #$00FF
    cmp #ENG_PROFILE_SCENE
    beq @behind1
    lda #$0000                  ; MODE3 (MODE3_NOTES.txt section 5.3): OBJ priority 0 (2) is behind BG1's low (3) and high (7) tiles; priority 1 (4) would be in front of the low
    bra @prio
@behind1:
    lda #$0010
.else
    lda #$0010
.endif
@prio:
    ora OS_TMP0
    sta OS_TMP0
    lda OS_LOW
    and #$000F
    xba
    ora OS_TMP0
    sta OS_FL
    lda <T_F                    ; a one-cell part (one column, one row; the flips do not matter): its place is the part's, no loops
    and #$0031
    bne @cells
    lda OS_SX
    sta OS_OX
    clc
    adc #15
    cmp #271                    ; -16 < X < 256
    LBCS @nextpart
    lda OS_SY
    sta OS_OY
    clc
    adc #15
    cmp #239                    ; -16 < Y < 224
    LBCS @nextpart
    lda OS_P
    and #$01FF
    asl a
    tax
    lda f:OD_DIR,x
    LBEQ @nextpart
    jsr ObjAppend
    jmp @nextpart
@cells:
    lda <T_F
    and #$0001
    inc a
    sta OS_COLS
    lda <T_F
    lsr a
    lsr a
    lsr a
    lsr a
    and #$0003
    tax
    lda f:ObjRowsTab,x
    and #$00FF
    sta OS_ROWS
    lda #0
    sta OS_CY
@cy:
    lda <T_F
    and #$0080
    beq @cyn
    lda OS_ROWS
    dec a
    sec
    sbc OS_CY
    bra @cyk
@cyn:
    lda OS_CY
@cyk:
    asl a
    asl a
    asl a
    asl a
    clc
    adc OS_SY
    sta OS_OY
    lda #0
    sta OS_CX
@cx:
    lda OS_CY
    asl a
    clc
    adc OS_CX
    clc
    adc OS_P
    and #$01FF
    asl a
    tax
    lda f:OD_DIR,x
    beq @nextcx
    sta OS_TMP1               ; the cell's local id
    lda OS_AHEAD
    bne @ahead
    lda <T_F
    and #$0008
    beq @cxn
    lda OS_COLS
    dec a
    sec
    sbc OS_CX
    bra @cxk
@cxn:
    lda OS_CX
@cxk:
    asl a
    asl a
    asl a
    asl a
    clc
    adc OS_SX
    sta OS_OX
    clc
    adc #15
    cmp #271                    ; -16 < X < 256
    bcs @nextcx
    lda OS_OY
    clc
    adc #15
    cmp #239                    ; -16 < Y < 224
    bcs @nextcx
    lda OS_TMP1
    jsr ObjAppend
    bra @nextcx
@ahead:
    lda OS_TMP1
    jsr ObjTouch
@nextcx:
    lda OS_CX
    inc a
    sta OS_CX
    cmp OS_COLS
    bcs @cxdone
    jmp @cx
@cxdone:
    lda OS_CY
    inc a
    sta OS_CY
    cmp OS_ROWS
    bcs @cydone
    jmp @cy
@cydone:
@nextpart:
    lda <T_PO
    clc
    adc #7
    sta <T_PO
    lda <T_PCNT
    dec a
    sta <T_PCNT
    beq @end
    jmp @part
@end:
    rts

; WHAT IT DOES: The tile weight of a cell at X = A (1 or 2: a cell wholly past the picture's edge on one side has one tile that the SNES does not fetch).
; Exit: A = 1 or 2.
ObjWeight:
.a16
.i16
    bmi @neg
    cmp #248
    bcc @two
    lda #1
    rts
@neg:
    clc
    adc #8
    bmi @one
    beq @one
@two:
    lda #2
    rts
@one:
    lda #1
    rts

; WHAT IT DOES: Appends a cell to the draw list. Entry: A = local id; OS_OX, OS_OY, OS_FL (flags | original palette << 8). Exit: C set when the list is full.
ObjAppend:
.a16
.i16
    sta OS_TMP0
    lda f:OV_NDRAW
    cmp #OD_MAX
    LBCS @full
    asl a
    asl a
    asl a
    tax
    lda OS_OX
    sta f:OD_DRAW+DE_OX,x
    lda OS_OY
    sta f:OD_DRAW+DE_OY,x
    lda OS_TMP0
    sta f:OD_DRAW+DE_ID,x
    lda OS_FL
    sta f:OD_DRAW+DE_FL,x
    lda f:OV_NDRAW
    inc a
    sta f:OV_NDRAW
    ; the 8-line rows it touches: lines max(Y, 0) to min(Y + 15, 223)
    lda OS_OX
    jsr ObjWeight
    sta OS_W
    lda OS_OY
    bpl @ya
    lda #0
@ya:
    lsr a
    lsr a
    lsr a
    tax                         ; first row
    lda OS_OY
    clc
    adc #15
    cmp #224
    bcc @yb
    lda #223
@yb:
    lsr a
    lsr a
    lsr a
    sta OS_TMP0               ; last row
    sep #$20
.a8
@row:
    lda f:OV_ROWS,x
    clc
    adc OS_W
    sta f:OV_ROWS,x
    cmp f:OV_MAXR
    bcc @nomax
    sta f:OV_MAXR
@nomax:
    inx
    txa
    cmp OS_TMP0
    beq @row
    bcc @row
    rep #$20
.a16
    clc
    rts
@full:
    sec
    rts

; WHAT IT DOES: The exact line count for a crowded frame: walks the draw list in order and leaves out (id 0) every cell that would take a line past 34
; tiles or 32 OBJ. Count per line is biased so that one add and a mask test catch both limits.
ObjLineRule:
.a16
.i16
    ldx #0
    lda #$5F5D                  ; tiles + 93, OBJ + 95: bit 7 of a byte set = over the limit
@init:
    sta f:OD_LINES,x
    inx
    inx
    cpx #448
    bcc @init
    lda #0
    sta OS_CY                 ; the entry index
@entry:
    lda OS_CY
    cmp f:OV_NDRAW
    bcc @e
    rts
@e:
    asl a
    asl a
    asl a
    sta OS_CX                 ; byte offset of the entry
    tax
    lda f:OD_DRAW+DE_ID,x
    bne @live
    jmp @nextentry
@live:
    lda f:OD_DRAW+DE_OX,x
    jsr ObjWeight
    ora #$0100
    sta OS_W                  ; the increment: weight | one OBJ
    lda OS_CX
    tax
    lda f:OD_DRAW+DE_OY,x
    bpl @a
    lda #0
@a:
    asl a                       ; first line * 2 (a byte offset)
    sta OS_X0
    lda f:OD_DRAW+DE_OY,x
    clc
    adc #15
    cmp #224
    bcc @b
    lda #223
@b:
    asl a
    sta OS_Y0                 ; last line * 2
    lda OS_X0
    tax
@chk:
    lda f:OD_LINES,x
    clc
    adc OS_W
    and #$8080
    bne @drop
    inx
    inx
    txa
    cmp OS_Y0
    beq @chk
    bcc @chk
    lda OS_X0
    tax
@add:
    lda f:OD_LINES,x
    clc
    adc OS_W
    sta f:OD_LINES,x
    inx
    inx
    txa
    cmp OS_Y0
    beq @add
    bcc @add
    bra @nextentry
@drop:
    lda OS_CX
    tax
    lda #0
    sta f:OD_DRAW+DE_ID,x
@nextentry:
    lda OS_CY
    inc a
    sta OS_CY
    jmp @entry

; WHAT IT DOES: Chooses the pinned OBJ table the frame draws from: the lowest table (1-3) that holds every pinned cell the frame's entries use (OV_PAIRH);
; an entry whose cell the table lacks is left out. No pinned cell drawn: table 1 (the OBSEL default).
ObjPinChoose:
.a16
.i16
    sep #$20
.a8
    lda #1
    sta f:OV_PAIRH
    rep #$20
.a16
    lda f:OV_NPIN
    bne @pins
    rts
@pins:
    ; the pin table's far pointer into T_P0
    lda f:OV_PININ
    sta <T_P0
    sep #$20
.a8
    lda f:OV_PININ+2
    sta <T_P0+2
    rep #$20
.a16
    lda #7
    sta OS_TMP1               ; the tables that hold every pinned cell so far
    lda #0
    sta OS_CY
@e:
    lda OS_CY
    cmp f:OV_NDRAW
    bcs @chosen
    asl a
    asl a
    asl a
    tax
    lda f:OD_DRAW+DE_ID,x
    beq @n
    cmp f:OV_NPIN
    beq @p
    bcs @n
@p:
    dec a
    asl a
    asl a
    tay
    lda [T_P0],y
    and #$00FF
    and OS_TMP1
    beq @n                      ; none would hold it with the others: keep the mask, this entry will be left out below
    sta OS_TMP1
@n:
    lda OS_CY
    inc a
    sta OS_CY
    bra @e
@chosen:
    lda OS_TMP1
    ldx #1
    bit #1
    bne @h
    ldx #2
    bit #2
    bne @h
    ldx #3
@h:
    txa
    sta OS_TMP0
    sep #$20
.a8
    sta f:OV_PAIRH
    rep #$20
.a16
    ; leave out the entries whose pinned cell the chosen table lacks
    lda #0
    sta OS_CY
@e2:
    lda OS_CY
    cmp f:OV_NDRAW
    bcs @done
    asl a
    asl a
    asl a
    tax
    lda f:OD_DRAW+DE_ID,x
    beq @n2
    cmp f:OV_NPIN
    beq @p2
    bcs @n2
@p2:
    dec a
    asl a
    asl a
    clc
    adc OS_TMP0
    tay
    lda [T_P0],y
    and #$00FF
    cmp #$00FF
    bne @n2
    lda #0
    sta f:OD_DRAW+DE_ID,x
@n2:
    lda OS_CY
    inc a
    sta OS_CY
    bra @e2
@done:
    rts

; WHAT IT DOES: Makes every cell the draw list names resident or queued: stamps the ones in VRAM (so the ring does not give them up this frame), then gives each
; missing one a ring slot (ObjCellAlloc) and puts it in the load queue; an entry whose cell finds no slot (no free slot, queue full) is left out (id 0).
ObjResolve:
.a16
.i16
    lda #0
    sta OS_CY
@c1:
    lda OS_CY
    cmp f:OV_NDRAW
    bcs @c1done
    asl a
    asl a
    asl a
    tax
    lda f:OD_DRAW+DE_ID,x
    beq @c1n
    cmp f:OV_NPIN
    beq @c1n
    bcc @c1n
    jsr ObjStampId
@c1n:
    lda OS_CY
    inc a
    sta OS_CY
    bra @c1
@c1done:
    lda #0
    sta OS_CY
@c2:
    lda OS_CY
    cmp f:OV_NDRAW
    bcs @c2done
    asl a
    asl a
    asl a
    sta OS_CX
    tax
    lda f:OD_DRAW+DE_ID,x
    beq @c2n
    cmp f:OV_NPIN
    beq @c2n
    bcc @c2n
    tay
    jsr ObjSlotOf               ; A = the slot or $FF, Y = the id kept
    cmp #$00FF
    bne @c2n
    tya
    jsr ObjCellAlloc
    bcc @c2n
    lda OS_CX
    tax
    lda #0
    sta f:OD_DRAW+DE_ID,x
@c2n:
    lda OS_CY
    inc a
    sta OS_CY
    bra @c2
@c2done:
    rts

; WHAT IT DOES: A = the local id's ring slot ($FF none), Y unchanged. Entry: Y = the id (16-bit).
ObjSlotOf:
.a16
.i16
    tyx
    lda f:OD_SLOT,x
    and #$00FF
    rts

; WHAT IT DOES: Stamps the ring slot of the id in A (when it has one) with the frame's stamp. Registers changed.
ObjStampId:
.a16
.i16
    tax
    lda f:OD_SLOT,x
    and #$00FF
    cmp #$00FF
    beq @no
    tax
    sep #$20
.a8
    lda f:OV_STAMP
    sta f:OD_STAMP,x
    rep #$20
.a16
@no:
    rts

; WHAT IT DOES: Gives the local id in A a ring slot: the next slot of the ring whose stamp is not this frame's, its old cell given up, the id put in the load
; queue (slot, id). Exit: C clear: A = the slot; C set: no slot or the queue is full (nothing changed).
ObjCellAlloc:
.a16
.i16
    sta OS_TMP0               ; the id
    lda f:OV_NLOADQ
    and #$00FF
    cmp #OV_LOADQ_MAX
    bcs @fail
    lda f:OV_RINGN
    sta OS_TMP1               ; tries
@try:
    lda f:OV_RINGPOS
    tax
    sep #$20
.a8
    lda f:OD_STAMP,x
    cmp f:OV_STAMP
    rep #$20
.a16
    bne @take
    jsr ObjRingNext
    lda OS_TMP1
    dec a
    sta OS_TMP1
    bne @try
@fail:
    sec
    rts
@take:
    txa
    sta OS_TMP1               ; the slot
    txa
    asl a
    tax
    lda f:OD_OWNER,x
    beq @free
    tax
    sep #$20
.a8
    lda #$FF
    sta f:OD_SLOT,x             ; the old cell is no longer in VRAM
    rep #$20
.a16
@free:
    lda OS_TMP1
    asl a
    tax
    lda OS_TMP0
    sta f:OD_OWNER,x
    tax
    sep #$20
.a8
    lda OS_TMP1
    sta f:OD_SLOT,x
    rep #$20
.a16
    lda OS_TMP1
    tax
    sep #$20
.a8
    lda f:OV_STAMP
    sta f:OD_STAMP,x
    rep #$20
.a16
    ; the load queue entry
    lda f:OV_NLOADQ
    and #$00FF
    asl a
    asl a
    tax
    lda OS_TMP1
    sta f:OV_LOADQ,x
    lda OS_TMP0
    sta f:OV_LOADQ+2,x
    sep #$20
.a8
    lda f:OV_NLOADQ
    inc a
    sta f:OV_NLOADQ
    rep #$20
.a16
    jsr ObjRingNext
    lda OS_TMP1
    clc
    rts

ObjRingNext:
.a16
.i16
    lda f:OV_RINGPOS
    inc a
    cmp f:OV_RINGN
    bcc @ok
    lda #0
@ok:
    sta f:OV_RINGPOS
    rts

; WHAT IT DOES: The load-ahead pass (docs/rondo/SNES_PLAN.md 12.3: graphics are loaded when their object is created, before it is on screen): every object of the
; list with a frame that lies within 128 pixels of the picture has the cells of its frame, and of the next frame of its set, made resident (queued after the
; frame's own needs, so the budget serves those first; a cell that finds no free slot is simply not loaded ahead).
ObjAhead:
.a16
.i16
    lda f:OV_MAGIC
    cmp #OBJ_MAGIC
    bne @none
    sep #$20
.a8
    lda f:OV_PROF
    cmp #$FF
    rep #$20
.a16
    bne @go
@none:
    rts
@go:
    lda #1
    sta OS_AHEAD
    lda zRasterStage
    and #$00FF
    cmp #5
    bcc @rs
    lda #0
@rs:
    asl a
    asl a
    asl a
    sta OS_TMP1
    asl a
    sta OS_TMP0
    asl a
    asl a
    clc
    adc OS_TMP0
    adc OS_TMP1
    sta OS_X0
    lda #0
    sta OS_Y0
@obj:
    lda f:OV_MODE
    and #$0001
    bne @seq
    lda OS_X0
    clc
    adc OS_Y0
    tax                         ; X = the list place of slot i
    lda OS_X0
    clc
    adc #88
    sta OS_XE
@sk:                            ; on to the next slot with a frame
    lda f:ObjLists,x
    and #$00FF
    tay
    lda OBJ_FRAME,y
    and #$00FF
    bne @got
    inx
    cpx OS_XE
    bne @sk
    lda #88                     ; none left: i past the end
    sta OS_Y0
    brl @next
@got:
    txa
    sec
    sbc OS_X0
    sta OS_Y0                   ; i
    tyx                         ; X = the slot
    bra @have
@seq:
    lda OS_Y0
    tax
    lda OBJ_FRAME,x
    and #$00FF
    LBEQ @next
@have:
    stx <T_SLOT
    lda OBJ_SPRITE_SET,x        ; obj2_: the object's sprite set is alive (near the screen or not)
    and #$00FF
    cmp #9
    bcs @noalive
    asl a
    phx
    tax
    lda f:Bits16,x
    plx
    ora f:OV_ALIVE
    sta f:OV_ALIVE
@noalive:
    txa
    asl a
    tay
    lda OBJ_X,y
    clc
    adc #128
    cmp #512
    bcs @next
    lda OBJ_Y,y
    clc
    adc #128
    cmp #480
    bcs @next
    ; the set
    lda OBJ_SPRITE_SET,x
    and #$00FF
    cmp #9
    bcs @next
    sta <T_PO
    asl a
    clc
    adc <T_PO
    tax
    lda f:OV_SETS,x
    sta <T_P0
    sep #$20
.a8
    lda f:OV_SETS+2,x
    sta <T_P0+2
    rep #$20
.a16
    sep #$20
.a8
    lda <T_P0+2
    rep #$20
.a16
    beq @next
    ldx <T_SLOT
    lda OBJ_FRAME,x
    and #$00FF
    sta OS_TMP0
    jsr ObjAheadFrame
    lda OS_TMP0
    inc a
    jsr ObjAheadFrame
@next:
    lda OS_Y0
    inc a
    sta OS_Y0
    cmp #88
    LBCC @obj
    lda #0
    sta OS_AHEAD
    rts

; Names the cells of frame A of the set at T_P0 (OS_AHEAD set). Preserves OS_TMP0.
ObjAheadFrame:
.a16
.i16
    pha
    lda OS_TMP0
    pha
    lda $03,s
    jsr ObjFrameSetup
    bcs @out
    jsr ObjPartLoop
@out:
    pla
    sta OS_TMP0
    pla
    rts

; WHAT IT DOES: Makes the id in A resident for the load-ahead pass: stamped when in VRAM, else given a ring slot (when a free one and queue room exist).
ObjTouch:
.a16
.i16
    cmp f:OV_NPIN
    beq @pin
    bcc @pin
    tax                         ; the id
    lda f:OD_SLOT,x
    and #$00FF
    cmp #$00FF
    beq @alloc
    tax                         ; in video memory: stamped with this frame's stamp
    sep #$20
.a8
    lda f:OV_STAMP
    sta f:OD_STAMP,x
    rep #$20
.a16
@pin:
    rts
@alloc:
    txa                         ; X still the id
    jmp ObjCellAlloc

; WHAT IT DOES: Sends the queued cells to VRAM through the kernel's OBJ queue: for each (slot, id) two records straight from ROM (the cell's top two tiles, then its
; bottom two: VMADD top = table base + (slot & $78) * 64 words, bottom 256 words on), only when the blank's budget (EngBudget and the OBJ share) still holds both
; (2 x 125 units). A cell that does not get in is given its slot back and its entries are left out of the frame.
ObjQueueLoads:
.a16
.i16
    lda f:OV_NLOADQ
    and #$00FF
    bne @some
    rts
@some:
    lda f:OV_CELLSP
    sta <T_P0
    sep #$20
.a8
    lda f:OV_CELLSP+2
    sta <T_P0+2
    rep #$20
.a16
    lda #0
    sta OS_CY
@q:
    lda OS_CY
    asl a
    asl a
    tax
    lda f:OV_LOADQ,x
    sta OS_TMP0               ; slot
    lda f:OV_LOADQ+2,x
    sta OS_TMP1               ; id
    lda f:EngBudget
    cmp #250
    LBCC @refuse
    lda f:EngBudgetObj
    cmp #250
    LBCC @refuse
    ; the cell's far address: global id -> ObjGCells; a dynamic cell's (obj2_dyn.s) is its place in BW-RAM
    lda OS_TMP1
    cmp #OBJDYN_ID0
    bcc @rom
    sec
    sbc #OBJDYN_ID0
    xba
    lsr a
    clc
    adc #OBJDYN&$FFFF
    sta f:EngVqArg+2
    sep #$20
.a8
    lda #^OBJDYN
    sta f:EngVqArg+4
    rep #$20
.a16
    bra @addr
@rom:
    lda OS_TMP1
    dec a
    asl a
    tay
    lda [T_P0],y                ; the global id
    GCELL
    lda [T_P1]
    sta f:EngVqArg+2            ; the source: low word
    ldy #2
    sep #$20
.a8
    lda [T_P1],y
    sta f:EngVqArg+4
    rep #$20
.a16
@addr:
    ; the VRAM address of the top tiles: base + (slot & $78) << 6 words (slot & 7) << 5 added
    lda OS_TMP0
    and #$0078
    xba
    lsr a
    lsr a
    sta OS_TMP2               ; (slot & $78) << 6
    lda OS_TMP0
    and #$0007
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc OS_TMP2
    clc
    adc f:OV_BASEW
    sta f:EngVqArg
    sep #$30
.a8
.i8
    CALL VqAddCell              ; both records (top tiles, bottom tiles) or none
    rep #$30
.a16
.i16
    bcs @refuse
    lda OS_TMP1               ; both records are queued: a dynamic cell's new pixels are in
    cmp #OBJDYN_ID0
    bcc @nextq
    sec
    sbc #OBJDYN_ID0
    tax
    sep #$20
.a8
    lda #0
    sta f:Obj2DynDirty,x
    rep #$20
.a16
    bra @nextq
@refuse:
    ; the cell stays out of VRAM: its slot is free again and every entry of the frame that names it is left out
    lda OS_TMP1
    tax
    sep #$20
.a8
    lda #$FF
    sta f:OD_SLOT,x
    rep #$20
.a16
    lda OS_TMP0
    asl a
    tax
    lda #0
    sta f:OD_OWNER,x
    lda #0
    sta OS_CX
@scan:
    lda OS_CX
    cmp f:OV_NDRAW
    bcs @nextq
    asl a
    asl a
    asl a
    tax
    lda f:OD_DRAW+DE_ID,x
    cmp OS_TMP1
    bne @sn
    lda #0
    sta f:OD_DRAW+DE_ID,x
@sn:
    lda OS_CX
    inc a
    sta OS_CX
    bra @scan
@nextq:
    lda OS_CY
    inc a
    sta OS_CY
    sep #$20
.a8
    lda f:OV_NLOADQ
    rep #$20
.a16
    and #$00FF
    cmp OS_CY
    beq @doneq
    LBCS @q
@doneq:
    rts

; WHAT IT DOES: Builds EngOam from the draw list (entries with a cell in VRAM, in order, at most 128), the high table, hides the entries left over from the frame
; before, and sets EngObsel from the pinned table the frame draws from.
ObjBuildOam:
.a16
.i16
    ; OBSEL: the name base from the OBJ table 0's VRAM address (word address >> 13), the gap from the pinned table
    lda f:OV_BASEW
    and #$E000
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sta OS_TMP0
    sep #$20
.a8
    lda f:OV_PAIRH
    dec a
    asl a
    asl a
    asl a
    ora OS_TMP0
    sta f:EngObsel
    rep #$20
.a16
    ; the high table cleared
    lda #0
    ldx #30
@hc:
    sta f:EngOam+512,x
    dex
    dex
    bpl @hc
    lda f:OV_PININ
    sta <T_P0
    sep #$20
.a8
    lda f:OV_PININ+2
    sta <T_P0+2
    rep #$20
.a16
    lda #0
    sta OS_CY                 ; entry
    sta OS_CX                 ; OBJ written
@e:
    lda OS_CY
    cmp f:OV_NDRAW
    LBCS @finish
    lda OS_CX
    cmp #128
    LBCS @finish
    lda OS_CY
    asl a
    asl a
    asl a
    tax
    lda f:OD_DRAW+DE_ID,x
    LBEQ @next
    pha
    lda f:OD_DRAW+DE_OX,x
    sta OS_OX
    lda f:OD_DRAW+DE_OY,x
    sta OS_OY
    lda f:OD_DRAW+DE_FL,x
    sta OS_FL
    pla
    cmp f:OV_NPIN
    beq @pinned
    bcs @ring
@pinned:
    dec a
    asl a
    asl a
    sta OS_TMP0
    lda f:OV_PAIRH
    and #$00FF
    clc
    adc OS_TMP0
    tay
    lda [T_P0],y
    and #$00FF
    cmp #$00FF
    LBEQ @next
    sta OS_TMP1               ; the slot in the pinned table
    lda #1
    sta OS_TMP2               ; table bit
    bra @tile
@ring:
    tax
    lda f:OD_SLOT,x
    and #$00FF
    cmp #$00FF
    LBEQ @next
    sta OS_TMP1
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$0001
    sta OS_TMP2               ; table bit
@tile:
    lda OS_TMP1
    and #$003F
    sta OS_TMP1               ; k
    and #$0038
    asl a
    asl a
    sta OS_Y1                 ; (k & $38) << 2
    lda OS_TMP1
    and #$0007
    asl a
    ora OS_Y1
    sta OS_TMP1               ; the tile number
    lda OS_FL
    xba
    and #$000F
    tax
    lda f:ObjPalSlot,x
    and #$00FF
    cmp #$00FF
    bne @ps
    lda #0
@ps:
    asl a
    ora OS_TMP2
    sta OS_TMP2               ; palette << 1 | table bit
    lda OS_FL
    and #$00F0
    ora OS_TMP2
    sta OS_TMP2               ; the OAM attribute byte
    ; the high table bits: X bit 8 (the cell is left of the picture) and the size bit (16 x 16), at 2 * (n & 3)
    lda OS_OX
    xba
    and #$0001
    ora #$0002
    sta OS_Y1
    lda OS_CX
    and #$0003
    asl a
    tax
    lda OS_Y1
@sh:
    cpx #0
    beq @shd
    asl a
    dex
    bra @sh
@shd:
    sta OS_Y1
    lda OS_CX
    asl a
    asl a
    tax
    sep #$20
.a8
    lda OS_OX
    sta f:EngOam,x
    lda OS_OY
    sta f:EngOam+1,x
    lda OS_TMP1
    sta f:EngOam+2,x
    lda OS_TMP2
    sta f:EngOam+3,x
    rep #$20
.a16
    lda OS_CX
    lsr a
    lsr a
    tax
    sep #$20
.a8
    lda f:EngOam+512,x
    ora OS_Y1
    sta f:EngOam+512,x
    rep #$20
.a16
    lda OS_CX
    inc a
    sta OS_CX
@next:
    lda OS_CY
    inc a
    sta OS_CY
    jmp @e
@finish:
    ; hide what the frame before showed beyond this one's entries
    lda OS_CX
    sta OS_TMP0
@hide:
    lda OS_TMP0
    cmp f:OV_OAMPREV
    bcs @hidden
    asl a
    asl a
    tax
    sep #$20
.a8
    lda #$E0
    sta f:EngOam+1,x
    rep #$20
.a16
    lda OS_TMP0
    inc a
    sta OS_TMP0
    bra @hide
@hidden:
    lda OS_CX
    sta f:OV_OAMPREV
    rts

.include "obj2_ahead.inc"
