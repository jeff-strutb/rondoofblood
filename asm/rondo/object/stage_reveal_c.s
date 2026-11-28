; @routine 025A:56C RunRevealObject025A
; @run 70:AD6C
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 00's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates025A = $AD7E ; the routine for each state 0 to 2
RunRevealObject025A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates025A,y
    sta z:zTemp00
    lda a:RevealStates025A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 025A:584 StartRevealObject025A
; @run 70:AD84
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 00's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords025A = $ADC1 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject025A:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords025A,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords025A+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords025A+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords025A+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords025A+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords025A+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 025A:5C9 WaitRevealCondition025A
; @run 70:ADC9
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 00's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition025A:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition025A_at0
    cmp #$05
    bcs WaitRevealCondition025A_at0
    jsr TestRevealCondition025A
    bcc WaitRevealCondition025A_at0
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
WaitRevealCondition025A_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 025A:608 TestRevealCondition025A
; @run 70:AE08
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 00's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests025A = $AE1A ; the test for each argument 0 to 4
TestRevealCondition025A:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests025A,y
    sta z:zTemp00
    lda a:RevealTests025A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 025A:624 RevealWhenPlayerState2025A
; @run 70:AE24
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 00's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2025A:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2025A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2025A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2025A_at1
    sec
    rts
RevealWhenPlayerState2025A_at1:
    clc
    rts

; @routine 025A:63E RevealWhenPlayerFrame47025A
; @run 70:AE3E
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 00's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47025A:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47025A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47025A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2025A+24
    sec
    rts

; @routine 025A:656 RevealWhenPlayerState0025A
; @run 70:AE56
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 00's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0025A:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0025A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0025A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2025A+24
    sec
    rts

; @routine 025A:66C RiseThenBecomeKind025A
; @run 70:AE6C
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 00's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList025A = $AE91 ; the frame list after this routine, for kind $88
RiseThenBecomeKind025A:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind025A_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind025A_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind025A_at1
    lda #>RevealList025A
    sta z:zTemp11
    lda #<RevealList025A
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind025A_at1:
    rts

; @routine 032A:63E RunRevealObject032A
; @run 74:AE3E
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates032A = $AE50 ; the routine for each state 0 to 2
RunRevealObject032A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates032A,y
    sta z:zTemp00
    lda a:RevealStates032A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 032A:656 StartRevealObject032A
; @run 74:AE56
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords032A = $AE93 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject032A:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords032A,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords032A+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords032A+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords032A+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords032A+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords032A+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 032A:693 WaitRevealCondition032A
; @run 74:AE93
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
BitMaskFromIndex032A = $A959 ; BitMaskFromIndex's bytes in this program
WaitRevealCondition032A:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition032A_at0
    cmp #$05
    bcs WaitRevealCondition032A_at0
    jsr TestRevealCondition032A
    bcc WaitRevealCondition032A_at0
    ldy a:OBJ_START_ARG-1,x
    jsr BitMaskFromIndex032A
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
WaitRevealCondition032A_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 032A:6D2 TestRevealCondition032A
; @run 74:AED2
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests032A = $AEE4 ; the test for each argument 0 to 4
TestRevealCondition032A:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests032A,y
    sta z:zTemp00
    lda a:RevealTests032A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 032A:6EE RevealWhenPlayerState2032A
; @run 74:AEEE
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2032A:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2032A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2032A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2032A_at1
    sec
    rts
RevealWhenPlayerState2032A_at1:
    clc
    rts

; @routine 032A:708 RevealWhenPlayerFrame47032A
; @run 74:AF08
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47032A:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47032A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47032A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2032A+24
    sec
    rts

; @routine 032A:720 RevealWhenPlayerState0032A
; @run 74:AF20
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0032A:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0032A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0032A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2032A+24
    sec
    rts

; @routine 032A:736 RiseThenBecomeKind032A
; @run 74:AF36
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList032A = $AF5B ; the frame list after this routine, for kind $88
RiseThenBecomeKind032A:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind032A_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind032A_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind032A_at1
    lda #>RevealList032A
    sta z:zTemp11
    lda #<RevealList032A
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind032A_at1:
    rts

; @routine 044A:672 RunRevealObject044A
; @run 74:AE72
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates044A = $AE84 ; the routine for each state 0 to 2
RunRevealObject044A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates044A,y
    sta z:zTemp00
    lda a:RevealStates044A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 044A:68A StartRevealObject044A
; @run 74:AE8A
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords044A = $AEC7 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject044A:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords044A,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords044A+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords044A+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords044A+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords044A+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords044A+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 044A:6C7 WaitRevealCondition044A
; @run 74:AEC7
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
BitMaskFromIndex044A = $A959 ; BitMaskFromIndex's bytes in this program
WaitRevealCondition044A:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition044A_at0
    cmp #$05
    bcs WaitRevealCondition044A_at0
    jsr TestRevealCondition044A
    bcc WaitRevealCondition044A_at0
    ldy a:OBJ_START_ARG-1,x
    jsr BitMaskFromIndex044A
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
WaitRevealCondition044A_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 044A:706 TestRevealCondition044A
; @run 74:AF06
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests044A = $AF18 ; the test for each argument 0 to 4
TestRevealCondition044A:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests044A,y
    sta z:zTemp00
    lda a:RevealTests044A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 044A:722 RevealWhenPlayerState2044A
