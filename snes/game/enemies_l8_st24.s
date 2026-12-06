; The first boss's frame routines, part three: asm/rondo/object/enemies_l8_st24.s converted for the SA-1 (the
; routines Stage 0 runs). Conventions: snes/game/player_input.s's head; snes/game/batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "batch1.inc"

.export StartChannel81OnceThenStepScrollTable, NextStateThenStepScrollTable, StepListMarksThenSound74AtC8
.export SpinThenCountDownToState, SpinThenCountDownToPhase80, SpinThenCountPhaseDown, SpinThenCountWordDown

.import VecStartListChannelKind2, VecSoundCommand, VecStepObjectFrames, VecApplyVelocity
.import SetBossFixedFields, StepVerticalScrollTable, StartScriptAtTimerMarks, SpinOnCircle

.segment "CODE"
.a8
.i8

; @original StartChannel81OnceThenStepScrollTable 70:B0CA
; WHAT IT DOES: Once (OBJ_WORK_I 0) and unless the game's sub-mode is 5, sets OBJ_WORK_I and starts list $81 on
; channel 5; then sets the fixed fields and steps the scroll table.
; HOW: A test, VecStartListChannelKind2 between a PHX and a PLX, SetBossFixedFields, a tail jump into
; StepVerticalScrollTable.
; Entry: X object. Exit: as StepVerticalScrollTable.
StartChannel81OnceThenStepScrollTable:
    .a8
    .i8
    lda OBJ_WORK_I,x
    bne @step
    lda zGameSubMode
    cmp #$05
    beq @step
    inc OBJ_WORK_I,x
    phx
    ldx #$05
    lda #$81
    CALL VecStartListChannelKind2
    plx
@step:
    CALL SetBossFixedFields
    JUMP StepVerticalScrollTable

; @original NextStateThenStepScrollTable 70:B0E7
; WHAT IT DOES: Goes to the next state and steps the scroll table.
; HOW: An INC and a tail jump into StepVerticalScrollTable.
; Entry: X object. Exit: as StepVerticalScrollTable.
NextStateThenStepScrollTable:
    .a8
    .i8
    inc OBJ_STATE,x
    JUMP StepVerticalScrollTable

; @disc bytes AnimList_B612 70:B612 5
; @original StepListMarksThenSound74AtC8 70:B5E9
; WHAT IT DOES: Steps the animation list at $B612 and moves by the speed, starts the scripts at the timer's
; marks (StartScriptAtTimerMarks); when the X low byte is $C8 plays sound $74, restarts the animation and goes
; to the next state.
; HOW: VecStepObjectFrames, VecApplyVelocity, StartScriptAtTimerMarks, a compare (the X word's low byte by the 16-bit runs (rep #$20 / sep #$20): zTemp10.
; slot doubled in Y, saved), VecSoundCommand.
; Entry: X object, Y kept unless a call sets it. Exit: as the last instruction that ran.
StepListMarksThenSound74AtC8:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_B612)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    CALL StartScriptAtTimerMarks
    phy
    txa
    asl a
    tay
    lda OBJ_X,y
    ply
    cmp #$C8
    bcc @done
    bne @done
    lda #$74
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@done:
    rts

; @disc bytes AnimList_B6DA 70:B6DA 13
; @original SpinThenCountDownToState 70:B6B1
; WHAT IT DOES: Steps the animation list at $B6DA, sets slot 0's OBJ_WORK_E 2 and OBJ_WORK_F 0, spins on the
; circle (SpinOnCircle) and counts OBJ_WORK_E down; at zero sets it $40 and OBJ_WORK_I 2 and goes to the next
; state.
; HOW: VecStepObjectFrames, stores, SpinOnCircle, a memory decrement.
; Entry: X object. Exit: as the last instruction that ran.
SpinThenCountDownToState:
    .a8
    .i8
    lda #<AnimList_B6DA
    sta <zTemp10
    lda #>AnimList_B6DA
    sta <zTemp11
    CALL VecStepObjectFrames
    lda #$02
    sta OBJ_WORK_E
    stz OBJ_WORK_F
    CALL SpinOnCircle
    dec OBJ_WORK_E,x
    bne @done
    lda #$40
    sta OBJ_WORK_E,x
    lda #$02
    sta OBJ_WORK_I,x
    inc OBJ_STATE,x
