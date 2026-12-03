; The routine of asm/rondo/object/player_leaves.s that Stage 0 runs and that is not the overlay's bank mapping
; (MapOverlayBanks5And6 and MapOverlayBank7 map banks on the PC Engine and are not converted). Conventions:
; snes/game/player_input.s's head.

.p816
.include "state.inc"
.include "huc.inc"

.export EmptyHandler823B
.export RichterTurnOnPad, CountDownThenStand, RichterReadAtOffset, RichterStateDoubled
.export SetVelocityYFromTable, SetVelocityXFromTable, RichterFlagsAgainstFour, ClearObjectIfOffRange
.export MoveObjectUpBySigned, NegateVelocityXIfFacingLeft, ClearObjectInYAndCopyPlace, StepStageTable9C20
.export HitKindFromBit7, ReportHitUnlessTwo, HitKindFromBit1, LoadRecordThenFrameByKind
.export EmptyHandler9CFC, LoadRecordThenRecordEvent, ReportHitToStage, StoreHitFromTable
.export TileHalfStepAAt9A93, TileHalfStepBAt9AA7, TileNudgeAt9C82, TileLift7At9C87
.export TileLift6At9C91, TileLift5At9C9B, TileLift4At9CA5, TileLift3At9CAF
.export TileLift2At9CB9, TileLift1At9CC3, MariaStateDoubled, MariaSetVelocityYFromTable
.export MariaSetVelocityXFromTable

.segment "CODE"
.a8
.i8

; @original EmptyHandler823B 6B:823B
; WHAT IT DOES: Nothing: the handler an overlay's table names where an object has nothing to do.
; HOW: Returns at once.
; Entry: any. Exit: all registers and flags kept.
EmptyHandler823B:
.a8
.i8
    rts

; @original RichterTurnOnPad 6D:B0A0
; WHAT IT DOES: Turns the player round when the pad says so: facing right and the pad's bit 7 held turns him left, facing
; left and bit 5 held turns him right; the state then takes the next one from a table.
; HOW: OBJ_FACING_LEFT is the facing; a TST of zPadHeld; the state less 5 indexes the table at $B03B. Converted instruction
; for instruction.
; Entry: nothing. Exit: no turn: A the facing, N, V, Z from the TST. A turn: A the new state, N and Z from it, Y the old
; state less 5, C and V from that subtract.
RichterTurnOnPad:
.a8
.i8
    lda OBJ_FACING_LEFT
    bne @at0
    TST_KEEP $80, zPadHeld
    beq @at1
    inc OBJ_FACING_LEFT
@at2:
    lda OBJ_STATE
    sec
    sbc #$05
    tay
    lda RichterClimbBackStates,y
    sta OBJ_STATE
    rts
@at0:
    TST_KEEP $20, zPadHeld
    beq @at1
    stz OBJ_FACING_LEFT
    bra @at2
@at1:
    rts

; @original CountDownThenStand 6D:B1AA
; WHAT IT DOES: Counts the player's timer in OBJ_HURT_TIMER down; when it reaches zero he stands.
; HOW: DEC of the byte; zero goes on to RichterStand, any other value returns. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: nothing. Exit: counting on, N and Z from the new value; at zero as RichterStand.
CountDownThenStand:
.a8
.i8
    dec OBJ_HURT_TIMER
    beq @at0
    rts
@at0:
    JUMP RichterStand

; @original RichterReadAtOffset 6D:B79E
; WHAT IT DOES: Reads the terrain at a point offset from the player's own X and Y low bytes by a pair from a table.
; HOW: X low plus the table's byte at $B7B1+Y into zTemp00; Y low plus the one at $B7B2+Y becomes the row, its carry the Y
; high's; goes on to RichterReadOnScreen. Converted instruction for instruction. Routines of other files are CALLed. 16-bit: none; the low bytes are added with no carry into a high byte (byte data).
; Entry: Y the table's offset. Exit: as RichterReadOnScreen.
RichterReadAtOffset:
.a8
.i8
    lda OBJ_X
    clc
    adc RichterProbeOffsets,y
    sta <zTemp00
    lda OBJ_Y
    clc
    adc RichterProbeOffsets+1,y
    JUMP RichterReadOnScreen