; @run 74:AF22
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2044A:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2044A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2044A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2044A_at1
    sec
    rts
RevealWhenPlayerState2044A_at1:
    clc
    rts

; @routine 044A:73C RevealWhenPlayerFrame47044A
; @run 74:AF3C
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47044A:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47044A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47044A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2044A+24
    sec
    rts

; @routine 044A:754 RevealWhenPlayerState0044A
; @run 74:AF54
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0044A:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0044A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0044A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2044A+24
    sec
    rts

; @routine 044A:76A RiseThenBecomeKind044A
; @run 74:AF6A
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList044A = $AF8F ; the frame list after this routine, for kind $88
RiseThenBecomeKind044A:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind044A_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind044A_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind044A_at1
    lda #>RevealList044A
    sta z:zTemp11
    lda #<RevealList044A
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind044A_at1:
    rts

; @routine 051A:69F RunRevealObject051A
; @run 70:AE9F
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 02's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates051A = $AEB1 ; the routine for each state 0 to 2
RunRevealObject051A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates051A,y
    sta z:zTemp00
    lda a:RevealStates051A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 051A:6B7 StartRevealObject051A
; @run 70:AEB7
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 02's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords051A = $AEF4 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject051A:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords051A,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords051A+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords051A+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords051A+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords051A+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords051A+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 051A:6F4 WaitRevealCondition051A
; @run 70:AEF4
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 02's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition051A:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition051A_at0
    cmp #$05
    bcs WaitRevealCondition051A_at0
    jsr TestRevealCondition051A
    bcc WaitRevealCondition051A_at0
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
WaitRevealCondition051A_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 051A:733 TestRevealCondition051A
; @run 70:AF33
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 02's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests051A = $AF45 ; the test for each argument 0 to 4
TestRevealCondition051A:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests051A,y
    sta z:zTemp00
    lda a:RevealTests051A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 051A:74F RevealWhenPlayerState2051A
; @run 70:AF4F
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 02's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2051A:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2051A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2051A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2051A_at1
    sec
    rts
RevealWhenPlayerState2051A_at1:
    clc
    rts

; @routine 051A:769 RevealWhenPlayerFrame47051A
; @run 70:AF69
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 02's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47051A:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47051A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47051A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2051A+24
    sec
    rts

; @routine 051A:781 RevealWhenPlayerState0051A
; @run 70:AF81
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 02's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0051A:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0051A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0051A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2051A+24
    sec
    rts

; @routine 051A:797 RiseThenBecomeKind051A
; @run 70:AF97
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 02's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList051A = $AFBC ; the frame list after this routine, for kind $88
RiseThenBecomeKind051A:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind051A_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind051A_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind051A_at1
    lda #>RevealList051A
    sta z:zTemp11
    lda #<RevealList051A
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind051A_at1:
    rts

; @routine 05CA:53A RunRevealObject05CA
; @run 70:AD3A
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 02's
; overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates05CA = $AD4C ; the routine for each state 0 to 2
RunRevealObject05CA:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates05CA,y
    sta z:zTemp00
    lda a:RevealStates05CA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 05CA:552 StartRevealObject05CA
; @run 70:AD52
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 02's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords05CA = $AD8F ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject05CA:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords05CA,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords05CA+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords05CA+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords05CA+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords05CA+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords05CA+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 05CA:58F WaitRevealCondition05CA
; @run 70:AD8F
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 02's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition05CA:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition05CA_at0
    cmp #$05
    bcs WaitRevealCondition05CA_at0
    jsr TestRevealCondition05CA
    bcc WaitRevealCondition05CA_at0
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
WaitRevealCondition05CA_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 05CA:5CE TestRevealCondition05CA
; @run 70:ADCE
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 02's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests05CA = $ADE0 ; the test for each argument 0 to 4
TestRevealCondition05CA:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests05CA,y
    sta z:zTemp00
    lda a:RevealTests05CA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 05CA:5EA RevealWhenPlayerState205CA
; @run 70:ADEA
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 02's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState205CA:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState205CA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState205CA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState205CA_at1
    sec
    rts
RevealWhenPlayerState205CA_at1:
    clc
    rts

; @routine 05CA:604 RevealWhenPlayerFrame4705CA
; @run 70:AE04
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 02's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame4705CA:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame4705CA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame4705CA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState205CA+24
    sec
    rts

; @routine 05CA:61C RevealWhenPlayerState005CA
; @run 70:AE1C
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 02's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState005CA:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState005CA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState005CA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState205CA+24
    sec
    rts

; @routine 05CA:632 RiseThenBecomeKind05CA
; @run 70:AE32
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 02's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList05CA = $AE57 ; the frame list after this routine, for kind $88
RiseThenBecomeKind05CA:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind05CA_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind05CA_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind05CA_at1
    lda #>RevealList05CA
    sta z:zTemp11
    lda #<RevealList05CA
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind05CA_at1:
    rts

