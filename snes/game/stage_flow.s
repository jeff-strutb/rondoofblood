; asm/rondo/system/stage_flow.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export StageCameraStep, StageScrollSpeedsOff, StagePauseToggle, StageChooseClearKind
.export StageVec8009_024D, StageStart024D, StageStartBossMusic, StageStartMusicBoss, StageStartMusicKeep, StageStartMusicByStage
.export StageStartSound, StageStartPlain, StageStartDone, StageFadeTimer, StageSubStepDeath, StageSubStepFadeOut
.export StageSubStepFadeOutLate, StageSubStepTally, StageForcedWalk, StageForcedWalkB, StageFallRight, StageFallPose
.export StageFallRightLand, StageFallRightDone, StageFallLeft, StageFallLeftLand, StageFallStepNext, StageFallLeftDone
.export StageRestartInPlace, StageShowStartFrame, StageClearedWaitScroll, StageSectionNext024D, StageClearedScrollOn, StagePauseSet
.import StageCameraFor, ClearScrollSpeedsFor, MapOverlayBank7

.segment "CODE"
.a8
.i8

; @original StageCameraStep 6B:80BF
; WHAT IT DOES: The camera's frame with the overlay's bank 7 mapped.
; HOW: MapOverlayBank7, then the tail JMP to $A08D, the C of the routine loaded there.
; Entry: nothing. Exit: as CameraStep, entered with A the bank, N, Z, C and V from the map's add.
StageCameraStep:
.a8
.i8
    CALL MapOverlayBank7
    JUMP StageCameraFor             ; the stage's own $A000 code's CameraStep (stage_tables.s)

; @original StageScrollSpeedsOff 6B:80C5
; WHAT IT DOES: Stops the layers' scroll: maps the overlay's bank 7 and runs its ClearScrollSpeeds.
; HOW: MapOverlayBank7, then the tail JMP to $A067, the C of the routine loaded there.
; Entry: X and Y the caller's. Exit: as ClearScrollSpeeds leaves them, entered with A the bank and N, Z, C and V
; from the map's add.
StageScrollSpeedsOff:
.a8
.i8
    CALL MapOverlayBank7
    JUMP ClearScrollSpeedsFor       ; the stage's own $A000 code's ClearScrollSpeeds (stage_tables.s)

; @original StagePauseToggle 6B:81A2
; WHAT IT DOES: Pauses the stage when RUN is pressed, unless the fade is running, the display is still off, or
; zPaused's bit 1 holds the pause.
; HOW: zFadeActive XOR 1 must not be zero; BiosJoyTrigger's bit 3; zDisplayDelay zero; BBS1 of zPaused (a read);
; StagePauseSet.
; Entry: nothing. Exit: A the last value loaded or computed, N and Z from it; or as StagePauseSet. X, Y, C and V kept.
StagePauseToggle:
.a8
.i8
    lda zFadeActive
    eor #$01
    beq StagePauseToggle_at0
    lda BiosJoyTrigger
    and #$08
    beq StagePauseToggle_at0
    lda zDisplayDelay
    bne StagePauseToggle_at0
    BBS_KEEP 1, <zPaused, StagePauseToggle_at0
    CALL StagePauseSet
StagePauseToggle_at0:
    rts

; @original StageChooseClearKind 6B:8260
; WHAT IT DOES: Chooses how the cleared stage plays out (zClearKind) from zField8C: 0 gives 2, negative 4, else 1 for
; 1, 2, $0D, $0E and 7 up to $0A but $0B and $0C, and 3 otherwise; then sub-mode 3 with the scroll stopped and the
; forced presses and time-slowing cleared.
; HOW: CMP chain on zField8C read once; StageScrollSpeedsOff by the C at $80C5.
; Entry: nothing. Exit: as the call at $80C5 and the stores leave them; A, N and Z as that left them.
StageChooseClearKind:
.a8
.i8
    lda zField8C
    beq @at0
    bmi @at1
    ldx #$01
    stx HitAttackFlags
    cmp #$03
    bcc @at2
    cmp #$07
    bcc @at3
    cmp #$0B
    beq @at3
    cmp #$0C
    beq @at3
    cmp #$0F
    bcs @at3
@at2:
    lda #$01
    bra @at4
@at3:
    lda #$03
    bra @at4
@at1:
    lda #$04
    bra @at4
@at0:
    lda #$02
