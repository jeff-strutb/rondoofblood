; @routine 101A:6F0 RunRevealObject101A
; @run 70:AEF0
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0A's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates101A = $AF02 ; the routine for each state 0 to 2
RunRevealObject101A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates101A,y
    sta z:zTemp00
    lda a:RevealStates101A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 101A:708 StartRevealObject101A
; @run 70:AF08
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0A's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base at WaitRevealCondition (the records
; the argument selects lie past it), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
; reach it.
RevealRecords101A = $AF45 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject101A:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords101A,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords101A+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords101A+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords101A+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords101A+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords101A+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 101A:745 WaitRevealCondition101A
; @run 70:AF45
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
; starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
; frame. (Stage 0A's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
; reach it.
WaitRevealCondition101A:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition101A_at0
    cmp #$05
    bcs WaitRevealCondition101A_at0
    jsr TestRevealCondition101A
    bcc WaitRevealCondition101A_at0
    ldy a:OBJ_START_ARG-1,x
    jsr BitMaskFromIndex
    ora z:zField91
    sta z:zField91
    txa
    tay
    dey
    sxy
    jsr VecCopyObjectPlace
    sxy
    lda #$FF
    sta a:OBJ_VY_HI,x
    lda #$A0
    sta a:OBJ_VY_LO,x
    lda #$30
    sta a:OBJ_WORK_D,x
    lda a:OBJ_WORK_F,x
    sta a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
WaitRevealCondition101A_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 101A:784 TestRevealCondition101A
; @run 70:AF84
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 0A's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
RevealTests101A = $AF96 ; the test for each argument 0 to 4
TestRevealCondition101A:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests101A,y
    sta z:zTemp00
    lda a:RevealTests101A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 101A:7A0 RevealWhenPlayerState2101A
; @run 70:AFA0
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0A's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
RevealWhenPlayerState2101A:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2101A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2101A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2101A_at1
    sec
    rts
RevealWhenPlayerState2101A_at1:
    clc
    rts

; @routine 101A:7BA RevealWhenPlayerFrame47101A
; @run 70:AFBA
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 0A's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
RevealWhenPlayerFrame47101A:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47101A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47101A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2101A+24
    sec
    rts

; @routine 101A:7D2 RevealWhenPlayerState0101A
; @run 70:AFD2
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0A's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
RevealWhenPlayerState0101A:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0101A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0101A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2101A+24
    sec
    rts

; @routine 101A:7E8 RiseThenBecomeKind101A
; @run 70:AFE8
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0A's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
; to reach it.
RevealList101A = $B00D ; the frame list after this routine, for kind $88
RiseThenBecomeKind101A:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind101A_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind101A_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind101A_at1
    lda #>RevealList101A
    sta z:zTemp11
    lda #<RevealList101A
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind101A_at1:
    rts

; @routine 117A:74C RunRevealObject117A
; @run 70:AF4C
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0B's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates117A = $AF5E ; the routine for each state 0 to 2
RunRevealObject117A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates117A,y
    sta z:zTemp00
    lda a:RevealStates117A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 117A:764 StartRevealObject117A
; @run 70:AF64
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0B's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base at WaitRevealCondition (the records
; the argument selects lie past it), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
; reach it.
RevealRecords117A = $AFA1 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject117A:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords117A,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords117A+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords117A+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords117A+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords117A+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords117A+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 117A:7A1 WaitRevealCondition117A
; @run 70:AFA1
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
; starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
; frame. (Stage 0B's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
; reach it.
WaitRevealCondition117A:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition117A_at0
    cmp #$05
    bcs WaitRevealCondition117A_at0
    jsr TestRevealCondition117A
    bcc WaitRevealCondition117A_at0
    ldy a:OBJ_START_ARG-1,x
    jsr BitMaskFromIndex
    ora z:zField91
    sta z:zField91
    txa
    tay
    dey
    sxy
    jsr VecCopyObjectPlace
    sxy
    lda #$FF
    sta a:OBJ_VY_HI,x
    lda #$A0
    sta a:OBJ_VY_LO,x
    lda #$30
    sta a:OBJ_WORK_D,x
    lda a:OBJ_WORK_F,x
    sta a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
WaitRevealCondition117A_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 117A:7E0 TestRevealCondition117A
; @run 70:AFE0
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 0B's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
RevealTests117A = $AFF2 ; the test for each argument 0 to 4
TestRevealCondition117A:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests117A,y
    sta z:zTemp00
    lda a:RevealTests117A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 117A:7FC RevealWhenPlayerState2117A
; @run 70:AFFC
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0B's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
RevealWhenPlayerState2117A:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2117A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2117A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2117A_at1
    sec
    rts
RevealWhenPlayerState2117A_at1:
    clc
    rts

; @routine 117B:016 RevealWhenPlayerFrame47117A
; @run 70:B016
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 0B's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
RevealWhenPlayerFrame47117A:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47117A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47117A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2117A+24
    sec
    rts

; @routine 117B:02E RevealWhenPlayerState0117A
; @run 70:B02E
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0B's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
RevealWhenPlayerState0117A:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0117A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0117A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2117A+24
    sec
    rts

; @routine 117B:044 RiseThenBecomeKind117A
; @run 70:B044
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0B's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
; to reach it.
RevealList117A = $B069 ; the frame list after this routine, for kind $88
RiseThenBecomeKind117A:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind117A_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind117A_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind117A_at1
    lda #>RevealList117A
    sta z:zTemp11
    lda #<RevealList117A
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind117A_at1:
    rts

; @routine 12EA:533 RunRevealObject12EA
; @run 74:AD33
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0C's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates12EA = $AD45 ; the routine for each state 0 to 2
RunRevealObject12EA:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates12EA,y
    sta z:zTemp00
    lda a:RevealStates12EA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 12EA:54B StartRevealObject12EA
; @run 74:AD4B
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0C's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base at WaitRevealCondition (the records
; the argument selects lie past it), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
; reach it.
RevealRecords12EA = $AD88 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject12EA:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords12EA,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords12EA+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords12EA+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords12EA+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords12EA+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords12EA+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 12EA:588 WaitRevealCondition12EA
; @run 74:AD88
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
; starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
; frame. (Stage 0C's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
; reach it.
BitMaskFromIndex12EA = $A959 ; BitMaskFromIndex's bytes in this program, at 12EA:159
WaitRevealCondition12EA:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition12EA_at0
    cmp #$05
    bcs WaitRevealCondition12EA_at0
    jsr TestRevealCondition12EA
    bcc WaitRevealCondition12EA_at0
    ldy a:OBJ_START_ARG-1,x
    jsr BitMaskFromIndex12EA
    ora z:zField91
    sta z:zField91
    txa
    tay
    dey
    sxy
    jsr VecCopyObjectPlace
    sxy
    lda #$FF
    sta a:OBJ_VY_HI,x
    lda #$A0
    sta a:OBJ_VY_LO,x
    lda #$30
    sta a:OBJ_WORK_D,x
    lda a:OBJ_WORK_F,x
    sta a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
WaitRevealCondition12EA_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 12EA:5C7 TestRevealCondition12EA
; @run 74:ADC7
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 0C's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
RevealTests12EA = $ADD9 ; the test for each argument 0 to 4
TestRevealCondition12EA:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests12EA,y
    sta z:zTemp00
    lda a:RevealTests12EA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 12EA:5E3 RevealWhenPlayerState212EA
; @run 74:ADE3
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0C's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
RevealWhenPlayerState212EA:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState212EA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState212EA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState212EA_at1
    sec
    rts
RevealWhenPlayerState212EA_at1:
    clc
    rts

; @routine 12EA:5FD RevealWhenPlayerFrame4712EA
; @run 74:ADFD
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 0C's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
RevealWhenPlayerFrame4712EA:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame4712EA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame4712EA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState212EA+24
    sec
    rts

; @routine 12EA:615 RevealWhenPlayerState012EA
; @run 74:AE15
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0C's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
RevealWhenPlayerState012EA:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState012EA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState012EA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState212EA+24
    sec
    rts

; @routine 12EA:62B RiseThenBecomeKind12EA
; @run 74:AE2B
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0C's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
; to reach it.
RevealList12EA = $AE50 ; the frame list after this routine, for kind $88
RiseThenBecomeKind12EA:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind12EA_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind12EA_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind12EA_at1
    lda #>RevealList12EA
    sta z:zTemp11
    lda #<RevealList12EA
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind12EA_at1:
    rts

; @routine 161A:77C RunRevealObject161A
; @run 70:AF7C
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 0E's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates161A = $AF8E ; the routine for each state 0 to 2
RunRevealObject161A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates161A,y
    sta z:zTemp00
    lda a:RevealStates161A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 161A:794 StartRevealObject161A
; @run 70:AF94
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 0E's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base at WaitRevealCondition (the records
; the argument selects lie past it), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: A, Y and the flags as the last read or call left them; X kept. Nothing is known to
; reach it.
RevealRecords161A = $AFD1 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject161A:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords161A,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords161A+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords161A+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords161A+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords161A+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords161A+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 161A:7D1 WaitRevealCondition161A
; @run 70:AFD1
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts the previous slot at this place,
; starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared every
; frame. (Stage 0E's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them. Nothing is known to
; reach it.
WaitRevealCondition161A:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition161A_at0
    cmp #$05
    bcs WaitRevealCondition161A_at0
    jsr TestRevealCondition161A
    bcc WaitRevealCondition161A_at0
    ldy a:OBJ_START_ARG-1,x
    jsr BitMaskFromIndex
    ora z:zField91
    sta z:zField91
    txa
    tay
    dey
    sxy
    jsr VecCopyObjectPlace
    sxy
    lda #$FF
    sta a:OBJ_VY_HI,x
    lda #$A0
    sta a:OBJ_VY_LO,x
    lda #$30
    sta a:OBJ_WORK_D,x
    lda a:OBJ_WORK_F,x
    sta a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
WaitRevealCondition161A_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 161B:010 TestRevealCondition161A
; @run 70:B010
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 0E's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C set when the condition has held its count. Nothing is known to reach it.
RevealTests161A = $B022 ; the test for each argument 0 to 4
TestRevealCondition161A:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests161A,y
    sta z:zTemp00
    lda a:RevealTests161A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 161B:02C RevealWhenPlayerState2161A
; @run 70:B02C
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0E's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
RevealWhenPlayerState2161A:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2161A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2161A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2161A_at1
    sec
    rts
RevealWhenPlayerState2161A_at1:
    clc
    rts

; @routine 161B:046 RevealWhenPlayerFrame47161A
; @run 70:B046
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 0E's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the frame or the count. Nothing is known to reach it.
RevealWhenPlayerFrame47161A:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47161A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47161A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2161A+24
    sec
    rts

; @routine 161B:05E RevealWhenPlayerState0161A
; @run 70:B05E
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 0E's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C the answer; A the state or the count. Nothing is known to reach it.
RevealWhenPlayerState0161A:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0161A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0161A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2161A+24
    sec
    rts

; @routine 161B:074 RiseThenBecomeKind161A
; @run 70:B074
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 0E's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: A, Y and the flags as the last instruction or call left them; X kept. Nothing is known
; to reach it.
RevealList161A = $B099 ; the frame list after this routine, for kind $88
RiseThenBecomeKind161A:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind161A_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind161A_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind161A_at1
    lda #>RevealList161A
    sta z:zTemp11
    lda #<RevealList161A
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind161A_at1:
    rts