; @routine 072A:56E RunRevealObject072A
; @run 70:AD6E
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 03's
; overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates072A = $AD80 ; the routine for each state 0 to 2
RunRevealObject072A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates072A,y
    sta z:zTemp00
    lda a:RevealStates072A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 072A:586 StartRevealObject072A
; @run 70:AD86
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 03's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords072A = $ADC3 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject072A:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords072A,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords072A+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords072A+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords072A+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords072A+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords072A+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 072A:5C3 WaitRevealCondition072A
; @run 70:ADC3
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 03's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition072A:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition072A_at0
    cmp #$05
    bcs WaitRevealCondition072A_at0
    jsr TestRevealCondition072A
    bcc WaitRevealCondition072A_at0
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
WaitRevealCondition072A_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 072A:602 TestRevealCondition072A
; @run 70:AE02
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 03's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests072A = $AE14 ; the test for each argument 0 to 4
TestRevealCondition072A:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests072A,y
    sta z:zTemp00
    lda a:RevealTests072A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 072A:61E RevealWhenPlayerState2072A
; @run 70:AE1E
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 03's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2072A:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2072A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2072A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2072A_at1
    sec
    rts
RevealWhenPlayerState2072A_at1:
    clc
    rts

; @routine 072A:638 RevealWhenPlayerFrame47072A
; @run 70:AE38
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 03's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47072A:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47072A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47072A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2072A+24
    sec
    rts

; @routine 072A:650 RevealWhenPlayerState0072A
; @run 70:AE50
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 03's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0072A:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0072A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0072A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2072A+24
    sec
    rts

; @routine 072A:666 RiseThenBecomeKind072A
; @run 70:AE66
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 03's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList072A = $AE8B ; the frame list after this routine, for kind $88
RiseThenBecomeKind072A:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind072A_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind072A_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind072A_at1
    lda #>RevealList072A
    sta z:zTemp11
    lda #<RevealList072A
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind072A_at1:
    rts

; @routine 088C:6A5 RunRevealObject088C
; @run 70:BEA5
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 04's
; overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates088C = $BEB7 ; the routine for each state 0 to 2
RunRevealObject088C:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates088C,y
    sta z:zTemp00
    lda a:RevealStates088C+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 088C:6BD StartRevealObject088C
; @run 70:BEBD
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 04's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords088C = $BEFA ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject088C:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords088C,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords088C+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords088C+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords088C+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords088C+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords088C+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 088C:6FA WaitRevealCondition088C
; @run 70:BEFA
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 04's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition088C:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition088C_at0
    cmp #$05
    bcs WaitRevealCondition088C_at0
    jsr TestRevealCondition088C
    bcc WaitRevealCondition088C_at0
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
WaitRevealCondition088C_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 088C:739 TestRevealCondition088C
; @run 70:BF39
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 04's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests088C = $BF4B ; the test for each argument 0 to 4
TestRevealCondition088C:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests088C,y
    sta z:zTemp00
    lda a:RevealTests088C+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 088C:755 RevealWhenPlayerState2088C
; @run 70:BF55
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 04's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2088C:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2088C_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2088C_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2088C_at1
    sec
    rts
RevealWhenPlayerState2088C_at1:
    clc
    rts

; @routine 088C:76F RevealWhenPlayerFrame47088C
; @run 70:BF6F
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 04's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47088C:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47088C_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47088C_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2088C+24
    sec
    rts

; @routine 088C:787 RevealWhenPlayerState0088C
; @run 70:BF87
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 04's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0088C:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0088C_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0088C_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2088C+24
    sec
    rts

; @routine 088C:79D RiseThenBecomeKind088C
; @run 70:BF9D
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 04's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList088C = $BFC2 ; the frame list after this routine, for kind $88
RiseThenBecomeKind088C:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind088C_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind088C_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind088C_at1
    lda #>RevealList088C
    sta z:zTemp11
    lda #<RevealList088C
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind088C_at1:
    rts

; @routine 0BFA:710 RunRevealObject0BFA
; @run 70:AF10
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 07's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates0BFA = $AF22 ; the routine for each state 0 to 2
RunRevealObject0BFA:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates0BFA,y
    sta z:zTemp00
    lda a:RevealStates0BFA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0BFA:728 StartRevealObject0BFA
; @run 70:AF28
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 07's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords0BFA = $AF65 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject0BFA:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords0BFA,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords0BFA+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords0BFA+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords0BFA+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords0BFA+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords0BFA+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 0BFA:765 WaitRevealCondition0BFA
; @run 70:AF65
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 07's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition0BFA:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition0BFA_at0
    cmp #$05
    bcs WaitRevealCondition0BFA_at0
    jsr TestRevealCondition0BFA
    bcc WaitRevealCondition0BFA_at0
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
WaitRevealCondition0BFA_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 0BFA:7A4 TestRevealCondition0BFA
; @run 70:AFA4
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 07's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests0BFA = $AFB6 ; the test for each argument 0 to 4
TestRevealCondition0BFA:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests0BFA,y
    sta z:zTemp00
    lda a:RevealTests0BFA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0BFA:7C0 RevealWhenPlayerState20BFA
; @run 70:AFC0
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 07's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState20BFA:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState20BFA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState20BFA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20BFA_at1
    sec
    rts
