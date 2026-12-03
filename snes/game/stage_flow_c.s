; asm/rondo/system/stage_flow_c.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export StageClearedByKind, StageClearedLeaveScene
.export StageEntranceStep, StageEntranceByKind, StageClearedWalkByStep, StageClearedWaitEmpty, StageClearedWalkToStop
.export StageClearedNextRoom, StageClearedFinishByStep, StageClearedScrollToEnd, StageClearedWaitObject22
.export StageClearedWalkOnScreen, StageNextSectionAfterWalk, StageClearedDoorByStep, StageClearedWalkOut, StageDeathByStep
.export StageDeathLeapStart, StageNextDeathStep, StageDeathFall
.import MapOverlayBanks5And6, RichterVecCE1D, StageLeaveByRoute, VecSoundCommand
.import StageRestartInPlace

; The HuC6280's two TAIs of zeros that clear the scroll state (ScrollXFrac for $30 bytes and ScrollColumnBlocks for $88) as
; runs of the port's bytes for the same original bytes (the state map has them in other places, not in one run); A, X, Y and
; the flags are kept, as the TAI keeps them.
.macro ZERO_RUN addr, len
.local loop
    ldx #len
loop:
    stz addr-1,x
    dex
    bne loop
.endmacro

.macro CLEAR_SCROLL_STATE
    php
    phx
    CLEAR_ORIG_3E00_48                      ; the original's $3E00-$3E2F
    CLEAR_ORIG_3E66_136                     ; and $3E66-$3EED, whatever the port's names (state.map) put there
    plx
    plp
.endmacro


.segment "CODE"
.a8
.i8

; @original StageClearedByKind 6B:8400
; WHAT IT DOES: A frame of the cleared stage: the frame counted, then the way out zClearKind names.
; HOW: INC zWaveCounter, a jump through the table at $8409.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedByKind:
.a8
.i8
    inc <zWaveCounter
    lda zClearKind
    asl a
    tax
    jmp (StageClearedKinds,x)

; The ways out by zClearKind, as the disc's table at $8409 holds them (gamedata.py checks its words).
StageClearedKinds:
    .addr NEAR_StageRestartInPlace, StageClearedWalkByStep, StageClearedFinishByStep, StageClearedDoorByStep, StageClearedLeaveScene

; @original StageClearedLeaveScene 6B:870A
; WHAT IT DOES: Fades the music, clears the objects; with zField8C's low bits zero changes section, else leaves by route (StageLeaveByRoute).
; HOW: Sound $FF, PlayerProgramClearObjects, a test of zField8C.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedLeaveScene:
.a8
.i8
    lda #$FF
    CALL VecSoundCommand
    CALL MapOverlayBanks5And6
    CALL RichterVecCE1D          ; the player program's vector at $A015 (PlayerProgramClearObjects)
    lda zField8C
    and #$7F
    beq @tail1
    JUMP StageLeaveByRoute
@tail1:
    stz zField8C
    JUMP StageNextSectionAfterWalk

; @original StageEntranceStep 6B:82E5
; WHAT IT DOES: A frame of the player's entrance: the music started (not in stage $10; $FE for stage $87, else $FF), the entrance run, and once play has begun the stage's objects set up.
; HOW: Sound commands, then StageEntranceByKind; in game sub-mode 1 the objects are cleared and SetUpStageObjects follows.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageEntranceStep:
.a8
.i8
    lda <zStage
    cmp #$10
    beq StageEntranceStep_at1
    cmp #$87
    beq StageEntranceStep_at0
    lda #$FF
    CALL VecSoundCommand
    bra StageEntranceStep_at1
StageEntranceStep_at0:
    lda #$FE
    CALL VecSoundCommand
StageEntranceStep_at1:
    jsr StageEntranceByKind
    lda <zGameSubMode
    cmp #$01
    beq StageEntranceStep_at2
    rts
StageEntranceStep_at2:
    CALL MapOverlayBanks5And6
    CALL RichterVecCE1D         ; the player program's vector at $A015 (PlayerProgramClearObjects)
    JUMP SetUpStageObjects

; @original StageEntranceByKind 6B:830E
; WHAT IT DOES: Goes to the entrance zField87 names.
; HOW: A jump through the table at $8315.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageEntranceByKind:
.a8
.i8
    lda <zField87
    asl a
    tax
    jmp (StageEntranceKinds,x)

; @original StageClearedWalkByStep 6B:8458
; WHAT IT DOES: The walk-out way: the scroll and stage frame run, then the step zField85 names.
; HOW: Two calls, a jump through the table at $8465.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedWalkByStep:
.a8
.i8
    CALL StageScrollStep
    CALL StepStageFrame
    lda <zField85
    asl a
    tax
    jmp (StageClearedWalkSteps,x)

