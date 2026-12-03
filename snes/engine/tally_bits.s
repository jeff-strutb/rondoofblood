; tally_bits: the stage's cleared-bit rows and Richter's death sweep (snes/engine/tally_NOTES.txt).
; The original's ClearStageBitRows masks four video words $10 apart (the four planes of one pixel row of a PC Engine sprite pattern cell) with the stage's cleared-bit masks
; (StageClearBitLo/Hi). Nothing in the game points it at the stage-select picture: the stage overlay's vector at $8009 (StageVecClearBitRows) is called only by Richter's
; and Maria's death, which walks it over the player's own pattern cells ($6080 + $40 k: sprite cells $182 ...), a bit a pixel row at a time: his body dissolves. These are the
; obj2_dyn.s dynamic cells' word routines (ObjVramReadWord / ObjVramWriteWord at the original's own address), the masks the disc's tables.
; (bg_map_core.s's ClearStageBitRows* act on the background map; an address from $1000 up is outside it, so they are not the vector's code.)
; SA-1 code, snes/game/CONVENTIONS.md section 3.

.p816
.include "state.inc"
.ifndef ENG
.include "engine.inc"           ; MODE3
.endif

.export StageVecClearBitRows, ClearBitRowsFour3CD, StageClearBitRows152D, StageClearBitRows3CD, TallyBitRowsStep

.segment "CODE"
.a8
.i8

.include "tally_bits_data.inc"

; @original StageClearBitRows152D 152E:678 (StageClearBitRows3CD 03CF:09D; ClearStageBitRows 024F:2DF and its copies are the same step)
; WHAT IT DOES: Clears one bit in four video words $10 apart for the map entry zTemp0F names: its low nibble picks the bit (the masks TallyBitLo/Hi), its high nibble plus
; zTemp08 the first word's low byte (zTemp09 the high byte); zTemp0F moves on to the next stage's entry ($23 on).
; Entry: zTemp08-09 the base, zTemp0F the entry. Exit: A zTemp0F's new value, C and V from that add; X and Y kept (the 024F copy leaves Y the stage index: nobody reads it).
StageClearBitRows152D:
StageClearBitRows3CD:
    phy
    jsr TallyBitRowsStep
    ply
    rts

; WHAT IT DOES: StageClearBitRows with Y left as the stage index (ClearStageBitRows's exit). Entry: as StageClearBitRows152D. Exit: A the new zTemp0F, Y the stage index; X kept.
TallyBitRowsStep:
.a8
.i8
    phx
    lda <zBiosCl
    pha
    lda <zBiosCh
    pha
    lda <zTemp0F
    and #$0F
    tay
    lda <zTemp0F
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc <zTemp08
    sta <zTemp0A
    lda <zTemp09
    sta <zTemp0B
    lda #$04
    sta <zTemp0E
@w:
    lda <zTemp0A
    sta <zBiosCl
    lda <zTemp0B
    sta <zBiosCh
    CALL ObjVramReadWord                        ; A the word's low byte, X its high byte
    and TallyBitLo,y
    pha
    txa
    and TallyBitHi,y
    tax
    pla
    CALL ObjVramWriteWord
    lda <zTemp0A
    clc
    adc #$10
    sta <zTemp0A
    dec <zTemp0E
    bne @w
    pla
    sta <zBiosCh
    pla
    sta <zBiosCl
    plx
    lda <zTemp0F
    clc
    adc #$23
    sta <zTemp0F
    rts

; @original StageVecClearBitRows 6B:8009 (the stage overlay's vector: ClearStageBitRowsFour 024F:2D9; ClearBitRowsFour3CD 03CF is the same four steps)
; WHAT IT DOES: The step four times, for four stages' entries: the death's sweep of one point row: the four planes of four pixel rows of the player's pattern cells lose
; the stage's bits.
; Entry: zTemp08-09 the point, zTemp0F the entry. Exit: A the new zTemp0F, Y the stage index; X kept.
; MODE3 (format_sprites.md, snes/native/sprites.s SprDeathRows4): the four steps on the player's cell natively: the cell is the death's point j = 6 - X (the callers'
; count of points left, which this routine keeps), the slot the build's SprDeathSlot[j]; no PC Engine address is decoded. Same exit.
StageVecClearBitRows:
ClearBitRowsFour3CD:
.if MODE3
    JUMP SprDeathRows4
.endif
    jsr TallyBitRowsStep
    jsr TallyBitRowsStep
    jsr TallyBitRowsStep
    jmp TallyBitRowsStep