@at4:
    sta zClearKind
    lda #$03
    sta zGameSubMode
    stz zField85
    jsr StageScrollSpeedsOff
    stz PadForcedPress
    stz PadForcedPressB
    stz TimeSlowMode
    rts

; @original StageVec8009_024D 6B:8009
; WHAT IT DOES: Goes to ClearStageBitRowsFour.
; HOW: One jump.
; Entry, exit: as the routine at $92D9.
StageVec8009_024D:
.a8
.i8
    JUMP ClearStageBitRowsFour

; @original StageStart 6B:802D
; WHAT IT DOES: A stage's start: the game state wiped, its lists, VRAM runs, set-up, objects and player, then the
; music by stage: with zField8E's bit 0 clear StageStartPlain; else the secret stages StageStartMusicByStage, stage $0C
; StageStartMusicKeep, stage $10 the boss music, others the card's play-again.
; HOW: The calls in turn; zField82 indexes SectionOrder for zField86; bit 0 of zField8E and compares of zStage.
; Entry: nothing. Exit: as the music routine, or as the play-again.
; (Stage 0's program, sector 024D: StageStart itself chooses the loaded program's copy, stage_program_dispatch.s.)
StageStart024D:
.a8
.i8
    CALL VecResetGameState
    CALL StartStageLists
    CALL ExpandStageVramRuns
    CALL InitStage
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01
    CALL SpawnStageObjectsRows34
    CALL SetUpStageObjects
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    ldy <zField82
    lda SectionOrder,y
    sta <zField86
    CALL ResetStageVariables024D
    lda <zField8E               ; BBR0: the load sets what the next load of zStage sets
    and #$01
    beq StageStartPlain
    lda <zStage
    bmi StageStartMusicByStage
    cmp #$0C
    beq StageStartMusicKeep
    cmp #$10
    beq StageStartMusicBoss
    JUMP VecCdPlayAgain

; @original StageStartBossMusic 6B:806A
; WHAT IT DOES: The boss music, then the start's end.
; HOW: JSR StageStartMusicBoss, BRA to StageStartDone.
; Entry: X and Y the caller's. Exit: as StageStartDone, the rest as the music left them.
StageStartBossMusic:
.a8
.i8
    jsr StageStartMusicBoss
    bra StageStartDone

; @original StageStartMusicBoss 6B:806E
; WHAT IT DOES: The music stopped and the sound $5B kept and sent, with zField8E's bit 3 set.
; HOW: SMB3, the stop vector, BRA to StageStartSound.
; Entry: X and Y the caller's. Exit: as StageStartSound.
StageStartMusicBoss:
.a8
.i8
    SMB_KEEP 3, <zField8E
    CALL VecStopSound
    lda #$5B
    bra StageStartSound

; @original StageStartMusicKeep 6B:8077
; WHAT IT DOES: StageStartMusicByStage with zField8E's bit 3 set, so the fade's end sends the sound.
; HOW: SMB3, running into StageStartMusicByStage.
; Entry: A zStage. Exit: as StageStartMusicByStage.
StageStartMusicKeep:
.a8
.i8
    SMB_KEEP 3, <zField8E

; @original StageStartMusicByStage 6B:8079
; WHAT IT DOES: For a stage of $80 or more: stage $80 itself nothing; else the music stopped and the sound $5A.
; HOW: CMP #$80; the stop vector; running into StageStartSound.
; Entry: A zStage. Exit: stage $80: N and Z from the compare, C 1; else as StageStartSound.
StageStartMusicByStage:
.a8
.i8
    cmp #$80
    beq StageStartDone_at0
    CALL VecStopSound
    lda #$5A

; @original StageStartSound 6B:8082
; WHAT IT DOES: Keeps the stage's start sound as zFadeSound and sends it.
; HOW: STA zFadeSound, the tail jump to the sound hook.
; Entry: A the sound, X and Y the caller's. Exit: as SoundCommand.
StageStartSound:
.a8
.i8
    sta <zFadeSound
    JUMP VecSoundCommand

; @original StageStartPlain 6B:8087
; WHAT IT DOES: The start with zField8E's bit 0 clear: stage $10 the boss music, stage $0C the by-stage music, others
; none; then the start's end.
; HOW: CPs of zStage read once; the call to StageStartMusicKeep.
; Entry: nothing. Exit: as StageStartDone, the rest as the music left them.
StageStartPlain:
.a8
.i8
    lda <zStage
    cmp #$10
    beq StageStartBossMusic
    cmp #$0C
    bne StageStartDone
    jsr StageStartMusicKeep