; @original StageClearedWaitEmpty 6B:846F
; WHAT IT DOES: Runs the player and objects until no slot from $50 down to 1 holds a kind below $80, then clears the attack marks and goes to the next step.
; HOW: A walk of OBJ_KIND; a slot in use ends the frame at the RTS (the original's is StageClearedWaitScroll's).
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedWaitEmpty:
.a8
.i8
    CALL StageShowStartFrame
    CALL StagePlayerObjects
    CALL StageCameraStep
    CALL StepScrollAndRunObjects
    ldx #$50
StageClearedWaitEmpty_at0:
    lda OBJ_KIND,x
    bmi StageClearedWaitEmpty_at1
    bne StageClearedWaitEmpty_out
StageClearedWaitEmpty_at1:
    dex
    bne StageClearedWaitEmpty_at0
    stz HitAttackFlags
    inc <zField85
StageClearedWaitEmpty_out:
    rts

; @original StageClearedWalkToStop 6B:84D1
; WHAT IT DOES: Walks the player back to the route's mark; there, clears the walk, sets zField8A to 2, starts Maria and goes on (StageShowAndStep).
; HOW: The route's step taken from the player's X, compared with WalkStopXByRoute.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedWalkToStop:
.a8
.i8
    CALL StepScrollAndRunObjects
    lda #$E0
    sta OBJ_PIECE_PLACE
    lda <zField8C
    dec a
    and #$01
    tay
    lda WalkStopXByRoute+4,y
    sta OBJ_SWOOP_SPEED_LO
    CALL StagePlayerFrame
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X
    sec
    sbc WalkPlayerStepByRoute,y
    sta OBJ_X
    cmp WalkStopXByRoute+2,y
    beq StageClearedWalkToStop_at0
    rts
StageClearedWalkToStop_at0:
    lda #$80                    ; RMB7 of zField8C (A and the flags are set again below)
    trb <zField8C
    stz OBJ_PIECE_PLACE
    stz OBJ_SWOOP_SPEED_LO
    lda #$02
    sta <zField8A

; @original StageClearedNextRoom 6B:8513
; WHAT IT DOES: Scrolls the next room in with the player carried along; at the screen's edge changes section and music, loads the section's lists, runs and entry, sets up the scroll again where the section needs it, and returns to play.
; HOW: ScrollStepX is stored as one word (16-bit; no flag read after it). The route's scroll step each frame; on arrival StageSectionNext, the stage's loads, and game sub-mode 1.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedNextRoom:
.a8
.i8
    lda <zField8C
    dec a
    and #$01
    tay
    lda WalkScrollStepByRoute,y
    xba                         ; B = the step, A = 0: the word's two halves stored together
    lda #$00
    rep #$20
    .a16
    sta ScrollStepX
    sep #$20
    .a8
    lda OBJ_X
    clc
    adc WalkPlayerStepByRoute,y
    sta OBJ_X
    CALL StageCameraStep
    CALL StepScrollAndRunObjects
    lda ScrollX
    beq StageClearedNextRoom_at0
    rts
StageClearedNextRoom_at0:
    lda <zField8C
    cmp #$07
    bcs StageClearedNextRoom_at1
    CALL StageSectionNext
    sta <zField86
    bra StageClearedNextRoom_at4
StageClearedNextRoom_at1:
    inc <zField83
    lda <zStage
    cmp #$83
    beq StageClearedNextRoom_at4
    cmp #$89
    beq StageClearedNextRoom_at4
    cmp #$0C
    beq StageClearedNextRoom_at2
    cmp #$8C
    beq StageClearedNextRoom_at3
    cmp #$8E
    beq StageClearedNextRoom_at4
    lda #$10                    ; SMB4 of zField8E (A is loaded next)
    tsb <zField8E
    lda #$FE
    CALL VecSoundCommand
    bra StageClearedNextRoom_at4
StageClearedNextRoom_at2:
    lda <zField92
    cmp #$04
    beq StageClearedNextRoom_at3
    lda #$1C
    clc
    adc <zCharacter
    CALL VecAdpcmLoad
StageClearedNextRoom_at3:
    lda #$5B
    sta <zFadeSound
    CALL VecSoundCommand
StageClearedNextRoom_at4:
    lda #$02                    ; SMB1 of zField8E (A is loaded next)
    tsb <zField8E
    lda <zField8C
    cmp #$07
    bcs StageClearedNextRoom_at5
    CALL StartStageLists
StageClearedNextRoom_at5:
    CALL ExpandStageVramRuns
    CLEAR_SCROLL_STATE
    lda <zField8E
    pha
    CALL LoadStageEntry
    pla
    sta <zField8E
    lda <zRasterEffect
    cmp #$0E
    beq StageClearedNextRoom_at6
    cmp #$0F
    bne StageClearedNextRoom_at7
