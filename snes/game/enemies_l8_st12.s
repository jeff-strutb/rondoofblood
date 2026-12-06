; The first boss's frame routines, part two: asm/rondo/object/enemies_l8_st12.s converted for the SA-1 (the
; routines Stage 0 runs; StartPieceAtTopLeft, which it never runs, is pending). Conventions: snes/game/
; player_input.s's head; snes/game/batch1.inc for the word fields reached with the slot doubled (an object's
; X, Y, VX and VY: the original's OBJ_X_LO is the word's low byte, OBJ_X_HI its high byte). Where the original
; keeps Y, A or a flag across such an access, it is saved and put back: PLY and PLA take N and Z, so a routine
; whose last operation set them makes them again from A (ORA #$00; C and V are not touched by it), or, where
; A is not what they came from, merges them into the saved flags. The tables are the disc's, read when the
; program is built (tools/snes/logic/batch1data.py).

.p816
.include "state.inc"
.include "huc.inc"
.include "batch1.inc"
.include "slot.inc"

.export CountdownThenStartScript80, StepVerticalScrollTable, LoadRecordPlaceByKind, LoadRecordAtPlayerPlace
.export LoadRecordThenSinkByF3520, LoadRecordThenStepListByKind, LoadRecordSinkThenStepListByKind
.export StateMachineWithSoundAndList, DriftRecordThenMoveWithJitter, SwingByCosineFromState0B
.export StartRandomScriptWhenFlagged, PushPlayerWhenFlagged, HitSoundThenSpawnPieces, EnterState0BWhenFlagged
.export CountDownThenStartScripts, CountDownWithSound77, StartScriptAtTimerMarks, SpinOutThenLeave
.export SpinOnCircle, StepListThenBurstAtFrame18, HomeOnPointThenRingAndSound

.import VecStartScriptSlotKind1, VecStartScriptSlotKind2, VecStartListChannelKind2, VecSoundCommand
.import VecLoadObjectRecord, VecNextRandom, VecStepObjectFrames, VecApplyVelocity, VecApplyVelocityY
.import VecClearObject, VecClearObjectInY, VecStartObjectAtPlace, VecFindFreeSlotFrom20
.import VecSetVelocityFromAngle, VecScaleByCosine, VecAngleToPoint
.import StepVerticalScrollTableWorkEs, StepVerticalScrollTableScrollYHiAdds
.import LoadRecordPlaceByKindFrames, LoadRecordPlaceByKindYLos
.import StartRandomScriptWhenFlaggedValues, StartScriptAtTimerMarksLimits, StartScriptAtTimerMarksValues

.segment "CODE"
.a8
.i8

; @original CountdownThenStartScript80 70:B068
; WHAT IT DOES: Sets fixed fields (OBJ_WORK_E slot 0 $10, PlayerStartPose 2, the scroll bytes ScrollXLo+1 0 and
; ScrollXHi+1 1); counts OBJ_WORK_D down; at $3F starts script $80 as kind 2 in slot 5, at 0 sets the sub-step 3
; and zField8C $83.
; HOW: Stores, a memory decrement, a compare, VecStartScriptSlotKind2 between a PHX and a PLX. ScrollX element 1 (ScrollXLo+1, ScrollXHi+1) is one 16-bit store ($0100).
; Entry: X object. Exit: as the last instruction that ran.
CountdownThenStartScript80:
.a8
.i8
    lda #$10
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    stz OBJ_FRAME
    rep #$20
    .a16
    lda #$0100
    sta ScrollX+2
    sep #$20
    .a8
    dec OBJ_WORK_D,x
    beq @zero
    lda OBJ_WORK_D,x
    cmp #$3F
    bne @done
    phx
    lda #$80
    ldx #$05
    CALL VecStartScriptSlotKind2
    plx
@done:
    rts
@zero:
    lda #$03
    sta <zSubStep
    lda #$83
    sta zField8C
    rts

; @original StepVerticalScrollTable 70:B0F0
; WHAT IT DOES: While OBJ_WORK_F is not 0, steps through the table at $B129 and $B133: OBJ_WORK_E takes the
; entry and the scroll's Y (ScrollYLo+1, ScrollYHi+1) falls by it; OBJ_WORK_F counts up and wraps to 0 at 9.
; When it is 0 and the scroll byte ScrollXLo+5 is 0, a random number with its top bit set starts the table
; (OBJ_WORK_F 1).
; HOW: A table read by OBJ_WORK_F as the index, a 16-bit subtract a byte at a time, and VecNextRandom. The scroll's Y element 1 is one 16-bit subtract of the two table bytes built into a word (hi in B with xba, low loaded; the flags after it are the cpy's).
; Entry: X object. Exit: the last instruction that ran.
StepVerticalScrollTable:
.a8
.i8
    lda OBJ_WORK_F,x
    beq @idle
    tay
    lda StepVerticalScrollTableScrollYHiAdds,y
    xba
    lda StepVerticalScrollTableWorkEs,y
    sta OBJ_WORK_E,x
    rep #$20
    .a16
    pha
    sec
    lda ScrollY+2
    sbc 1,s
    sta ScrollY+2
    pla
    sep #$20
    .a8
    inc OBJ_WORK_F,x
    cpy #$09
    bne @done
    stz OBJ_WORK_F,x
