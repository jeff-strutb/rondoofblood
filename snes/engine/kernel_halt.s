; The halt screens (ENGINE.md section 7): every way the game can stop ends here, on the S-CPU, in plain text the owner can read without a debugger.
; Raw bank-0 code, both processors:
;   SA-1:   Sa1HaltPlaceholder (every placeholder the build makes jumps here with its number in A), DispatchKindWithoutHandler__L, Sa1LateProbe
;           (the SA-1's NMI: the S-CPU's way of learning where a late frame is), then a spin; the S-CPU is told through EngHalt.
;   both:   HaltVector (the cartridge's COP, BRK and ABORT vectors; the stack tells which processor took it).
;   S-CPU:  HaltScreen (display on in Mode 0, 8 x 8 font, names from the placeholder table in ROM and from rondo.msu's symbol section).
; THE SCREEN (32 x 28 characters, white on blue):
;   line 1  HALT | HALT BRK | HALT KIND WITHOUT HANDLER | LATE | HALT S-CPU BRK
;   line 3  MISSING <name of the routine nobody defines>           (placeholders only)
;   line 5  CALLER bb:aaaa   (the return address on the SA-1's stack; LATE: SA-1 AT bb:aaaa, the program counter the SA-1's NMI saw)
;   line 7  IN <routine>     (the nearest symbol at or below that address, from rondo.msu; no MSU-1: "(NO MSU-1)")
;   line 9  MODE xx STAGE xx SUB xx   (zGameMode, zStage, zGameSubMode)
; The placeholder's name is in ROM (HaltNameTable, written by gamebuild.py); the routine names are read from the MSU-1 data file's symbol section
; (offset 0: "RNDO", count word, pad word, names offset (3 bytes) and a pad, then count entries of 6 bytes: address (low, mid, bank), name offset (3)).

.p816
.include "hardware.inc"
.include "state.inc"
.include "engine.inc"
.include "msu.inc"

.export Sa1HaltPlaceholder, DispatchKindWithoutHandler__L, Sa1LateProbe, HaltVector, HaltScreen
.import HaltNameTable, HaltNameCount

HALT_PH   = 1
HALT_BRK  = 2
HALT_LATE = 3
HALT_KIND = 4
HALT_SBRK = 5

.segment "CODE"

; WHAT IT DOES: The placeholder's landing: records which name it was and who called it, and stops the SA-1.
; HOW: a placeholder is `rep #$30 / lda #number / jml Sa1HaltPlaceholder`; a JSL to it left the return address on the SA-1's stack (low, high, bank).
; Entry: 16-bit A = the placeholder's number. Exit: never.
.a16
.i16
Sa1HaltPlaceholder:
.a16
.i16
    sei
    sta f:EngHaltId
    sep #$20
.a8
    ldy #HALT_PH
    bra Sa1Stop

; WHAT IT DOES: A deliberate halt: an object has a kind with no handler (object_dispatch.s).
; Entry: JSL from a NEAR_ stub. Exit: never.
.a8
.i8
DispatchKindWithoutHandler__L:
.a8
.i8
    sei
    rep #$30
.a16
.i16
    lda #$FFFF
    sta f:EngHaltId
    sep #$20
.a8
    ldy #HALT_KIND
; the common stop: Y the kind, the stack's top three bytes the caller's return address
Sa1Stop:
    lda 1,s
    sta f:EngHaltRet
    lda 2,s
    sta f:EngHaltRet+1
    lda 3,s
    sta f:EngHaltRet+2
    lda f:zGameMode
    sta f:EngHaltMode
    lda f:zStage
    sta f:EngHaltStage
    lda f:zGameSubMode
    sta f:EngHaltSub
    tya
    sta f:EngHalt                ; last: the S-CPU reads the rest after it
@spin:
    wai
    bra @spin

; WHAT IT DOES: The SA-1's NMI, sent by the S-CPU when a frame is late: stores the program counter and bank the SA-1 was at, then returns.
; Entry: the SA-1's NMI. Exit: RTI.
Sa1LateProbe:
.a8
.i8
    rep #$30
.a16
.i16
    pha
    phx
    sep #$20
.a8
    lda 6,s
    sta f:EngLatePc
    lda 7,s
    sta f:EngLatePc+1
    lda 8,s
    sta f:EngLatePc+2
    lda 5,s
    sta f:EngHaltP
    lda #$02
    sta f:EngLateProbe
    lda #$10
    sta f:SA1_CIC                ; the NMI's flag
    rep #$30
.a16
.i16
    plx
    pla
    rti

; WHAT IT DOES: COP, BRK and ABORT, either processor: the SA-1's stack is in $3700-$37FF, the S-CPU's below $2000.
; Entry: interrupt (native: P, PC, bank on the stack). Exit: never.
HaltVector:
.a8
.i8
    rep #$30
.a16
.i16
    tsc
    cmp #$2000
    bcc @scpu
    sep #$20
.a8
    lda 2,s
    sta f:EngHaltRet
    lda 3,s
    sta f:EngHaltRet+1
    lda 4,s
    sta f:EngHaltRet+2
    lda f:zGameMode
    sta f:EngHaltMode
    lda f:zStage
    sta f:EngHaltStage
    lda f:zGameSubMode
    sta f:EngHaltSub
    lda #HALT_BRK
    sta f:EngHalt
@spin:
    wai
    bra @spin
.a16
@scpu:
    sep #$20
.a8
    lda 2,s
    sta f:EngHaltRet
    lda 3,s
    sta f:EngHaltRet+1
    lda 4,s
    sta f:EngHaltRet+2
    lda #HALT_SBRK
    sta f:EngHalt
    jmp HaltScreen

; ---------------------------------------------------------------------------------------------------------------------------------
; The S-CPU's screen. Direct page $00-$2F is its scratch: $10-$13 an MSU seek, $14-$16 the address looked up, $17-$18 the symbol count,
; $19-$1B the names offset, $1C found, $1D-$1F an entry's address, $20-$22 its name offset.
; ---------------------------------------------------------------------------------------------------------------------------------

; WHAT IT DOES: Stops everything, shows the record in EngHalt*, and never returns.
; Entry: from the main loop or a vector. Exit: never.
.a8
.i16
HaltScreen:
.a8
.i16
    sei
    rep #$30
.a16
.i16
    ldx #$1FFF
    txs
    pea $0000
    pld
    sep #$20
.a8
    phk
    plb                         ; data bank 0 (this code is in bank 0)
    lda #$8F
    sta INIDISP
    stz NMITIMEN
    stz $420C                   ; HDMAEN
    stz $420B                   ; MDMAEN
    stz BGMODE                  ; Mode 0
    stz BG1SC                   ; map at word 0, 32 x 32
    lda #$01
    sta BG12NBA                 ; BG1's tiles at word $1000
    stz $210C
    lda #$01
    sta TM
    stz $212D                   ; TS
    stz $212E
    stz $212F
    stz $2123
    stz $2124
    stz $2125
    stz $2130
    stz $2131
    stz $2133
    stz BG1HOFS
    stz BG1HOFS
    stz BG1VOFS
    stz BG1VOFS
    stz CGADD                   ; colours: backdrop blue, white, yellow, red
    lda #$00
    sta CGDATA
    lda #$2C
    sta CGDATA
    lda #$FF
    sta CGDATA
    lda #$7F
    sta CGDATA
    lda #$FF
    sta CGDATA
    lda #$03
    sta CGDATA
    lda #$1F
    sta CGDATA
    lda #$00
    sta CGDATA
    lda #$80
    sta VMAIN
    ldx #$1000                  ; the font at word $1000: one word a row, the low byte the plane 0 row
    stx VMADD
    ldx #$0000
@font:
    lda f:HsFont,x
    sta VMDATA
    stz VMDATA+1
    inx
    cpx #$0200
    bne @font
    ldx #$0000                  ; the map: 1,024 blank cells
    stx VMADD
@clear:
    stz VMDATA
    stz VMDATA+1
    inx
    cpx #$0400
    bne @clear

    ; ---- line 1: the kind
    ldx #32 * 1 + 2
    stx VMADD
    lda f:EngHalt
    cmp #HALT_LATE
    bne @notlate
    ldx #HsTxtLate
    bra @title
@notlate:
    cmp #HALT_BRK
    bne @n2
    ldx #HsTxtBrk
    bra @title
@n2:
    cmp #HALT_KIND
    bne @n3
    ldx #HsTxtKind
    bra @title
@n3:
    cmp #HALT_SBRK
    bne @n4
    ldx #HsTxtSbrk
    bra @title
@n4:
    ldx #HsTxtHalt
@title:
    jsr HsStr

    ; ---- LATE: the SA-1's NMI wrote EngLatePc; the other kinds have the caller in EngHaltRet
    lda f:EngHalt
    cmp #HALT_LATE
    bne @haveaddr
    ldx #$FFFF
@probe:
    lda f:EngLateProbe
    cmp #$02
    beq @probed
    dex
    bne @probe
@probed:
    lda f:EngLatePc
    sta $14
    lda f:EngLatePc+1
    sta $15
    lda f:EngLatePc+2
    sta $16
    ldx #32 * 5 + 2
    stx VMADD
    ldx #HsTxtAt
    jsr HsStr
    bra @addr
@haveaddr:
    lda f:EngHaltRet
    sta $14
    lda f:EngHaltRet+1
    sta $15
    lda f:EngHaltRet+2
    sta $16
    ldx #32 * 5 + 2
    stx VMADD
    ldx #HsTxtCaller
    jsr HsStr
@addr:
    lda $16
    jsr HsHex8
    lda #':'
    jsr HsPutChar
    lda $15
    jsr HsHex8
    lda $14
    jsr HsHex8

    ; ---- line 3: the missing routine's name (placeholders)
    lda f:EngHalt
    cmp #HALT_PH
    bne @noname
    ldx #32 * 3 + 2
    stx VMADD
    ldx #HsTxtMissing
    jsr HsStr
    rep #$20
.a16
    lda f:EngHaltId
    cmp f:HaltNameCount
    bcs @badid
    sta $10                     ; the 24-bit pointer: HaltNameTable + 3 * id
    asl a
    clc
    adc $10
    tax
    sep #$20
.a8
    lda f:HaltNameTable,x
    sta $10
    lda f:HaltNameTable+1,x
    sta $11
    lda f:HaltNameTable+2,x
    sta $12
    ldy #$0000
@nm:
    lda [$10],y
    beq @noname
    jsr HsPutChar
    iny
    cpy #28
    bne @nm
    bra @noname
.a16
@badid:
    sep #$20
.a8
@noname:
    ; ---- line 7: the routine that holds the address
    ldx #32 * 7 + 2
    stx VMADD
    ldx #HsTxtIn
    jsr HsStr
    jsr HsFindSym

    ; ---- line 9: the game's mode, stage and sub-mode
    ldx #32 * 9 + 2
    stx VMADD
    ldx #HsTxtMode
    jsr HsStr
    lda f:zGameMode
    jsr HsHex8
    ldx #HsTxtStage
    jsr HsStr
    lda f:zStage
    jsr HsHex8
    ldx #HsTxtSub
    jsr HsStr
    lda f:zGameSubMode
    jsr HsHex8

    lda #$0F
    sta INIDISP                 ; the screen on
@forever:
    bra @forever

; WHAT IT DOES: One character at the map cursor: lower case is shown as upper, a character the font lacks as a question mark.
; Entry: A the ASCII. Exit: A changed.
.a8
.i16
HsPutChar:
.a8
.i16
    cmp #$61
    bcc @up
    cmp #$7B
    bcs @up
    sec
    sbc #$20
@up:
    cmp #$20
    bcc @bad
    cmp #$60
    bcs @bad
    sec
    sbc #$20
    bra @out
@bad:
    lda #$1F
@out:
    sta VMDATA
    stz VMDATA+1
    rts

; WHAT IT DOES: A zero-ended string of bank 0 at the map cursor. Entry: X its address. Exit: A, X changed.
.a8
.i16
HsStr:
@next:
    lda $0000,x
    beq @out
    jsr HsPutChar
    inx
    bra @next
@out:
    rts

; WHAT IT DOES: A as two hex digits at the map cursor. Entry: A. Exit: A changed.
.a8
.i16
HsHex8:
.a8
.i16
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    jsr HsNibble
    pla
    and #$0F
HsNibble:
    cmp #$0A
    bcc @digit
    clc
    adc #'A' - 10
    bra @put
@digit:
    clc
    adc #'0'
@put:
    jmp HsPutChar

; WHAT IT DOES: Seeks the MSU-1's data to the 32-bit offset in $10-$13 and waits until it is ready.
; Entry: 8-bit A. Exit: A changed.
.a8
.i16
HsMsuSeek:
.a8
.i16
    lda $10
    sta $2000
    lda $11
    sta $2001
    lda $12
    sta $2002
    lda $13
    sta $2003
@busy:
    lda $2000
    bmi @busy
    rts

; WHAT IT DOES: Prints the name of the symbol at or below the address in $14-$16 (low, mid, bank), read from rondo.msu's symbol section; "?" if there is
; no MSU data file or the address is below every symbol, "(NO MSU-1)" if the MSU-1 is absent.
; Entry: 8-bit A, 16-bit X. Exit: A, X, Y changed.
.a8
.i16
HsFindSym:
.a8
.i16
    lda f:MsuPresent
    bne @have
    ldx #HsTxtNoMsu
    jmp HsStr
@have:
    stz $10
    stz $11
    stz $12
    stz $13
    jsr HsMsuSeek
    lda $2001
    cmp #'R'
    bne @badhdr
    lda $2001
    cmp #'N'
    bne @badhdr
    lda $2001
    cmp #'D'
    bne @badhdr
    lda $2001
    cmp #'O'
    bne @badhdr
    bra @hdrok
@badhdr:
    jmp @none
@hdrok:
    lda $2001
    sta $17
    lda $2001
    sta $18
    lda $2001                   ; pad
    lda $2001
    lda $2001                   ; the names offset: 3 bytes and a pad
    sta $19
    lda $2001
    sta $1A
    lda $2001
    sta $1B
    lda $2001
    stz $1C
    rep #$20
.a16
    lda $17
    beq @none8
    tay
    sep #$20
.a8
@entry:
    lda $2001
    sta $1D
    lda $2001
    sta $1E
    lda $2001
    sta $1F
    lda $1F                     ; an entry above the target ends the search
    cmp $16
    bcc @le
    bne @done
    rep #$20
.a16
    lda $1D
    cmp $14
    sep #$20
.a8
    beq @le
    bcs @done
@le:
    lda $2001
    sta $20
    lda $2001
    sta $21
    lda $2001
    sta $22
    lda #$01
    sta $1C
    dey
    bne @entry
@done:
    lda $1C
    beq @none
    clc                         ; seek to the names' offset + the entry's name offset
    lda $19
    adc $20
    sta $10
    lda $1A
    adc $21
    sta $11
    lda $1B
    adc $22
    sta $12
    stz $13
    jsr HsMsuSeek
    ldy #28
@char:
    lda $2001
    beq @out
    jsr HsPutChar
    dey
    bne @char
@out:
    rts
.a16
@none8:
    sep #$20
.a8
@none:
    lda #'?'
    jmp HsPutChar

HsTxtHalt:    .asciiz "HALT"
HsTxtBrk:     .asciiz "HALT BRK"
HsTxtKind:    .asciiz "HALT KIND WITHOUT HANDLER"
HsTxtLate:    .asciiz "LATE"
HsTxtSbrk:    .asciiz "HALT S-CPU BRK"
HsTxtMissing: .asciiz "MISSING "
HsTxtCaller:  .asciiz "CALLER "
HsTxtAt:      .asciiz "SA-1 AT "
HsTxtIn:      .asciiz "IN "
HsTxtMode:    .asciiz "MODE "
HsTxtStage:   .asciiz " STAGE "
HsTxtSub:     .asciiz " SUB "
HsTxtNoMsu:   .asciiz "(NO MSU-1)"

.include "kernel_halt_font.inc"
