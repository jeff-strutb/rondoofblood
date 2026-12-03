; The scene overlay of scenes $02 and $03 (disc scene 3, 6B:8000): asm/rondo/menu/scene_02.s converted for the SA-1: the script step and its
; commands, the objects' step by kind, and the scene's own steps (the descent, the scroll, the bob, the slide). Conventions:
; snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
;
; The script (Scene02Script) and the tables are this file's data from the disc (`@disc` lines at the end); zScriptPtr is a pointer
; into this file's bank, read here with the data bank this file's. An object's position words are reached by constant offsets
; (slot * 2, the low byte first) or by the slot doubled. Overlay routines the listing has no header for (the original's names
; for their addresses are other overlays') are written here with `@entry` lines: Scene02WaitTick, Scene02CommandEnd,
; Scene02CommandSubModeTwo, Scene02CommandSetScroll, Scene02DescendEnd and Scene02ScrollUpEnd. The disc reads are hardware
; (hw/scene_02.txt).

.p816
.include "state.inc"
.include "huc.inc"

.export Scene02Step, Scene02Begin, Scene02Frame,Scene02ScriptAdvance, Scene02ScriptStep, Scene02CommandStartListAndClear
.export Scene02CommandStartScript1, Scene02CommandStartScript2, Scene02CommandStartScript3, Scene02CommandPlayAdpcm
.export Scene02CommandCdPlay, Scene02CommandPlaceKind, Scene02CommandPlaceNext, Scene02CommandPlaceFrame, Scene02CommandPlaceTimed
.export Scene02CommandPlaceTitleObjectA, Scene02CommandPlaceTitleObjectB, Scene02CommandLoadBanks, Scene02ObjectsStep
.export Scene02DispatchKind, Scene02StepsA, Scene02Descend, Scene02StepsB, Scene02ScrollSet, Scene02ScrollUp, Scene02RaiseSecond
.export Scene02Bob, Scene02PlayListOnce, Scene02SlideForCount, Scene02FrameList

.segment "CODE"
.a8
.i8

; @original Scene02Begin 6B:800B
; WHAT IT DOES: Starts the scene of $02 and $03: bit 0 of ProgressCharacter, the script at $8383.
; HOW: ResetGameState; an ORA into ProgressCharacter; the script pointer, the frame counter $FFFF, the sub-mode up.
; WAITS: yes, through ResetGameState (the vertical blank). The script pointer and the frame counter $FFFF are one 16-bit store each (A $FF and the new state's N Z as the original leaves them).
; Entry: X the doubled sub-mode and Y kept. Exit: A $FF, X 0, N and Z from the new state; Y and C from the character
; where the script is picked by it, else Y $FF and C kept.
Scene02Begin:
.a8
.i8
    CALL VecResetGameState
    lda ProgressCharacter
    ora #$01
    sta ProgressCharacter
    rep #$20
    .a16
    lda #.loword(Scene02Script)
    sta <zScriptPtr
    lda #$FFFF
    sta <zWaitTimer3
    sep #$20
    .a8
    inc <zGameSubMode
    rts

; @original Scene02Frame 6B:8027
; WHAT IT DOES: As Scene5CFrame (25D3:01F), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CFrame.
; Entry, exit: as Scene5CFrame.
Scene02Frame:
.a8
.i8
    jsr Scene02WaitTick
    jsr Scene02ScriptStep
    jsr Scene02ObjectsStep
Scene02FrameEnd:
    rts

; @original Scene02WaitTick 6B:8031
; WHAT IT DOES: Counts the script's frame counter (zWaitTimer3 and zWaitTimer4, a word) up by one.
; HOW: The original's listing has no header here (it names this address Scene0EFrame, an address of another overlay); two
; increments with the carry on by a test of zero. The frame counter is one 16-bit increment (N and Z are of the word; no caller reads them).
; Entry: nothing. Exit: N and Z from the byte last incremented; A, X, Y and C kept.
Scene02WaitTick:
.a8
.i8
    rep #$20
    .a16
    inc <zWaitTimer3
    sep #$20
    .a8
    rts

; @original Scene02ScriptAdvance 6B:8049
; WHAT IT DOES: As Scene5CScriptAdvance (25D3:041), at this overlay's place in the shared engine: steps the script
; past its command and runs on into Scene02ScriptStep.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CScriptAdvance. The command's length is added to the script pointer as one 16-bit add (and #$00FF; no caller reads the flags: the step loads A next).
; Entry, exit: as Scene5CScriptAdvance.
Scene02ScriptAdvance:
.a8
.i8
    lda (<zScriptPtr)
    tax
    lda Scene02CommandLengths,x
    rep #$20
    .a16
    and #$00FF
    clc
    adc <zScriptPtr
    sta <zScriptPtr
    sep #$20
    .a8

; @original Scene02ScriptStep 6B:8058
; WHAT IT DOES: As Scene5CScriptStep (25D3:050), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CScriptStep. The script's time word is compared with the frame counter as one 16-bit compare (equality; Y and the exit's A N Z C of the differing byte are read by no caller: Scene02Frame ignores them).
; Entry, exit: as Scene5CScriptStep.
Scene02ScriptStep:
.a8
.i8
    ldy #$01
    rep #$20
    .a16
    lda (<zScriptPtr),y
    cmp <zWaitTimer3
    sep #$20
    .a8
    bne Scene02FrameEnd
    lda (<zScriptPtr)
    asl a
    tax
    ldy #$03
    jmp (Scene02Commands,x)

; @entry Scene02CommandEnd 6B:8070
; WHAT IT DOES: A script command (2): counts zModeDone down (the scene is over); the script is not stepped.
; HOW: The original's listing has no header here: a DEC and a return.
; Entry: from the script step. Exit: N and Z from zModeDone; X, Y, C kept.
Scene02CommandEnd:
.a8
.i8
    dec <zModeDone
    rts

; @entry Scene02CommandSubModeTwo 6B:8095
; WHAT IT DOES: A script command (11): the sub-mode set to 2, and the script steps on.
; HOW: As Scene58CommandSubModeTwo: a store and a branch to the advance.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene02CommandSubModeTwo:
.a8
.i8
    lda #$02
    sta <zGameSubMode
    bra Scene02ScriptAdvance

; @entry Scene02CommandSetScroll 6B:809B
; WHAT IT DOES: A script command (16): the screen's scroll X high from the operand's high four bits, Y high from its low four.
; HOW: As Scene58CommandSetScroll: PHA, four LSR, PLA, AND; the advance. The high bytes are those of layer 0's words.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene02CommandSetScroll:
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
    bra Scene02ScriptAdvance

; @original Scene02CommandStartListAndClear 6B:80AD
; WHAT IT DOES: As Scene5CCommandStartListAndClear (25D3:0A5), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8); the original's block fill of $EE zeros from ScrollXFrac is
; SceneClearScrollBlock (scene_copies.s), the camera's scroll bytes where the port keeps them.
; WAITS: as Scene5CCommandStartListAndClear.
; Entry, exit: as Scene5CCommandStartListAndClear.
Scene02CommandStartListAndClear:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    CALL VecClearScreenState
    CALL Scene02ClearObjects
    CALL SceneClearScrollBlock
    bra Scene02ScriptAdvance

