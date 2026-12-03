; Converted from asm/rondo/object/checked_jump_b.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head.

.p816
.include "state.inc"
.include "slot.inc"

.export CheckedJump072C58B, CheckedJump0E0B040, CheckedJump0E0C4A8, CheckedJump0EBD428
.export CheckedJump0EBD599, CheckedJump0EBF0C5, CheckedJump0EBF592, CheckedJump101B066
.export CheckedJump101B43C, CheckedJump101C289, CheckedJump101C64B, CheckedJump101C76E
.export CheckedJump101D3EB, CheckedJump101E671, CheckedJump117B515, CheckedJump117C19B
.export CheckedJump117C653, CheckedJump12DB418, CheckedJump12DC0C8, CheckedJump12DD358
.export CheckedJump12DE24C, CheckedJump161B2E2, CheckedJump161B31F, CheckedJump161B605
.export CheckedJump161C2C4, CheckedJump18DC011, CheckedJump18DC2D0, NextStateWhenXHighZero161C
.export CheckedJump0EBF592Check0, CheckedJump0EBF592Check1

.segment "CODE"
.a8
.i8

; @original CheckedJump072C58B 70:BD8B
; WHAT IT DOES: An object's dispatcher (Secret stage 03): the loaded overlay's routines at $B3A4, $B3DB are run, then
; the handler of its state from the table at $BDA3.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump072C58B:
.a8
.i8
    CALL FlashByHeight
    CALL FaceByVelocityAndCatch
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump072C58BHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump0E0B040 70:B040
; WHAT IT DOES: An object's dispatcher (Secret stage 08): WORK_F is counted on, the loaded overlay's routines at
; $B071, $B099, $B0AB, $B0C2 are run, then the handler of its state from the table at $B061.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump0E0B040:
.a8
.i8
    inc OBJ_WORK_F,x
    CALL FaceThePlayerByStateTableB
    CALL HalveDirectionWhenHurt
    CALL StateSevenOnStatusBit7
    CALL SetHitBoxFromTable
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump0E0B040Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump0E0C4A8 70:BCA8
; WHAT IT DOES: An object's dispatcher (Secret stage 08): WORK_D is counted on, no check is run, then the handler of
; its state from the table at $BCBD.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump0E0C4A8:
.a8
.i8
    inc OBJ_WORK_D,x
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump0E0C4A8Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump0EBD428 71:C428
; WHAT IT DOES: An object's dispatcher (Stage 09): WORK_E is counted on, the loaded overlay's routines at $C44D, $C45F
; are run, then the handler of its state from the table at $C443.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump0EBD428:
.a8
.i8
    inc OBJ_WORK_E,x
    CALL MarkWhenPlayerNear0EBD
    CALL HitToState4Frame0EBD
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump0EBD428Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump0EBD599 71:C599
; WHAT IT DOES: An object's dispatcher (Stage 09): WORK_E is counted on, the loaded overlay's routines at $C45F are
; run, then the handler of its state from the table at $C5B1.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump0EBD599:
.a8
.i8
    inc OBJ_WORK_E,x
    CALL HitToState4Frame0EBD
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump0EBD599Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump0EBF0C5 71:D0C5
; WHAT IT DOES: An object's dispatcher (Stage 09): WORK_H is counted on, the loaded overlay's routines at $D0EB are
; run, then the handler of its state from the table at $D0DD.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump0EBF0C5:
.a8
.i8
    inc OBJ_WORK_H,x
    CALL HitSoundAndSix0EBF
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump0EBF0C5Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump0EBF592 71:D592
; WHAT IT DOES: An object's dispatcher (Stage 09): the loaded overlay's routines at $D5BE, $D5E1 are run, then the
; handler of its state from the table at $D5AA.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump0EBF592:
.a8
.i8
    jsr CheckedJump0EBF592Check0
    jsr CheckedJump0EBF592Check1
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump0EBF592Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump101B066 70:B066
; WHAT IT DOES: An object's dispatcher (Stage 0A): WORK_G is counted on, the loaded overlay's routines at $B088 are
; run, then the handler of its state from the table at $B07E.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump101B066:
.a8
.i8
    inc OBJ_WORK_G,x
    CALL HitToState4_101B
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump101B066Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump101B43C 70:B43C
; WHAT IT DOES: An object's dispatcher (Stage 0A): WORK_D is counted on, the loaded overlay's routines at $B46C are
; run, then the handler of its state from the table at $B454.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump101B43C:
.a8
.i8
    inc OBJ_WORK_D,x
    CALL HitToState11_101B
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump101B43CHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump101C289 70:BA89
; WHAT IT DOES: An object's dispatcher (Stage 0A): WORK_D is counted on, the loaded overlay's routines at $BAAE, $BAC0
; are run, then the handler of its state from the table at $BAA4.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump101C289:
.a8
.i8
    inc OBJ_WORK_D,x
    CALL HitSoundToState4_101C
    CALL HitBoxSizeByFrame101C
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump101C289Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump101C64B 70:BE4B
; WHAT IT DOES: An object's dispatcher (Stage 0A): WORK_D is counted on, the loaded overlay's routines at $BAAE, $BAC0
; are run, then the handler of its state from the table at $BE66.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump101C64B:
.a8
.i8
    inc OBJ_WORK_D,x
    CALL HitSoundToState4_101C
    CALL HitBoxSizeByFrame101C
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump101C64BHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump101C76E 70:BF6E
; WHAT IT DOES: An object's dispatcher (Stage 0A): the loaded overlay's routines at $BF90, $BFE0 are run, then the
; handler of its state from the table at $BF86.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump101C76E:
.a8
.i8
    CALL CycleWhileUnderState2_101C
    CALL HitBringDownSlots101C
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump101C76EHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump101D3EB 71:C3EB
; WHAT IT DOES: An object's dispatcher (Stage 0A): the loaded overlay's routines at $C40F, $C438 are run, then the
; handler of its state from the table at $C403.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump101D3EB:
.a8
.i8
    CALL ToState4WhenPlayerClose101D
    CALL HitToState5_101D
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump101D3EBHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump101E671 71:CE71
; WHAT IT DOES: An object's dispatcher (Stage 0A): WORK_E is counted on, the loaded overlay's routines at $CE8F are
; run, then the handler of its state from the table at $CE89.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump101E671:
.a8
.i8
    inc OBJ_WORK_E,x
    CALL HitToState2Frame101E
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump101E671Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump117B515 70:B515
; WHAT IT DOES: An object's dispatcher (Stage 0B): WORK_H is counted on, the loaded overlay's routines at $B53B are
; run, then the handler of its state from the table at $B52D.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump117B515:
.a8
.i8
    inc OBJ_WORK_H,x
    CALL BurstWhenFlaggedHitB
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump117B515Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump117C19B 70:B99B
; WHAT IT DOES: An object's dispatcher (Stage 0B): the loaded overlay's routines at $B9C7, $B9EA are run, then the
; handler of its state from the table at $B9B3.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump117C19B:
.a8
.i8
    CALL SixteenBitTimerToState8
    CALL KnockedUpWhenHit
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump117C19BHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump117C653 70:BE53
; WHAT IT DOES: An object's dispatcher (Stage 0B): WORK_H is counted on, the loaded overlay's routines at $BE84,
; $BE9D, $BEB9, $BECB are run, then the handler of its state from the table at $BE74.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump117C653:
.a8
.i8
    inc OBJ_WORK_H,x
    CALL FaceThePlayerInSomeStatesB
    CALL EnterState6WhenHitHard
    CALL EnterState7IfYHighOrFlagged
    CALL SetHitboxFromFrameRowsC
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump117C653Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump12DB418 70:B418
; WHAT IT DOES: An object's dispatcher (Stage 0C): WORK_F is counted on, the loaded overlay's routines at $B43A are
; run, then the handler of its state from the table at $B430.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump12DB418:
.a8
.i8
    inc OBJ_WORK_F,x
    CALL HitToState4_12DB
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump12DB418Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump12DC0C8 70:B8C8
; WHAT IT DOES: An object's dispatcher (Stage 0C): WORK_D is counted on, no check is run, then the handler of its
; state from the table at $B8DD.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump12DC0C8:
.a8
.i8
    inc OBJ_WORK_D,x
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump12DC0C8Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump12DD358 71:C358
; WHAT IT DOES: An object's dispatcher (Stage 0C): WORK_D is counted on, the loaded overlay's routines at $C37F, $C3AF
; are run, then the handler of its state from the table at $C373.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump12DD358:
.a8
.i8
    inc OBJ_WORK_D,x
    CALL DropAndShake12DD
    CALL HitStopAll12DD
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump12DD358Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump12DE24C 71:CA4C
; WHAT IT DOES: An object's dispatcher (Stage 0C): WORK_D is counted on, the loaded overlay's routines at $CA73, $CA85
; are run, then the handler of its state from the table at $CA67.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump12DE24C:
.a8
.i8
    inc OBJ_WORK_D,x
    CALL HalveWhenHit12DE
    CALL HitStopAll12DE
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump12DE24CHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump161B2E2 70:B2E2
; WHAT IT DOES: An object's dispatcher (Stage 0E): no check is run, then the handler of its state from the table at
; $B2F4.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump161B2E2:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump161B2E2Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump161B31F 70:B31F
; WHAT IT DOES: An object's dispatcher (Stage 0E): WORK_E is counted on, the loaded overlay's routines at $B341 are
; run, then the handler of its state from the table at $B337.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump161B31F:
.a8
.i8
    inc OBJ_WORK_E,x
    CALL HitSpawn92_161B
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump161B31FHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump161B605 70:B605
; WHAT IT DOES: An object's dispatcher (Stage 0E): WORK_I is counted on, the loaded overlay's routines at $B625 are
; run, then the handler of its state from the table at $B61D.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump161B605:
.a8
.i8
    inc OBJ_WORK_I,x
    CALL HitHold32_161B
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump161B605Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump161C2C4 70:BAC4
; WHAT IT DOES: An object's dispatcher (Stage 0E): WORK_H is counted on, the loaded overlay's routines at $BAEF, $BB1A
; are run, then the handler of its state from the table at $BADF.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump161C2C4:
.a8
.i8
    inc OBJ_WORK_H,x
    CALL HitToState7_161C
    CALL HitBoxByFrameRange161C
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump161C2C4Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump18DC011 70:B811
; WHAT IT DOES: An object's dispatcher (Stage 10): the loaded overlay's routines at $B6FE, $B71B are run, then the
; handler of its substate from the table at $B829.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump18DC011:
.a8
.i8
    CALL SpawnAtRandom18DB
    CALL HealthByFirstHit18DB
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump18DC011Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original CheckedJump18DC2D0 70:BAD0
; WHAT IT DOES: An object's dispatcher (Stage 10): WORK_D is counted on, no check is run, then the handler of its
; state from the table at $BAE5.
; HOW: JSRs to the routines loaded at those addresses, then the table jump.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckedJump18DC2D0:
.a8
.i8
    inc OBJ_WORK_D,x
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckedJump18DC2D0Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (ZeroPage)

