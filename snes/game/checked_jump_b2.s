; Converted from asm/rondo/object/checked_jump_b2.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX...) are one word for the
; original's low and high byte arrays: reached as 16-bit words with the slot doubled in Y.

.p816
.include "state.inc"

.export CheckedJump13FC1C2, CheckedJump13FD11C, CheckedJump161D5A4

.segment "CODE"
.a8
.i8

; @original CheckedJump13FC1C2 70:B9C2
; WHAT IT DOES: An object's dispatcher (Secret stage 0C): WORK_K is counted on, the loaded overlay's routines at
; $B9EA, $BA18, $BA2F are run, then the handler of its state from the table at $B9E0.
; HOW: JSRs to the routines loaded at those addresses, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump13FC1C2:
.a8
.i8
    inc OBJ_WORK_K,x
    CALL KeepNearScreen13FC
    CALL ToState4WhenSlot16Marked13FC
    CALL HitBoxByFrameRange13FC
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump13FC1C2Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original CheckedJump13FD11C 71:C11C
; WHAT IT DOES: An object's dispatcher (Secret stage 0C): WORK_K is counted on, the loaded overlay's routines at
; $B9EA, $BA18, $BA2F are run, then the handler of its state from the table at $C13A.
; HOW: JSRs to the routines loaded at those addresses, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump13FD11C:
.a8
.i8
    inc OBJ_WORK_K,x
    CALL KeepNearScreen13FC
    CALL ToState4WhenSlot16Marked13FC
    CALL HitBoxByFrameRange13FC
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump13FD11CHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original CheckedJump161D5A4 71:C5A4
; WHAT IT DOES: An object's dispatcher (Stage 0E): WORK_F is counted on, the loaded overlay's routines at $C5CE,
; $C5F8, $C60A are run, then the handler of its state from the table at $C5C2.
; HOW: JSRs to the routines loaded at those addresses, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump161D5A4:
.a8
.i8
    inc OBJ_WORK_F,x
    CALL FaceThePlayerEvery8_161D
    CALL HalveWhenHit161D
    CALL HitStopAndClearNext161D
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump161D5A4Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @disc load scene 78
; @disc code CheckedJump13FC1C2Handlers 70:B9E0 5 map=4000:69,6000:6A pick=BA75:ListRiseUntil13FC_275,BAC9:OrbitThenAct13FC
; @disc code CheckedJump13FD11CHandlers 71:C13A 6 map=4000:69,6000:6A pick=C15F:ListRiseUntil13FD_15F
; @disc load scene 81
; @disc code CheckedJump161D5A4Handlers 71:C5C2 6 map=4000:69,6000:6A