; @original Scene02CommandStartScript1 6B:80C8
; WHAT IT DOES: As Scene5CCommandStartScript1 (25D3:0C0), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandStartScript1.
; Entry, exit: as Scene5CCommandStartScript1.
Scene02CommandStartScript1:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind1
    jmp Scene02ScriptAdvance

; @original Scene02CommandStartScript2 6B:80D0
; WHAT IT DOES: As Scene5CCommandStartScript2 (25D3:0C8), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandStartScript2.
; Entry, exit: as Scene5CCommandStartScript2.
Scene02CommandStartScript2:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind2
    jmp Scene02ScriptAdvance

; @original Scene02CommandStartScript3 6B:80D8
; WHAT IT DOES: As Scene5CCommandStartScript3 (25D3:0D0), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandStartScript3.
; Entry, exit: as Scene5CCommandStartScript3.
Scene02CommandStartScript3:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind3
    jmp Scene02ScriptAdvance

; @original Scene02CommandPlayAdpcm 6B:80E0
; WHAT IT DOES: As Scene5CCommandPlayAdpcm (25D3:0D8), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandPlayAdpcm.
; Entry, exit: as Scene5CCommandPlayAdpcm.
Scene02CommandPlayAdpcm:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecAdpcmPlayFromDisc
    jmp Scene02ScriptAdvance