StageClearedNextRoom_at6:
    CALL SetUpStageScrollTwice
    bra StageClearedNextRoom_at9
StageClearedNextRoom_at7:
    lda CameraMode
    cmp #$0D
    beq StageClearedNextRoom_at8
    cmp #$11
    bne StageClearedNextRoom_at9
StageClearedNextRoom_at8:
    CALL MapOverlayBank7
    CALL StageSetUpScrollFor        ; the JSR at $85BE: the stage's own $A000 code's set-up
    CALL LoadStageEntry
StageClearedNextRoom_at9:
    lda #$02                    ; RMB1 of zField8E (A is loaded next)
    trb <zField8E
    lda <zField8C
    cmp #$09
    bcs StageClearedNextRoom_at10
    cmp #$07
    bcs StageClearedNextRoom_at11
StageClearedNextRoom_at10:
    CALL SetUpStageObjects
StageClearedNextRoom_at11:
    stz <zField8C
    stz <zPaused
    lda #$01
    sta <zGameSubMode
    rts

; @original StageClearedFinishByStep 6B:85DB
; WHAT IT DOES: The third way out: the stage frame and fade timer run, then the step zField85 names.
; HOW: A jump through the table at $85E8.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedFinishByStep:
.a8
.i8
    CALL StepStageFrame
    CALL StageFadeTimer
    lda <zField85
    asl a
    tax
    jmp (StageClearedFinishSteps,x)

; @original StageClearedScrollToEnd 6B:85EE
; WHAT IT DOES: Scrolls on a pixel a frame with the player walking against it until screen 7; there stops the scroll, plays sound $8C and goes to the next step.
; HOW: ScrollStepX stored as one word $0100 (16-bit; A and flags are not read after it); the player's X counted down.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedScrollToEnd:
.a8
.i8
    CALL StageShowStartFrame
    CALL StagePlayerObjects
    rep #$20
    .a16
    lda #$0100
    sta ScrollStepX
    sep #$20
    .a8
    dec OBJ_X
    CALL StageCameraStep
    CALL StepScrollAndRunObjects
    lda ScrollX+1
    cmp #$07
    beq StageClearedScrollToEnd_at0
    rts
StageClearedScrollToEnd_at0:
    CALL StageScrollSpeedsOff
    stz ScrollStepX+1
    stz ScrollStepX+4           ; the original's ScrollStepXLo+2: the low byte of the third word
    lda #$8C
    CALL VecSoundCommand
    inc <zField85
    rts

; @original StageClearedWaitObject22 6B:861E
; WHAT IT DOES: Runs the player and objects until object $22 reaches state 4 with its OBJ_FALL_LO at zero, then starts the walk on screen.
; HOW: Two tests of slot $22.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedWaitObject22:
.a8
.i8
    CALL StagePlayerObjects
    CALL StepScrollAndRunObjects
    lda OBJ_STATE+34
    cmp #$04
    bne StageClearedWaitObject22_at0
    lda OBJ_FALL_LO+34
    bne StageClearedWaitObject22_at0
    lda #$20
    sta OBJ_SWOOP_SPEED_LO
    inc <zField85
StageClearedWaitObject22_at0:
    rts

; @original StageClearedWalkOnScreen 6B:8638
; WHAT IT DOES: Walks the player on to X $F0, then changes section ($8654).
; HOW: The player's frame with the walk's mark set.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedWalkOnScreen:
.a8
.i8
    lda #$B8
    sta OBJ_PIECE_PLACE
    CALL StagePlayerFrame
    CALL VecPlayerAndCameraFrame
    CALL RichterVecC3A7         ; the player program's vector at $A009 (PlayerProgramObjects)
    CALL StageCameraStep
    CALL StepScrollAndRunObjects
    lda OBJ_X
    cmp #$F0
    beq StageNextSectionAfterWalk
    rts

; @original StageNextSectionAfterWalk 6B:8654
; WHAT IT DOES: After a walk: a 2 frame display delay, the walk cleared, the next section, back to play.
; HOW: Stores and StageSectionNext.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageNextSectionAfterWalk:
.a8
.i8
    lda #$02
    sta <zDisplayDelay
    stz OBJ_PIECE_PLACE
    stz HitAttackFlags
    stz OBJ_SWOOP_SPEED_LO
    CALL StageSectionNext
    stz <zClearKind
    stz OBJ_FRAME
    rts

; @original StageClearedDoorByStep 6B:8675
; WHAT IT DOES: The boss door way: the scroll and stage frame run, then the step zField85 names.
; HOW: A jump through the table at $8682.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedDoorByStep:
.a8
.i8
    CALL StageScrollStep
    CALL StepStageFrame
    lda <zField85
    asl a
    tax
    jmp (StageClearedDoorSteps,x)