@done:
    rts
@idle:
    lda ScrollX+10
    bne @idle_done
    CALL VecNextRandom
    asl a
    bcc @idle_done
    inc OBJ_WORK_F,x
@idle_done:
    rts

; @original LoadRecordPlaceByKind 70:B148
; WHAT IT DOES: In state 0 loads the record, sets sprite set 6 and the frame from a table by OBJ_START_ARG;
; when the object's band flags are 0 it is placed at X $0120 with a Y from a second table, and its flags take
; the low nibble 6.
; HOW: VecLoadObjectRecord, two table reads indexed by OBJ_START_ARG (Y, kept), stores; the place words by the OBJ_X = $0120 is one 16-bit store; OBJ_Y's low byte alone is stored (byte data); Y kept (SLOT2/YKEEP).
; slot doubled in Y, with Y and the flags C and V put back.
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordPlaceByKind:
.a8
.i8
    lda OBJ_STATE,x
    bne @done
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    ldy OBJ_START_ARG,x
    lda LoadRecordPlaceByKindFrames,y
    sta OBJ_FRAME,x
    lda OBJ_SCROLL_BAND,x
    bne @done
    lda LoadRecordPlaceByKindYLos,y
    xba
    SLOT2
    xba
    sta OBJ_Y,y
    rep #$20
    .a16
    lda #$0120
    sta OBJ_X,y
    sep #$20
    .a8
    YKEEP
    lda OBJ_SCROLL_BAND,x
    and #$F0
    ora #$06
    sta OBJ_SCROLL_BAND,x
@done:
    rts

; @original LoadRecordAtPlayerPlace 70:B182
; WHAT IT DOES: In state 0 loads the record and takes slot 0's X and Y low bytes; the band flags take the low
; nibble 1.
; HOW: VecLoadObjectRecord, two copies (the place words by the slot doubled in Y, with Y and the flags C and V
; put back), an AND and an ORA.
; Entry: X object. Exit: as the last instruction that ran.
LoadRecordAtPlayerPlace:
.a8
.i8
    lda OBJ_STATE,x
    bne @done
    CALL VecLoadObjectRecord
    phy
    php
    txa
    asl a
    tay
    lda OBJ_X
    sta OBJ_X,y
    lda OBJ_Y
    sta OBJ_Y,y
    plp
    ply
    lda OBJ_SCROLL_BAND,x
    and #$F0
    ora #$01
    sta OBJ_SCROLL_BAND,x
@done:
    rts

; @original LoadRecordThenSinkByF3520 70:B1A1
; WHAT IT DOES: In state 0 loads the record, sets the frame 6 and moves the object one screen left (X high
; byte down); then adds OBJ_WORK_E of slot $10 to its Y low byte.
; HOW: VecLoadObjectRecord, a decrement, an add; the place words by the slot doubled in Y (saved).
; Entry: X object. Exit: the add's A, N, Z, C and V; X and Y kept (PLY took N and Z: ORA #$00 makes them again).
LoadRecordThenSinkByF3520:
.a8
.i8
    lda OBJ_STATE,x
    bne @sink
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_FRAME,x
    phy
    txa
    asl a
    tay
    lda OBJ_X+1,y
    dec a
    sta OBJ_X+1,y
    bra @add
@sink:
    phy
    txa
    asl a
    tay
@add:
    lda OBJ_WORK_E+16
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    ply
    ora #$00
    rts

