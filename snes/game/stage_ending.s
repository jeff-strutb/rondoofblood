; A stage's ending: asm/rondo/object/stage_ending.s converted for the SA-1. Conventions: snes/game/player_input.s's
; head. The fade's mask of VRAM rows (MaskVramRowsRandom) writes the PC Engine's video memory and is not converted:
; PENDING.

.p816
.include "state.inc"
.include "huc.inc"

.export StepStageEnding, StepStageEndingFade
.import VecCdPlayAgain, VecApplyVelocityX, VecApplyVelocityY, VecNextRandom, MaskVramRowsRandom
.import StageEndingSpeeds, StageEndingTimers, StageEndingFadeRows

.segment "CODE"
.a8
.i8

; @original StepStageEnding 6B:8FC4
; WHAT IT DOES: One step of a stage's ending: starts the CD track again on the first step unless the stage's mode
; is one of two, drops two objects along tables of speeds and times (a step each when their timers run out; the
; last step of the first sets the done flag in zField8E), and on the sixth step of the second draws a fade of
; random columns.
; HOW: The speeds are 16-bit words (the table byte times 128, one 16-bit shift of the byte as the high half). Two timers count down in slots 84 and 85 (OBJ_WORK_E); the tables StageEndingSpeeds and StageEndingTimers
; give each step's speed and timer; the fade is StepStageEndingFade, called with the pick (OBJ_WORK_F of slot 84).
; The speeds' words are OBJ_VX and OBJ_VY of slots 84 and 85 (the doubled slot, 168 and 170).
; Entry: X and Y as the CD track routine keeps them. Exit: as the last step left it.
StepStageEnding:
.a8
.i8
    lda OBJ_STATE_BEFORE_HIT+84
    bne @timers
    lda zStage
    beq @first
    cmp #$0C
    beq @first
    cmp #$10
    beq @first
    CALL VecCdPlayAgain
@first:
    inc OBJ_STATE_BEFORE_HIT+84
@timers:
    dec OBJ_FLING_WAIT+85
    bne @down
    inc OBJ_DISSOLVE_CLOCK_D+85
    ldy OBJ_DISSOLVE_CLOCK_D+85
    cpy #$07
    bne @next_down
    stz OBJ_FRAME+85
    SMB_KEEP 0, zField8E
    rts
@next_down:
    lda StageEndingSpeeds,y
    rep #$20
    .a16
    and #$00FF
    xba
    lsr a
    sta OBJ_VY+170
    sep #$20
    .a8
    lda StageEndingTimers,y
    sta OBJ_FLING_WAIT+85
@down:
    lda OBJ_DISSOLVE_CLOCK_D+85
    cmp #$06
    bne @move_down
    lda OBJ_FLING_WAIT+85
    cmp #$1F
    bne @pick
    stz OBJ_FRAME+84
@pick:
    sta OBJ_CHILD_ORDER+84
@move_down:
    ldx #$55
    CALL VecApplyVelocityY
    dec OBJ_FLING_WAIT+84
    bne @across
    inc OBJ_DISSOLVE_CLOCK_D+84
    ldy OBJ_DISSOLVE_CLOCK_D+84
    lda StageEndingSpeeds,y
    rep #$20
    .a16
    and #$00FF
    xba
    lsr a
    sta OBJ_VX+168
    sep #$20
    .a8
    lda StageEndingTimers,y
    sta OBJ_FLING_WAIT+84
@across:
    ldx #$54
    CALL VecApplyVelocityX
    lda OBJ_DISSOLVE_CLOCK_D+84
    cmp #$06
    beq @fade
    rts
@fade:
    lda OBJ_CHILD_ORDER+84
    bra StepStageEndingFade

; @original StepStageEndingFade 6B:9066
; WHAT IT DOES: StepStageEnding's fade: masks columns of VRAM rows with random bytes, from the row of the fade
; table the pick names, the address moving on a column each.
; HOW: The pick folded into a row, four bytes of StageEndingFadeRows (address, columns, step); NextRandom and
; MaskVramRowsRandom per column.
; HOW (16-bit): the fade address zTemp10/zTemp11 is one word, loaded and stepped by the column with one 16-bit add; C after
; the add is the word's carry, not the low byte's (nothing reads it: the routine ends the handler).
; Entry: A the pick (OBJ_CHILD_ORDER of slot 84). Exit: as the last column left it.
StepStageEndingFade:
.a8
.i8
    sta SpritesLeft
    cmp #$20
    bcc @row
    and #$1F
    lsr a
    bcc @fold
    clc
    adc #$10
@fold:
    adc #$20
@row:
    pha
    and #$0F
    sta <zTemp10
    lda #$10
    sec
    sbc <zTemp10
    sta SpritesLeft
    pla
    lsr a
    lsr a
    and #$0C
    tax
    rep #$20
    .a16
    lda StageEndingFadeRows,x
    sta <zTemp10
    sep #$20
    .a8
    lda StageEndingFadeRows+2,x
    sta <zTemp12
    lda StageEndingFadeRows+3,x
    sta zProduct0
@column:
    CALL VecNextRandom
    CALL MaskVramRowsRandom
    lda zProduct0
    rep #$20
    .a16
    and #$00FF
    clc
    adc <zTemp10
    sta <zTemp10
    sep #$20
    .a8
    dec <zTemp12
    bne @column
    rts
