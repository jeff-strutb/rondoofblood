; The scene overlay of scenes $58 and $59 (disc scene 89, 6B:8000 at sector 267B): asm/rondo/menu/scene_58.s converted for the SA-1: the step,
; the begin, the script step and its commands, the objects' step by kind and the scene's own objects (the frame lists cycle, the
; shake, the slides, the spawn cycles, the swing, the pattern load, the layer scroll, the sparkles). The text object of this overlay
; is scene_text_c.s's. Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
;
; The two scripts (Scene58Script, and Scene58ScriptB which the progress branch goes on to) and the tables are this file's data from the
; disc (`@disc` lines at the end); zScriptPtr is a pointer into this file's bank, read here with the data bank this file's. An
; object's position words are reached by constant offsets (slot * 2, the low byte first) or by the slot doubled. The clearing and
; placing of objects are scene_copies.s's (Scene58ClearObjects, Scene58PlaceObject). Overlay code the listing has no header for is
; written here with `@entry` (Scene58WaitTick). The disc reads, the pattern load and the bank map are hardware (hw/scene_58.txt).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export Scene58Step, Scene58Begin, Scene58Frame, Scene58WaitForRun, Scene58ScriptAdvance, Scene58ScriptStep, Scene58CommandEnd
.export Scene58CommandSubModeTwo, Scene58CommandSetScroll, Scene58CommandStartListAndClear, Scene58CommandStartList
.export Scene58CommandStartScript1, Scene58CommandStartScript2, Scene58CommandStartScript3, Scene58CommandPlayAdpcm
.export Scene58CommandCdPlay, Scene58CommandPlaceKind, Scene58CommandPlaceNext, Scene58CommandPlaceFrame, Scene58CommandPlaceTimed
.export Scene58CommandPlaceWorked, Scene58CommandPlaceTitleObjectALow, Scene58CommandPlaceTitleObjectB
.export Scene58CommandBranchOnProgress, Scene58CommandLoadBanks, Scene58ObjectsStep, Scene58DispatchKind, Scene58CycleLists
.export Scene58Shake, Scene58SlideThenList, Scene58PlayListOnce, Scene58Slide, Scene58FrameList, Scene58SpawnCycleA
.export Scene58LoadPatterns, Scene58Swing, Scene58ShowObjectsAndClear, Scene58SpawnCycleB, Scene58ScrollLayers, Scene58Sparkles
.export Scene58SpawnSparkle, Scene58SparkleFall

.segment "CODE"
.a8
.i8

; @original Scene58Step 6B:8000
; WHAT IT DOES: One call of the scene: bank zRamBaseBank + $0A mapped at $A000, then the handler of the sub-mode in
; the table at $800E (0 begins, 1 runs a frame, 2 waits for RUN).
; HOW: ADC, and the map to MPR5 (Scene58StepMapHw, A the bank: the SNES needs nothing here); zGameSubMode doubled indexes the table and is jumped through, to the routine loaded
; there: the $5A overlay holds these bytes with its own handlers at the same places.
; WAITS: yes, through the begin handler.
; Entry: nothing. Exit: as the handler leaves them; it is entered with A and X the doubled sub-mode, N and Z from it,
; C from the doubling and V from the bank's add.
Scene58Step:
.a8
.i8
    lda #$0A
    clc
    adc <zRamBaseBank
    CALL Scene58StepMapHw
    lda <zGameSubMode
    asl a
    tax
    jmp (Scene58Steps,x)

