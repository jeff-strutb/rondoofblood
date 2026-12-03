; asm/rondo/system/stage_play.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export StagePlayerFrame, StagePlayerObjects, StageSubStepPlay
.export StageDemoPadStep, StageDemoPadRecord, StageDemoPadRecordNext, StageDemoPadPlay, StagePlayerToCentre
.export StagePausedIdle, StagePausedStep
.import HitTestAllObjects, MapOverlayBanks5And6, RichterVecFrame, RichterApplyMoveAndPushGoTo, RichterVecC3A7, StageSubStepDeath, StageChooseClearKind, StageSubStepFadeOut, StageSubStepFadeOutLate, StageSubStepTally, StageCameraStep, StageFadeTimer, StagePauseToggle, StepScrollAndRunObjects, StepStageFrame, VecPlayerAndCameraFrame, VecStartScriptSlotKind1

.segment "CODE"
.a8
.i8

; @original StagePlayerFrame 6B:80AB
; WHAT IT DOES: Runs the player program's frame: maps the banks 5 and 6 above zRamBaseBank and goes to the vector at
; $A000 of the program loaded there.
; HOW: MapOverlayBanks5And6, then the tail JMP to $A000.
; Entry: X and Y the caller's. Exit: as the player's frame leaves them, entered with A the second bank, N and Z from
; it, C and V from the map's add.
StagePlayerFrame:
.a8
.i8
    CALL MapOverlayBanks5And6
    JUMP RichterVecFrame          ; the player program's vector at $A000 (PlayerProgramFrame)

; @original StagePlayerObjects 6B:80B1
; WHAT IT DOES: Runs the player program's objects: maps the banks 5 and 6 above zRamBaseBank and goes to the vector at
; $A009 of the program loaded there.
; HOW: MapOverlayBanks5And6, then the tail JMP to $A009.
; Entry: X and Y the caller's. Exit: as the player's objects leave them, entered with A the second bank, N and Z from
; it, C and V from the map's add.
StagePlayerObjects:
.a8
.i8
    CALL MapOverlayBanks5And6
    JUMP RichterVecC3A7         ; the player program's vector at $A009 (PlayerProgramObjects)

; @original StageSubStepPlay 6B:81BA
; WHAT IT DOES: The stage's play sub-step, one frame: the demo's pad, the fade's countdown and the pause. Paused, the
; paused frame runs instead. Else: the wave counter steps; the player's slow timer counts down (script 9 in slot 7 at
; its end) and while it runs the layers' scroll steps are cleared and the player runs on even counts only; the
; player's frame, and unless a sub-step is asked for, the player and the camera (PlayerAndCameraFrame), the camera step
; and the player's objects (or the walk to the middle while zField8E's bit 7 is set), the scroll and the objects, the
; hit tests, the stage's frame and the player's move. Last, the sub-step asked for in zSubStep (cleared) runs from the
; table at $822D.
; HOW: PlayerSlowTimer is tested as one word (16-bit; Z identical, N and A unread); its two DECs stay byte-wise on purpose: the original counts the high byte down only when the low byte reaches zero, not on a borrow. ScrollStepX and ScrollStepY are cleared as words. Three JSRs into the overlay; BBR0 of zPaused; INC zWaveCounter; PlayerSlowTimerLo ORA Hi, two DECs; four STZs
; of the scroll steps; TST #1 of the timer's low byte twice; the JSRs; zSubStep doubled indexes the table, whose word
; is jumped through.
; Entry: X and Y the caller's. Exit: as the handler leaves them, entered with A and X twice zSubStep, N and Z from it,
; C its bit 7.
StageSubStepPlay:
.a8
.i8
    CALL StageDemoPadStep
    CALL StageFadeTimer
    CALL StagePauseToggle
    BBR_KEEP 0, <zPaused, StageSubStepPlay_run
    JUMP StagePausedStep
StageSubStepPlay_run:
    inc <zWaveCounter
    rep #$20
    .a16
    lda PlayerSlowTimer
    sep #$20
    .a8
    beq StageSubStepPlay_at0
    dec PlayerSlowTimer
    bne StageSubStepPlay_at1
    dec PlayerSlowTimer+1
    bne StageSubStepPlay_at1
    lda #$09
    ldx #$07
    CALL VecStartScriptSlotKind1
