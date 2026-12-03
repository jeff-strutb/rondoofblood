; The producers' calls into the blank's queues (ENGINE.md section 3): VqAdd, PalDirty, BulkSubmit. SA-1 code, game conventions (CONVENTIONS.md
; section 3); every access to the engine's BW-RAM is long. Kernel scratch: EngTmp.

.p816
.include "engine.inc"

.export VqAdd, VqAddCell, PalDirty, BulkSubmit, MsuFetch

.segment "CODE"
.a8
.i8

; WHAT IT DOES: Puts one record (EngVqArg: VMADD word, source address word, source bank byte, length word) in a VRAM queue, charging the blank's budget:
; 59 + length + length / 32 units, and for queue 2 also the OBJ cell share. Refuses (C set, nothing queued) a zero length, a full queue, or too little budget:
; the producer keeps the work for the next blank.
; HOW: the record's place is the queue's base ((queue + 1) * $800 in bank $41) plus its end offset (EngVqEnd), the $FFFF terminator is written after it.
; Entry: X queue (VQ_BG, VQ_COL, VQ_OBJ, VQ_BULK), EngVqArg filled. Exit: C clear queued, C set refused; A, X, Y changed; M = X = 1.
VqAdd:
.a8
.i8
    rep #$30
.a16
.i16
    txa
    and #$00FF
    cmp #$0004
    bcc @ok1
    brl @refuse
@ok1:
    sta f:EngTmp+4              ; the queue
    lda f:EngVqArg+5
    bne @ok2
    brl @refuse
@ok2:
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc f:EngVqArg+5
    adc #59
    sta f:EngTmp                ; the cost
    lda f:EngBudget
    cmp f:EngTmp
    bcs @ok3
    brl @refuse
@ok3:
    lda f:EngTmp+4
    cmp #VQ_OBJ
    bne @notobj
    lda f:EngBudgetObj
    cmp f:EngTmp
    bcs @ok4
    brl @refuse
@ok4:
@notobj:
    lda f:EngTmp+4
    asl a
    tax
    lda f:EngVqEnd,x
    cmp #VQ_SIZE - 9
    bcc @ok5
    brl @refuse
@ok5:
    sta f:EngTmp+2              ; the end offset
    lda f:EngTmp+4
    inc a
    asl a
    asl a
    asl a
    xba
    and #$FF00                  ; the base
    clc
    adc f:EngTmp+2
    tax
    lda f:EngVqArg
    sta f:ENG,x
    lda f:EngVqArg+2
    sta f:ENG+2,x
    lda f:EngVqArg+4
    sta f:ENG+4,x
    lda f:EngVqArg+5            ; the last two bytes again: bytes 5 and 6
    sta f:ENG+5,x
    lda #$FFFF
    sta f:ENG+7,x
    lda f:EngTmp+4
    asl a
    tax
    lda f:EngTmp+2
    clc
    adc #VQ_RECORD
    sta f:EngVqEnd,x
    lda f:EngBudget
    sec
    sbc f:EngTmp
    sta f:EngBudget
    lda f:EngTmp+4
    cmp #VQ_OBJ
    bne @done
    lda f:EngBudgetObj
    sec
    sbc f:EngTmp
    sta f:EngBudgetObj
@done:
    sep #$30
.a8
.i8
    clc
    rts
@refuse:
.a16
.i16
    sep #$30
.a8
.i8
    sec
    rts

; WHAT IT DOES: Puts the two records of one 16 x 16 OBJ cell in the OBJ queue at once: the top tiles (VMADD, source, 64 bytes) and the bottom tiles (VMADD + 256 words, source + 64,
; 64 bytes), charging each 125 units of the blank's budget and of the OBJ share as VqAdd does, all or nothing (VqAdd twice could queue the first and refuse the second).
; HOW: the same record layout as VqAdd, written in one pass: the end offset of queue VQ_OBJ is read once, the checks (2 x 125 units in both budgets, room for two records)
; made once.
; Entry: EngVqArg: VMADD word, source word, source bank byte (EngVqArg+5 is not read). Exit: C clear queued, C set refused (nothing queued); A, X, Y changed; M = X = 1.
VqAddCell:
.a8
.i8
    rep #$30
