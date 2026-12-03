; asm/rondo/object/player_states.s converted for the SA-1: the box test of an object against the player, the angle nudge by
; velocity and scroll, and the flash's state steps. Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.

.p816
.include "state.inc"
.include "slot.inc"

.export ObjectTouchesPlayerBox, NudgeAngleByVelocityAndScroll, WaitForField85Two, StepFlashTimer
.export NextStateByKindBits, StepFlashTimerDown

.segment "CODE"
.a8
.i8

; @disc load stage 0
; @disc bytes NudgeAngleStepLo 6E:CD2D 2
; @disc bytes NudgeAngleStepFill 6E:CD2F 2
; @disc bytes NudgeAngleScrollFill 6E:CE79 2
; the flash's routines are in stage 12's overlay (6B:9D67 reads A5 85 C9 02 there)
; @disc load stage 12
; @disc bytes StepFlashTimerTerms 6B:9CFD 4
StepFlashTimerDownTerms = StepFlashTimerTerms   ; the same bytes at $9CFD

; @original ObjectTouchesPlayerBox 6E:C7C9
; WHAT IT DOES: Says whether the object lies within a box around the player: 8 either side of his X low byte and, from
; a point his Y low plus the box offset OBJ_HITBOX_DY, $14 either side. The answer is 0 for in and 1 for out.
; HOW: The first screen only (both high bytes zero); two add and compare windows of $10 and $28. The object's word fields
; by Y doubled (SLOT2), Y given back with the flags kept (YKEEP); the player is slot 0, its words at OBJ_X and OBJ_Y.
; Entry: X object. Exit: A 0 or 1, N and Z from it, C and V from the last window's add and compare. Clobbers zTemp00.
ObjectTouchesPlayerBox:
.a8
.i8
    lda OBJ_Y
    clc
    adc OBJ_HITBOX_DY
    sta <zTemp00
    SLOT2
    lda OBJ_X+1,y
    bne @out
    lda OBJ_X,y
    sec
    sbc OBJ_X
    clc
    adc #$08
    cmp #$10
    bcs @out
    lda OBJ_Y+1,y
    bne @out
    lda OBJ_Y,y
    sec
    sbc <zTemp00
    clc
    adc #$14
    cmp #$28
    bcs @out
    lda #$00
    YKEEP
    rts
@out:
    lda #$01
    YKEEP
    rts

; @original NudgeAngleByVelocityAndScroll 6E:CCE6
; WHAT IT DOES: Moves the object's angle pair OBJ_WORK_F and OBJ_WORK_G (and the counter OBJ_WORK_H): by two tables when it
; moves sideways (by its X speed's sign), then by the scroll speed ScrollSpeedX negated, NudgeAngleScrollFill by its sign.
; HOW: Chains of 8-bit adds with the carry carried from one to the next (OBJ_WORK_F, G, H are three separate byte arrays). OBJ_VX is read as one 16-bit word for the zero test (Z identical; N and A differ and nothing reads them: the next instruction loads A). Y (free at entry) is the slot doubled for OBJ_VX,
; then the sign index, as the original leaves it.
; Entry: X object. Exit: A the angle high byte stored, N and Z from it, C and V from its add. X kept, Y the sign index.
NudgeAngleByVelocityAndScroll:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sep #$20
    .a8
    beq @scroll
    lda OBJ_VX+1,y
    asl a
    rol a
    and #$01
    tay
    lda NudgeAngleStepLo,y
    clc
    adc OBJ_WORK_H,x
    sta OBJ_WORK_H,x
    lda NudgeAngleStepFill,y
    adc OBJ_WORK_F,x
    sta OBJ_WORK_F,x
    lda NudgeAngleStepFill,y
    adc OBJ_WORK_G,x
    sta OBJ_WORK_G,x
@scroll:
    ldy #$00
    lda ScrollSpeedX
    eor #$FF
    inc a
    bpl @positive
    iny
@positive:
    clc
    adc OBJ_WORK_F,x
    sta OBJ_WORK_F,x
    lda NudgeAngleScrollFill,y
    adc OBJ_WORK_G,x
    sta OBJ_WORK_G,x
    rts

; @original WaitForField85Two 6B:9D67
; WHAT IT DOES: Moves the object on to its next state when zField85 is 2.
; HOW: CMP #2; equal increments the state.
; Entry: X object. Exit: A zField85; N, Z, C from the compare, or N and Z from the new state. X, Y kept.
WaitForField85Two:
.a8
.i8
    lda <zField85
    cmp #$02
    bne NextStateByKindBits_at0
    inc OBJ_STATE,x
    rts

; @original StepFlashTimer 6B:9D71
; WHAT IT DOES: Counts the flash's frame timer down; at zero steps its list counter, and at four steps ends the flash
; (next state, bit 7 of zField8C, sound $71); before that it starts the next list.
; HOW: DEC of the timer, INC of OBJ_WORK_E read again for the CMP, the restart; the sound is a jump to VecSoundCommand.
; Entry: X object, Y kept. Exit: timer running: N and Z from it. Else as the flash's restart (A 2, N and Z the object's
; slot, C and V from the second add) or the sound.
StepFlashTimer:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @done
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$04
    bne @restart
    inc OBJ_STATE,x
    lda <zField8C
    ora #$80
    sta <zField8C
    lda #$71
    JUMP VecSoundCommand
@restart:
    lda #$04
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StepFlashTimerTerms,y
    clc
    adc OBJ_WORK_E,x
    sta OBJ_FRAME,x
    clc
    adc StepFlashTimerTerms+2,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
@done:
    rts

; @original NextStateByKindBits 6B:9DAF
; WHAT IT DOES: While zField8C bit 7 is clear, takes the object to the next state, sets its frame timer to 4, and
; takes it one state further when the low nibble of its next kind is 2 to 5, 10 or 11.
; HOW: INC of the state, one store, then compares of the nibble.
; Entry: X object. Exit: A the last value loaded or compared, N, Z, C from the compare or N and Z from the last INC.
NextStateByKindBits:
.a8
.i8
    lda <zField8C
    bmi NextStateByKindBits_at0
    inc OBJ_STATE,x
    lda #$04
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    and #$0F
    cmp #$02
    bcc @skip
    cmp #$06
    bcc @further
    cmp #$0A
    beq @further
    cmp #$0B
    beq @further
@skip:
    bra NextStateByKindBits_at0
@further:
    inc OBJ_STATE,x
NextStateByKindBits_at0:
    rts

; @original StepFlashTimerDown 6B:9DD6
; WHAT IT DOES: The flash's other step: counts its frame timer down; at zero counts the list counter down; below zero
; the flash ends (next state, sound $71), else the next list starts.
; HOW: DEC of the timer, DEC of OBJ_WORK_E, the restart as StepFlashTimer's.
; Entry: X object, Y kept. Exit: as StepFlashTimer.
StepFlashTimerDown:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @done
    dec OBJ_WORK_E,x
    bpl @restart
    inc OBJ_STATE,x
    lda #$71
    JUMP VecSoundCommand
@restart:
    lda #$04
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StepFlashTimerDownTerms,y
    clc
    adc OBJ_WORK_E,x
    sta OBJ_FRAME,x
    clc
    adc StepFlashTimerDownTerms+2,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
@done:
    rts
