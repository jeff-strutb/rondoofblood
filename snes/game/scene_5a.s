; The scene overlay of scenes $5A and $5B (disc scene 91, 6B:8000 at sector 2703): asm/rondo/menu/scene_5a.s converted for the SA-1: the begin, the
; script step and its commands, and the scene's own objects (the frame lists cycle, the screen shake, the slides, the swing, the
; spawn cycle, the layer scroll, the sparkles). Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
;
; The script (Scene5AScript) and the tables are this file's data from the disc (`@disc` lines at the end); zScriptPtr is a pointer
; into this file's bank, read here with the data bank this file's. An object's position words are reached by constant offsets
; (slot * 2, the low byte first) or by the slot doubled. The overlay's code the listing has no header for is written here with
; `@entry` lines (the step, the wait for RUN, the frame tick, the clear and place of objects, the objects' loop and its dispatch by
; kind, the command that ends the script, kind 11's handler). The disc reads and the bank map are hardware (hw/scene_5a.txt).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export Scene5ABegin, Scene5AFrame, Scene5AScriptAdvance, Scene5AScriptStep, Scene5ACommandSubModeTwo, Scene5ACommandSetScroll
.export Scene5ACommandStartListAndClear, Scene5ACommandStartList, Scene5ACommandStartScript1, Scene5ACommandStartScript2
.export Scene5ACommandStartScript3, Scene5ACommandPlayAdpcm, Scene5ACommandCdPlay, Scene5ACommandPlaceKind, Scene5ACommandPlaceNext
.export Scene5ACommandPlaceFrame, Scene5ACommandPlaceTimed, Scene5ACommandPlaceTitleObjectA, Scene5ACommandPlaceTitleObjectB
.export Scene5ACommandLoadBanks, Scene5ACycleLists, Scene5AShake, Scene5ASlideThenList, Scene5APlayListOnce, Scene5ASlide
.export Scene5AFrameList, Scene5ASwing, Scene5ASpawnCycle, Scene5AScrollLayers, Scene5ASparkles, Scene5ASpawnSparkle
.export Scene5AStep, Scene5AWaitForRun, Scene5AWaitTick, Scene5AClearObjects, Scene5APlaceObject, Scene5AObjectsStep
.export Scene5ADispatchKind, Scene5ACommandEnd, Scene5AShowObjects

.segment "CODE"
.a8
.i8

; @original Scene5ABegin 6B:8014
; WHAT IT DOES: Sub-mode 0: starts the scene: the game state wiped, the script from $8D9C, its frame counter $FFFF, the sub-mode on.
; HOW: ResetGameState, then Scene5CBegin's stores with this script: the script pointer and the frame counter ($FFFF) as one word each.
; WAITS: yes, through ResetGameState (the vertical blank).
; Entry: X the doubled sub-mode, Y kept. Exit: A $FF, X 0, Y $FF, N and Z from the new sub-mode; C kept.
Scene5ABegin:
.a8
.i8
    CALL VecResetGameState
    rep #$20
.a16
    lda #.loword(Scene5AScript)
    sta <zScriptPtr
    lda #$FFFF
    sta <zWaitTimer3
    sep #$20
.a8
    inc <zGameSubMode
    rts

; @original Scene5AFrame 6B:8028
; WHAT IT DOES: Sub-mode 1: one frame of the scene: the frame counted, the script's command run if due, every object run.
; HOW: The copy of EndingFrameTick at $803C, the script step, the objects' loop.
; WAITS: no.
; Entry: nothing. Exit: as the objects' loop, Y and V the step's where the loop leaves them.
Scene5AFrame:
.a8
.i8
    jsr Scene5AWaitTick
    jsr Scene5AScriptStep
    jsr Scene5AObjectsStep
Scene5AFrameEnd:
    rts

; @original Scene5AScriptAdvance 6B:8054
; WHAT IT DOES: Steps the script past its command and runs on into the script step.
; HOW: The command's length from this overlay's table at $8043 added to the pointer as one 16-bit add (the length zero-extended); the
; add's Z (and A) are not the original's, V is the 16-bit add's: the script step that follows loads and compares afresh and nothing reads them.
; WAITS: no.
; Entry: nothing. Exit: as the script step, X the command stepped past when it left X alone, V from the add when it set none.
Scene5AScriptAdvance:
.a8
.i8
    lda (<zScriptPtr)
    tax
    lda Scene5ALengths,x
    rep #$20
.a16
    and #$00FF
    clc
    adc <zScriptPtr
    sta <zScriptPtr
    sep #$20
.a8

; @original Scene5AScriptStep 6B:8063
; WHAT IT DOES: Runs the script's command when its two time bytes equal the frame counter.
; HOW: The two time bytes read as one word and compared with the frame counter word (the same branch; Y stays 1 where the original's
; was 2 on a mismatch of the high byte, and A is the low byte: nothing reads them, the objects' loop loads both fresh); the command doubled indexes this overlay's table at $8080, entered with X the index and Y 3.
; WAITS: no.
; Entry: nothing. Exit: a time byte differs: that byte, N, Z and C from comparing it, Y 1 or 2, X kept; else as the command.
Scene5AScriptStep:
.a8
.i8
    ldy #$01
    rep #$20
.a16
    lda (<zScriptPtr),y
    cmp <zWaitTimer3
    sep #$20
.a8
    bne Scene5AFrameEnd
    lda (<zScriptPtr)
    asl a
    tax
    ldy #$03
    jmp (Scene5ACommands,x)

; @entry Scene5ACommandEnd 6B:807B
; WHAT IT DOES: A script command (2): the sub-mode set to 2 (wait for RUN); the script is not stepped.
; HOW: The original's listing has no header here (As Scene58CommandEnd): a store and a return.
; Entry: from the script step. Exit: A 2; X, Y and C kept.
Scene5ACommandEnd:
.a8
.i8
    lda #$02
    sta <zGameSubMode
    rts

; @original Scene5ACommandSubModeTwo 6B:80A2
; WHAT IT DOES: A script command: the sub-mode set to 2, and the script steps on.
; HOW: A store; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandSubModeTwo:
.a8
.i8
    lda #$02
    sta <zGameSubMode
    bra Scene5AScriptAdvance

; @original Scene5ACommandSetScroll 6B:80A8
; WHAT IT DOES: A script command: the screen's scroll X high from the operand's high four bits, Y high from its low four.
; HOW: PHA, four LSR, PLA, AND; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandSetScroll:
.a8
.i8
    lda (<zScriptPtr),y
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta ScrollX+1
    pla
    and #$0F
    sta ScrollY+1
    bra Scene5AScriptAdvance

; @original Scene5ACommandStartListAndClear 6B:80BA
; WHAT IT DOES: A script command: list channel 0 started with the operand's list, the screen's state, every object and the scroll block ($EE bytes from ScrollXFrac) cleared.
; HOW: StartListChannel0Kind2, ClearScreenState, the copy of EndingClearObjects at $8162, a TAI of $EE zeros to ScrollXFrac; the advance.
; The original's block fill of $EE zeros from ScrollXFrac is SceneClearScrollBlock (scene_copies.s), the camera's scroll bytes
; where the port keeps them.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandStartListAndClear:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    CALL VecClearScreenState
    jsr Scene5AClearObjects
    CALL SceneClearScrollBlock
    bra Scene5AScriptAdvance

; @original Scene5ACommandStartList 6B:80CE
; WHAT IT DOES: A script command: list channel 0 started with the operand's list.
; HOW: StartListChannel0Kind2; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandStartList:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    jmp Scene5AScriptAdvance

; @original Scene5ACommandStartScript1 6B:80D6
; WHAT IT DOES: A script command: script slot 0 started with the operand, kind 1.
; HOW: StartScriptSlot0Kind1; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandStartScript1:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind1
    jmp Scene5AScriptAdvance

; @original Scene5ACommandStartScript2 6B:80DE
; WHAT IT DOES: A script command: script slot 0 started with the operand, kind 2.
; HOW: StartScriptSlot0Kind2; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandStartScript2:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind2
    jmp Scene5AScriptAdvance

; @original Scene5ACommandStartScript3 6B:80E6
; WHAT IT DOES: A script command: script slot 0 started with the operand, kind 3.
; HOW: StartScriptSlot0Kind3; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandStartScript3:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind3
    jmp Scene5AScriptAdvance

; @original Scene5ACommandPlayAdpcm 6B:80EE
; WHAT IT DOES: A script command: the ADPCM sound the operand names played from the disc.
; HOW: AdpcmPlayFromDisc; the advance.
; WAITS: yes, on the drive and the ADPCM.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandPlayAdpcm:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecAdpcmPlayFromDisc
    jmp Scene5AScriptAdvance

; @original Scene5ACommandCdPlay 6B:80F6
; WHAT IT DOES: A script command: the CD track the operand names played once.
; HOW: CdPlayOnce with X the doubled command; the advance.
; WAITS: yes, on the drive.
; Entry: from the script step: X the doubled command, Y 3. Exit: as the advance.
Scene5ACommandCdPlay:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecCdPlayOnce
    jmp Scene5AScriptAdvance

; @original Scene5ACommandPlaceKind 6B:80FE
; WHAT IT DOES: A script command: an object placed at the script's X and Y and given the kind that follows.
; HOW: The copy of EndingPlaceObject, then the kind; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandPlaceKind:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr Scene5APlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_KIND,x
    jmp Scene5AScriptAdvance

; @original Scene5ACommandPlaceNext 6B:810D
; WHAT IT DOES: A script command: an object placed, its start argument and sprite set from the script, kind 2.
; HOW: The copy of EndingPlaceObject, then the stores; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandPlaceNext:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr Scene5APlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    lda #$02
    sta OBJ_KIND,x
    jmp Scene5AScriptAdvance

; @original Scene5ACommandPlaceFrame 6B:8127
; WHAT IT DOES: A script command: an object placed, its frame and sprite set from the script; its kind is left 0.
; HOW: The copy of EndingPlaceObject, then the stores; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandPlaceFrame:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr Scene5APlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_FRAME,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    jmp Scene5AScriptAdvance

; @original Scene5ACommandPlaceTimed 6B:813C
; WHAT IT DOES: A script command: an object placed, its frame, sprite set, start argument and work_d from the script, kind 3.
; HOW: The copy of EndingPlaceObject, then the stores; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandPlaceTimed:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr Scene5APlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_FRAME,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_WORK_D,x
    lda #$03
    sta OBJ_KIND,x
    jmp Scene5AScriptAdvance

; @original Scene5ACommandPlaceTitleObjectA 6B:8188
; WHAT IT DOES: A script command: slot $2E cleared and started (kind 1) with the four operands as start argument and work_d to work_f, Y low $C8.
; HOW: ClearObject, INC of the kind, the stores; the advance.
; WAITS: no.
; The slot is $2E, so the Y word's low byte is OBJ_Y+$5C (the slot doubled).
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandPlaceTitleObjectA:
.a8
.i8
    ldx #$2E
    CALL VecClearObject
    inc OBJ_KIND,x
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_WORK_D,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_WORK_E,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_WORK_F,x
    lda #$C8
    sta OBJ_Y+$5C
    jmp Scene5AScriptAdvance

; @original Scene5ACommandPlaceTitleObjectB 6B:81AF
; WHAT IT DOES: A script command: slot $2F cleared and started (kind 1) with the four operands as start argument and work_d to work_f, Y low $D8.
; HOW: ClearObject, INC of the kind, the stores; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene5ACommandPlaceTitleObjectB:
.a8
.i8
    ldx #$2F
    CALL VecClearObject
    inc OBJ_KIND,x
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_WORK_D,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_WORK_E,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_WORK_F,x
    lda #$D8
    sta OBJ_Y+$5E
    jmp Scene5AScriptAdvance

; @original Scene5ACommandLoadBanks 6B:81D6
; WHAT IT DOES: As Scene5CCommandLoadBanks (25D3:1C0), at this overlay's place in the shared engine: reads four 16 KB blocks
; from the disc into the RAM banks $10 on from zRamBaseBank (two banks each) and steps the script on.
; HOW: The reads are hardware (Scene5ALoadBanksHw: the original's four rounds of mapping two banks, the BIOS read into $A000
; and the count in zTemp00, which ends 4); the advance is the original's.
; WAITS: as Scene5CCommandLoadBanks.
; Entry, exit: as Scene5CCommandLoadBanks.
Scene5ACommandLoadBanks:
.a8
.i8
    CALL Scene5ALoadBanksHw
    lda #$04
    sta <zTemp00
    jmp Scene5AScriptAdvance

; @original Scene5ACycleLists 6B:8558
; WHAT IT DOES: An object handler: starts list channel 0 on lists $0C to $0F in turn, one every $11 frames.
; HOW: SceneBCycleLists: work_e the list, work_d the count; StartListChannel0Kind2.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them; X the object, C from the list's compare after a start.
Scene5ACycleLists:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    inc OBJ_STATE,x
    lda #$0C
    sta OBJ_WORK_E,x
@at3:
    lda #$11
    sta OBJ_WORK_D,x
@at1:
    rts
@at0:
    dec OBJ_WORK_D,x
    bne @at1
    phx
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$10
    bne @at2
    lda #$0C
    sta OBJ_WORK_E,x
@at2:
    CALL VecStartListChannel0Kind2
    plx
    bra @at3

; @original Scene5AShake 6B:8586
; WHAT IT DOES: An object handler: shakes the screen, every eighth frame setting the scroll's X high and Y high from
; the tables at $85A1 and $85A5 by bits 3 and 4 of zFrameTick.
; HOW: SceneBShake.
; WAITS: no.
; Entry: X the object. Exit: A the last value, N and Z from it; Y the index and C clear after a store; X kept.
Scene5AShake:
.a8
.i8
    lda <zFrameTick
    and #$07
    bne @at0
    lda <zFrameTick
    and #$18
    lsr a
    lsr a
    lsr a
    tay
    lda Scene5AShakeX,y
    sta ScrollX+1
    lda Scene5AShakeY,y
    sta ScrollY+1
@at0:
    rts

; @original Scene5ASlideThenList 6B:85B3
; WHAT IT DOES: An object handler: Scene5ASlide, then the frame list work_e names.
; HOW: JSR Scene5ASlide; JMP Scene5AFrameList with A work_e.
; WAITS: no.
; Entry: X the object. Exit: as Scene5AFrameList, V as the slide left it.
Scene5ASlideThenList:
.a8
.i8
    jsr Scene5ASlide
    lda OBJ_WORK_E,x
    jmp Scene5AFrameList

; @original Scene5APlayListOnce 6B:85BC
; WHAT IT DOES: An object handler: plays the start argument's frame list once, then moves on a state unless the
; argument is negative.
; HOW: ScenePlayListOnce with this overlay's lists ($863D).
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene5APlayListOnce:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda OBJ_START_ARG,x
    jsr Scene5AFrameList
    bne @at0
    lda OBJ_START_ARG,x
    bmi @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original Scene5ASlide 6B:85D2
; WHAT IT DOES: An object handler: takes the speeds its start argument names from the tables at $8602, $860D,
; $8618 and $8623, then moves for work_d frames and moves on a state.
; HOW: SceneSlide.
; The velocity words are reached by the slot doubled in X (pushed first, pulled back); each is made of a low and a high byte from the
; disc's separate byte tables (XBA joins them) and stored as one word.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene5ASlide:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    ldy OBJ_START_ARG,x
    phx
    txa
    asl a
    tax
    lda Scene5ASpeedsXHi,y
    xba
    lda Scene5ASpeedsXLo,y      ; A the low byte, B the high byte: the word
    rep #$20
.a16
    sta OBJ_VX,x
    sep #$20
.a8
    lda Scene5ASpeedsYHi,y
    xba
    lda Scene5ASpeedsYLo,y
    rep #$20
.a16
    sta OBJ_VY,x
    sep #$20
.a8
    plx
@at2:
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    CALL VecApplyVelocity
    dec OBJ_WORK_D,x
    beq @at2
@at1:
    rts

; @original Scene5AFrameList 6B:862E
; WHAT IT DOES: Steps an object through the frame list this overlay's table at $863D names for A.
; HOW: ObjectFrameListAt.
; WAITS: no.
; Entry: A the list, X the object. Exit: as StepObjectFrames.
Scene5AFrameList:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda Scene5AFrameLists,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original Scene5ASwing 6B:82D4
; WHAT IT DOES: An object handler: swings object $10 along X with the X speeds -6, -$10, -8, +8 and -8 (turning below
; X low $40 in states 0, 2 and 4 and at $80 or more in 1 and 3), then sends it off left at -$60.
; HOW: SceneBSwing; ApplyVelocityX.
; Object $10's X speed word is at offset $20 (the slot doubled), stored as one word; its X's low byte alone is compared with a
; constant (a byte, as the original); the original sets X to $10 round the move.
; WAITS: no.
; Entry: X the object. Exit: as the last compare left them, V from the move; from state 5 on, A and C from the move.
Scene5ASwing:
.a8
.i8
    lda OBJ_STATE,x
    bne @at82F5
    phx
    ldx #$10
    rep #$20
.a16
    lda #$FFFA
    sta OBJ_VX+$20
    sep #$20
.a8
    CALL VecApplyVelocityX
    lda OBJ_X+$20
    plx
    cmp #$40
    bcs @at82F4
    inc OBJ_STATE,x
@at82F4:
    rts
@at82F5:
    dec a
    bne @at0
    phx
    ldx #$10
    rep #$20
.a16
    lda #$FFF0
    sta OBJ_VX+$20
    sep #$20
.a8
    CALL VecApplyVelocityX
    lda OBJ_X+$20
    plx
    cmp #$80
    bcc @at1
    inc OBJ_STATE,x
@at1:
    rts
@at0:
    dec a
    bne @at2
    phx
    ldx #$10
    rep #$20
.a16
    lda #$FFF8
    sta OBJ_VX+$20
    sep #$20
.a8
    CALL VecApplyVelocityX
    lda OBJ_X+$20
    plx
    cmp #$40
    bcs @at3
    inc OBJ_STATE,x
@at3:
    rts
@at2:
    dec a
    bne @at4
    phx
    ldx #$10
    rep #$20
.a16
    lda #$0008
    sta OBJ_VX+$20
    sep #$20
.a8
    CALL VecApplyVelocityX
    lda OBJ_X+$20
    plx
    cmp #$80
    bcc @at5
    inc OBJ_STATE,x
@at5:
    rts
@at4:
    dec a
    bne @at8371
    phx
    ldx #$10
    rep #$20
.a16
    lda #$FFF8
    sta OBJ_VX+$20
    sep #$20
.a8
    CALL VecApplyVelocityX
    lda OBJ_X+$20
    plx
    cmp #$40
    bcs @at6
    inc OBJ_STATE,x
@at6:
    rts
@at8371:
    phx
    ldx #$10
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VX+$20
    sep #$20
.a8
    CALL VecApplyVelocityX
    plx
    rts

; @original Scene5ASpawnCycle 6B:8391
; WHAT IT DOES: An object handler: as Scene58SpawnCycleA with the slots at $83EE and the steps at $83F4.
; HOW: SceneBSpawnCycle.
; The spawned slot's Y word ($0170) is reached by that slot doubled in X (the object's X is pushed first and pulled back) and stored as one word.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene5ASpawnCycle:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    inc OBJ_WORK_E,x
    inc OBJ_STATE,x
@at839C:
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at839C
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    cmp #$06
    bne @at83B0
    lda #$00
    sta OBJ_WORK_F,x
@at83B0:
    tay
    lda Scene5ASpawnSlots,y
    tay
    CALL VecClearObjectInY
    phx
    lda OBJ_WORK_D,x
    asl a
    tax
    lda Scene5ASpawnSteps+1,x
    sta OBJ_WORK_D,y
    plx
    phx
    lda OBJ_WORK_F,x
    sta OBJ_START_ARG,y
    lda #$01
    sta OBJ_KIND,y
    tya
    asl a
    tax
    rep #$20
.a16
    lda #$0170
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    asl a
    tay
    lda Scene5ASpawnSteps,y
    beq @at83EB
    sta OBJ_WORK_E,x
    rts
@at83EB:
    JUMP VecClearObject

; @original Scene5AScrollLayers 6B:848F
; WHAT IT DOES: An object handler: sets zRasterEffect to $1F, then every frame scrolls layer 1 by its 24-bit speed (the tables at $84C1, $84C5 and $84C9 by layer).
; HOW: SceneBScrollLayers: three ADC to ScrollXFrac, ScrollXLo and ScrollXHi.
; The layer's word of ScrollX is reached by the layer doubled in Y (pushed first, pulled back); the speed tables' first entry is layer 1's.
; The two upper bytes of the 24-bit add are one 16-bit add (the carry of the fraction's add goes in; C and V are the word add's, as the
; original's last add's).
; WAITS: no.
; Entry: X the object. Exit: state 0: A $1F, N and Z from the state. Then: A the high byte, N and Z from X, C set, V from the last add; Y kept.
Scene5AScrollLayers:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$1F
    sta <zRasterEffect
    inc OBJ_STATE,x
    rts
@at0:
    phx
    phy
    ldx #$01
@at849F:
    txa
    asl a
    tay
    lda Scene5AScrollSpeedsLo-1,x
    clc
    adc ScrollXFrac,x
    sta ScrollXFrac,x
    lda Scene5AScrollSpeedsHi-1,x
    xba
    lda Scene5AScrollSpeedsMid-1,x      ; A the middle byte, B the high byte; C still the fraction's carry
    rep #$20
.a16
    adc ScrollX,y
    sta ScrollX,y
    sep #$20
.a8
    xba                                 ; A the sum's high byte, as the original leaves it
    inx
    cpx #$02
    bne @at849F
    ply
    plx
    rts

; @original Scene5ASparkles 6B:84CE
; WHAT IT DOES: An object handler: every eight frames starts a sparkle (Scene5ASpawnSparkle); when the slot it picks is taken it tries again the next frame.
; HOW: work_d the count; the spawn's carry.
; WAITS: no.
; Entry: X the object. Exit: as the last test left them; after a try, C, V and Y the spawn's.
Scene5ASparkles:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    inc OBJ_STATE,x
@at2:
    lda #$08
    sta OBJ_WORK_D,x
    rts
@at0:
    dec OBJ_WORK_D,x
    bne @at1
    jsr Scene5ASpawnSparkle
    bcs @at2
    inc OBJ_WORK_D,x
@at1:
    rts

; @original Scene5ASpawnSparkle 6B:84EA
; WHAT IT DOES: Starts a sparkle in one of sixteen slots picked at random (the table at $852A) when it is free: X low at random, Y $FF00 plus 0 to $7F at random, frame $34 to $42 at random, sprite set 3, kind 8.
; HOW: NextRandom four times; the stores.
; The sparkle's position words are reached by its slot doubled in X (the object's X is pushed first and pulled back); Y is one word,
; $FF00 or'ed with the random number's low seven bits; X's low byte alone is a random byte (as the original).
; WAITS: no.
; Entry: X the object (kept). Exit: started: A 8, C set, V from the frame's add; taken: A the slot's kind, C clear, V NextRandom's; Y the slot, N and Z from A.
Scene5ASpawnSparkle:
.a8
.i8
    CALL VecNextRandom
    and #$0F
    tay
    lda Scene5ASparkleSlots,y
    tay
    lda OBJ_KIND,y
    bne @at8528
    phx
    tya
    asl a
    tax
    CALL VecNextRandom
    sta OBJ_X,x
    CALL VecNextRandom
    rep #$20
