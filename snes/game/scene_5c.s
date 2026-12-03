; The scene overlay of scene $5C (disc scene 93, 6B:8000 at sector 25D3): asm/rondo/menu/scene_5c.s converted for the SA-1: the step, the begin, the
; script step and its commands, the objects' step by kind, the scene's own objects (the first object's attribute, the scroll
; up, the five drifting objects), the slide and the frame lists. Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head.
;
; The script (Scene5CScript) and the tables are this file's data from the disc (`@disc` lines at the end); zScriptPtr is a
; pointer into this file's bank, read here with the data bank this file's. An object's position words are reached by constant
; offsets (slot * 2, the low byte first) or by the slot doubled. Overlay routines the listing has no header for are written
; here with `@entry` lines (Scene5CWaitTick, Scene5CCommandEnd). The disc reads are hardware (hw/scene_5c.txt).

.p816
.include "state.inc"
.include "huc.inc"

.export Scene5CStep, Scene5CBegin, Scene5CFrame, Scene5CScriptAdvance, Scene5CScriptStep, Scene5CCommandSubModeTwo
.export Scene5CCommandSetScroll, Scene5CCommandStartListAndClear, Scene5CCommandStartList, Scene5CCommandStartScript1
.export Scene5CCommandStartScript2, Scene5CCommandStartScript3, Scene5CCommandPlayAdpcm, Scene5CCommandCdPlay
.export Scene5CCommandPlaceKind, Scene5CCommandPlaceNext, Scene5CCommandPlaceFrame, Scene5CCommandPlaceTimed
.export Scene5CClearObjects, Scene5CPlaceObject, Scene5CCommandPlaceTitleObjectA, Scene5CCommandPlaceTitleObjectB
.export Scene5CCommandLoadBanks, Scene5CObjectsStep, Scene5CDispatchKind, Scene5CShowFirstObject, Scene5CScrollUpAndClear
.export Scene5CDriftFiveObjects, Scene5CPlayListOnce, Scene5CSlideForCount, Scene5CFrameList

.segment "CODE"
.a8
.i8

; @original Scene5CStep 6B:8000
; WHAT IT DOES: One call of the scene: the handler of the sub-mode in the table at $8007 (0 begins, 1 runs a frame).
; HOW: zGameSubMode doubled indexes the table and is jumped through.
; WAITS: yes, through Scene5CBegin.
; Entry: nothing. Exit: as the handler leaves them.
Scene5CStep:
    .a8
    .i8
    lda <zGameSubMode
    asl a
    tax
    jmp (Scene5CSteps,x)

; @original Scene5CBegin 6B:800B
; WHAT IT DOES: Starts the scene: the game state wiped, the script from $838D, its frame counter $FFFF, the state goes on.
; HOW: As EndingBegin, with this scene's script.
; WAITS: yes, through ResetGameState (the vertical blank).
; Entry: X the doubled sub-mode and Y kept. Exit: A $FF, X 0, Y $FF, N and Z from the new state; C kept.
Scene5CBegin:
    .a8
    .i8
    CALL VecResetGameState
    lda #<Scene5CScript
    sta <zScriptPtr
    lda #>Scene5CScript
    sta <zScriptPtrHi
    lda #$FF
    sta <zWaitTimer3
    sta <zWaitTimer4
    inc <zGameSubMode
    rts

; @original Scene5CFrame 6B:801F
; WHAT IT DOES: One frame of the scene: the frame counted, the script's command run if due, every object run.
; HOW: Scene5CFrameTick (the bytes of EndingFrameTick), Scene5CScriptStep, Scene5CObjectsStep.
; WAITS: no.
; Entry: nothing. Exit: as Scene5CObjectsStep.
Scene5CFrame:
    .a8
    .i8
    jsr Scene5CWaitTick
    jsr Scene5CScriptStep
    jsr Scene5CObjectsStep
Scene5CFrameEnd:
    rts

; @entry Scene5CWaitTick 6B:8029
; WHAT IT DOES: Counts the script's frame counter (zWaitTimer3 and zWaitTimer4, a word) up by one (the original's Scene5CFrameTick, with
; the bytes of EndingFrameTick).
; HOW: Two increments with the carry on by a test of zero.
; Entry: nothing. Exit: N and Z from the byte last incremented; A, X, Y and C kept.
Scene5CWaitTick:
    .a8
    .i8
    inc <zWaitTimer3
    bne @done
    inc <zWaitTimer4