; @original Scene02CommandCdPlay 6B:80E8
; WHAT IT DOES: As Scene5CCommandCdPlay (25D3:0E0), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandCdPlay.
; Entry, exit: as Scene5CCommandCdPlay.
Scene02CommandCdPlay:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecCdPlayOnce
    jmp Scene02ScriptAdvance

; @original Scene02CommandPlaceKind 6B:80F0
; WHAT IT DOES: As Scene5CCommandPlaceKind (25D3:0E8), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandPlaceKind.
; Entry, exit: as Scene5CCommandPlaceKind.
Scene02CommandPlaceKind:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene02PlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_KIND,x
    jmp Scene02ScriptAdvance

; @original Scene02CommandPlaceNext 6B:80FF
; WHAT IT DOES: As Scene5CCommandPlaceNext (25D3:0F7), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandPlaceNext.
; Entry, exit: as Scene5CCommandPlaceNext.
Scene02CommandPlaceNext:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene02PlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    lda #$02
    sta OBJ_KIND,x
    jmp Scene02ScriptAdvance

; @original Scene02CommandPlaceFrame 6B:8119
; WHAT IT DOES: As Scene5CCommandPlaceFrame (25D3:111), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandPlaceFrame.
; Entry, exit: as Scene5CCommandPlaceFrame.
Scene02CommandPlaceFrame:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene02PlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_FRAME,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    jmp Scene02ScriptAdvance

; @original Scene02CommandPlaceTimed 6B:812E
; WHAT IT DOES: As Scene5CCommandPlaceTimed (25D3:126), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandPlaceTimed.
; Entry, exit: as Scene5CCommandPlaceTimed.
Scene02CommandPlaceTimed:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene02PlaceObject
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
    jmp Scene02ScriptAdvance

; @original Scene02CommandPlaceTitleObjectA 6B:817A
; WHAT IT DOES: As Scene5CCommandPlaceTitleObjectA (25D3:172), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandPlaceTitleObjectA.
; The slot is $2E, so the Y word's low byte is OBJ_Y+$5C (the slot doubled); the original's X is the slot as ClearObject keeps it.
; Entry, exit: as Scene5CCommandPlaceTitleObjectA.
Scene02CommandPlaceTitleObjectA:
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
    jmp Scene02ScriptAdvance

; @original Scene02CommandPlaceTitleObjectB 6B:81A1
; WHAT IT DOES: As Scene5CCommandPlaceTitleObjectB (25D3:199), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CCommandPlaceTitleObjectB.
; The slot is $2F, so the Y word's low byte is OBJ_Y+$5E (the slot doubled).
; Entry, exit: as Scene5CCommandPlaceTitleObjectB.
Scene02CommandPlaceTitleObjectB:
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
    jmp Scene02ScriptAdvance

; @original Scene02CommandLoadBanks 6B:81C8
; WHAT IT DOES: As Scene5CCommandLoadBanks (25D3:1C0), at this overlay's place in the shared engine: reads four 16 KB blocks
; from the disc into the RAM banks $10 on from zRamBaseBank (two banks each) and steps the script on.
; HOW: The reads are hardware (Scene02LoadBanksHw: the original's four rounds of mapping two banks, the BIOS read into $A000
; and the count in zTemp00, which ends 4); the advance is the original's.
; WAITS: as Scene5CCommandLoadBanks.
; Entry, exit: as Scene5CCommandLoadBanks.
Scene02CommandLoadBanks:
.a8
.i8
    CALL Scene02LoadBanksHw
    lda #$04
    sta <zTemp00
    jmp Scene02ScriptAdvance

; @original Scene02ObjectsStep 6B:81FD
; WHAT IT DOES: As Scene5CObjectsStep (25D3:1F5), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CObjectsStep.
; Entry, exit: as Scene5CObjectsStep.
Scene02ObjectsStep:
.a8
.i8
    ldx #$00
@at1:
    lda OBJ_KIND,x
    beq @at0
    jsr Scene02DispatchKind
@at0:
    inx
    cpx #$58
    bne @at1
    rts