; @original Scene58Begin 6B:8014
; WHAT IT DOES: Sub-mode 0: starts the scene: the game state wiped, the script from $8E8A, its frame counter $FFFF, the sub-mode on.
; HOW: ResetGameState, then Scene5CBegin's stores with this script.
; WAITS: yes, through ResetGameState (the vertical blank). The script pointer and the frame counter $FFFF are one 16-bit store each (A $FF and the new sub-mode's N Z as the original leaves them).
; Entry: X the doubled sub-mode, Y kept. Exit: A $FF, X 0, Y $FF, N and Z from the new sub-mode; C kept.
Scene58Begin:
.a8
.i8
    CALL VecResetGameState
    rep #$20
    .a16
    lda #.loword(Scene58Script)
    sta <zScriptPtr
    lda #$FFFF
    sta <zWaitTimer3
    sep #$20
    .a8
    inc <zGameSubMode
    rts

; @original Scene58Frame 6B:8028
; WHAT IT DOES: Sub-mode 1: one frame of the scene: the frame counted, the script's command run if due, every object run.
; HOW: The copy of EndingFrameTick at $803C, the script step, the objects' loop.
; WAITS: no.
; Entry: nothing. Exit: as the objects' loop, Y and V the step's where the loop leaves them.
Scene58Frame:
.a8
.i8
    jsr Scene58WaitTick
    jsr Scene58ScriptStep
    jsr Scene58ObjectsStep
Scene58FrameEnd:
    rts

; @entry Scene58WaitTick 6B:803C
; WHAT IT DOES: Counts the script's frame counter (zWaitTimer3 and zWaitTimer4, a word) up by one (the bytes of EndingFrameTick).
; HOW: The original's listing has no header here: two increments with the carry on by a test of zero. The frame counter is one 16-bit increment (N and Z are of the word; no caller reads them).
; Entry: nothing. Exit: N and Z from the byte last incremented; A, X, Y and C kept.
Scene58WaitTick:
.a8
.i8
    rep #$20
    .a16
    inc <zWaitTimer3
    sep #$20
    .a8
    rts

; @original Scene58WaitForRun 6B:8032
; WHAT IT DOES: Sub-mode 2, after the script ends: the mode is done when RUN is newly pressed.
; HOW: BiosJoyTrigger's RUN bit; INC of zModeDone.
; WAITS: no.
; Entry: nothing. Exit: A the RUN bit, N and Z from it or from zModeDone; X, Y, C and V kept.
Scene58WaitForRun:
.a8
.i8
    lda BiosJoyTrigger
    and #$08
    beq Scene58FrameEnd
    inc <zModeDone
    rts

; @original Scene58ScriptAdvance 6B:8056
; WHAT IT DOES: Steps the script past its command and runs on into the script step.
; HOW: The command's length from this overlay's table at $8043 added to the pointer.
; WAITS: no. The command's length is added to the script pointer as one 16-bit add (and #$00FF; V identical; the step after loads A).
; Entry: nothing. Exit: as the script step, X the command stepped past when it left X alone, V from the add when it set none.
Scene58ScriptAdvance:
.a8
.i8
    lda (<zScriptPtr)
    tax
    lda Scene58Lengths,x
    rep #$20
    .a16
    and #$00FF
    clc
    adc <zScriptPtr
    sta <zScriptPtr
    sep #$20
    .a8

; @original Scene58ScriptStep 6B:8065
; WHAT IT DOES: Runs the script's command when its two time bytes equal the frame counter.
; HOW: The times compared; the command doubled indexes this overlay's table at $8082, entered with X the index and Y 3.
; WAITS: no. The script's time word is compared with the frame counter as one 16-bit compare (equality; Y and the exit's A N Z C of the differing byte are read by no caller: Scene58Frame ignores them).
; Entry: nothing. Exit: a time byte differs: that byte, N, Z and C from comparing it, Y 1 or 2, X kept; else as the command.
Scene58ScriptStep:
.a8
.i8
    ldy #$01
    rep #$20
    .a16
    lda (<zScriptPtr),y
    cmp <zWaitTimer3
    sep #$20
    .a8
    bne Scene58FrameEnd
    lda (<zScriptPtr)
    asl a
    tax
    ldy #$03
    jmp (Scene58Commands,x)

; @original Scene58CommandEnd 6B:807D
; WHAT IT DOES: A script command: ends the script, the sub-mode set to 2 (wait for RUN); the script is not stepped.
; HOW: A store; RTS.
; WAITS: no.
; Entry: from the script step: X the doubled command, Y 3. Exit: A 2, N and Z from it; X, Y and C kept.
Scene58CommandEnd:
.a8
.i8
    lda #$02
    sta <zGameSubMode
    rts

; @original Scene58CommandSubModeTwo 6B:80A8
; WHAT IT DOES: A script command: the sub-mode set to 2, and the script steps on.
; HOW: A store; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandSubModeTwo:
.a8
.i8
    lda #$02
    sta <zGameSubMode
    bra Scene58ScriptAdvance

