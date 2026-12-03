; Converted from asm/rondo/object/dissolve_b.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. The 16-bit quantities of the file (the phase tables' handler words, the dissolve mask word)
; are handled as words (rep #$20 runs).

.p816
.include "state.inc"

.export JumpByPhaseKeepingPoint072C35D, JumpByPhaseKeepingPoint088B482, JumpByPhaseKeepingPoint0B4C4DB, JumpByPhaseKeepingPoint0CAC032
.export DissolveMask, DissolveMask10CA272, DissolveMask12DA33A, DissolveMask13FA33A
.export JumpByPhaseKeepingPoint16CB61D

.segment "CODE"
.a8
.i8

; @original JumpByPhaseKeepingPoint072C35D 70:BB5D
; WHAT IT DOES: Sets PlayerKeepsLastPoint, then goes to the object's phase's handler (Secret stage 03).
; HOW: One store, then the phase table's word to zTemp00-01 (one 16-bit copy; A is then reloaded as the high byte, so A, N and Z are the original's; C is the doubled phase's bit 7, kept by the 16-bit run) and the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled phase, C its bit 7.
JumpByPhaseKeepingPoint072C35D:
    .a8
    .i8
    lda #$01
    sta PlayerKeepsLastPoint
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda JumpByPhaseKeepingPoint072C35DPhases,y
    sta <zTemp00                ; the handler's address, one word (a pointer in zero page)
    sep #$20
    .a8
    lda <zTemp01                ; A the handler's high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original JumpByPhaseKeepingPoint088B482 70:B482
; WHAT IT DOES: Sets PlayerKeepsLastPoint, then goes to the object's phase's handler (Secret stage 04).
; HOW: One store, then the phase table's word to zTemp00-01 (one 16-bit copy; A is then reloaded as the high byte, so A, N and Z are the original's; C is the doubled phase's bit 7, kept by the 16-bit run) and the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled phase, C its bit 7.
JumpByPhaseKeepingPoint088B482:
    .a8
    .i8
    lda #$01
    sta PlayerKeepsLastPoint
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda JumpByPhaseKeepingPoint088B482Phases,y
    sta <zTemp00                ; the handler's address, one word (a pointer in zero page)
    sep #$20
    .a8
    lda <zTemp01                ; A the handler's high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original JumpByPhaseKeepingPoint0B4C4DB 70:BCDB
; WHAT IT DOES: Sets PlayerKeepsLastPoint, then goes to the object's phase's handler (Secret stage 06).
; HOW: One store, then the phase table's word to zTemp00-01 (one 16-bit copy; A is then reloaded as the high byte, so A, N and Z are the original's; C is the doubled phase's bit 7, kept by the 16-bit run) and the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled phase, C its bit 7.
JumpByPhaseKeepingPoint0B4C4DB:
    .a8
    .i8
    lda #$01
    sta PlayerKeepsLastPoint
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda JumpByPhaseKeepingPoint0B4C4DBPhases,y
    sta <zTemp00                ; the handler's address, one word (a pointer in zero page)
    sep #$20
    .a8
    lda <zTemp01                ; A the handler's high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original JumpByPhaseKeepingPoint0CAC032 70:B832
; WHAT IT DOES: Sets PlayerKeepsLastPoint, then goes to the object's phase's handler (Secret stage 07).
; HOW: One store, then the phase table's word to zTemp00-01 (one 16-bit copy; A is then reloaded as the high byte, so A, N and Z are the original's; C is the doubled phase's bit 7, kept by the 16-bit run) and the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled phase, C its bit 7.
JumpByPhaseKeepingPoint0CAC032:
    .a8
    .i8
    lda #$01
    sta PlayerKeepsLastPoint
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda JumpByPhaseKeepingPoint0CAC032Phases,y
    sta <zTemp00                ; the handler's address, one word (a pointer in zero page)
    sep #$20
    .a8
    lda <zTemp01                ; A the handler's high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original DissolveMask 70:AA35
; WHAT IT DOES: Makes the mask of a dissolve step from A (0 to 63): the row in zTemp00 (A's bits 4 and 5) and a word
; in zTemp01-02 with every bit set but the one A's low four bits name.
; HOW: A bit shifted up from 1 and the word inverted: one 16-bit run (the count in X, pushed and pulled; ASL of A as the original's ASL / ROL pair, so C is the last shift's, or the last LSR's for a count of 0; EOR #$FFFF; one word store to zTemp01-02), then A reloaded as zTemp02's byte (N and Z). The same bytes follow every copy of the dissolve.
; Entry: A the phase. Exit: A zTemp02's byte, N and Z from it; C from the last shift; X, Y and V kept.
DissolveMask:
    .a8
    .i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    pla
    and #$0F                    ; the shift count
    phx
    tax
    rep #$20
    .a16
    lda #$0001
    dex                         ; DEX and the branches leave C: count 0 keeps the last LSR's C, as the original
    bmi @at0
@at1:
    asl a                       ; the 16-bit shift (the original's ASL / ROL pair): C identical
    dex
    bpl @at1
@at0:
    eor #$FFFF
    sta <zTemp01
    sep #$20
    .a8
    plx
    lda <zTemp02                ; A zTemp02's byte, N and Z from it
    rts

; @original DissolveMask10CA272 70:AA72
; WHAT IT DOES: DissolveMask where Secret stage 0A's overlay holds it: the same bytes at another run address, with no
; absolute operand inside itself, so DissolveMask's C serves it.
; HOW: A bit shifted up from 1 and the word inverted: one 16-bit run (the count in X, pushed and pulled; ASL of A as the original's ASL / ROL pair, so C is the last shift's, or the last LSR's for a count of 0; EOR #$FFFF; one word store to zTemp01-02), then A reloaded as zTemp02's byte (N and Z). The same bytes follow every copy of the dissolve.
; Entry and exit: as DissolveMask.
DissolveMask10CA272:
    .a8
    .i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    pla
    and #$0F                    ; the shift count
    phx
    tax
    rep #$20
    .a16
    lda #$0001
    dex                         ; DEX and the branches leave C: count 0 keeps the last LSR's C, as the original
    bmi @at0
@at1:
    asl a                       ; the 16-bit shift (the original's ASL / ROL pair): C identical
    dex
    bpl @at1
@at0:
    eor #$FFFF
    sta <zTemp01
    sep #$20
    .a8
    plx
    lda <zTemp02                ; A zTemp02's byte, N and Z from it
    rts

; @original DissolveMask12DA33A 70:AB3A
; WHAT IT DOES: DissolveMask where Stage 0C's overlay holds it: the same bytes at another run address, with no
; absolute operand inside itself, so DissolveMask's C serves it.
; HOW: A bit shifted up from 1 and the word inverted: one 16-bit run (the count in X, pushed and pulled; ASL of A as the original's ASL / ROL pair, so C is the last shift's, or the last LSR's for a count of 0; EOR #$FFFF; one word store to zTemp01-02), then A reloaded as zTemp02's byte (N and Z). The same bytes follow every copy of the dissolve.
; Entry and exit: as DissolveMask.
DissolveMask12DA33A:
    .a8
    .i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    pla
    and #$0F                    ; the shift count
    phx
    tax
    rep #$20
    .a16
    lda #$0001
    dex                         ; DEX and the branches leave C: count 0 keeps the last LSR's C, as the original
    bmi @at0
@at1:
    asl a                       ; the 16-bit shift (the original's ASL / ROL pair): C identical
    dex
    bpl @at1
@at0:
    eor #$FFFF
    sta <zTemp01
    sep #$20
    .a8
    plx
    lda <zTemp02                ; A zTemp02's byte, N and Z from it
    rts

; @original DissolveMask13FA33A 70:AB3A
; WHAT IT DOES: DissolveMask where Secret stage 0C's overlay holds it: the same bytes at another run address, with no
; absolute operand inside itself, so DissolveMask's C serves it.
; HOW: A bit shifted up from 1 and the word inverted: one 16-bit run (the count in X, pushed and pulled; ASL of A as the original's ASL / ROL pair, so C is the last shift's, or the last LSR's for a count of 0; EOR #$FFFF; one word store to zTemp01-02), then A reloaded as zTemp02's byte (N and Z). The same bytes follow every copy of the dissolve.
; Entry and exit: as DissolveMask.
DissolveMask13FA33A:
    .a8
    .i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    pla
    and #$0F                    ; the shift count
    phx
    tax
    rep #$20
    .a16
    lda #$0001
    dex                         ; DEX and the branches leave C: count 0 keeps the last LSR's C, as the original
    bmi @at0
@at1:
    asl a                       ; the 16-bit shift (the original's ASL / ROL pair): C identical
    dex
    bpl @at1
@at0:
    eor #$FFFF
    sta <zTemp01
    sep #$20
    .a8
    plx
    lda <zTemp02                ; A zTemp02's byte, N and Z from it
    rts

; @original JumpByPhaseKeepingPoint16CB61D 70:B61D
; WHAT IT DOES: Sets PlayerKeepsLastPoint, then goes to the object's phase's handler (Secret stage 0E).
; HOW: One store, then the phase table's word to zTemp00-01 (one 16-bit copy; A is then reloaded as the high byte, so A, N and Z are the original's; C is the doubled phase's bit 7, kept by the 16-bit run) and the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled phase, C its bit 7.
JumpByPhaseKeepingPoint16CB61D:
    .a8
    .i8
    lda #$01
    sta PlayerKeepsLastPoint
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda JumpByPhaseKeepingPoint16CB61DPhases,y
    sta <zTemp00                ; the handler's address, one word (a pointer in zero page)
    sep #$20
    .a8
    lda <zTemp01                ; A the handler's high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @disc load scene 27
; @disc code JumpByPhaseKeepingPoint072C35DPhases 70:BB74 5 map=4000:69,6000:6A pick=BBD9:RaiseColumn072C,BC95:DissolveFall072C
; @disc load scene 33
; @disc code JumpByPhaseKeepingPoint088B482Phases 70:B499 5 map=4000:69,6000:6A
; @disc load scene 45
; @disc code JumpByPhaseKeepingPoint0B4C4DBPhases 70:BCF2 6 map=4000:69,6000:6A pick=BD22:ListSoundThenTurnLeap0B4C,BDE5:FallListThenRest0B4C
; @disc load scene 51
; @disc code JumpByPhaseKeepingPoint0CAC032Phases 70:B849 8 map=4000:69,6000:6A pick=B859:ListThenStep0CAC_059,B99C:AimUpUntilTop0CAC,B9E1:FallThenBecome2E_0CAC
; @disc load scene 84
; @disc code JumpByPhaseKeepingPoint16CB61DPhases 70:B634 4 map=4000:69,6000:6A