; @original Scene02DispatchKind 6B:820C
; WHAT IT DOES: As Scene5CDispatchKind (25D3:204), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($8).
; WAITS: as Scene5CDispatchKind. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry, exit: as Scene5CDispatchKind.
Scene02DispatchKind:
.a8
.i8
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda Scene02Kinds,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original Scene02StepsA 6B:8226
; WHAT IT DOES: Goes to the step its state names.
; HOW: The state doubled indexes the table; the word through zTemp00 and zTemp01.
; WAITS: no. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X the object. Exit: as the last test or store left them.
Scene02StepsA:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda Scene02JumpTableA,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original Scene02Descend 6B:823E
; WHAT IT DOES: Lowers objects 0 and 2's Y by one a frame (16 bits); at object 2's Y low $B1 object $10 goes on a state, at $91 object 2's frame goes up, at $71 the object goes on.
; HOW: DECs with the borrow by compare with $FF.
; WAITS: no. OBJ_Y of slots 0 and 2 are counted down as 16-bit words; the compares then take the low byte alone (byte data).
; Entry: X the object. Exit: as the last test or store left them.
Scene02Descend:
.a8
.i8
    rep #$20
    .a16
    dec OBJ_Y
    dec OBJ_Y+4
    sep #$20
    .a8
    lda OBJ_Y+4
    cmp #$B1
    beq @at2
    cmp #$91
    beq @at3
    cmp #$71
    bne Scene02DescendEnd
    inc OBJ_STATE,x
    rts
@at3:
    inc OBJ_FRAME+2
    rts
@at2:
    inc OBJ_STATE+16
    rts
; @entry Scene02DescendEnd 6B:8273
Scene02DescendEnd:
.a8
.i8
    rts

; @original Scene02StepsB 6B:8274
; WHAT IT DOES: Goes to the step its state names.
; HOW: The state doubled indexes the table; the word through zTemp00 and zTemp01.
; WAITS: no. The handler's address is one 16-bit copy (A = its high byte and N Z from it reproduced by xba).
; Entry: X the object. Exit: as the last test or store left them.
Scene02StepsB:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda Scene02JumpTableB,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original Scene02ScrollSet 6B:8290
; WHAT IT DOES: Puts the scroll's Y low at $FC and goes on.
; HOW: Two stores.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene02ScrollSet:
.a8
.i8
    lda #$FC
    sta ScrollY
Scene02ScrollSetNext:
    inc OBJ_STATE,x
    rts

; @original Scene02ScrollUp 6B:8299
; WHAT IT DOES: Moves the scroll's Y low down by four a frame until 0, then goes on.
; HOW: SEC, SBC #4.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene02ScrollUp:
.a8
.i8
    lda ScrollY
    sec
    sbc #$04
    sta ScrollY
    beq Scene02ScrollSetNext
; @entry Scene02ScrollUpEnd 6B:82A4
Scene02ScrollUpEnd:
.a8
.i8
    rts

; @original Scene02RaiseSecond 6B:82A5
; WHAT IT DOES: Raises object 1's Y (16 bits) until its low byte is $50.
; HOW: INC with the carry, CMP.
; WAITS: no. OBJ_Y of slot 1 is one 16-bit increment; the compare takes the low byte alone.
; Entry: X the object. Exit: as the last test or store left them.
Scene02RaiseSecond:
.a8
.i8
    rep #$20
    .a16
    inc OBJ_Y+2
    sep #$20
    .a8
    lda OBJ_Y+2
    cmp #$50
    beq Scene02ScrollSetNext
    rts

; @original Scene02Bob 6B:82B5
; WHAT IT DOES: Bobs object 1 on a sine of 15 around Y $50.
; HOW: ScaleBySine of 15 by work_d doubled; the product added to $50.
; WAITS: no. The speed word and the place ($0050 plus the product) are 16-bit operations; the exit's A (the high byte) and Z reproduced by xba.
; Entry: X the object. Exit: as the last test or store left them.
Scene02Bob:
.a8
.i8
    rep #$20
    .a16
    lda #$000F
    sta <zTemp00
    sep #$20
    .a8
    inc OBJ_FLASH_FRAMES,x
    lda OBJ_FLASH_FRAMES,x
    asl a
    CALL VecScaleBySine
    rep #$20
    .a16
    lda #$0050
    clc
    adc <SpriteFlipMask
    sta OBJ_Y+2
    sep #$20
    .a8
    xba
    rts

; @original Scene02PlayListOnce 6B:82DE
; WHAT IT DOES: Plays the start argument's frame list once.
; HOW: ScenePlayListOnce with this overlay's lists.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene02PlayListOnce:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda OBJ_START_ARG,x
    jsr Scene02FrameList
    bne @at0
    lda OBJ_START_ARG,x
    bmi @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original Scene02SlideForCount 6B:82F4
