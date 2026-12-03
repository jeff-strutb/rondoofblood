; Original asm/rondo/object/stage_reveal_c.s converted for the SA-1: the hidden object of twenty-one stage overlays ("nothing is known to reach it"):
; each overlay's eight routines: the state dispatch (RunRevealObject), the first state (StartRevealObject), the wait for a condition
; (WaitRevealCondition), the condition dispatch (TestRevealCondition), the three conditions (RevealWhenPlayerState2 / Frame47 / State0) and the
; rise (RiseThenBecomeKind). Conventions: snes/game/player_input.s's head.
; The overlay's tables are read from the disc with @disc where a scene loads the program; for the seven programs nothing loads
; (032A, 044A, 123B, 143A, 1A3B, 1CFB are in bank $74's other group) the same bytes of the disc are written out after the overlay's routines.
; The record table of each overlay lies at the start of that overlay's own WaitRevealCondition code in the original: its eight bytes are those bytes.

.p816
.include "state.inc"
.include "slot.inc"

.export RunRevealObject025A
.export StartRevealObject025A
.export WaitRevealCondition025A
.export TestRevealCondition025A
.export RevealWhenPlayerState2025A
.export RevealWhenPlayerFrame47025A
.export RevealWhenPlayerState0025A
.export RiseThenBecomeKind025A
.export RunRevealObject032A
.export StartRevealObject032A
.export WaitRevealCondition032A
.export TestRevealCondition032A
.export RevealWhenPlayerState2032A
.export RevealWhenPlayerFrame47032A
.export RevealWhenPlayerState0032A
.export RiseThenBecomeKind032A
.export RunRevealObject044A
.export StartRevealObject044A
.export WaitRevealCondition044A
.export TestRevealCondition044A
.export RevealWhenPlayerState2044A
.export RevealWhenPlayerFrame47044A
.export RevealWhenPlayerState0044A
.export RiseThenBecomeKind044A
.export RunRevealObject051A
.export StartRevealObject051A
.export WaitRevealCondition051A
.export TestRevealCondition051A
.export RevealWhenPlayerState2051A
.export RevealWhenPlayerFrame47051A
.export RevealWhenPlayerState0051A
.export RiseThenBecomeKind051A
.export RunRevealObject05CA
.export StartRevealObject05CA
.export WaitRevealCondition05CA
.export TestRevealCondition05CA
.export RevealWhenPlayerState205CA
.export RevealWhenPlayerFrame4705CA
.export RevealWhenPlayerState005CA
.export RiseThenBecomeKind05CA
.export RunRevealObject072A
.export StartRevealObject072A
.export WaitRevealCondition072A
.export TestRevealCondition072A
.export RevealWhenPlayerState2072A
.export RevealWhenPlayerFrame47072A
.export RevealWhenPlayerState0072A
.export RiseThenBecomeKind072A
.export RunRevealObject088C
.export StartRevealObject088C
.export WaitRevealCondition088C
.export TestRevealCondition088C
.export RevealWhenPlayerState2088C
.export RevealWhenPlayerFrame47088C
.export RevealWhenPlayerState0088C
.export RiseThenBecomeKind088C
.export RunRevealObject0BFA
.export StartRevealObject0BFA
.export WaitRevealCondition0BFA
.export TestRevealCondition0BFA
.export RevealWhenPlayerState20BFA
.export RevealWhenPlayerFrame470BFA
.export RevealWhenPlayerState00BFA
.export RiseThenBecomeKind0BFA
.export RunRevealObject0CAA
.export StartRevealObject0CAA
.export WaitRevealCondition0CAA
.export TestRevealCondition0CAA
.export RevealWhenPlayerState20CAA
.export RevealWhenPlayerFrame470CAA
.export RevealWhenPlayerState00CAA
.export RiseThenBecomeKind0CAA
.export RunRevealObject0F6A
.export StartRevealObject0F6A
.export WaitRevealCondition0F6A
.export TestRevealCondition0F6A
.export RevealWhenPlayerState20F6A
.export RevealWhenPlayerFrame470F6A
.export RevealWhenPlayerState00F6A
.export RiseThenBecomeKind0F6A
.export RunRevealObject101A
.export StartRevealObject101A
.export WaitRevealCondition101A
.export TestRevealCondition101A
.export RevealWhenPlayerState2101A
.export RevealWhenPlayerFrame47101A
.export RevealWhenPlayerState0101A
.export RiseThenBecomeKind101A
.export RunRevealObject10CA
.export StartRevealObject10CA
.export WaitRevealCondition10CA
.export TestRevealCondition10CA
.export RevealWhenPlayerState210CA
.export RevealWhenPlayerFrame4710CA
.export RevealWhenPlayerState010CA
.export RiseThenBecomeKind10CA
.export RunRevealObject117A
.export StartRevealObject117A
.export WaitRevealCondition117A
.export TestRevealCondition117A
.export RevealWhenPlayerState2117A
.export RevealWhenPlayerFrame47117A
.export RevealWhenPlayerState0117A
.export RiseThenBecomeKind117A
.export RunRevealObject123B
.export StartRevealObject123B
.export WaitRevealCondition123B
.export TestRevealCondition123B
.export RevealWhenPlayerState2123B
.export RevealWhenPlayerFrame47123B
.export RevealWhenPlayerState0123B
.export RiseThenBecomeKind123B
.export RunRevealObject12EA
.export StartRevealObject12EA
.export WaitRevealCondition12EA
.export TestRevealCondition12EA
.export RevealWhenPlayerState212EA
.export RevealWhenPlayerFrame4712EA
.export RevealWhenPlayerState012EA
.export RiseThenBecomeKind12EA
.export RunRevealObject143A
.export StartRevealObject143A
.export WaitRevealCondition143A
.export TestRevealCondition143A
.export RevealWhenPlayerState2143A
.export RevealWhenPlayerFrame47143A
.export RevealWhenPlayerState0143A
.export RiseThenBecomeKind143A
.export RunRevealObject161A
.export StartRevealObject161A
.export WaitRevealCondition161A
.export TestRevealCondition161A
.export RevealWhenPlayerState2161A
.export RevealWhenPlayerFrame47161A
.export RevealWhenPlayerState0161A
.export RiseThenBecomeKind161A
.export RunRevealObject16CA
.export StartRevealObject16CA
.export WaitRevealCondition16CA
.export TestRevealCondition16CA
.export RevealWhenPlayerState216CA
.export RevealWhenPlayerFrame4716CA
.export RevealWhenPlayerState016CA
.export RiseThenBecomeKind16CA
.export RunRevealObject18DA
.export StartRevealObject18DA
.export WaitRevealCondition18DA
.export TestRevealCondition18DA
.export RevealWhenPlayerState218DA
.export RevealWhenPlayerFrame4718DA
.export RevealWhenPlayerState018DA
.export RiseThenBecomeKind18DA
.export RunRevealObject1A3B
.export StartRevealObject1A3B
.export WaitRevealCondition1A3B
.export TestRevealCondition1A3B
.export RevealWhenPlayerState21A3B
.export RevealWhenPlayerFrame471A3B
.export RevealWhenPlayerState01A3B
.export RiseThenBecomeKind1A3B
.export RunRevealObject1CFB
.export StartRevealObject1CFB
.export WaitRevealCondition1CFB
.export TestRevealCondition1CFB
.export RevealWhenPlayerState21CFB
.export RevealWhenPlayerFrame471CFB
.export RevealWhenPlayerState01CFB
.export RiseThenBecomeKind1CFB

.segment "CODE"
.a8
.i8


; @original RunRevealObject025A 70:AD6C
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 00's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 16 18
; @disc code RevealStates025A 70:AD7E 3 pick=AD84:StartRevealObject025A,ADC9:WaitRevealCondition025A,AE6C:RiseThenBecomeKind025A
; @disc bytes RevealRecords025A 70:ADC1 8
; @disc code RevealTests025A 70:AE1A 5 pick=AE24:RevealWhenPlayerState2025A,AE3E:RevealWhenPlayerFrame47025A,AE56:RevealWhenPlayerState0025A
; @disc bytes RevealList025A 70:AE91 10
RunRevealObject025A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates025A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject025A 70:AD84
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 00's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject025A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords025A,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords025A+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords025A+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords025A+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords025A+2,y
    sta OBJ_VX+1,x
    lda RevealRecords025A+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition025A 70:ADC9
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 00's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition025A:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition025A_at0
    cmp #$05
    bcs WaitRevealCondition025A_at0
    jsr TestRevealCondition025A
    bcc WaitRevealCondition025A_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition025A_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition025A 70:AE08
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 00's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition025A:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests025A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2025A 70:AE24
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 00's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2025A:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2025A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2025A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2025A_at1
    sec
    rts
RevealWhenPlayerState2025A_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47025A 70:AE3E
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 00's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47025A:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47025A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47025A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2025A_at1
    sec
    rts


; @original RevealWhenPlayerState0025A 70:AE56
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 00's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0025A:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0025A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0025A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2025A_at1
    sec
    rts


; @original RiseThenBecomeKind025A 70:AE6C
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 00's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind025A:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind025A_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind025A_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind025A_at1
    rep #$20
.a16
    lda #.loword(RevealList025A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind025A_at1:
    rts


; @original RunRevealObject032A 74:AE3E
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RunRevealObject032A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates032A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject032A 74:AE56
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject032A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords032A,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords032A+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords032A+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords032A+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords032A+2,y
    sta OBJ_VX+1,x
    lda RevealRecords032A+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition032A 74:AE93
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition032A:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition032A_at0
    cmp #$05
    bcs WaitRevealCondition032A_at0
    jsr TestRevealCondition032A
    bcc WaitRevealCondition032A_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition032A_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition032A 74:AED2
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition032A:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests032A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2032A 74:AEEE
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2032A:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2032A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2032A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2032A_at1
    sec
    rts
RevealWhenPlayerState2032A_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47032A 74:AF08
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47032A:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47032A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47032A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2032A_at1
    sec
    rts


; @original RevealWhenPlayerState0032A 74:AF20
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0032A:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0032A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0032A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2032A_at1
    sec
    rts


; @original RiseThenBecomeKind032A 74:AF36
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind032A:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind032A_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind032A_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind032A_at1
    rep #$20
.a16
    lda #.loword(RevealList032A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind032A_at1:
    rts


; The tables of 032A ($AE50-): this program is one nothing loads, so they are the disc's bytes written out here (rows of the original, at disc sector 0329 on)
RevealStates032A:
    .addr StartRevealObject032A, WaitRevealCondition032A, RiseThenBecomeKind032A
RevealRecords032A:
    .byte $9E, $90, $3A, $BD, $B0, $33, $F0, $33
RevealTests032A:
    .addr RevealWhenPlayerState2032A, RevealWhenPlayerFrame47032A, RevealWhenPlayerState0032A, RevealWhenPlayerState2032A, RevealWhenPlayerState2032A
RevealList032A:
    .byte $02, $06, $02, $07, $02, $08, $02, $07, $00, $03

; @original RunRevealObject044A 74:AE72
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RunRevealObject044A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates044A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject044A 74:AE8A
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject044A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords044A,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords044A+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords044A+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords044A+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords044A+2,y
    sta OBJ_VX+1,x
    lda RevealRecords044A+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition044A 74:AEC7
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition044A:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition044A_at0
    cmp #$05
    bcs WaitRevealCondition044A_at0
    jsr TestRevealCondition044A
    bcc WaitRevealCondition044A_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition044A_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition044A 74:AF06
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition044A:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests044A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2044A 74:AF22
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2044A:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2044A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2044A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2044A_at1
    sec
    rts
RevealWhenPlayerState2044A_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47044A 74:AF3C
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47044A:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47044A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47044A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2044A_at1
    sec
    rts


; @original RevealWhenPlayerState0044A 74:AF54
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0044A:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0044A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0044A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2044A_at1
    sec
    rts


; @original RiseThenBecomeKind044A 74:AF6A
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind044A:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind044A_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind044A_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind044A_at1
    rep #$20
.a16
    lda #.loword(RevealList044A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind044A_at1:
    rts


; The tables of 044A ($AE84-): this program is one nothing loads, so they are the disc's bytes written out here (rows of the original, at disc sector 0449 on)
RevealStates044A:
    .addr StartRevealObject044A, WaitRevealCondition044A, RiseThenBecomeKind044A
RevealRecords044A:
    .byte $9E, $90, $3A, $BD, $B0, $33, $F0, $33
RevealTests044A:
    .addr RevealWhenPlayerState2044A, RevealWhenPlayerFrame47044A, RevealWhenPlayerState0044A, RevealWhenPlayerState2044A, RevealWhenPlayerState2044A
RevealList044A:
    .byte $02, $06, $02, $07, $02, $08, $02, $07, $00, $02

; @original RunRevealObject051A 70:AE9F
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 02's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 19 21
; @disc code RevealStates051A 70:AEB1 3 pick=AEB7:StartRevealObject051A,AEF4:WaitRevealCondition051A,AF97:RiseThenBecomeKind051A
; @disc bytes RevealRecords051A 70:AEF4 8
; @disc code RevealTests051A 70:AF45 5 pick=AF4F:RevealWhenPlayerState2051A,AF69:RevealWhenPlayerFrame47051A,AF81:RevealWhenPlayerState0051A
; @disc bytes RevealList051A 70:AFBC 10
RunRevealObject051A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates051A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject051A 70:AEB7
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 02's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject051A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords051A,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords051A+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords051A+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords051A+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords051A+2,y
    sta OBJ_VX+1,x
    lda RevealRecords051A+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition051A 70:AEF4
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 02's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition051A:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition051A_at0
    cmp #$05
    bcs WaitRevealCondition051A_at0
    jsr TestRevealCondition051A
    bcc WaitRevealCondition051A_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition051A_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition051A 70:AF33
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 02's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition051A:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests051A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2051A 70:AF4F
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 02's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2051A:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2051A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2051A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2051A_at1
    sec
    rts
RevealWhenPlayerState2051A_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47051A 70:AF69
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 02's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47051A:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47051A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47051A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2051A_at1
    sec
    rts


; @original RevealWhenPlayerState0051A 70:AF81
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 02's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0051A:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0051A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0051A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2051A_at1
    sec
    rts


; @original RiseThenBecomeKind051A 70:AF97
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 02's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind051A:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind051A_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind051A_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind051A_at1
    rep #$20
.a16
    lda #.loword(RevealList051A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind051A_at1:
    rts


; @original RunRevealObject05CA 70:AD3A
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 02's
; overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 22 24
; @disc code RevealStates05CA 70:AD4C 3 pick=AD52:StartRevealObject05CA,AD8F:WaitRevealCondition05CA,AE32:RiseThenBecomeKind05CA
; @disc bytes RevealRecords05CA 70:AD8F 8
; @disc code RevealTests05CA 70:ADE0 5 pick=ADEA:RevealWhenPlayerState205CA,AE04:RevealWhenPlayerFrame4705CA,AE1C:RevealWhenPlayerState005CA
; @disc bytes RevealList05CA 70:AE57 10
RunRevealObject05CA:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates05CA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject05CA 70:AD52
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 02's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject05CA:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords05CA,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords05CA+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords05CA+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords05CA+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords05CA+2,y
    sta OBJ_VX+1,x
    lda RevealRecords05CA+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition05CA 70:AD8F
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 02's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition05CA:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition05CA_at0
    cmp #$05
    bcs WaitRevealCondition05CA_at0
    jsr TestRevealCondition05CA
    bcc WaitRevealCondition05CA_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition05CA_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition05CA 70:ADCE
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 02's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition05CA:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests05CA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState205CA 70:ADEA
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 02's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState205CA:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState205CA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState205CA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState205CA_at1
    sec
    rts
RevealWhenPlayerState205CA_at1:
    clc
    rts


; @original RevealWhenPlayerFrame4705CA 70:AE04
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 02's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame4705CA:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame4705CA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame4705CA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState205CA_at1
    sec
    rts


; @original RevealWhenPlayerState005CA 70:AE1C
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 02's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState005CA:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState005CA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState005CA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState205CA_at1
    sec
    rts


; @original RiseThenBecomeKind05CA 70:AE32
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 02's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind05CA:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind05CA_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind05CA_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind05CA_at1
    rep #$20
.a16
    lda #.loword(RevealList05CA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind05CA_at1:
    rts


; @original RunRevealObject072A 70:AD6E
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 03's
; overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 25 27
; @disc code RevealStates072A 70:AD80 3 pick=AD86:StartRevealObject072A,ADC3:WaitRevealCondition072A,AE66:RiseThenBecomeKind072A
; @disc bytes RevealRecords072A 70:ADC3 8
; @disc code RevealTests072A 70:AE14 5 pick=AE1E:RevealWhenPlayerState2072A,AE38:RevealWhenPlayerFrame47072A,AE50:RevealWhenPlayerState0072A
; @disc bytes RevealList072A 70:AE8B 10
RunRevealObject072A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates072A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject072A 70:AD86
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 03's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject072A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords072A,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords072A+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords072A+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords072A+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords072A+2,y
    sta OBJ_VX+1,x
    lda RevealRecords072A+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition072A 70:ADC3
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 03's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition072A:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition072A_at0
    cmp #$05
    bcs WaitRevealCondition072A_at0
    jsr TestRevealCondition072A
    bcc WaitRevealCondition072A_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition072A_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition072A 70:AE02
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 03's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition072A:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests072A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2072A 70:AE1E
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 03's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2072A:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2072A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2072A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2072A_at1
    sec
    rts
RevealWhenPlayerState2072A_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47072A 70:AE38
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 03's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47072A:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47072A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47072A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2072A_at1
    sec
    rts


; @original RevealWhenPlayerState0072A 70:AE50
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 03's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0072A:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0072A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0072A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2072A_at1
    sec
    rts


; @original RiseThenBecomeKind072A 70:AE66
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 03's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind072A:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind072A_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind072A_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind072A_at1
    rep #$20
.a16
    lda #.loword(RevealList072A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind072A_at1:
    rts


; @original RunRevealObject088C 70:BEA5
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 04's
; overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 31 33
; @disc code RevealStates088C 70:BEB7 3 pick=BEBD:StartRevealObject088C,BEFA:WaitRevealCondition088C,BF9D:RiseThenBecomeKind088C
; @disc bytes RevealRecords088C 70:BEFA 8
; @disc code RevealTests088C 70:BF4B 5 pick=BF55:RevealWhenPlayerState2088C,BF6F:RevealWhenPlayerFrame47088C,BF87:RevealWhenPlayerState0088C
; @disc bytes RevealList088C 70:BFC2 10
RunRevealObject088C:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates088C,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject088C 70:BEBD
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 04's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject088C:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords088C,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords088C+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords088C+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords088C+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords088C+2,y
    sta OBJ_VX+1,x
    lda RevealRecords088C+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition088C 70:BEFA
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 04's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition088C:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition088C_at0
    cmp #$05
    bcs WaitRevealCondition088C_at0
    jsr TestRevealCondition088C
    bcc WaitRevealCondition088C_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition088C_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition088C 70:BF39
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 04's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition088C:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests088C,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2088C 70:BF55
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 04's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2088C:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2088C_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2088C_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2088C_at1
    sec
    rts
RevealWhenPlayerState2088C_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47088C 70:BF6F
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 04's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47088C:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47088C_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47088C_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2088C_at1
    sec
    rts


; @original RevealWhenPlayerState0088C 70:BF87
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 04's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0088C:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0088C_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0088C_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2088C_at1
    sec
    rts


; @original RiseThenBecomeKind088C 70:BF9D
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 04's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind088C:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind088C_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind088C_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind088C_at1
    rep #$20
.a16
    lda #.loword(RevealList088C)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind088C_at1:
    rts


; @original RunRevealObject0BFA 70:AF10
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 07's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 46 48
; @disc code RevealStates0BFA 70:AF22 3 pick=AF28:StartRevealObject0BFA,AF65:WaitRevealCondition0BFA,B008:RiseThenBecomeKind0BFA
; @disc bytes RevealRecords0BFA 70:AF65 8
; @disc code RevealTests0BFA 70:AFB6 5 pick=AFC0:RevealWhenPlayerState20BFA,AFDA:RevealWhenPlayerFrame470BFA,AFF2:RevealWhenPlayerState00BFA
; @disc bytes RevealList0BFA 70:B02D 10
RunRevealObject0BFA:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates0BFA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject0BFA 70:AF28
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 07's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject0BFA:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords0BFA,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords0BFA+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords0BFA+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords0BFA+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords0BFA+2,y
    sta OBJ_VX+1,x
    lda RevealRecords0BFA+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition0BFA 70:AF65
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 07's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition0BFA:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition0BFA_at0
    cmp #$05
    bcs WaitRevealCondition0BFA_at0
    jsr TestRevealCondition0BFA
    bcc WaitRevealCondition0BFA_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition0BFA_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition0BFA 70:AFA4
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 07's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition0BFA:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests0BFA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState20BFA 70:AFC0
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 07's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState20BFA:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState20BFA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState20BFA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20BFA_at1
    sec
    rts
RevealWhenPlayerState20BFA_at1:
    clc
    rts


; @original RevealWhenPlayerFrame470BFA 70:AFDA
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 07's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame470BFA:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame470BFA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame470BFA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20BFA_at1
    sec
    rts


; @original RevealWhenPlayerState00BFA 70:AFF2
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 07's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2. Its
; last SEC and RTS are ReturnCarrySet0BFB, which it runs into.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState00BFA:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState00BFA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState00BFA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState20BFA_at1


; @original RiseThenBecomeKind0BFA 70:B008
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 07's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind0BFA:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind0BFA_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind0BFA_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind0BFA_at1
    rep #$20
.a16
    lda #.loword(RevealList0BFA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind0BFA_at1:
    rts


; @original RunRevealObject0CAA 70:AD76
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 07's
; overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 49 51
; @disc code RevealStates0CAA 70:AD88 3 pick=AD8E:StartRevealObject0CAA,ADCB:WaitRevealCondition0CAA,AE6E:RiseThenBecomeKind0CAA
; @disc bytes RevealRecords0CAA 70:ADCB 8
; @disc code RevealTests0CAA 70:AE1C 5 pick=AE26:RevealWhenPlayerState20CAA,AE40:RevealWhenPlayerFrame470CAA,AE58:RevealWhenPlayerState00CAA
; @disc bytes RevealList0CAA 70:AE93 10
RunRevealObject0CAA:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates0CAA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject0CAA 70:AD8E
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 07's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject0CAA:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords0CAA,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords0CAA+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords0CAA+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords0CAA+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords0CAA+2,y
    sta OBJ_VX+1,x
    lda RevealRecords0CAA+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition0CAA 70:ADCB
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 07's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition0CAA:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition0CAA_at0
    cmp #$05
    bcs WaitRevealCondition0CAA_at0
    jsr TestRevealCondition0CAA
    bcc WaitRevealCondition0CAA_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition0CAA_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition0CAA 70:AE0A
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 07's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition0CAA:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests0CAA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState20CAA 70:AE26
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 07's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState20CAA:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState20CAA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState20CAA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20CAA_at1
    sec
    rts
RevealWhenPlayerState20CAA_at1:
    clc
    rts


; @original RevealWhenPlayerFrame470CAA 70:AE40
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 07's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame470CAA:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame470CAA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame470CAA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20CAA_at1
    sec
    rts


; @original RevealWhenPlayerState00CAA 70:AE58
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 07's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState00CAA:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState00CAA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState00CAA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState20CAA_at1
    sec
    rts


; @original RiseThenBecomeKind0CAA 70:AE6E
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 07's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind0CAA:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind0CAA_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind0CAA_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind0CAA_at1
    rep #$20
.a16
    lda #.loword(RevealList0CAA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind0CAA_at1:
    rts


; @original RunRevealObject0F6A 70:AC96
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 09's
; overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 61 63
; @disc code RevealStates0F6A 70:ACA8 3 pick=ACAE:StartRevealObject0F6A,ACEB:WaitRevealCondition0F6A,AD8E:RiseThenBecomeKind0F6A
; @disc bytes RevealRecords0F6A 70:ACEB 8
; @disc code RevealTests0F6A 70:AD3C 5 pick=AD46:RevealWhenPlayerState20F6A,AD60:RevealWhenPlayerFrame470F6A,AD78:RevealWhenPlayerState00F6A
; @disc bytes RevealList0F6A 70:ADB3 10
RunRevealObject0F6A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates0F6A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject0F6A 70:ACAE
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 09's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject0F6A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords0F6A,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords0F6A+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords0F6A+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords0F6A+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords0F6A+2,y
    sta OBJ_VX+1,x
    lda RevealRecords0F6A+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition0F6A 70:ACEB
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 09's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition0F6A:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition0F6A_at0
    cmp #$05
    bcs WaitRevealCondition0F6A_at0
    jsr TestRevealCondition0F6A
    bcc WaitRevealCondition0F6A_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition0F6A_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition0F6A 70:AD2A
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 09's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition0F6A:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests0F6A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState20F6A 70:AD46
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 09's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState20F6A:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState20F6A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState20F6A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20F6A_at1
    sec
    rts
RevealWhenPlayerState20F6A_at1:
    clc
    rts


; @original RevealWhenPlayerFrame470F6A 70:AD60
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 09's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame470F6A:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame470F6A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame470F6A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20F6A_at1
    sec
    rts


; @original RevealWhenPlayerState00F6A 70:AD78
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 09's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState00F6A:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState00F6A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState00F6A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState20F6A_at1
    sec
    rts


; @original RiseThenBecomeKind0F6A 70:AD8E
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 09's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind0F6A:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind0F6A_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind0F6A_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind0F6A_at1
    rep #$20
.a16
    lda #.loword(RevealList0F6A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind0F6A_at1:
    rts


; @original RunRevealObject101A 70:AEF0
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0A's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 64 66
; @disc code RevealStates101A 70:AF02 3 pick=AF08:StartRevealObject101A,AF45:WaitRevealCondition101A,AFE8:RiseThenBecomeKind101A
; @disc bytes RevealRecords101A 70:AF45 8
; @disc code RevealTests101A 70:AF96 5 pick=AFA0:RevealWhenPlayerState2101A,AFBA:RevealWhenPlayerFrame47101A,AFD2:RevealWhenPlayerState0101A
; @disc bytes RevealList101A 70:B00D 10
RunRevealObject101A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates101A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject101A 70:AF08
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0A's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject101A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords101A,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords101A+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords101A+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords101A+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords101A+2,y
    sta OBJ_VX+1,x
    lda RevealRecords101A+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition101A 70:AF45
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 0A's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition101A:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition101A_at0
    cmp #$05
    bcs WaitRevealCondition101A_at0
    jsr TestRevealCondition101A
    bcc WaitRevealCondition101A_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition101A_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition101A 70:AF84
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 0A's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition101A:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests101A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2101A 70:AFA0
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0A's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2101A:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2101A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2101A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2101A_at1
    sec
    rts
RevealWhenPlayerState2101A_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47101A 70:AFBA
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 0A's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47101A:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47101A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47101A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2101A_at1
    sec
    rts


; @original RevealWhenPlayerState0101A 70:AFD2
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0A's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0101A:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0101A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0101A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2101A_at1
    sec
    rts


; @original RiseThenBecomeKind101A 70:AFE8
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0A's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind101A:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind101A_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind101A_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind101A_at1
    rep #$20
.a16
    lda #.loword(RevealList101A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind101A_at1:
    rts


; @original RunRevealObject10CA 70:ADCD
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 0A's
; overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 67 69
; @disc code RevealStates10CA 70:ADDF 3 pick=ADE5:StartRevealObject10CA,AE22:WaitRevealCondition10CA,AEC5:RiseThenBecomeKind10CA
; @disc bytes RevealRecords10CA 70:AE22 8
; @disc code RevealTests10CA 70:AE73 5 pick=AE7D:RevealWhenPlayerState210CA,AE97:RevealWhenPlayerFrame4710CA,AEAF:RevealWhenPlayerState010CA
; @disc bytes RevealList10CA 70:AEEA 10
RunRevealObject10CA:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates10CA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject10CA 70:ADE5
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 0A's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject10CA:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords10CA,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords10CA+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords10CA+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords10CA+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords10CA+2,y
    sta OBJ_VX+1,x
    lda RevealRecords10CA+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition10CA 70:AE22
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 0A's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition10CA:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition10CA_at0
    cmp #$05
    bcs WaitRevealCondition10CA_at0
    jsr TestRevealCondition10CA
    bcc WaitRevealCondition10CA_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition10CA_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition10CA 70:AE61
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 0A's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition10CA:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests10CA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState210CA 70:AE7D
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 0A's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState210CA:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState210CA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState210CA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState210CA_at1
    sec
    rts
RevealWhenPlayerState210CA_at1:
    clc
    rts


; @original RevealWhenPlayerFrame4710CA 70:AE97
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 0A's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame4710CA:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame4710CA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame4710CA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState210CA_at1
    sec
    rts


; @original RevealWhenPlayerState010CA 70:AEAF
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 0A's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState010CA:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState010CA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState010CA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState210CA_at1
    sec
    rts


; @original RiseThenBecomeKind10CA 70:AEC5
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 0A's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind10CA:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind10CA_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind10CA_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind10CA_at1
    rep #$20
.a16
    lda #.loword(RevealList10CA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind10CA_at1:
    rts


; @original RunRevealObject117A 70:AF4C
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0B's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 70 72
; @disc code RevealStates117A 70:AF5E 3 pick=AF64:StartRevealObject117A,AFA1:WaitRevealCondition117A,B044:RiseThenBecomeKind117A
; @disc bytes RevealRecords117A 70:AFA1 8
; @disc code RevealTests117A 70:AFF2 5 pick=AFFC:RevealWhenPlayerState2117A,B016:RevealWhenPlayerFrame47117A,B02E:RevealWhenPlayerState0117A
; @disc bytes RevealList117A 70:B069 10
RunRevealObject117A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates117A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject117A 70:AF64
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0B's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject117A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords117A,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords117A+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords117A+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords117A+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords117A+2,y
    sta OBJ_VX+1,x
    lda RevealRecords117A+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition117A 70:AFA1
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 0B's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition117A:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition117A_at0
    cmp #$05
    bcs WaitRevealCondition117A_at0
    jsr TestRevealCondition117A
    bcc WaitRevealCondition117A_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition117A_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition117A 70:AFE0
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 0B's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition117A:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests117A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2117A 70:AFFC
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0B's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2117A:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2117A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2117A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2117A_at1
    sec
    rts
RevealWhenPlayerState2117A_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47117A 70:B016
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 0B's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47117A:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47117A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47117A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2117A_at1
    sec
    rts


; @original RevealWhenPlayerState0117A 70:B02E
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0B's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0117A:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0117A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0117A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2117A_at1
    sec
    rts


; @original RiseThenBecomeKind117A 70:B044
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0B's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind117A:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind117A_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind117A_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind117A_at1
    rep #$20
.a16
    lda #.loword(RevealList117A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind117A_at1:
    rts


; @original RunRevealObject123B 74:B070
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RunRevealObject123B:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates123B,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject123B 74:B088
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject123B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords123B,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords123B+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords123B+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords123B+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords123B+2,y
    sta OBJ_VX+1,x
    lda RevealRecords123B+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition123B 74:B0C5
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition123B:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition123B_at0
    cmp #$05
    bcs WaitRevealCondition123B_at0
    jsr TestRevealCondition123B
    bcc WaitRevealCondition123B_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition123B_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition123B 74:B104
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition123B:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests123B,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2123B 74:B120
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2123B:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2123B_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2123B_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2123B_at1
    sec
    rts
RevealWhenPlayerState2123B_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47123B 74:B13A
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47123B:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47123B_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47123B_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2123B_at1
    sec
    rts


; @original RevealWhenPlayerState0123B 74:B152
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0123B:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0123B_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0123B_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2123B_at1
    sec
    rts


; @original RiseThenBecomeKind123B 74:B168
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind123B:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind123B_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind123B_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind123B_at1
    rep #$20
.a16
    lda #.loword(RevealList123B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind123B_at1:
    rts


; The tables of 123B ($B082-): this program is one nothing loads, so they are the disc's bytes written out here (rows of the original, at disc sector 1239 on)
RevealStates123B:
    .addr StartRevealObject123B, WaitRevealCondition123B, RiseThenBecomeKind123B
RevealRecords123B:
    .byte $9E, $90, $3A, $BD, $B0, $33, $F0, $33
RevealTests123B:
    .addr RevealWhenPlayerState2123B, RevealWhenPlayerFrame47123B, RevealWhenPlayerState0123B, RevealWhenPlayerState2123B, RevealWhenPlayerState2123B
RevealList123B:
    .byte $02, $06, $02, $07, $02, $08, $02, $07, $00, $01

; @original RunRevealObject12EA 74:AD33
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0C's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 73 75
; @disc code RevealStates12EA 74:AD45 3 pick=AD4B:StartRevealObject12EA,AD88:WaitRevealCondition12EA,AE2B:RiseThenBecomeKind12EA
; @disc bytes RevealRecords12EA 74:AD88 8
; @disc code RevealTests12EA 74:ADD9 5 pick=ADE3:RevealWhenPlayerState212EA,ADFD:RevealWhenPlayerFrame4712EA,AE15:RevealWhenPlayerState012EA
; @disc bytes RevealList12EA 74:AE50 10
RunRevealObject12EA:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates12EA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject12EA 74:AD4B
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0C's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject12EA:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords12EA,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords12EA+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords12EA+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords12EA+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords12EA+2,y
    sta OBJ_VX+1,x
    lda RevealRecords12EA+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition12EA 74:AD88
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 0C's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition12EA:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition12EA_at0
    cmp #$05
    bcs WaitRevealCondition12EA_at0
    jsr TestRevealCondition12EA
    bcc WaitRevealCondition12EA_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition12EA_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition12EA 74:ADC7
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 0C's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition12EA:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests12EA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState212EA 74:ADE3
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0C's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState212EA:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState212EA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState212EA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState212EA_at1
    sec
    rts
RevealWhenPlayerState212EA_at1:
    clc
    rts


; @original RevealWhenPlayerFrame4712EA 74:ADFD
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 0C's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame4712EA:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame4712EA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame4712EA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState212EA_at1
    sec
    rts


; @original RevealWhenPlayerState012EA 74:AE15
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0C's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState012EA:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState012EA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState012EA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState212EA_at1
    sec
    rts


; @original RiseThenBecomeKind12EA 74:AE2B
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0C's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind12EA:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind12EA_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind12EA_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind12EA_at1
    rep #$20
.a16
    lda #.loword(RevealList12EA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind12EA_at1:
    rts


; @original RunRevealObject143A 74:AD63
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RunRevealObject143A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates143A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject143A 74:AD7B
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject143A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords143A,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords143A+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords143A+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords143A+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords143A+2,y
    sta OBJ_VX+1,x
    lda RevealRecords143A+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition143A 74:ADB8
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition143A:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition143A_at0
    cmp #$05
    bcs WaitRevealCondition143A_at0
    jsr TestRevealCondition143A
    bcc WaitRevealCondition143A_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition143A_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition143A 74:ADF7
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition143A:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests143A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2143A 74:AE13
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2143A:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2143A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2143A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2143A_at1
    sec
    rts
RevealWhenPlayerState2143A_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47143A 74:AE2D
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47143A:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47143A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47143A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2143A_at1
    sec
    rts


; @original RevealWhenPlayerState0143A 74:AE45
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0143A:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0143A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0143A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2143A_at1
    sec
    rts


; @original RiseThenBecomeKind143A 74:AE5B
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind143A:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind143A_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind143A_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind143A_at1
    rep #$20
.a16
    lda #.loword(RevealList143A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind143A_at1:
    rts


; The tables of 143A ($AD75-): this program is one nothing loads, so they are the disc's bytes written out here (rows of the original, at disc sector 1439 on)
RevealStates143A:
    .addr StartRevealObject143A, WaitRevealCondition143A, RiseThenBecomeKind143A
RevealRecords143A:
    .byte $9E, $90, $3A, $BD, $B0, $33, $F0, $33
RevealTests143A:
    .addr RevealWhenPlayerState2143A, RevealWhenPlayerFrame47143A, RevealWhenPlayerState0143A, RevealWhenPlayerState2143A, RevealWhenPlayerState2143A
RevealList143A:
    .byte $02, $06, $02, $07, $02, $08, $02, $07, $00, $01

; @original RunRevealObject161A 70:AF7C
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0E's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 79 81
; @disc code RevealStates161A 70:AF8E 3 pick=AF94:StartRevealObject161A,AFD1:WaitRevealCondition161A,B074:RiseThenBecomeKind161A
; @disc bytes RevealRecords161A 70:AFD1 8
; @disc code RevealTests161A 70:B022 5 pick=B02C:RevealWhenPlayerState2161A,B046:RevealWhenPlayerFrame47161A,B05E:RevealWhenPlayerState0161A
; @disc bytes RevealList161A 70:B099 10
RunRevealObject161A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates161A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject161A 70:AF94
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0E's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject161A:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords161A,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords161A+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords161A+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords161A+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords161A+2,y
    sta OBJ_VX+1,x
    lda RevealRecords161A+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition161A 70:AFD1
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 0E's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition161A:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition161A_at0
    cmp #$05
    bcs WaitRevealCondition161A_at0
    jsr TestRevealCondition161A
    bcc WaitRevealCondition161A_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition161A_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition161A 70:B010
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 0E's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition161A:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests161A,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState2161A 70:B02C
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0E's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2161A:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2161A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2161A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2161A_at1
    sec
    rts
RevealWhenPlayerState2161A_at1:
    clc
    rts


; @original RevealWhenPlayerFrame47161A 70:B046
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 0E's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47161A:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47161A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47161A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2161A_at1
    sec
    rts


; @original RevealWhenPlayerState0161A 70:B05E
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0E's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0161A:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState0161A_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0161A_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2161A_at1
    sec
    rts


; @original RiseThenBecomeKind161A 70:B074
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0E's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind161A:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind161A_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind161A_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind161A_at1
    rep #$20
.a16
    lda #.loword(RevealList161A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind161A_at1:
    rts


; @original RunRevealObject16CA 70:AD56
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 0E's
; overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 82 84
; @disc code RevealStates16CA 70:AD68 3 pick=AD6E:StartRevealObject16CA,ADAB:WaitRevealCondition16CA,AE4E:RiseThenBecomeKind16CA
; @disc bytes RevealRecords16CA 70:ADAB 8
; @disc code RevealTests16CA 70:ADFC 5 pick=AE06:RevealWhenPlayerState216CA,AE20:RevealWhenPlayerFrame4716CA,AE38:RevealWhenPlayerState016CA
; @disc bytes RevealList16CA 70:AE73 10
RunRevealObject16CA:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates16CA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject16CA 70:AD6E
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 0E's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject16CA:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords16CA,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords16CA+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords16CA+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords16CA+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords16CA+2,y
    sta OBJ_VX+1,x
    lda RevealRecords16CA+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition16CA 70:ADAB
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 0E's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition16CA:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition16CA_at0
    cmp #$05
    bcs WaitRevealCondition16CA_at0
    jsr TestRevealCondition16CA
    bcc WaitRevealCondition16CA_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition16CA_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition16CA 70:ADEA
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 0E's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition16CA:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests16CA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState216CA 70:AE06
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 0E's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState216CA:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState216CA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState216CA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState216CA_at1
    sec
    rts
RevealWhenPlayerState216CA_at1:
    clc
    rts


; @original RevealWhenPlayerFrame4716CA 70:AE20
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 0E's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame4716CA:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame4716CA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame4716CA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState216CA_at1
    sec
    rts


; @original RevealWhenPlayerState016CA 70:AE38
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 0E's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState016CA:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState016CA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState016CA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState216CA_at1
    sec
    rts


; @original RiseThenBecomeKind16CA 70:AE4E
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 0E's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind16CA:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind16CA_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind16CA_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind16CA_at1
    rep #$20
.a16
    lda #.loword(RevealList16CA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind16CA_at1:
    rts


; @original RunRevealObject18DA 70:AD5E
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 10's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
; @disc load scene 5 0 85 87
; @disc code RevealStates18DA 70:AD70 3 pick=AD76:StartRevealObject18DA,ADB3:WaitRevealCondition18DA,AE56:RiseThenBecomeKind18DA
; @disc bytes RevealRecords18DA 70:ADB3 8
; @disc code RevealTests18DA 70:AE04 5 pick=AE0E:RevealWhenPlayerState218DA,AE28:RevealWhenPlayerFrame4718DA,AE40:RevealWhenPlayerState018DA
; @disc bytes RevealList18DA 70:AE7B 10
RunRevealObject18DA:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates18DA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject18DA 70:AD76
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 10's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject18DA:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords18DA,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords18DA+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords18DA+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords18DA+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords18DA+2,y
    sta OBJ_VX+1,x
    lda RevealRecords18DA+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition18DA 70:ADB3
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 10's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition18DA:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition18DA_at0
    cmp #$05
    bcs WaitRevealCondition18DA_at0
    jsr TestRevealCondition18DA
    bcc WaitRevealCondition18DA_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition18DA_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition18DA 70:ADF2
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 10's overlay.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition18DA:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests18DA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState218DA 70:AE0E
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 10's overlay.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState218DA:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState218DA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState218DA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState218DA_at1
    sec
    rts
RevealWhenPlayerState218DA_at1:
    clc
    rts


; @original RevealWhenPlayerFrame4718DA 70:AE28
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 10's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame4718DA:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame4718DA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame4718DA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState218DA_at1
    sec
    rts


; @original RevealWhenPlayerState018DA 70:AE40
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 10's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState018DA:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState018DA_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState018DA_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState218DA_at1
    sec
    rts


; @original RiseThenBecomeKind18DA 70:AE56
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 10's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind18DA:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind18DA_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind18DA_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind18DA_at1
    rep #$20
.a16
    lda #.loword(RevealList18DA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind18DA_at1:
    rts


; @original RunRevealObject1A3B 74:B758
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RunRevealObject1A3B:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates1A3B,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject1A3B 74:B770
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject1A3B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords1A3B,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords1A3B+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords1A3B+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords1A3B+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords1A3B+2,y
    sta OBJ_VX+1,x
    lda RevealRecords1A3B+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition1A3B 74:B7AD
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place (CopyObjectPlaceBack), starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on.
; The hit is cleared every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlaceBack.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition1A3B:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition1A3B_at0
    cmp #$05
    bcs WaitRevealCondition1A3B_at0
    jsr TestRevealCondition1A3B
    bcc WaitRevealCondition1A3B_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition1A3B_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition1A3B 74:B7EA
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition1A3B:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests1A3B,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState21A3B 74:B806
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState21A3B:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState21A3B_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState21A3B_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState21A3B_at1
    sec
    rts
RevealWhenPlayerState21A3B_at1:
    clc
    rts


; @original RevealWhenPlayerFrame471A3B 74:B820
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame471A3B:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame471A3B_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame471A3B_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState21A3B_at1
    sec
    rts


; @original RevealWhenPlayerState01A3B 74:B838
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState01A3B:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState01A3B_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState01A3B_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState21A3B_at1
    sec
    rts


; @original RiseThenBecomeKind1A3B 74:B84E
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind1A3B:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind1A3B_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind1A3B_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind1A3B_at1
    rep #$20
.a16
    lda #.loword(RevealList1A3B)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind1A3B_at1:
    rts


; The tables of 1A3B ($B76A-): this program is one nothing loads, so they are the disc's bytes written out here (rows of the original, at disc sector 1A39 on)
RevealStates1A3B:
    .addr StartRevealObject1A3B, WaitRevealCondition1A3B, RiseThenBecomeKind1A3B
RevealRecords1A3B:
    .byte $9E, $90, $3A, $BD, $B0, $33, $F0, $31
RevealTests1A3B:
    .addr RevealWhenPlayerState21A3B, RevealWhenPlayerFrame471A3B, RevealWhenPlayerState01A3B, RevealWhenPlayerState21A3B, RevealWhenPlayerState21A3B
RevealList1A3B:
    .byte $02, $06, $02, $07, $02, $08, $02, $07, $00, $02

; @original RunRevealObject1CFB 74:B028
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RunRevealObject1CFB:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda RevealStates1CFB,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original StartRevealObject1CFB 74:B040
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; Only the high bytes of OBJ_VX and OBJ_VY are set from the record, and cleared after the move (the low bytes stay, as the original): 8-bit stores, the slot doubled in X (pushed and pulled back).
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
StartRevealObject1CFB:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda RevealRecords1CFB,y
    sta OBJ_HITBOX_HALF_W,x
    lda RevealRecords1CFB+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda RevealRecords1CFB+4,y
    sta OBJ_WORK_E,x
    lda RevealRecords1CFB+5,y
    sta OBJ_WORK_F,x
    phx
    txa
    asl a
    tax
    lda RevealRecords1CFB+2,y
    sta OBJ_VX+1,x
    lda RevealRecords1CFB+3,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    phx
    txa
    asl a
    tax
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    plx
    rts


; @original WaitRevealCondition1CFB 74:B07D
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition1CFB:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq WaitRevealCondition1CFB_at0
    cmp #$05
    bcs WaitRevealCondition1CFB_at0
    jsr TestRevealCondition1CFB
    bcc WaitRevealCondition1CFB_at0
    ldy OBJ_START_ARG-1,x
    CALL BitMaskFromIndex
    ora <zField91
    sta <zField91
    txa
    tay
    dey
    SXY_KEEP
    CALL VecCopyObjectPlace
    SXY_KEEP
    phx                         ; the speed word of the slot, X doubled
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$30
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
WaitRevealCondition1CFB_at0:
    stz OBJ_HIT_TAKEN,x
    rts


; @original TestRevealCondition1CFB 74:B0BC
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
TestRevealCondition1CFB:
.a8
.i8
    lda OBJ_START_ARG-1,x
    asl a
    tay
    rep #$20
.a16
    lda RevealTests1CFB,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)