@done:
    rts

; @original Scene5CScriptAdvance 6B:8041
; WHAT IT DOES: Steps the script past its command and runs on into Scene5CScriptStep.
; HOW: The command's length from $8030 added to the pointer.
; WAITS: no.
; Entry: nothing. Exit: as Scene5CScriptStep, X the command stepped past when it left X alone.
Scene5CScriptAdvance:
    .a8
    .i8
    lda (<zScriptPtr)
    tax
    lda Scene5CCommandLengths,x
    clc
    adc <zScriptPtr
    sta <zScriptPtr
    bcc Scene5CScriptStep
    inc <zScriptPtrHi

; @original Scene5CScriptStep 6B:8050
; WHAT IT DOES: Runs the script's command when its two time bytes equal the frame counter.
; HOW: The times compared; the command doubled indexes the table at $806B, entered with X the index and Y 3.
; WAITS: no.
; Entry: nothing. Exit: a time byte differs: that byte, N, Z and C from comparing it, Y 1 or 2, X kept; else as the command.
Scene5CScriptStep:
    .a8
    .i8
    ldy #$01
    lda (<zScriptPtr),y
    cmp <zWaitTimer3
    bne Scene5CFrameEnd
    iny
    lda (<zScriptPtr),y
    cmp <zWaitTimer4
    bne Scene5CFrameEnd
    lda (<zScriptPtr)
    asl a
    tax
    ldy #$03
    jmp (Scene5CCommands,x)
; @entry Scene5CCommandEnd 6B:8068
Scene5CCommandEnd:
    .a8
    .i8
    dec <zModeDone
    rts

; @original Scene5CCommandSubModeTwo 6B:808D
; WHAT IT DOES: A script command: sub-mode 2.
; HOW: LDA #2, STA zGameSubMode.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandSubModeTwo:
    .a8
    .i8
    lda #$02
    sta <zGameSubMode
    bra Scene5CScriptAdvance

; @original Scene5CCommandSetScroll 6B:8093
; WHAT IT DOES: A script command: sets the scroll's high bytes from the operand's two nibbles.
; HOW: The high nibble to ScrollXHi, the low to ScrollYHi, with PHA and PLA.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandSetScroll:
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
    bra Scene5CScriptAdvance

; @original Scene5CCommandStartListAndClear 6B:80A5
; WHAT IT DOES: A script command: starts the operand's list, clears the screen's state, the object slots and the scroll block.
; HOW: StartListChannel0Kind2, ClearScreenState, Scene5CClearObjects, a TAI to $3E00.
; The original's block fill of $EE zeros from ScrollXFrac is SceneClearScrollBlock (scene_copies.s), the camera's scroll bytes
; where the port keeps them.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandStartListAndClear:
    .a8
    .i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    CALL VecClearScreenState
    jsr Scene5CClearObjects
    CALL SceneClearScrollBlock
    bra Scene5CScriptAdvance

; @original Scene5CCommandStartList 6B:80B9
; WHAT IT DOES: A script command: starts list channel 0 with the operand's list.
; HOW: StartListChannel0Kind2.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandStartList:
    .a8
    .i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    bra Scene5CScriptAdvance

; @original Scene5CCommandStartScript1 6B:80C0
; WHAT IT DOES: A script command: starts script slot 0 as kind 1 with the operand's script.
; HOW: StartScriptSlot0Kind1.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandStartScript1:
    .a8
    .i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind1
    jmp Scene5CScriptAdvance

; @original Scene5CCommandStartScript2 6B:80C8
; WHAT IT DOES: A script command: starts script slot 0 as kind 2 with the operand's script.
; HOW: StartScriptSlot0Kind2.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandStartScript2:
    .a8
    .i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind2
    jmp Scene5CScriptAdvance

; @original Scene5CCommandStartScript3 6B:80D0
; WHAT IT DOES: A script command: starts script slot 0 as kind 3 with the operand's script.
; HOW: StartScriptSlot0Kind3.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandStartScript3:
    .a8
    .i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind3
    jmp Scene5CScriptAdvance

