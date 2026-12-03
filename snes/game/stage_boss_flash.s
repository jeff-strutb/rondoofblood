; The boss gauge's flash: asm/rondo/object/stage_boss_flash.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The VRAM cell masking (SetVramAddresses, AndVramData) is the video chip's and stays a CALL (hw/stage_boss_flash.txt).

.p816
.include "state.inc"
.include "huc.inc"

.export BossGaugeFlash, BossFlashMaskCell

; @disc load stage 0
; @disc bytes BossFlashAddresses 6B:8D0D 16
; @disc bytes BossFlashMasks 6B:8D1D 8

.segment "CODE"
.a8
.i8

; @original BossGaugeFlash 6B:8D25
; WHAT IT DOES: A frame of the boss gauge's flash: masks four cells, counts the flash's step, makes the object in
; slot 85 fall faster and move, and at the bottom hides it and clears bit 2 of zField8E.
; HOW: The cell's address from BossFlashAddresses by zTemp01 (from the wave count's bit 0, two at a time below 8);
; OBJ_VY of slot 85 plus $0C as one 16-bit add; ApplyVelocity.
; Entry: nothing. Exit: A the object's Y high, N and Z from it (RMB sets none); X 85.
BossGaugeFlash:
.a8
.i8
    lda <zWaveCounter
    and #$01
    sta <zTemp01
BossGaugeFlash_at0:
    ldx <zTemp01
    lda f:SprFlashSlot,x            ; the cell's sprite slot for flash entry zTemp01 (snes/native/sprites.s tables)
    jsr BossFlashMaskCell
    inc <zTemp01
    inc <zTemp01
    lda <zTemp01
    cmp #$08
    bcc BossGaugeFlash_at0
    inc BossFlashStep
    rep #$20
.a16
    lda OBJ_VY+170
    clc
    adc #$000C
    sta OBJ_VY+170
    sep #$20
.a8
    ldx #$55
    CALL VecApplyVelocity
    lda OBJ_Y+171
    beq @done
    stz OBJ_FRAME+85
    RMB_KEEP 2, <zField8E
@done:
    rts

; @original BossFlashMaskCell 6B:8D64
; WHAT IT DOES: Masks one cell (its sprite slot) of $40 words with random bits and a pattern by the flash's step.
; HOW: A the slot, kept on the stack; for each word 0-63 in the original's order, BossFlashMasks by the step's low three bits OR a
; random byte OR zRandom2 OR zRandom1 is the mask (both bytes of the word, as the original's AndVramData with X = Y = the mask),
; put in zTemp00 and applied by SprAndWord (snes/native/sprites.s).
; Entry: A the slot. Exit: X $40, Z set; A, Y, C and V as the last SprAndWord left them.
BossFlashMaskCell:
.a8
.i8
    pha
    ldx #$00
BossFlashMaskCell_at0:
    lda BossFlashStep
    and #$07
    tay
    CALL VecNextRandom
    ora <zRandom2
    ora <zRandom1
    ora BossFlashMasks,y
    sta <zTemp00
    lda $01,s
    CALL SprAndWord
    inx
    cpx #$40
    bne BossFlashMaskCell_at0
    pla
    rts
