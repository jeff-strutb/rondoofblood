; enemies_l8_st26: asm/rondo/object/enemies_l8_st26.s converted for the SA-1, every routine of the original. Conventions: snes/game/CONVENTIONS.md;
; the tables the routines read are the disc's, named by the @disc lines at the end and read when the program is built.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export PlaySound58A, MaybeDropItemByPlayerDistance1019, CountDownThenStartPieceInSlots18To1B
.export ChaseWanderingPointWithSpeedRamp, SettleWhenLowOnFirstRow, LoadRecordFrameFromKind, PlaySound58B
.export CapPlayerXOnScreen1, SpawnerWithScrollGates, LoadRecordThenDriftAndCount, LoadRecordAtX80

.segment "CODE"
.a8
.i8


; @original PlaySound58A 6F:BCD7
; WHAT IT DOES: Plays sound $58.
; HOW: A load and a tail jump into SoundCommand.
; Entry: Y kept for the sound. Exit: as SoundCommand.
PlaySound58A:
    .a8
    .i8
    lda #$58
    JUMP VecSoundCommand

; @original MaybeDropItemByPlayerDistance1019 70:A2C5
; WHAT IT DOES: MaybeDropItemByPlayerDistance with this overlay's tables at $AC4C and $AC54.
; HOW: drop_item_with_tables. The 65816 form: tables read from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran. The drop arm ran in no script; the draft stops there.
MaybeDropItemByPlayerDistance1019:
    .a8
    .i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @LA2FD
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @LA2FD
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp MaybeDropItemByPlayerDistance1019Limits,y
    bcs @LA2FD
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda MaybeDropItemByPlayerDistance1019Words,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @LA2FD
    lda <zTemp00
    CALL VecStartObjectAtPlace
@LA2FD:
    rts

; @original CountDownThenStartPieceInSlots18To1B 70:B296
; WHAT IT DOES: In state 0 loads the record. Later, once the player's screen position (OBJ_X_LO of slot 0 plus the
; scroll) is past page 4, it counts the 16-bit timer OBJ_WORK_D:OBJ_WORK_E down; at zero it clears the first empty
; slot of $18 to $1B and starts an object of type $28 there at its place with OBJ_WORK_D 1 and OBJ_WORK_E $20.
; HOW: LoadObjectRecord, a 16-bit add and subtract, a search, ClearObjectInY, StartObjectAtPlace. No 16-bit quantity in memory: the position plus the scroll takes its high half from ScrollXHiScreen, a byte array separate from ScrollX (not adjacent), and the OBJ_WORK_D/E count is a pair of separate byte arrays: byte arithmetic. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last instruction that ran. The exit when no slot is empty ran in no script.
CountDownThenStartPieceInSlots18To1B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_X
    clc
    adc ScrollX
    sta <zTemp00
    lda OBJ_X+1
    adc ScrollXHiScreen         ; the level position's high byte is a byte array of its own, not ScrollX's high byte
    cmp #$04
    bcc @at1
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    beq @LB2CB
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    rts
@LB2CB:
    ldy #$18
@at3:
    lda OBJ_KIND,y
    beq @at2
    iny
    cpy #$1C
    bcc @at3
@at1:
    rts
@at2:
    CALL VecClearObjectInY
    lda #$28
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,x
    lda #$20
    sta OBJ_WORK_E,x
    rts

