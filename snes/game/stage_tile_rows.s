; asm/rondo/system/stage_tile_rows.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export BlendStageRowChanges, BlendStageRowPair
.import BlendStageTileRows

.segment "CODE"
.a8
.i8

; @original BlendStageRowChanges 6B:9236
; WHAT IT DOES: Blends the rows a byte changed: of the two bytes (the old in zBiosAl, the new in
; A), for each nibble that differs, the old nibble's row is blended in at the step X (low
; nibble) or the step after (high nibble).
; HOW: The low nibbles are compared, and BlendStageTileRows called with the old low nibble as
; the second row when they differ; then the same for the high nibbles one step on.
; Entry: A the new byte, zBiosAl the old, X the step. Exit: A the high nibble when nothing
; was blended last, else as BlendStageTileRows; X the step plus one or BlendStageTileRows's; N 0, Z 1,
; C 1; Y 5 once a blend ran, else kept.
BlendStageRowChanges:
.a8
.i8
    phx
    sta zBiosAl+2
    lda zBiosAl
    and #$0F
    sta zBiosAl+1
    lda zBiosAl+2
    and #$0F
    cmp zBiosAl+1
    beq @at0
    ldy zBiosAl+1
    CALL BlendStageTileRows
@at0:
    lda zBiosAl
    lsr a
    lsr a
    lsr a
    lsr a
    sta zBiosAl+1
    lda zBiosAl+2
    lsr a
    lsr a
    lsr a
    lsr a
    plx
    inx
    cmp zBiosAl+1
    beq @at1
    ldy zBiosAl+1
    CALL BlendStageTileRows
@at1:
    rts

; @original BlendStageRowPair 6B:9266
; WHAT IT DOES: Blends the two rows a byte names: its low nibble's row at the step X, its high
; nibble's row at the step after.
; HOW: BlendStageTileRows for the low nibble, called, then the same for the high nibble with
; the step one on, which this routine jumps to with no return of its own. The second row of
; both blends is the one in Y at entry for the first and 5 for the second (BlendStageTileRows
; leaves Y 5).
; Entry: A the byte, X the step, Y the second row of the first blend. Exit: as BlendStageTileRows.
BlendStageRowPair:
.a8
.i8
    phx
    pha
    and #$0F
    CALL BlendStageTileRows
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    plx
    inx
    JUMP BlendStageTileRows