; @original LoadRecordThenStepListByKind 70:B1BC
; WHAT IT DOES: In state 0 loads the record and moves the object one screen left; then steps an animation
; list picked by OBJ_START_ARG (two bytes an entry) and, from the table's second half when slot $10's state is
; below 4 and OBJ_WORK_D is 0.
; HOW: VecLoadObjectRecord, a decrement (the X word by the slot doubled in Y; Y is set again below), table
; reads, a tail jump into VecStepObjectFrames. The list pointer is one 16-bit copy from the table, whose words are
; the native addresses of the lists in this file's bank (the pointer rule: StepObjectFrames is `@db caller`).
; Entry: X object, Y kept unless the step sets it. Exit: the step.
; @disc load stage 0
; @disc ptrs LoadRecordThenStepListByKindLists 70:B1F5 4
; @disc bytes LoadRecordThenStepListByKindData 70:B1FD 44
; @disc ptrs LoadRecordSinkThenStepListByKindLists 70:B250 2
; @disc bytes LoadRecordSinkThenStepListByKindData 70:B254 18
LoadRecordThenStepListByKind:
.a8
.i8
    lda OBJ_STATE,x
    bne @arg
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda OBJ_X+1,y
    dec a
    sta OBJ_X+1,y
@arg:
    lda OBJ_START_ARG,x
    asl a
    tay
    lda OBJ_WORK_D,x
    bne @list
    lda OBJ_STATE+16
    cmp #$04
    bcc @second
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_WORK_D,x
    bra @list
@second:
    tya
    clc
    adc #$04
    tay
@list:
    rep #$20
    .a16
    lda LoadRecordThenStepListByKindLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original LoadRecordSinkThenStepListByKind 70:B229
; WHAT IT DOES: In state 0 loads the record and moves the object one screen left; then adds OBJ_WORK_E of slot
; $10 to its Y low byte and steps the animation list picked by OBJ_START_ARG from the table at $B250.
; HOW: VecLoadObjectRecord, a decrement, an add (the place words by the slot doubled in Y; Y is set again
; below), table reads, a tail jump into VecStepObjectFrames. The list pointer is one 16-bit copy from the table.
; Entry: X object, Y kept unless the step sets it. Exit: the step.
LoadRecordSinkThenStepListByKind:
.a8
.i8
    lda OBJ_STATE,x
    bne @sink
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda OBJ_X+1,y
    dec a
    sta OBJ_X+1,y
@sink:
    txa
    asl a
    tay
    lda OBJ_WORK_E+16
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda LoadRecordSinkThenStepListByKindLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @disc bytes AnimList_B2FA 70:B2FA 5
; @disc bytes AnimList_B2FF 70:B2FF 9
; @original StateMachineWithSoundAndList 70:B266
; WHAT IT DOES: An object of several phases. State 0 loads the record. State 1 waits on the state of slot $10
; (3 or 6): it steps the animation list at $B2FA or $B2FF, plays sound $72 when the scroll byte ScrollXLo+1 is
; clear, and at state 6 goes on. State 2 counts OBJ_WORK_E down and goes on. Later states fall, and once off
; screen to the left start a list channel and clear the object.
; HOW: Compares of OBJ_STATE and slot $10's state, VecSoundCommand, VecStepObjectFrames,
; VecStartListChannelKind2 between a PHX and a PLX, a tail jump into VecClearObject. The place words by the
; slot doubled in Y (saved): state 0's decrement keeps A, Y, C and V and gives N and Z of the new byte, so the
; flags of the call are merged with the decrement's N and Z on the stack; the last state's two loads put the
; high byte in B (XBA) while Y goes back. The list pointers are one 16-bit store each.
; Entry: X object, Y kept unless a step sets it. Exit: as the last instruction that ran.
StateMachineWithSoundAndList:
.a8
.i8
    lda OBJ_STATE,x
    bne @started
    CALL VecLoadObjectRecord
    php
    pha
    phy
    txa
    asl a
    tay
    lda OBJ_X+1,y
    dec a
    sta OBJ_X+1,y
    php
    pla                         ; the decrement's flags
    eor $03,s
    and #$82
    eor $03,s
    sta $03,s                   ; the call's flags with the decrement's N and Z
    ply
    pla
    plp
    rts
@started:
    dec a
    bne @later
    lda OBJ_STATE+16
    cmp #$03
    bne @not_three
    lda OBJ_WORK_D,x
    bne @step_b
    lda ScrollX+2
    and #$7F
    beq @sound
    bra @step_a