RevealWhenPlayerState20BFA_at1:
    clc
    rts

; @routine 0BFA:7DA RevealWhenPlayerFrame470BFA
; @run 70:AFDA
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 07's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame470BFA:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame470BFA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame470BFA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20BFA+24
    sec
    rts

; @routine 0BFA:7F2 RevealWhenPlayerState00BFA
; @run 70:AFF2
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 07's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2. Its
; last SEC and RTS are ReturnCarrySet0BFB, which it runs into.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState00BFA:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState00BFA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState00BFA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState20BFA+24

; @routine 0BFB:008 RiseThenBecomeKind0BFA
; @run 70:B008
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 07's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList0BFA = $B02D ; the frame list after this routine, for kind $88
RiseThenBecomeKind0BFA:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind0BFA_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind0BFA_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind0BFA_at1
    lda #>RevealList0BFA
    sta z:zTemp11
    lda #<RevealList0BFA
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind0BFA_at1:
    rts

; @routine 0CAA:576 RunRevealObject0CAA
; @run 70:AD76
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 07's
; overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates0CAA = $AD88 ; the routine for each state 0 to 2
RunRevealObject0CAA:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates0CAA,y
    sta z:zTemp00
    lda a:RevealStates0CAA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0CAA:58E StartRevealObject0CAA
; @run 70:AD8E
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 07's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords0CAA = $ADCB ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject0CAA:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords0CAA,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords0CAA+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords0CAA+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords0CAA+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords0CAA+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords0CAA+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 0CAA:5CB WaitRevealCondition0CAA
; @run 70:ADCB
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 07's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition0CAA:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition0CAA_at0
    cmp #$05
    bcs WaitRevealCondition0CAA_at0
    jsr TestRevealCondition0CAA
    bcc WaitRevealCondition0CAA_at0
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
WaitRevealCondition0CAA_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 0CAA:60A TestRevealCondition0CAA
; @run 70:AE0A
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 07's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests0CAA = $AE1C ; the test for each argument 0 to 4
TestRevealCondition0CAA:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests0CAA,y
    sta z:zTemp00
    lda a:RevealTests0CAA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0CAA:626 RevealWhenPlayerState20CAA
; @run 70:AE26
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 07's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState20CAA:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState20CAA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState20CAA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20CAA_at1
    sec
    rts
RevealWhenPlayerState20CAA_at1:
    clc
    rts

; @routine 0CAA:640 RevealWhenPlayerFrame470CAA
; @run 70:AE40
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 07's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame470CAA:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame470CAA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame470CAA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20CAA+24
    sec
    rts

; @routine 0CAA:658 RevealWhenPlayerState00CAA
; @run 70:AE58
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 07's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState00CAA:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState00CAA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState00CAA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState20CAA+24
    sec
    rts

; @routine 0CAA:66E RiseThenBecomeKind0CAA
; @run 70:AE6E
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 07's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList0CAA = $AE93 ; the frame list after this routine, for kind $88
RiseThenBecomeKind0CAA:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind0CAA_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind0CAA_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind0CAA_at1
    lda #>RevealList0CAA
    sta z:zTemp11
    lda #<RevealList0CAA
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind0CAA_at1:
    rts

; @routine 0F6A:496 RunRevealObject0F6A
; @run 70:AC96
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 09's
; overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates0F6A = $ACA8 ; the routine for each state 0 to 2
RunRevealObject0F6A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates0F6A,y
    sta z:zTemp00
    lda a:RevealStates0F6A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0F6A:4AE StartRevealObject0F6A
; @run 70:ACAE
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 09's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords0F6A = $ACEB ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject0F6A:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords0F6A,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords0F6A+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords0F6A+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords0F6A+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords0F6A+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords0F6A+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 0F6A:4EB WaitRevealCondition0F6A
; @run 70:ACEB
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 09's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition0F6A:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition0F6A_at0
    cmp #$05
    bcs WaitRevealCondition0F6A_at0
    jsr TestRevealCondition0F6A
    bcc WaitRevealCondition0F6A_at0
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
WaitRevealCondition0F6A_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 0F6A:52A TestRevealCondition0F6A
; @run 70:AD2A
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 09's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests0F6A = $AD3C ; the test for each argument 0 to 4
TestRevealCondition0F6A:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests0F6A,y
    sta z:zTemp00
    lda a:RevealTests0F6A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0F6A:546 RevealWhenPlayerState20F6A
; @run 70:AD46
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 09's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState20F6A:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState20F6A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState20F6A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20F6A_at1
    sec
    rts
RevealWhenPlayerState20F6A_at1:
    clc
    rts

; @routine 0F6A:560 RevealWhenPlayerFrame470F6A
; @run 70:AD60
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 09's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame470F6A:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame470F6A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame470F6A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState20F6A+24
    sec
    rts

; @routine 0F6A:578 RevealWhenPlayerState00F6A
; @run 70:AD78
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 09's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState00F6A:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState00F6A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState00F6A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState20F6A+24
    sec
    rts