; @original StageClearedWalkOut 6B:869D
; WHAT IT DOES: Walks the player out of the stage to the route's mark; there ends the stage: from zField8C $0F up chooses the next section and entrance and goes to the death step's reload ($823D); at $0B or $0C starts a list channel and changes section; else ends the mode.
; HOW: Byte-at-a-time on purpose: the original adds the step to X's low byte and, only if that low byte became zero, adds the whole step again to the high byte (no carry is used), so it is not a 16-bit add.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageClearedWalkOut:
.a8
.i8
    CALL StepScrollAndRunObjects
    lda <zField8C
    dec a
    and #$01
    tay
    lda WalkStopXByRoute+4,y
    sta OBJ_SWOOP_SPEED_LO
    sta OBJ_PIECE_PLACE
    CALL StagePlayerFrame
    lda <zField8C
    dec a
    and #$01
    tay
    lda WalkScrollStepByRoute,y
    clc
    adc OBJ_X
    sta OBJ_X
    bne StageClearedWalkOut_at0
    lda WalkScrollStepByRoute,y
    clc
    adc OBJ_X+1
    sta OBJ_X+1
StageClearedWalkOut_at0:
    lda <zField8C
    dec a
    and #$01
    tay
    lda OBJ_X
    cmp WalkStopXByRoute+6,y
    bne StageClearedWalkOut_at1
    lda <zField8C
    cmp #$0F
    bcs StageClearedWalkOut_at2
    cmp #$0B
    beq StageClearedWalkOut_at3
    cmp #$0C
    beq StageClearedWalkOut_at3
    inc <zModeDone
StageClearedWalkOut_at1:
    rts
StageClearedWalkOut_at2:
    dec a
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zField83
    lda <zField8C
    dec a
    and #$01
    ora #$02
    sta <zField87
    JUMP StageSubStepDeath
StageClearedWalkOut_at3:
    lda #$66
    ldx #$05
    CALL VecStartListChannelKind2
    jmp StageNextSectionAfterWalk

; @original StageDeathByStep 6B:87A1
; WHAT IT DOES: A frame of the death: but for step 3 the camera and objects run slowed (TimeSlowMode 3) with their hit tests; then the step zField80 names.
; HOW: A jump through the table at $87C7.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageDeathByStep:
.a8
.i8
    inc <zWaveCounter
    CALL StepStageFrame
    lda <zField80
    cmp #$03
    beq StageDeathByStep_at0
    lda #$03
    sta TimeSlowMode
    CALL StageCameraStep
    CALL StepScrollAndRunObjects
    CALL HitTestAllObjects
    stz TimeSlowMode
StageDeathByStep_at0:
    CALL MapOverlayBanks5And6
    lda <zField80
    asl a
    tax
    jmp (StageDeathSteps,x)

; @original StageDeathLeapStart 6B:87D5
; WHAT IT DOES: The player's death leap and its sound (the player program's vectors), then the next step ($87DB).
; HOW: Two calls into the player program (bank base+5).
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageDeathLeapStart:
.a8
.i8
    CALL RichterVecC023         ; the player program's vector at $A00C (PlayerProgramDeathLeap)
    CALL RichterVecAnimationSound ; the vector at $A012 (PlayerProgramAnimationSound)

; @original StageNextDeathStep 6B:87DB
; WHAT IT DOES: Goes to the death's next step.
; HOW: INC zField80.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageNextDeathStep:
.a8
.i8
    inc <zField80
    rts

; @original StageDeathFall 6B:87DE
; WHAT IT DOES: Runs the player's death objects (the player program's vector), with the animation's sound when the frame changes; with zField89 set, the next step.
; HOW: The frame kept across the run and compared.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
StageDeathFall:
.a8
.i8
    lda OBJ_FRAME
    pha
    CALL RichterVecC076         ; the player program's vector at $A00F (PlayerProgramDeathObjects)
    pla
    cmp OBJ_FRAME
    beq StageDeathFall_at0
    CALL RichterVecAnimationSound
StageDeathFall_at0:
    lda <zField89
    bne StageNextDeathStep
    rts

; The tables the cleared stage's ways read, from the disc's overlay of stage 0 (the image the lines below read); the words are
; the addresses of routines (in this file, or another's: its near stub).
; @disc load stage 0
; @disc code StageEntranceKinds 6B:8315 4
; @disc code StageClearedWalkSteps 6B:8465 5
; @disc code StageClearedFinishSteps 6B:85E8 3
; @disc code StageClearedDoorSteps 6B:8682 5
; @disc code StageDeathSteps 6B:87C7 7
; @disc bytes WalkScrollStepByRoute 6B:843C 12 at=WalkPlayerStepByRoute:2,WalkStopXByRoute:4
