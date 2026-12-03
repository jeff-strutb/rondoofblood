; Original asm/rondo/object/stage_triggers.s converted for the SA-1: the stage objects that a hit sets off, and a timer clear.
; See snes/game/player_input.s's head for the conventions.

.p816
.include "state.inc"

.export StageTriggerObject, ClearStageTimers, StageTriggerObjectB

.segment "CODE"
.a8
.i8

; @original StageTriggerObject 6B:8AA4
; WHAT IT DOES: A stage object that is started by a hit. Its first frame loads its record and
; keeps the record's byte split in three (a number, an angle and a count); every later frame, when
; the pad overrides allow, hit-taken is under five and the hit-taken byte is set, it hands its two
; numbers to the stage (zField83, zField87) and starts step 2.
; HOW: LoadObjectRecord, then rotates of the record's byte; the later frames read PadOverrides
; by the count. The original's ClearHitsTaken (the store after the first frame's rts) is the label below.
; Entry: X the object. Exit: as the last path left it.
StageTriggerObject:
    .a8
    .i8
    lda OBJ_STATE,x
    bne StageTriggerObject_at0
    CALL VecLoadObjectRecord
    lda #$80
    clc
    adc OBJ_HITBOX_ON,x
    sta OBJ_HITBOX_ON,x
    lda OBJ_START_ARG,x
    tay
    and #$0F
    sta OBJ_WORK_E,x
    tya
    rol a
    rol a
    rol a
    tay
    and #$03
    sta OBJ_WORK_F,x
    tya
    rol a
    rol a
    and #$03
    sta OBJ_WORK_D,x
    rts
ClearHitsTaken:
    stz OBJ_HIT_TAKEN,x
    rts
StageTriggerObject_at0:
    stz OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_D,x
    lda PadOverrides,y
    beq ClearHitsTaken
    lda OBJ_HIT_TAKEN,x
    beq ClearHitsTaken
    cmp #$05
    bcs ClearHitsTaken
    lda OBJ_WORK_E,x
    sta <zField83
    lda OBJ_WORK_F,x
    sta <zField87
    lda #$01
    sta <zField8C
    lda #$02
    sta <zSubStep
    rts

; @original ClearStageTimers 70:B784
; WHAT IT DOES: Clears four of the stage's object timers (slots 18 to 21 of the life timer column).
; HOW: Four stores of zero.
; Entry: nothing. Exit: all registers and flags kept.
ClearStageTimers:
    .a8
    .i8
    stz OBJ_WORK_D+18
    stz OBJ_WORK_D+19
    stz OBJ_WORK_D+20
    stz OBJ_WORK_D+21
    rts

; @original StageTriggerObjectB 6B:8AFC
; WHAT IT DOES: StageTriggerObject's sibling for the stages that keep a five-bit number: the same first
; frame (a five-bit number and a count) and, later, it starts step 2 with a clear flag when the player
; may leave the top, and stops the object's speed.
; HOW: As StageTriggerObject, with PlayerMayLeaveTop in place of PadOverrides; the speed word of slot 0
; (OBJ_VX) cleared as one 16-bit store.
; Entry: X the object. Exit: as the last path left it.
StageTriggerObjectB:
    .a8
    .i8
    lda OBJ_STATE,x
    bne StageTriggerObjectB_at0
    CALL VecLoadObjectRecord
    lda #$80
    clc
    adc OBJ_HITBOX_ON,x
    sta OBJ_HITBOX_ON,x
    lda OBJ_START_ARG,x
    tay
    and #$1F
    sta OBJ_WORK_E,x
    tya
    rol a
    rol a
    rol a
    and #$03
    sta OBJ_WORK_F,x
StageTriggerObjectB_at2:
    rts
StageTriggerObjectB_at0:
    stz OBJ_INVULN_TIMER,x
    lda OBJ_START_ARG,x
    bpl StageTriggerObjectB_at1
    lda PlayerDoorReady
    beq ClearHitsTaken
StageTriggerObjectB_at1:
    lda PlayerMayLeaveTop
    dec a
    beq StageTriggerObjectB_at2
    lda OBJ_HIT_TAKEN,x
    beq ClearHitsTaken
    cmp #$05
    bcs ClearHitsTaken
    lda OBJ_WORK_E,x
    sta <zField83
    lda OBJ_WORK_F,x
    sta <zField87
    stz <zField8C
    lda #$02
    sta <zSubStep
    rep #$20
.a16
    stz OBJ_VX
    sep #$20
.a8
    rts
