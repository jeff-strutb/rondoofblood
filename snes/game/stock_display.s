; asm/rondo/system/stock_display.s converted for the SA-1: the extra life and the stock shown on the stage's tile rows.
; Conventions: snes/game/player_input.s head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export GiveExtraLife, BlendStockRows

.segment "CODE"
.a8
.i8

; @original GiveExtraLife 70:A6EC
; WHAT IT DOES: Plays sound $52, adds one to the player's stock (zStock, decimal, at most 99) and shows it (the stock blend, by a
; tail jump: BlendStockRows or the other stage group's BlendStageStockRows, whichever is loaded).
; HOW: SoundCommand, a decimal add (SED / CLD around the add only); the carry out of 99 sets 99; a jump to BlendStockRows, which is in this file.
; Entry: X kept, Y the sound driver's. Exit: as BlendStockRows.
GiveExtraLife:
.a8
.i8
    lda #$52
    CALL VecSoundCommand
    sed
    lda <zStock
    clc
    adc #$01
    sta <zStock
    cld
    bcc GiveExtraLife_at0
    lda #$99
    sta <zStock
GiveExtraLife_at0:
    jmp BlendStockRows

; @original BlendStockRows 6B:9151
; WHAT IT DOES: Maps the stage's banks and puts the player's stock on the stage's tile rows: with the blend off ($366F clear) it clears the blend step $366E, notes the stock in StageShownStock and
; blends the first row pair with the stock as the byte; with the blend on, it only asks for the pause bit (zPaused bit 1) and the value $C0 in StageSequenceDelay when the sub-mode is 1 and the noted stock differs;
; then puts the banks back.
; HOW: SaveAndMapStageBanksLong, BlendStageRowPair, a tail jump into RestoreStageBanksLong (the bank mapping is hardware: left as calls). The original's SMB1 is a TSB: A is loaded again at once.
; Entry: X kept, Y the second row of the blend. Exit: A the bank restored, N and Z from it; C and V as the last blend or the bank add left them.
BlendStockRows:
.a8
.i8
    CALL SaveAndMapStageBanksLong
    lda StageBlendOn+1
    beq BlendStockRows_at0
    lda StageShownStock
    cmp <zStock
    beq BlendStockRows_at1
    lda <zGameSubMode
    cmp #$01
    bne BlendStockRows_at1
    lda #$02
    tsb <zPaused
    lda #$C0
    sta StageSequenceDelay
    JUMP RestoreStageBanksLong
BlendStockRows_at0:
    phx
    stz StageBlendOn
    lda <zStock
    sta StageShownStock
    ldx #$00
    CALL BlendStageRowPair
    plx
BlendStockRows_at1:
    JUMP RestoreStageBanksLong