; WHAT IT DOES: As the $5C overlay's slide, with this overlay's speed tables.
; HOW: SceneSlide. The velocity words are reached by the slot doubled in X (pushed first, pulled back).
; WAITS: no. OBJ_VX and OBJ_VY are 16-bit stores of the two table bytes built into a word (xba).
; Entry: X the object. Exit: as the last test or store left them.
Scene02SlideForCount:
.a8
.i8
    lda OBJ_STATE,x
    bne @t8318
    ldy OBJ_START_ARG,x
    phx
    txa
    asl a
    tax
    lda Scene02SpeedsXHi,y
    xba
    lda Scene02SpeedsXLo,y
    rep #$20
    .a16
    sta OBJ_VX,x
    sep #$20
    .a8
    lda Scene02SpeedsYHi,y
    xba
    lda Scene02SpeedsYLo,y
    rep #$20
    .a16
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
@at0:
    inc OBJ_STATE,x
    rts
@t8318:
    dec a
    bne @t8323
    CALL VecApplyVelocity
    dec OBJ_FLASH_FRAMES,x
    beq @at0
@t8323:
    rts

; @original Scene02FrameList 6B:8338
; WHAT IT DOES: Steps an object through the frame list this overlay's table names for A.
; HOW: ObjectFrameListAt.
; WAITS: no. The list pointer is one 16-bit copy from the table.
; Entry: A the list, X the object. Exit: as StepObjectFrames.
Scene02FrameList:
.a8
.i8
    asl a
    tay
    rep #$20
    .a16
    lda Scene02FrameLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original Scene02Step 6B:8000
; WHAT IT DOES: One call of the scene's mode: the handler of the sub-mode zGameSubMode names in the table at $8007 (0 begins the scene, 1 runs a
; frame of it).
; HOW: The sub-mode doubled indexes the table of native addresses (Scene02Steps8007); the jump is through it with X the doubled mode, as the original.
; Entry: nothing. Exit: as the handler leaves them.
Scene02Step:
.a8
.i8
    lda <zGameSubMode
    asl a
    tax
    jmp (Scene02Steps8007,x)

; @disc load scene 3
; @disc code Scene02Steps8007 6B:8007 2 pick=800B:Scene02Begin,8027:Scene02Frame
; @disc bytes Scene02CommandLengths 6B:8038 17
; @disc code Scene02Commands 6B:8073 17 pick=80AD:Scene02CommandStartListAndClear,80C8:Scene02CommandStartScript1,8070:Scene02CommandEnd,80F0:Scene02CommandPlaceKind,8119:Scene02CommandPlaceFrame,80E0:Scene02CommandPlayAdpcm,80D0:Scene02CommandStartScript2,80D8:Scene02CommandStartScript3,80E8:Scene02CommandCdPlay,817A:Scene02CommandPlaceTitleObjectA,81A1:Scene02CommandPlaceTitleObjectB,8095:Scene02CommandSubModeTwo,80C1:Scene02CommandStartList,80FF:Scene02CommandPlaceNext,812E:Scene02CommandPlaceTimed,81C8:Scene02CommandLoadBanks,809B:Scene02CommandSetScroll
; @disc code Scene02Kinds 6B:821C 5 pick=82DE:Scene02PlayListOnce,82F4:Scene02SlideForCount,8274:Scene02StepsB,8226:Scene02StepsA
; @disc code Scene02JumpTableA 6B:8238 3 pick=823E:Scene02Descend,8273:Scene02DescendEnd
; @disc code Scene02JumpTableB 6B:8286 5 pick=8290:Scene02ScrollSet,8299:Scene02ScrollUp,82A5:Scene02RaiseSecond,82B5:Scene02Bob,82A4:Scene02ScrollUpEnd
; @disc bytes Scene02SpeedsXLo 6B:8324 5
; @disc bytes Scene02SpeedsXHi 6B:8329 5
; @disc bytes Scene02SpeedsYLo 6B:832E 5
; @disc bytes Scene02SpeedsYHi 6B:8333 5
; @disc ptrs Scene02FrameLists 6B:8347 8
; @disc bytes Scene02FrameListData 6B:8357 44
; @disc bytes Scene02Script 6B:8383 813
