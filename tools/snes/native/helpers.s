; helpers.s -- the two HuC6280 instructions the translated game calls a routine for, in the code bank.
;
;   jsr NativeTst after  php, pha, lda #imm, pha, lda <the operand>   (native.py, Emitter.tst)
;   jsr NativeBlock, then kind (0 TII, 1 TDD, 2 TIN, 3 TIA, 4 TAI), source (24-bit), destination (24-bit),
;       length (16-bit, 0 = 65536)                                    (native.py, Emitter.block)
;
; Both are memory work only: every address was resolved by native.py at build time.

.p816
.smart -
.include "native.inc"
.export NativeTst, NativeBlock

.segment "GAME"
.a8
.i8

; TST #imm, byte: N and V from the byte, Z from imm AND byte; A, C and the rest as they were. The caller pushed
; P and A, then imm, and loaded the byte; this writes N, V and Z into the P it pushed, and the caller pulls
; imm, A and P. On entry: A the byte; 1-2,s the return; 3,s imm; 4,s A; 5,s P.
.a8
.i8
NativeTst:
    pha                         ; 1 byte, 2-3 return, 4 imm, 5 A, 6 P
    and 4,s
    php                         ; 1 the Z of imm AND byte, 2 byte, 3-4 return, 5 imm, 6 A, 7 P
    lda 7,s
    and #$3D                    ; N, V and Z cleared
    sta 7,s
    lda 1,s
    and #$02
    ora 7,s
    sta 7,s
    lda 2,s
    and #$C0                    ; the byte's bits 7 and 6 are N and V
    ora 7,s
    sta 7,s
    plp
    pla
    rts

; The block move. Interrupts are not held off: a block move the game makes in its frame is interruptible on
; the HuC6280 too (between bytes it is not, but no handler reads what the frame's moves write).
BkPin   = $00                   ; 3: the inline bytes (the JSR's last byte)
BkSrc   = $03                   ; 3
BkDst   = $06                   ; 3
BkLen   = $09                   ; 2
BkKind  = $0B
BkI     = $0C                   ; 2
.a8
.i8
NativeBlock:
    php
    rep #$30
    .a16
    .i16
    pha
    phx
    phy
    phb
    phd
    lda #$0300                  ; the helper's own direct page in I-RAM
    tcd
    lda 11,s                    ; the return address (stack: P 1, A 2, X 2, Y 2, B 1, D 2)
    sta z:BkPin
    sep #$20
    .a8
    phk
    pla
    sta z:BkPin+2
    ldy #1
    lda [BkPin],y
    sta z:BkKind                ; +1 the kind
    ldy #4
    lda [BkPin],y
    sta z:BkSrc+2               ; +4 the source's bank
    ldy #7
    lda [BkPin],y
    sta z:BkDst+2               ; +7 the destination's bank
    rep #$20
    .a16
    ldy #2
    lda [BkPin],y
    sta z:BkSrc                 ; +2 the source
    ldy #5
    lda [BkPin],y
    sta z:BkDst                 ; +5 the destination
    ldy #8
    lda [BkPin],y
    sta z:BkLen                 ; +8 the length
    lda 11,s                    ; return past the nine inline bytes
    clc
    adc #9
    sta 11,s
    lda z:BkKind
    and #$00FF
    tax
    cpx #1
    bne :+
    jsl NativeTrap              ; TDD: no translated code uses it (native.py counts the kinds)
    .word $FFFF
:   stz z:BkI
@byte:
    lda z:BkI
    cpx #4
    bne :+
    and #$0001                  ; TAI: the source's two bytes in turn
:   tay
    sep #$20
    .a8
    lda [BkSrc],y
    xba
    rep #$20
    .a16
    lda z:BkI
    cpx #2
    bne :+
    lda #0                      ; TIN: one destination
:   cpx #3
    bne :+
    and #$0001                  ; TIA: the destination's two bytes in turn
:   tay
    sep #$20
    .a8
    xba
    sta [BkDst],y
    rep #$20
    .a16
    inc z:BkI
    lda z:BkI
    cmp z:BkLen
    bne @byte
    pld
    plb
    ply
    plx
    pla
    plp
    rts
