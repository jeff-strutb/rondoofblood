; asm/rondo/system/stage_flow_b.s converted for the SA-1: StageSectionNext in 16 stage overlays (the same code as StageSectionNext in
; stage_flow.s; each overlay's section order is its own, read from the disc at build time). Conventions:
; snes/game/player_input.s's head; snes/game/CONVENTIONS.md.

.p816
.include "state.inc"

.export StageSectionNext050D, StageSectionNext0A8D, StageSectionNext0BED, StageSectionNext0D4D
.export StageSectionNext05BD, StageSectionNext071D, StageSectionNext087D, StageSectionNext09DD, StageSectionNext0B3D, StageSectionNext0C9D, StageSectionNext0DFD, StageSectionNext0EAD, StageSectionNext0F5D, StageSectionNext100D, StageSectionNext10BD, StageSectionNext116D, StageSectionNext12CD, StageSectionNext160D, StageSectionNext16BD, StageSectionNext18CD

.segment "CODE"
.a8
.i8

; @original StageSectionNext05BD 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9E77) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext05BD:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext05BDOrder,y
    sta <zField83
    rts

; @original StageSectionNext071D 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9F3B) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext071D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext071DOrder,y
    sta <zField83
    rts

; @original StageSectionNext087D 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9E64) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext087D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext087DOrder,y
    sta <zField83
    rts

; @original StageSectionNext09DD 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9EAB) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext09DD:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext09DDOrder,y
    sta <zField83
    rts

; @original StageSectionNext0B3D 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9E76) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext0B3D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext0B3DOrder,y
    sta <zField83
    rts

; @original StageSectionNext0C9D 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9E79) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext0C9D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext0C9DOrder,y
    sta <zField83
    rts

; @original StageSectionNext0DFD 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9EA7) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext0DFD:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext0DFDOrder,y
    sta <zField83
    rts

; @original StageSectionNext0EAD 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9DF6) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext0EAD:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext0EADOrder,y
    sta <zField83
    rts

; @original StageSectionNext0F5D 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9F1C) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext0F5D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext0F5DOrder,y
    sta <zField83
    rts

; @original StageSectionNext100D 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9C75) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext100D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext100DOrder,y
    sta <zField83
    rts

; @original StageSectionNext10BD 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9F06) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext10BD:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext10BDOrder,y
    sta <zField83
    rts

; @original StageSectionNext116D 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9C77) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext116D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext116DOrder,y
    sta <zField83
    rts

; @original StageSectionNext12CD 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9F35) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext12CD:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext12CDOrder,y
    sta <zField83
    rts

; @original StageSectionNext160D 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9CA5) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext160D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext160DOrder,y
    sta <zField83
    rts

; @original StageSectionNext16BD 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9F42) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext16BD:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext16BDOrder,y
    sta <zField83
    rts

; @original StageSectionNext18CD 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83
; set from this overlay's section order (the disc's table at $9EA3) by it.
; HOW: INC zField82, read again as the index, one table read, one store (StageSectionNext's body).
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext18CD:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext18CDOrder,y
    sta <zField83
    rts

; @original StageSectionNext of programs 050D, 0A8D, 0BED, 0D4D (stages 02, 06, 07, 08) 6B:866A
; WHAT IT DOES: As StageSectionNext05BD, each with its program's own section order (the disc's tables at $9C20, $9CAC, $9CC4, $9CE7: the
; operand of the LDA at $8670 in each program). The decompilation names no copy for these four programs; their bytes are StageSectionNext's.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext050D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext050DOrder,y
    sta <zField83
    rts
StageSectionNext0A8D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext0A8DOrder,y
    sta <zField83
    rts
StageSectionNext0BED:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext0BEDOrder,y
    sta <zField83
    rts
StageSectionNext0D4D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StageSectionNext0D4DOrder,y
    sta <zField83
    rts

; Each overlay's section record by the step through the stage, from the disc.
; @disc load stage 19
; @disc bytes StageSectionNext05BDOrder 6B:9E77 8
; @disc load stage 20
; @disc bytes StageSectionNext071DOrder 6B:9F3B 8
; @disc load stage 21
; @disc bytes StageSectionNext087DOrder 6B:9E64 8
; @disc load stage 22
; @disc bytes StageSectionNext09DDOrder 6B:9EAB 8
; @disc load stage 23
; @disc bytes StageSectionNext0B3DOrder 6B:9E76 8
; @disc load stage 24
; @disc bytes StageSectionNext0C9DOrder 6B:9E79 8
; @disc load stage 25
; @disc bytes StageSectionNext0DFDOrder 6B:9EA7 8
; @disc load stage 9
; @disc bytes StageSectionNext0EADOrder 6B:9DF6 8
; @disc load stage 26
; @disc bytes StageSectionNext0F5DOrder 6B:9F1C 8
; @disc load stage 10
; @disc bytes StageSectionNext100DOrder 6B:9C75 8
; @disc load stage 27
; @disc bytes StageSectionNext10BDOrder 6B:9F06 8
; @disc load stage 11
; @disc bytes StageSectionNext116DOrder 6B:9C77 8
; @disc load stage 12
; @disc bytes StageSectionNext12CDOrder 6B:9F35 8
; @disc load stage 14
; @disc bytes StageSectionNext160DOrder 6B:9CA5 8
; @disc load stage 31
; @disc bytes StageSectionNext16BDOrder 6B:9F42 8
; @disc load stage 16
; @disc bytes StageSectionNext18CDOrder 6B:9EA3 8
; (Each table is copied 8 bytes long, whatever the stage's own count of sections: the original reads its byte at the section index from the
; program's image, so for every index 0-7 the port reads the same byte the original would.)
; @disc load stage 2
; @disc bytes StageSectionNext050DOrder 6B:9C20 8
; @disc load stage 6
; @disc bytes StageSectionNext0A8DOrder 6B:9CAC 8
; @disc load stage 7
; @disc bytes StageSectionNext0BEDOrder 6B:9CC4 8
; @disc load stage 8
; @disc bytes StageSectionNext0D4DOrder 6B:9CE7 8
