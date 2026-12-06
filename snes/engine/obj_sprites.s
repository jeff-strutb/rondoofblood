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
;   2 leaves out the rearmost cells where a line would hold more than 34 tiles / 32 OBJ (the walk runs only when the line counts of all the
;     cells together put some line over: ObjLineRule);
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
    sta f:OV_ASTATE             ; no load-ahead stamps owed yet this frame
    sep #$20
.a8
    sta f:OV_NAHEAD             ; obj2_: cells the event load-ahead has queued this frame
    sta f:OV_FULL               ; no allocation has found the ring full yet this frame
    rep #$20
.a16
    ldx #416                    ; the line changes (OD_DIFF, 225 words) cleared
@clr:
.repeat 16, K
    sta f:OD_DIFF+2*K,x
.endrepeat
    txa
    sec
    sbc #32
    tax
    lda #0
    bcs @clr
    sta f:OD_DIFF+448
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
    jsr ObjPassConsts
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
    jsr ObjLineRule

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
    jsr ObjPassConsts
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
    ; the object's part rules, once: the dx byte and the flip turn by facing, the attribute rule and palette
    lda <T_FACE
    beq @fr
    lda #3
    sta OS_DXO
    lda #8
    sta OS_FEOR
    bra @fd
@fr:
    lda #2
    sta OS_DXO
    lda #0
    sta OS_FEOR
@fd:
    lda <T_ATTR
    and #$000F
    sta OS_PAL
    lda <T_ATTR
    and #$0080
    beq @n80
    lda #$8000
    bra @atm
@n80:
    lda <T_ATTR
    and #$0040
@atm:
    sta OS_ATM
    jmp ObjPartLoop

; WHAT IT DOES: The sprite pass's constants, once a pass: X_MIN of one- and two-column parts (ObjConsts + 2, + 3) and the entry priority of a part behind the
; playfield (MODE3: 0 in a room, OBJ priority 0 behind BG1's tiles; a scene's Mode 1 picture, and without MODE3: $10, priority 1).
; Entry: 16-bit M and X. Exit: A, X changed.
ObjPassConsts:
.a16
.i16
    lda f:ObjConsts+2
    and #$00FF
    sta OS_XMIN0
    lda f:ObjConsts+3
    and #$00FF
    sta OS_XMIN1
.if MODE3
    lda f:EngSceneKind          ; a scene's picture is Mode 1: priority 1, as there
    and #$00FF
    cmp #ENG_PROFILE_SCENE
    beq @b1
    lda #$0000                  ; MODE3 (MODE3_NOTES.txt section 5.3): OBJ priority 0 (2) is behind BG1's low (3) and high (7) tiles; priority 1 (4) would be in front of the low
    bra @b
@b1:
    lda #$0010
@b:
.else
    lda #$0010
.endif
    sta OS_BEHIND
    rts