; @original StageStartDone 6B:8093
; WHAT IT DOES: The stage start's end: sub-mode 5, the forced pad's frames counted down, the player's start pose set.
; HOW: Stores and a DEC.
; Entry: nothing. Exit: A 1, N and Z from it; X, Y, C and V kept.
StageStartDone:
.a8
.i8
    lda #$05
    sta <zGameSubMode
    dec OBJ_PAD_FORCE_FRAMES
    lda #$01
    sta PlayerStartPose
StageStartDone_at0:
    rts

; @original StageFadeTimer 6B:8178
; WHAT IT DOES: The fade's countdown, two a frame. When the count reaches zero on the first step the fade is running
; (zFadeActive 1) and, unless zField8E's bits 3 or 4 are set, the card starts its CD fade of type $0C; when it
; reaches zero on the second the mark is cleared and, unless bit 4 is set, the sound zFadeSound goes out (bit 3 set)
; or the CD fade of type 0.
; HOW: Two DECs of zFadeCount with a test after each; the bit tests of zField8E (BBS_KEEP: A and the flags kept); the
; sound hook or the card's cd_fade, reached by a tail jump.
; Entry: X and Y the caller's. Exit: count zero: A 0, N and Z from it; else N and Z from the last DEC or test, A the
; value the last test loaded; after the sound or the fade, as they leave them. X and Y kept.
StageFadeTimer:
.a8
.i8
    lda <zFadeCount
    beq StageFadeTimer_done
    dec <zFadeCount
    beq StageFadeTimer_at0
    dec <zFadeCount
    stz <zFadeActive
    BBS_KEEP 4, <zField8E, StagePauseToggle_at0
    BBS_KEEP 3, <zField8E, StageFadeTimer_at1
    lda #$00
    JUMP BiosCdFade
StageFadeTimer_at1:
    lda <zFadeSound
    JUMP VecSoundCommand
StageFadeTimer_at0:
    lda #$01
    sta <zFadeActive
    lda <zField8E
    and #$18
    bne StageFadeTimer_done
    lda #$0C
    JUMP BiosCdFade
StageFadeTimer_done:
    rts                         ; the original's branches go to the RTS of StagePauseToggle, out of reach here

; @original StageSubStepDeath 6B:823D
; WHAT IT DOES: Sub-step for the player's death: sub-mode 2 with zField80 and zField89 cleared, the scroll stopped,
; the forced presses and the fall's step cleared; when the time-slowing mode is set it is cleared and the fade
; starts again from 2.
; HOW: Stores; StageScrollSpeedsOff; TimeSlowMode; the tail jump to StageFadeTimer.
; Entry: X and Y the caller's. Exit: A TimeSlowMode (0), N and Z from it, the rest as StageScrollSpeedsOff left them;
; else as StageFadeTimer.
StageSubStepDeath:
.a8
.i8
    lda #$02
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    jsr StageScrollSpeedsOff
    stz PadForcedPress
    stz PadForcedPressB
    stz <zFallStep
    lda TimeSlowMode
    bne StageSubStepDeath_at0
    rts
StageSubStepDeath_at0:
    stz TimeSlowMode
    lda #$02
    sta <zFadeCount
    jmp StageFadeTimer

; @original StageSubStepFadeOut 6B:82A2
; WHAT IT DOES: Sub-step to the fade: sub-mode 4 from its first step, zField89 cleared, the scroll stopped.
; HOW: Stores, then the tail jump to StageScrollSpeedsOff.
; Entry: X and Y the caller's. Exit: as StageScrollSpeedsOff.
StageSubStepFadeOut:
.a8
.i8
    lda #$04
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    jmp StageScrollSpeedsOff

; @original StageSubStepFadeOutLate 6B:82AD
; WHAT IT DOES: Sub-step to the fade at its step 5: sub-mode 4, zField80 5, zField89 cleared, the scroll stopped.
; HOW: Stores, then the tail jump to StageScrollSpeedsOff.
; Entry: X and Y the caller's. Exit: as StageScrollSpeedsOff.
StageSubStepFadeOutLate:
.a8
.i8
    lda #$04
    sta <zGameSubMode
    lda #$05
    sta <zField80
    stz <zField89
    jmp StageScrollSpeedsOff