.a16
.i16
    lda f:EngBudget
    cmp #250
    bcc @refuse
    lda f:EngBudgetObj
    cmp #250
    bcc @refuse
    lda f:EngVqEnd + VQ_OBJ * 2
    cmp #VQ_SIZE - 16
    bcs @refuse
    clc
    adc #(VQ_OBJ + 1) * $800
    tax
    lda f:EngVqArg
    sta f:ENG,x
    clc
    adc #256
    sta f:ENG+7,x
    lda f:EngVqArg+2
    sta f:ENG+2,x
    clc
    adc #64
    sta f:ENG+9,x
    lda f:EngVqArg+4
    sta f:ENG+4,x
    sta f:ENG+11,x
    lda #64
    sta f:ENG+5,x
    sta f:ENG+12,x
    lda #$FFFF
    sta f:ENG+14,x
    lda f:EngVqEnd + VQ_OBJ * 2
    clc
    adc #2 * VQ_RECORD
    sta f:EngVqEnd + VQ_OBJ * 2
    lda f:EngBudget
    sec
    sbc #250
    sta f:EngBudget
    lda f:EngBudgetObj
    sec
    sbc #250
    sta f:EngBudgetObj
    sep #$30
.a8
.i8
    clc
    rts
@refuse:
.a16
.i16
    sep #$30
.a8
.i8
    sec
    rts

; WHAT IT DOES: Marks one CGRAM palette (16 colours of EngCgram) to be sent in the next blank, charging ENG_UNITS_PAL once. Refused (C set, not marked)
; with too little budget.
; Entry: A palette 0-15 (0-7 the BG palettes, 8-15 the OBJ palettes). Exit: C clear marked (or already marked), C set refused; A, X, Y changed; M = X = 1.
PalDirty:
.a8
.i8
    rep #$30
.a16
.i16
    and #$000F
    tax
    lda #$0001
@shift:
    cpx #$0000
    beq @made
    asl a
    dex
    bra @shift
@made:
    sta f:EngTmp
    and f:EngCgDirty
    bne @done                   ; already marked: paid already
    lda f:EngBudget
    cmp #ENG_UNITS_PAL
    bcc @refuse
    sec
    sbc #ENG_UNITS_PAL
    sta f:EngBudget
    lda f:EngCgDirty
    ora f:EngTmp
    sta f:EngCgDirty
@done:
    sep #$30
.a8
.i8
    clc
    rts
@refuse:
.a16
.i16
    sep #$30
.a8
.i8
    sec
    rts

; WHAT IT DOES: Hands the S-CPU the records in EngBulk (put there with VqAdd, queue VQ_BULK) to load into VRAM with the screen forced off, and waits
; until it has (a stage's or scene's load; no blank budget applies). The screen must already be off (WaitVblankDisplayOff), else the S-CPU waits.
; Entry: none. Exit: A changed.
BulkSubmit:
.a8
.i8
    lda #$01
    sta f:EngWait
    sta f:EngBulkBusy
@wait:
    lda f:EngBulkBusy
    bne @wait
    lda #$00
    sta f:EngWait
    rts

; WHAT IT DOES: Has the S-CPU copy bytes of the MSU-1 data file (bank images, ENGINE.md section 6) into BW-RAM, and waits until it has: the way a loader takes
; load-time data that is not in ROM. The request is EngMsuArg: virtual bank byte (64 KB), source address word, destination word, destination bank ($40-$43),
; length word (0 = 64 KB). With the screen forced off (the S-CPU's main loop runs it; no blank budget is spent). VRAM destinations go as BULK records instead
; (VqAdd, VQ_BULK, VMADD bit 15 set: kernel_scpu_main.s).
; Entry: EngMsuArg filled (long writes). Exit: A changed.
MsuFetch:
.a8
.i8
    lda #$01
    sta f:EngWait
    sta f:EngMsuBusy
@wait:
    lda f:EngMsuBusy
    bne @wait
    lda #$00
    sta f:EngWait
    rts
