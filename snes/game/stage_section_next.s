; asm/rondo/system/stage_section_next.s converted for the SA-1: the section step of two stage overlays (07CD, stage 04; 092D,
; stage 05), each reading its own order table, which the build copies from the disc. Conventions: snes/game/CONVENTIONS.md;
; snes/game/player_input.s's head.

.p816
.include "state.inc"

.export StageSectionNext07CD, StageSectionNext092D

.segment "CODE"
.a8
.i8

; @disc load stage 4
; @disc bytes StageSectionNext07CDOrder 6B:9CD6 4
; @original StageSectionNext07CD 6B:866A
; WHAT IT DOES: Moves the stage on to its next section (stage 04): zField82 counted on and zField83
; set from this overlay's section order ($9CD6) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext07CD:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext07CDOrder,y
    sta <zField83
    rts

; @disc load stage 5
; @disc bytes StageSectionNext092DOrder 6B:9CD1 8
; @original StageSectionNext092D 6B:866A
; WHAT IT DOES: Moves the stage on to its next section (stage 05): zField82 counted on and zField83
; set from this overlay's section order ($9CD1) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext092D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext092DOrder,y
    sta <zField83
    rts