; @original StageSubStepTally 6B:82BA
; WHAT IT DOES: Sub-step to the tally: sub-mode 6 with zField80 and zField89 cleared, the scroll stopped, the forced
; presses and the fall's step cleared, the player's work bytes F cleared and E $40; when the time-slowing mode is
; set it is cleared and the fade starts again from 2.
; HOW: Stores; StageScrollSpeedsOff; TimeSlowMode; the tail jump to StageFadeTimer.
; Entry: X and Y the caller's. Exit: A TimeSlowMode (0), N and Z from it, the rest as StageScrollSpeedsOff left them;
; else as StageFadeTimer.
StageSubStepTally:
.a8
.i8
    lda #$06
    sta <zGameSubMode
    stz <zField80
    stz <zField89
    jsr StageScrollSpeedsOff
    stz PadForcedPress
    stz PadForcedPressB
    stz <zFallStep
    stz OBJ_TALLY_STEP
    lda #$40
    sta OBJ_TALLY_WAIT
    lda TimeSlowMode
    bne StageSubStepTally_at0
    rts
StageSubStepTally_at0:
    stz TimeSlowMode
    lda #$02
    sta <zFadeCount
    jmp StageFadeTimer

; @original StageForcedWalk 6B:831D
; WHAT IT DOES: A sub-mode 3 start (zField87 0): the stage set up (InitStage), sub-mode 1, and the player walked by a
; forced pad away from the side he faces: $18 frames when zField8C is set (it is cleared).
; HOW: CALL InitStage; zGameSubMode 1; OBJ_PAD_FORCE_FRAMES; facing XOR 1 picks the pad from ForcedWalkPads.
; Entry: nothing. Exit: A the pad, N and Z from it, X the table index; Y, C and V as InitStage left them.
StageForcedWalk:
.a8
.i8
    CALL InitStage
    lda #$01
    sta <zGameSubMode
    lda <zField8C
    beq StageForcedWalk_at0
    stz <zField8C
    lda #$18
    sta OBJ_PAD_FORCE_FRAMES
StageForcedWalk_at0:
    lda OBJ_FACING_LEFT
    eor #$01
    and #$01
    tax
    lda ForcedWalkPads,x
    sta OBJ_PAD_FORCED
    rts

; @original StageForcedWalkB 6B:8340
; WHAT IT DOES: A sub-mode 3 start (zField87 1): as StageForcedWalk, the same bytes at their own address.
; HOW: As StageForcedWalk.
; Entry, exit: as StageForcedWalk.
StageForcedWalkB:
.a8
.i8
    CALL InitStage
    lda #$01
    sta <zGameSubMode
    lda <zField8C
    beq StageForcedWalkB_at0
    stz <zField8C
    lda #$18
    sta OBJ_PAD_FORCE_FRAMES
StageForcedWalkB_at0:
    lda OBJ_FACING_LEFT
    eor #$01
    and #$01
    tax
    lda ForcedWalkPads,x
    sta OBJ_PAD_FORCED
    rts

; @original StageFallRight 6B:8361
; WHAT IT DOES: The fall to the right (zField87 2), a step a frame: the first sets the player's speed $0140 and runs
; into StageFallPose; the second StageFallRightLand; the third StageFallRightDone.
; HOW: zFallStep decremented twice with branches; OBJ_VX is one 16-bit store ($0140); A (original 1) is dead: StageFallPose loads A.
; Entry: nothing. Exit: as the step taken.
StageFallRight:
.a8
.i8
    lda <zFallStep
    dec a
    beq StageFallRightLand
    dec a
    beq StageFallRightDone
    rep #$20
    .a16
    lda #$0140
    sta OBJ_VX                  ; the player's speed word, slot 0
    sep #$20
    .a8

; @original StageFallPose 6B:8373
; WHAT IT DOES: The fall's first step: the player's animation 0 set and its sound, then the step counted on.
; HOW: MapOverlayBanks5And6, the player program's set-animation vector with A 0, its animation-sound vector, BRA to the
; INC of zFallStep.
; Entry: nothing. Exit: N and Z from the new step; the rest as the animation-sound vector left it.
StageFallPose:
.a8
.i8
    CALL MapOverlayBanks5And6
    lda #$00
    CALL MariaVecSetAnimation
    CALL MariaVecAnimationSound
    bra StageFallRightLand_at0

