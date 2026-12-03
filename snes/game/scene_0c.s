; The scene overlay of scenes $0C and $0D (disc scene 13, 6B:8000 at sector 20BC): asm/rondo/menu/scene_0c.s converted for the SA-1: the begin
; (the character's script), the script step and its commands, the objects' step by kind, the three drifting objects, the
; slide and the frame lists. Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
;
; The two scripts of the characters (Scene0CScripts, pointers into this file's bank) and the tables are this file's data from the
; disc (`@disc` lines at the end); zScriptPtr is read here with the data bank this file's. An object's position words are reached
; by constant offsets (slot * 2, the low byte first) or by the slot doubled. Overlay routines the listing has no header for are
; written here with `@entry` lines (Scene0CWaitTick, Scene0CCommandEnd, Scene0CCommandSubModeTwo, Scene0CCommandSetScroll).
; The disc reads are hardware (hw/scene_0c.txt).

.p816
.include "state.inc"
.include "huc.inc"

.export Scene0CStep, Scene0CBegin, Scene0CFrame,Scene0CScriptAdvance, Scene0CScriptStep, Scene0CCommandStartListAndClear
.export Scene0CCommandStartScript1, Scene0CCommandStartScript2, Scene0CCommandStartScript3, Scene0CCommandPlayAdpcm
.export Scene0CCommandCdPlay, Scene0CCommandPlaceKind, Scene0CCommandPlaceNext, Scene0CCommandPlaceFrame, Scene0CCommandPlaceTimed
.export Scene0CCommandPlaceTitleObjectA, Scene0CCommandPlaceTitleObjectB, Scene0CCommandLoadBanks, Scene0CObjectsStep
.export Scene0CDispatchKind, Scene0CDriftThree, Scene0CPlayListOnce, Scene0CSlideForCount, Scene0CFrameList

.segment "CODE"
.a8
.i8

; @original Scene0CBegin 6B:800B
; WHAT IT DOES: Starts the scene of $0C and $0D: bit 2 of ProgressCharacter, the player's health $5C, the script of the character from $8031.
; HOW: ResetGameState; an ORA into ProgressCharacter; the script pointer, the frame counter $FFFF, the sub-mode up.
; WAITS: yes, through ResetGameState (the vertical blank).
; 16-bit: zScriptPtr, zWaitTimer3 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the doubled sub-mode and Y kept. Exit: A $FF, X 0, N and Z from the new state; Y and C from the character
; where the script is picked by it, else Y $FF and C kept.
Scene0CBegin:
.a8
.i8
    CALL VecResetGameState
    lda ProgressCharacter
    ora #$04
    sta ProgressCharacter
    lda #$5C
    sta <zPlayerHealth
    lda <zCharacter
    asl a
    tay
    rep #$20
.a16
    lda Scene0CScripts,y
    sta <zScriptPtr
    sep #$20
.a8
    rep #$20
.a16
    lda #$FFFF
    sta <zWaitTimer3
    sep #$20
.a8
    inc <zGameSubMode
    rts

; @original Scene0CFrame 6B:8035
; WHAT IT DOES: As Scene5CFrame (25D3:01F), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CFrame.
; 16-bit: zWaitTimer3 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry, exit: as Scene5CFrame.
Scene0CFrame:
.a8
.i8
    jsr Scene0CWaitTick
    jsr Scene0CScriptStep
    jsr Scene0CObjectsStep
Scene0CFrameEnd:
    rts

; @entry Scene0CWaitTick 6B:803F
; WHAT IT DOES: Counts the script's frame counter (zWaitTimer3 and zWaitTimer4, a word) up by one.
; HOW: The original's listing has no header here (it names this address Scene0CTickCopy, the engine's routine at this place);
; one 16-bit INC of zWaitTimer3-4 (the carry on by a test of zero is the word's). N and Z are the word's, not the byte last incremented's: the one caller (Scene0CFrame) goes on to a routine that loads Y first.
; Entry: nothing. Exit: N and Z from the word; A, X, Y and C kept.
Scene0CWaitTick:
.a8
.i8
    rep #$20
.a16
    inc <zWaitTimer3
    sep #$20
.a8
    rts

; @original Scene0CScriptAdvance 6B:8057
; WHAT IT DOES: As Scene5CScriptAdvance (25D3:041), at this overlay's place in the shared engine: steps the script
; past its command and runs on into Scene0CScriptStep.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CScriptAdvance.
; 16-bit: zScriptPtr as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry, exit: as Scene5CScriptAdvance.
Scene0CScriptAdvance:
.a8
.i8
    lda (<zScriptPtr)
    tax
    lda Scene0CCommandLengths,x
    rep #$20
.a16
    and #$00FF
    clc
    adc <zScriptPtr
    sta <zScriptPtr
    sep #$20
.a8

; @original Scene0CScriptStep 6B:8066
; WHAT IT DOES: As Scene5CScriptStep (25D3:050), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CScriptStep.
; Entry, exit: as Scene5CScriptStep.
Scene0CScriptStep:
.a8
.i8
    ldy #$01
    lda (<zScriptPtr),y
    cmp <zWaitTimer3
    bne Scene0CFrameEnd
    iny
    lda (<zScriptPtr),y
    cmp <zWaitTimer4
    bne Scene0CFrameEnd
    lda (<zScriptPtr)
    asl a
    tax
    ldy #$03
    jmp (Scene0CCommands,x)

; @entry Scene0CCommandEnd 6B:807E
; WHAT IT DOES: A script command (2): counts zModeDone down (the scene is over); the script is not stepped.
; HOW: The original's listing has no header here: a DEC and a return.
; Entry: from the script step. Exit: N and Z from zModeDone; X, Y, C kept.
Scene0CCommandEnd:
.a8
.i8
    dec <zModeDone
    rts

; @entry Scene0CCommandSubModeTwo 6B:80A3
; WHAT IT DOES: A script command (11): the sub-mode set to 2, and the script steps on.
; HOW: As Scene58CommandSubModeTwo: a store and a branch to the advance.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene0CCommandSubModeTwo:
.a8
.i8
    lda #$02
    sta <zGameSubMode
    bra Scene0CScriptAdvance

; @entry Scene0CCommandSetScroll 6B:80A9
; WHAT IT DOES: A script command (16): the screen's scroll X high from the operand's high four bits, Y high from its low four.
; HOW: As Scene58CommandSetScroll: PHA, four LSR, PLA, AND; the advance. The high bytes are those of layer 0's words.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene0CCommandSetScroll:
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
    bra Scene0CScriptAdvance

; @original Scene0CCommandStartListAndClear 6B:80BB
; WHAT IT DOES: As Scene5CCommandStartListAndClear (25D3:0A5), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; The original's block fill of $EE zeros from ScrollXFrac is SceneClearScrollBlock (scene_copies.s), the camera's scroll bytes
; where the port keeps them.
; WAITS: as Scene5CCommandStartListAndClear.
; Entry, exit: as Scene5CCommandStartListAndClear.
Scene0CCommandStartListAndClear:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    CALL VecClearScreenState
    CALL Scene0CClearObjects
    CALL SceneClearScrollBlock
    bra Scene0CScriptAdvance

; @original Scene0CCommandStartScript1 6B:80D6
; WHAT IT DOES: As Scene5CCommandStartScript1 (25D3:0C0), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandStartScript1.
; Entry, exit: as Scene5CCommandStartScript1.
Scene0CCommandStartScript1:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind1
    jmp Scene0CScriptAdvance

; @original Scene0CCommandStartScript2 6B:80DE
; WHAT IT DOES: As Scene5CCommandStartScript2 (25D3:0C8), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandStartScript2.
; Entry, exit: as Scene5CCommandStartScript2.
Scene0CCommandStartScript2:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind2
    jmp Scene0CScriptAdvance

; @original Scene0CCommandStartScript3 6B:80E6
; WHAT IT DOES: As Scene5CCommandStartScript3 (25D3:0D0), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandStartScript3.
; Entry, exit: as Scene5CCommandStartScript3.
Scene0CCommandStartScript3:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind3
    jmp Scene0CScriptAdvance

; @original Scene0CCommandPlayAdpcm 6B:80EE
; WHAT IT DOES: As Scene5CCommandPlayAdpcm (25D3:0D8), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandPlayAdpcm.
; Entry, exit: as Scene5CCommandPlayAdpcm.
Scene0CCommandPlayAdpcm:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecAdpcmPlayFromDisc
    jmp Scene0CScriptAdvance

; @original Scene0CCommandCdPlay 6B:80F6
; WHAT IT DOES: As Scene5CCommandCdPlay (25D3:0E0), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandCdPlay.
; Entry, exit: as Scene5CCommandCdPlay.
Scene0CCommandCdPlay:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecCdPlayOnce
    jmp Scene0CScriptAdvance

; @original Scene0CCommandPlaceKind 6B:80FE
; WHAT IT DOES: As Scene5CCommandPlaceKind (25D3:0E8), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandPlaceKind.
; Entry, exit: as Scene5CCommandPlaceKind.
Scene0CCommandPlaceKind:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene0CPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_KIND,x
    jmp Scene0CScriptAdvance

; @original Scene0CCommandPlaceNext 6B:810D
; WHAT IT DOES: As Scene5CCommandPlaceNext (25D3:0F7), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandPlaceNext.
; Entry, exit: as Scene5CCommandPlaceNext.
Scene0CCommandPlaceNext:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene0CPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    lda #$02
    sta OBJ_KIND,x
    jmp Scene0CScriptAdvance

; @original Scene0CCommandPlaceFrame 6B:8127
; WHAT IT DOES: As Scene5CCommandPlaceFrame (25D3:111), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandPlaceFrame.
; Entry, exit: as Scene5CCommandPlaceFrame.
Scene0CCommandPlaceFrame:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene0CPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_FRAME,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    jmp Scene0CScriptAdvance

; @original Scene0CCommandPlaceTimed 6B:813C
; WHAT IT DOES: As Scene5CCommandPlaceTimed (25D3:126), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandPlaceTimed.
; Entry, exit: as Scene5CCommandPlaceTimed.
Scene0CCommandPlaceTimed:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene0CPlaceObject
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
    sta OBJ_FLASH_FRAMES,x
    lda #$03
    sta OBJ_KIND,x
    jmp Scene0CScriptAdvance

; @original Scene0CCommandPlaceTitleObjectA 6B:8188
; WHAT IT DOES: As Scene5CCommandPlaceTitleObjectA (25D3:172), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandPlaceTitleObjectA.
; The slot is $2E, so the Y word's low byte is OBJ_Y+$5C (the slot doubled).
; Entry, exit: as Scene5CCommandPlaceTitleObjectA.
Scene0CCommandPlaceTitleObjectA:
.a8
.i8
    ldx #$2E
    CALL VecClearObject
    inc OBJ_KIND,x
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_FLASH_FRAMES,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_FLYER_WAIT,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_CHILD_ORDER,x
    lda #$C8
    sta OBJ_Y+$5C
    jmp Scene0CScriptAdvance

; @original Scene0CCommandPlaceTitleObjectB 6B:81AF
; WHAT IT DOES: As Scene5CCommandPlaceTitleObjectB (25D3:199), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CCommandPlaceTitleObjectB.
; The slot is $2F, so the Y word's low byte is OBJ_Y+$5E (the slot doubled).
; Entry, exit: as Scene5CCommandPlaceTitleObjectB.
Scene0CCommandPlaceTitleObjectB:
.a8
.i8
    ldx #$2F
    CALL VecClearObject
    inc OBJ_KIND,x
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_FLASH_FRAMES,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_FLYER_WAIT,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_CHILD_ORDER,x
    lda #$D8
    sta OBJ_Y+$5E
    jmp Scene0CScriptAdvance

; @original Scene0CCommandLoadBanks 6B:81D6
; WHAT IT DOES: As Scene5CCommandLoadBanks (25D3:1C0), at this overlay's place in the shared engine: reads four 16 KB blocks
; from the disc into the RAM banks $10 on from zRamBaseBank (two banks each) and steps the script on.
; HOW: The reads are hardware (Scene0CLoadBanksHw: the original's four rounds of mapping two banks, the BIOS read into $A000
; and the count in zTemp00, which ends 4); the advance is the original's.
; WAITS: as Scene5CCommandLoadBanks.
; Entry, exit: as Scene5CCommandLoadBanks.
Scene0CCommandLoadBanks:
.a8
.i8
    CALL Scene0CLoadBanksHw
    lda #$04
    sta <zTemp00
    jmp Scene0CScriptAdvance

; @original Scene0CObjectsStep 6B:820B
; WHAT IT DOES: As Scene5CObjectsStep (25D3:1F5), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CObjectsStep.
; Entry, exit: as Scene5CObjectsStep.
Scene0CObjectsStep:
.a8
.i8
    ldx #$00
@t820C:
    lda OBJ_KIND,x
    beq @at0
    jsr Scene0CDispatchKind
@at0:
    inx
    cpx #$58
    bne @t820C
    rts

; @original Scene0CDispatchKind 6B:821A
; WHAT IT DOES: As Scene5CDispatchKind (25D3:204), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($16).
; WAITS: as Scene5CDispatchKind.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry, exit: as Scene5CDispatchKind.
Scene0CDispatchKind:
.a8
.i8
    dec a
    asl a
    tay
    rep #$20
.a16
    lda Scene0CKinds,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original Scene0CDriftThree 6B:8232
; WHAT IT DOES: Waits 33 frames, then moves objects $11, 2 and 3 left by two and up by one a frame.
; HOW: state 0 sets work_d; state 1 counts it down, reloading below zero; three 16-bit SBCs and DECs.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0CDriftThree:
.a8
.i8
    lda OBJ_STATE,x
    bne @t8240
    lda #$20
    sta OBJ_FLASH_FRAMES,x
@at1:
    inc OBJ_STATE,x
@at0:
    rts
@t8240:
    dec a
    bne @at0
    dec OBJ_FLASH_FRAMES,x
    bmi @at1
    rep #$20
.a16
    sec
    lda OBJ_X+34
    sbc #$0002
    sta OBJ_X+34
    sec
    lda OBJ_X+4
    sbc #$0002
    sta OBJ_X+4
    sec
    lda OBJ_X+6
    sbc #$0002
    sta OBJ_X+6
    sep #$20
.a8
    dec OBJ_Y+34
    dec OBJ_Y+4
    dec OBJ_Y+6
    rts

; @original Scene0CPlayListOnce 6B:828F
; WHAT IT DOES: Plays the start argument's frame list once.
; HOW: ScenePlayListOnce with this overlay's lists.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0CPlayListOnce:
.a8
.i8
    lda OBJ_STATE,x
    bne @t82A4
    lda OBJ_START_ARG,x
    jsr Scene0CFrameList
    bne @t82A4
    lda OBJ_START_ARG,x
    bmi @t82A4
    inc OBJ_STATE,x
@t82A4:
    rts

; @original Scene0CSlideForCount 6B:82A5
; WHAT IT DOES: As the $5C overlay's slide, with this overlay's speed tables.
; HOW: SceneSlide.
; The velocity words are 16-bit stores (each built from its lo and hi table bytes through XBA) by the slot doubled in X (pushed first, pulled back).
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0CSlideForCount:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    ldy OBJ_START_ARG,x
    phx
    txa
    asl a
    tax
    lda Scene0CSpeedsXHi,y
    xba
    lda Scene0CSpeedsXLo,y
    rep #$20
.a16
    sta OBJ_VX,x
    sep #$20
.a8
    lda Scene0CSpeedsYHi,y
    xba
    lda Scene0CSpeedsYLo,y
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
    dec OBJ_FLASH_FRAMES,x
    beq @at2
@at1:
    rts

; @original Scene0CFrameList 6B:82E9
; WHAT IT DOES: Steps an object through the frame list this overlay's table names for A.
; HOW: ObjectFrameListAt.
; WAITS: no.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: A the list, X the object. Exit: as StepObjectFrames.
Scene0CFrameList:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda Scene0CFrameLists,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original Scene0CStep 6B:8000
; WHAT IT DOES: One call of the scene's mode: the handler of the sub-mode zGameSubMode names in the table at $8007 (0 begins the scene, 1 runs a
; frame of it).
; HOW: The sub-mode doubled indexes the table of native addresses (Scene0CSteps8007); the jump is through it with X the doubled mode, as the original.
; Entry: nothing. Exit: as the handler leaves them.
Scene0CStep:
.a8
.i8
    lda <zGameSubMode
    asl a
    tax
    jmp (Scene0CSteps8007,x)

; @disc load scene 13
; @disc code Scene0CSteps8007 6B:8007 2 pick=800B:Scene0CBegin,8035:Scene0CFrame
; @disc ptrs Scene0CScripts 6B:8031 2
; @disc bytes Scene0CCommandLengths 6B:8046 17
; @disc code Scene0CCommands 6B:8081 17 pick=80BB:Scene0CCommandStartListAndClear,80D6:Scene0CCommandStartScript1,807E:Scene0CCommandEnd,80FE:Scene0CCommandPlaceKind,8127:Scene0CCommandPlaceFrame,80EE:Scene0CCommandPlayAdpcm,80DE:Scene0CCommandStartScript2,80E6:Scene0CCommandStartScript3,80F6:Scene0CCommandCdPlay,8188:Scene0CCommandPlaceTitleObjectA,81AF:Scene0CCommandPlaceTitleObjectB,80A3:Scene0CCommandSubModeTwo,80CF:Scene0CCommandStartList,810D:Scene0CCommandPlaceNext,813C:Scene0CCommandPlaceTimed,81D6:Scene0CCommandLoadBanks,80A9:Scene0CCommandSetScroll
; @disc code Scene0CKinds 6B:822A 4 pick=828F:Scene0CPlayListOnce,82A5:Scene0CSlideForCount,8232:Scene0CDriftThree
; @disc bytes Scene0CSpeedsXLo 6B:82D5 5
; @disc bytes Scene0CSpeedsXHi 6B:82DA 5
; @disc bytes Scene0CSpeedsYLo 6B:82DF 5
; @disc bytes Scene0CSpeedsYHi 6B:82E4 5
; @disc ptrs Scene0CFrameLists 6B:82F8 38
; @disc bytes Scene0CFrameListData 6B:8344 284
; @disc bytes Scene0CScript0 6B:8460 500
; @disc bytes Scene0CScript1 6B:8656 624