; Flip bits of an entry by the part's flags & $88, shifted right twice (0, 2, $20, $22): bit 7 vertical (flags bit 7), bit 6 horizontal (flags bit 3).
ObjFlipTab:
    .word $0000, $0040, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, $0080, $00C0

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
; and flip mask. (The load-ahead pass walks parts with ObjAheadParts.)
; Part bytes: flags, dy, dx facing right, dx facing left, attribute, cell low, cell high (obj_build.py's set_data).
ObjPartLoop:
.a16
.i16
@part:
    ldy <T_PO
    lda [T_P1],y                ; flags | dy << 8
    tax
    and #$00FF
    eor OS_FEOR                 ; facing left: the horizontal flip (flags bit 3) turned
    sta <T_F
    ; the part's Y: the object's Y + $40 + dy must lie in 0 to $12F
    txa
    xba
    and #$00FF
    eor #$0080
    sec
    sbc #$0080                  ; dy, signed
    clc
    adc <T_PY
    adc #$0040
    cmp #$0130
    LBCS @nextpart
    sbc #$003F                  ; (C clear: 64 off) the part's top
    sta OS_SY
    ; X: facing right dx at +2, facing left at +3
    tya
    clc
    adc OS_DXO
    tay
    lda [T_P1],y
    and #$00FF
    eor #$0080
    sec
    sbc #$0080                  ; dx, signed
    clc
    adc <T_PX
    adc #$0020
    cmp #$0120
    LBCS @nextpart
    tax                         ; X_MIN of the width (flags bit 0)
    lda <T_F
    lsr a
    txa
    bcs @xw2
    cmp OS_XMIN0
    LBCC @nextpart
    bra @xok
@xw2:
    cmp OS_XMIN1
    LBCC @nextpart
@xok:
    sbc #32                     ; (C set) the part's left on the picture
    sta OS_SX
    ; the attribute (+4) and the first pattern cell (+5, +6)
    lda <T_PO
    clc
    adc #4
    tay
    lda [T_P1],y
    and #$00FF
    sta OS_PATTR
    iny
    lda [T_P1],y
    and #$01FF
    sta OS_P
    ; the attribute low byte: bit 7 of the object's attribute: the part's priority and the object's palette; bit 6: the part's attribute plus the
    ; palette; neither: the part's attribute (the original's EmitObjectSprites_at14/at16/at15), then the flip mask on bit 7
    lda OS_ATM
    beq @aplain
    bmi @a80
    lda OS_PATTR
    clc
    adc OS_PAL
    and #$008F
    bra @low
@a80:
    lda OS_PATTR
    and #$0080
    ora OS_PAL
    bra @low
@aplain:
    lda OS_PATTR
    and #$008F
@low:
    eor <T_FLIP
    sta OS_LOW
    ; the entries' attribute flags: vertical flip (bit 7), horizontal flip (bit 6 from flags bit 3), priority 2 (bit 5) in front or the pass's behind value
    and #$0080
    beq @behind
    lda #$0020
    bra @prio
@behind:
    lda OS_BEHIND
@prio:
    sta OS_TMP0
    lda <T_F
    and #$0088
    lsr a
    lsr a
    tax
    lda f:ObjFlipTab,x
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
    ; a part of COLS x ROWS cells: cell (cy, cx) is pattern cell P + cy * 2 + cx (mod $200), drawn at column cx (flipped: COLS - 1 - cx) and row
    ; cy (flipped: ROWS - 1 - cy); appended row by row, cx 0 first. OS_XX / OS_YY: the X of cx 0 / 1; OS_OY the row's Y, OS_G its step;
    ; OS_CX the row's first pattern cell; OS_CY rows left.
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
    sta OS_CY
    lda OS_P
    sta OS_CX
@cdraw:
    lda <T_F
    and #$0008
    beq @xn
    lda OS_COLS                 ; flipped: cx 0 in the last column, cx 1 in the first
    dec a
    asl a
    asl a
    asl a
    asl a
    clc
    adc OS_SX
    sta OS_XX
    lda OS_SX
    sta OS_YY
    bra @xd
@xn:
    lda OS_SX
    sta OS_XX
    clc
    adc #16
    sta OS_YY
@xd:
    lda <T_F
    and #$0080
    beq @yn
    lda OS_ROWS                 ; flipped: cy 0 in the last row, upwards
    dec a
    asl a
    asl a
    asl a
    asl a
    clc
    adc OS_SY
    sta OS_OY
    lda #$FFF0
    bra @yd
@yn:
    lda OS_SY
    sta OS_OY
    lda #16
@yd:
    sta OS_G
@dr:
    lda OS_OY
    clc
    adc #15
    cmp #239                    ; -16 < Y < 224
    bcs @dn
    lda OS_CX
    and #$01FF
    asl a
    tax
    lda f:OD_DIR,x
    beq @d1
    tay
    lda OS_XX
    sta OS_OX
    clc
    adc #15
    cmp #271                    ; -16 < X < 256
    bcs @d1
    tya
    jsr ObjAppend
@d1:
    lda OS_COLS
    cmp #2
    bne @dn
    lda OS_CX
    inc a
    and #$01FF
    asl a
    tax
    lda f:OD_DIR,x
    beq @dn
    tay
    lda OS_YY
    sta OS_OX
    clc
    adc #15
    cmp #271
    bcs @dn
    tya
    jsr ObjAppend