; @original StageFallRightLand 6B:8380
; WHAT IT DOES: The fall to the right's middle step: the player idle, his animation sound, and until his X passes $10
; on a screen past the first the step counts on; else his landing.
; HOW: MapOverlayBanks5And6, the animation-tick and animation-sound vectors; OBJ_X's two bytes; the tail jump to the
; apply-velocity vector with X 0, or INC zFallStep.
; Entry: nothing. Exit: counting: N and Z from the new step; else as the apply-velocity vector.
StageFallRightLand:
.a8
.i8
    CALL MapOverlayBanks5And6
    CALL MariaVecAnimationTick
    CALL MariaVecAnimationSound
    lda OBJ_X+1
    beq StageFallRightLand_at1
    lda OBJ_X
    cmp #$10
    bcs StageFallRightLand_at0
StageFallRightLand_at1:
    ldx #$00
    JUMP MariaVecObjectApplyVelocity
StageFallRightLand_at0:
    inc <zFallStep
    rts

; @original StageFallRightDone 6B:839C
; WHAT IT DOES: The last step of the fall to the right: the stage set up again and the player walked on by pad $20.
; HOW: CALL InitStage; sub-mode 1, zField8C cleared; $20 frames of pad $20.
; Entry: nothing. Exit: A $20, N and Z from it; X, Y, C and V as InitStage left them.
StageFallRightDone:
.a8
.i8
    CALL InitStage
    lda #$01
    sta <zGameSubMode
    stz <zField8C
    lda #$20
    sta OBJ_PAD_FORCE_FRAMES
    lda #$20
    sta OBJ_PAD_FORCED
    rts

; @original StageFallLeft 6B:83B0
; WHAT IT DOES: The fall to the left (zField87 3): the second step StageFallLeftLand, the third StageFallLeftDone; the
; first, with the object in slot $50 of kind $30, counts the step on twice, else sets the player's speed -$0140, poses
; him (StageFallPose) and runs into StageFallLeftLand.
; HOW: zFallStep decremented twice; OBJ_KIND of slot $50; calls and a branch to StageFallStepNext; JSR StageFallPose; OBJ_VX is one 16-bit store ($FEC0); A is dead: StageFallPose loads A.
; Entry: nothing. Exit: as the step taken.
StageFallLeft:
.a8
.i8
    lda <zFallStep
    dec a
    beq StageFallLeftLand
    dec a
    beq StageFallLeftDone
    lda OBJ_KIND+80
    cmp #$30
    bne StageFallLeft_at0
    jsr StageFallStepNext
    bra StageFallStepNext
StageFallLeft_at0:
    rep #$20
    .a16
    lda #$FEC0
    sta OBJ_VX                  ; the player's speed word, slot 0
    sep #$20
    .a8
    jsr StageFallPose

; @original StageFallLeftLand 6B:83D0
; WHAT IT DOES: The fall to the left's middle step: as StageFallRightLand, counting on while his X is below $F0.
; HOW: As StageFallRightLand.
; Entry, exit: as StageFallRightLand.
StageFallLeftLand:
.a8
.i8
    CALL MapOverlayBanks5And6
    CALL MariaVecAnimationTick
    CALL MariaVecAnimationSound
    lda OBJ_X+1
    beq StageFallLeftLand_at0
    lda OBJ_X
    cmp #$F0
    bcc StageFallStepNext
StageFallLeftLand_at0:
    ldx #$00
    JUMP MariaVecObjectApplyVelocity

; @original StageFallStepNext 6B:83E9
; WHAT IT DOES: Counts the fall's step on.
; HOW: INC zFallStep.
; Entry: nothing. Exit: N and Z from the new step. A, X, Y, C and V kept.
StageFallStepNext:
.a8
.i8
    inc <zFallStep
    rts

; @original StageFallLeftDone 6B:83EC
; WHAT IT DOES: The last step of the fall to the left: as StageFallRightDone with pad $80.
; HOW: As StageFallRightDone.
; Entry: nothing. Exit: A $80, N and Z from it; X, Y, C and V as InitStage left them.
StageFallLeftDone:
.a8
.i8
    CALL InitStage
    lda #$01
    sta <zGameSubMode
    stz <zField8C
    lda #$20
    sta OBJ_PAD_FORCE_FRAMES
    lda #$80
    sta OBJ_PAD_FORCED
    rts