.a16
    and #$007F
    ora #$FF00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    CALL VecNextRandom
    and #$0F
    cmp #$00
    bne @at0
    inc a
@at0:
    clc
    adc #$33
    sta OBJ_FRAME,y
    lda #$03
    sta OBJ_SPRITE_SET,y
    lda #$08
    sta OBJ_KIND,y
    sec
    rts
@at8528:
    clc
    rts

; @entry Scene5AStep 6B:8000
; WHAT IT DOES: One call of the scene: the handler of the sub-mode in the table at $800E (0 begins, 1 runs a frame, 2 waits for RUN).
; HOW: The original's listing has no header here (As Scene58Step): the RAM bank zRamBaseBank + $0A is mapped at $A000
; (Scene5AStepMapHw) and zGameSubMode doubled indexes the table.
; Entry: nothing. Exit: as the handler leaves them.
Scene5AStep:
.a8
.i8
    lda #$0A
    clc
    adc <zRamBaseBank
    CALL Scene5AStepMapHw
    lda <zGameSubMode
    asl a
    tax
    jmp (Scene5ASteps,x)

; @entry Scene5AWaitForRun 6B:8032
; WHAT IT DOES: Sub-mode 2, after the script ends: the mode is done when RUN is newly pressed.
; HOW: The original's listing has no header here (As Scene58WaitForRun): BiosJoyTrigger's RUN bit; INC of zModeDone.
; Entry: nothing. Exit: A the RUN bit, N and Z from it or from zModeDone; X, Y, C and V kept.
Scene5AWaitForRun:
.a8
.i8
    lda BiosJoyTrigger
    and #$08
    beq @done
    inc <zModeDone
