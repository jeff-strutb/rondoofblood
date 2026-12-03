; asm/rondo/system/stage_mask.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export MaskStageRowCopy, MaskStageRow


.import StageMaskOffsets

.segment "CODE"
.a8
.i8

; @original MaskStageRowCopy 6B:9113
; WHAT IT DOES: Masks one row of the stage's mask buffer from the cells two on: each of the
; row's eight cells takes the cell two bytes after it, ANDed with the mask in zTemp00.
; HOW: The row's base offset is added to each of the eight offsets of StageMaskOffsets, from
; the last to the first. X and Y go on the stack and come back.
; Entry: X the row's base offset, zTemp00 the mask, Y kept for the caller. Exit: A the last
; cell written, N and Z from X, C and V from the last offset add. X and Y kept.
MaskStageRowCopy:
.a8
.i8
    stx <zTemp08
    phx
    phy
    ldx #$07
@at0:
    lda StageMaskOffsets,x
    clc
    adc <zTemp08
    tay
    lda StageMaskBuffer+2,y
    and <zTemp00
    sta StageMaskBuffer,y
    dex
    bpl @at0
    ply
    plx
    rts

; @original MaskStageRow 6B:912E
; WHAT IT DOES: Masks one row of the stage's mask buffer in place: each of the row's eight
; cells is ANDed with the mask in zTemp00.
; HOW: As MaskStageRowCopy, from the cell itself.
; Entry: X the row's base offset, zTemp00 the mask, Y kept for the caller. Exit: as
; MaskStageRowCopy.
MaskStageRow:
.a8
.i8
    stx <zTemp08
    phx
    phy
    ldx #$07
@at0:
    lda StageMaskOffsets,x
    clc
    adc <zTemp08
    tay
    lda StageMaskBuffer,y
    and <zTemp00
    sta StageMaskBuffer,y
    dex
    bpl @at0
    ply
    plx
    rts
