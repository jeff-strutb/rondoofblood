; @routine 050E:2A4 StageTriggerObject
; @run 6B:8AA4
; WHAT IT DOES: A stage object that is started by a hit. Its first frame loads its record and
; keeps the record's byte split in three (a number, an angle and a count); every later frame, when
; the pad overrides allow, hit-taken is under five and the hit-taken byte is set, it hands its two
; numbers to the stage (zField83, zField87) and starts step 2.
; HOW: LoadObjectRecord, then rotates of the record's byte; the later frames read PadOverrides
; by the count.
; Five stage overlays hold this code.
; WAITS: no.
; Entry: X the object. Exit: as the last path left it.
StageTriggerObject:
    lda a:OBJ_STATE,x
    bne StageTriggerObject_at0
    jsr VecLoadObjectRecord
    lda #$80
    clc
    adc a:OBJ_HITBOX_ON,x
    sta a:OBJ_HITBOX_ON,x
    lda a:OBJ_START_ARG,x
    tay
    and #$0F
    sta a:OBJ_WORK_E,x
    tya
    rol a
    rol a
    rol a
    tay
    and #$03
    sta a:OBJ_WORK_F,x
    tya
    rol a
    rol a
    and #$03
    sta a:OBJ_WORK_D,x
    rts
    stz a:OBJ_HIT_TAKEN,x
    rts
StageTriggerObject_at0:
    stz a:OBJ_INVULN_TIMER,x
    ldy a:OBJ_WORK_D,x
    lda a:PadOverrides,y
    beq ClearHitsTaken
    lda a:OBJ_HIT_TAKEN,x
    beq ClearHitsTaken
    cmp #$05
    bcs ClearHitsTaken
    lda a:OBJ_WORK_E,x
    sta z:zField83
    lda a:OBJ_WORK_F,x
    sta z:zField87
    lda #$01
    sta z:zField8C
    lda #$02
    sta z:zSubStep
    rts

; @routine 088B:784 ClearStageTimers
; @run 70:B784
; WHAT IT DOES: Clears four of the stage's object timers (slots 18 to 21 of the life timer column).
; HOW: Four stores of zero.
; WAITS: no.
; Entry: nothing. Exit: all registers and flags kept.
ClearStageTimers:
    stz a:OBJ_WORK_D+18
    stz a:OBJ_WORK_D+19
    stz a:OBJ_WORK_D+20
    stz a:OBJ_WORK_D+21
    rts

; @routine 092E:2FC StageTriggerObjectB
; @run 6B:8AFC
; WHAT IT DOES: StageTriggerObject's sibling for the stages that keep a five-bit number: the same first
; frame (a five-bit number and a count) and, later, it starts step 2 with a clear flag when the player
; may leave the top, and stops the object's speed.
; HOW: As StageTriggerObject, with PlayerMayLeaveTop in place of PadOverrides.
; Two stage overlays hold this code.
; WAITS: no.
; Entry: X the object. Exit: as the last path left it.
StageTriggerObjectB:
    lda a:OBJ_STATE,x
    bne StageTriggerObjectB_at0
    jsr VecLoadObjectRecord
    lda #$80
    clc
    adc a:OBJ_HITBOX_ON,x
    sta a:OBJ_HITBOX_ON,x
    lda a:OBJ_START_ARG,x
    tay
    and #$1F
    sta a:OBJ_WORK_E,x
    tya
    rol a
    rol a
    rol a
    and #$03
    sta a:OBJ_WORK_F,x
StageTriggerObjectB_at2:
    rts
StageTriggerObjectB_at0:
    stz a:OBJ_INVULN_TIMER,x
    lda a:OBJ_START_ARG,x
    bpl StageTriggerObjectB_at1
    lda a:PlayerDoorReady
    beq ClearHitsTaken
StageTriggerObjectB_at1:
    lda a:PlayerMayLeaveTop
    dec a
    beq StageTriggerObjectB_at2
    lda a:OBJ_HIT_TAKEN,x
    beq ClearHitsTaken
    cmp #$05
    bcs ClearHitsTaken
    lda a:OBJ_WORK_E,x
    sta z:zField83
    lda a:OBJ_WORK_F,x
    sta z:zField87
    stz z:zField8C
    lda #$02
    sta z:zSubStep
    stz a:OBJ_VX_HI
    stz a:OBJ_VX_LO
    rts