; @routine 0F6A:58E RiseThenBecomeKind0F6A
; @run 70:AD8E
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 09's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList0F6A = $ADB3 ; the frame list after this routine, for kind $88
RiseThenBecomeKind0F6A:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind0F6A_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind0F6A_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind0F6A_at1
    lda #>RevealList0F6A
    sta z:zTemp11
    lda #<RevealList0F6A
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind0F6A_at1:
    rts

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
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 0A's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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

; @routine 10CA:5CD RunRevealObject10CA
; @run 70:ADCD
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 0A's
; overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates10CA = $ADDF ; the routine for each state 0 to 2
RunRevealObject10CA:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates10CA,y
    sta z:zTemp00
    lda a:RevealStates10CA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 10CA:5E5 StartRevealObject10CA
; @run 70:ADE5
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 0A's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords10CA = $AE22 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject10CA:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords10CA,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords10CA+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords10CA+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords10CA+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords10CA+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords10CA+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 10CA:622 WaitRevealCondition10CA
; @run 70:AE22
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 0A's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition10CA:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition10CA_at0
    cmp #$05
    bcs WaitRevealCondition10CA_at0
    jsr TestRevealCondition10CA
    bcc WaitRevealCondition10CA_at0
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
WaitRevealCondition10CA_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 10CA:661 TestRevealCondition10CA
; @run 70:AE61
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 0A's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests10CA = $AE73 ; the test for each argument 0 to 4
TestRevealCondition10CA:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests10CA,y
    sta z:zTemp00
    lda a:RevealTests10CA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 10CA:67D RevealWhenPlayerState210CA
; @run 70:AE7D
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 0A's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState210CA:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState210CA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState210CA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState210CA_at1
    sec
    rts
RevealWhenPlayerState210CA_at1:
    clc
    rts

; @routine 10CA:697 RevealWhenPlayerFrame4710CA
; @run 70:AE97
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 0A's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame4710CA:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame4710CA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame4710CA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState210CA+24
    sec
    rts

; @routine 10CA:6AF RevealWhenPlayerState010CA
; @run 70:AEAF
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 0A's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState010CA:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState010CA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState010CA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState210CA+24
    sec
    rts

; @routine 10CA:6C5 RiseThenBecomeKind10CA
; @run 70:AEC5
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 0A's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList10CA = $AEEA ; the frame list after this routine, for kind $88
RiseThenBecomeKind10CA:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind10CA_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind10CA_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind10CA_at1
    lda #>RevealList10CA
    sta z:zTemp11
    lda #<RevealList10CA
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind10CA_at1:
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
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 0B's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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

; @routine 123B:070 RunRevealObject123B
; @run 74:B070
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates123B = $B082 ; the routine for each state 0 to 2
RunRevealObject123B:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates123B,y
    sta z:zTemp00
    lda a:RevealStates123B+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 123B:088 StartRevealObject123B
; @run 74:B088
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords123B = $B0C5 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject123B:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords123B,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords123B+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords123B+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords123B+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords123B+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords123B+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 123B:0C5 WaitRevealCondition123B
; @run 74:B0C5
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
BitMaskFromIndex123B = $A959 ; BitMaskFromIndex's bytes in this program
WaitRevealCondition123B:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition123B_at0
    cmp #$05
    bcs WaitRevealCondition123B_at0
    jsr TestRevealCondition123B
    bcc WaitRevealCondition123B_at0
    ldy a:OBJ_START_ARG-1,x
    jsr BitMaskFromIndex123B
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
WaitRevealCondition123B_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 123B:104 TestRevealCondition123B
; @run 74:B104
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests123B = $B116 ; the test for each argument 0 to 4
TestRevealCondition123B:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests123B,y
    sta z:zTemp00
    lda a:RevealTests123B+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 123B:120 RevealWhenPlayerState2123B
; @run 74:B120
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2123B:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2123B_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2123B_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2123B_at1
    sec
    rts
RevealWhenPlayerState2123B_at1:
    clc
    rts

; @routine 123B:13A RevealWhenPlayerFrame47123B
; @run 74:B13A
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47123B:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47123B_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47123B_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2123B+24
    sec
    rts

; @routine 123B:152 RevealWhenPlayerState0123B
; @run 74:B152
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0123B:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0123B_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0123B_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2123B+24
    sec
    rts

; @routine 123B:168 RiseThenBecomeKind123B
; @run 74:B168
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList123B = $B18D ; the frame list after this routine, for kind $88
RiseThenBecomeKind123B:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind123B_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind123B_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind123B_at1
    lda #>RevealList123B
    sta z:zTemp11
    lda #<RevealList123B
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind123B_at1:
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
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 0C's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
BitMaskFromIndex12EA = $A959 ; BitMaskFromIndex's bytes in this program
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
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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

; @routine 143A:563 RunRevealObject143A
; @run 74:AD63
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates143A = $AD75 ; the routine for each state 0 to 2
RunRevealObject143A:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates143A,y
    sta z:zTemp00
    lda a:RevealStates143A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 143A:57B StartRevealObject143A
