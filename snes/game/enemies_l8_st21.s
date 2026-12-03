; enemies_l8_st21: asm/rondo/object/enemies_l8_st21.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.
; The object table's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached by the slot doubled in an index register (txa / asl a / tay),
; as 16-bit runs where the original handles both halves together, and as 8-bit accesses of one half where the original uses only that byte.

.p816
.include "state.inc"
.include "huc.inc"

.export LoadRecordSplitIntoFourAndClear, LoadRecordThenFollowScroll, BreakIntoPiecesAtFifthHit
.export StartPieceWithSpeedFromTable, LoadRecordFlipByPlayerThenFall, LoadRecordThenClearAtSubStep3
.export SoundWhenHurtThenFlag, SoundAndState6WhenFlagged, LoadRecordFrame0D, ClearFourAtScreen2, MoveUpUntilY40
.export CountDownThenCopyPhase, ResetPieceAndAdvance

.segment "CODE"
.a8
.i8

; @original LoadRecordSplitIntoFourAndClear 70:B07D
; WHAT IT DOES: Sets OBJ_SPRITE_FLIP of slot 0 to $C0, loads the record and records the event, starts four objects of
; type $A6 in the slots after this one at its place (the second and fourth with bit 7 of OBJ_X_LO set, the third and
; fourth one screen on in X) and clears itself.
; HOW: LoadObjectRecord, RecordObjectEvent, four StartObjectAtPlace calls, a tail jump into ClearObject. 16-bit: each new
; slot's OBJ_X in one run (OR $0080 for "bit 7 of the low byte"; add $0100 for "INC of the high byte", which wraps inside the high
; byte exactly as the word add does; the slot doubled in X, X kept on the stack). No flag or A is read after: the next
; instruction loads A, and ClearObject begins with stores.
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordSplitIntoFourAndClear:
    .a8
    .i8
    lda #$C0
    sta OBJ_SPRITE_FLIP
    CALL VecLoadObjectRecord
    CALL VecRecordObjectEvent
    txa
    inc a
    tay
    lda #$A6
    CALL VecStartObjectAtPlace
    iny
    lda #$A6
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    ora #$0080
    sta OBJ_X,x
    sep #$20
    .a8
    plx
    iny
    lda #$A6
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    clc
    adc #$0100
    sta OBJ_X,x
    sep #$20
    .a8
    plx
    iny
    lda #$A6
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    clc
    adc #$0100
    ora #$0080
    sta OBJ_X,x
    sep #$20
    .a8
    plx
    JUMP VecClearObject

; @original LoadRecordThenFollowScroll 70:B0BF
; WHAT IT DOES: In state 0 loads the record and keeps the object's X in OBJ_WORK_D and OBJ_WORK_E. Later it sets its
; screen X to that spot less the scroll plus a quarter of the scroll (the scroll's pair of bytes shifted right 3
; times), so it moves slowly against the scroll.
; HOW: LoadObjectRecord. 16-bit: OBJ_X copied to OBJ_WORK_D/E (A16 loaded, low byte stored, XBA, high byte stored); the scroll
; word is built from ScrollXHiScreen:ScrollX (two separate bytes), shifted right 3 and masked with $003F (the original's 8-bit
; chain puts only bit 0 of the high byte into the result's bit 5), added to OBJ_WORK_E:OBJ_WORK_D, the scroll word subtracted
; and the sum stored in OBJ_X in one run. A, N, Z, C differ from the original's last SBC; nothing after the RTS reads them (the
; object loop); Y is kept.
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordThenFollowScroll:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    sep #$20
    .a8
    sta OBJ_WORK_D,x
    xba
    sta OBJ_WORK_E,x
    ply
    rts
@at0:
    phy
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
    .a16
    pha
    lsr a
    lsr a
    lsr a
    and #$003F
    sta OBJ_X,y
    sep #$20
    .a8
    lda OBJ_WORK_E,x
    xba
    lda OBJ_WORK_D,x
    rep #$20
    .a16
    clc
    adc OBJ_X,y
    sec
    sbc 1,s
    sta OBJ_X,y
    pla
    sep #$20
    .a8
    ply
    rts

; @original BreakIntoPiecesAtFifthHit 70:B100
; WHAT IT DOES: In state 0 loads the record. Once the object has taken 5 hits it records its event, plays sound $12,
; takes the kind of OBJ_START_ARG, sets OBJ_INVULN_TIMER $10, goes to state 0, drops $28 in Y, clears its frame and
; starts an object of type $9B in a free slot of $50 to $53, then four pieces (StartPieceWithSpeedFromTable for the
; numbers 0 to 3).
; HOW: LoadObjectRecord, RecordObjectEvent, SoundCommand, FindFreeSlotFrom50, StartObjectAtPlace, four calls. OBJ_Y's low byte
; gets $D8 added with no carry into the high byte (the original adds the low byte only): an 8-bit access of that byte.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
BreakIntoPiecesAtFifthHit:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @LB108
    JUMP VecLoadObjectRecord