; @original Scene58CommandSetScroll 6B:80AE
; WHAT IT DOES: A script command: the screen's scroll X high from the operand's high four bits, Y high from its low four.
; HOW: PHA, four LSR, PLA, AND; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandSetScroll:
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
    bra Scene58ScriptAdvance

; @original Scene58CommandStartListAndClear 6B:80C0
; WHAT IT DOES: A script command: list channel 0 started with the operand's list, the screen's state, every object and the scroll block ($EE bytes from ScrollXFrac) cleared.
; HOW: StartListChannel0Kind2, ClearScreenState, the copy of EndingClearObjects at $818E, a TAI of $EE zeros to ScrollXFrac; the advance.
; The original's block fill of $EE zeros from ScrollXFrac is SceneClearScrollBlock (scene_copies.s), the camera's scroll bytes
; where the port keeps them.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandStartListAndClear:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    CALL VecClearScreenState
    CALL Scene58ClearObjects
    CALL SceneClearScrollBlock
    bra Scene58ScriptAdvance

; @original Scene58CommandStartList 6B:80D4
; WHAT IT DOES: A script command: list channel 0 started with the operand's list.
; HOW: StartListChannel0Kind2; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandStartList:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    jmp Scene58ScriptAdvance

; @original Scene58CommandStartScript1 6B:80DC
; WHAT IT DOES: A script command: script slot 0 started with the operand, kind 1.
; HOW: StartScriptSlot0Kind1; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandStartScript1:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind1
    jmp Scene58ScriptAdvance

; @original Scene58CommandStartScript2 6B:80E4
; WHAT IT DOES: A script command: script slot 0 started with the operand, kind 2.
; HOW: StartScriptSlot0Kind2; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandStartScript2:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind2
    jmp Scene58ScriptAdvance

; @original Scene58CommandStartScript3 6B:80EC
; WHAT IT DOES: A script command: script slot 0 started with the operand, kind 3.
; HOW: StartScriptSlot0Kind3; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandStartScript3:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind3
    jmp Scene58ScriptAdvance

; @original Scene58CommandPlayAdpcm 6B:80F4
; WHAT IT DOES: A script command: the ADPCM sound the operand names played from the disc.
; HOW: AdpcmPlayFromDisc; the advance.
; WAITS: yes, on the drive and the ADPCM.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandPlayAdpcm:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecAdpcmPlayFromDisc
    jmp Scene58ScriptAdvance

; @original Scene58CommandCdPlay 6B:80FC
; WHAT IT DOES: A script command: the CD track the operand names played once.
; HOW: CdPlayOnce with X the doubled command; the advance.
; WAITS: yes, on the drive.
; Entry: from the script step: X the doubled command, Y 3. Exit: as the advance.
Scene58CommandCdPlay:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecCdPlayOnce
    jmp Scene58ScriptAdvance

; @original Scene58CommandPlaceKind 6B:8104
; WHAT IT DOES: A script command: an object placed at the script's X and Y and given the kind that follows.
; HOW: The copy of EndingPlaceObject, then the kind; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandPlaceKind:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene58PlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_KIND,x
    jmp Scene58ScriptAdvance

; @original Scene58CommandPlaceNext 6B:8113
; WHAT IT DOES: A script command: an object placed, its start argument and sprite set from the script, kind 2.
; HOW: The copy of EndingPlaceObject, then the stores; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandPlaceNext:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene58PlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    lda #$02
    sta OBJ_KIND,x
    jmp Scene58ScriptAdvance

; @original Scene58CommandPlaceFrame 6B:812D
; WHAT IT DOES: A script command: an object placed, its frame and sprite set from the script; its kind is left 0.
; HOW: The copy of EndingPlaceObject, then the stores; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandPlaceFrame:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene58PlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_FRAME,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    jmp Scene58ScriptAdvance

; @original Scene58CommandPlaceTimed 6B:8142
; WHAT IT DOES: A script command: an object placed, its frame, sprite set, start argument and work_d from the script, kind 3.
; HOW: The copy of EndingPlaceObject, then the stores; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandPlaceTimed:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene58PlaceObject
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
    jmp Scene58ScriptAdvance