; @original NextStateWhenXHighZero161C 70:BB90
; WHAT IT DOES: A handler of Stage 0E's overlay that the disassembly has no routine for (the bytes at 70:BB90: LDA,
; BNE, INC, RTS): goes to the next state when the object's X high byte is zero.
; HOW: Read from the disc image (the disassembly lists no routine here). The X high byte is read alone (byte data), the slot doubled in X.
; Entry: X object. Exit: the new state's N and Z, or the X high byte's.
NextStateWhenXHighZero161C:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda OBJ_X+1,x
    plx
    ora #$00
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original CheckedJump0EBF592Check0 71:D5BE
; WHAT IT DOES: A check CheckedJump0EBF592 runs (Stage 09; the disassembly has no routine at 71:D5BE): in state 5
; counts the word OBJ_WORK_F:OBJ_WORK_G down; at zero sets the state 8.
; HOW: Read from the disc image (the disassembly lists no routine here). OBJ_WORK_F and OBJ_WORK_G are two separate byte arrays (not a word), so the count stays in bytes.
; Entry: X object. Exit: the state's store, or the last test's flags.
CheckedJump0EBF592Check0:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bne @at0
    lda OBJ_WORK_G,x
    sec
    sbc #$01
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc #$00
    sta OBJ_WORK_F,x
    ora OBJ_WORK_G,x
    bne @at0
    lda #$08
    sta OBJ_STATE,x
