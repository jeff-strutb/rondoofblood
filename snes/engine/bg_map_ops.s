; bg_map: what is left of the effects on the PC Engine's tile PATTERNS and of the tally/debug boards after bgfx and obj2 took theirs:
;   bgfx_core.s    the water (CopyEightWordsToVram051B, MergeEightWordsToVram051B), the wave (CopyWaveColumns093A) and Stage 07's rows (BgfxRows0BFF: the body of
;                  CopyEightVramRows0BFF in bg_map_core.s) on the room's own tiles; DrawWaterTiles051B_BankMapping;
;   obj2_dyn.s / obj2_tabs.s   every Erode*, Dissolve*, DissolveStep* and MaskVramWords0AA0: they edit SPRITE patterns (video memory $2600-$5FFF, no map tile of
;                  those stages is there), which the sprite engine's dynamic cells hold;
;   here           BlendStageTileRows (the HUD's digits: hud_ draws them) and the names whose picture is not built (snes/engine/bgfx_NOTES.txt, NOT DONE).
; Each name exists so that the game's calls come back; the original's register and memory results the game reads afterwards are kept.
; Converted code calls these as `CALL Name` (snes/game/CONVENTIONS.md section 3).

.p816
.include "state.inc"
.include "bg_map.inc"
.ifndef ENG
.include "engine.inc"           ; MODE3
.endif

.export BlendStageTileRows
.export TallyHealth152D, TallyHearts152D
.export FillMarkedTileVdc026F, StageMarkCell3CD, StageDigitAddress3CD
.export SelectVdcControl, SelectVramData, SelectVramReadAddress, SelectVramWriteAddress
.export CopyWordsToVdc

.segment "CODE"
.a8
.i8

; @original BlendStageTileRows 6B:8D84
; WHAT IT DOES: One digit of the HUD's numbers: the stage's tile-row step X (the place: stock 0-1, score 1-6, score to add 3-6, hearts 8-9) shows the digit of
; row A (0-15; Y the row it blends from). hud_ draws the digits (HudSetDigit): the roll between the old and the new digit (StageBlendStep 0-5) is shown as the new digit.
; Entry: A the new row, Y the old, X the step (zTemp04). Exit: X the blend step, Y 5, C 1, A changed (the original's).
.if MODE3
; MODE3 (MODE3_NOTES.txt section 5.5): the HUD is the original's sprites, so the rows go where the original writes them: the sprite pattern words of the step,
; read and written back through obj2 (ObjVramReadWord / ObjVramWriteWord), from the address SetStageTileVramAddress puts in the map cursor.
; StageTileRows is the stage bank MapStageBanks puts at $C000 (zRamBaseBank + $11 = $79 with the card's RAM from $68, tools/snes/assets/disc.py BASE); its 80 bytes
; (rows 0-15: the digits 0-9, a dash, then zeros) are the same in every stage's image (checked over all 48 stage and character images).
; @disc bytes StageTileRows 79:C534 80
; Entry: A the new row, Y the old, X the step. Exit: X the blend step, Y 5, C 1 (the original's).
BlendStageTileRows:
.a8
.i8
    stx <zTemp04
    sta <zTemp00
    asl a
    asl a
    clc
    adc <zTemp00
    sta <zTemp00                ; the first row's offset: row * 5
    tya
    sta <zTemp06
    asl a
    asl a
    clc
    adc <zTemp06
    sta <zTemp06                ; the second row's offset
    jsr BlendRowAddress
    lda <zTemp04
    lsr a
    bcs @odd
    ldy #$00
@even:                          ; an even step: the value << 2 into bits 4-7 of the low byte, the two bits out into bits 0-1 of the high
    jsr BlendRowValue
    stz <zTemp03
    asl a
    rol <zTemp03
    asl a
    rol <zTemp03
    sta <zTemp02
    CALL ObjVramReadWord        ; A the low byte, X the high
    and #$0F
    ora <zTemp02
    pha
    txa
    and #$FC
    ora <zTemp03
    tax
    pla
    CALL ObjVramWriteWord
    iny
    cpy #$05
    bne @even
    bra @out
@odd:                           ; an odd step: the value << 2 into bits 4-7 of the high byte ...
    ldy #$00
@odd1:
    jsr BlendRowValue
    asl a
    asl a
    sta <zTemp02
    CALL ObjVramReadWord
    pha
    txa
    and #$0F
    ora <zTemp02
    tax
    pla
    CALL ObjVramWriteWord
    iny
    cpy #$05
    bne @odd1
    inc <zTemp04                ; ... and the two bits out into bits 0-1 of the next step's low byte
    jsr BlendRowAddress
    ldy #$00
@odd2:
    jsr BlendRowValue
    stz <zTemp02
    asl a
    rol <zTemp02
    asl a
    rol <zTemp02
    CALL ObjVramReadWord
    and #$FC
    ora <zTemp02
    CALL ObjVramWriteWord
    iny
    cpy #$05
    bne @odd2
@out:
    ldx StageBlendStep
    ldy #$05
    sec
    rts

; The value of row byte Y (0-4): the first row's, or while a blend runs (StageBlendOn, StageBlendStep not 5) the second row's at StageBlendStep + Y when that is
; under 5, else the first row's at StageBlendStep + Y - 5 (the original's _at4 .. _at3). Entry: Y. Exit: A the value; X changed; Y kept.
BlendRowValue:
.a8
.i8
    ldx StageBlendStep
    cpx #$05
    beq @first
    lda StageBlendOn
    beq @first
    sty <zTemp05
    txa
    clc
    adc <zTemp05
    cmp #$05
    bcs @wrap
    clc
    adc <zTemp06
    tax
    lda StageTileRows,x
    rts
@wrap:
    sbc #$05                    ; (C set: the compare)
    clc
    adc <zTemp00
    tax
    lda StageTileRows,x
    rts
@first:
    tya
    clc
    adc <zTemp00
    tax
    lda StageTileRows,x
    rts

; SetStageTileVramAddress (the original's call) puts the step zTemp04's word in the map cursor; obj2's address is that word. Exit: zBiosCl-Ch; A, X, Y changed.
BlendRowAddress:
.a8
.i8
    CALL SetStageTileVramAddress
    lda f:BGM_VARS+V_WR
    sta <zBiosCl
    lda f:BGM_VARS+V_WR+1
    sta <zBiosCh
    rts
.else
BlendStageTileRows:
.a8
.i8
    CALL HudSetDigit
    ldx StageBlendStep
    ldy #$05
    sec
    rts
.endif

; ---- the dead overlay copies' tally and debug names (tally_NOTES.txt): the glyphs, the board's cells and the death's bit rows are tally_draw.s, tally_banner.s, tally_bits.s ----
TallyHealth152D:
TallyHearts152D:
FillMarkedTileVdc026F:
StageMarkCell3CD:
SelectVdcControl:
SelectVramData:
SelectVramReadAddress:
SelectVramWriteAddress:
    rts

; WHAT IT DOES: Points the video chip at the tally's display place: that is a pattern place, not the map: the map writes that follow are dropped.
; Entry: zTemp04 the place. Exit: nothing read.
StageDigitAddress3CD:
.a8
.i8
    pha
    lda #$FF
    sta f:BGM_VARS+V_WR
    sta f:BGM_VARS+V_WR+1
    pla
    rts

; @original CopyWordsToVdc 6C:827F
; WHAT IT DOES: X blocks of 16 pattern words from the pointer in zTemp12 to the video chip (a loader's copy of tile graphics): the room's tiles are
; loaded by bg_load; here the pointer moves on $20 bytes a block, as the original's does.
; Entry: X the blocks (0 is 256), zTemp12-13 the source. Exit: X 0, Z 1, Y $20.
CopyWordsToVdc:
@b:
    lda <zTemp12
    clc
    adc #$20
    sta <zTemp12
    lda #$00
    adc <zProduct0
    sta <zProduct0
    dex
    bne @b
    ldy #$20
    rts