; @original Scene58CommandPlaceWorked 6B:8168
; WHAT IT DOES: A script command: an object placed, its work_e, sprite set, start argument and work_d from the script, kind 4.
; HOW: The copy of EndingPlaceObject, then the stores; the advance.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandPlaceWorked:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene58PlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_WORK_E,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_WORK_D,x
    lda #$04
    sta OBJ_KIND,x
    jmp Scene58ScriptAdvance

; @original Scene58CommandPlaceTitleObjectALow 6B:81B4
; WHAT IT DOES: A script command: slot $2E cleared and started (kind 1) with the four operands as start argument and work_d to work_f, Y low $40 and X high stepped down one.
; HOW: ClearObject, INC of the kind, the stores, DEC of X high; the advance.
; The slot is $2E, so its X high byte is OBJ_X+$5D and its Y low byte OBJ_Y+$5C (the slot doubled).
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandPlaceTitleObjectALow:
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
    lda #$40
    sta OBJ_Y+$5C
    dec OBJ_X+$5D
    jmp Scene58ScriptAdvance

; @original Scene58CommandPlaceTitleObjectB 6B:81DE
; WHAT IT DOES: A script command: slot $2F cleared and started (kind 1) with the four operands as start argument and work_d to work_f, Y low $D8.
; HOW: ClearObject, INC of the kind, the stores; the advance.
; The slot is $2F, so its Y low byte is OBJ_Y+$5E (the slot doubled).
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandPlaceTitleObjectB:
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
    jmp Scene58ScriptAdvance