@done:
    rts

; @original SpinThenCountDownToPhase80 70:B718
; WHAT IT DOES: As SpinThenCountDownToState, but at zero sets OBJ_WORK_J $80 and goes to the next state.
; HOW: VecStepObjectFrames, stores, SpinOnCircle, a memory decrement.
; Entry: X object. Exit: as the last instruction that ran.
SpinThenCountDownToPhase80:
    .a8
    .i8
    lda #<AnimList_B6DA
    sta <zTemp10
    lda #>AnimList_B6DA
    sta <zTemp11
    CALL VecStepObjectFrames
    lda #$02
    sta OBJ_WORK_E
    stz OBJ_WORK_F
    CALL SpinOnCircle
    dec OBJ_WORK_E,x
    bne @done
    lda #$80
    sta OBJ_WORK_J,x
    inc OBJ_STATE,x
@done:
    rts

; @original SpinThenCountPhaseDown 70:B73C
; WHAT IT DOES: Steps the animation list at $B6DA, spins on the circle, sets OBJ_WORK_I 2 and counts OBJ_WORK_J
; down; at zero restarts the animation, clears OBJ_WORK_I and goes to the next state.
; HOW: VecStepObjectFrames, SpinOnCircle, a memory decrement.
; Entry: X object. Exit: as the last instruction that ran.
SpinThenCountPhaseDown:
    .a8
    .i8
    lda #<AnimList_B6DA
    sta <zTemp10
    lda #>AnimList_B6DA
    sta <zTemp11
    CALL VecStepObjectFrames
    CALL SpinOnCircle
    lda #$02
    sta OBJ_WORK_I,x
    dec OBJ_WORK_J,x
    bne @done
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_WORK_I,x
    inc OBJ_STATE,x
@done:
    rts

; @original SpinThenCountWordDown 70:B7C7
; WHAT IT DOES: Steps the animation list at $B6DA, spins on the circle and counts the 16-bit timer
; OBJ_WORK_D:OBJ_WORK_E down; at zero clears OBJ_HITBOX_ON, goes to the next state and clears OBJ_SUBSTATE.
; HOW: VecStepObjectFrames, SpinOnCircle, a 16-bit subtract in memory a byte at a time, an ORA.
; Entry: X object. Exit: as the last instruction that ran.
SpinThenCountWordDown:
    .a8
    .i8
    lda #<AnimList_B6DA
    sta <zTemp10
    lda #>AnimList_B6DA
    sta <zTemp11
    CALL VecStepObjectFrames
    CALL SpinOnCircle
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    bne @done
    stz OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@done:
    rts


; ---- Routines added to complete the file: asm/rondo/object/enemies_l8_st24.s converted for the SA-1 ----

.include "slot.inc"
.export CountDownThenDrawAndSpawnRing

; @original CountDownThenDrawAndSpawnRing 70:B690
; WHAT IT DOES: When the scroll's screen byte is 2, counts OBJ_WORK_D down; at zero draws tile script 0, starts the
; ring of pieces (StartRingOfPieces), plays sound $56, sets the scroll's X limit to $0280 and OBJ_WORK_D $60 and goes
; to the next state.
; HOW: A compare, a memory decrement, DrawTileScript, StartRingOfPieces, SoundCommand, stores, an INC.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
CountDownThenDrawAndSpawnRing:
    .a8
    .i8
    lda ScrollXHiScreen
    cmp #$02
    bne @at0
    dec OBJ_WORK_D,x
    bne @at0
    lda #$00
    CLY_KEEP
    CALL VecDrawTileScript
    CALL StartRingOfPieces
    lda #$56
    CALL VecSoundCommand
    lda #$02
    sta ScrollXMaxHi
    lda #$80
    sta ScrollXMaxLo
    lda #$60
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; ---- The disc's tables the added routines read (made by tools/snes/logic/gamegen.py at build time from these lines) ----