@not_three:
    cmp #$06
    beq @six
    lda OBJ_WORK_D,x
    bne @step_b
@step_a:
    rep #$20
    .a16
    lda #.loword(AnimList_B2FA)
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames
@sound:
    lda #$72
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_WORK_D,x
@step_b:
    rep #$20
    .a16
    lda #.loword(AnimList_B2FF)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @done
    stz OBJ_WORK_D,x
@done:
    rts
@later:
    dec a
    bne @falling
    dec OBJ_WORK_E,x
    bne @done
    lda OBJ_SCROLL_BAND,x
    and #$F0
    ora #$05
    sta OBJ_SCROLL_BAND,x
    inc OBJ_STATE,x
    rts
@six:
    lda #$1C
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    lda #$0A
    sta OBJ_WORK_E,x
    rts
@falling:
    phy
    php
    txa
    asl a
    tay
    plp
    lda OBJ_Y,y
    inc a
    sta OBJ_Y,y
    lda OBJ_X+1,y
    xba
    lda OBJ_X,y
    ply
    ora #$00
    bmi @done
    xba
    bpl @done
    phx
    ldx #$05
    lda #$82
    CALL VecStartListChannelKind2
    plx
    JUMP VecClearObject

; @original DriftRecordThenMoveWithJitter 70:B308
; WHAT IT DOES: In state 0 loads the record and sets the speed X -$18, Y $0C (the speeds' high bytes). When
; slot $10's state is 4 or more and OBJ_START_ARG is 0 it waits one round, shows frame $1D, then moves by its
; speed, nudging X and Y back by random amounts of up to 15 when they are off the edge.
; HOW: VecLoadObjectRecord, VecApplyVelocity, VecNextRandom, adds and a subtract with a zero page temporary.
; The place and speed words by the slot doubled in Y (saved around each access and around each call; C and V
; kept; where the last flags are the load's or the subtract's, ORA #$00 makes N and Z again after PLY; the
; Y word's two bytes are loaded together, the high one kept in B).
; Entry: X object. Exit: as the last instruction that ran.
DriftRecordThenMoveWithJitter:
.a8
.i8
    lda OBJ_STATE,x
    bne @started
    CALL VecLoadObjectRecord
    phy
    php
    txa
    asl a
    tay
    plp
    lda #$E8
    sta OBJ_VX+1,y
    lda #$0C
    sta OBJ_VY+1,y
    ply
    ora #$00
    rts
@started:
    lda OBJ_STATE+16
    cmp #$04
    bcc @done
    lda OBJ_START_ARG,x
    bne @done
    lda OBJ_WORK_D,x
    bne @moving
    inc OBJ_WORK_D,x
    lda #$1D
    sta OBJ_FRAME,x
    rts
@moving:
    CALL VecApplyVelocity
    phy
    php
    txa
    asl a
    tay
    plp
    lda OBJ_X,y
    bpl @x_done
    lda OBJ_X+1,y
    bpl @x_done
    inc a
    sta OBJ_X+1,y
    ply
    CALL VecNextRandom
    and #$0F
    phy
    pha
    txa
    asl a
    tay
    pla
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    ply
    bra @y_part
@x_done:
    ply
@y_part:
    phy
    php
    txa
    asl a
    tay
    plp
    lda OBJ_Y+1,y
    xba
    lda OBJ_Y,y
    bpl @y_low_ok
    ply
    ora #$00
    rts
@y_low_ok:
    xba
    bne @y_down
    ply
    ora #$00
    rts
@y_down:
    dec a
    sta OBJ_Y+1,y
    ply
    CALL VecNextRandom
    and #$0F
    sta <zTemp00
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    sec
    sbc <zTemp00
    sta OBJ_Y,y
    ply
    ora #$00
@done:
    rts

; @original SwingByCosineFromState0B 70:B487
; WHAT IT DOES: From state $0B on, sets the Y speed from the cosine of OBJ_WORK_H scaled by $0040, moves the
; object in Y and turns OBJ_WORK_H on by 2.
; HOW: VecScaleByCosine, two copies of the product (the Y speed's word by the slot doubled in Y, saved), The speed $0040 is one 16-bit store; zProduct1-2 go to OBJ_VY as one 16-bit copy.
; VecApplyVelocityY, an add.
; Entry: X object. Exit: as the last instruction that ran.
SwingByCosineFromState0B:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$0B
    bcc @done
    rep #$20
    .a16
    lda #$0040
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_H,x
    CALL VecScaleByCosine
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    CALL VecApplyVelocityY
    lda OBJ_WORK_H,x
    clc
    adc #$02
    sta OBJ_WORK_H,x
@done:
    rts

; @original StartRandomScriptWhenFlagged 70:B4B3
; WHAT IT DOES: When OBJ_WORK_K is set and OBJ_WORK_F's low five bits are 0, with a chance of three in eight
; starts a script from the table at $B4E9 as kind 1 in slot 5.
; HOW: Two VecNextRandom calls and VecStartScriptSlotKind1 between a PHX and a PLX.
; Entry: X object. Exit: as the last instruction that ran.
StartRandomScriptWhenFlagged:
.a8
.i8
    lda OBJ_WORK_K,x
    beq @done
    lda OBJ_WORK_F,x
    and #$1F
    bne @done
    CALL VecNextRandom
    and #$07
    cmp #$03
    bcs @done
    phx
    CALL VecNextRandom
    and #$03
    tay
    lda StartRandomScriptWhenFlaggedValues,y
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
@done:
    rts

; @original PushPlayerWhenFlagged 70:B4ED
; WHAT IT DOES: When OBJ_WORK_L is set, pushes the player: zPlayerPush $10 and zPushX $FF60.
; HOW: A load and three stores. The push X (zPushXLo-Hi) is one 16-bit store; A = $60 and its N Z are reloaded as the original leaves them.
; Entry: X object. Exit: A $60 when set; otherwise N and Z from OBJ_WORK_L.
PushPlayerWhenFlagged:
.a8
.i8
    lda OBJ_WORK_L,x
    beq @done
    lda #$10
    sta <zPlayerPush
    rep #$20
    .a16
    lda #$FF60
    sta <zPushXLo
    sep #$20
    .a8
    lda #$60
@done:
    rts

; @original HitSoundThenSpawnPieces 70:B4FF
; WHAT IT DOES: When the object's hits taken reach 5, plays sound $75 and sets OBJ_WORK_N to $10. While
; OBJ_WORK_N runs it counts down and, whenever the wave counter's low three bits are 0, starts an object of
; type $2F in a free slot of $20 to $3F at the object's place with OBJ_WORK_D 1.
; HOW: VecSoundCommand, VecFindFreeSlotFrom20, VecStartObjectAtPlace.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
HitSoundThenSpawnPieces:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bne @running
    lda #$75
    CALL VecSoundCommand
    lda #$10
    sta OBJ_WORK_N,x
@running:
    lda OBJ_WORK_N,x
    beq @done
    dec OBJ_WORK_N,x
    lda <zWaveCounter
    and #$07
    bne @done
    CALL VecFindFreeSlotFrom20
    bcc @done
    lda #$2F
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
@done:
    rts

; @original EnterState0BWhenFlagged 70:B52E
; WHAT IT DOES: When bit 7 of OBJ_HIT_STATUS is set and the state is below $0B, sets the state $0B and
; OBJ_SUBSTATE 0.
; HOW: Two tests, two stores.
; Entry: X object. Exit: as the last instruction that ran.
EnterState0BWhenFlagged:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @done
    lda OBJ_STATE,x
    cmp #$0B
    bcs @done
    lda #$0B
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@done:
    rts

; @original CountDownThenStartScripts 70:B59C
; WHAT IT DOES: Counts the 16-bit timer OBJ_WORK_D:OBJ_WORK_E down; at zero starts scripts $84 (slot 5) and $86
; (slot 4) as kind 1, clears OBJ_WORK_K, sets OBJ_WORK_E $60 and goes to the next state.
; HOW: A 16-bit subtract in memory a byte at a time, an ORA, VecStartScriptSlotKind1 twice between a PHX and a
; PLX.
; Entry: X object. Exit: as the last instruction that ran.
CountDownThenStartScripts:
.a8
.i8
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    bne @done
    phx
    lda #$84
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$86
    ldx #$04
    CALL VecStartScriptSlotKind1
    plx
    stz OBJ_WORK_K,x
    lda #$60
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@done:
    rts

; @original CountDownWithSound77 70:B5CE
; WHAT IT DOES: Counts OBJ_WORK_E down; at $35 plays sound $77; at zero sets OBJ_WORK_E $80 and goes to the
; next state.
; HOW: A memory decrement, a compare, VecSoundCommand.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
CountDownWithSound77:
.a8
.i8
    dec OBJ_WORK_E,x
    beq @zero
    lda OBJ_WORK_E,x
    cmp #$35
    bne @done
    lda #$77
    CALL VecSoundCommand
    rts
@zero:
    lda #$80
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@done:
    rts

; @original StartScriptAtTimerMarks 70:B617
; WHAT IT DOES: When OBJ_WORK_E is 0 sets OBJ_WORK_K. Otherwise counts it down, and when it equals one of the
; eight marks at $B642 starts the script of the same index in the table at $B64A as kind 1 in slot 5.
; HOW: A loop over the marks, VecStartScriptSlotKind1 between a PHX and a PLX.
; Entry: X object. Exit: as the last instruction that ran.
StartScriptAtTimerMarks:
.a8
.i8
    lda OBJ_WORK_E,x
    bne @marks
    lda #$01
    sta OBJ_WORK_K,x
    rts
@marks:
    ldy #$00                    ; the original's CLY: the loop's compare takes the flags
@next:
    lda OBJ_WORK_E,x
    cmp StartScriptAtTimerMarksLimits,y
    beq @hit
    iny
    cpy #$08
    bcc @next
    dec OBJ_WORK_E,x
    rts
@hit:
    phx
    lda StartScriptAtTimerMarksValues,y
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    dec OBJ_WORK_E,x
    rts

; @disc bytes AnimList_B6A4 70:B6A4 13
; @original SpinOutThenLeave 70:B652
; WHAT IT DOES: Moves the object on a circle of radius $0200 by OBJ_WORK_G (turning on 4 a frame) while it
; steps the animation list at $B6A4; when the list ends it starts the next phase: slot $10's state up,
; OBJ_WORK_L 1, OBJ_HITBOX_ON 2, slot 0's OBJ_WORK_E 2, PlayerStartPose 2, OBJ_WORK_F of slot 0 0,
; OBJ_WORK_G $C0, OBJ_WORK_E $20, OBJ_WORK_I 1 and the next state.
; HOW: VecSetVelocityFromAngle, VecApplyVelocity, an add, VecStepObjectFrames and stores. The speed $0200 and the list pointer are 16-bit stores.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
SpinOutThenLeave:
.a8
.i8
    rep #$20
    .a16
    lda #$0200
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_G,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_G,x
    clc
    adc #$04
    sta OBJ_WORK_G,x
    rep #$20
    .a16
    lda #.loword(AnimList_B6A4)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @done
    inc OBJ_STATE+16
    lda #$01
    sta OBJ_WORK_L,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$02
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    lda #$C0
    sta OBJ_WORK_G,x
    lda #$20
    sta OBJ_WORK_E,x
    lda #$01
    sta OBJ_WORK_I,x
    inc OBJ_STATE,x
@done:
    rts

; @original SpinOnCircle 70:B6E7
; WHAT IT DOES: Moves the object on a circle of radius $0180 by OBJ_WORK_G, turning on 2 a frame; when the
; angle wraps to 0 it jumps to X $00D5, Y $002F with the fractions $4C and $83.
; HOW: VecSetVelocityFromAngle, VecApplyVelocity, an add, four stores (the place words by the slot doubled in The speed $0180 is one 16-bit store.
; Y, saved, with C and V kept; N and Z are the last load's).
; Entry: X object. Exit: as the last instruction that ran.
SpinOnCircle:
.a8
.i8
    rep #$20
    .a16
    lda #$0180
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_G,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_G,x
    clc
    adc #$02
    sta OBJ_WORK_G,x
    bne @done
    phy
    php
    txa
    asl a
    tay
    lda #$D5
    sta OBJ_X,y
    lda #$2F
    sta OBJ_Y,y
    plp
    ply
    lda #$4C
    sta OBJ_X_FRAC,x
    lda #$83
    sta OBJ_Y_FRAC,x
@done:
    rts

; @disc bytes AnimList_B79A 70:B79A 45
; @original StepListThenBurstAtFrame18 70:B761
; WHAT IT DOES: Steps the animation list at $B79A. When the graphic changes and the frame is $18, plays sound
; $42, clears slot $50 and starts an object of type $29 there at the object's place. When the list ends it sets
; OBJ_WORK_D 1, OBJ_WORK_E $80, OBJ_WORK_I 3 and goes to the next state.
; HOW: VecStepObjectFrames, VecSoundCommand, VecClearObjectInY, VecStartObjectAtPlace. The list pointer is one 16-bit store.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
StepListThenBurstAtFrame18:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_B79A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @ended
    bcc @done
    lda OBJ_FRAME,x
    cmp #$18
    bne @done
    lda #$42
    CALL VecSoundCommand
    ldy #$50
    CALL VecClearObjectInY
    lda #$29
    CALL VecStartObjectAtPlace
@done:
    rts
@ended:
    lda #$01
    sta OBJ_WORK_D,x
    lda #$80
    sta OBJ_WORK_E,x
    lda #$03
    sta OBJ_WORK_I,x
    inc OBJ_STATE,x
    rts

; @disc bytes AnimList_B6DA 70:B6DA 13
; @original HomeOnPointThenRingAndSound 70:B7F5
; WHAT IT DOES: Steps the animation list at $B6DA while it flies toward the point X $00E0, Y $0030 on a circle
; of radius $0100; once on it (within 3) plays sound $73, sets OBJ_WORK_I 4 and OBJ_WORK_E $B0, starts list $83
; on channel 5, restarts the animation, and goes to state $0B with OBJ_SUBSTATE 2.
; HOW: VecStepObjectFrames, VecAngleToPoint, VecSetVelocityFromAngle, VecApplyVelocity, two range tests, The list pointer, the point (zTemp08-0B) and the speed $0100 are 16-bit stores.
; VecSoundCommand, VecStartListChannelKind2. The place words by the slot doubled in Y, saved: put back before
; each compare (PLY does not touch C and V; the compare sets the rest) and, where the OR is the last
; operation, followed by ORA #$00.
; Entry: X object, Y kept unless the step sets it. Exit: as the last instruction that ran.
HomeOnPointThenRingAndSound:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(AnimList_B6DA)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    rep #$20
    .a16
    lda #$00E0
    sta <zTemp08
    lda #$0030
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    pha
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    phy
    php
    txa
    asl a
    tay
    plp
    lda OBJ_X+1,y
    ora OBJ_Y+1,y
    beq @near
    ply
    ora #$00
    rts
@near:
    lda OBJ_X,y
    sec
    sbc #$E0
    clc
    adc #$04
    ply
    cmp #$08
    bcs @done
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    sec
    sbc #$30
    clc
    adc #$04
    ply
    cmp #$08
    bcs @done
    lda #$73
    CALL VecSoundCommand
    lda #$04
    sta OBJ_WORK_I,x
    lda #$B0
    sta OBJ_WORK_E,x
    phx
    lda #$83
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$0B
    sta OBJ_STATE,x
    lda #$02
    sta OBJ_SUBSTATE,x
@done:
    rts


; ---- Routines added to complete the file: asm/rondo/object/enemies_l8_st12.s converted for the SA-1 ----

.export StartPieceAtTopLeft


; @original StartPieceAtTopLeft 70:B56F
; WHAT IT DOES: Loads the object's record, clears slot $18, starts an object of type $28 there at the object's place,
; moves the new object's source to X $003C, Y $0030 with X speed $80 (OBJ_VX_LO), OBJ_WORK_D 4 and OBJ_WORK_K 1.
; HOW: LoadObjectRecord, ClearObjectInY, StartObjectAtPlace, stores. The 65816 form: OBJ_X and OBJ_Y are 16-bit stores, OBJ_VX's
; low byte alone is stored (byte data); Y $18 kept (SLOT2/YKEEP), C kept by php/plp.
; Entry: X object. Exit: A 1, Y $18, C from the record.
StartPieceAtTopLeft:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy #$18
    CALL VecClearObjectInY
    lda #$28
    CALL VecStartObjectAtPlace
    php
    SLOT2
    rep #$20
    .a16
    lda #$003C
    sta OBJ_X,y
    lda #$0030
    sta OBJ_Y,y
    sep #$20
    .a8
    lda #$80
    sta OBJ_VX,y
    YKEEP
    plp
    lda #$04
    sta OBJ_WORK_D,x
    lda #$01
    sta OBJ_WORK_K,x
    rts

; ---- The disc's tables the added routines read (made by tools/snes/logic/gamegen.py at build time from these lines) ----