; @original Scene58CommandBranchOnProgress 6B:8205
; WHAT IT DOES: A script command: when the low four bits of ProgressCharacter are all set, the script goes on at $9225 and zRasterStage is cleared.
; HOW: AND and CMP of $0F; the pointer set (to Scene58ScriptB, the second script of this file's data) and STZ; the advance either way
; (the original's branch lands on the advance of another routine).
; WAITS: no. The script pointer is one 16-bit store.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene58CommandBranchOnProgress:
.a8
.i8
    lda ProgressCharacter
    and #$0F
    cmp #$0F
    bne @advance
    rep #$20
    .a16
    lda #.loword(Scene58ScriptB)
    sta <zScriptPtr
    sep #$20
    .a8
    stz <zRasterStage
@advance:
    jmp Scene58ScriptAdvance

; @original Scene58CommandLoadBanks 6B:821B
; WHAT IT DOES: As Scene5CCommandLoadBanks (25D3:1C0), at this overlay's place in the shared engine: reads four 16 KB blocks
; from the disc into the RAM banks $10 on from zRamBaseBank (two banks each) and steps the script on.
; HOW: The reads are hardware (Scene58LoadBanksHw: the original's four rounds of mapping two banks, the BIOS read into $A000
; and the count in zTemp00, which ends 4); the advance is the original's.
; WAITS: as Scene5CCommandLoadBanks.
; Entry, exit: as Scene5CCommandLoadBanks.
Scene58CommandLoadBanks:
.a8
.i8
    CALL Scene58LoadBanksHw
    lda #$04
    sta <zTemp00
    jmp Scene58ScriptAdvance

; @original Scene58ObjectsStep 6B:8250
; WHAT IT DOES: Runs every object: each slot with a kind through this overlay's handler for it.
; HOW: X 0 to $57; the dispatch for each kind not 0.
; WAITS: no.
; Entry: nothing. Exit: A the last kind or handler's A, X $58, N and Z from the CPX, C set; Y and V as the last handler left them.
Scene58ObjectsStep:
.a8
.i8
    ldx #$00
@at1:
    lda OBJ_KIND,x
    beq @at0
    jsr Scene58DispatchKind
@at0:
    inx
    cpx #$58
    bne @at1
    rts

; @original Scene58DispatchKind 6B:825F
; WHAT IT DOES: Jumps to the handler of the object's kind, from this overlay's table at $826F.
; HOW: The kind less one, doubled, indexes the table; the word through zTemp00 and zTemp01.
; WAITS: no. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: A the kind (not 0), X the object. Exit: as the handler, entered with A the handler's high byte and Y the index.
Scene58DispatchKind:
.a8
.i8
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda Scene58Kinds,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original Scene58CycleLists 6B:863D
; WHAT IT DOES: An object handler: starts list channel 0 on lists $0C, $0D and $0E in turn, one every nine frames.
; HOW: SceneBCycleLists: work_e the list, work_d the count; StartListChannel0Kind2.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them; X the object, C from the list's compare after a start.
Scene58CycleLists:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    inc OBJ_STATE,x
    lda #$0C
    sta OBJ_WORK_E,x
@at3:
    lda #$09
    sta OBJ_WORK_D,x
@at1:
    rts
@at0:
    dec OBJ_WORK_D,x
    bne @at1
    phx
    inc OBJ_WORK_E,x
    lda OBJ_WORK_E,x
    cmp #$0F
    bne @at2
    lda #$0C
    sta OBJ_WORK_E,x
@at2:
    CALL VecStartListChannel0Kind2
    plx
    bra @at3

; @original Scene58Shake 6B:866B
; WHAT IT DOES: An object handler: shakes the screen, every eighth frame setting the scroll's X high and Y high from
; the tables at $8686 and $868A by bits 3 and 4 of zFrameTick.
; HOW: SceneBShake.
; WAITS: no.
; Entry: X the object. Exit: A the last value, N and Z from it; Y the index and C clear after a store; X kept.
Scene58Shake:
.a8
.i8
    lda <zFrameTick
    and #$07
    bne @atR
    lda <zFrameTick
    and #$18
    lsr a
    lsr a
    lsr a
    tay
    lda Scene58ShakeX,y
    sta ScrollX+1
    lda Scene58ShakeY,y
    sta ScrollY+1
@atR:
    rts

; @original Scene58SlideThenList 6B:8698
; WHAT IT DOES: An object handler: Scene58Slide, then the frame list work_e names.
; HOW: JSR Scene58Slide; JMP Scene58FrameList with A work_e.
; WAITS: no.
; Entry: X the object. Exit: as Scene58FrameList, V as the slide left it.
Scene58SlideThenList:
.a8
.i8
    jsr Scene58Slide
    lda OBJ_WORK_E,x
    jmp Scene58FrameList

; @original Scene58PlayListOnce 6B:86A1
; WHAT IT DOES: An object handler: plays the start argument's frame list once, then moves on a state unless the
; argument is negative.
; HOW: ScenePlayListOnce with this overlay's lists ($8722).
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene58PlayListOnce:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda OBJ_START_ARG,x
    jsr Scene58FrameList
    bne @at0
    lda OBJ_START_ARG,x
    bmi @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original Scene58Slide 6B:86B7
; WHAT IT DOES: An object handler: takes the speeds its start argument names from the tables at $86E7, $86F2,
; $86FD and $8708, then moves for work_d frames and moves on a state.
; HOW: SceneSlide.
; The velocity words are reached by the slot doubled in X (pushed first, pulled back).
; WAITS: no. OBJ_VX and OBJ_VY are 16-bit stores of the two table bytes built into a word (xba).
; Entry: X the object. Exit: as the last test or store left them.
Scene58Slide:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    ldy OBJ_START_ARG,x
    phx
    txa
    asl a
    tax
    lda Scene58SpeedsXHi,y
    xba
    lda Scene58SpeedsXLo,y
    rep #$20
    .a16
    sta OBJ_VX,x
    sep #$20
    .a8
    lda Scene58SpeedsYHi,y
    xba
    lda Scene58SpeedsYLo,y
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

; @original Scene58FrameList 6B:8713
; WHAT IT DOES: Steps an object through the frame list this overlay's table at $8722 names for A.
; HOW: ObjectFrameListAt.
; WAITS: no. The list pointer is one 16-bit copy from the table.
; Entry: A the list, X the object. Exit: as StepObjectFrames.
Scene58FrameList:
.a8
.i8
    asl a
    tay
    rep #$20
    .a16
    lda Scene58FrameLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original Scene58SpawnCycleA 6B:828B
; WHAT IT DOES: An object handler: spawns objects in a cycle of six slots (the table at $82E8), each as kind 1 at Y
; $170, their work_d and the waits between them from the step table at $82EE; at the table's end it clears itself.
; HOW: SceneBSpawnCycle: work_e the wait, work_f the slot, work_d the step; ClearObjectInY.
; The spawned slot's Y word is reached by that slot doubled in X (the object's X is pushed first and pulled back).
; WAITS: no. The new object's Y ($0170) is one 16-bit store.
; Entry: X the object. Exit: as the last test or store left them.
Scene58SpawnCycleA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    inc OBJ_WORK_E,x
    inc OBJ_STATE,x
@at8296:
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at8296
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    cmp #$06
    bne @at1
    lda #$00
    sta OBJ_WORK_F,x
@at1:
    tay
    lda Scene58SpawnSlotsA,y
    tay
    CALL VecClearObjectInY
    phx
    lda OBJ_WORK_D,x
    asl a
    tax
    lda Scene58SpawnStepsA+1,x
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
    lda Scene58SpawnStepsA,y
    beq @at82E5
    sta OBJ_WORK_E,x
    rts
@at82E5:
    JUMP VecClearObject

; @original Scene58LoadPatterns 6B:8389
; WHAT IT DOES: An object handler: copies five rows of $80 bytes from $B980, $B380, $B200, $B680 and $B180 (the bank
; Scene58Step maps at $A000) to VRAM from $7000, then clears itself.
; HOW: The copies are hardware (Scene58LoadPatternsHw: the original's SelectVramWriteAddress, the address $7000, SelectVramData and
; five block moves to the video chip's data port); the clearing is the jump to ClearObject.
; WAITS: no.
; Entry: X the object, Y the dispatch's index ($18: the handler of kind 13). Exit: as ClearObject.
Scene58LoadPatterns:
.a8
.i8
    lda #$00                    ; native: the five pattern rows as SNES cells, slots 0-4 of the scene's profile (snes/native/sprites.s SprTextRows)
    CALL SprTextRows
    JUMP VecClearObject

; @original Scene58Swing 6B:83B9
; WHAT IT DOES: An object handler: swings object $10 left, right, left, right and left (X speed -$10 and +$10, turning
; below X low $40 and at $80), then sends it off left at -$60.
; HOW: SceneBSwing; ApplyVelocityX.
; Object $10's words are at offsets $20 and $21 (the slot doubled); the original sets X to $10 round the move.
; WAITS: no. Object $10's X speed is one 16-bit store each time.
; Entry: X the object. Exit: as the last compare left them, V from the move; from state 5 on, A and C from the move.
Scene58Swing:
.a8
.i8
    lda OBJ_STATE,x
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
    cmp #$40
    bcs @at1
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
    lda #$0010
    sta OBJ_VX+$20
    sep #$20
    .a8
    CALL VecApplyVelocityX
    lda OBJ_X+$20
    plx
    cmp #$80
    bcc @at3
    inc OBJ_STATE,x
@at3:
    rts
@at2:
    dec a
    bne @at8418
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
    cmp #$40
    bcs @at4
    inc OBJ_STATE,x
@at4:
    rts
@at8418:
    dec a
    bne @at5
    phx
    ldx #$10
    rep #$20
    .a16
    lda #$0010
    sta OBJ_VX+$20
    sep #$20
    .a8
    CALL VecApplyVelocityX
    lda OBJ_X+$20
    plx
    cmp #$80
    bcc @at8436
    inc OBJ_STATE,x
@at8436:
    rts
@at5:
    dec a
    bne @at8456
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
    cmp #$40
    bcs @at8455
    inc OBJ_STATE,x
@at8455:
    rts
@at8456:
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

; @original Scene58ShowObjectsAndClear 6B:8468
; WHAT IT DOES: An object handler: gives objects $13, $11 and $0F sprite attribute $10, then clears itself.
; HOW: Three stores; ClearObject.
; WAITS: no.
; Entry: X the object. Exit: A $10, N and Z from it; X, Y and C kept.
Scene58ShowObjectsAndClear:
.a8
.i8
    lda #$10
    sta OBJ_SPRITE_ATTR+$13
    sta OBJ_SPRITE_ATTR+$11
    sta OBJ_SPRITE_ATTR+$0F
    JUMP VecClearObject

; @original Scene58SpawnCycleB 6B:8476
; WHAT IT DOES: An object handler: as Scene58SpawnCycleA with the slots at $84D3 and the steps at $84D9.
; HOW: SceneBSpawnCycle.
; The spawned slot's Y word is reached by that slot doubled in X (the object's X is pushed first and pulled back).
; WAITS: no. The new object's Y ($0170) is one 16-bit store.
; Entry: X the object. Exit: as the last test or store left them.
Scene58SpawnCycleB:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    inc OBJ_WORK_E,x
    inc OBJ_STATE,x
@at1:
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at1
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    cmp #$06
    bne @at2
    lda #$00
    sta OBJ_WORK_F,x
@at2:
    tay
    lda Scene58SpawnSlotsB,y
    tay
    CALL VecClearObjectInY
    phx
    lda OBJ_WORK_D,x
    asl a
    tax
    lda Scene58SpawnStepsB+1,x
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
    lda Scene58SpawnStepsB,y
    beq @at3
    sta OBJ_WORK_E,x
    rts
@at3:
    JUMP VecClearObject

; @original Scene58ScrollLayers 6B:8574
; WHAT IT DOES: An object handler: sets zRasterEffect to $1E, then every frame scrolls layers 1 to 4 by their 24-bit speeds (the tables at $85A6, $85AA and $85AE by layer).
; HOW: SceneBScrollLayers: three ADC a layer to ScrollXFrac, ScrollXLo and ScrollXHi.
; The layer's word of ScrollX is reached by the layer doubled in Y (pushed first, pulled back); the speed tables' first entry is layer 1's.
; WAITS: no. Each layer's ScrollX word gets the two speed bytes (built into a word with xba) added with the fraction's carry as one 16-bit add (C V identical; A = the high byte reproduced by xba).
; Entry: X the object. Exit: state 0: A $1E, N and Z from the state. Then: A the last high byte, N and Z from X, C set, V from the last add; Y kept.
Scene58ScrollLayers:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$1E
    sta <zRasterEffect
    inc OBJ_STATE,x
    rts
@at0:
    phx
    phy
    ldx #$01
@at1:
    txa
    asl a
    tay
    lda Scene58ScrollSpeedsLo-1,x
    clc
    adc ScrollXFrac,x
    sta ScrollXFrac,x
    lda Scene58ScrollSpeedsHi-1,x
    xba
    lda Scene58ScrollSpeedsMid-1,x
    rep #$20
    .a16
    adc ScrollX,y
    sta ScrollX,y
    sep #$20
    .a8
    xba
    inx
    cpx #$05
    bne @at1
    ply
    plx
    rts

; @original Scene58Sparkles 6B:85B3
; WHAT IT DOES: An object handler: every eight frames starts a sparkle (Scene58SpawnSparkle); when the slot it picks is taken it tries again the next frame.
; HOW: work_d the count; the spawn's carry.
; WAITS: no.
; Entry: X the object. Exit: as the last test left them; after a try, C, V and Y the spawn's.
Scene58Sparkles:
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
    jsr Scene58SpawnSparkle
    bcs @at2
    inc OBJ_WORK_D,x
@at1:
    rts

; @original Scene58SpawnSparkle 6B:85CF
; WHAT IT DOES: Starts a sparkle in one of sixteen slots picked at random (the table at $860F) when it is free: X low at random, Y $FF00 plus 0 to $7F at random, frame $28 to $36 at random, sprite set 3, kind 8.
; HOW: NextRandom four times; the stores.
; The sparkle's position words are reached by its slot doubled in X (the object's X is pushed first and pulled back).
; WAITS: no. The sparkle's Y ($FF00 or the random 0-$7F) is one 16-bit store; its X low byte alone is stored (byte data).
; Entry: X the object (kept). Exit: started: A 8, C set, V from the frame's add; taken: A the slot's kind, C clear, V NextRandom's; Y the slot, N and Z from A.
Scene58SpawnSparkle:
.a8
.i8
    CALL VecNextRandom
    and #$0F
    tay
    lda Scene58SparkleSlots,y
    tay
    lda OBJ_KIND,y
    bne @at0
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
    bne @at85FB
    inc a
