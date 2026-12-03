; Converted from asm/rondo/object/check_jump_b.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX...) are one word for the
; original's low and high byte arrays: reached as 16-bit words with the slot doubled in Y.

.p816
.include "state.inc"
.include "slot.inc"

.export CheckThenJump05CB382, CheckThenJump09EC03C, CheckThenJump0E0C0CC, CheckThenJump0EBE17E
.export ToState6WhenHitBit7, CheckThenJump0EBE652, CheckThenJump0EBF472, CheckThenJump0EC0264
.export RiseWhenHitBit7_0EC0, CheckThenJump101D285, HoldWhenHitBit7_101D, CheckThenJump10CC10D
.export HitBoxByFrame10CC, CheckThenJump117C0CB, CheckThenJump117D39D, CheckThenJump117E7F7
.export StartPiecesWhenHit117F, CheckThenJump13FB7AF, HoldNearLevelX13FB, CheckThenJump161B7A3
.export PlaceChain16CC, CheckThenJump16CC165, CountDownThenNextState0EBF4A8, CheckThenJump0EBF472Check

.segment "CODE"
.a8
.i8

; @original CheckThenJump05CB382 70:B382
; WHAT IT DOES: An object's dispatcher (Secret stage 02): the overlay's check at $B58D, then the handler of its phase
; from the table at $B397.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump05CB382:
.a8
.i8
    CALL SoundEvery32Frames
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump05CB382States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original CheckThenJump09EC03C 70:B83C
; WHAT IT DOES: An object's dispatcher (Secret stage 05): the overlay's check at $B859, then the handler of its state
; from the table at $B851.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump09EC03C:
.a8
.i8
    CALL RaiseStateAfterSlot10
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump09EC03CStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original CheckThenJump0E0C0CC 70:B8CC
; WHAT IT DOES: An object's dispatcher (Secret stage 08): the overlay's check at $B8F1, then the handler of its state
; from the table at $B8E1.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump0E0C0CC:
.a8
.i8
    CALL StopWhenSlot16Marked0E0C
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump0E0C0CCStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original CheckThenJump0EBE17E 71:C97E
; WHAT IT DOES: An object's dispatcher (Stage 09): the overlay's check at $C9A1, then the handler of its state from
; the table at $C993.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump0EBE17E:
.a8
.i8
    jsr ToState6WhenHitBit7
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump0EBE17EStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original ToState6WhenHitBit7 71:C9A1
; WHAT IT DOES: Takes the object to state 6 once bit 7 of its OBJ_HIT_STATUS is set.
; HOW: One test and store. Stage 0E's overlay holds the same bytes at $B7C6.
; Entry: X object. Exit: A 0 (Z set) or 6; X, Y, C and V kept.
ToState6WhenHitBit7:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original CheckThenJump0EBE652 71:CE52
; WHAT IT DOES: An object's dispatcher (Stage 09): the overlay's check at $CE6D, then the handler of its state from
; the table at $CE67.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump0EBE652:
.a8
.i8
    CALL HitBoxByFrameTableCE8F
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump0EBE652States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original CheckThenJump0EBF472 71:D472
; WHAT IT DOES: An object's dispatcher (Stage 09): the overlay's check at $D491, then the handler of its state from
; the table at $D487.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump0EBF472:
.a8
.i8
    jsr CheckThenJump0EBF472Check
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump0EBF472States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original CheckThenJump0EC0264 71:DA64
; WHAT IT DOES: An object's dispatcher (Stage 09): the overlay's check at $DA81, then the handler of its state from
; the table at $DA79.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump0EC0264:
.a8
.i8
    jsr RiseWhenHitBit7_0EC0
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump0EC0264States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original RiseWhenHitBit7_0EC0 71:DA81
; WHAT IT DOES: In states under 3, once bit 7 of its OBJ_HIT_STATUS is set: the hit box off, sprite set 3, frame 0, an
; upward speed and state 3 (Stage 09's overlay).
; HOW: Two tests and the stores. OBJ_VY = $FEFE is one 16-bit store.
; Entry: X object. Exit: as the last test, or A 3; C from the state's compare; X, Y and V kept.
RiseWhenHitBit7_0EC0:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$03
    bcs @at0
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FEFE
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original CheckThenJump101D285 71:C285
; WHAT IT DOES: An object's dispatcher (Stage 0A): the overlay's check at $C2A2, then the handler of its state from
; the table at $C29A.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump101D285:
.a8
.i8
    jsr HoldWhenHitBit7_101D
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump101D285States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original HoldWhenHitBit7_101D 71:C2A2
; WHAT IT DOES: In states under 3, once bit 7 of its OBJ_HIT_STATUS is set: OBJ_WORK_D $40, frame $AA, state 3 and the
; hit box off (Stage 0A's overlay).
; HOW: Two tests and the stores.
; Entry: X object. Exit: as the last test, or A 3; C from the state's compare; X, Y and V kept.
HoldWhenHitBit7_101D:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$03
    bcs @at0
    lda #$40
    sta OBJ_WORK_D,x
    lda #$AA
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_HITBOX_ON,x
@at0:
    rts

; @original CheckThenJump10CC10D 70:B90D
; WHAT IT DOES: An object's dispatcher (Secret stage 0A): the overlay's check at $B936, then the handler of its phase
; from the table at $B922.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump10CC10D:
.a8
.i8
    jsr HitBoxByFrame10CC
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump10CC10DStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original HitBoxByFrame10CC 70:B936
; WHAT IT DOES: Gives the object the hit box of its frame, from $94 on (secret stage 0A's overlay).
; HOW: Four bytes of the table at $B958 by four times the frame less $94.
; Entry: X object. Exit: A the half height, N and Z from it, Y the row's offset, C from the second shift, V from the
; subtract.
HitBoxByFrame10CC:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$94
    asl a
    asl a
    tay
    lda HitBoxByFrame10CCBoxes,y
    sta OBJ_HITBOX_DX,x
    lda HitBoxByFrame10CCBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda HitBoxByFrame10CCBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxByFrame10CCBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original CheckThenJump117C0CB 70:B8CB
; WHAT IT DOES: An object's dispatcher (Stage 0B): the overlay's check at $B8EA, then the handler of its state from
; the table at $B8E0.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump117C0CB:
.a8
.i8
    CALL CountdownThenState4B
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump117C0CBStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original CheckThenJump117D39D 71:C39D
; WHAT IT DOES: An object's dispatcher (Stage 0B): the overlay's check at $C3B6, then the handler of its state from
; the table at $C3B2.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump117D39D:
.a8
.i8
    CALL AnimateAlongListC3C2
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump117D39DStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original CheckThenJump117E7F7 71:CFF7
; WHAT IT DOES: An object's dispatcher (Stage 0B): the overlay's check at $D016, then the handler of its state from
; the table at $D00C.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump117E7F7:
.a8
.i8
    jsr StartPiecesWhenHit117F
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump117E7F7States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original StartPiecesWhenHit117F 71:D016
; WHAT IT DOES: Once bit 7 of its OBJ_HIT_STATUS is set (Stage 0B's overlay): the next slot becomes kind $9C, the six
; after it get OBJ_WORK_N from the table at $D054 with their hit boxes off and pace bits kept to $87, and the object
; goes to state 4 with no frame or hit box.
; HOW: A loop over six slots, X kept on the stack.
; Entry: X object, not yet in state 4 for anything to happen. Exit: A 4 or as the test; X kept, Y 6, C set.
StartPiecesWhenHit117F:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$04
    beq @at0
    phx
    inx
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    inx
    ldy #$00
@at1:
    lda StartPiecesWhenHit117FPieces,y
    sta OBJ_WORK_N,x
    stz OBJ_HITBOX_ON,x
    lda OBJ_PACE,x
    and #$87
    sta OBJ_PACE,x
    inx
    iny
    cpy #$06
    bcc @at1
    plx
    stz OBJ_HITBOX_ON,x
    stz OBJ_FRAME,x
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original CheckThenJump13FB7AF 70:B7AF
; WHAT IT DOES: An object's dispatcher (Secret stage 0C): the overlay's check at $B7CE, then the handler of its phase
; from the table at $B7C4.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump13FB7AF:
.a8
.i8
    jsr HoldNearLevelX13FB
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump13FB7AFStates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original HoldNearLevelX13FB 70:B7CE
; WHAT IT DOES: Keeps the object's level X near $03xx (secret stage 0C's overlay): below $033D it moves half a dot
; right, on another screen from $44 of the low byte half a dot left; its X velocity is then cleared.
; HOW: The level X from the scroll and the object's screen X; one ApplyVelocityX. The level X is one 16-bit add (ScrollX low, ScrollXHiScreen as the high half built with xba; OBJ_X as a word; C identical), its low half stored and its high half compared; OBJ_VX is set by 16-bit stores and cleared with A and flags kept (pha/php).
; Entry: X object. Exit: as the last compare or the move; X kept.
HoldNearLevelX13FB:
.a8
.i8
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
    .a16
    clc
    adc OBJ_X,y
    sep #$20
    .a8
    sta <zTemp00
    xba
    cmp #$03
    beq @at0
    lda <zTemp00
    cmp #$44
    bcc @at1
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF80
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecApplyVelocityX
    bra @at1
@at0:
    lda <zTemp00
    cmp #$3D
    bcs @at1
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0080
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecApplyVelocityX
@at1:
    php
    pha
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    pla
    plp
    rts

; @original CheckThenJump161B7A3 70:B7A3
; WHAT IT DOES: An object's dispatcher (Stage 0E): the overlay's check at $B7C6, then the handler of its state from
; the table at $B7B8.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump161B7A3:
.a8
.i8
    CALL State6WhenBit7_161B
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump161B7A3States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original PlaceChain16CC 70:B912
; WHAT IT DOES: Places the chain of slots $15 down to $11 (secret stage 0A's overlay): the first from slot $16 with a
; Y offset by slot $16's frame, each next from the slot above 8 dots down, each then moved by its angle's velocity.
; HOW: CopyObjectPlaceBack, ApplyVelocityY, SetVelocityFromAngle with the angle OBJ_WORK_D (speed zTemp00-01), the X OBJ_VY gets its high byte alone (byte data); the speed word $0600 is one 16-bit store; OBJ_VX is halved with the sign kept as a 16-bit arithmetic shift right (cmp #$8000 / ror a).
; velocity halved with its sign, ApplyVelocity.
; Entry: nothing but X to keep. Exit: X restored, N and Z from it; C set; A, Y and V as the last calls left them.
PlaceChain16CC:
.a8
.i8
    phx
    ldx #$15
@at2:
    cpx #$15
    bne @at0
    ldy #$16
    CALL VecCopyObjectPlaceBack
    lda OBJ_FRAME+22
    sec
    sbc #$0C
    tay
    lda PlaceChain16CCDrops,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    bra @at1
@at0:
    txa
    tay
    iny
    CALL VecCopyObjectPlaceBack
    txa
    asl a
    tay
    lda #$08
    sta OBJ_VY+1,y
@at1:
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #$0600
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    cmp #$8000
    ror a
    sta OBJ_VX,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    dex
    cpx #$10
    beq :+
    jmp @at2
    :
    plx
    rts

; @original CheckThenJump16CC165 70:B965
; WHAT IT DOES: An object's dispatcher (Secret stage 0E): the overlay's check at $B912, then the handler of its phase
; from the table at $B97A.
; HOW: JSR to the routine loaded at the check's address, then the table jump. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: as the code jumped to; A the handler's high byte, Y the doubled value.
CheckThenJump16CC165:
.a8
.i8
    jsr PlaceChain16CC
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CheckThenJump16CC165States,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (ZeroPage)

; @original CountDownThenNextState0EBF4A8 71:D4A8
; WHAT IT DOES: A handler of Stage 09's overlay that the disassembly has no routine for (the bytes at 71:D4A8: DEC,
; BNE, INC, RTS): counts OBJ_WORK_D down; at zero goes to the next state.
; HOW: Read from the disc image (the disassembly lists no routine here).
; Entry: X object. Exit: the new state's N and Z, or the decrement's.
CountDownThenNextState0EBF4A8:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original CheckThenJump0EBF472Check 71:D491
; WHAT IT DOES: The overlay's check CheckThenJump0EBF472 runs (Stage 09; the disassembly has no routine at 71:D491):
; counts OBJ_WORK_E down; at zero sets the state 4.
; HOW: Read from the disc image (the disassembly lists no routine here). The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X object. Exit: the state's store, or the decrement's flags.
CheckThenJump0EBF472Check:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @disc load scene 24
; @disc code CheckThenJump05CB382States 70:B397 5 map=4000:69,6000:6A
; @disc load scene 39
; @disc code CheckThenJump09EC03CStates 70:B851 4 map=4000:69,6000:6A pick=B86D:StartChainLink,B89C:ChainSwings
; @disc load scene 57
; @disc code CheckThenJump0E0C0CCStates 70:B8E1 8 map=4000:69,6000:6A pick=B9C2:TurnTowardPlayerAndMove
; @disc load scene 60
; @disc code CheckThenJump0EBE17EStates 71:C993 7 map=4000:69,6000:6A pick=CC44:RetreatFar0EBE
; @disc code CheckThenJump0EBE652States 71:CE67 3 map=4000:69,6000:6A
; @disc code CheckThenJump0EBF472States 71:D487 4 map=4000:69,6000:6A
; @disc code CheckThenJump0EC0264States 71:DA79 4 map=4000:69,6000:6A
; @disc load scene 66
; @disc code CheckThenJump101D285States 71:C29A 4 map=4000:69,6000:6A
; @disc load scene 69
; @disc code CheckThenJump10CC10DStates 70:B922 10 map=4000:69,6000:6A pick=BA1C:ArmedPace10CC,BB8F:LandUnlessPast10CC,BBFA:FallCountThenShoot10CC,BC68:ListThenSubstate1_10CC
; @disc bytes HitBoxByFrame10CCBoxes 70:B958 104
; @disc load scene 72
; @disc code CheckThenJump117C0CBStates 70:B8E0 5 map=4000:69,6000:6A pick=B90A:OrbitStepBack117C
; @disc code CheckThenJump117D39DStates 71:C3B2 2 map=4000:69,6000:6A
; @disc code CheckThenJump117E7F7States 71:D00C 4 map=4000:69,6000:6A
; @disc bytes StartPiecesWhenHit117FPieces 71:D054 8
; @disc load scene 78
; @disc code CheckThenJump13FB7AFStates 70:B7C4 5 map=4000:69,6000:6A pick=B80E:DropMarkerAtPlayer13FC,B870:ProbeSpawnListWhenAlone13FC,B89F:ListThenRaster13FC
; @disc load scene 81
; @disc code CheckThenJump161B7A3States 70:B7B8 7 map=4000:69,6000:6A pick=B7D3:StartWorkD50_161B,B7ED:DriftTowardUntilNear161B,B934:JumpByPhaseTable161C134
; @disc load scene 84
; @disc bytes PlaceChain16CCDrops 70:B95B 16
; @disc code CheckThenJump16CC165States 70:B97A 5 map=4000:69,6000:6A pick=B9BD:ListRiseFasterThenClear16CC,BA04:ListSpawnWhileCount16CC,BA2F:ListThenRiseFaster16CC