@dn:
    lda OS_OY
    clc
    adc OS_G
    sta OS_OY
    lda OS_CX
    clc
    adc #2
    sta OS_CX
    dec OS_CY
    bne @dr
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

; WHAT IT DOES: Appends a cell to the draw list. Entry: A = local id; OS_OX, OS_OY, OS_FL (flags | original palette << 8). Exit: C set when the list is full.
; Y changed; OS_W the cell's line increment (tile weight | one OBJ << 8), added to OD_DIFF at its first line (max(Y, 0)) and taken off past its last
; (min(Y + 16, 224)), for the line rule's test.
ObjAppend:
.a16
.i16
    tay
    lda f:OV_NDRAW
    cmp #OD_MAX
    bcs @full
    inc a
    sta f:OV_NDRAW
    dec a
    asl a
    asl a
    asl a
    tax
    lda OS_OX
    sta f:OD_DRAW+DE_OX,x
    lda OS_OY
    sta f:OD_DRAW+DE_OY,x
    tya
    sta f:OD_DRAW+DE_ID,x
    lda OS_FL
    sta f:OD_DRAW+DE_FL,x
    lda OS_OX                   ; the weight: 1 when X <= -8 or X >= 248 (one tile past the picture's edge), else 2
    bmi @wn
    cmp #248
    bcs @w1
@w2:
    lda #$0102
    bra @ws
@wn:
    cmp #$FFF9
    bcs @w2
@w1:
    lda #$0101
@ws:
    sta OS_W
    lda OS_OY
    clc
    adc #16
    cmp #224
    bcc @l
    lda #224
@l:
    asl a
    tax
    lda f:OD_DIFF,x
    sec
    sbc OS_W
    sta f:OD_DIFF,x
    lda OS_OY
    bpl @f
    lda #0
@f:
    asl a
    tax
    lda f:OD_DIFF,x
    clc
    adc OS_W
    sta f:OD_DIFF,x
    clc
    rts
@full:
    sec
    rts

; WHAT IT DOES: The exact line count for a crowded frame: walks the draw list in order and leaves out (id 0) every cell that would take a line past 34
; tiles or 32 OBJ. Count per line is biased so that one add and a mask test catch both limits.
; HOW: a cell covers lines f = max(Y, 0) to l = min(Y + 15, 223), 16 - m of them; the check and the add are 16 unrolled slots each, slot k reading line
; l - 15 + k (X = l * 2), entered at slot m through JMP (abs) on T_P1 (D = $3000: bank 0 $3003 is I-RAM). No add carries out of a byte (the low byte is at
; most $7F + 2, the high $7F + 1), so C stays clear through the slots. Y = the entry's byte offset, T_F = the increment (weight | one OBJ), T_PX = l * 2,
; T_PY = m, T_PCNT = the list's end offset.
; First test (ObjLineRule): when every cell together fits each line, the walk would leave none out, so it is not run. Each cell added its increment at
; its first line and took it off past its last (OD_DIFF, ObjAppend); one scan of the 224 lines sums them, the count biased by $5D in the tiles byte: a line is over
; when the sum reaches $2100 (33 OBJ; while OBJ <= 32 the tiles, at most 64, keep the low byte under $100) or its low byte bit 7 is set (35 tiles).
; With 128 or more entries a line could hold more than 255 tiles, so the walk runs.
ObjLineRule:
.a16
.i16
    lda f:OV_NDRAW
    bne ObjLR_some
    rts
ObjLR_some:
    cmp #128
    bcc ObjLR_scan
    jmp ObjLR_exact
ObjLR_scan:
    lda #$005D
    ldx #0
    clc
    bra ObjLR_sl
ObjLR_ov:
    txa                         ; the first over line is at or past this group's first: OS_X0
    lsr a
    sta OS_X0
    jmp ObjLR_bot
ObjLR_sl:
.repeat 8, K
    adc f:OD_DIFF+2*K,x
    cmp #$2100
    bcs ObjLR_ov
    bit #$0080
    bne ObjLR_ov
.endrepeat
    tay
    txa
    adc #16
    tax
    tya
    cpx #448
    bcc ObjLR_sl
    rts                         ; no line over: nothing left out
; the last over line: the count at line y is the bias less the changes past it (lines 224 down to y + 1), four lines a group, X = (y + 1) * 2 of the
; group's lowest line; an over line y in the group is at most X / 2 + 2: OS_Y0
ObjLR_bot:
    lda #$005D
    ldx #442
    bra ObjLR_bl
ObjLR_bov:
    txa
    lsr a
    clc
    adc #2
    sta OS_Y0
    jmp ObjLR_wk
ObjLR_bl:
.repeat 4, K
    sec
    sbc f:OD_DIFF+2*(3-K),x
    cmp #$2100
    bcs ObjLR_bov
    bit #$0080
    bne ObjLR_bov
.endrepeat
    tay
    txa
    sec
    sbc #8
    bmi ObjLR_bnone
    tax
    tya
    bra ObjLR_bl
ObjLR_bnone:
    lda #223
    sta OS_Y0
    bra ObjLR_wk
ObjLR_exact:                    ; 128 entries or more: every cell walked
    lda #0
    sta OS_X0
    lda #223
    sta OS_Y0
ObjLR_wk:
    lda #$5F5D                  ; tiles + 93, OBJ + 95: bit 7 of a byte set = over the limit
    ldx #416
ObjLR_init:
.repeat 16, K
    sta f:OD_LINES+2*K,x
.endrepeat
    txa
    sec
    sbc #32
    tax
    lda #$5F5D
    bcs ObjLR_init
    lda f:OV_NDRAW
    asl a
    asl a
    asl a
    sta <T_PCNT
    ldy #0
    bra ObjLR_test
ObjLR_drop:
    tyx
    lda #0
    sta f:OD_DRAW+DE_ID,x
ObjLR_next:
    tya
    clc
    adc #8
    tay
ObjLR_test:
    cpy <T_PCNT
    bcc ObjLR_e
    rts
ObjLR_e:
    tyx
    lda f:OD_DRAW+DE_ID,x
    beq ObjLR_next
    lda f:OD_DRAW+DE_OY,x       ; only a cell with a line from OS_X0 to OS_Y0 can be left out or change an over line's count
    clc
    adc #15
    cmp OS_X0
    bcc ObjLR_next
    sbc #15                     ; (C set)
    bmi ObjLR_in
    cmp OS_Y0
    beq ObjLR_in
    bcs ObjLR_next
ObjLR_in:
    lda f:OD_DRAW+DE_OX,x       ; the weight (as ObjAppend): 1 when X <= -8 or X >= 248, else 2
    bmi ObjLR_wn
    cmp #248
    bcs ObjLR_w1
ObjLR_w2:
    lda #$0102
    bra ObjLR_ws
ObjLR_wn:
    cmp #$FFF9
    bcs ObjLR_w2
ObjLR_w1:
    lda #$0101
ObjLR_ws:
    sta <T_F
    lda f:OD_DRAW+DE_OY,x
    bmi ObjLR_yn
    cmp #209
    bcs ObjLR_yl
    adc #15                     ; 0 <= Y <= 208: l = Y + 15, m = 0
    asl a
    sta <T_PX
    lda #0
    bra ObjLR_ym
ObjLR_yn:
    clc                         ; Y < 0: l = Y + 15, m = -Y
    adc #15
    asl a
    sta <T_PX
    lda f:OD_DRAW+DE_OY,x
    eor #$FFFF
    inc a
    bra ObjLR_ym
ObjLR_yl:
    sbc #208                    ; Y > 208 (C set): l = 223, m = Y - 208
    pha
    lda #446
    sta <T_PX
    pla
ObjLR_ym:
    sta <T_PY
    asl a
    sta <T_P1
    asl a
    asl a
    clc
    adc <T_P1
    adc <T_PY                   ; m * 11 (a check slot's bytes)
    adc #.loword(ObjLR_chk)
    sta <T_P1
    ldx <T_PX
    clc
    jmp ($3000+T_P1)
ObjLR_dropa:
    jmp ObjLR_drop
ObjLR_chk:
.repeat 16, K
    lda f:OD_LINES-30+2*K,x
    adc <T_F
    bit #$8080
  .if K < 9
    bne ObjLR_dropa
  .else
    bne ObjLR_dropb
  .endif
.endrepeat
    lda <T_PY                   ; every line has room: the add, entered at slot m
    asl a
    sta <T_P1
    asl a
    asl a
    clc
    adc <T_P1                   ; m * 10 (an add slot's bytes)
    adc #.loword(ObjLR_add)
    sta <T_P1
    clc
    jmp ($3000+T_P1)
ObjLR_dropb:
    jmp ObjLR_drop
ObjLR_add:
.repeat 16, K
    lda f:OD_LINES-30+2*K,x
    adc <T_F
    sta f:OD_LINES-30+2*K,x
.endrepeat
    jmp ObjLR_next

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
    lda f:OV_NDRAW
    asl a
    asl a
    asl a
    sta <T_PCNT                 ; the list's end offset
    lda #0
    sta OS_TMP2                 ; not 0: some entry's cell is not in video memory
    ldx #0
@c1:
    cpx <T_PCNT
    bcs @c1done
    lda f:OD_DRAW+DE_ID,x
    beq @c1n
    cmp f:OV_NPIN
    beq @c1n
    bcc @c1n
    phx
    tax
    lda f:OD_SLOT,x
    and #$00FF
    cmp #$00FF
    beq @miss
    tax                         ; in video memory: stamped with this frame's stamp (ObjStampId)
    sep #$20
.a8
    lda f:OV_STAMP
    sta f:OD_STAMP,x
    rep #$20
.a16
    plx
@c1n:
    txa
    clc
    adc #8
    tax
    bra @c1
@miss:
    sta OS_TMP2
    plx
    bra @c1n
@c1done:
    lda OS_TMP2
    beq @c2done                 ; every cell in video memory: nothing to place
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
    lda f:OV_FULL             ; a scan of this frame found every slot stamped: stamps are only ever set within a frame, so none is free now either
    and #$00FF
    bne @fail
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
    sep #$20
.a8
    lda #1
    sta f:OV_FULL             ; the whole ring is this frame's: later calls this frame fail at once
    rep #$20
.a16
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
    OBJ_AGEN_BUMP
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
; HOW: first the memo scan (ObjAheadList, mode 1): when every near object still shows the frame and set whose two frames' cells were all found resident under the
; residency generation now in force (OV_AKEY, OV_AKG = OV_AGEN), a walk would only stamp cells already in video memory: nothing is walked, and OV_ASTATE says the
; stamps are owed (ObjAheadStamp pays them before any later allocation of the frame). Otherwise the full walk (mode 0), which keeps each object's memo.
ObjAhead:
.a16
.i16
    lda #0
    sta f:OV_ASTATE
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
    lda #0
    sta OS_AHITS
    jsr ObjAheadList
    bcs @full                   ; an object changed: the full walk
    lda OS_AHITS
    beq @done
    lda #1
    sta f:OV_ASTATE             ; near objects unchanged: their stamps are owed
    bra @done
@full:
    lda #0
    sta OS_AHEAD
    jsr ObjAheadList
@done:
    lda #0
    sta OS_AHEAD
    rts

; WHAT IT DOES: Pays the stamps a memo scan left owed (OV_ASTATE): the walk of every near object's two frames, stamping the cells in video memory and loading none
; (mode 2), as the full walk would have stamped them. Called before an allocation later in the frame (Obj2AheadCell). T_P0 kept.
; Entry: 16-bit M and X. Exit: A, X, Y changed.
ObjAheadStamp:
.a16
.i16
    lda #0
    sta f:OV_ASTATE
    lda <T_P0
    pha
    lda <T_P0+2
    pha
    lda #2
    sta OS_AHEAD
    jsr ObjAheadList
    lda #0
    sta OS_AHEAD
    pla
    sta <T_P0+2
    pla
    sta <T_P0
    rts

; WHAT IT DOES: The load-ahead's object walk in mode OS_AHEAD (0 full, 1 memo scan, 2 stamp only): the list's objects in order (as the sprite pass), each one's sprite
; set marked alive (OV_ALIVE), and each near one (within 128 pixels, a set in use):
;   mode 1: its key (frame | set << 8) and OV_AGEN against its memo: equal counts a hit (OS_AHITS); different, its probe walk (mode 3: cells in video memory
;           stamped, none placed): every cell found keeps its memo and the scan goes on, one missing ends the walk with C set (no allocation has been made);
;   mode 0: its frame and the next named (ObjTouch: stamped, or given a ring slot), then the memo kept when every cell was found or placed and the generation did
;           not move during its walk (OV_AKEY = the key, OV_AKG = the generation), else cleared;
;   mode 2: its two frames named, stamping only.
; Entry: 16-bit M and X. Exit: C clear the walk finished, C set (mode 1) an object differs from its memo; A, X, Y changed.
ObjAheadList:
.a16
.i16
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
    LBCS @next
    lda OBJ_Y,y
    clc
    adc #128
    cmp #480
    LBCS @next
    ; the set
    lda OBJ_SPRITE_SET,x
    and #$00FF
    cmp #9
    LBCS @next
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
    LBEQ @next
    ldx <T_SLOT
    lda OBJ_SPRITE_SET,x        ; the memo key: frame | set << 8
    xba
    and #$FF00
    sta OS_AKEYT
    lda OBJ_FRAME,x
    and #$00FF
    sta OS_TMP0
    ora OS_AKEYT
    sta OS_AKEYT
    lda OS_AHEAD
    cmp #1
    bne @walk
    txa                         ; mode 1: the memo
    asl a
    tax
    lda f:OV_AKEY,x
    cmp OS_AKEYT
    bne @differs
    lda f:OV_AKG,x
    cmp f:OV_AGEN
    bne @differs
    lda OS_AHITS
    inc a
    sta OS_AHITS
    bra @next
@differs:
    lda #3                      ; the object differs from its memo: its probe walk (stamps; a cell not in video memory ends the scan)
    sta OS_AHEAD
@walk:
    lda f:OV_AGEN
    sta OS_AG0
    lda #0
    sta OS_AFAIL
    lda OS_TMP0
    jsr ObjAheadFrame
    lda OS_TMP0
    inc a
    jsr ObjAheadFrame
    lda OS_AHEAD
    cmp #3
    bne @nprobe
    lda #1                      ; back to the scan
    sta OS_AHEAD
    lda OS_AFAIL
    beq @keep                   ; every cell found: the memo is kept, the scan goes on
    sec                         ; a cell to load: the full walk
    rts
@nprobe:
    cmp #2
    beq @next                   ; mode 2: no memo
@keep:
    lda <T_SLOT
    asl a
    tax
    lda OS_AFAIL
    bne @void
    lda f:OV_AGEN
    cmp OS_AG0
    bne @void
    lda OS_AKEYT
    sta f:OV_AKEY,x
    lda OS_AG0
    sta f:OV_AKG,x
    bra @next
@void:
    lda #0
    sta f:OV_AKEY,x
@next:
    lda OS_Y0
    inc a
    sta OS_Y0
    cmp #88
    LBCC @obj
    clc
    rts

; Names the cells of frame A of the set at T_P0 (in the walk's mode, OS_AHEAD). Preserves OS_TMP0.
ObjAheadFrame:
.a16
.i16
    pha
    lda OS_TMP0
    pha
    lda $03,s
    jsr ObjFrameSetup
    bcs @out
    jsr ObjAheadParts
@out:
    pla
    sta OS_TMP0
    pla
    rts

; WHAT IT DOES: The load-ahead pass's part walk: each part of the frame at T_P1 (T_PCNT parts of 7 bytes from T_PO), every cell it names made resident
; (ObjTouch) in the order the draw's part loop names them: a part of COLS x ROWS cells (flags bit 0: two columns; bits 4-5: ObjRowsTab) names pattern cells
; P + cy * 2 + cx (mod $200), cy outer. No position, palette or flip work: those do not change which cells a part names.
ObjAheadParts:
.a16
.i16
@part:
    ldy <T_PO
    lda [T_P1],y                ; flags | dy << 8
    and #$00FF
    sta <T_F
    tya
    clc
    adc #5
    tay
    lda [T_P1],y                ; cell low | cell high << 8: the first pattern cell
    and #$01FF
    sta OS_CX
    lda <T_F
    and #$0031
    bne @multi
    lda OS_CX                   ; one cell
    asl a
    tax
    lda f:OD_DIR,x
    beq @np
    jsr ObjTouch
    bra @np
@multi:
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
    sta OS_CY
@ar:
    lda OS_CX
    and #$01FF
    asl a
    tax
    lda f:OD_DIR,x
    beq @a1
    jsr ObjTouch
@a1:
    lda OS_COLS
    cmp #2
    bne @a2
    lda OS_CX
    inc a
    and #$01FF
    asl a
    tax
    lda f:OD_DIR,x
    beq @a2
    jsr ObjTouch
@a2:
    lda OS_CX
    clc
    adc #2
    sta OS_CX
    dec OS_CY
    bne @ar
@np:
    lda <T_PO
    clc
    adc #7
    sta <T_PO
    dec <T_PCNT
    beq @end
    jmp @part
@end:
    rts

; WHAT IT DOES: Makes the id in A resident for the load-ahead pass: stamped when in VRAM, else given a ring slot (when a free one and queue room exist; not in mode 2;
; none found counts in OS_AFAIL).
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
    lda OS_AHEAD
    cmp #2
    beq @pin                    ; stamp only: nothing is loaded
    bcc @place                  ; 0 the full walk (1, the scan, names no cells)
    lda OS_AFAIL                ; 3 the probe: a cell not in video memory is counted, not placed
    inc a
    sta OS_AFAIL
    rts
@place:
    txa                         ; X still the id
    jsr ObjCellAlloc
    bcc @pin
    lda OS_AFAIL                ; no slot: the object's memo is not kept
    inc a
    sta OS_AFAIL
    rts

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
    ldy #3
    lda [T_P1],y                ; its colour mask, kept by slot for the palette pass (OD_SMASK)
    pha
    lda OS_TMP0
    asl a
    tax
    pla
    sta f:OD_SMASK,x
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
    OBJ_AGEN_BUMP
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
; HOW: X = the entry's byte offset (kept in T_SLOT), Y = the OAM entry's byte offset; EngOam is written through [T_P1],y (words 0-1) and [T_FACE],y
; (words 2-3, T_FACE = EngOam + 2). ObjBO_Tile gives a ring slot's tile and table bit; the high table's bits for four entries gather in T_PY (from
; ObjBO_Hi by the entry's place in its byte and X bit 8) and go out once the byte is full or the list ends.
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
    lda #^EngOam
    sta <T_P1+2
    sta <T_FACE+2
    lda f:OV_PININ+2
    sta <T_P0+2
    rep #$20
.a16
    lda #0                      ; the high table cleared
.repeat 16, K
    sta f:EngOam+512+2*K
.endrepeat
    sta <T_PY
    lda f:OV_PININ
    sta <T_P0
    lda #.loword(EngOam)
    sta <T_P1
    lda #.loword(EngOam+2)
    sta <T_FACE
    lda f:OV_NDRAW
    asl a
    asl a
    asl a
    sta <T_PCNT
    ldx #0
    ldy #0
ObjBO_e:
    cpx <T_PCNT
    bcc ObjBO_go
    jmp ObjBO_fin
ObjBO_go:
    stx <T_SLOT
    lda f:OD_DRAW+DE_ID,x
    beq ObjBO_nx
    cmp f:OV_NPIN
    beq ObjBO_pin
    bcc ObjBO_pin
    tax                         ; a ring cell: its slot
    lda f:OD_SLOT,x
    and #$00FF
    cmp #$00FF
    beq ObjBO_nx0
    asl a
    tax
    lda f:ObjBO_Tile,x
    bra ObjBO_t
ObjBO_nx0:
    ldx <T_SLOT
ObjBO_nx:
    txa
    clc
    adc #8
    tax
    bra ObjBO_e
ObjBO_pin:
    dec a                       ; a pinned cell: its slot in the pinned table, byte (id - 1) * 4 + the table
    asl a
    asl a
    sta <T_PX
    lda f:OV_PAIRH
    and #$00FF
    clc
    adc <T_PX
    phy
    tay
    lda [T_P0],y
    ply
    and #$00FF
    cmp #$00FF
    beq ObjBO_nx0
    and #$003F
    asl a
    tax
    lda f:ObjBO_Tile,x
    ora #$0100                  ; table 1
ObjBO_t:
    sta <T_PX                   ; tile | table bit << 8
    ldx <T_SLOT
    lda f:OD_DRAW+DE_FL,x       ; the original palette (high byte) -> its OBJ palette ($FF: 0)
    xba
    and #$000F
    tax
    lda f:ObjPalSlot,x
    and #$00FF
    cmp #$00FF
    bne ObjBO_p
    lda #0
ObjBO_p:
    asl a
    xba
    ora <T_PX
    sta <T_PX
    ldx <T_SLOT
    lda f:OD_DRAW+DE_FL,x       ; flips and priority (bits 7-4)
    and #$00F0
    xba
    ora <T_PX
    sta [T_FACE],y              ; tile, attribute
    lda f:OD_DRAW+DE_OY,x
    xba
    and #$FF00
    sta <T_PX
    lda f:OD_DRAW+DE_OX,x
    and #$00FF
    ora <T_PX
    sta [T_P1],y                ; X, Y
    lda f:OD_DRAW+DE_OX,x       ; the high bits: size (16 x 16) and X bit 8, at the entry's place in its byte
    xba
    and #$0001
    asl a
    sta <T_PX
    tya
    and #$000C
    ora <T_PX
    tax
    lda f:ObjBO_Hi,x
    ora <T_PY
    sta <T_PY
    tya
    and #$000C
    cmp #$000C
    bne ObjBO_nf
    tya                         ; the byte's fourth entry: the byte out
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
.a8
    lda <T_PY
    sta f:EngOam+512,x
    rep #$20
.a16
    stz <T_PY
ObjBO_nf:
    iny
    iny
    iny
    iny
    cpy #512
    bcs ObjBO_fin
    jmp ObjBO_nx0
ObjBO_fin:
    tya                         ; a byte part filled: out
    and #$000C
    beq ObjBO_hf
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
.a8
    lda <T_PY
    sta f:EngOam+512,x
    rep #$20
.a16
ObjBO_hf:
    tya                         ; hide what the frame before showed beyond this one's entries
    lsr a
    lsr a
    sta <T_PX
    lda f:OV_OAMPREV
    asl a
    asl a
    sta <T_PCNT
    tyx
    sep #$20
.a8
    lda #$E0
ObjBO_h:
    cpx <T_PCNT
    bcs ObjBO_hd
    sta f:EngOam+1,x
    inx
    inx
    inx
    inx
    bra ObjBO_h
ObjBO_hd:
    rep #$20
.a16
    lda <T_PX
    sta f:OV_OAMPREV
    rts

; by ring slot s (0-127): its tile ((k & $38) << 2 | (k & 7) << 1, k = s & $3F) and, in the high byte, its OBJ table (bit 6 of s)
ObjBO_Tile:
.repeat 128, RS
    .word (((RS & $38) << 2) | ((RS & 7) << 1)) | (((RS >> 6) & 1) << 8)
.endrepeat
; by (place in the high byte) * 4 + (X bit 8) * 2: the size bit and X bit 8 at that place
ObjBO_Hi:
.repeat 4, HQ
    .word 2 << (2*HQ), 3 << (2*HQ)
.endrepeat

.include "obj2_ahead.inc"
