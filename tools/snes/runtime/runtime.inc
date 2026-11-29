; runtime.inc -- what the translated game (build/snes/proto/game.s) uses of the runtime (sa1.s).
;
; Every routine here is entered by JSL from the game's bank and returns by RTL, past the inline bytes the
; translator puts after the JSL. Each keeps A, X, Y, D, the data bank and every flag the HuC6280 instruction
; it stands for keeps, and sets those it sets.

.import HwFar, HwTam, HwTma, HwBlock, HwTst, HwSt0, HwSt1, HwSt2
.import HwStA, HwStX, HwStY, HwStZ, HwLdA, HwLdX, HwLdY, HwTsb, HwTrb, HwIoRead
.import HwVdcLoA, HwVdcLoX, HwVdcLoY, HwVdcLoZ, HwVdcHiA, HwVdcHiX, HwVdcHiY, HwVdcHiZ
.import HwCallInd, HwJmpDyn, HwJmpInd, HwRtsDispatch, HwTrapBranch, HwTrapInsn
IoTemp = $003030               ; I-RAM: an I/O read for an ALU instruction (HwIoRead)
.include "bios.inc"

; An operand at a bank's home outside the data bank, for an instruction with no 24-bit form (abs,Y, LDX,
; LDY, INC...): the data bank set for the one instruction, and put back with A and the instruction's flags
; kept. 25 bytes.
.macro WITHBANK bk, insn
    phb
    php
    pha
    lda #bk
    pha
    plb
    pla
    plp
    insn
    php
    pha
    lda 3,s
    pha
    plb
    lda 2,s
    sta 3,s
    pla
    plp
    plp
.endmacro
