; asm/rondo/system/stage_vram_runs.s: ExpandStageVramRuns of each stage overlay converted for the SA-1
; Conventions: snes/game/player_input.s head; snes/game/huc.inc. Each overlay's tables are read from its disc image
; (the @disc lines: scene 5, character 0, then the stage's two scenes).

.p816
.include "state.inc"
.include "huc.inc"

.export ExpandStageVramRuns16BD
.export ExpandStageVramRuns024D, ExpandStageVramRunsB, ExpandStageVramRunsC, ExpandStageVramRunsD, ExpandStageVramRunsE, ExpandStageVramRunsF
.export ExpandStageVramRunsG, ExpandStageVramRunsH, ExpandStageVramRunsI, ExpandStageVramRunsJ, ExpandStageVramRunsK, ExpandStageVramRunsL
.export ExpandStageVramRunsM, ExpandStageVramRunsN, ExpandStageVramRunsO, ExpandStageVramRunsP, ExpandStageVramRunsQ, ExpandStageVramRunsR
.export ExpandStageVramRunsS, ExpandStageVramRunsT, ExpandStageVramRunsU, ExpandStageVramRunsV

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 16 18
; @disc ptrs StageVramRunLists 6B:9BA0 4
; @disc bytes StageVramRunListsData 6B:9BA8 26

; @original ExpandStageVramRuns 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRuns024D:            ; Stage 0's program (024D); ExpandStageVramRuns chooses the loaded program's copy (stage_program_dispatch.s)
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunLists,y
    sta <zTemp00
    lda StageVramRunLists+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRuns_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns_at0
    rts
ExpandStageVramRuns_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns_at1
    bra ExpandStageVramRuns_at2

; @disc load scene 5 0 19 21
; @disc ptrs StageVramRunListsB 6B:9C30 4
; @disc bytes StageVramRunListsBData 6B:9C38 57

; @original ExpandStageVramRunsB 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9C30.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsB:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsB,y
    sta <zTemp00
    lda StageVramRunListsB+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsB_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsB_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsB_at0
    rts
ExpandStageVramRunsB_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsB_at1
    bra ExpandStageVramRunsB_at2

; @disc load scene 5 0 22 24
; @disc ptrs StageVramRunListsC 6B:9E87 4
; @disc bytes StageVramRunListsCData 6B:9E8F 30

; @original ExpandStageVramRunsC 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9E87.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsC:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsC,y
    sta <zTemp00
    lda StageVramRunListsC+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsC_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsC_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsC_at0
    rts
ExpandStageVramRunsC_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsC_at1
    bra ExpandStageVramRunsC_at2

; @disc load scene 5 0 25 27
; @disc ptrs StageVramRunListsD 6B:9F4B 4
; @disc bytes StageVramRunListsDData 6B:9F53 29

; @original ExpandStageVramRunsD 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9F4B.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsD:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsD,y
    sta <zTemp00
    lda StageVramRunListsD+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsD_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsD_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsD_at0
    rts
ExpandStageVramRunsD_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsD_at1
    bra ExpandStageVramRunsD_at2

; @disc load scene 5 0 28 30
; @disc ptrs StageVramRunListsE 6B:9CE2 4
; @disc bytes StageVramRunListsEData 6B:9CEA 63

; @original ExpandStageVramRunsE 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9CE2.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsE:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsE,y
    sta <zTemp00
    lda StageVramRunListsE+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsE_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsE_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsE_at0
    rts
ExpandStageVramRunsE_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsE_at1
    bra ExpandStageVramRunsE_at2

; @disc load scene 5 0 31 33
; @disc ptrs StageVramRunListsF 6B:9E67 1
; @disc bytes StageVramRunListsFData 6B:9E69 7

; @original ExpandStageVramRunsF 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9E67.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsF:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsF,y
    sta <zTemp00
    lda StageVramRunListsF+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsF_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsF_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsF_at0
    rts
ExpandStageVramRunsF_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsF_at1
    bra ExpandStageVramRunsF_at2

; @disc load scene 5 0 34 36
; @disc ptrs StageVramRunListsG 6B:9CDF 3
; @disc bytes StageVramRunListsGData 6B:9CE5 135

; @original ExpandStageVramRunsG 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9CDF.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsG:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsG,y
    sta <zTemp00
    lda StageVramRunListsG+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsG_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsG_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsG_at0
    rts
ExpandStageVramRunsG_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsG_at1
    bra ExpandStageVramRunsG_at2

; @disc load scene 5 0 37 39
; @disc ptrs StageVramRunListsH 6B:9EAE 1
; @disc bytes StageVramRunListsHData 6B:9EB0 6

; @original ExpandStageVramRunsH 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9EAE.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsH:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsH,y
    sta <zTemp00
    lda StageVramRunListsH+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsH_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsH_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsH_at0
    rts
ExpandStageVramRunsH_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsH_at1
    bra ExpandStageVramRunsH_at2

; @disc load scene 5 0 40 42
; @disc ptrs StageVramRunListsI 6B:9CB8 4
; @disc bytes StageVramRunListsIData 6B:9CC0 144

; @original ExpandStageVramRunsI 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9CB8.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsI:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsI,y
    sta <zTemp00
    lda StageVramRunListsI+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsI_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsI_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsI_at0
    rts
ExpandStageVramRunsI_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsI_at1
    bra ExpandStageVramRunsI_at2

; @disc load scene 5 0 43 45
; @disc ptrs StageVramRunListsJ 6B:9E79 1
; @disc bytes StageVramRunListsJData 6B:9E7B 6

; @original ExpandStageVramRunsJ 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9E79.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsJ:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsJ,y
    sta <zTemp00
    lda StageVramRunListsJ+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsJ_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsJ_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsJ_at0
    rts
ExpandStageVramRunsJ_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsJ_at1
    bra ExpandStageVramRunsJ_at2

; @disc load scene 5 0 46 48
; @disc ptrs StageVramRunListsK 6B:9CCD 3
; @disc bytes StageVramRunListsKData 6B:9CD3 50

; @original ExpandStageVramRunsK 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9CCD.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsK:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsK,y
    sta <zTemp00
    lda StageVramRunListsK+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsK_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsK_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsK_at0
    rts
ExpandStageVramRunsK_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsK_at1
    bra ExpandStageVramRunsK_at2

; @disc load scene 5 0 49 51
; @disc ptrs StageVramRunListsL 6B:9E7C 1
; @disc bytes StageVramRunListsLData 6B:9E7E 6

; @original ExpandStageVramRunsL 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9E7C.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsL:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsL,y
    sta <zTemp00
    lda StageVramRunListsL+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsL_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsL_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsL_at0
    rts
ExpandStageVramRunsL_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsL_at1
    bra ExpandStageVramRunsL_at2

; @disc load scene 5 0 52 54
; @disc ptrs StageVramRunListsM 6B:9CF3 4
; @disc bytes StageVramRunListsMData 6B:9CFB 70

; @original ExpandStageVramRunsM 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9CF3.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsM:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsM,y
    sta <zTemp00
    lda StageVramRunListsM+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsM_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsM_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsM_at0
    rts
ExpandStageVramRunsM_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsM_at1
    bra ExpandStageVramRunsM_at2

; @disc load scene 5 0 55 57
; @disc ptrs StageVramRunListsN 6B:9EAA 1
; @disc bytes StageVramRunListsNData 6B:9EAC 7

; @original ExpandStageVramRunsN 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9EAA.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsN:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsN,y
    sta <zTemp00
    lda StageVramRunListsN+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsN_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsN_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsN_at0
    rts
ExpandStageVramRunsN_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsN_at1
    bra ExpandStageVramRunsN_at2

; @disc load scene 5 0 58 60
; @disc ptrs StageVramRunListsO 6B:9E04 4
; @disc bytes StageVramRunListsOData 6B:9E0C 106

; @original ExpandStageVramRunsO 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9E04.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsO:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsO,y
    sta <zTemp00
    lda StageVramRunListsO+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsO_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsO_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsO_at0
    rts
ExpandStageVramRunsO_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsO_at1
    bra ExpandStageVramRunsO_at2

; @disc load scene 5 0 61 63
; @disc ptrs StageVramRunListsP 6B:9F1F 1
; @disc bytes StageVramRunListsPData 6B:9F21 6

; @original ExpandStageVramRunsP 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9F1F.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsP:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsP,y
    sta <zTemp00
    lda StageVramRunListsP+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsP_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsP_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsP_at0
    rts
ExpandStageVramRunsP_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsP_at1
    bra ExpandStageVramRunsP_at2

; @disc load scene 5 0 64 66
; @disc ptrs StageVramRunListsQ 6B:9C7E 3
; @disc bytes StageVramRunListsQData 6B:9C84 54

; @original ExpandStageVramRunsQ 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9C7E.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsQ:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsQ,y
    sta <zTemp00
    lda StageVramRunListsQ+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsQ_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsQ_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsQ_at0
    rts
ExpandStageVramRunsQ_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsQ_at1
    bra ExpandStageVramRunsQ_at2

; @disc load scene 5 0 67 69
; @disc ptrs StageVramRunListsR 6B:9F09 1
; @disc bytes StageVramRunListsRData 6B:9F0B 15

; @original ExpandStageVramRunsR 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9F09.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsR:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsR,y
    sta <zTemp00
    lda StageVramRunListsR+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsR_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsR_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsR_at0
    rts
ExpandStageVramRunsR_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsR_at1
    bra ExpandStageVramRunsR_at2

; @disc load scene 5 0 70 72
; @disc ptrs StageVramRunListsS 6B:9C89 6
; @disc bytes StageVramRunListsSData 6B:9C95 63

; @original ExpandStageVramRunsS 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9C89.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsS:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsS,y
    sta <zTemp00
    lda StageVramRunListsS+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsS_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsS_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsS_at0
    rts
ExpandStageVramRunsS_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsS_at1
    bra ExpandStageVramRunsS_at2

; @disc load scene 5 0 73 75
; @disc ptrs StageVramRunListsT 6B:9F45 4
; @disc bytes StageVramRunListsTData 6B:9F4D 17

; @original ExpandStageVramRunsT 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9F45.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsT:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsT,y
    sta <zTemp00
    lda StageVramRunListsT+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsT_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsT_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsT_at0
    rts
ExpandStageVramRunsT_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsT_at1
    bra ExpandStageVramRunsT_at2

; @disc load scene 5 0 79 81
; @disc ptrs StageVramRunListsU 6B:9CAE 3
; @disc bytes StageVramRunListsUData 6B:9CB4 50

; @original ExpandStageVramRunsU 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9CAE.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsU:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsU,y
    sta <zTemp00
    lda StageVramRunListsU+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsU_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsU_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsU_at0
    rts
ExpandStageVramRunsU_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsU_at1
    bra ExpandStageVramRunsU_at2

; @disc load stage 31
; @disc ptrs StageVramRunLists16BD 6B:9F45 1
; @disc bytes StageVramRunLists16BDData 6B:9F47 6

; @original ExpandStageVramRuns of program 16BD (secret stage 0E) 6B:8882
; WHAT IT DOES: As ExpandStageVramRunsU, with this overlay's table of run lists at $9F45 (one section: its list at $9F47, 6 bytes to its $FF).
; The original's 16BD program runs its own copy at $8882 with its own table (the decompilation names no copy for it).
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRuns16BD:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunLists16BD,y
    sta <zTemp00
    lda StageVramRunLists16BD+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRuns16BD_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns16BD_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns16BD_at0
    rts
ExpandStageVramRuns16BD_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns16BD_at1
    bra ExpandStageVramRuns16BD_at2

; @disc load scene 5 0 85 87
; @disc ptrs StageVramRunListsV 6B:9EA6 1
; @disc bytes StageVramRunListsVData 6B:9EA8 25

; @original ExpandStageVramRunsV 6B:8882
; WHAT IT DOES: Builds the stage's VRAM copy buffer ($3D00, 256 bytes) from a compressed list:
; clears it, then fills the runs the list for the current stage section (zField82) holds.
; HOW: A TAI of zeros clears the buffer; the list's address comes from the overlay's table,
; two bytes per section. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; The same code as ExpandStageVramRuns; this overlay's table of run lists is at $9EA6.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list
; position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRunsV:
.a8
.i8
    ldx #$FE                    ; the 255 bytes of the VRAM copy buffer cleared (the original's TAI of KernelZeros)
@clear:
    stz StageVramBuffer,x
    dex
    bpl @clear
    lda <zField82
    asl a
    tay
    lda StageVramRunListsV,y
    sta <zTemp00
    lda StageVramRunListsV+1,y
    sta <zTemp01
    ldy #$00
ExpandStageVramRunsV_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRunsV_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRunsV_at0
    rts
ExpandStageVramRunsV_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRunsV_at1
    bra ExpandStageVramRunsV_at2