@at85FB:
    clc
    adc #$27
    sta OBJ_FRAME,y
    lda #$03
    sta OBJ_SPRITE_SET,y
    lda #$08
    sta OBJ_KIND,y
    sec
    rts
@at0:
    clc
    rts

; @original Scene58SparkleFall 6B:861F
; WHAT IT DOES: An object handler (the sparkle's): falls, $40 more Y speed a frame, and is cleared once its Y high is 1 or more.
; HOW: The Y speed word is reached by the slot doubled in Y (SLOT2, the old Y kept on the stack and given back by YKEEP); the 16-bit
; add of $40; ApplyVelocityY; ClearObject.
; WAITS: no.
; Entry: X the object. Exit: A its Y high, N and Z from it; X and Y kept.
Scene58SparkleFall:
.a8
.i8
    SLOT2
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0040
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    CALL VecApplyVelocityY
    SLOT2
    lda OBJ_Y+1,y
    YKEEP
    bmi @at0
    beq @at0
    JUMP VecClearObject
@at0:
    rts


; @disc load scene 0x59
; @disc code Scene58Steps 6B:800E 3 pick=8014:Scene58Begin,8028:Scene58Frame,8032:Scene58WaitForRun
; @disc bytes Scene58Lengths 6B:8043 19
; @disc code Scene58Commands 6B:8082 19 pick=80C0:Scene58CommandStartListAndClear,80DC:Scene58CommandStartScript1,807D:Scene58CommandEnd,8104:Scene58CommandPlaceKind,812D:Scene58CommandPlaceFrame,80F4:Scene58CommandPlayAdpcm,80E4:Scene58CommandStartScript2,80EC:Scene58CommandStartScript3,80FC:Scene58CommandCdPlay,81B4:Scene58CommandPlaceTitleObjectALow,81DE:Scene58CommandPlaceTitleObjectB,80A8:Scene58CommandSubModeTwo,80D4:Scene58CommandStartList,8113:Scene58CommandPlaceNext,8142:Scene58CommandPlaceTimed,821B:Scene58CommandLoadBanks,80AE:Scene58CommandSetScroll,8168:Scene58CommandPlaceWorked,8205:Scene58CommandBranchOnProgress
; @disc code Scene58Kinds 6B:826F 14 pick=87AB:Scene58TextObject,86A1:Scene58PlayListOnce,86B7:Scene58Slide,8698:Scene58SlideThenList,866B:Scene58Shake,863D:Scene58CycleLists,85B3:Scene58Sparkles,861F:Scene58SparkleFall,8574:Scene58ScrollLayers,8476:Scene58SpawnCycleB,8468:Scene58ShowObjectsAndClear,83B9:Scene58Swing,8389:Scene58LoadPatterns,828B:Scene58SpawnCycleA
; @disc bytes Scene58SpawnSlotsA 6B:82E8 6
; @disc bytes Scene58SpawnStepsA 6B:82EE 155
; @disc bytes Scene58SpawnSlotsB 6B:84D3 6
; @disc bytes Scene58SpawnStepsB 6B:84D9 155
; @disc bytes Scene58ScrollSpeedsLo 6B:85A7 4
; @disc bytes Scene58ScrollSpeedsMid 6B:85AB 4
; @disc bytes Scene58ScrollSpeedsHi 6B:85AF 4
; @disc bytes Scene58SparkleSlots 6B:860F 16
; @disc bytes Scene58ShakeX 6B:8686 4
; @disc bytes Scene58ShakeY 6B:868A 4
; @disc bytes Scene58SpeedsXLo 6B:86E7 11
; @disc bytes Scene58SpeedsXHi 6B:86F2 11
; @disc bytes Scene58SpeedsYLo 6B:86FD 11
; @disc bytes Scene58SpeedsYHi 6B:8708 11
; @disc ptrs Scene58FrameLists 6B:8722 15
; @disc bytes Scene58FrameListData 6B:8740 107
; @disc bytes Scene58Script 6B:8E8A 921
; @disc bytes Scene58ScriptB 6B:9225 377
