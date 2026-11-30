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
