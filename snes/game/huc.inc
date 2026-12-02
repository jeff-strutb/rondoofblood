; The 65816 forms of the HuC6280 instructions the 65816 does not have, for converted routines whose callers
; (or Exit) need exactly what the original instruction leaves. Where a flag or A is dead, a routine writes
; the plain 65816 form instead (LDX #0 for CLX before a load, TRB for RMB before a load, and so on).
; Each leaves B (the accumulator's high byte, which the original does not have) as it likes.

; TST #mask, addr: Z from mask AND the byte, N and V the byte's bits 7 and 6; A and C kept.
.macro TST_KEEP mask, addr
    xba
    lda #mask
    bit addr
    php
    xba
    plp
.endmacro

; BBS bit, zp, label / BBR bit, zp, label: a branch on one bit of a byte; A and every flag kept.
.macro BBS_KEEP bit_, zp, label
.local skip
    php
    pha
    lda zp
    and #1 << bit_
    beq skip
    pla
    plp
    jmp label
skip:
    pla
    plp
.endmacro
.macro BBR_KEEP bit_, zp, label
.local skip
    php
    pha
    lda zp
    and #1 << bit_
    bne skip
    pla
    plp
    jmp label
skip:
    pla
    plp
.endmacro

; RMB bit, zp / SMB bit, zp: clear or set one bit of a byte; A and every flag kept.
.macro RMB_KEEP bit_, zp
    php
    pha
    lda #1 << bit_
    trb zp
    pla
    plp
.endmacro
.macro SMB_KEEP bit_, zp
    php
    pha
    lda #1 << bit_
    tsb zp
    pla
    plp
.endmacro

; CLA, CLX, CLY: the register 0, every flag kept.
.macro CLA_KEEP
    php
    lda #$00
    plp
.endmacro
.macro CLX_KEEP
    php
    ldx #$00
    plp
.endmacro
.macro CLY_KEEP
    php
    ldy #$00
    plp
.endmacro
