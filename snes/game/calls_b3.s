; Object calls, calls_b3: asm/rondo/object/calls_b3.s converted for the SA-1 (15 routines).
.p816
.include "state.inc"
.include "huc.inc"
.export PushByAnswer088A, ToState5WhenSlot2Ready088B, StartWhenSlot18Ready088B, WhenSlot20Ready088B, LoadFrame4OrFall0B4C, ListFallMove0B4D
.export ClearFirstEmptySlot0EBD, StepListByWorkF1020, ListThenSubstate1_10CC, LandOnRowThenDebris117C, StartKind2AIn32To43_12DC, SpawnOddFramesAnswer13FB
.export LoadAndStartNext161D, RecordThenClear161E, ListThenClearOnCount16CC, SpawnOddFramesAnswer13FB_012

.segment "CODE"
.a8
.i8

; @original PushByAnswer088A 70:AF50
; WHAT IT DOES: When the routine at $AF65 answers C for Y 0, moves along X at the table's speed for OBJ_WORK_H (secret stage 04's overlay).
; HOW: The calls in turn. Converted: the high byte of the word OBJ_VX alone, stored by the doubled slot (byte data, not a word operation); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 31 33
; @disc bytes PushByAnswer088ASpeeds 70:AF63 2
PushByAnswer088A:
.a8
.i8
    CLY_KEEP
    CALL StepListByIndex088A
    bcc @at0
    ldy OBJ_WORK_H,x
    lda PushByAnswer088ASpeeds,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x             ; the high byte alone of the word (the whole part of the speed)
    plx
    CALL VecApplyVelocityX
@at0:
    rts