StageSubStepPlay_at1:
    rep #$20
    .a16
    stz ScrollStepX
    stz ScrollStepY
    sep #$20
    .a8
    TST_KEEP $01, PlayerSlowTimer
    bne StageSubStepPlay_at2
StageSubStepPlay_at0:
    jsr StagePlayerFrame
    lda <zSubStep
    bne StageSubStepPlay_next
    CALL VecPlayerAndCameraFrame
StageSubStepPlay_at2:
    lda <zField8E
    bpl StageSubStepPlay_at3
    CALL StagePlayerToCentre
    bra StageSubStepPlay_at4
StageSubStepPlay_at3:
    CALL StageCameraStep
    TST_KEEP $01, PlayerSlowTimer
    bne StageSubStepPlay_at4
    jsr StagePlayerObjects
StageSubStepPlay_at4:
    CALL StepScrollAndRunObjects
    CALL HitTestAllObjects
    CALL StepStageFrame
    CALL MapOverlayBanks5And6
    CALL RichterApplyMoveAndPushGoTo   ; the player program's vector at $A027 (PlayerProgramMoveAndPush)
StageSubStepPlay_next:
    lda <zSubStep
    stz <zSubStep
    asl a
    tax
    jmp (StagePlayHandlers,x)

; The sub-steps by zSubStep, as the disc's table at $822D holds them (gamedata.py checks its words); its first two
; are an RTS ($823B and $823C), which StagePlayNoSubStep is.
StagePlayHandlers:
    .addr StagePlayNoSubStep, StagePlayNoSubStep, NEAR_StageSubStepDeath, NEAR_StageChooseClearKind, NEAR_StageSubStepFadeOut
    .addr NEAR_StageSubStepFadeOutLate, NEAR_StageSubStepTally
StagePlayNoSubStep:
    rts

; The demo's pad record is read through zScriptPtr, a pointer stored in RAM by another file's code (the attract scene's demo
; start): its data bank is zScriptPtrBank, which the storing routine sets (MISSING STATE: zScriptPtrBank[1], in
; snes/game/hw/stage_play.txt). The record's three routines set the data bank from it around their read and put it back.
.macro DB_TO_PTR_BANK
    phb
    lda zScriptPtrBank
    pha
    plb
.endmacro

; The old data bank back from the stack; A, X, Y and every flag kept (B, the accumulator's high byte, is not).
.macro DB_BACK
    php
    xba
    pla
    plb
    pha
    xba
    plp
.endmacro

; @original StageDemoPadStep 6B:80E8
; WHAT IT DOES: While a demo runs, plays its frame's pad back from the pad record.
; HOW: zGameRunning zero ends at once (the original's branch is to the RTS before it, $80E7); else on into StageDemoPadPlay.
; The original maps the pad record's banks 8 and 9 above zRamBaseBank (TAM, the hardware's bank mapping; no write here);
; the record's bank is zScriptPtrBank (StageDemoPadPlay).
; Entry: nothing. Exit: no demo: A 0, Z 1, the rest kept. Else as StageDemoPadPlay.
StageDemoPadStep:
.a8
.i8
    lda <zGameRunning
    beq StageDemoPadStep_none
    jmp StageDemoPadPlay
StageDemoPadStep_none:
    rts

; @original StageDemoPadRecord 6B:80F8
; WHAT IT DOES: Records a demo's pad, one frame, in the form StageDemoPadPlay plays back: while the pad is the one the
; pair at zScriptPtr holds its count is counted on; a new pad, or a count of $FF, starts the next pair with a count of
; 1. The second pad's SELECT ends the record (zModeDone counted on).
; HOW: The data bank is the record's (DB_TO_PTR_BANK); the body is StageDemoPadRecordBody.
; Nothing is known to reach it: no JSR, JMP or table of the overlay names $80F8, and the BRA before it goes past it.
; Entry: the record's bank in zScriptPtrBank. Exit: as the body, the data bank back.
StageDemoPadRecord:
.a8
.i8
    DB_TO_PTR_BANK
    jsr StageDemoPadRecordBody
    DB_BACK
    rts

StageDemoPadRecordBody:
    lda (<zScriptPtr)
    cmp #$FF
    bne StageDemoPadRecord_at0
    jsr StageDemoPadRecordNextBody
StageDemoPadRecord_at0:
    lda BiosJoyTrigger2
    and #$04
    bne StageDemoPadRecord_end
    lda (<zScriptPtr)
    beq StageDemoPadRecord_at1
    ldy #$01
    lda BiosPadState
    cmp (<zScriptPtr),y
    bne StageDemoPadRecord_at2
    lda (<zScriptPtr)
    inc a
    sta (<zScriptPtr)
    rts
StageDemoPadRecord_at2:
    jsr StageDemoPadRecordNextBody
StageDemoPadRecord_at1:
    lda #$01
    sta (<zScriptPtr)
    tay
    lda BiosPadState
    sta (<zScriptPtr),y
    rts
StageDemoPadRecord_end:
    jsr StageDemoPadRecordNextBody
    bra StageDemoPadDone

; @original StageDemoPadRecordNext 6B:812B
; WHAT IT DOES: Starts a demo record's next pair: zScriptPtr steps by 2 and the pair there is cleared; a pointer that
; reaches $E000 ends the record (zModeDone counted on) instead.
; HOW: The data bank is the record's (DB_TO_PTR_BANK); the body is StageDemoPadRecordNextBody. zScriptPtr is 16-bit: one add of 2; the
; end test (high byte against $E0, the original's end of the record's window) only when the low byte carried (new low byte below 2). C, V, N, Z
; at exit are no longer the original's: nothing reads them (the only caller, StageSubStepPlay, goes on to StageFadeTimer).
; Nothing is known to reach it but StageDemoPadRecord, and nothing to reach that.
; Entry: the record's bank in zScriptPtrBank. Exit: the pair cleared: A 0, Y 1, N 0 and Z 0, C and V from the add (C from the
; CMP when the high byte stepped). The record over: A $E0, C 1, N and Z from zModeDone's INC, V from the add, Y kept. X kept.
StageDemoPadRecordNext:
.a8
.i8
    DB_TO_PTR_BANK
    jsr StageDemoPadRecordNextBody
    DB_BACK
    rts