@done:
    rts

; @entry Scene5AWaitTick 6B:803C
; WHAT IT DOES: Counts the script's frame counter (zWaitTimer3 and zWaitTimer4, a word) up by one (the bytes of EndingFrameTick).
; HOW: One 16-bit increment of the word.
; Entry: nothing. Exit: N and Z from the word (the script step that follows loads afresh; nothing reads them); A, X, Y and C kept.
Scene5AWaitTick:
.a8
.i8
    rep #$20
.a16
    inc <zWaitTimer3
    sep #$20
.a8
    rts

; @entry Scene5AClearObjects 6B:8162
; WHAT IT DOES: Empties every object slot (the bytes of EndingClearObjects, at this place).
; HOW: ClearObject for each of the $58 slots.
; Entry: nothing. Exit: X $58, Z and C set, N clear.
Scene5AClearObjects:
.a8
.i8
    ldx #$00
@at0:
    CALL VecClearObject
    inx
    cpx #$58
    bne @at0
    rts

; @entry Scene5APlaceObject 6B:816C
; WHAT IT DOES: Empties an object and gives it the place four script bytes name (the bytes of EndingPlaceObject, at this place).
; HOW: ClearObject; X and Y as words (two 16-bit loads through the pointer) from the bytes at Y plus 1 to 4. The position words are reached by the slot doubled
; (pushed first, with the flags the clear left, which are given back); N and Z are set from the last byte at the end.
; Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
Scene5APlaceObject:
.a8
.i8
    CALL VecClearObject
    php
    phx
    txa
    asl a
    tax
    iny
    rep #$20