; @original RevealWhenPlayerState21CFB 74:B0D8
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState21CFB:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState21CFB_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState21CFB_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState21CFB_at1
    sec
    rts
RevealWhenPlayerState21CFB_at1:
    clc
    rts


; @original RevealWhenPlayerFrame471CFB 74:B0F2
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame471CFB:
.a8
.i8
    lda OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame471CFB_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame471CFB_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState21CFB_at1
    sec
    rts


; @original RevealWhenPlayerState01CFB 74:B10A
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState01CFB:
.a8
.i8
    lda OBJ_STATE
    beq RevealWhenPlayerState01CFB_at0
    stz OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState01CFB_at0:
    inc OBJ_WORK_G,x
    lda OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState21CFB_at1
    sec
    rts


; @original RiseThenBecomeKind1CFB 74:B120
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RiseThenBecomeKind1CFB:
.a8
.i8
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne RiseThenBecomeKind1CFB_at0
    lda OBJ_WORK_E,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
RiseThenBecomeKind1CFB_at0:
    lda OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind1CFB_at1
    rep #$20
.a16
    lda #.loword(RevealList1CFB)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeKind1CFB_at1:
    rts


; The tables of 1CFB ($B03A-): this program is one nothing loads, so they are the disc's bytes written out here (rows of the original, at disc sector 1CF9 on)
RevealStates1CFB:
    .addr StartRevealObject1CFB, WaitRevealCondition1CFB, RiseThenBecomeKind1CFB
RevealRecords1CFB:
    .byte $9E, $90, $3A, $BD, $B0, $33, $F0, $33
RevealTests1CFB:
    .addr RevealWhenPlayerState21CFB, RevealWhenPlayerFrame471CFB, RevealWhenPlayerState01CFB, RevealWhenPlayerState21CFB, RevealWhenPlayerState21CFB
RevealList1CFB:
    .byte $02, $06, $02, $07, $02, $08, $02, $07, $00, $01
