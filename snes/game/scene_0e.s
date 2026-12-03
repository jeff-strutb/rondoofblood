; The scene overlay of the continue/ending scene $0E (disc scene 15, 6B:8000 at sector 1E61): asm/rondo/menu/scene_0e.s converted for
; the SA-1: the frame, the script step and its commands, the object step by kind, and the scene's own steps (the rising
; scroll, the two swinging pieces, the raster bands). Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
;
; The script pointer (zScriptPtr) is stored by this overlay's begin, EndingBegin1E61, which is ending.s's: the script is that file's
; data, so the script step sets the data bank from zScriptPtrBank (the pointer's bank, stored with the pointer) around its reads: the exported
; Scene0EScriptAdvance and Scene0EScriptStep are the setting entries, and the original's code is the inner body (...In),
; reached by the commands with the bank already set; this file's own tables are read there with long addresses. An object's
; position words are reached by constant offsets or by the slot doubled. Overlay routines the listing has no header for are
; written here with `@entry` lines. The disc reads are hardware (hw/scene_0e.txt).

.p816
.include "state.inc"
.include "huc.inc"

.export Scene0EStep, Scene0EFrame, Scene0EScriptAdvance, Scene0EScriptStep, Scene0ECommandStartListAndClear, Scene0ECommandStartScript1
.export Scene0ECommandStartScript2, Scene0ECommandStartScript3, Scene0ECommandPlayAdpcm, Scene0ECommandCdPlay, Scene0ECommandPlaceKind
.export Scene0ECommandPlaceNext, Scene0ECommandPlaceFrame, Scene0ECommandPlaceTimed, Scene0ECommandPlaceTitleObjectA
.export Scene0ECommandPlaceTitleObjectB, Scene0ECommandLoadBanks, Scene0EObjectsStep, Scene0EDispatchKind, Scene0ERiseScroll
.export Scene0EStepsA, Scene0EPieceStart, Scene0EPieceSwingA, Scene0EStepsB, Scene0EPieceStartB, Scene0EPieceSwingB
.export Scene0EBandsA, Scene0EBandsB, Scene0EPlayListOnce, Scene0ESlideForCount, Scene0EFrameList

.segment "CODE"
.a8
.i8

; @original Scene0EFrame 6B:8031
; WHAT IT DOES: As Scene5CFrame (25D3:01F), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CFrame.
; Entry, exit: as Scene5CFrame.
Scene0EFrame:
.a8
.i8
    jsr Scene0EWaitTick
    jsr Scene0EScriptStep
    jsr Scene0EObjectsStep
Scene0EFrameEnd:
    rts

; @entry Scene0EWaitTick 6B:803B
; WHAT IT DOES: Counts the script's frame counter (zWaitTimer3 and zWaitTimer4, a word) up by one.
; HOW: The original's listing has no header here (it names this address ContinueStartRichter, another overlay's name for it);
; two increments with the carry on by a test of zero.
; Entry: nothing. Exit: N and Z from the byte last incremented; A, X, Y and C kept.
Scene0EWaitTick:
.a8
.i8
    inc <zWaitTimer3
    bne @done
    inc <zWaitTimer4
@done:
    rts