@at0:
    rts

; @original CheckedJump0EBF592Check1 71:D5E1
; WHAT IT DOES: A check CheckedJump0EBF592 runs (Stage 09; the disassembly has no routine at 71:D5E1): when
; OBJ_HIT_STATUS has bit 7 set and the state is under 9, stops the hit box and the animation, sets sprite set 3, frame
; 0, the Y speed $FEFE and the state 9.
; HOW: Read from the disc image (the disassembly lists no routine here). OBJ_VY is stored as one 16-bit word.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: the state's store, or the last test's flags.
CheckedJump0EBF592Check1:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$09
    bcs @at0
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FEFE
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$09
    sta OBJ_STATE,x
@at0:
    rts

; @disc load scene 27
; @disc code CheckedJump072C58BHandlers 70:BDA3 3 map=4000:69,6000:6A
; @disc load scene 57
; @disc code CheckedJump0E0B040Handlers 70:B061 8 map=4000:69,6000:6A pick=B27B:LandThenNextState,B286:NearStateElseCount0E0B,B36F:FarStateElseCount0E0B,B389:JumpByPhaseTable0E0B389,B6CD:KeepLastPointLandSubstate0E0B
; @disc code CheckedJump0E0C4A8Handlers 70:BCBD 5 map=4000:69,6000:6A pick=BCFA:ListThenScatter0E0C
; @disc load scene 60
; @disc code CheckedJump0EBD428Handlers 71:C443 6 map=4000:69,6000:6A pick=C484:LoadAtSideWithPartner0EBD,C0BD:FrameByWorkOrRun0EBD
; @disc code CheckedJump0EBD599Handlers 71:C5B1 6 map=4000:69,6000:6A pick=C619:ListCountThenNext0EBD
; @disc code CheckedJump0EBF0C5Handlers 71:D0DD 7 map=4000:69,6000:6A
; @disc code CheckedJump0EBF592Handlers 71:D5AA 10 map=4000:69,6000:6A pick=D760:LandAnimateByRise0EBF
; @disc load scene 66
; @disc code CheckedJump101B066Handlers 70:B07E 5 map=4000:69,6000:6A pick=B17B:ScatterEightThenClearPair101B
; @disc code CheckedJump101B43CHandlers 70:B454 12 map=4000:69,6000:6A pick=B5AB:LandInTwoSteps101B,B483:SplitInTwo101B
; @disc code CheckedJump101C289Handlers 70:BAA4 5 map=4000:69,6000:6A pick=BB81:JumpByPhaseTable101C381,BD04:StartRowThenClear101C
; @disc code CheckedJump101C64BHandlers 70:BE66 5 map=4000:69,6000:6A pick=BE70:LoadThenTakeBit7_101C,BB81:JumpByPhaseTable101C381,BD04:StartRowThenClear101C
; @disc code CheckedJump101C76EHandlers 70:BF86 6 map=4000:69,6000:6A
; @disc code CheckedJump101D3EBHandlers 71:C403 6 map=4000:69,6000:6A pick=C45C:LoadAndStartC0_101D,C4E8:OrbitSlot1F_101D
; @disc code CheckedJump101E671Handlers 71:CE89 3 map=4000:69,6000:6A
; @disc load scene 72
; @disc code CheckedJump117B515Handlers 70:B52D 7 map=4000:69,6000:6A pick=B5AE:ChargeWhenPlayerNearB,B63D:PickStateByPlayerDistanceC,B89D:WaitThenState2C
; @disc code CheckedJump117C19BHandlers 70:B9B3 10 map=4000:69,6000:6A pick=BA19:StartFlyerAtRandom,BABE:SwoopOnCosineC,BB8C:LandAnimateByRise117C,BC6F:StepAlongXUntilWorkE117C,BD48:BounceTwiceOnLanding117C,BDE1:ThrowThenLandRow117C
; @disc code CheckedJump117C653Handlers 70:BE74 9 map=4000:69,6000:6A pick=BFC6:WalkBackUntilFar117C,BFE2:JumpByPhaseTable117C7E2,A8BC:BounceThenOpen117A
; @disc load scene 75
; @disc code CheckedJump12DB418Handlers 70:B430 5 map=4000:69,6000:6A pick=B45F:FlickerIn12DB,B533:JumpByPhaseTable12DB533
; @disc code CheckedJump12DC0C8Handlers 70:B8DD 3 map=4000:69,6000:6A pick=B96F:DebrisFallThenGround12DC
; @disc code CheckedJump12DD358Handlers 71:C373 6 map=4000:69,6000:6A
; @disc code CheckedJump12DE24CHandlers 71:CA67 6 map=4000:69,6000:6A pick=CADF:LandThenHittable12DE,CB13:WalkFaceNearToState3_12DE
; @disc load scene 81
; @disc code CheckedJump161B2E2Handlers 70:B2F4 4 map=4000:69,6000:6A
; @disc code CheckedJump161B31FHandlers 70:B337 5 map=4000:69,6000:6A pick=B4BE:SpitThenRest161B,B533:FallToFloorOne161B
; @disc code CheckedJump161B605Handlers 70:B61D 4 map=4000:69,6000:6A pick=B63D:LoadThenSet161B_63D,B646:SpawnWhileWaiting161B,B68D:HomingHead161B
; @disc code CheckedJump161C2C4Handlers 70:BADF 8 map=4000:69,6000:6A pick=BC91:StepAwayUntilFar161C,BCB0:JumpByPhaseTable161C4B0
; @disc load scene 87
; @disc code CheckedJump18DC011Handlers 70:B829 9 map=4000:69,6000:6A pick=B839:ChooseByEdge18DC,B882:ListThenSpawn27_18DC,B8B6:SpawnWhenSlot24Gone18DC,B990:CountThenState6_18DC
; @disc code CheckedJump18DC2D0Handlers 70:BAE5 5 map=4000:69,6000:6A