; @original RichterStateDoubled 6D:BFB4
; WHAT IT DOES: Twice the state of the object Richter's code is running, for a table of words.
; HOW: Reads zRichterObject, the object's state, shifts it left. Converted instruction for instruction.
; Entry: nothing. Exit: A and X the doubled state, N and Z from it, C the state's bit 7. Y, V kept.
RichterStateDoubled:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    asl a
    tax
    rts

; @original SetVelocityYFromTable 6D:BFBC
; WHAT IT DOES: Gives the object a vertical velocity from a table of words, entry A.
; HOW: Y = A doubled; the low byte from $BFCB+Y into OBJ_VY_LO, the high from $BFCC+Y into OBJ_VY_HI. Converted instruction
; for instruction. 16-bit: the table's word is read by Y and stored to OBJ_VY by the slot doubled in one load and store; A the high byte and N, Z from it are made by xba (the original's last load), C the entry's bit 7 kept by PHP/PLP. Also 16-bit: RichterObjectSpeedsY, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the entry, X the object. Exit: A the high byte, N and Z from it, C the entry's bit 7, Y the doubled entry.
SetVelocityYFromTable:
.a8
.i8
    asl a
    tay
    php                         ; C the entry's bit 7
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterObjectSpeedsY,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    plp
    xba                         ; A the high byte, N and Z from it
    rts

; @original SetVelocityXFromTable 6D:BFDD
; WHAT IT DOES: Gives the object a horizontal velocity from a table of words, entry A.
; HOW: Y = A doubled; the low byte from $BFEC+Y into OBJ_VX_LO, the high from $BFED+Y into OBJ_VX_HI. Converted instruction
; for instruction. The slot position words are reached as 16-bit words by the slot doubled. 16-bit: as SetVelocityYFromTable, to OBJ_VX. Also 16-bit: RichterObjectSpeedsX, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry and exit: as SetVelocityYFromTable.
SetVelocityXFromTable:
.a8
.i8
    asl a
    tay
    php                         ; C the entry's bit 7
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda RichterObjectSpeedsX,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    plp
    xba                         ; A the high byte, N and Z from it
    rts

; @original RichterFlagsAgainstFour 6E:C01B
; WHAT IT DOES: Compares the player object's flag byte with 4, for the caller's branch.
; HOW: Loads zRichterObject into X (unused here), the flags of object 0, CMP #4. Converted instruction for instruction.
; Entry: nothing. Exit: X zRichterObject, A the flags, N, Z, C from A less 4. Y, V kept.
RichterFlagsAgainstFour:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_ANIMATION_AT
    cmp #$04
    rts

; @original ClearObjectIfOffRange 6E:C974
; WHAT IT DOES: Empties the object when it is off the map above or below, or far to the side.
; HOW: Y high must be zero; X high zero keeps it; otherwise X low from $40 up to $BF empties it. Converted instruction for
; instruction. The slot position words are reached as 16-bit words by the slot doubled. Routines of other files are CALLed. 16-bit: OBJ_Y and OBJ_X read as words: Y at $0100 or more (the high byte not zero) empties it; X under $0100 keeps it, else its low byte from $40 to $BF empties it. A and the flags the Exit names are read by no caller and are not kept.
; Entry: X object. Exit: kept: A the last byte read, N, Z, C from the last compare; emptied: as the load or compare before
; the jump (ClearObject keeps every register).
ClearObjectIfOffRange:
.a8
.i8
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_Y,x
    cmp #$0100                  ; the high byte not zero
    bcs @at0
    lda OBJ_X,x
    cmp #$0100                  ; the high byte zero keeps it
    bcc @at1
    and #$00FF
    cmp #$0040
    bcc @at1
    cmp #$00C0
    bcc @at0
@at1:
.a16
    sep #$20
.a8
    plx
    rts
@at0:
.a16
    sep #$20