; @run 74:AD7B
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords143A = $ADB8 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject143A:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords143A,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords143A+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords143A+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords143A+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords143A+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords143A+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 143A:5B8 WaitRevealCondition143A
; @run 74:ADB8
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
BitMaskFromIndex143A = $A959 ; BitMaskFromIndex's bytes in this program
WaitRevealCondition143A:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition143A_at0
    cmp #$05
    bcs WaitRevealCondition143A_at0
    jsr TestRevealCondition143A
    bcc WaitRevealCondition143A_at0
    ldy a:OBJ_START_ARG-1,x
    jsr BitMaskFromIndex143A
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
WaitRevealCondition143A_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 143A:5F7 TestRevealCondition143A
; @run 74:ADF7
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests143A = $AE09 ; the test for each argument 0 to 4
TestRevealCondition143A:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests143A,y
    sta z:zTemp00
    lda a:RevealTests143A+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 143A:613 RevealWhenPlayerState2143A
; @run 74:AE13
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState2143A:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState2143A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState2143A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2143A_at1
    sec
    rts
RevealWhenPlayerState2143A_at1:
    clc
    rts

; @routine 143A:62D RevealWhenPlayerFrame47143A
; @run 74:AE2D
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame47143A:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame47143A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame47143A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState2143A+24
    sec
    rts

; @routine 143A:645 RevealWhenPlayerState0143A
; @run 74:AE45
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState0143A:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState0143A_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState0143A_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState2143A+24
    sec
    rts

; @routine 143A:65B RiseThenBecomeKind143A
; @run 74:AE5B
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList143A = $AE80 ; the frame list after this routine, for kind $88
RiseThenBecomeKind143A:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind143A_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind143A_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind143A_at1
    lda #>RevealList143A
    sta z:zTemp11
    lda #<RevealList143A
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind143A_at1:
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
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 0E's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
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
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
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

; @routine 16CA:556 RunRevealObject16CA
; @run 70:AD56
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Secret stage 0E's
; overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates16CA = $AD68 ; the routine for each state 0 to 2
RunRevealObject16CA:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates16CA,y
    sta z:zTemp00
    lda a:RevealStates16CA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 16CA:56E StartRevealObject16CA
; @run 70:AD6E
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Secret stage 0E's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords16CA = $ADAB ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject16CA:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords16CA,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords16CA+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords16CA+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords16CA+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords16CA+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords16CA+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 16CA:5AB WaitRevealCondition16CA
; @run 70:ADAB
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Secret stage 0E's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition16CA:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition16CA_at0
    cmp #$05
    bcs WaitRevealCondition16CA_at0
    jsr TestRevealCondition16CA
    bcc WaitRevealCondition16CA_at0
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
WaitRevealCondition16CA_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 16CA:5EA TestRevealCondition16CA
; @run 70:ADEA
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Secret stage 0E's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests16CA = $ADFC ; the test for each argument 0 to 4
TestRevealCondition16CA:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests16CA,y
    sta z:zTemp00
    lda a:RevealTests16CA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 16CA:606 RevealWhenPlayerState216CA
; @run 70:AE06
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 0E's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState216CA:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState216CA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState216CA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState216CA_at1
    sec
    rts
RevealWhenPlayerState216CA_at1:
    clc
    rts

; @routine 16CA:620 RevealWhenPlayerFrame4716CA
; @run 70:AE20
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Secret stage 0E's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame4716CA:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame4716CA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame4716CA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState216CA+24
    sec
    rts

; @routine 16CA:638 RevealWhenPlayerState016CA
; @run 70:AE38
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Secret stage 0E's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState016CA:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState016CA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState016CA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState216CA+24
    sec
    rts

; @routine 16CA:64E RiseThenBecomeKind16CA
; @run 70:AE4E
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Secret stage 0E's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList16CA = $AE73 ; the frame list after this routine, for kind $88
RiseThenBecomeKind16CA:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind16CA_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind16CA_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind16CA_at1
    lda #>RevealList16CA
    sta z:zTemp11
    lda #<RevealList16CA
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind16CA_at1:
    rts

