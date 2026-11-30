; stage.s -- set C (ANALYSIS-NATIVE.md: the stage frame, camera, scroll, layers, the stage's scripts), hand-ported to
; 65816 for the SA-1 from the decompilation (src/rondo/system/*.c first, asm/rondo/system/*.s for the bytes). Each
; routine is the original's step for step: the same game RAM written in the same order, the same exit registers where
; the callers read them; translated routines it calls by native.py's R_/E_ names, the game's code-address tables by
; NATIVE_TABLES (NW_ the words the game stores, NT_ their translated entries less one).

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_RunScriptSlotByKind

.export Native_StageStartBossMusic, Native_StageStartMusicBoss, Native_StageStartMusicKeep, Native_StageStartMusicByStage
.export Native_StageStartSound, Native_StageStartPlain, Native_StageStartDone, Native_StageSubStepFadeOut
.export Native_StageSubStepFadeOutLate, Native_StageFallRight, Native_StageFallLeft, Native_StagePauseSet
.export Native_ScrollYHeldByX, Native_ScrollYAtTop, Native_ScrollYSlideDown, Native_ScrollYAtBottom, Native_ScrollYSlideBy84, Native_ScrollYSlideBy4
.export Native_StageEntranceByKind, Native_StageClearedByKind, Native_StageClearedFinishByStep, Native_StageDeathLeapStart
.export Native_StageNextDeathStep, Native_StageDeathFall, Native_StageShowAndStep, Native_StageLeaveByRoute
.export Native_StageStockCheck, Native_StageStockTake, Native_StageStockWait, Native_StageWaitThenStepTwo
.import NJ_StageEntranceKinds, NJ_StageClearedKinds, NJ_StageClearedFinishSteps
.segment "GAME"
.a8
.i8

; RunScriptSlotByKind (0251:2CB, stage_script_slots.c): the step of script kind A (the table at $82DB by kind less
; one), X the slot. Exit at the jump: A the word's high byte, N and Z from it, Y the doubled index, C bit 7 of kind
; less one, X kept.
Native_RunScriptSlotByKind:
    dec a
    asl a
    tay
    phx
    tyx
    rep #$20
    .a16
    lda f:NW_ScriptKindSteps,x
    sta z:zTemp00
    lda f:NT_ScriptKindSteps,x
    plx
    pha
    sep #$20
    .a8
    lda z:zTemp01
    rts

; SMBn zp (the HuC6280's set-bit): A and every flag kept.
.macro SMBK mask, zp
    php
    pha
    lda #mask
    tsb z:zp
    pla
    plp
.endmacro

; ---- stage_flow.s (024D: the stage's start, music, fades, the fall-in, the pause; src/rondo/system/stage_flow.c)
Native_StageStartBossMusic:                 ; 024D:06A
    jsr Native_StageStartMusicBoss
    bra Native_StageStartDone
Native_StageStartMusicBoss:                 ; 024D:06E
    SMBK $08, zField8E
    jsr R_VecStopSound__6A6B7071
    lda #$5B
    bra Native_StageStartSound
Native_StageStartMusicKeep:                 ; 024D:077, on into StageStartMusicByStage
    SMBK $08, zField8E
Native_StageStartMusicByStage:              ; 024D:079, on into StageStartSound
    cmp #$80
    beq SSD_at0
    jsr R_VecStopSound__6A6B7071
    lda #$5A
Native_StageStartSound:                     ; 024D:082
    sta z:zFadeSound
    jmp R_VecSoundCommand__6A6Bxxxx
Native_StageStartPlain:                     ; 024D:087, on into StageStartDone
    lda z:zStage
    cmp #$10
    beq Native_StageStartBossMusic
    cmp #$0C
    bne Native_StageStartDone
    jsr Native_StageStartMusicKeep
Native_StageStartDone:                      ; 024D:093
    lda #$05
    sta z:zGameSubMode
    dec a:OBJ_PAD_FORCE_FRAMES
    lda #$01
    sta a:PlayerStartPose
SSD_at0:
    rts
Native_StageSubStepFadeOut:                 ; 024D:2A2
    lda #$04
    sta z:zGameSubMode
    stz z:zField80
    stz z:zField89
    jmp R_StageScrollSpeedsOff__6A6B6D6E
Native_StageSubStepFadeOutLate:             ; 024D:2AD
    lda #$04
    sta z:zGameSubMode
    lda #$05
    sta z:zField80
    stz z:zField89
    jmp R_StageScrollSpeedsOff__6A6B6D6E
Native_StageFallRight:                      ; 024D:361, on into StageFallPose (373)
    lda z:zFallStep
    dec a
    bne :+
    jmp R_StageFallRightLand__6A6Bxxxx
:   dec a
    bne :+
    jmp R_StageFallRightDone__6A6Bxxxx
:   lda #$40
    sta a:OBJ_VX_LO
    lda #$01
    sta a:OBJ_VX_HI
    jmp R_StageFallPose__6A6Bxxxx
Native_StageFallLeft:                       ; 024D:3B0, on into StageFallLeftLand (3D0)
    lda z:zFallStep
    dec a
    bne :+
    jmp R_StageFallLeftLand__6A6Bxxxx
:   dec a
    bne :+
    jmp R_StageFallLeftDone__6A6Bxxxx
:   lda a:OBJ_KIND+80
    cmp #$30
    bne SFL_at0
    jsr R_StageFallStepNext__6A6Bxxxx
    jmp R_StageFallStepNext__6A6Bxxxx
SFL_at0:
    lda #$C0
    sta a:OBJ_VX_LO
    lda #$FE
    sta a:OBJ_VX_HI
    jsr R_StageFallPose__6A6Bxxxx
    jmp R_StageFallLeftLand__6A6Bxxxx
Native_StagePauseSet:                       ; 024E:6D4: paused (bit 0), or bits 0 and 1 while the opening's toggle
    lda a:StageSequenceToggle               ; is set or already paused
    bne SPS_at0
    lda z:zPaused               ; BBS0 (A loaded again on both paths)
    and #$01
    bne SPS_at0
    stz a:StageSequenceDelay
    lda #$01
    bra SPS_at1
SPS_at0:
    lda z:zPaused
    ora #$03
SPS_at1:
    sta z:zPaused
    rts

; ---- stage_camera.s (0255:4C9-515): the vertical scroll's fixed places by the horizontal scroll.
Native_ScrollYHeldByX:                      ; 0255:4C9: from X $F8 on, slid down; else on into ScrollYAtTop
    lda a:ScrollXLo
    cmp #$F8
    bcs Native_ScrollYSlideDown
Native_ScrollYAtTop:                        ; 0255:4D0
    stz a:ScrollYLo
    stz a:ScrollYOffset
    stz a:ScrollYHi
    stz a:ScrollYHiScreen
    rts
Native_ScrollYSlideDown:                    ; 0255:4DD: A the X scroll: Y (A - $F8) / 2
    sec
    sbc #$F8
    lsr a
    sta a:ScrollYLo
    sta a:ScrollYOffset
    stz a:ScrollYHi
    stz a:ScrollYHiScreen
    rts
Native_ScrollYAtBottom:                     ; 0255:4EE: Y $100
    lda #$01
    sta a:ScrollYHi
    sta a:ScrollYHiScreen
    stz a:ScrollYLo
    stz a:ScrollYOffset
    rts
Native_ScrollYSlideBy84:                    ; 0255:4FD: Y X / 2 + $84, or the bottom from X $F8
    lda a:ScrollXLo
    cmp #$F8
    bcs Native_ScrollYAtBottom
    lsr a
    clc
    adc #$84
    sta a:ScrollYLo
    sta a:ScrollYOffset
    stz a:ScrollYHi
    stz a:ScrollYHiScreen
    rts
Native_ScrollYSlideBy4:                     ; 0255:515: Y X / 2 + 4
    lda a:ScrollXLo
    lsr a
    clc
    adc #$04
    sta a:ScrollYLo
    sta a:ScrollYOffset
    stz a:ScrollYHi
    stz a:ScrollYHiScreen
    rts

; ---- stage_flow_c.s (024D): the entrance, the way out, the death's steps.
Native_StageEntranceByKind:                 ; 024D:30E: the entrance zField87 names (StageEntranceKinds)
    lda z:zField87
    asl a
    tax
    jmp (NJ_StageEntranceKinds,x)
Native_StageClearedByKind:                  ; 024D:400: the way out zClearKind names (StageClearedKinds)
    inc z:zWaveCounter
    lda z:zClearKind
    asl a
    tax
    jmp (NJ_StageClearedKinds,x)
Native_StageClearedFinishByStep:            ; 024D:5DB: the stage's frame, the fade, then the step (StageClearedFinishSteps)
    jsr R_StepStageFrame__6A6Bxxxx
    jsr Native_StageFadeTimer
    lda z:zField85
    asl a
    tax
    jmp (NJ_StageClearedFinishSteps,x)
Native_StageDeathLeapStart:                 ; 024D:7D5: the player program's leap and its sound, then the next step
    jsr Native_RichterVecC023
    jsr Native_RichterVecAnimationSound
Native_StageNextDeathStep:                  ; 024D:7DB
    inc z:zField80
    rts
Native_StageDeathFall:                      ; 024D:7DE: the death's objects, the sound when the frame changes; the
    lda a:OBJ_FRAME                         ; next step once zField89 is set
    pha
    jsr Native_RichterVecC076
    pla
    cmp a:OBJ_FRAME
    beq :+
    jsr Native_RichterVecAnimationSound
:   lda z:zField89
    bne Native_StageNextDeathStep
    rts

; ---- stage_steps.s (024D-024E)
Native_StageShowAndStep:                    ; 024D:50A
    jsr Native_RichterVecStart
    jsr R_StageShowStartFrame__6A6B6D6E
    inc z:zField85
    rts
Native_StageLeaveByRoute:                   ; 024D:720: A the route
    sta z:zField8C
    inc z:zModeDone
    lda #$02
    sta z:zDisplayDelay
    stz a:OBJ_FRAME
    rts
Native_StageStockCheck:                     ; 024E:002: a life left: step 2; none: the wait
    lda z:zStock
    beq Native_StageStockWait
    lda #$02
    sta z:zField80
    rts
Native_StageStockTake:                      ; 024E:00B: A the stock, one less in decimal; on into StageStockWait
    sed
    sec
    sbc #$01
    cld
    sta z:zStock
Native_StageStockWait:                      ; 024E:012
    lda #$60
    sta z:zWaitTimer3
    inc z:zField80
    rts
Native_StageWaitThenStepTwo:                ; 024E:019
    dec z:zWaitTimer3
    beq :+
    rts
:   lda #$02
    sta z:zField80
    rts