; @original Scene5CCommandPlayAdpcm 6B:80D8
; WHAT IT DOES: A script command: plays the operand's sound from the disc as ADPCM.
; HOW: AdpcmPlayFromDisc.
; WAITS: yes, on the drive and the ADPCM.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandPlayAdpcm:
    .a8
    .i8
    lda (<zScriptPtr),y
    CALL VecAdpcmPlayFromDisc
    jmp Scene5CScriptAdvance

; @original Scene5CCommandCdPlay 6B:80E0
; WHAT IT DOES: A script command: plays the operand's CD track once.
; HOW: CdPlayOnce.
; WAITS: yes, on the drive.
; Entry: from Scene5CScriptStep, X the doubled command, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandCdPlay:
    .a8
    .i8
    lda (<zScriptPtr),y
    CALL VecCdPlayOnce
    jmp Scene5CScriptAdvance

; @original Scene5CCommandPlaceKind 6B:80E8
; WHAT IT DOES: A script command: places an object and sets its kind.
; HOW: Scene5CPlaceObject, then the operand bytes.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandPlaceKind:
    .a8
    .i8
    lda (<zScriptPtr),y
    tax
    jsr Scene5CPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_KIND,x
    jmp Scene5CScriptAdvance

; @original Scene5CCommandPlaceNext 6B:80F7
; WHAT IT DOES: A script command: places an object, sets its start argument and picture set, and its kind 2.
; HOW: Scene5CPlaceObject, then the operand bytes.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandPlaceNext:
    .a8
    .i8
    lda (<zScriptPtr),y
    tax
    jsr Scene5CPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    lda #$02
    sta OBJ_KIND,x
    jmp Scene5CScriptAdvance

; @original Scene5CCommandPlaceFrame 6B:8111
; WHAT IT DOES: A script command: places an object and sets its frame and picture set.
; HOW: Scene5CPlaceObject, then the operand bytes.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandPlaceFrame:
    .a8
    .i8
    lda (<zScriptPtr),y
    tax
    jsr Scene5CPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_FRAME,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    jmp Scene5CScriptAdvance

; @original Scene5CCommandPlaceTimed 6B:8126
; WHAT IT DOES: A script command: places an object, sets its frame, picture set, start argument and work byte D, and its kind 3.
; HOW: Scene5CPlaceObject, then the operand bytes.
; WAITS: no.
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandPlaceTimed:
    .a8
    .i8
    lda (<zScriptPtr),y
    tax
    jsr Scene5CPlaceObject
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
    jmp Scene5CScriptAdvance

; @original Scene5CClearObjects 6B:814C
; WHAT IT DOES: Empties all 88 object slots.
; HOW: A loop of ClearObject.
; WAITS: no.
; Entry: nothing. Exit: X $58, C and Z set, N clear; A and Y kept.
Scene5CClearObjects:
    .a8
    .i8
    ldx #$00
@at0:
    CALL VecClearObject
    inx
    cpx #$58
    bne @at0
    rts

