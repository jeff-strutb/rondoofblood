; A test cartridge, not the port: runs converted routines (snes/game/) on the SA-1, one recorded case at a
; time, for tools/snes/logic/prove.py. tools/snes/build.py --proof assembles it with snes/boot's header.s
; and ports.s and every snes/game/*.s, linked by snes/test/proof.cfg; build/snes/logic/gen/ gives
; state.inc, the game's tables and proof_routines.inc (the routines under test, in prove.py's order).
;
; The harness (snesbox's `exchange`) lays a case's state into internal RAM and BW-RAM between frames,
; fills the mailbox and sets MailGo; the SA-1 sees MailGo, calls the routine with the case's registers,
; stores the registers it returns with and clears MailGo; the harness reads everything back.
;
; The mailbox, at $6080-$60FF (BW-RAM block 0's first page, not state; snes/game/state.map):
;   MailGo      1 to run a case; 0 when done
;   MailIndex   word: the routine, an index into ProofRoutines
;   MailInA, MailInX, MailInY, MailInP     the registers at entry (P with M, X and I set)
;   MailOutA, MailOutX, MailOutY, MailOutP the registers at exit
;   MailReturned  1: the routine returned to its caller; 0: it dropped its caller's frame too
;   MailOutS    word: the stack pointer back in the driver (the same both ways when the stack is right)
;   MailQueue   word: where the next stub record starts, as an offset into the queue
;   MailError   0; 1 a stub was called that the case has no record for, or another stub's; then the case
;               ends at once with the registers as they were
; The stub queue, at BW-RAM $40:2000 up: for each call the case's routine makes to a pending routine
; (snes/game/pending.inc), in order: u8 the stub's number, u16 n, n x (u16 address, u8 value) the writes the
; original's call made, mapped into the port's layout, then u8 A, X, Y and P as the call returned.

.p816
.include "hardware.inc"

.export Reset, Nmi, Unused

.import ClearPorts

MailGo      = $6080
MailIndex   = $6086             ; a word: more than 255 routines
MailInA     = $6082
MailInX     = $6083
MailInY     = $6084
MailInP     = $6085
MailOutA    = $6088
MailOutX    = $6089
MailOutY    = $608A
MailOutP    = $608B
MailReturned = $608C
MailOutS    = $608E
MailQueue   = $6090
MailError   = $6092
MailSavedS  = $6094             ; the driver's stack pointer before the call
MailT0      = $6096             ; the stub replay's work bytes
MailT1      = $6097
MailT2      = $6098
MailCount   = $6099             ; word
QUEUE       = $402000
STACK_TOP   = $37FF

.segment "CODE"

; WHAT IT DOES: Runs at power on. Clears the mailbox, starts the SA-1 at ProofDriver and waits forever;
; the S-CPU does nothing else (no NMI, the screen blanked).
; HOW: as the port's own start (snes/boot/reset.s): native mode, the ports cleared, the SA-1 held in reset
; while its vectors and ROM mapping are set, then released.
; Entry: reset. Exit: never.
.a8
.i16
Reset:
    sei
    clc
    xce
    rep #$18
    sep #$20
    ldx #$1FFF
    txs
    pea $0000
    pld
    lda #$8F
    sta INIDISP
    stz NMITIMEN
    jsr ClearPorts
    lda #$20
    sta SA1_CCNT
    ldx #ProofDriver
    stx SA1_CRV
    ldx #Unused
    stx SA1_CNV
    stx SA1_CIV
    stz SA1_CXB
    lda #$01
    sta SA1_DXB
    inc a
    sta SA1_EXB
    inc a
    sta SA1_FXB
    stz SA1_BMAPS
    lda #$80
    sta SA1_SWBE
    stz SA1_BWPA
    lda #$FF
    sta SA1_SIWP
    stz SA1_SIE
    ldx #$0000                  ; BW-RAM powers on as $FF: the mailbox cleared, so the SA-1 sees no case
@clear:                         ; before the harness gives one
    stz MailGo,x
    inx
    cpx #$0080
    bne @clear
    stz SA1_CCNT
@wait:
    bra @wait

; WHAT IT DOES: The NMI is never turned on; Nmi and Unused stop where they are.
Nmi:
Unused:
    bra Unused

; WHAT IT DOES: The SA-1's loop: for each case the harness gives, calls the routine with the case's
; registers and records how it returns.
; HOW: internal RAM and BW-RAM opened for writing, BW-RAM block 0 at $6000; for each case the stack set to
; STACK_TOP, the direct page to $3000 and the data bank to $00 (the converted routines' conventions), two
; return addresses pushed (@dropped, then @returned, as a caller's JSR and the routine's own would leave
; them), the registers loaded and P pulled last, and a jump to the routine through ProofRoutines.
; Entry: the SA-1's reset. Exit: never.
.a8
.i16
ProofDriver:
    sei
    clc
    xce
    rep #$18
    sep #$20
    lda #$FF
    sta SA1_CIWP
    lda #$80
    sta SA1_CBWE
    stz SA1_BMAP
    ldx #STACK_TOP
    txs
    pea $3000
    pld
    pea $0000
    plb
    plb
@idle:
    lda MailGo
    beq @idle
    rep #$30
.a16
.i16
    ldx #STACK_TOP
    txs
    stz MailError
    stz MailQueue
    lda MailIndex
    asl a
    tax
    lda ProofRoutines,x
    sta MailT0                  ; MailT0-T1: the routine's address
    pea @dropped - 1
    pea @returned - 1
    tsc
    sta MailSavedS
    sep #$30
.a8
.i8
    ldx MailInX
    ldy MailInY
    lda MailInP
    pha
    lda MailInA
    plp
    jmp (MailT0)
@returned:
    php
    sta MailOutA
    stx MailOutX
    sty MailOutY
    pla
    sta MailOutP
    lda #$01
    sta MailReturned
    pla                         ; @dropped's return address, not taken
    pla
    bra @done
@dropped:
    php
    sta MailOutA
    stx MailOutX
    sty MailOutY
    pla
    sta MailOutP
    stz MailReturned
@done:
    rep #$20
.a16
    tsc
    sta MailOutS
    sep #$20
.a8
    stz MailGo
    rep #$10
.i16
    bra @idle

; WHAT IT DOES: A stub's work: the next record of the stub queue, which must be this stub's, replayed:
; its writes made and the registers it returned with loaded. A stub that is not the record's, or a call
; with the queue's records used up (number 0), ends the case with MailError set.
; HOW: the queue read with long addresses and 16-bit X; each write a store through 16-bit Y in bank $00.
; Entry: A the stub's number, from its thunk (ProofStub); called by the routine's JSR. Exit: A, X, Y and P
; as the record gives; the stack as the JSR left it less its return address (RTS).
.a8
.i8
StubReplay:
    rep #$10
.i16
    ldx MailQueue
    cmp f:QUEUE,x
    bne @wrong
    lda f:QUEUE+1,x
    sta MailCount
    lda f:QUEUE+2,x
    sta MailCount+1
    inx
    inx
    inx
@write:
    rep #$20
.a16
    lda MailCount
    beq @counted
    dec a
    sta MailCount
    lda f:QUEUE,x
    tay
    sep #$20
.a8
    lda f:QUEUE+2,x
    sta a:$0000,y
    inx
    inx
    inx
    bra @write
@counted:
    sep #$20
.a8
@regs:
    lda f:QUEUE,x
    sta MailT0
    lda f:QUEUE+1,x
    sta MailT1
    lda f:QUEUE+2,x
    sta MailT2
    lda f:QUEUE+3,x
    pha
    rep #$20
.a16
    txa
    clc
    adc #$0004
    sta MailQueue
    sep #$30
.a8
.i8
    ldx MailT1
    ldy MailT2
    lda MailT0
    plp
    rts
@wrong:
    lda #$01
    sta MailError
    rep #$30
.a16
    lda MailSavedS
    tcs
    sep #$30
.a8
.i8
    rts                         ; to @returned, with the registers as they are

; Every pending routine (snes/game/pending.inc) a numbered stub: its thunk loads its number and replays.
STUB_COUNT .set 0
.macro ProofStub name
STUB_COUNT .set STUB_COUNT + 1
.export name
name:
    lda #STUB_COUNT
    jmp StubReplay
.endmacro
PROOF_STUBS = 1
.include "pending_all.inc"          ; pending.inc and every pending.d/*.inc (tools/snes/logic/statemap.py)

.include "proof_routines.inc"