; @original StageRestartInPlace 6B:8413
; WHAT IT DOES: Sets the stage up anew in place: the screen cleared, its lists, VRAM runs, set-up, objects and the
; player's start, then sub-mode 1 with zField86 from zField83.
; HOW: ClearScreenState, StartStageLists, ExpandStageVramRuns, InitStage, SpawnStageObjectsRows01, zField8A 2,
; MapOverlayBanks5And6, the player program's start vector, SetUpStageObjects.
; Entry: nothing. Exit: A zField83, N and Z from it; X, Y, C and V as SetUpStageObjects left them.
StageRestartInPlace:
.a8
.i8
    CALL VecClearScreenState
    CALL StartStageLists
    CALL ExpandStageVramRuns
    CALL InitStage
    CALL SpawnStageObjectsRows01
    lda #$02
    sta <zField8A
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SetUpStageObjects
    stz <zFadeActive
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    lda <zField83
    sta <zField86
    rts

; @original StageShowStartFrame 6B:8448
; WHAT IT DOES: The player's frame by character set, then his animation sound.
; HOW: MapOverlayBanks5And6; OBJ_FRAME of slot 0 from StartFrameByCharacter; the tail jump to the animation-sound vector.
; Entry: nothing. Exit: as the vector, entered with X zCharacter, A the frame, N and Z from it.
StageShowStartFrame:
.a8
.i8
    CALL MapOverlayBanks5And6
    ldx <zCharacter
    lda StartFrameByCharacter,x
    sta OBJ_FRAME
    JUMP MariaVecAnimationSound

; @original StageClearedWaitScroll 6B:84C7
; WHAT IT DOES: A cleared stage's step: the scroll and the objects run, and once zField8C's bit 7 is set the next
; step comes.
; HOW: StepScrollAndRunObjects; zField8C negative counts zField85 on.
; Entry: X the caller's. Exit: A zField8C, N and Z from it or from zField85's INC; X, Y, C and V as the objects left
; them.
StageClearedWaitScroll:
.a8
.i8
    CALL StepScrollAndRunObjects
    lda <zField8C
    bpl StageClearedWaitScroll_at0
    inc <zField85
StageClearedWaitScroll_at0:
    rts

; @original StageSectionNext 6B:866A
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from SectionOrder by it.
; HOW: INC zField82, read again as the index, one table read, one store.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
; (Stage 0's program, sector 024D: StageSectionNext itself chooses the loaded program's copy, stage_program_dispatch.s.)
StageSectionNext024D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda SectionOrder,y
    sta <zField83
    rts

; @original StageClearedScrollOn 6B:8695
; WHAT IT DOES: A cleared stage's step: the scroll and the objects run, zField8C's bit 7 is cleared and the next step
; comes.
; HOW: StepScrollAndRunObjects; RMB7 of zField8C (A and the flags kept); INC zField85.
; Entry: X the caller's. Exit: N and Z from zField85's INC; A, X, Y, C and V as the objects left them.
StageClearedScrollOn:
.a8
.i8
    CALL StepScrollAndRunObjects
    RMB_KEEP 7, <zField8C
    inc <zField85
    rts

; @original StagePauseSet 6B:8ED4
; WHAT IT DOES: Pauses the stage. While the opening sequence's toggle is set, or the stage is paused already, the
; pause is held (zPaused bits 0 and 1 set); otherwise zPaused is 1 and the opening sequence's frame count is cleared.
; HOW: StageSequenceToggle, bit 0 of zPaused (a read), STZ StageSequenceDelay; one store to zPaused.
; Entry: nothing. Exit: A zPaused's new value, N and Z from it. X, Y, C and V kept.
StagePauseSet:
.a8
.i8
    lda StageSequenceToggle
    bne StagePauseSet_at0
    lda <zPaused                ; BBS0 of zPaused: A is loaded again on both paths
    and #$01
    bne StagePauseSet_at0
    stz StageSequenceDelay
    lda #$01
    bra StagePauseSet_at1
StagePauseSet_at0:
    lda <zPaused
    ora #$03
StagePauseSet_at1:
    sta <zPaused
    rts

; The tables the stage's flow reads, from the disc's overlay of stage 0 (the image the lines below read).
; @disc load stage 0
; @disc bytes SectionOrder 6B:9B90 8
; @disc bytes ForcedWalkPads 6B:833E 2
; @disc bytes StartFrameByCharacter 6B:8456 2