.a16
    lda (<zScriptPtr),y
    sta OBJ_X,x
    iny
    iny
    lda (<zScriptPtr),y
    sta OBJ_Y,x
    sep #$20
.a8
    iny
    xba                         ; A the last byte (Y's high byte), as the original
    plx
    plp
    ora #$00
    rts

; @entry Scene5AObjectsStep 6B:820B
; WHAT IT DOES: Runs every object slot's handler by its kind (the bytes of Scene0CObjectsStep, at this place).
; HOW: For X from 0 to $57, a slot with a kind goes to Scene5ADispatchKind.
; Entry: nothing. Exit: X $58, Z and C set, N clear; A and Y as the last handler left them.
Scene5AObjectsStep:
.a8
.i8
    ldx #$00
@at1:
    lda OBJ_KIND,x
    beq @at0
    jsr Scene5ADispatchKind
@at0:
    inx
    cpx #$58
    bne @at1
    rts

; @entry Scene5ADispatchKind 6B:821A
; WHAT IT DOES: Goes to the handler of the kind in A (kind 1 is the first word of the table).
; HOW: The kind less one, doubled, indexes the table; the word through zTemp00 and zTemp01.
; Entry: A the kind, X the object. Exit: as the handler.
Scene5ADispatchKind:
.a8
.i8
    dec a
    asl a
    tay
    rep #$20
.a16
    lda Scene5AKinds,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @entry Scene5AShowObjects 6B:8383
; WHAT IT DOES: An object handler (kind 11): gives objects $0F, $11 and $13 the sprite attribute $10 and clears itself.
; HOW: Three stores and a jump to ClearObject.
; Entry: X the object. Exit: as ClearObject.
Scene5AShowObjects:
.a8
.i8
    lda #$10
    sta OBJ_SPRITE_ATTR+$13
    sta OBJ_SPRITE_ATTR+$11
    sta OBJ_SPRITE_ATTR+$0F
    JUMP VecClearObject

; @disc load scene 0x5B
; @disc code Scene5ASteps 6B:800E 3 pick=8014:Scene5ABegin,8028:Scene5AFrame,8032:Scene5AWaitForRun
; @disc bytes Scene5ALengths 6B:8043 17
; @disc code Scene5ACommands 6B:8080 17 pick=80BA:Scene5ACommandStartListAndClear,80D6:Scene5ACommandStartScript1,807B:Scene5ACommandEnd,80FE:Scene5ACommandPlaceKind,8127:Scene5ACommandPlaceFrame,80EE:Scene5ACommandPlayAdpcm,80DE:Scene5ACommandStartScript2,80E6:Scene5ACommandStartScript3,80F6:Scene5ACommandCdPlay,8188:Scene5ACommandPlaceTitleObjectA,81AF:Scene5ACommandPlaceTitleObjectB,80A2:Scene5ACommandSubModeTwo,80CE:Scene5ACommandStartList,810D:Scene5ACommandPlaceNext,813C:Scene5ACommandPlaceTimed,81D6:Scene5ACommandLoadBanks,80A8:Scene5ACommandSetScroll
; @disc code Scene5AKinds 6B:822A 15 pick=86BD:Scene5ATextObject,85BC:Scene5APlayListOnce,85D2:Scene5ASlide,85B3:Scene5ASlideThenList,8586:Scene5AShake,8558:Scene5ACycleLists,84CE:Scene5ASparkles,853A:Scene5ASparkleFall,848F:Scene5AScrollLayers,8391:Scene5ASpawnCycle,8383:Scene5AShowObjects,82D4:Scene5ASwing,82A4:Scene5ALoadPatterns,8287:Scene5AJitterScroll,8248:Scene5AQuakeScroll
; @disc bytes Scene5ASpawnSlots 6B:83EE 6
; @disc bytes Scene5ASpawnSteps 6B:83F4 155
; @disc bytes Scene5AScrollSpeedsLo 6B:84C2 3
; @disc bytes Scene5AScrollSpeedsMid 6B:84C6 3
; @disc bytes Scene5AScrollSpeedsHi 6B:84CA 3
; @disc bytes Scene5ASparkleSlots 6B:852A 16
; @disc bytes Scene5AShakeX 6B:85A1 4
; @disc bytes Scene5AShakeY 6B:85A5 4
; @disc bytes Scene5ASpeedsXLo 6B:8602 11
; @disc bytes Scene5ASpeedsXHi 6B:860D 11
; @disc bytes Scene5ASpeedsYLo 6B:8618 11
; @disc bytes Scene5ASpeedsYHi 6B:8623 11
; @disc ptrs Scene5AFrameLists 6B:863D 14
; @disc bytes Scene5AFrameListData 6B:8659 100
; @disc bytes Scene5AScript 6B:8D9C 819