@LB108:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    CALL VecRecordObjectEvent
    lda #$12
    CALL VecSoundCommand
    lda OBJ_START_ARG,x
    sta OBJ_KIND,x
    lda #$10
    sta OBJ_INVULN_TIMER,x
    stz OBJ_STATE,x
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    clc
    adc #$D8
    sta OBJ_Y,y
    ply
    stz OBJ_FRAME,x
    CALL VecFindFreeSlotFrom50
    bcc @at0
    lda #$9B
    CALL VecStartObjectAtPlace
    stz <zTemp00
    jsr StartPieceWithSpeedFromTable
    inc <zTemp00
    jsr StartPieceWithSpeedFromTable
    inc <zTemp00
    jsr StartPieceWithSpeedFromTable
    inc <zTemp00
    jsr StartPieceWithSpeedFromTable
@at0:
    rts

; @original StartPieceWithSpeedFromTable 70:B150
; WHAT IT DOES: Starts an object of type $A4 in a free slot of $20 to $3F at the object's place, $28 lower, with
; OBJ_START_ARG the number in zTemp00 plus 3 and the speed from the table at $B18A by twice that number.
; HOW: FindFreeSlotFrom20, StartObjectAtPlace, table reads, stores between a PHX and a PLX. 16-bit: OBJ_VX and OBJ_VY each
; copied from the table's word in one load and store (X the new slot doubled, Y twice zTemp00); OBJ_Y's low byte gets $28 added
; as an 8-bit access (no carry into the high byte in the original). Y and X are given back; A, N and Z at the RTS are not read
; (the original's are the VY high byte); tables read from the disc (@disc).
; Entry: X object, zTemp00 the number. Exit: as the last instruction that ran.
StartPieceWithSpeedFromTable:
    .a8
    .i8
    CALL VecFindFreeSlotFrom20
    bcs :+
    rts
:
    lda #$A4
    CALL VecStartObjectAtPlace
    phx
    phy
    tya
    asl a
    tax
    lda OBJ_Y,x
    clc
    adc #$28
    sta OBJ_Y,x
    lda <zTemp00
    clc
    adc #$03
    sta OBJ_START_ARG,y
    lda <zTemp00
    asl a
    tay
    rep #$20
    .a16
    lda StartPieceWithSpeedFromTableVxLo,y
    sta OBJ_VX,x
    lda StartPieceWithSpeedFromTableVyLo,y
    sta OBJ_VY,x
    sep #$20
    .a8
    ply
    plx
    rts

; @original LoadRecordFlipByPlayerThenFall 70:B19A
; WHAT IT DOES: In state 0 loads the record, takes OBJ_START_ARG as its frame and, when the player is on the left
; side, faces left and negates (bytes inverted) its speed. Later it falls (ApplyGravity) and moves.
; HOW: LoadObjectRecord, SideOfPlayer, ApplyGravity, a tail jump into ApplyVelocity. 16-bit: OBJ_VX inverted as one word
; (EOR $FFFF); A, N, Z at the RTS differ from the original's (its high byte) and are not read; Y is kept.
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordFlipByPlayerThenFall:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    CALL VecSideOfPlayer
    lsr a
    bcc @at1
    lda #$01
    sta OBJ_FACING_LEFT,x
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    eor #$FFFF
    sta OBJ_VX,y
    sep #$20
    .a8
    ply
@at1:
    rts
@at0:
    CALL VecApplyGravity
    JUMP VecApplyVelocity

; @original LoadRecordThenClearAtSubStep3 70:B1CA
; WHAT IT DOES: In state 0 loads the record. Later, when the sub-mode's step is 3, clears OBJ_SPRITE_FLIP of slot 0
; and clears the object.
; HOW: LoadObjectRecord, a compare, a store, a tail jump into ClearObject.
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordThenClearAtSubStep3:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda <zSubStep
    cmp #$03
    bne @at1
    stz OBJ_SPRITE_FLIP
    JUMP VecClearObject
@at1:
    rts

; @original SoundWhenHurtThenFlag 70:B395
; WHAT IT DOES: When bit 7 of OBJ_HIT_STATUS is clear and the object has taken 5 hits plays sound $D2 and, when
; OBJ_HEALTH of slot $10 is below 8, sets it to 5, sets OBJ_WORK_H to 5 and sets bit 7 of OBJ_HIT_STATUS.
; HOW: Tests, SoundCommand, stores.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. The stores past the last compare ran
; in no script; the draft stops there.
SoundWhenHurtThenFlag:
    .a8
    .i8
    lda OBJ_HIT_STATUS,x
    and #$80
    bne @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lda #$D2
    CALL VecSoundCommand
    lda OBJ_HEALTH+16
    cmp #$08
    bcs @at0
    lda #$05
    sta OBJ_HEALTH+16
    sta OBJ_WORK_H,x
    lda #$80
    ora OBJ_HIT_STATUS,x
    sta OBJ_HIT_STATUS,x
@at0:
    rts

; @original SoundAndState6WhenFlagged 70:B3C0
; WHAT IT DOES: Outside state 6: when bit 7 of OBJ_HIT_STATUS is set plays sound $D3, goes to state 6 and copies
; OBJ_WORK_H to OBJ_HEALTH; otherwise copies OBJ_HEALTH to OBJ_WORK_H.
; HOW: Compares, SoundCommand, copies.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. The flagged arm ran in no script; the
; draft stops there.
SoundAndState6WhenFlagged:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$06
    beq @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @LB3E5
    lda #$D3
    CALL VecSoundCommand
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_HITBOX_ON,x
    lda OBJ_WORK_H,x
    sta OBJ_HEALTH,x
    rts
@LB3E5:
    lda OBJ_HEALTH,x
    sta OBJ_WORK_H,x
@at0:
    rts

; @original LoadRecordFrame0D 70:B40C
; WHAT IT DOES: Loads the object's record and sets its frame $0D.
; HOW: LoadObjectRecord and a store.
; Entry: X object. Exit: A $0D, Y 11, C from the record.
LoadRecordFrame0D:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$0D
    sta OBJ_FRAME,x
    rts

; @original ClearFourAtScreen2 70:B415
; WHAT IT DOES: When the sub-mode is 1 and the scroll's screen byte is 2, sets the scroll's X limit low byte $80 and
; zRasterStage 3, clears slots $40 to $43, gives the object the Y speed -$0080 and goes to the next state.
; HOW: Two compares, ClearObjectInY four times, stores, an INC. The 65816 form: the object's word fields by the slot
; doubled.
; Entry: X object. Exit: as the last instruction that ran.
ClearFourAtScreen2:
    .a8
    .i8
    lda <zGameSubMode
    cmp #$01
    bne @at0
    lda ScrollXHiScreen
    cmp #$02
    bne @at0
    lda #$80
    sta ScrollXMaxLo
    lda #$03
    sta <zRasterStage
    ldy #$40
    CALL VecClearObjectInY
    iny
    CALL VecClearObjectInY
    iny
    CALL VecClearObjectInY
    iny
    CALL VecClearObjectInY
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF80
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    inc OBJ_STATE,x
@at0:
    rts

; @original MoveUpUntilY40 70:B44A
; WHAT IT DOES: Moves the object along Y; once its Y low byte is below $40 sets OBJ_WORK_D 2 and goes to the next
; state.
; HOW: ApplyVelocityY, a compare, a store, an INC. The 65816 form: the object's word fields by the slot doubled
; (OBJ_Y low byte only: an 8-bit access).
; Entry: X object. Exit: as the last instruction that ran.
MoveUpUntilY40:
    .a8
    .i8
    CALL VecApplyVelocityY
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    ply
    cmp #$40
    bcs @at0
    lda #$02
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original CountDownThenCopyPhase 70:B50B
; WHAT IT DOES: Counts OBJ_WORK_E down; when it is 0 (or reaches 0) sets OBJ_SUBSTATE from OBJ_WORK_P.
; HOW: A test, a memory decrement, a copy.
; Entry: X object. Exit: as the last instruction that ran.
CountDownThenCopyPhase:
    .a8
    .i8
    lda OBJ_WORK_E,x
    beq @at0
    dec OBJ_WORK_E,x
    bne @at1
@at0:
    lda OBJ_WORK_P,x
    sta OBJ_SUBSTATE,x
@at1:
    rts

; @original ResetPieceAndAdvance 70:B51C
; WHAT IT DOES: Clears OBJ_WORK_L, sets OBJ_WORK_M $80 and OBJ_WORK_G $E0 and goes to the next OBJ_SUBSTATE.
; HOW: Stores and an INC.
; Entry: X object. Exit: A $E0, N and Z from the new OBJ_SUBSTATE.
ResetPieceAndAdvance:
    .a8
    .i8
    lda #$00
    sta OBJ_WORK_L,x
    lda #$80
    sta OBJ_WORK_M,x
    lda #$E0
    sta OBJ_WORK_G,x
    inc OBJ_SUBSTATE,x
    rts

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 26
; @disc bytes StartPieceWithSpeedFromTableVxLo 70:B18A 16
; @disc bytes StartPieceWithSpeedFromTableVyLo 70:B192 8