; @original Scene5CPlaceObject 6B:8156
; WHAT IT DOES: Empties an object and gives it the place four script bytes name.
; HOW: ClearObject; X low and high, Y low and high from the bytes at Y plus 1 to 4. The position words are reached by the slot doubled 16-bit runs (rep #$20 / sep #$20): OBJ_X, OBJ_Y.
; (pushed first, with the flags the clear left, which are given back); N and Z are set from the last byte at the end.
; Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
Scene5CPlaceObject:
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
    lda (<zScriptPtr),y         ; the script's X word
    sta OBJ_X,x
    iny
    iny
    lda (<zScriptPtr),y         ; the script's Y word
    sta OBJ_Y,x
    sep #$20
    .a8
    iny
    xba                         ; A the last byte read (the high byte), as the original
    plx
    plp
    ora #$00
    rts

; @original Scene5CCommandPlaceTitleObjectA 6B:8172
; WHAT IT DOES: A script command: object $2E with four operands and its Y at $C8.
; HOW: ClearObject, one added to the kind, four operands.
; WAITS: no.
; The slot is $2E, so the Y word's low byte is OBJ_Y+$5C (the slot doubled).
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandPlaceTitleObjectA:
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
    sta OBJ_TALLY_WAIT,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_TALLY_STEP,x
    lda #$C8
    sta OBJ_Y+$5C
    jmp Scene5CScriptAdvance

; @original Scene5CCommandPlaceTitleObjectB 6B:8199
; WHAT IT DOES: A script command: object $2F with four operands and its Y at $D8.
; HOW: ClearObject, one added to the kind, four operands.
; WAITS: no.
; The slot is $2F, so the Y word's low byte is OBJ_Y+$5E (the slot doubled).
; Entry: from Scene5CScriptStep, Y 3. Exit: as Scene5CScriptAdvance.
Scene5CCommandPlaceTitleObjectB:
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
    sta OBJ_TALLY_WAIT,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_TALLY_STEP,x
    lda #$D8
    sta OBJ_Y+$5E
    jmp Scene5CScriptAdvance

; @original Scene5CCommandLoadBanks 6B:81C0
; WHAT IT DOES: As Scene5CCommandLoadBanks (25D3:1C0), at this overlay's place in the shared engine: reads four 16 KB blocks
; from the disc into the RAM banks $10 on from zRamBaseBank (two banks each) and steps the script on.
; HOW: The reads are hardware (Scene5CLoadBanksHw: the original's four rounds of mapping two banks, the BIOS read into $A000
; and the count in zTemp00, which ends 4); the advance is the original's.
; WAITS: as Scene5CCommandLoadBanks.
; Entry, exit: as Scene5CCommandLoadBanks.
Scene5CCommandLoadBanks:
    .a8
    .i8
    CALL Scene5CLoadBanksHw
    lda #$04
    sta <zTemp00
    jmp Scene5CScriptAdvance

; @original Scene5CObjectsStep 6B:81F5
; WHAT IT DOES: Runs every object with a kind.
; HOW: A loop over the 88 slots through Scene5CDispatchKind.
; WAITS: no.
; Entry: nothing. Exit: X $58, Z and C set; A the last kind or what its handler left; Y and V as the last handler left them.
Scene5CObjectsStep:
    .a8
    .i8
    ldx #$00
@at1:
    lda OBJ_KIND,x
    beq @at0
    jsr Scene5CDispatchKind
@at0:
    inx
    cpx #$58
    bne @at1
    rts

; @original Scene5CDispatchKind 6B:8204
; WHAT IT DOES: Sends an object to the handler its kind names: the table at $8214, kind 1 first.
; HOW: Kind less one doubled; the word through zTemp00 and zTemp01. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; WAITS: no.
; Entry: A the kind, X the object. Exit: as the handler leaves them.
Scene5CDispatchKind:
    .a8
    .i8
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda Scene5CKinds,y
    sta <zTemp00
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original left them
    jmp (zTemp00)

; @original Scene5CShowFirstObject 6B:8220
; WHAT IT DOES: Gives object 0 attribute $10.
; HOW: One store.
; WAITS: no.
; Entry: X the object. Exit: A $10, N and Z from it; X, Y and C kept.
Scene5CShowFirstObject:
    .a8
    .i8
    lda #$10
    sta OBJ_SPRITE_ATTR
    rts

; @original Scene5CScrollUpAndClear 6B:8226
; WHAT IT DOES: Scrolls the screen's X by eight a frame for 32 frames, then puts the scroll's high byte back and clears the object.
; HOW: OBJ->state; ScrollXLo; work_d counted down; ClearObject as a tail jump.
; WAITS: no.
; Entry: X the object. Exit: as the last test left them.
Scene5CScrollUpAndClear:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    lda #$20
    sta OBJ_FLASH_FRAMES,x
    inc OBJ_STATE,x
    rts
@at0:
    lda ScrollX
    clc
    adc #$08
    sta ScrollX
    dec OBJ_FLASH_FRAMES,x
    beq @at1
    rts
@at1:
    stz ScrollX+1
    JUMP VecClearObject

; @original Scene5CDriftFiveObjects 6B:8249
; WHAT IT DOES: Drifts objects 0 to 3 and 15 left at a quarter dot over a scrolling screen for 96 frames, then puts the scroll back and clears itself.
; HOW: OBJ->state; ScrollXLo; the five slots from $8284 given their X speed and moved by ApplyVelocityX; work_d. 16-bit runs (rep #$20 / sep #$20): OBJ_VX.
; The velocity word of each drifting slot is reached by the slot doubled in X (pushed first, pulled back).
; WAITS: no.
; Entry: X the object. Exit: as the last test left them.
Scene5CDriftFiveObjects:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    lda #$A0
    sta ScrollX
    lda #$60
    sta OBJ_FLASH_FRAMES,x
    inc OBJ_STATE,x
    rts
@at0:
    inc ScrollX
    phx
    ldy #$00
@at1:
    lda Scene5CDrifters,y
    tax
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FFA0
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityX
    iny
    cpy #$05
    bne @at1
    plx
    dec OBJ_FLASH_FRAMES,x
    beq @at2
    rts
@at2:
    stz ScrollX+1
    JUMP VecClearObject

; @original Scene5CPlayListOnce 6B:8293
; WHAT IT DOES: Plays the object's start argument's frame list until it ends, then moves it on a state unless the argument is negative.
; HOW: As PlayFrameListOnce, with this overlay's lists.
; WAITS: no.
; Entry: X the object. Exit: as the last test left them.
Scene5CPlayListOnce:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    lda OBJ_START_ARG,x
    jsr Scene5CFrameList
    bne @at0
    lda OBJ_START_ARG,x
    bmi @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original Scene5CSlideForCount 6B:82A9
; WHAT IT DOES: As SlideForCount, with the speeds from this overlay's four tables by the start argument.
; HOW: OBJ->state; tables at $82D9, $82DE, $82E3, $82E8; ApplyVelocity; work_d. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; The velocity words are reached by the slot doubled in X (pushed first, pulled back).
; WAITS: no.
; Entry: X the object. Exit: as the last test left them.
Scene5CSlideForCount:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    ldy OBJ_START_ARG,x
    phx
    txa
    asl a
    tax
    lda Scene5CSpeedsXH,y       ; each speed word is made from its table's two bytes (high byte in B)
    xba
    lda Scene5CSpeedsXL,y
    rep #$20
    .a16
    sta OBJ_VX,x
    sep #$20
    .a8
    lda Scene5CSpeedsYH,y
    xba
    lda Scene5CSpeedsYL,y
    rep #$20
    .a16
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
@at1:
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @t82D8
    CALL VecApplyVelocity
    dec OBJ_FLASH_FRAMES,x
    beq @at1
@t82D8:
    rts

; @original Scene5CFrameList 6B:82ED
; WHAT IT DOES: Steps an object through the frame list the table at $82FC names for A.
; HOW: As ObjectFrameList with this table. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; WAITS: no.
; Entry: A the list, X the object. Exit: as StepObjectFrames.
Scene5CFrameList:
    .a8
    .i8
    asl a
    tay
    rep #$20
    .a16
    lda Scene5CFrameLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @disc load scene 0x5D
; @disc code Scene5CSteps 6B:8007 2 pick=800B:Scene5CBegin,801F:Scene5CFrame
; @disc bytes Scene5CCommandLengths 6B:8030 17
; @disc code Scene5CCommands 6B:806B 17 pick=80A5:Scene5CCommandStartListAndClear,80C0:Scene5CCommandStartScript1,8068:Scene5CCommandEnd,80E8:Scene5CCommandPlaceKind,8111:Scene5CCommandPlaceFrame,80D8:Scene5CCommandPlayAdpcm,80C8:Scene5CCommandStartScript2,80D0:Scene5CCommandStartScript3,80E0:Scene5CCommandCdPlay,8172:Scene5CCommandPlaceTitleObjectA,8199:Scene5CCommandPlaceTitleObjectB,808D:Scene5CCommandSubModeTwo,80B9:Scene5CCommandStartList,80F7:Scene5CCommandPlaceNext,8126:Scene5CCommandPlaceTimed,81C0:Scene5CCommandLoadBanks,8093:Scene5CCommandSetScroll
; @disc code Scene5CKinds 6B:8214 6 pick=8293:Scene5CPlayListOnce,82A9:Scene5CSlideForCount,8249:Scene5CDriftFiveObjects,8226:Scene5CScrollUpAndClear,8220:Scene5CShowFirstObject
; @disc bytes Scene5CDrifters 6B:8284 5
; @disc bytes Scene5CSpeedsXL 6B:82D9 5
; @disc bytes Scene5CSpeedsXH 6B:82DE 5
; @disc bytes Scene5CSpeedsYL 6B:82E3 5
; @disc bytes Scene5CSpeedsYH 6B:82E8 5
; @disc ptrs Scene5CFrameLists 6B:82FC 11
; @disc bytes Scene5CFrameListData 6B:8312 123
; @disc bytes Scene5CScript 6B:838D 854