.a8
    plx
    JUMP VecClearObject

; @original MoveObjectUpBySigned 6E:CD67
; WHAT IT DOES: Moves the object up the screen by the signed amount in zTemp02: its Y position less the amount, sign
; extended into the high byte.
; HOW: A 16-bit subtract of zTemp02, read again for the low byte; the high byte takes the borrow, less 1 more when the
; amount is negative ($FF subtracted). The negative arm is untraced (137 of 400 cases reach it, and the draft stops there)
; and is written from the disc's bytes. Converted instruction for instruction. The slot position words are reached by
; (16-bit words by the slot doubled). 16-bit: the amount is sign extended to a word and subtracted from OBJ_Y in one add of its complement with C set (C, V, N the subtract's); A (the Y high byte) and Z differ and the callers load A next or set it. Also 16-bit: OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object, zTemp02 the amount. Exit: A the Y high byte stored, N, Z, C, V from its subtract. X, Y kept.
MoveObjectUpBySigned:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda <zTemp02
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc @at0
    ora #$FF00                  ; the amount sign extended
@at0:
    eor #$FFFF                  ; Y less the amount: Y plus the complement plus 1 (C, V and N as the SBC chain leaves them)
    sec
    adc OBJ_Y,x
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    rts

; @original NegateVelocityXIfFacingLeft 6E:D863
; WHAT IT DOES: Turns the object's horizontal velocity round when its facing byte is set.
; HOW: Reads the facing byte; when it is not zero, goes on to NegateVelocityX. Converted instruction for instruction.
; Routines of other files are CALLed.
; Entry: X the object. Exit: facing zero: A zero, Z. Otherwise as NegateVelocityX.
NegateVelocityXIfFacingLeft:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    bne @at0
    rts
@at0:
    JUMP VecNegateVelocityX

; @original ClearObjectInYAndCopyPlace 6E:D929
; WHAT IT DOES: Empties the object in Y, then gives it the position of the object in X.
; HOW: ClearObjectInY, then four byte copies: X low, X high, Y low, Y high. Converted instruction for instruction. The slot
; position words are reached as 16-bit words by the slot doubled. Routines of other files are CALLed. 16-bit: OBJ_X and OBJ_Y copied as words with both slots doubled in 16-bit index registers (X, Y, C, V kept by the stack; A the Y high byte and N, Z from it by xba, after PLP).
; Entry: X the source object, Y the one to empty. Exit: A the last byte copied, N and Z from it. X, Y, C, V kept.
ClearObjectInYAndCopyPlace:
.a8
.i8
    CALL VecClearObjectInY
    php
    phx
    phy
    rep #$30
.a16
.i16
    txa
    asl a
    tax
    tya
    asl a
    tay
    lda OBJ_X,x
    sta OBJ_X,y
    lda OBJ_Y,x
    sta OBJ_Y,y
    sep #$30
.a8
.i8
    ply
    plx
    plp
    xba                         ; A the Y position's high byte, N and Z from it
    rts

; @original StepStageTable9C20 6B:866A
; WHAT IT DOES: Steps zField82 and sets zField83 from the byte of the table at $9C20 it indexes.
; HOW: INC zField82, read it again as the index, one table read, one store. Converted instruction for instruction.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. C, V kept.
StepStageTable9C20:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StepStageTable9C20Field83s,y
    sta <zField83
    rts

; @original HitKindFromBit7 6B:98A5
; WHAT IT DOES: Gives the hit slot's kind (OBJ_WORK_P) 1 or 2 by bit 7 of the object's OBJ_PACE; kind 2 also sets the slot's
; OBJ_WORK_N to 5; then reports the hit.
; HOW: AND #$80 rotated twice, AND #1, INC, one store, CMP #2; the report as ReportHitToStage. The kind 2 arm is untraced
; (135 of 400 cases reach it and the draft stops there), written from the disc's bytes. Converted instruction for
; instruction.
; Entry: X object, Y the slot. Exit: as StoreHitFromTable.
HitKindFromBit7:
.a8
.i8
    lda OBJ_PACE,x
    and #$80
    rol a
    rol a
    and #$01
    inc a
    sta OBJ_WORK_P,y
    cmp #$02
    bne ReportHitToStage
    lda #$05
    sta OBJ_WORK_N,y
    bra ReportHitToStage

; @original ReportHitUnlessTwo 6B:9876
; WHAT IT DOES: Reports the hit to the stage unless the kind just stored in OBJ_WORK_P is 2.
; HOW: CMP #2 on A; equal returns, otherwise goes on to ReportHitToStage. Converted instruction for instruction. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: WorkByteA, StageHitReport handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind, X object, Y the slot. Exit: equal: A and N, Z, C from the compare; otherwise as StoreHitFromTable.
ReportHitUnlessTwo:
.a8
.i8
    cmp #$02
    beq @at0
    rep #$20
.a16
    lda WorkByteA
    sta StageHitReport
    sep #$20
.a8
    lda HitboxXLo+3
    sta StageHitReport+2
    lda HitboxYLo+3
    sta StageHitReport+3
    lda OBJ_WORK_N,y
    sta OBJ_HIT_TAKEN,x
@at0:
    rts

; @original HitKindFromBit1 6B:9899
; WHAT IT DOES: Gives the hit slot's kind (OBJ_WORK_P) 1 or 2 by bit 1 of the object's OBJ_PACE, then reports the hit.
; HOW: AND #2, LSR, INC, one store, then ReportHitUnlessTwo. Converted instruction for instruction.
; Entry: X object, Y the slot. Exit: as ReportHitUnlessTwo.
HitKindFromBit1:
.a8
.i8
    lda OBJ_PACE,x
    and #$02
    lsr a
    inc a
    sta OBJ_WORK_P,y
    bra ReportHitUnlessTwo

; @original LoadRecordThenFrameByKind 6B:9CED
; WHAT IT DOES: Loads the object's record, then gives it frame 0 or 1 of a two byte table by bit 0 of its next kind.
; HOW: LoadObjectRecord, OBJ_START_ARG and 1, the table at $9CFD; falls into the RTS at $9CFC's neighbour. Converted
; instruction for instruction. Routines of other files are CALLed.
; Entry: X object. Exit: A the frame, N and Z from it, Y the index, C from the load of the record. X kept.
LoadRecordThenFrameByKind:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda LoadRecordThenFrameByKindFrame,y
    sta OBJ_FRAME,x

; @original EmptyHandler9CFC 6B:9CFC
; WHAT IT DOES: Nothing: the handler this overlay's table names where an object has nothing to do.
; HOW: Returns at once. Converted instruction for instruction.
; Entry: any. Exit: all registers and flags kept.
EmptyHandler9CFC:
.a8
.i8
    rts

; @original LoadRecordThenRecordEvent 70:B559
; WHAT IT DOES: Loads the object's record, then marks its event when it is one the save remembers.
; HOW: LoadObjectRecord, then goes on to RecordObjectEvent. Converted instruction for instruction. Routines of other files
; are CALLed.
; Entry: X object. Exit: as RecordObjectEvent.
LoadRecordThenRecordEvent:
.a8
.i8
    CALL VecLoadObjectRecord
    JUMP VecRecordObjectEvent

; @original ReportHitToStage 6B:987A
; WHAT IT DOES: Copies the stream count's two bytes and the hitbox X and Y of slot 3 to the stage's four byte report, then
; gives the object's hit timer its byte.
; HOW: Four read and write pairs, then goes on to StoreHitFromTable. Converted instruction for instruction. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: WorkByteA, StageHitReport handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object, Y the slot. Exit: as StoreHitFromTable.
ReportHitToStage:
.a8
.i8
    rep #$20
.a16
    lda WorkByteA
    sta StageHitReport
    sep #$20
.a8
    lda HitboxXLo+3
    sta StageHitReport+2
    lda HitboxYLo+3
    sta StageHitReport+3

; @original StoreHitFromTable 6B:9892
; WHAT IT DOES: Gives the object's hit timer OBJ_HIT_TAKEN the byte of OBJ_WORK_N at the slot in Y.
; HOW: One read, one write. Converted instruction for instruction.
; Entry: X object, Y the slot. Exit: A the byte, N and Z from it.
StoreHitFromTable:
.a8
.i8
    lda OBJ_WORK_N,y
    sta OBJ_HIT_TAKEN,x
    rts

; @original TileHalfStepAAt9A93 6B:9A93
; WHAT IT DOES: The tiles $83 and up of this overlay: a step of the row that differs between the tile's halves.
; HOW: A pair of bytes in the table at $9AEF by tile, the second for the right half. A and the flags are dead where the
; original tests bit 2 of zTemp00 (BBR2): the test is a plain load and AND.
; Entry: A tile, zTemp00 column, zTemp02 row. Exit: A $81; Y the index; C and V from the add.
TileHalfStepAAt9A93:
.a8
.i8
    sec
    sbc #$83
    asl a
    tay
    lda <zTemp00
    and #$04
    beq @at0
    iny
@at0:
    lda TileHalfStepAAt9A93Terms,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileHalfStepBAt9AA7 6B:9AA7
; WHAT IT DOES: The tiles $8C and up of this overlay: as TileHalfStepAAt9A93, the other way round.
; HOW: A pair of bytes in the table at $9AF7 by tile, the second for the left half. A and the flags are dead where the
; original tests bit 2 of zTemp00 (BBS2): the test is a plain load and AND.
; Entry and exit: as TileHalfStepAAt9A93.
TileHalfStepBAt9AA7:
.a8
.i8
    sec
    sbc #$8C
    asl a
    tay
    lda <zTemp00
    and #$04
    bne @at0
    iny
@at0:
    lda TileHalfStepBAt9AA7Terms,y
    clc
    adc <zTemp02
    sta <zTemp02
    lda #$81
    rts

; @original TileNudgeAt9C82 6B:9C82
; WHAT IT DOES: A tile's handler: the point's row one lower.
; HOW: Increments zTemp02; the handled answer $81 in A. Converted instruction for instruction.
; Entry: zTemp02 row. Exit: A $81, N set, Z clear; C, V and Y kept.
TileNudgeAt9C82:
.a8
.i8
    inc <zTemp02
    lda #$81
    rts

; @original TileLift7At9C87 6B:9C87
; WHAT IT DOES: A tile's handler: the point's row seven higher.
; HOW: A subtract from zTemp02; the handled answer $81 in A. Converted instruction for instruction.
; Entry: zTemp02 row. Exit: A $81; C and V from the subtract; Y kept.
TileLift7At9C87:
.a8
.i8
    lda <zTemp02
    sec
    sbc #$07
    sta <zTemp02
    lda #$81
    rts

; @original TileLift6At9C91 6B:9C91
; WHAT IT DOES: A tile's handler: the point's row six higher.
; HOW: A subtract from zTemp02; the handled answer $81 in A. Converted instruction for instruction.
; Entry and exit: as TileLift7At9C87.
TileLift6At9C91:
.a8
.i8
    lda <zTemp02
    sec
    sbc #$06
    sta <zTemp02
    lda #$81
    rts

; @original TileLift5At9C9B 6B:9C9B
; WHAT IT DOES: A tile's handler: the point's row five higher.
; HOW: A subtract from zTemp02; the handled answer $81 in A. Converted instruction for instruction.
; Entry and exit: as TileLift7At9C87.
TileLift5At9C9B:
.a8
.i8
    lda <zTemp02
    sec
    sbc #$05
    sta <zTemp02
    lda #$81
    rts

; @original TileLift4At9CA5 6B:9CA5
; WHAT IT DOES: A tile's handler: the point's row four higher.
; HOW: A subtract from zTemp02; the handled answer $81 in A. Converted instruction for instruction.
; Entry and exit: as TileLift7At9C87.
TileLift4At9CA5:
.a8
.i8
    lda <zTemp02
    sec
    sbc #$04
    sta <zTemp02
    lda #$81
    rts

; @original TileLift3At9CAF 6B:9CAF
; WHAT IT DOES: A tile's handler: the point's row three higher.
; HOW: A subtract from zTemp02; the handled answer $81 in A. Converted instruction for instruction.
; Entry and exit: as TileLift7At9C87.
TileLift3At9CAF:
.a8
.i8
    lda <zTemp02
    sec
    sbc #$03
    sta <zTemp02
    lda #$81
    rts

; @original TileLift2At9CB9 6B:9CB9
; WHAT IT DOES: A tile's handler: the point's row two higher.
; HOW: A subtract from zTemp02; the handled answer $81 in A. Converted instruction for instruction.
; Entry and exit: as TileLift7At9C87.
TileLift2At9CB9:
.a8
.i8
    lda <zTemp02
    sec
    sbc #$02
    sta <zTemp02
    lda #$81
    rts

; @original TileLift1At9CC3 6B:9CC3
; WHAT IT DOES: A tile's handler: the point's row one higher.
; HOW: A subtract from zTemp02; the handled answer $81 in A. Converted instruction for instruction.
; Entry and exit: as TileLift7At9C87.
TileLift1At9CC3:
.a8
.i8
    lda <zTemp02
    sec
    sbc #$01
    sta <zTemp02
    lda #$81
    rts

; @original MariaStateDoubled 6E:C4E4
; WHAT IT DOES: RichterStateDoubled in Maria's player overlay (01DD), the same instructions at her address.
; HOW: RichterStateDoubled's body. Converted instruction for instruction.
; Entry, exit: as RichterStateDoubled.
MariaStateDoubled:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE,x
    asl a
    tax
    rts

; @original MariaSetVelocityYFromTable 6E:C28B
; WHAT IT DOES: SetVelocityYFromTable in Maria's player overlay (01DD).
; HOW: The same instructions with her table of words at $C29A. Converted instruction for instruction. The slot position
; words are reached as 16-bit words by the slot doubled. 16-bit: as SetVelocityYFromTable. Also 16-bit: MariaObjectSpeedsY, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry, exit: as SetVelocityYFromTable.
MariaSetVelocityYFromTable:
.a8
.i8
    asl a
    tay
    php                         ; C the entry's bit 7
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda MariaObjectSpeedsY,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    plp
    xba                         ; A the high byte, N and Z from it
    rts

; @original MariaSetVelocityXFromTable 6E:C2BC
; WHAT IT DOES: SetVelocityXFromTable in Maria's player overlay (01DD).
; HOW: The same instructions with her table of words at $C2ED. Converted instruction for instruction. The slot position
; words are reached as 16-bit words by the slot doubled. 16-bit: as SetVelocityYFromTable, to OBJ_VX. Also 16-bit: MariaObjectSpeedsX, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry, exit: as SetVelocityXFromTable.
MariaSetVelocityXFromTable:
.a8
.i8
    asl a
    tay
    php                         ; C the entry's bit 7
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda MariaObjectSpeedsX,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    plp
    xba                         ; A the high byte, N and Z from it
    rts

; The tables the routines above read (gamegen reads them from the disc: each group is the memory after loading that stage).
; @disc load stage 0
; @disc bytes RichterClimbBackStates 6D:B03B 4
; @disc bytes RichterProbeOffsets 6D:B7B1 8
; @disc bytes RichterObjectSpeedsY 6D:BFCB 18
; @disc bytes RichterObjectSpeedsX 6D:BFEC 16
; @disc load stage 0 1
; @disc bytes MariaObjectSpeedsY 6E:C29A 34
; @disc bytes MariaObjectSpeedsX 6E:C2ED 32
; @disc load stage 2
; @disc bytes StepStageTable9C20Field83s 6B:9C20 8
; @disc load stage 20
; @disc bytes LoadRecordThenFrameByKindFrame 6B:9CFD 2
; @disc load stage 27
; @disc bytes TileHalfStepAAt9A93Terms 6B:9AEF 8
; @disc bytes TileHalfStepBAt9AA7Terms 6B:9AF7 8