; @original Scene0EScriptAdvance 6B:8053
; WHAT IT DOES: As Scene5CScriptAdvance (25D3:041), at this overlay's place in the shared engine: steps the script
; past its command and runs on into Scene0EScriptStep.
; HOW: The script pointer was stored by the overlay's begin (ending.s), in that file's bank: the exported entry sets the data
; bank from zScriptPtrBank around the inner body (Scene0EScriptAdvanceIn, the original's code, whose table reads are long).
; Entry, exit: as Scene5CScriptAdvance.
Scene0EScriptAdvance:
.a8
.i8
    phb
    lda zScriptPtrBank
    pha
    plb
    jsr Scene0EScriptAdvanceIn
    plb
    rts

Scene0EScriptAdvanceIn:
.a8
.i8
    lda (<zScriptPtr)
    tax
    lda f:Scene0ECommandLengths,x
    rep #$20
.a16
    and #$00FF
    clc
    adc <zScriptPtr
    sta <zScriptPtr
    sep #$20
.a8
    bra Scene0EScriptStepIn

; @original Scene0EScriptStep 6B:8062
; WHAT IT DOES: As Scene5CScriptStep (25D3:050), at this overlay's place in the shared engine.
; HOW: As the advance: the exported entry sets the data bank to the script's (zScriptPtrBank) and runs the inner body
; Scene0EScriptStepIn, the original's code; the commands run in it and go back to Scene0EScriptAdvanceIn.
; The script pointer's advance (Scene0EScriptAdvanceIn) is one 16-bit add of the command's length to zScriptPtr-zScriptPtrHi (the original's BCC / INC of the high byte is the carry).
; Entry, exit: as Scene5CScriptStep.
Scene0EScriptStep:
.a8
.i8
    phb
    lda zScriptPtrBank
    pha
    plb
    jsr Scene0EScriptStepIn
    plb
    rts

Scene0EScriptStepIn:
.a8
.i8
    ldy #$01
    lda (<zScriptPtr),y
    cmp <zWaitTimer3
    bne Scene0EFrameEnd
    iny
    lda (<zScriptPtr),y
    cmp <zWaitTimer4
    bne Scene0EFrameEnd
    lda (<zScriptPtr)
    asl a
    tax
    ldy #$03
    jmp (Scene0ECommands,x)

; @entry Scene0ECommandEnd 6B:807A
; WHAT IT DOES: A script command (2): counts zModeDone down (the scene is over); the script is not stepped.
; HOW: The original's listing has no header here: a DEC and a return.
; Entry: from the script step. Exit: N and Z from zModeDone; X, Y, C kept.
Scene0ECommandEnd:
.a8
.i8
    dec <zModeDone
    rts

; @entry Scene0ECommandSubModeTwo 6B:809F
; WHAT IT DOES: A script command (11): the sub-mode set to 2, and the script steps on.
; HOW: A store and a branch to the advance (the inner body, the data bank being the script's already).
; Entry: from the script step, Y 3. Exit: as the advance.
Scene0ECommandSubModeTwo:
.a8
.i8
    lda #$02
    sta <zGameSubMode
    bra Scene0EScriptAdvanceIn

; @entry Scene0ECommandSetScroll 6B:80A5
; WHAT IT DOES: A script command (16): the screen's scroll X high from the operand's high four bits, Y high from its low four.
; HOW: PHA, four LSR, PLA, AND; the advance. The high bytes are those of layer 0's words.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene0ECommandSetScroll:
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
    bra Scene0EScriptAdvanceIn

; @original Scene0ECommandStartListAndClear 6B:80B7
; WHAT IT DOES: As Scene5CCommandStartListAndClear (25D3:0A5), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12); the original's block fill of $EE zeros from ScrollXFrac is
; SceneClearScrollBlock (scene_copies.s), the camera's scroll bytes where the port keeps them.
; WAITS: as Scene5CCommandStartListAndClear.
; Entry, exit: as Scene5CCommandStartListAndClear.
Scene0ECommandStartListAndClear:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    CALL VecClearScreenState
    CALL Scene0EClearObjects
    CALL SceneClearScrollBlock
    bra Scene0EScriptAdvanceIn

; @original Scene0ECommandStartScript1 6B:80D2
; WHAT IT DOES: As Scene5CCommandStartScript1 (25D3:0C0), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandStartScript1.
; Entry, exit: as Scene5CCommandStartScript1.
Scene0ECommandStartScript1:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind1
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandStartScript2 6B:80DA
; WHAT IT DOES: As Scene5CCommandStartScript2 (25D3:0C8), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandStartScript2.
; Entry, exit: as Scene5CCommandStartScript2.
Scene0ECommandStartScript2:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind2
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandStartScript3 6B:80E2
; WHAT IT DOES: As Scene5CCommandStartScript3 (25D3:0D0), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandStartScript3.
; Entry, exit: as Scene5CCommandStartScript3.
Scene0ECommandStartScript3:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind3
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandPlayAdpcm 6B:80EA
; WHAT IT DOES: As Scene5CCommandPlayAdpcm (25D3:0D8), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandPlayAdpcm.
; Entry, exit: as Scene5CCommandPlayAdpcm.
Scene0ECommandPlayAdpcm:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecAdpcmPlayFromDisc
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandCdPlay 6B:80F2
; WHAT IT DOES: As Scene5CCommandCdPlay (25D3:0E0), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandCdPlay.
; Entry, exit: as Scene5CCommandCdPlay.
Scene0ECommandCdPlay:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecCdPlayOnce
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandPlaceKind 6B:80FA
; WHAT IT DOES: As Scene5CCommandPlaceKind (25D3:0E8), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandPlaceKind.
; Entry, exit: as Scene5CCommandPlaceKind.
Scene0ECommandPlaceKind:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene0EPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_KIND,x
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandPlaceNext 6B:8109
; WHAT IT DOES: As Scene5CCommandPlaceNext (25D3:0F7), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandPlaceNext.
; Entry, exit: as Scene5CCommandPlaceNext.
Scene0ECommandPlaceNext:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene0EPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    lda #$02
    sta OBJ_KIND,x
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandPlaceFrame 6B:8123
; WHAT IT DOES: As Scene5CCommandPlaceFrame (25D3:111), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandPlaceFrame.
; Entry, exit: as Scene5CCommandPlaceFrame.
Scene0ECommandPlaceFrame:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene0EPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_FRAME,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandPlaceTimed 6B:8138
; WHAT IT DOES: As Scene5CCommandPlaceTimed (25D3:126), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandPlaceTimed.
; Entry, exit: as Scene5CCommandPlaceTimed.
Scene0ECommandPlaceTimed:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    CALL Scene0EPlaceObject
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
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandPlaceTitleObjectA 6B:8184
; WHAT IT DOES: As Scene5CCommandPlaceTitleObjectA (25D3:172), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandPlaceTitleObjectA.
; The slot is $2E, so the Y word's low byte is OBJ_Y+$5C (the slot doubled).
; The title object's OBJ_Y is set by a 16-bit store (/bin/zshC8; the slot was just cleared, so its high byte is zero as before).
; Entry, exit: as Scene5CCommandPlaceTitleObjectA.
Scene0ECommandPlaceTitleObjectA:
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
    rep #$20
.a16
    lda #$00C8
    sta OBJ_Y+$5C
    sep #$20
.a8
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandPlaceTitleObjectB 6B:81AB
; WHAT IT DOES: As Scene5CCommandPlaceTitleObjectB (25D3:199), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CCommandPlaceTitleObjectB.
; The slot is $2F, so the Y word's low byte is OBJ_Y+$5E (the slot doubled).
; The title object's OBJ_Y is set by a 16-bit store (/bin/zshD8; the slot was just cleared, so its high byte is zero as before).
; Entry, exit: as Scene5CCommandPlaceTitleObjectB.
Scene0ECommandPlaceTitleObjectB:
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
    rep #$20
.a16
    lda #$00D8
    sta OBJ_Y+$5E
    sep #$20
.a8
    jmp Scene0EScriptAdvanceIn

; @original Scene0ECommandLoadBanks 6B:81D2
; WHAT IT DOES: As Scene5CCommandLoadBanks (25D3:1C0), at this overlay's place in the shared engine: reads four 16 KB blocks
; from the disc into the RAM banks $10 on from zRamBaseBank (two banks each) and steps the script on.
; HOW: The reads are hardware (Scene0ELoadBanksHw: the original's four rounds of mapping two banks, the BIOS read into $A000
; and the count in zTemp00, which ends 4); the advance is the original's.
; WAITS: as Scene5CCommandLoadBanks.
; Entry, exit: as Scene5CCommandLoadBanks.
Scene0ECommandLoadBanks:
.a8
.i8
    CALL Scene0ELoadBanksHw
    lda #$04
    sta <zTemp00
    jmp Scene0EScriptAdvanceIn

; @original Scene0EObjectsStep 6B:8207
; WHAT IT DOES: As Scene5CObjectsStep (25D3:1F5), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CObjectsStep.
; Entry, exit: as Scene5CObjectsStep.
Scene0EObjectsStep:
.a8
.i8
    ldx #$00
@t8208:
    lda OBJ_KIND,x
    beq @at0
    jsr Scene0EDispatchKind
@at0:
    inx
    cpx #$58
    bne @t8208
    rts

; @original Scene0EDispatchKind 6B:8216
; WHAT IT DOES: As Scene5CDispatchKind (25D3:204), at this overlay's place in the shared engine.
; HOW: The shared body of scene_engine.c with this overlay's shift ($12).
; WAITS: as Scene5CDispatchKind.
; The handler address is one table word copied to zTemp00-01 by 16-bit load and store (A, N, Z differ; JMP).
; Entry, exit: as Scene5CDispatchKind.
Scene0EDispatchKind:
.a8
.i8
    dec a
    asl a
    tay
    rep #$20
.a16
    lda Scene0EKinds,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original Scene0ERiseScroll 6B:8236
; WHAT IT DOES: Waits a frame, then scrolls: X low up one and Y (16.8) up half a dot a frame until X low wraps.
; HOW: INC; ADC of $80 to the Y fraction and 0 to Y low.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0ERiseScroll:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    inc OBJ_STATE,x
@t823E:
    rts
@at0:
    dec a
    bne @t823E
    inc ScrollX
    lda #$80
    clc
    adc ScrollYFrac
    sta ScrollYFrac
    lda #$00
    adc ScrollY
    sta ScrollY
    lda ScrollX
    inc a
    bne @t823E
    inc OBJ_STATE,x
    rts

; @original Scene0EStepsA 6B:825F
; WHAT IT DOES: Goes to the step its state names.
; HOW: The state doubled indexes the table; the word through zTemp00 and zTemp01.
; WAITS: no.
; The step's address is one table word copied to zTemp00-01 by 16-bit load and store (JMP).
; Entry: X the object. Exit: as the last test or store left them.
Scene0EStepsA:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda Scene0EJumpTableA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original Scene0EPieceStart 6B:8277
; WHAT IT DOES: Sets the work count $50 and goes on.
; HOW: Two stores.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0EPieceStart:
.a8
.i8
    lda #$50
    sta OBJ_FLASH_FRAMES,x
Scene0EPieceStartNext:
    inc OBJ_STATE,x
    rts

; @original Scene0EPieceSwingA 6B:8280
; WHAT IT DOES: Counts down; above the limit the two pieces swing on a sine and move apart.
; HOW: DEC work_d; ScaleBySine of 2 by the count times 8 plus $C0; Y places; X of object 0 up, object 1 down.
; WAITS: no.
; OBJ_X (slot 0) is counted up as one word (INC; N, Z differ and are not read: the DEC after sets them); the low bytes of OBJ_Y and OBJ_X+2 are set and counted alone: 8-bit.
; Entry: X the object. Exit: as the last test or store left them.
Scene0EPieceSwingA:
.a8
.i8
    dec OBJ_FLASH_FRAMES,x
    lda OBJ_FLASH_FRAMES,x
    cmp #$FF
    beq Scene0EPieceStartNext
    cmp #$10
    bcc @at0
    lda #$02
    sta <zTemp00
    stz <zTemp01
    lda OBJ_FLASH_FRAMES,x
    asl a
    asl a
    asl a
    clc
    adc #$C0
    CALL VecScaleBySine
    lda #$43
    clc
    adc <SpriteFlipMask
    sta OBJ_Y
    clc
    adc #$28
    sta OBJ_Y+2
    rep #$20
.a16
    inc OBJ_X
    sep #$20
.a8
@at0:
    dec OBJ_X+2
; @entry Scene0EPieceSwingAEnd 6B:82B9
Scene0EPieceSwingAEnd:
.a8
.i8
    rts

; @original Scene0EStepsB 6B:82BA
; WHAT IT DOES: Goes to the step its state names.
; HOW: The state doubled indexes the table; the word through zTemp00 and zTemp01.
; WAITS: no.
; The step's address is one table word copied to zTemp00-01 by 16-bit load and store (JMP).
; Entry: X the object. Exit: as the last test or store left them.
Scene0EStepsB:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda Scene0EJumpTableB,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original Scene0EPieceStartB 6B:82D2
; WHAT IT DOES: Sets the work count $60 and goes on.
; HOW: Two stores.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0EPieceStartB:
.a8
.i8
    lda #$60
    sta OBJ_FLASH_FRAMES,x
Scene0EPieceStartBNext:
    inc OBJ_STATE,x
    rts

; @original Scene0EPieceSwingB 6B:82DB
; WHAT IT DOES: Counts down; above the limit the two pieces swing on a sine and move apart.
; HOW: DEC work_d; ScaleBySine of 2 by the count times 8 plus $C0; Y places; X of object 0 up, object 1 down.
; WAITS: no.
; OBJ_X (slot 0) is counted up as one word (INC; N, Z differ and are not read: the DEC after sets them); the low bytes of OBJ_Y and OBJ_X+2 are set and counted alone: 8-bit.
; Entry: X the object. Exit: as the last test or store left them.
Scene0EPieceSwingB:
.a8
.i8
    dec OBJ_FLASH_FRAMES,x
    lda OBJ_FLASH_FRAMES,x
    cmp #$FF
    beq Scene0EPieceStartBNext
    cmp #$08
    bcc @at0
    lda #$02
    sta <zTemp00
    stz <zTemp01
    lda OBJ_FLASH_FRAMES,x
    asl a
    asl a
    asl a
    clc
    adc #$C0
    CALL VecScaleBySine
    lda #$53
    clc
    adc <SpriteFlipMask
    sta OBJ_Y
    sta OBJ_Y+2
    rep #$20
.a16
    inc OBJ_X
    sep #$20
.a8
@at0:
    dec OBJ_X+2
; @entry Scene0EPieceSwingBEnd 6B:8311
Scene0EPieceSwingBEnd:
.a8
.i8
    rts

; @original Scene0EBandsA 6B:8312
; WHAT IT DOES: Starts raster effect $13, then after a count pulls two raster bands apart by half a dot a frame until the lower reaches $BF.
; HOW: State 0 sets up; state 1 counts work_d and work_e; state 2 the 16.8 band scrolls.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0EBandsA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$13
    sta <zRasterEffect
    inc ScrollY+1
    lda #$47
    sta ScrollY+10
    lda #$97
    sta ScrollY+12
    inc ScrollX+5
    lda #$00
    sta OBJ_FLYER_WAIT,x
    lda #$FF
    sta OBJ_FLASH_FRAMES,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    dec OBJ_FLASH_FRAMES,x
    bne @at2
    dec OBJ_FLYER_WAIT,x
    bpl @at2
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    bne @at2
    lda ScrollY+10
    cmp #$2F
    beq @at3
    lda ScrollYFrac+5
    sec
    sbc #$80
    sta ScrollYFrac+5
    lda ScrollY+10
    sbc #$00
    sta ScrollY+10
@at3:
    lda ScrollYFrac+6
    clc
    adc #$80
    sta ScrollYFrac+6
    lda ScrollY+12
    adc #$00
    sta ScrollY+12
    cmp #$BF
    bne @at2
    inc OBJ_STATE,x
@at2:
    rts

; @original Scene0EBandsB 6B:837E
; WHAT IT DOES: As Scene0EBandsA with other starts and ends ($27, $C7) and a count of $170.
; HOW: As Scene0EBandsA.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0EBandsB:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$13
    sta <zRasterEffect
    inc ScrollY+1
    lda #$3F
    sta ScrollY+10
    lda #$8F
    sta ScrollY+12
    inc ScrollX+5
    lda #$01
    sta OBJ_FLYER_WAIT,x
    lda #$70
    sta OBJ_FLASH_FRAMES,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @t83B6
    dec OBJ_FLASH_FRAMES,x
    bne @t83E9
    dec OBJ_FLYER_WAIT,x
    bpl @t83E9
    inc OBJ_STATE,x
    rts
@t83B6:
    dec a
    bne @t83E9
    lda ScrollY+10
    cmp #$27
    beq @at1
    lda ScrollYFrac+5
    sec
    sbc #$80
    sta ScrollYFrac+5
    lda ScrollY+10
    sbc #$00
    sta ScrollY+10
@at1:
    lda ScrollYFrac+6
    clc
    adc #$80
    sta ScrollYFrac+6
    lda ScrollY+12
    adc #$00
    sta ScrollY+12
    cmp #$C7
    bne @t83E9
    inc OBJ_STATE,x
@t83E9:
    rts

; @original Scene0EPlayListOnce 6B:83F4
; WHAT IT DOES: Plays the start argument's frame list once.
; HOW: ScenePlayListOnce with this overlay's lists.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0EPlayListOnce:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda OBJ_START_ARG,x
    jsr Scene0EFrameList
    bne @at0
    lda OBJ_START_ARG,x
    bmi @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original Scene0ESlideForCount 6B:840A
; WHAT IT DOES: As the $5C overlay's slide, with this overlay's speed tables.
; HOW: SceneSlide. The velocity words are reached by the slot doubled in X (pushed first, pulled back).
; WAITS: no.
; OBJ_VX and OBJ_VY are each made from the two byte tables (high byte by XBA) and stored by one 16-bit store (X doubled, pushed and pulled back).
; Entry: X the object. Exit: as the last test or store left them.
Scene0ESlideForCount:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    ldy OBJ_START_ARG,x
    phx
    txa
    asl a
    tax
    lda Scene0ESpeedsXHi,y
    xba
    lda Scene0ESpeedsXLo,y
    rep #$20
.a16
    sta OBJ_VX,x
    sep #$20
.a8
    lda Scene0ESpeedsYHi,y
    xba
    lda Scene0ESpeedsYLo,y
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

; @original Scene0EFrameList 6B:844E
; WHAT IT DOES: Steps an object through the frame list this overlay's table names for A.
; HOW: ObjectFrameListAt.
; WAITS: no.
; The list pointer is one table word copied to zTemp10-11 by 16-bit load and store (the callee sets A and the flags).
; Entry: A the list, X the object. Exit: as StepObjectFrames.
Scene0EFrameList:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda Scene0EFrameLists,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original Scene0EStep 6B:8000
; WHAT IT DOES: One call of the scene's mode: the handler of the sub-mode zGameSubMode names in the table at $8007 (0 begins the scene,
; EndingBegin1E61 of ending.s; 1 runs a frame of it).
; HOW: The sub-mode doubled indexes the table of native addresses (Scene0ESteps8007); the jump is through it with X the doubled mode, as the original.
; Entry: nothing. Exit: as the handler leaves them.
Scene0EStep:
.a8
.i8
    lda <zGameSubMode
    asl a
    tax
    jmp (Scene0ESteps8007,x)

; @disc load scene 15
; @disc code Scene0ESteps8007 6B:8007 2 pick=800B:EndingBegin1E61,8031:Scene0EFrame
; @disc bytes Scene0ECommandLengths 6B:8042 17
; @disc code Scene0ECommands 6B:807D 17 pick=80B7:Scene0ECommandStartListAndClear,80D2:Scene0ECommandStartScript1,807A:Scene0ECommandEnd,80FA:Scene0ECommandPlaceKind,8123:Scene0ECommandPlaceFrame,80EA:Scene0ECommandPlayAdpcm,80DA:Scene0ECommandStartScript2,80E2:Scene0ECommandStartScript3,80F2:Scene0ECommandCdPlay,8184:Scene0ECommandPlaceTitleObjectA,81AB:Scene0ECommandPlaceTitleObjectB,809F:Scene0ECommandSubModeTwo,80CB:Scene0ECommandStartList,8109:Scene0ECommandPlaceNext,8138:Scene0ECommandPlaceTimed,81D2:Scene0ECommandLoadBanks,80A5:Scene0ECommandSetScroll
; @disc code Scene0EKinds 6B:8226 8 pick=83F4:Scene0EPlayListOnce,840A:Scene0ESlideForCount,837E:Scene0EBandsB,8312:Scene0EBandsA,82BA:Scene0EStepsB,8236:Scene0ERiseScroll,825F:Scene0EStepsA
; @disc code Scene0EJumpTableA 6B:8271 3 pick=8277:Scene0EPieceStart,8280:Scene0EPieceSwingA,82B9:Scene0EPieceSwingAEnd
; @disc code Scene0EJumpTableB 6B:82CC 3 pick=82D2:Scene0EPieceStartB,82DB:Scene0EPieceSwingB,8311:Scene0EPieceSwingBEnd
; @disc bytes Scene0ESpeedsXLo 6B:843A 5
; @disc bytes Scene0ESpeedsXHi 6B:843F 5
; @disc bytes Scene0ESpeedsYLo 6B:8444 5
; @disc bytes Scene0ESpeedsYHi 6B:8449 5
; @disc ptrs Scene0EFrameLists 6B:845D 23
; @disc bytes Scene0EFrameListData 6B:848B 145