; @original ChaseWanderingPointWithSpeedRamp 70:B2EB
; WHAT IT DOES: In state 0 loads the record, sets bit 4 of the flash flags and places the object at X $0020, Y $0110.
; Later it steps the list at $B3E3, runs SettleWhenLowOnFirstRow, faces the player, and every $30 to $6F frames
; (OBJ_WORK_H) picks one of eight offsets (OBJ_WORK_G, table at $B406) around the player as its target. It moves by
; the speed made from the angle OBJ_WORK_D and the length OBJ_WORK_E:OBJ_WORK_F, turns the angle two steps toward the
; target and speeds up by 8 when the angle is within 3 of it (slowing by $10 when it is not and it is going faster
; than $50).
; HOW: LoadObjectRecord, StepObjectFrames, SettleWhenLowOnFirstRow, SideOfPlayer, NextRandom, SetVelocityFromAngle, ApplyVelocity, AngleToPoint, TurnAngleToward. 16-bit: the start position (word stores), the list pointer and the point to chase (slot 0's position plus a table offset, two word adds into zTemp08-09 and zTemp0A-0B). The speed ramp and angle work in the OBJ_WORK arrays are byte arithmetic (separate byte arrays, not words). Flags at exit: dead (the object loop ignores them).
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
ChaseWanderingPointWithSpeedRamp:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0020
    sta OBJ_X,y
    lda #$0110
    sta OBJ_Y,y
    sep #$20
    .a8
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(AnimList_0A_B3E3)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    jsr SettleWhenLowOnFirstRow
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda OBJ_WORK_H,x
    bne @at1
    CALL VecNextRandom
    and #$3F
    clc
    adc #$30
    sta OBJ_WORK_H,x
    CALL VecNextRandom
    and #$07
    sta OBJ_WORK_G,x
@at1:
    dec OBJ_WORK_H,x
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_G,x
    asl a
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X
    clc
    adc ChaseWanderingPointWithSpeedRampOffsets,y
    sta <zTemp08                ; slot 0's X plus the offset: the point's X
    lda OBJ_Y
    clc
    adc ChaseWanderingPointWithSpeedRampOffsets+2,y
    sta <zTemp0A                ; slot 0's Y plus the offset: the point's Y
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_D,x
    sec
    sbc <zTemp02
    clc
    adc #$04
    cmp #$08
    bcs @at2
    lda OBJ_WORK_E,x
    cmp #$01
    bcc @at3
    lda OBJ_WORK_F,x
    cmp #$10
    bcc @at3
    lda #$01
    sta OBJ_WORK_E,x
    lda #$10
    sta OBJ_WORK_F,x
    rts
@at3:
    lda OBJ_WORK_F,x
    clc
    adc #$08
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc #$00
    sta OBJ_WORK_E,x
@at5:
    rts
@at2:
    lda OBJ_WORK_E,x
    bne @at4
    lda OBJ_WORK_F,x
    cmp #$50
    bcc @at5
@at4:
    lda OBJ_WORK_F,x
    sec
    sbc #$10
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    sbc #$00
    sta OBJ_WORK_E,x
    rts

; @original SettleWhenLowOnFirstRow 70:B426
; WHAT IT DOES: When OBJ_WORK_I and the Y high byte are both 0 and the Y low byte is below $D0, sets OBJ_WORK_I 1 and
; clears the flash flags.
; HOW: An ORA, a compare, an INC, a store. No 16-bit quantity: the position's halves are tested one at a time against byte values (byte accesses, the slot doubled in Y).
; Entry: X object. Exit: as the last instruction that ran.
SettleWhenLowOnFirstRow:
    .a8
    .i8
    txa
    asl a
    tay
    lda OBJ_WORK_I,x
    ora OBJ_Y+1,y               ; the high byte alone, ORed with a byte array (byte data)
    bne @at0
    lda OBJ_Y,y
    cmp #$D0
    bcs @at0
    inc OBJ_WORK_I,x
    stz OBJ_SPRITE_ATTR,x
@at0:
    rts

; @original LoadRecordFrameFromKind 71:D199
; WHAT IT DOES: In state 0 loads the record and takes OBJ_START_ARG as its frame.
; HOW: LoadObjectRecord, a copy.
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordFrameFromKind:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
@at0:
    rts

; @original PlaySound58B 6F:BE7A
; WHAT IT DOES: Plays sound $58 (a copy of PlaySound58A for this overlay).
; HOW: A load and a tail jump into SoundCommand.
; Entry: Y kept for the sound. Exit: as SoundCommand.
PlaySound58B:
    .a8
    .i8
    lda #$58
    JUMP VecSoundCommand

; @original CapPlayerXOnScreen1 70:B112
; WHAT IT DOES: On the scroll's screen 1 keeps slot 0's OBJ_X_LO at $36 or more.
; HOW: Two compares and a store. The 65816 form: the object's word fields as 16-bit runs where the original uses them as words.
; Entry: X object. Exit: as the last instruction that ran. The arm past the first compare ran in no script; the draft
; stops there.
CapPlayerXOnScreen1:
    .a8
    .i8
    lda ScrollXHiScreen
    cmp #$01
    bne @at0
    lda OBJ_X
    cmp #$36
    bcs @at0
    lda #$36
    sta OBJ_X
@at0:
    rts

; @original SpawnerWithScrollGates 70:B126
; WHAT IT DOES: In state 0 loads the record. State 1 starts list $8D on channel 3 when OBJ_START_ARG is not 0 and goes
; on. Later it runs CapPlayerXOnScreen1 when OBJ_START_ARG is 0, waits OBJ_WORK_D down, then with OBJ_START_ARG 0 and
; the scroll in the right window starts an object of type $2C in a free slot of $1A to $1F numbered by OBJ_WORK_E
; (which counts up) and takes a random wait of $80 to $BF; with OBJ_START_ARG not 0 and the scroll's Y in range clears
; and starts an object of type $55 in the first free slot of $11 to $1F and waits $D0.
; HOW: LoadObjectRecord, StartListChannelKind2, CapPlayerXOnScreen1, searches of the slot kinds, StartObjectAtPlace,
; NextRandom, ClearObjectInY. The 65816 form: the object's word fields as 16-bit runs where the original uses them as words.
; Entry: X object. Exit: as the last instruction that ran. Everything past state 0 ran in no script; the draft stops
; there and the arms are written from the decoded bytes.
SpawnerWithScrollGates:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @LB12F
    CALL VecLoadObjectRecord
    rts
@LB12F:
    dec a
    bne @at0
    lda OBJ_START_ARG,x
    beq @at1
    phx
    lda #$8D
    ldx #$03
    CALL VecStartListChannelKind2
    plx
@at1:
    inc OBJ_STATE,x
    rts
@at0:
    lda OBJ_START_ARG,x
    bne @LB14C
    jsr CapPlayerXOnScreen1
@LB14C:
    lda OBJ_WORK_D,x
    beq @at2
    dec OBJ_WORK_D,x
    rts
@at2:
    ldy #$1A
@at4:
    lda OBJ_KIND,y
    beq @at3
    iny
    cpy #$20
    bcc @at4
    rts
@at3:
    lda OBJ_START_ARG,x
    bne @at5
    lda ScrollXHiScreen
    cmp #$09
    bcc @at6
    bne @at7
    lda ScrollX
    cmp #$20
    bcc @at8
    rts
@at6:
    cmp #$01
    bne @at8
    lda ScrollX
    cmp #$A0
    bcc @at7
@at8:
    lda #$2C
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_E,x
    sta OBJ_START_ARG,y
    inc OBJ_WORK_E,x
    CALL VecNextRandom
    and #$3F
    clc
    adc #$80
    sta OBJ_WORK_D,x
@at7:
    rts
@at5:
    lda ScrollYHiScreen
    cmp #$02
    bcs @at9
    lda ScrollY
    cmp #$D0
    bcs @at9
    ldy #$11
@at10:
    lda OBJ_KIND,y
    beq @LB1B8
    iny
    cpy #$20
    bcc @at10
    rts
@LB1B8:
    CALL VecClearObjectInY
    lda #$55
    CALL VecStartObjectAtPlace
    lda #$D0
    sta OBJ_WORK_D,x
@at9:
    rts

; @original LoadRecordThenDriftAndCount 71:CE17
; WHAT IT DOES: In state 0 loads the record, sets sprite set 6, frame $45, OBJ_WORK_E $10 and the speeds' low bytes 1.
; In state 1 it moves, counts OBJ_WORK_D down through $FF and then OBJ_WORK_E; when that goes below 0 it goes to the
; next state.
; HOW: LoadObjectRecord, ApplyVelocity, memory decrements, a compare, an INC. No 16-bit quantity here: the speeds' low bytes are set alone (byte stores, the slot doubled in Y).
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordThenDriftAndCount:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$45
    sta OBJ_FRAME,x
    lda #$10
    sta OBJ_WORK_E,x
    txa
    asl a
    tay
    lda #$01
    sta OBJ_VX,y                ; the speeds' low bytes alone (byte data)
    sta OBJ_VY,y
@at1:
    rts
@at0:
    dec a
    bne @at1
    CALL VecApplyVelocity
    dec OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp #$FF
    bne @at1
    dec OBJ_WORK_E,x
    bpl @at1
    inc OBJ_STATE,x
    rts

; @original LoadRecordAtX80 71:C260
; WHAT IT DOES: In state 0 loads the record and places the object at X $0080.
; HOW: LoadObjectRecord and two stores. 16-bit: OBJ_X set to $0080 by one word store (the slot doubled in Y).
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordAtX80:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0080
    sta OBJ_X,y
    sep #$20
    .a8
@at0:
    rts

; ---- The disc's tables this file reads (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 10
; @disc bytes MaybeDropItemByPlayerDistance1019Limits 70:AC4C 40
; @disc bytes MaybeDropItemByPlayerDistance1019Words 70:AC54 32
; @disc bytes ChaseWanderingPointWithSpeedRampOffsets 70:B406 32
; @disc bytes AnimList_0A_B3E3 70:B3E3 35

