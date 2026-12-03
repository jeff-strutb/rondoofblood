; Macros for the converted routines of enemies_l8_st13.s, spawn.s, sensing.s, stage_ending.s: reaching a slot's
; word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY; two bytes a slot) with Y holding the slot doubled, while the
; routine must give Y back as it was.

; SLOT2: Y the slot (X) doubled, the old Y on the stack. A, N, Z and C are lost; V and D kept.
.macro SLOT2
    phy
    txa
    asl a
    tay
.endmacro

; SLOT2F: as SLOT2 with every flag kept (A is still lost).
.macro SLOT2F
    phy
    php
    txa
    asl a
    tay
    plp
.endmacro

; YKEEP: Y back as SLOT2 or SLOT2F found it; A and every flag as they are (a PLY would change N and Z).
; The flags are put on the stack twice: one is dropped by the second PLP, which sets the same flags again.
.macro YKEEP
    php
    pha
    lda 3,s
    tay
    lda 2,s
    sta 3,s
    pla
    plp
    plp
.endmacro

; SXY_KEEP: the HuC6280's SXY, X and Y swapped; A and every flag kept.
.macro SXY_KEEP
    php
    phx
    phy
    plx
    ply
    plp
.endmacro

; SLOT2X, XKEEP: as SLOT2 and YKEEP with X the slot doubled and Y untouched (for routines that reach words only:
; the 65816 has INC, DEC and STZ with X but not with Y).
.macro SLOT2X
    phx
    txa
    asl a
    tax
.endmacro

.macro XKEEP
    php
    pha
    lda 3,s
    tax
    lda 2,s
    sta 3,s
    pla
    plp
    plp
.endmacro