; @routine 18DA:55E RunRevealObject18DA
; @run 70:AD5E
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (Stage 10's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates18DA = $AD70 ; the routine for each state 0 to 2
RunRevealObject18DA:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates18DA,y
    sta z:zTemp00
    lda a:RevealStates18DA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 18DA:576 StartRevealObject18DA
; @run 70:AD76
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (Stage 10's overlay.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords18DA = $ADB3 ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject18DA:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords18DA,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords18DA+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords18DA+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords18DA+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords18DA+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords18DA+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 18DA:5B3 WaitRevealCondition18DA
; @run 70:ADB3
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (Stage 10's overlay.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
WaitRevealCondition18DA:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition18DA_at0
    cmp #$05
    bcs WaitRevealCondition18DA_at0
    jsr TestRevealCondition18DA
    bcc WaitRevealCondition18DA_at0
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
WaitRevealCondition18DA_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 18DA:5F2 TestRevealCondition18DA
; @run 70:ADF2
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (Stage 10's overlay.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests18DA = $AE04 ; the test for each argument 0 to 4
TestRevealCondition18DA:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests18DA,y
    sta z:zTemp00
    lda a:RevealTests18DA+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 18DA:60E RevealWhenPlayerState218DA
; @run 70:AE0E
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 10's overlay.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState218DA:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState218DA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState218DA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState218DA_at1
    sec
    rts
RevealWhenPlayerState218DA_at1:
    clc
    rts

; @routine 18DA:628 RevealWhenPlayerFrame4718DA
; @run 70:AE28
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (Stage 10's overlay.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame4718DA:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame4718DA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame4718DA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState218DA+24
    sec
    rts

; @routine 18DA:640 RevealWhenPlayerState018DA
; @run 70:AE40
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (Stage 10's overlay.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState018DA:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState018DA_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState018DA_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState218DA+24
    sec
    rts

; @routine 18DA:656 RiseThenBecomeKind18DA
; @run 70:AE56
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (Stage 10's overlay.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList18DA = $AE7B ; the frame list after this routine, for kind $88
RiseThenBecomeKind18DA:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind18DA_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind18DA_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind18DA_at1
    lda #>RevealList18DA
    sta z:zTemp11
    lda #<RevealList18DA
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind18DA_at1:
    rts

; @routine 1A3B:758 RunRevealObject1A3B
; @run 74:B758
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates1A3B = $B76A ; the routine for each state 0 to 2
RunRevealObject1A3B:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates1A3B,y
    sta z:zTemp00
    lda a:RevealStates1A3B+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1A3B:770 StartRevealObject1A3B
; @run 74:B770
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords1A3B = $B7AD ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject1A3B:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords1A3B,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords1A3B+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords1A3B+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords1A3B+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords1A3B+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords1A3B+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 1A3B:7AD WaitRevealCondition1A3B
; @run 74:B7AD
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place (CopyObjectPlaceBack), starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on.
; The hit is cleared every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlaceBack.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
BitMaskFromIndex1A3B = $A959 ; BitMaskFromIndex's bytes in this program
WaitRevealCondition1A3B:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition1A3B_at0
    cmp #$05
    bcs WaitRevealCondition1A3B_at0
    jsr TestRevealCondition1A3B
    bcc WaitRevealCondition1A3B_at0
    ldy a:OBJ_START_ARG-1,x
    jsr BitMaskFromIndex1A3B
    ora z:zField91
    sta z:zField91
    txa
    tay
    dey
    jsr VecCopyObjectPlaceBack
    lda #$FF
    sta a:OBJ_VY_HI,x
    lda #$A0
    sta a:OBJ_VY_LO,x
    lda #$30
    sta a:OBJ_WORK_D,x
    lda a:OBJ_WORK_F,x
    sta a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
WaitRevealCondition1A3B_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 1A3B:7EA TestRevealCondition1A3B
; @run 74:B7EA
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests1A3B = $B7FC ; the test for each argument 0 to 4
TestRevealCondition1A3B:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests1A3B,y
    sta z:zTemp00
    lda a:RevealTests1A3B+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1A3C:006 RevealWhenPlayerState21A3B
; @run 74:B806
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState21A3B:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState21A3B_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState21A3B_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState21A3B_at1
    sec
    rts
RevealWhenPlayerState21A3B_at1:
    clc
    rts

; @routine 1A3C:020 RevealWhenPlayerFrame471A3B
; @run 74:B820
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame471A3B:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame471A3B_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame471A3B_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState21A3B+24
    sec
    rts

; @routine 1A3C:038 RevealWhenPlayerState01A3B
; @run 74:B838
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState01A3B:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState01A3B_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState01A3B_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState21A3B+24
    sec
    rts

; @routine 1A3C:04E RiseThenBecomeKind1A3B
; @run 74:B84E
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList1A3B = $B873 ; the frame list after this routine, for kind $88
RiseThenBecomeKind1A3B:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind1A3B_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind1A3B_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind1A3B_at1
    lda #>RevealList1A3B
    sta z:zTemp11
    lda #<RevealList1A3B
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind1A3B_at1:
    rts

; @routine 1CFB:028 RunRevealObject1CFB
; @run 74:B028
; WHAT IT DOES: A hidden object's step: runs the routine the table gives for its state. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: as that routine leaves them. Nothing is known to reach it.
RevealStates1CFB = $B03A ; the routine for each state 0 to 2
RunRevealObject1CFB:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:RevealStates1CFB,y
    sta z:zTemp00
    lda a:RevealStates1CFB+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1CFB:040 StartRevealObject1CFB
; @run 74:B040
; WHAT IT DOES: The hidden object's first state: loads its record, takes frame 5, and by the start argument of the
; slot before it reads an eight-byte record (the hit box's half width and height, an X and a Y offset in pixels,
; what OBJ_WORK_E and OBJ_WORK_F get), then moves once by those offsets and stops. (A program nothing loads; its
; bank is that of the loaded copy at 12EA.)
; HOW: LoadObjectRecord, table reads at eight times the argument from the base just past this routine (the records
; the argument selects lie further on), ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealRecords1CFB = $B07D ; eight bytes for each argument; those the argument selects lie past this base
StartRevealObject1CFB:
    jsr VecLoadObjectRecord
    lda #$05
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG-1,x
    asl a
    asl a
    asl a
    tay
    lda a:RevealRecords1CFB,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:RevealRecords1CFB+1,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:RevealRecords1CFB+2,y
    sta a:OBJ_VX_HI,x
    lda a:RevealRecords1CFB+3,y
    sta a:OBJ_VY_HI,x
    lda a:RevealRecords1CFB+4,y
    sta a:OBJ_WORK_E,x
    lda a:RevealRecords1CFB+5,y
    sta a:OBJ_WORK_F,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 1CFB:07D WaitRevealCondition1CFB
; @run 74:B07D
; WHAT IT DOES: Clears the invulnerability timer; while a hit of 1 to 4 is taken and TestRevealCondition says so:
; sets in zField91 the bit numbered by the previous slot's start argument, puts this object at the previous slot's
; place, starts rising at $FF.A0 for $30 frames with frame OBJ_WORK_F and counts the state on. The hit is cleared
; every frame. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: Compares of OBJ_HIT_TAKEN, TestRevealCondition, BitMaskFromIndex, CopyObjectPlace with X and Y swapped.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
BitMaskFromIndex1CFB = $A959 ; BitMaskFromIndex's bytes in this program
WaitRevealCondition1CFB:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_HIT_TAKEN,x
    beq WaitRevealCondition1CFB_at0
    cmp #$05
    bcs WaitRevealCondition1CFB_at0
    jsr TestRevealCondition1CFB
    bcc WaitRevealCondition1CFB_at0
    ldy a:OBJ_START_ARG-1,x
    jsr BitMaskFromIndex1CFB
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
WaitRevealCondition1CFB_at0:
    stz a:OBJ_HIT_TAKEN,x
    rts

; @routine 1CFB:0BC TestRevealCondition1CFB
; @run 74:B0BC
; WHAT IT DOES: Runs the test the table gives for the start argument of the slot before; each returns with C set
; once its condition has held long enough. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A jump table through zTemp00-01.
; WAITS: no.
; Entry: X the object. Exit: C (true) set when the condition has held its count. Nothing is known to reach it.
RevealTests1CFB = $B0CE ; the test for each argument 0 to 4
TestRevealCondition1CFB:
    lda a:OBJ_START_ARG-1,x
    asl a
    tay
    lda a:RevealTests1CFB,y
    sta z:zTemp00
    lda a:RevealTests1CFB+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 1CFB:0D8 RevealWhenPlayerState21CFB
; @run 74:B0D8
; WHAT IT DOES: C set once the player has been in state 2 for $60 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState21CFB:
    lda a:OBJ_STATE
    cmp #$02
    beq RevealWhenPlayerState21CFB_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState21CFB_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState21CFB_at1
    sec
    rts
RevealWhenPlayerState21CFB_at1:
    clc
    rts

; @routine 1CFB:0F2 RevealWhenPlayerFrame471CFB
; @run 74:B0F2
; WHAT IT DOES: C set once the player's frame has been $47 for $60 calls in a row, counted in OBJ_WORK_G; any other
; frame restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A compare, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerFrame471CFB:
    lda a:OBJ_FRAME
    cmp #$47
    beq RevealWhenPlayerFrame471CFB_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerFrame471CFB_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$60
    bcc RevealWhenPlayerState21CFB+24
    sec
    rts

; @routine 1CFB:10A RevealWhenPlayerState01CFB
; @run 74:B10A
; WHAT IT DOES: C set once the player has been in state 0 for $C0 calls in a row, counted in OBJ_WORK_G; any other
; state restarts the count. (A program nothing loads; its bank is that of the loaded copy at 12EA.)
; HOW: A test, INC and a compare; not yet long enough branches to the CLC and RTS of RevealWhenPlayerState2.
; WAITS: no.
; Entry: X the object. Exit: C (true) the answer; its caller (WaitRevealCondition, through TestRevealCondition) reads
; C only. Nothing is known to reach it.
RevealWhenPlayerState01CFB:
    lda a:OBJ_STATE
    beq RevealWhenPlayerState01CFB_at0
    stz a:OBJ_WORK_G,x
    clc
    rts
RevealWhenPlayerState01CFB_at0:
    inc a:OBJ_WORK_G,x
    lda a:OBJ_WORK_G,x
    cmp #$C0
    bcc RevealWhenPlayerState21CFB+24
    sec
    rts

; @routine 1CFB:120 RiseThenBecomeKind1CFB
; @run 74:B120
; WHAT IT DOES: Moves by the Y speed and counts OBJ_WORK_D down; at 0 the object becomes the kind in OBJ_WORK_E, in
; state 0. Until then, when that kind is $88, steps the frame list after this routine. (A program nothing loads;
; its bank is that of the loaded copy at 12EA.)
; HOW: ApplyVelocityY, DEC, StepObjectFrames.
; WAITS: no.
; Entry: X the object. Exit: X kept; no caller is known. Nothing is known to reach it.
RevealList1CFB = $B145 ; the frame list after this routine, for kind $88
RiseThenBecomeKind1CFB:
    jsr VecApplyVelocityY
    dec a:OBJ_WORK_D,x
    bne RiseThenBecomeKind1CFB_at0
    lda a:OBJ_WORK_E,x
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts
RiseThenBecomeKind1CFB_at0:
    lda a:OBJ_WORK_E,x
    cmp #$88
    bne RiseThenBecomeKind1CFB_at1
    lda #>RevealList1CFB
    sta z:zTemp11
    lda #<RevealList1CFB
    sta z:zTemp10
    jsr VecStepObjectFrames
RiseThenBecomeKind1CFB_at1:
    rts
