; obj2_ahead: included at the end of obj_sprites.s (the same file and bank: it calls ObjCellAlloc, ObjSlotOf and the file's other routines with `jsr`).
; The event-driven load-ahead and the send of changed dynamic cells (snes/engine/obj2_NOTES.txt sections 1 and 2). 16-bit M and X throughout.

OA_CAP          = 3                 ; the most cells the event load-ahead takes in a frame (the frame's own needs were served first: 24 queue places in all)

Bits16:                             ; 1 << n
    .word $0001, $0002, $0004, $0008, $0010, $0020, $0040, $0080, $0100, $0200, $0400, $0800, $1000, $2000, $4000, $8000

; WHAT IT DOES: The cells the game's lists wrote while the display was on (ObjLoadList sets a pending bit for each pattern cell a list rewrites; ObjCopyVram the same) are
; brought into video memory before they are drawn: every pending pattern cell whose directory cell is not in video memory and which a sprite set of an object that has a
; frame this frame names (PH_PSETS & OV_ALIVE) gets a ring slot and goes into the load queue, at most OA_CAP a frame, after everything the frame itself needs
; (ObjResolve, ObjAhead). A pending cell nobody can show yet stays pending; one that is in video memory, pinned, blank or rewritten to blank is dropped.
Obj2Ahead:
.a16
.i16
    lda f:OV_MAGIC
    cmp #OBJ_MAGIC
    bne @out
    lda f:OV_ALIVE
    beq @out
    sep #$20
.a8
    lda f:OV_RES
    bne @out8
    lda f:OV_PSETSP+2
    beq @out8
    sta <T_P0+2
    rep #$20
.a16
    lda f:OV_PSETSP
    sta <T_P0
    lda #0
    sta f:OV_D0                 ; the pending word
@w:
    lda f:OV_D0
    asl a
    tax
    lda f:OV_PEND,x
    beq @nextw
    sta f:OV_D1                 ; the bits not yet looked at
    lda #0
    sta f:OV_D2                 ; the bit
@b:
    lda f:OV_D2
    asl a
    tax
    lda f:OV_D1
    and f:Bits16,x
    beq @nextb
    jsr Obj2AheadCell
    bcs @out
@nextb:
    lda f:OV_D2
    inc a
    sta f:OV_D2
    cmp #16
    bcc @b
@nextw:
    lda f:OV_D0
    inc a
    sta f:OV_D0
    cmp #32
    bcc @w
@out:
    rts
.a8
@out8:
    rep #$20
.a16
    rts

; WHAT IT DOES: One pending pattern cell (word OV_D0, bit OV_D2). Exit: C set = stop (no budget for more this frame).
Obj2AheadCell:
.a16
.i16
    lda f:OV_D0
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:OV_D2
    sta f:OV_D3                 ; the pattern cell
    asl a
    tax
    lda f:OD_DIR,x
    sta f:OV_D4                 ; its id
    beq @clear
    cmp f:OV_NPIN
    beq @clear
    bcc @clear
    tay
    jsr ObjSlotOf
    cmp #$00FF
    bne @clear                  ; already in video memory
    lda f:OV_D3
    asl a
    tay
    lda [T_P0],y                ; the sprite sets that name the pattern cell
    and f:OV_ALIVE
    beq @leave                  ; no object that could show it yet
    sep #$20
.a8
    lda f:OV_NAHEAD
    cmp #OA_CAP
    rep #$20
.a16
    bcs @stop
    lda f:OV_ASTATE
    beq @owed
    jsr ObjAheadStamp           ; the load-ahead's owed stamps first, so the allocation passes over the near objects' cells as it would have
@owed:
    lda f:OV_D4
    jsr ObjCellAlloc
    bcs @stop
    sep #$20
.a8
    lda f:OV_NAHEAD
    inc a
    sta f:OV_NAHEAD
    rep #$20
.a16
@clear:
    lda f:OV_D3
    and #$0007
    asl a
    tax
    lda f:Bits16,x
    eor #$FFFF
    sta f:OV_D5
    lda f:OV_D3
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
.a8
    lda f:OV_PEND,x
    and f:OV_D5
    sta f:OV_PEND,x
    rep #$20
.a16
@leave:
    clc
    rts
@stop:
    sec
    rts

; ---- the changed cells that are in video memory are sent again ----
; WHAT IT DOES: For every dirty dynamic cell that has a ring slot, two VQ_OBJ records from BW-RAM to the slot's place (the same place ObjQueueLoads gives a cell of that slot),
; while the blank's budget holds both; the dirty mark goes when both are queued. A cell the budget cannot take keeps its old pixels on screen and is tried next frame.
; Entry: 16-bit M and X (obj_sprites.s ObjPass). Exit: 16-bit M and X; A, X, Y changed.
Obj2Reloads:
.a16
.i16
    lda #0
    sta f:OV_D0
@d:
    lda f:OV_D0
    tax
    lsr a
    bcs @one                    ; an odd cell: its byte alone
    lda f:Obj2DynDirty,x        ; an even cell: its byte and the next one's at once
    bne @one
    txa                         ; neither changed: both passed over
    inc a
    inc a
    sta f:OV_D0
    cmp #OBJDYN_N
    bcc @d
    rts
@one:
    sep #$20
.a8
    lda f:Obj2DynDirty,x
    rep #$20
.a16
    and #$00FF
    LBEQ @next
    lda f:OV_D0
    clc
    adc #OBJDYN_ID0
    tax
    lda f:OD_SLOT,x
    and #$00FF
    cmp #$00FF
    LBEQ @next   ; not in video memory: the load that brings it in takes the new pixels
    sta f:OV_D1                 ; the slot
    lda f:EngBudget
    cmp #250
    LBCC @out
    lda f:EngBudgetObj
    cmp #250
    LBCC @out
    lda f:OV_D0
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
    lda f:OV_D1
    and #$0078
    xba
    lsr a
    lsr a
    sta f:OV_D2
    lda f:OV_D1
    and #$0007
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:OV_D2
    clc
    adc f:OV_BASEW
    sta f:EngVqArg
    lda #64
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    ldx #VQ_OBJ
    CALL VqAdd
    rep #$30
.a16
.i16
    bcs @out
    lda f:EngVqArg+2
    clc
    adc #64
    sta f:EngVqArg+2
    lda f:EngVqArg
    clc
    adc #256
    sta f:EngVqArg
    lda #64
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    ldx #VQ_OBJ
    CALL VqAdd
    rep #$30
.a16
.i16
    bcs @out                    ; the first record is queued, the second is not: both are sent again next frame
    lda f:OV_D0
    tax
    sep #$20
.a8
    lda #0
    sta f:Obj2DynDirty,x
    rep #$20
.a16
@next:
    lda f:OV_D0
    inc a
    sta f:OV_D0
    cmp #OBJDYN_N
    LBCC @d
@out:
    rts