; @original ToState5WhenSlot2Ready088B 70:B031
; WHAT IT DOES: When the routine at $AF65 answers Z for slot 2: the animation restarted, state 5 (secret stage 04's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
ToState5WhenSlot2Ready088B:
.a8
.i8
    ldy #$02
    CALL StepListByIndex088A
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original StartWhenSlot18Ready088B 70:B5FC
; WHAT IT DOES: When the routine at $AF65 answers Z for slot $12: OBJ_WORK_L 1, OBJ_WORK_K 0, substate on (secret stage 04's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartWhenSlot18Ready088B:
.a8
.i8
    ldy #$12
    CALL StepListByIndex088A
    bne @at0
    lda #$01
    sta OBJ_WORK_L,x
    stz OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original WhenSlot20Ready088B 70:B630
; WHAT IT DOES: When the routine at $AF65 answers Z for slot $14: OBJ_WORK_K 128, substate on (secret stage 04's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
WhenSlot20Ready088B:
.a8
.i8
    ldy #$14
    CALL StepListByIndex088A
    bne @at0
    lda #$80
    sta OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadFrame4OrFall0B4C 70:BFFF
; WHAT IT DOES: In state 0 loads the record with frame 4; later falls (secret stage 06's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadFrame4OrFall0B4C:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$04
    sta OBJ_FRAME,x
    rts
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocityY

; @original ListFallMove0B4D 71:C0E5
; WHAT IT DOES: Plays the frame list at $C0F6, falls and moves (secret stage 06's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 43 45
; @disc bytes Frames0B4D_0F6 71:C0F6 10
ListFallMove0B4D:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames0B4D_0F6)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original ClearFirstEmptySlot0EBD 71:C0A7
; WHAT IT DOES: Clears the first empty slot from $15 to $1F, leaving it in Y with C set; C clear with none (Stage 09's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: Exit: as the last call, compare or load left them.
ClearFirstEmptySlot0EBD:
.a8
.i8
    ldy #$15
@at1:
    lda OBJ_KIND,y
    bne @at0
    CALL VecClearObjectInY
    sec
    rts
@at0:
    iny
    cpy #$20
    bne @at1
    clc
    rts

; @original StepListByWorkF1020 71:D8AA
; WHAT IT DOES: Plays the frame list the table at $DA62 gives for OBJ_WORK_F (Stage 0A's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 10
; @disc bytes Frames1020_26A 71:DA6A 6
; @disc bytes Frames1020_26F 71:DA6F 8
; @disc bytes Frames1020_276 71:DA76 6
; @disc bytes Frames1020_27B 71:DA7B 6
StepListByWorkF1020:
.a8
.i8
    lda OBJ_WORK_F,x
    asl a
    tay
    rep #$20
.a16
    lda StepListByWorkF1020Lists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rts

; @original ListThenSubstate1_10CC 70:BC68
; WHAT IT DOES: Plays the frame list at $BC7C; when it ends, substate 1 (secret stage 0A's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 67 69
; @disc bytes Frames10CC_47C 70:BC7C 30
ListThenSubstate1_10CC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames10CC_47C)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    rts
@at0:
    lda #$01
    sta OBJ_SUBSTATE,x
    rts

; @original LandOnRowThenDebris117C 70:BBD8
; WHAT IT DOES: When the object reaches the row at $Dx: sound $23, then on to the routine at $A90B with A 0 (Stage 0B's overlay).
; HOW: The calls in turn. Converted: the low byte of the word OBJ_Y alone, read by the doubled slot (byte data compared with a constant); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LandOnRowThenDebris117C:
.a8
.i8
    phx
    txa
    asl a
    tax
    lda OBJ_Y,x                ; the low byte alone of the word (compared with a constant)
    plx
    and #$F0
    cmp #$D0
    bne @at0
    lda #$23
    CALL VecSoundCommand
    CLA_KEEP
    JUMP StartDebrisBurst
@at0:
    rts

; @original StartKind2AIn32To43_12DC 70:B82E
; WHAT IT DOES: Starts kind $2A objects at this place in slots $20 to $2B (Stage 0C's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartKind2AIn32To43_12DC:
.a8
.i8
    ldy #$20
@at0:
    CALL VecClearObjectInY
    lda #$2A
    CALL VecStartObjectAtPlace
    iny
    cpy #$2C
    bcc @at0
    rts

; @original SpawnOddFramesAnswer13FB 70:B493
; WHAT IT DOES: Every other frame, starts a kind $3E object at this place in a free slot; C says whether (secret stage 0C's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnOddFramesAnswer13FB:
.a8
.i8
    lda <zWaveCounter
    and #$01
    bne SpawnOddFramesAnswer13FB_at0
    CALL VecFindFreeSlotFrom30
    bcc SpawnOddFramesAnswer13FB_at0
    lda #$3E
    CALL VecStartObjectAtPlace
    sec
    rts
SpawnOddFramesAnswer13FB_at0:
SpawnOddFramesAnswer13FB_012:
    clc
    rts

; @original LoadAndStartNext161D 71:C630
; WHAT IT DOES: Loads the record, OBJ_WORK_H $C0, and starts a kind $4E object at this place in the next slot (Stage 0E's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAndStartNext161D:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_WORK_H,x
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$4E
    CALL VecStartObjectAtPlace
    rts

; @original RecordThenClear161E 71:CBD9
; WHAT IT DOES: A first call only counts OBJ_WORK_E; the next records the object's event and clears it (Stage 0E's overlay).
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
RecordThenClear161E:
.a8
.i8
    lda OBJ_WORK_E,x
    bne @at0
    inc OBJ_WORK_E,x
    rts
@at0:
    CALL VecRecordObjectEvent
    JUMP VecClearObject

; @original ListThenClearOnCount16CC 70:BBE0
; WHAT IT DOES: Plays the frame list at $BBD7 and counts OBJ_WORK_D; at zero the object is cleared (secret stage 0E's overlay).
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 82 84
; @disc bytes Frames16CC_3D7 70:BBD7 10
ListThenClearOnCount16CC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(Frames16CC_3D7)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_D,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; Tables written from the disc (pointers to routines and lists of this file).
StepListByWorkF1020Lists:                    ; 71:DA62, 4 pointers, written from the disc
    .addr Frames1020_26A
    .addr Frames1020_26F
    .addr Frames1020_276
    .addr Frames1020_27B