StageDemoPadRecordNextBody:
    rep #$20
    .a16
    lda <zScriptPtr
    clc
    adc #$0002
    sta <zScriptPtr
    and #$00FF                  ; the low byte carried out only if the new low byte is below 2
    cmp #$0002
    sep #$20
    .a8
    bcs StageDemoPadRecordNext_at0
    lda <zScriptPtr+1
    cmp #$E0
    bne StageDemoPadRecordNext_at0
StageDemoPadDone:
    inc <zModeDone
    rts
StageDemoPadRecordNext_at0:
    lda #$00
    sta (<zScriptPtr)
    ldy #$01
    sta (<zScriptPtr),y
    rts

; @original StageDemoPadPlay 6B:8147
; WHAT IT DOES: Plays a demo's pad record back, one frame: the record (at zScriptPtr) is pairs of a count of frames
; and a pad. The pad goes to BiosPadState, its buttons not held the frame before to BiosJoyTrigger; when its count runs
; out the next pair comes. A count of zero ends the demo: zModeDone is counted on.
; HOW: The data bank is the record's (DB_TO_PTR_BANK); the body is StageDemoPadPlayBody. zScriptPtr's step by 2 is one 16-bit add (C, V, N, Z at exit no longer the original's; nothing reads them: StageSubStepPlay goes on to StageFadeTimer). zDemoPadFrames is the count
; left; at zero the pair's count is read through zScriptPtr. The pad is read at [zScriptPtr],1; zDemoPadLast keeps the
; pad given, its complement ANDed with the new one for the new presses. DEC zDemoPadFrames; at zero zScriptPtr steps by 2,
; its high byte counted on when the low carries.
; Entry: the record's bank in zScriptPtrBank. Exit: as the body: the record over: A 0, N and Z from zModeDone's INC. A pad
; given with frames left: A the pad, Y 1, N and Z from the DEC. The pair's last frame: A zScriptPtr's new low byte, Y 1,
; C and V from the add, N and Z from it, or from the high byte's INC when the low carried (C then 1). X kept.
StageDemoPadPlay:
.a8
.i8
    DB_TO_PTR_BANK
    jsr StageDemoPadPlayBody
    DB_BACK
    rts

StageDemoPadPlayBody:
    lda <zDemoPadFrames
    bne StageDemoPadPlay_pad
    lda (<zScriptPtr)
    beq StageDemoPadDone
    sta <zDemoPadFrames
StageDemoPadPlay_pad:
    ldy #$01
    lda (<zScriptPtr),y
    sta BiosPadState
    lda <zDemoPadLast
    eor #$FF
    and BiosPadState
    sta BiosJoyTrigger
    lda BiosPadState
    sta <zDemoPadLast
    dec <zDemoPadFrames
    beq StageDemoPadPlay_at0
    rts
StageDemoPadPlay_at0:
    rep #$20
    .a16
    lda <zScriptPtr
    clc
    adc #$0002
    sta <zScriptPtr
    sep #$20
    .a8
StageDemoPadPlay_at1:
    rts

; @original StagePlayerToCentre 6B:872C
; WHAT IT DOES: The walk that brings the player to the screen's middle while zField8E's bit 7 is set: his pad held
; forced for $80 frames and his objects run; standing (state 0 or 1, step 0) he is shown in his start pose and moved 4
; pixels a frame towards X $80 while the layers scroll 4 the other way and the camera steps. Within 2 of $80 the walk
; ends: zField8E's bit 7, the forced frames and the start pose cleared.
; HOW: OBJ_SUBSTATE and OBJ_STATE of slot 0; StagePlayerObjects; OBJ_X's low byte plus 2 masked with $FC (before the move)
; and $F8 (after it) against $80; ScrollStepX $FC00 or $0400 stored as one word (16-bit) by the side of $80 he is on; OBJ_X's low byte only is byte data (the original never carries into the high byte);
; StageCameraStep.
; Entry: nothing. Exit: not standing, or standing and his objects run: as StagePlayerObjects leaves them. Moved: A his
; X plus 2 masked with $F8, N, Z and C from the CMP with $80, V from the add; X and Y as the camera step left them. At
; the middle: A $80, Z 1, C 1, V from the last add.
StagePlayerToCentre:
.a8
.i8
    lda OBJ_SUBSTATE
    bne StagePlayerToCentre_at0
    lda OBJ_STATE
    cmp #$02
    bcc StagePlayerToCentre_at1
StagePlayerToCentre_at0:
    lda #$80
    sta OBJ_PAD_FORCE_FRAMES
    stz OBJ_PAD_FORCED
    jsr StagePlayerObjects
    rts
StagePlayerToCentre_at1:
    lda #$80
    sta OBJ_PAD_FORCE_FRAMES
    stz OBJ_PAD_FORCED
    lda #$01
    sta PlayerStartPose
    jsr StagePlayerObjects
    lda OBJ_X
    clc
    adc #$02
    and #$FC
    cmp #$80
    beq StagePlayerToCentre_at2
    lda OBJ_X
    bmi StagePlayerToCentre_at3
    rep #$20
    .a16
    lda #$FC00
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X
    clc
    adc #$04
    sta OBJ_X
    bra StagePlayerToCentre_at4
StagePlayerToCentre_at3:
    rep #$20
    .a16
    lda #$0400
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X
    clc
    adc #$FC
    sta OBJ_X
StagePlayerToCentre_at4:
    CALL StageCameraStep
    lda OBJ_X
    clc
    adc #$02
    and #$F8
    cmp #$80
    bne StagePlayerToCentre_end
StagePlayerToCentre_at2:
    RMB_KEEP 7, <zField8E
    stz OBJ_PAD_FORCE_FRAMES
    stz PlayerStartPose
StagePlayerToCentre_end:
    rts

; @original StagePausedIdle 6B:8EAE
; WHAT IT DOES: Returns: the paused frame's end while the pause screen is not up.
; HOW: One RTS.
; Entry: anything. Exit: all registers and flags kept.
StagePausedIdle:
.a8
.i8
    rts

; @original StagePausedStep 6B:8EEA
; WHAT IT DOES: The paused game's frame: nothing until the pause screen is up (zPaused bit 1), then its sequence.
; HOW: BBR1 of zPaused to the RTS at $8EAE (A and the flags kept); else on into StepStageSequence, a tail jump here.
; Entry: X and Y the caller's. Exit: bit 1 clear: all kept. Else as StepStageSequence leaves them.
StagePausedStep:
.a8
.i8
    BBR_KEEP 1, <zPaused, StagePausedIdle
    JUMP StepStageSequence
