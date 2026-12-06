; The scene overlay's palette effect list: asm/rondo/menu/ending.s's EndingEffectList converted for the SA-1 (the
; copy Stage 0 runs, at 6C:82E9, in the overlay of sector $0251: its tables are at $89C3 and $9400, not the
; addresses the filed text has). The lists and the tables of pointers to them are from the disc (gamedata.py,
; ENDING), with the pointers turned into the port's own addresses. The routine it calls to load a palette
; (LoadPackedPalette) is the VCE's: hardware, pending. Conventions: snes/game/player_input.s's head.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export EndingEffectList
.export EndingStep, EndingBegin, EndingFrame, EndingFrameTick, EndingScriptAdvance, EndingScriptStep, EndingModeDoneBack
.export EndingCommandStartList, EndingCommandStartScript1, EndingCommandStartScript2, EndingCommandCdPlay
.export EndingCommandPlaceKind, EndingCommandPlaceNext, EndingCommandPlaceFrame, EndingCommandPlaceTimed
.export EndingClearObjects, EndingPlaceObject, EndingCommandLoadBanks, EndingObjectsStep, EndingDispatchKind
.export EndingCreditScrollStart, EndingFallingPiece, EndingClearAfterScrollX, EndingClearAfterScrollY, EndingPieceSpawn
.export EndingAimAtPlace, EndingScrollPull, EndingScrollRunUp, EndingPlayList10, EndingScrollWindowSteps
.export EndingScrollWindowA, EndingScrollWindowB, EndingPlayList0F, EndingRiseToY40, EndingPlayList0EThenClear
.export EndingScrollWindowHold, EndingStartList3, EndingStartScript18, EndingScrollSlide, EndingSplitScrolls
.export EndingScrollsOn, EndingNothing, EndingHoldTimer, EndingScrollSteps, EndingScrollBack8, EndingScrollRight6
.export EndingScrollDown, EndingScrollUp, EndingRiseFrame31, EndingRiseFrame32A, EndingRiseWithList, EndingRiseFrame32B
.export EndingHoldThenScript19, EndingLinkAnimationA, EndingLinkAnimationB, EndingScrollSqueeze, EndingScrollSlots
.export EndingDropAndBounce, EndingWaitForList, EndingFlyOff, EndingFrameList, EndingEffectEntry, EndingEffectStep
.export EndingEffectDispatch, EndingEffectFade, EndingBegin1E61, EndingCommandSubModeTwo, EndingCommandStartListOnly
.export EndingCommandStartScript3, EndingCommandSkip, EndingCommandPlaceTitleObjectA, EndingCommandPlaceTitleObjectB
.export EndingScrollByState
.import LoadPackedPalette
.import EndingEffectNegLists, EndingEffectPosPointer, EndingEffectListData, EndingEffectPosData

.segment "CODE"
.a8
.i8

; @original EndingEffectList 6C:82E9
; @proof pointer zTemp00 EndingEffectListData
; @proof pointer zTemp00 EndingEffectPosData
; WHAT IT DOES: A palette effect that plays a list of palette loads: once its timer has run down it takes the list's
; palettes one a step (each loaded by LoadPackedPalette), the timer set from the list's first byte; when the list
; ends it counts a round and starts the list again, and when the rounds the list names have been played it gives the
; slot back.
; HOW: The slot's fields (ScriptSlot*); the list through zTemp00 (for a negative list number from the 21 pointers of
; EndingEffectNegLists, else through the word EndingEffectPosPointer, the overlay's $9400, to the table of the
; positive numbers). The original puts that word in zBiosAl-Ah and reads the table through them; those bytes are
; the BIOS's argument bytes, not state on the SNES (state.map), so the routine holds the pointer on the stack and
; reads through it with the stack-relative indirect load.
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; when finished, A the rounds
; named, N, Z and C from comparing it with the rounds played, Y 1; X kept.
EndingEffectList:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    lda ScriptSlotScript,x
    CALL StoryEffectHead        ; native: a story world's own SNES-form list for the set on screen (snes/native/story.s), X and Y kept
    bcs @disc
    jmp EndingEffectWorld
@disc:
    lda ScriptSlotScript,x      ; no world up: the stage overlay's list (gamedata.py ENDING)
    bpl @at1
    asl a
    tay
    rep #$20
.a16
    lda EndingEffectNegLists,y
    sta <zTemp00
    sep #$20
.a8
    bra @at2
@at1:
    asl a
    tay
    rep #$20
.a16
    lda EndingEffectPosPointer
    pha
    lda ($01,s),y
    sta <zTemp00
    pla
    sep #$20
.a8
@at2:
    ldy #$00                    ; the original's CLY; the load that follows sets the flags
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
@at4:
    lda ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at3
    CALL LoadPackedPalette
    inc ScriptSlotField18,x
    bra EndingEffectList
@at3:
    inc ScriptSlotField24,x
    stz ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp ScriptSlotField24,x
    bcs @at4
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts

; WHAT IT DOES: EndingEffectList's steps while a story world is up, on the world's SNES-form list (StoryEffectHead): the timer from its first byte, the rounds from its
; second, load k made by StoryPaletteLoad while word k after them is not $FFFF; the slot's fields stepped and given back as the original's (6C:82E9).
; Entry: X the slot, zTemp00-02 the list (StoryEffectHead). Exit: as EndingEffectList.
EndingEffectWorld:
.a8
.i8
    lda [<zTemp00]              ; the timer (the original's CLY / LDA (zTemp00),Y)
    sta ScriptSlotTimer,x
@load:
    lda ScriptSlotField18,x
    asl a
    clc
    adc #$02
    tay
    rep #$20
.a16
    lda [<zTemp00],y            ; load F18's run list; $FFFF the list's end (the original's entry that starts $FF)
    cmp #$FFFF
    sep #$20
.a8
    beq @round
    lda ScriptSlotScript,x
    ldy ScriptSlotField18,x
    CALL StoryPaletteLoad       ; X, Y and zTemp00-02 kept
    inc ScriptSlotField18,x
    jmp EndingEffectList
@round:
    inc ScriptSlotField24,x
    stz ScriptSlotField18,x
    ldy #$01
    lda [<zTemp00],y            ; the rounds: bit 7 for ever
    bmi @load
    and #$7F
    cmp ScriptSlotField24,x
    bcs @load
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts

; The ending scene's tables, from the disc at build time (the image of the scene at which the ending runs, scene 7: the objects at
; 6B:8000 and the palette effects at 6C:8000). The script is data the routines read through zScriptPtr, so it is in this file.
; @disc load scene 7
; @disc code EndingSteps 6B:8007 2 pick=800B:EndingBegin,801F:EndingFrame
; @disc bytes EndingCommandLengths 6B:8030 16
; @disc code EndingCommands 6B:806A 16 pick=8090:EndingCommandStartList,80AB:EndingCommandStartScript1,8067:EndingModeDoneBack,80CD:EndingCommandPlaceKind,80F6:EndingCommandPlaceFrame,80C2:EndingCommandSkip,80B2:EndingCommandStartScript2,80BA:EndingCommandStartScript3,80C5:EndingCommandCdPlay,8157:EndingCommandPlaceTitleObjectA,817E:EndingCommandPlaceTitleObjectB,808A:EndingCommandSubModeTwo,80A4:EndingCommandStartListOnly,80DC:EndingCommandPlaceNext,810B:EndingCommandPlaceTimed,81A5:EndingCommandLoadBanks
; @disc code EndingKinds 6B:81F9 32 pick=899C:EndingWaitForList,89B2:EndingFlyOff,8902:EndingDropAndBounce,8887:EndingScrollSqueeze,8853:EndingLinkAnimationA,8876:EndingLinkAnimationB,881D:EndingHoldThenScript19,8720:EndingRiseFrame31,8759:EndingRiseFrame32A,87A0:EndingRiseWithList,8405:EndingScrollRunUp,86E3:EndingScrollUp,869A:EndingScrollDown,8668:EndingScrollRight6,85FB:EndingScrollSteps,8528:EndingScrollByState,850C:EndingPlayList0EThenClear,84DE:EndingRiseToY40,84BE:EndingPlayList0F,8484:EndingScrollWindowA,8438:EndingScrollWindowSteps,8418:EndingPlayList10,84A1:EndingScrollWindowB,83CE:EndingScrollPull,836A:EndingAimAtPlace,82E8:EndingPieceSpawn,82E2:EndingClearAfterScrollY,82DC:EndingClearAfterScrollX,8298:EndingFallingPiece,8239:EndingCreditScrollStart,87D6:EndingRiseFrame32B
; @disc bytes SceneDrifters 6B:8284 20
; @disc bytes EndingFallSpeeds 6B:82D5 5
; @disc bytes SceneSpeedsXl 6B:82D9 3
; @disc bytes EndingPieceXs 6B:831C 47
; @disc bytes EndingPieceYs 6B:833B 47
; @disc code EndingScrollSteps853A 6B:853A 7 pick=8548:EndingScrollWindowHold,8565:EndingStartList3,8579:EndingStartScript18,8598:EndingScrollSlide,85BF:EndingSplitScrolls,85E2:EndingScrollsOn,85F2:EndingNothing
; @disc bytes FlyOffSpeedXLo 6B:89E2 5
; @disc bytes FlyOffSpeedXHi 6B:89E7 5
; @disc bytes FlyOffSpeedYLo 6B:89EC 5
; @disc bytes FlyOffSpeedYHi 6B:89F1 5
; @disc ptrs EndingLists 6B:8A05 17
; @disc bytes EndingListData 6B:8A27 124
; @disc bytes EndingScript 6B:8AA3 748
; (746 bytes of script, its last command the 1-byte End at $8D8C, plus the 2 bytes after it: EndingScriptStep reads every command's two time bytes,
; End's included, so End runs when the counter reaches the overlay's next bytes, $80 $0D = frame $0D80. Without them the copy's End waited for the ROM's
; next bytes and the scene never ended.)
; @disc code EffectTable 6C:82EA 7 pick=82F8:EndingEffectList,8371:EndingEffectFade


; @original EndingStep 6B:8000
; WHAT IT DOES: One call of the ending's mode: the handler of the sub-mode zGameSubMode names in the table at $8007 (0 begins the ending,
; 1 runs a frame of it).
; HOW: The sub-mode doubled indexes the table of native addresses (EndingSteps); the jump is through it with X the doubled mode.
; Entry: nothing. Exit: as the handler leaves them.
EndingStep:
.a8
.i8
    lda <zGameSubMode
    asl a
    tax
    jmp (EndingSteps,x)


; @original EndingBegin 6B:800B
; WHAT IT DOES: Starts the ending: the game state is wiped, the script is set to run from $8AA3, its frame counter to $FFFF and the
; state goes on.
; HOW: The script pointer (zScriptPtr, a word) is the address of the script in this file (EndingScript), the pointer the original wrote as $8AA3;
; it and the frame counter (zWaitTimer3/4, the word $FFFF) are one 16-bit run.
; Entry: X the doubled sub-mode and Y kept (ResetGameState saves them). Exit: A $FF, X 0, Y $FF, N and Z from the new state; C kept.
EndingBegin:
.a8
.i8
    CALL VecResetGameState
    rep #$20
.a16
    lda #.loword(EndingScript)
    sta <zScriptPtr
    lda #$FFFF
    sta <zWaitTimer3
    sep #$20
.a8
    inc <zGameSubMode
    rts


; @original EndingFrame 6B:801F
; WHAT IT DOES: One frame of the ending: the frame counted, the script's next command run if it is due, and every object run.
; HOW: As the original; the branches of EndingScriptStep to EndingFrame+9 are to its RTS.
; Entry: nothing. Exit: as EndingObjectsStep.
EndingFrame:
.a8
.i8
    jsr EndingFrameTick
    jsr EndingScriptStep
    jsr EndingObjectsStep
EndingFrame_rts:
    rts


; @original EndingFrameTick 6B:8029
; WHAT IT DOES: Counts one frame of the ending scene on its 16-bit frame counter.
; HOW: The frame counter zWaitTimer3/4 is a 16-bit word: one INC. Its only caller (EndingFrame) is followed by EndingScriptStep, which sets
; every flag it leaves, so the original's N and Z (from the byte last incremented) are read by no one.
; Entry: nothing. Exit: the counter one higher, C and the registers kept; N and Z from the word.
EndingFrameTick:
.a8
.i8
    rep #$20
.a16
    inc <zWaitTimer3
    sep #$20
.a8
    rts


; @original EndingScriptAdvance 6B:8040
; WHAT IT DOES: Steps the ending's script past the command it is at, and runs on into EndingScriptStep.
; HOW: The lengths are the table EndingCommandLengths (the original's TitleSteps+2); the pointer zScriptPtr is a 16-bit word: the length
; (unsigned) is added to it with one ADC; it runs on into EndingScriptStep. V is from the 16-bit add (the original's from the low byte's);
; nothing reads V: EndingScriptStep's loads and compares leave it, and EndingObjectsStep's handlers that follow in EndingFrame set it or ignore it.
; Entry: nothing. Exit: as EndingScriptStep, X the command stepped past (when EndingScriptStep left X alone).
EndingScriptAdvance:
.a8
.i8
    lda (<zScriptPtr)
    tax
    lda EndingCommandLengths,x
    rep #$20
.a16
    and #$00FF
    clc
    adc <zScriptPtr
    sta <zScriptPtr
    sep #$20
.a8


; @original EndingScriptStep 6B:804F
; WHAT IT DOES: Runs the ending's script command if its time has come: the two time bytes after the command byte equal the frame counter.
; HOW: The two time bytes after the command byte and the frame counter zWaitTimer3/4 are words: one 16-bit compare for equality; the command is
; jumped to through the table EndingCommands. On a difference the original's A, N, C and Y (1 or 2) differ here (A the word, Y 1); EndingFrame
; runs EndingObjectsStep right after, which sets all of them before reading any.
; Entry: nothing. Exit, the time differs: Z clear, X kept. Otherwise as the command leaves them.
EndingScriptStep:
.a8
.i8
    ldy #$01
    rep #$20
.a16
    lda (<zScriptPtr),y
    cmp <zWaitTimer3
    sep #$20
.a8
    bne EndingFrame_rts
    lda (<zScriptPtr)
    asl a
    tax
    ldy #$03
    jmp (EndingCommands,x)


; @original EndingModeDoneBack 6B:8067
; WHAT IT DOES: Takes one back off zModeDone.
; HOW: As the original.
; Entry: nothing. Exit: N and Z from the new value, C and the registers kept.
EndingModeDoneBack:
.a8
.i8
    dec <zModeDone
    rts


; @original EndingCommandStartList 6B:8090
; WHAT IT DOES: A script command: starts list channel 0 with the operand's list, clears the screen's state and all the object slots, and
; clears the scroll block again.
; HOW: The block copy of zeros over the scroll block ($EE bytes from ScrollXFrac) is a loop of STZ.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandStartList:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    CALL VecClearScreenState
    jsr EndingClearObjects
    CLEAR_ORIG_3E00_238                 ; the $EE bytes from ScrollXFrac, by the original's addresses
    jmp EndingScriptAdvance


; @original EndingCommandStartScript1 6B:80AB
; WHAT IT DOES: A script command: starts script slot 0 as kind 1 with the operand's script.
; HOW: As the original.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandStartScript1:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind1
    jmp EndingScriptAdvance


; @original EndingCommandStartScript2 6B:80B2
; WHAT IT DOES: A script command: starts script slot 0 as kind 2 with the operand's script.
; HOW: As the original.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandStartScript2:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind2
    jmp EndingScriptAdvance


; @original EndingCommandCdPlay 6B:80C5
; WHAT IT DOES: A script command: plays the CD track the operand names, once.
; HOW: The CD play is the kernel's (hardware: snes/game/hw/ending.txt).
; Entry: from EndingScriptStep, X the doubled command, Y 3. Exit: as EndingScriptAdvance.
EndingCommandCdPlay:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecCdPlayOnce
    jmp EndingScriptAdvance


; @original EndingCommandPlaceKind 6B:80CD
; WHAT IT DOES: A script command: places an object (empties it and gives it the four place bytes) and sets its kind from the byte after.
; HOW: As the original.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandPlaceKind:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr EndingPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_KIND,x
    jmp EndingScriptAdvance


; @original EndingCommandPlaceNext 6B:80DC
; WHAT IT DOES: A script command: places an object, sets its next kind and picture kind from the two bytes after, and its kind to 2.
; HOW: As the original.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandPlaceNext:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr EndingPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    lda #$02
    sta OBJ_KIND,x
    jmp EndingScriptAdvance


; @original EndingCommandPlaceFrame 6B:80F6
; WHAT IT DOES: A script command: places an object and sets its frame and picture kind from the two bytes after.
; HOW: As the original.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandPlaceFrame:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr EndingPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_FRAME,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    jmp EndingScriptAdvance


; @original EndingCommandPlaceTimed 6B:810B
; WHAT IT DOES: A script command: places an object and sets its frame, picture kind, next kind and hold from the four bytes after, and its kind to 3.
; HOW: As the original.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandPlaceTimed:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr EndingPlaceObject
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
    jmp EndingScriptAdvance


; @original EndingClearObjects 6B:8131
; WHAT IT DOES: Empties all 88 object slots.
; HOW: As the original.
; Entry: nothing. Exit: X $58, C and Z set, N clear; A and Y kept.
EndingClearObjects:
.a8
.i8
    ldx #$00
@at0:
    CALL VecClearObject
    inx
    cpx #$58
    bne @at0
    rts


; @original EndingPlaceObject 6B:813B
; WHAT IT DOES: Empties an object and gives it the place four script bytes name (the copy of ScriptPlaceObject in this overlay).
; HOW: The four bytes are two words read through the script pointer and stored to the object's X and Y words (16-bit run, the slot doubled in X,
; pushed and put back by XKEEP). The original's A (the last byte read = the Y word's high byte) and its N and Z are made again with XBA.
; Entry: X the object, Y the script byte before the four. Exit: A the last byte read, Y plus 4, N and Z from A; X and C kept.
EndingPlaceObject:
.a8
.i8
    CALL VecClearObject
    SLOT2X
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
    xba
    XKEEP
    rts


; @original EndingCommandLoadBanks 6B:81A5
; WHAT IT DOES: A script command: reads four banks of the ADPCM memory into the RAM banks at MPR5 and MPR6, one after another.
; HOW: The four loads (the banks mapped, the ADPCM read) are the hardware half EndingLoadAdpcmBank, with the number in zTemp00.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandLoadBanks:
.a8
.i8
    stz <zTemp00
@at0:
    CALL EndingLoadAdpcmBank
    inc <zTemp00
    lda <zTemp00
    cmp #$04
    bne @at0
    jmp EndingScriptAdvance


; @original EndingObjectsStep 6B:81DA
; WHAT IT DOES: Runs every object of the ending scene that has a kind: a loop over the 88 slots, each with a kind sent to its handler.
; HOW: As the original.
; Entry: nothing. Exit: X $58, N and Z clear... Z set, C set (the loop's last compare); A the last slot's kind or what its handler left;
; Y and V as the last handler left them.
EndingObjectsStep:
.a8
.i8
    ldx #$00
@at1:
    lda OBJ_KIND,x
    beq @at0
    jsr EndingDispatchKind
@at0:
    inx
    cpx #$58
    bne @at1
    rts


; @original EndingDispatchKind 6B:81E9
; WHAT IT DOES: Sends an object to the handler its kind names: the table at $81F9 holds one address per kind, kind 1 first.
; HOW: The handler word (a native address of EndingKinds) goes to zTemp00/01 in one 16-bit load and store and is jumped through; XBA makes A the
; word's high byte again (N and Z from it), as the original's last load left them.
; Entry: A the kind (not zero), X the object. Exit: as the handler leaves them.
EndingDispatchKind:
.a8
.i8
    dec a
    asl a
    tay
    rep #$20
.a16
    lda EndingKinds,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)


; @original EndingCreditScrollStart 6B:8239
; WHAT IT DOES: An object handler: every frame starts list $18 plus the frame count's two low bits on channel 7 as kind 2. In its first
; state it also starts script $1A on slot 0, holds the object 6 frames, moves the first scroll's X high byte and Y high byte and
; Y low byte, and moves on. In the next states, until state $0A, once the hold has run out it takes the first scroll's X and Y high
; bytes from a table at $8284 by state, holds 6 frames and moves on.
; HOW: The scroll bytes are the words ScrollX/ScrollY (low byte at the word, high byte the next); the branch to the label another overlay gives the CMP is to the CMP.
; Entry: X the object. Exit: as the last test left them.
EndingCreditScrollStart:
.a8
.i8
    phx
    lda <zFrameTick
    and #$03
    clc
    adc #$18
    ldx #$07
    CALL VecStartListChannelKind2
    plx
    lda OBJ_STATE,x
    bne @cmp
    phx
    lda #$1A
    CALL VecStartScriptSlot0Kind1
    plx
    lda #$06
    sta OBJ_WORK_D,x
    inc ScrollX+1
    inc ScrollY+1
    dec ScrollY
    inc OBJ_STATE,x
    rts
@cmp:
    cmp #$0A
    beq @at0
    jsr EndingHoldTimer
    lda OBJ_STATE,x
    asl a
    tay
    lda SceneDrifters,y
    sta ScrollX+1
    lda SceneDrifters+1,y
    sta ScrollY+1
    lda #$06
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts


; @original EndingFallingPiece 6B:8298
; WHAT IT DOES: An object handler of two stages: the first takes its Y speed from a table at $82D5 by its number, shows picture kind 3
; and frame $72 plus its number and moves on; after that each frame it sets flash flags from a table at $82DA by bit 2 of its number
; plus the frame count, moves, and clears the object's Y high byte to 1 once it is negative with a non-negative Y low byte.
; HOW: The speed table is EndingFallSpeeds (the original's StageSelectTexts, the address $82D5); the Y speed's high byte and the Y word's bytes are reached by the slot doubled in Y.
; Entry: X the object. Exit: as the last test left them.
EndingFallingPiece:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda EndingFallSpeeds,x
    SLOT_Y2
    sta OBJ_VY+1,y
    lda #$03
    sta OBJ_SPRITE_SET,x
    txa
    clc
    adc #$72
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    rts
@at0:
    txa
    clc
    adc <zFrameTick
    lsr a
    lsr a
    and #$01
    tay
    lda SceneSpeedsXl+1,y
    sta OBJ_SPRITE_ATTR,x
    CALL VecApplyVelocity
    SLOT_Y2
    lda OBJ_Y+1,y
    bpl @at1
    lda OBJ_Y,y
    bmi @at1
    lda #$01
    sta OBJ_Y+1,y
@at1:
    rts


; @original EndingClearAfterScrollX 6B:82DC
; WHAT IT DOES: An object handler: counts the first scroll's X high byte up and clears the object.
; HOW: A JUMP to the kernel's ClearObject.
; Entry: X the object. Exit: N and Z from the new byte; A, X, Y and C kept.
EndingClearAfterScrollX:
.a8
.i8
    inc ScrollX+1
    JUMP VecClearObject


; @original EndingClearAfterScrollY 6B:82E2
; WHAT IT DOES: An object handler: counts the first scroll's Y high byte up and clears the object.
; HOW: A JUMP to the kernel's ClearObject.
; Entry: X the object. Exit: N and Z from the new byte; A, X, Y and C kept.
EndingClearAfterScrollY:
.a8
.i8
    inc ScrollY+1
    JUMP VecClearObject


; @original EndingPieceSpawn 6B:82E8
; WHAT IT DOES: An object handler of two stages: the first waits for object 1's X to be $0078 (high byte 0 and low $78) and moves on;
; the second makes objects $10 to $2E: each cleared, shown as picture kind 3, kind $1A, frame $40 plus its number, X low and
; Y low from tables at $831C and $833B; then clears object 1's frame and the object itself.
; HOW: Object 1's X is a word compared with $0078 in one 16-bit compare (equality: same branch); the X and Y low bytes of a piece are bytes,
; stored by the slot doubled in Y.
; Entry: X the object. Exit: as the last test left them.
EndingPieceSpawn:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    rep #$20
.a16
    lda OBJ_X+2
    cmp #$0078
    sep #$20
.a8
    bne @at1
    inc OBJ_STATE,x
@at1:
    rts
@at0:
    phx
    ldx #$10
@at2:
    CALL VecClearObject
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$1A
    sta OBJ_KIND,x
    txa
    clc
    adc #$40
    sta OBJ_FRAME,x
    SLOT_Y2
    lda EndingPieceXs,x
    sta OBJ_X,y
    lda EndingPieceYs,x
    sta OBJ_Y,y
    inx
    cpx #$2F
    bne @at2
    plx
    stz OBJ_FRAME+1
    JUMP VecClearObject


; @original EndingAimAtPlace 6B:836A
; WHAT IT DOES: An object handler of two stages: the first makes the object's speed the distance to the place (X $70, Y $58)
; times 8 and moves to the next state; the second adds $18 to the downward speed and moves.
; HOW: The speeds are the differences from the place, times 8: the original's byte pairs with three ASL/ROL are 16-bit.
; Entry: X the object. Exit: as the last test left them.
EndingAimAtPlace:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    SLOT_Y2
    rep #$20
.a16
    lda OBJ_X,y
    sec
    sbc #$0070
    asl a
    asl a
    asl a
    sta OBJ_VX,y
    lda OBJ_Y,y
    sec
    sbc #$0058
    asl a
    asl a
    asl a
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    SLOT_Y2
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0018
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocity
@at1:
    rts


; @original EndingScrollPull 6B:83CE
; WHAT IT DOES: An object handler of two states: the first sets the first scroll's X low byte to $80; the second
; takes one off the X of objects 1, 2 and 3 a frame (with the borrow into the high bytes of objects 1 and 3)
; and counts the first scroll's X low byte down, moving on when it reaches 0.
; HOW: Slots 1 and 3's X are words (the borrow into the high byte is one 16-bit DEC each); slot 2's X low byte is counted alone, as the original does.
; Entry: X the object. Exit: as the last test left them.
EndingScrollPull:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$80
    sta ScrollX
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    rep #$20
.a16
    dec OBJ_X+2
    dec OBJ_X+6
    sep #$20
.a8
    dec OBJ_X+4
    dec ScrollX
    bne @at1
    inc OBJ_STATE,x
@at1:
    rts


; @original EndingScrollRunUp 6B:8405
; WHAT IT DOES: An object handler: in its first state counts the first scroll's X low byte up each frame until
; it reaches $80, then moves the object to its next state.
; HOW: As the original.
; Entry: X the object. Exit: as the last test left them.
EndingScrollRunUp:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    inc ScrollX
    lda ScrollX
    cmp #$80
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts


; @original EndingPlayList10 6B:8418
; WHAT IT DOES: An object handler: shows picture kind 3, waits a frame, then plays the ending's list $10 until it
; ends and moves to the next state.
; HOW: As the original.
; Entry: X the object. Exit: as the last test left them.
EndingPlayList10:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
@at2:
    rts
@at1:
    dec a
    bne @at2
    lda #$10
    jsr EndingFrameList
    bne @at2
    inc OBJ_STATE,x
    rts


; @original EndingScrollWindowSteps 6B:8438
; WHAT IT DOES: An object handler of four states: the first starts the raster effect $13, sets scroll slots 1 and 5 to Y
; $1F and 2 and 6 to $AF and holds the object $20 frames; the second waits the hold out; the third moves on; the
; fourth moves scroll slot 1's X on by 4 a frame and, when it wraps to 0, moves the first object and scroll slot 1's
; X high byte on and the object to its next state.
; HOW: The scroll slots are the words ScrollX/ScrollY (slot n: low byte at 2n, high byte at 2n+1).
; Entry: X the object. Exit: as the last test left them.
EndingScrollWindowSteps:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$13
    sta <zRasterEffect
    lda #$1F
    sta ScrollY+10
    sta ScrollY+2
    lda #$AF
    sta ScrollY+12
    sta ScrollY+4
    lda #$20
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    jsr EndingHoldTimer
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    bne @at2
    inc OBJ_STATE,x
    rts
@at2:
    dec a
    bne @at3
    lda ScrollX+2
    clc
    adc #$04
    sta ScrollX+2
    bne @at4
    inc OBJ_STATE
    inc ScrollX+3
    inc OBJ_STATE,x
@at4:
    rts
@at3:
    rts


; @original EndingScrollWindowA 6B:8484
; WHAT IT DOES: An object handler: in its first state starts the raster effect $13 and sets scroll slots 1 and 5 to Y
; $1F and 2 and 6 to $BF, then moves to the next state.
; HOW: As the original.
; Entry: X the object. Exit: as the last test left them.
EndingScrollWindowA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$13
    sta <zRasterEffect
    lda #$1F
    sta ScrollY+10
    sta ScrollY+2
    lda #$BF
    sta ScrollY+12
    sta ScrollY+4
    inc OBJ_STATE,x
@at0:
    rts


; @original EndingScrollWindowB 6B:84A1
; WHAT IT DOES: As EndingScrollWindowA with the Y values $27 and $C7.
; HOW: As the original (the branch to the first handler's RTS is to its own).
; Entry: X the object. Exit: as the last test left them.
EndingScrollWindowB:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$13
    sta <zRasterEffect
    lda #$27
    sta ScrollY+10
    sta ScrollY+2
    lda #$C7
    sta ScrollY+12
    sta ScrollY+4
    inc OBJ_STATE,x
@at0:
    rts


; @original EndingPlayList0F 6B:84BE
; WHAT IT DOES: As EndingPlayList10, with the ending's list $0F.
; HOW: As the original.
; Entry: X the object. Exit: as the last test left them.
EndingPlayList0F:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
@at2:
    rts
@at1:
    dec a
    bne @at2
    lda #$0F
    jsr EndingFrameList
    bne @at2
    inc OBJ_STATE,x
    rts


; @original EndingRiseToY40 6B:84DE
; WHAT IT DOES: An object handler: shows picture kind 3, waits a frame, then shows frame $0D and moves the object up
; a line each frame until its Y low byte is $40, then sets flash flags $8D and moves to the next state.
; HOW: The Y low byte is counted down alone, by the slot doubled (pushed).
; Entry: X the object. Exit: as the last test left them.
EndingRiseToY40:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
@at3:
    rts
@at1:
    dec a
    bne @at2
    lda #$0D
    sta OBJ_FRAME,x
    phx
    txa
    asl a
    tax
    dec OBJ_Y,x
    lda OBJ_Y,x
    plx
    cmp #$40
    bne @at3
    lda #$8D
    sta OBJ_SPRITE_ATTR,x
    inc OBJ_STATE,x
    rts
@at2:
    rts


; @original EndingPlayList0EThenClear 6B:850C
; WHAT IT DOES: An object handler: shows picture kind 3, waits a frame, then plays the ending's list $0E until it
; ends and clears the object.
; HOW: A JUMP to the kernel's ClearObject at the end.
; Entry: X the object. Exit: as the last test left them.
EndingPlayList0EThenClear:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
@at2:
    rts
@at1:
    lda #$0E
    jsr EndingFrameList
    bne @at2
    JUMP VecClearObject


; @original EndingScrollWindowHold 6B:8548
; WHAT IT DOES: An object handler: starts the raster effect $13, sets scroll slots 1 and 5 to Y $0F and 2 and 6 to $6F,
; holds the object for $40 frames and moves to the next state.
; HOW: As the original.
; Entry: X the object. Exit: A $40, N and Z from the new state; C and the registers kept.
EndingScrollWindowHold:
.a8
.i8
    lda #$13
    sta <zRasterEffect
    lda #$0F
    sta ScrollY+10
    sta ScrollY+2
    lda #$6F
    sta ScrollY+12
    sta ScrollY+4
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts


; @original EndingStartList3 6B:8565
; WHAT IT DOES: An object handler: once its hold has run out starts list 0 on channel 7 as kind 3, holds the object $20
; frames and moves to the next state.
; HOW: As the original.
; Entry: X the object, A as the dispatch left it. Exit: A $20, N and Z from the new state; C and the registers kept.
; While the hold lasts: A kept, N and Z from the timer.
EndingStartList3:
.a8
.i8
    jsr EndingHoldTimer
    phx
    lda #$00
    ldx #$07
    CALL VecStartListChannelKind3
    plx
    lda #$20
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts


; @original EndingStartScript18 6B:8579
; WHAT IT DOES: An object handler: once its hold has run out starts script $18 on slot 7 as kind 1 and moves object 2's frame,
; object 3's X, scroll slot 2's X high byte and low byte, and the object's state on.
; HOW: As the original.
; Entry: X the object, A as the dispatch left it. Exit: A and Y $18, N and Z from the new state; C and X kept.
; While the hold lasts: A kept, N and Z from the timer.
EndingStartScript18:
.a8
.i8
    jsr EndingHoldTimer
    phx
    lda #$18
    ldx #$07
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_FRAME+2
    inc OBJ_X+6
    inc OBJ_X+6
    inc ScrollX+5
    dec ScrollX+4
    inc OBJ_STATE,x
    rts


; @original EndingScrollSlide 6B:8598
; WHAT IT DOES: An object handler: takes 4 off scroll slot 2's X low byte; while the result is $80 or more it is stored and
; nothing else happens; below that it counts scroll slot 6's Y high byte up, holds the object $30 frames, counts object
; 4's state, starts script $17 on slot 7 as kind 1, moves the object on and stores $80.
; HOW: As the original.
; Entry: X the object. Exit: as the last test left them.
EndingScrollSlide:
.a8
.i8
    lda ScrollX+4
    sec
    sbc #$04
    cmp #$80
    bcs @at0
    inc ScrollY+13
    lda #$30
    sta OBJ_WORK_D,x
    inc OBJ_STATE+4
    phx
    lda #$17
    ldx #$07
    CALL VecStartScriptSlotKind1
    plx
    lda #$80
    inc OBJ_STATE,x
@at0:
    sta ScrollX+4
    rts


; @original EndingSplitScrolls 6B:85BF
; WHAT IT DOES: An object handler: once its hold has run out resets scroll slots 2 and 6 and moves slots 1 and 2's Y high bytes on,
; sets slot 2's Y low byte to $6F, holds the object $20 frames and moves objects 1 and this one to their next states.
; HOW: As the original.
; Entry: X the object, A as the dispatch left it. Exit: A $20, N and Z from the new state; C and the registers kept.
; While the hold lasts: A kept, N and Z from the timer.
EndingSplitScrolls:
.a8
.i8
    jsr EndingHoldTimer
    stz ScrollY+13
    inc ScrollY+3
    inc ScrollY+5
    lda #$6F
    sta ScrollY+4
    stz ScrollX+5
    stz ScrollX+4
    lda #$20
    sta OBJ_WORK_D,x
    inc OBJ_STATE+1
    inc OBJ_STATE,x
    rts


; @original EndingScrollsOn 6B:85E2
; WHAT IT DOES: An object handler: once its hold has run out counts scroll slot 6's Y high byte and slot 2's X high byte up,
; counts object 6's state and moves this object to its next state.
; HOW: As the original.
; Entry: X the object, A as the dispatch left it. Exit: A kept, N and Z from the new state; C and the registers kept.
EndingScrollsOn:
.a8
.i8
    jsr EndingHoldTimer
    inc ScrollY+13
    inc ScrollX+5
    inc OBJ_STATE+6
    inc OBJ_STATE,x
    rts


; @original EndingNothing 6B:85F2
; WHAT IT DOES: Returns at once.
; HOW: As the original.
; Entry: nothing. Exit: everything kept.
EndingNothing:
.a8
.i8
    rts


; @original EndingHoldTimer 6B:85F3
; WHAT IT DOES: Counts down an object's hold timer; while it has not run out the caller is not returned to:
; the routine returns to the caller's caller instead.
; HOW: As the original: the stack discipline of JSR (two bytes) is kept, so the two PLAs drop the caller's frame.
; Entry: X the object, the caller's frame on the stack. Exit: while the hold lasts A the high byte of the caller's return
; address (the last PLA), N and Z from it; when it has run out N and Z from the timer (zero). X, Y and C kept.
EndingHoldTimer:
.a8
.i8
    dec OBJ_WORK_D,x
    beq @at0
    pla
    pla
@at0:
    rts


; @original EndingScrollSteps 6B:85FB
; WHAT IT DOES: An object handler of five stages: the first counts the first scroll's X and Y high bytes up; the next three each
; take 8 off the first scroll's X low byte until it is $F8, then clear its X high byte, start the ending's list $0D on this channel
; and count its Y high byte up; the fifth adds $10 to object 1's X (with the carry into its high byte) and takes 8 off the scroll's
; X low byte until it is 0.
; HOW: As the original; object 1's X is a word (the add of $10 with the carry into its high byte is one 16-bit ADC); the branch to the label another overlay gives the JSR is to the JSR.
; Entry: X the object. Exit: as the last test left them.
EndingScrollSteps:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    inc ScrollX+1
    inc ScrollY+1
    inc OBJ_STATE,x
@at2:
    rts
@at0:
    dec a
    bne @at1
    jsr EndingScrollBack8
    cmp #$F8
    bne @at2
    stz ScrollX+1
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    bne @at3
    jsr EndingScrollBack8
    cmp #$F8
    bne @at2
    stz ScrollY+1
    phx
    lda #$0D
    CALL VecStartListChannelKind2
    plx
    inc OBJ_STATE,x
    rts
@at3:
    dec a
    bne @at4
    jsr EndingScrollBack8
    cmp #$F8
    bne @at2
    inc ScrollY+1
    inc OBJ_STATE,x
    rts
@at4:
    dec a
    bne @at2
    rep #$20
.a16
    lda OBJ_X+2
    clc
    adc #$0010
    sta OBJ_X+2
    sep #$20
.a8
    jsr EndingScrollBack8
    bne @at2
    inc OBJ_STATE,x
    rts


; @original EndingScrollBack8 6B:865E
; WHAT IT DOES: Takes 8 off the low byte of the first scroll X.
; HOW: As the original.
; Entry: nothing. Exit: A the new byte, N and Z from it, C and V from the subtract; X and Y kept.
EndingScrollBack8:
.a8
.i8
    lda ScrollX
    sec
    sbc #$08
    sta ScrollX
    rts


; @original EndingScrollRight6 6B:8668
; WHAT IT DOES: An object handler of two stages: adds 6 to the first scroll's X low byte; in the first stage a carry counts
; the first scroll's Y high byte up and moves to the next state; in the second the byte is counted up once more and a
; carry moves the X high byte on, clears the low byte and moves to the next state.
; HOW: As the original.
; Entry: X the object. Exit: as the last test left them.
EndingScrollRight6:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda ScrollX
    clc
    adc #$06
    sta ScrollX
    bcc @at1
    inc ScrollY+1
    inc OBJ_STATE,x
@at1:
    rts
@at0:
    dec a
    bne @at1
    lda ScrollX
    clc
    adc #$06
    sta ScrollX
    inc ScrollX
    bcc @at1
    inc ScrollX+1
    stz ScrollX
    inc OBJ_STATE,x
    rts


; @original EndingScrollDown 6B:869A
; WHAT IT DOES: An object handler of three stages: the first starts the raster effect $13, sets scroll slots 5 and 6 to Y $1F and
; $BF, slot 1 to $00, and counts slot 0's Y high byte and slot 2's X high byte up; the second, on odd frames, counts slot 1's Y
; up and the Y low bytes of the two objects after this one down until slot 1's Y is $1F, then clears the frame of the object
; two on and moves to the next state; the third plays the ending's list $0B on the next object.
; HOW: The Y low bytes of the two objects after this one are counted down by the slot doubled (pushed).
; Entry: X the object. Exit: as the last test left them.
EndingScrollDown:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$13
    sta <zRasterEffect
    lda #$1F
    sta ScrollY+10
    lda #$00
    sta ScrollY+2
    inc ScrollY+1
    lda #$BF
    sta ScrollY+12
    inc ScrollX+5
    inc OBJ_STATE,x
@at2:
    rts
@at0:
    dec a
    bne @at1
    lda <zFrameTick
    lsr a
    bcc @at2
    inc ScrollY+2
    phx
    txa
    asl a
    tax
    dec OBJ_Y+2,x
    dec OBJ_Y+4,x
    plx
    lda ScrollY+2
    cmp #$1F
    bne @at2
    inc OBJ_STATE,x
    stz OBJ_FRAME+2,x
    rts
@at1:
    inx
    lda #$0B
    jsr EndingFrameList
    dex
    rts


; @original EndingScrollUp 6B:86E3
; WHAT IT DOES: An object handler of two stages: the first starts the raster effect $13 and sets scroll slots 1, 5 and 6 to Y
; $0F, $2F and $BF, slot 1's Y high byte up by one and slot 2's X high byte up by one; the second counts slot 1's Y down (with
; the borrow) until it is $2F and moves to the next state.
; HOW: Slot 1's Y is a word: the count down with the borrow is one 16-bit DEC; its low byte is then compared alone.
; Entry: X the object. Exit: as the last test left them.
EndingScrollUp:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$13
    sta <zRasterEffect
    lda #$0F
    sta ScrollY+2
    inc ScrollY+3
    lda #$2F
    sta ScrollY+10
    lda #$BF
    sta ScrollY+12
    inc ScrollX+5
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    rep #$20
.a16
    dec ScrollY+2
    sep #$20
.a8
    lda ScrollY+2
    cmp #$2F
    bne @at1
    inc OBJ_STATE,x
@at1:
    rts

; @original EndingRiseFrame31 6B:8720
; WHAT IT DOES: An object handler of three stages: shows picture kind 3 and frame $31, slows its upward speed by 2 and holds
; $B0 frames; then waits the hold out; then moves until its Y low byte is $48 and moves to the next state.
; HOW: The speed's high byte is counted down by the slot doubled (pushed); the Y low byte is read by Y doubled.
; Entry: X the object. Exit: as the last test left them.
EndingRiseFrame31:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$31
    sta OBJ_FRAME,x
    phx
    txa
    asl a
    tax
    dec OBJ_VY+1,x
    dec OBJ_VY+1,x
    plx
    lda #$B0
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    jsr EndingHoldTimer
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    bne @at2
    CALL VecApplyVelocity
    SLOT_Y2
    lda OBJ_Y,y
    cmp #$48
    bne @at2
    inc OBJ_STATE,x
@at2:
    rts


; @original EndingRiseFrame32A 6B:8759
; WHAT IT DOES: An object handler of three stages: shows picture kind 3, sets its downward speed $60 and slows its upward speed
; by 2, holds $90 frames and adds $10 to the byte at $345F plus its number; then waits the hold out and shows frame $32; then
; moves until its Y low byte is $60 and moves to the next state.
; HOW: As EndingRiseFrame31; the branch to the end of that routine is to its own RTS.
; Entry: X the object. Exit: as the last test left them.
EndingRiseFrame32A:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$60
    SLOT_Y2
    sta OBJ_VY,y
    phx
    txa
    asl a
    tax
    dec OBJ_VY+1,x
    dec OBJ_VY+1,x
    plx
    lda #$90
    sta OBJ_WORK_D,x
    lda OBJ_ANIM_TIMER-1,x
    clc
    adc #$10
    sta OBJ_ANIM_TIMER-1,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    jsr EndingHoldTimer
    lda #$32
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    bne @at2
    CALL VecApplyVelocity
    SLOT_Y2
    lda OBJ_Y,y
    cmp #$60
    bne @at2
    inc OBJ_STATE,x
@at2:
    rts


; @original EndingRiseWithList 6B:87A0
; WHAT IT DOES: An object handler of three stages: shows picture kind 3, slows its upward speed by 1 and holds $80 frames; then
; waits the hold out; then plays the ending's list 7 and moves until its Y low byte is $68 and moves to the next state.
; HOW: As the original.
; Entry: X the object. Exit: as the last test left them.
EndingRiseWithList:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    phx
    txa
    asl a
    tax
    dec OBJ_VY+1,x
    plx
    lda #$80
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    jsr EndingHoldTimer
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    bne @at2
    lda #$07
    jsr EndingFrameList
    CALL VecApplyVelocity
    SLOT_Y2
    lda OBJ_Y,y
    cmp #$68
    bne @at2
    inc OBJ_STATE,x
@at2:
    rts


; @original EndingRiseFrame32B 6B:87D6
; WHAT IT DOES: As EndingRiseFrame32A, holding $A0 frames and adding $20.
; HOW: As EndingRiseFrame32A.
; Entry: X the object. Exit: as the last test left them.
EndingRiseFrame32B:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$60
    SLOT_Y2
    sta OBJ_VY,y
    phx
    txa
    asl a
    tax
    dec OBJ_VY+1,x
    dec OBJ_VY+1,x
    plx
    lda #$A0
    sta OBJ_WORK_D,x
    lda OBJ_ANIM_TIMER-1,x
    clc
    adc #$20
    sta OBJ_ANIM_TIMER-1,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    jsr EndingHoldTimer
    lda #$32
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    bne @at2
    CALL VecApplyVelocity
    SLOT_Y2
    lda OBJ_Y,y
    cmp #$60
    bne @at2
    inc OBJ_STATE,x
@at2:
    rts


; @original EndingHoldThenScript19 6B:881D
; WHAT IT DOES: An object handler of two stages: the first starts the raster effect $13, sets scroll slots 1 and 5 to Y $2F and
; 2 and 6 to $BF and holds the object $40 frames; the second, once the hold has run out, starts script $19 on slot 7 as kind 1
; and moves to the next state.
; HOW: As the original; the branch to the label another overlay gives the second RTS is to it.
; Entry: X the object. Exit: as the last test left them.
EndingHoldThenScript19:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$13
    sta <zRasterEffect
    lda #$2F
    sta ScrollY+2
    sta ScrollY+10
    lda #$BF
    sta ScrollY+4
    sta ScrollY+12
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @rts2
    jsr EndingHoldTimer
    phx
    lda #$19
    ldx #$07
    CALL VecStartScriptSlotKind1
    plx
    inc OBJ_STATE,x
    rts
@rts2:
    rts


; @original EndingLinkAnimationA 6B:8853
; WHAT IT DOES: An object handler: shows picture kind 3 and plays the ending's list 4; when a frame changes to a non-zero picture
; it starts script $0D on slot 1 as kind 1.
; HOW: As the original; EndingLinkAnimationB enters at the list call (EndingLinkAnimationA_frame).
; Entry: X the object. Exit: as the last test left them.
EndingLinkAnimationA:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
@at0:
    lda #$04
EndingLinkAnimationA_frame:
    jsr EndingFrameList
    bcc @at1
    lda OBJ_FRAME,x
    beq @at1
    phx
    ldx #$01
    lda #$0D
    CALL VecStartScriptSlotKind1
    plx
@at1:
    rts


; @original EndingLinkAnimationB 6B:8876
; WHAT IT DOES: As EndingLinkAnimationA, with the ending's list 5.
; HOW: As the original.
; Entry: X the object. Exit: as the last test left them.
EndingLinkAnimationB:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
@at0:
    lda #$05
    bra EndingLinkAnimationA_frame


; @original EndingScrollSqueeze 6B:8887
; WHAT IT DOES: An object handler of four stages: the first starts the raster effect $14 and sets the scroll's Y slots (1 and 5 to
; $2F, 2 and 6 to $BF, 0 to $5F, 4 to $A7) and holds the object $40 frames; the second waits the hold out; the third, on odd frames,
; moves slots 5 and 6 towards each other until slot 5 is $78; every stage but the first moves scroll slots 3 and 4 on.
; HOW: As the original; the branch to the label another overlay gives the last JMP is to it.
; Entry: X the object. Exit: as the last test left them.
EndingScrollSqueeze:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$14
    sta <zRasterEffect
    inc ScrollY+3
    lda #$2F
    sta ScrollY+2
    sta ScrollY+10
    lda #$BF
    sta ScrollY+4
    sta ScrollY+12
    lda #$5F
    sta ScrollY
    lda #$A7
    sta ScrollY+8
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at2:
    rts
@at0:
    dec a
    bne @at1
    dec OBJ_WORK_D,x
    bne @at2
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    bne @slots
    jsr EndingScrollSlots
    lda <zFrameTick
    lsr a
    bcc @at2
    inc ScrollY+10
    dec ScrollY+12
    lda ScrollY+10
    cmp #$78
    bne @at3
    inc OBJ_STATE,x
@at3:
    lda ScrollY+10
    sta ScrollY+2
    lda ScrollY+12
    cmp #$A7
    bcc @at4
    sta ScrollY+8
@at4:
    rts
@slots:
    jmp EndingScrollSlots


; @original EndingScrollSlots 6B:88EF
; WHAT IT DOES: Moves the scroll slots 3 and 4 on: 4 added to the low X of slot 3, 8 to the low X of slot 4.
; HOW: As the original.
; Entry: nothing. Exit: A the second sum, N and Z from it, C and V from its add; X and Y kept.
EndingScrollSlots:
.a8
.i8
    lda ScrollX+6
    clc
    adc #$04
    sta ScrollX+6
    lda ScrollX+8
    clc
    adc #$08
    sta ScrollX+8
    rts


; @original EndingDropAndBounce 6B:8902
; WHAT IT DOES: An object handler of three stages: the first starts the raster effect $13, sets the scroll's Y slots (1 and 5 to
; $2F, 2 and 6 to $AF), picture kind 3, frame 1 and X speed $C0; the second adds $60 to the downward speed each frame and moves
; the object until its Y is $60 or more, then fixes it at $60 (Y and X); the third adds $10 to the hold byte each frame and bounces
; the object by the sine of it ($07FF scaled) while the byte is not negative, shifting scroll slots 1 and 2 against it;
; when it goes negative it fixes the object at Y $60, the slots at $2F and $AF, and moves to the next state.
; HOW: The speed and place words by the slot doubled in Y; the speed added in 16 bits; the sine scaling is the kernel's ScaleBySine, its argument
; the word $07FF stored to zTemp00/01 in one 16-bit store; the Y low byte, the X low byte and the X speed's low byte are bytes.
; Entry: X the object. Exit: as the last test left them.
EndingDropAndBounce:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$13
    sta <zRasterEffect
    stz <zRasterArg
    lda #$2F
    sta ScrollY+2
    sta ScrollY+10
    lda #$AF
    sta ScrollY+4
    sta ScrollY+12
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$01
    sta OBJ_FRAME,x
    lda #$C0
    SLOT_Y2
    sta OBJ_VX,y
@at3:
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    SLOT_Y2
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0060
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocity
    SLOT_Y2
    lda OBJ_Y,y
    cmp #$60
    bcc @at2
    lda #$60
    sta OBJ_Y,y
    sta OBJ_X,y
    bra @at3
@at1:
    dec a
    bne @at2
    rep #$20
.a16
    lda #$07FF
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_D,x
    clc
    adc #$10
    sta OBJ_WORK_D,x
    bmi @at4
    CALL VecScaleBySine
    lda <zProduct2
    clc
    adc #$60
    SLOT_Y2
    sta OBJ_Y,y
    lda #$2F
    sec
    sbc <zProduct2
    sta ScrollY+2
    lda #$AF
    sec
    sbc <zProduct2
    sta ScrollY+4
@at2:
    rts
@at4:
    lda #$60
    SLOT_Y2
    sta OBJ_Y,y
    inc OBJ_STATE,x
    lda #$2F
    sta ScrollY+2
    lda #$AF
    sta ScrollY+4
    rts


; @original EndingWaitForList 6B:899C
; WHAT IT DOES: An object handler: in its first state plays the ending's list its next kind names, and when the list has ended
; and the kind is not negative moves to the next state.
; HOW: As the original.
; Entry: X the object. Exit: as the last test left them.
EndingWaitForList:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda OBJ_START_ARG,x
    jsr EndingFrameList
    bne @at0
    lda OBJ_START_ARG,x
    bmi @at0
    inc OBJ_STATE,x
@at0:
    rts


; @original EndingFlyOff 6B:89B2
; WHAT IT DOES: An object handler of two stages: the first takes its speed from four tables at $89E2 by its next kind; the second
; moves the object until its hold has run out.
; HOW: The four speed bytes (four tables of the disc, low and high halves apart) are put together in A with XBA and stored as the two speed words,
; by the slot doubled in X (pushed and put back by XKEEP).
; Entry: X the object. Exit: as the last test left them.
EndingFlyOff:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    ldy OBJ_START_ARG,x
    SLOT2X
    lda FlyOffSpeedXLo,y
    xba
    lda FlyOffSpeedXHi,y
    xba
    rep #$20
.a16
    sta OBJ_VX,x
    sep #$20
.a8
    lda FlyOffSpeedYLo,y
    xba
    lda FlyOffSpeedYHi,y
    xba
    rep #$20
.a16
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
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


; @original EndingFrameList 6B:89F6
; WHAT IT DOES: Steps an object's animation along the list the ending's table names: the list's address is
; read from the table at $8A05 by A, and StepObjectFrames runs on it.
; HOW: The list (a native pointer of EndingLists, into EndingListData in this file; one 16-bit load and store) is handed to the kernel's StepObjectFrames in zTemp10/11 and the call's flags are kept (a JUMP); StepObjectFrames reads the list in the caller's data bank (it is `@db caller`).
; Entry: A the list, X the object. Exit: as StepObjectFrames; X kept.
EndingFrameList:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda EndingLists,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames


; @original EndingEffectEntry 6C:8003
; WHAT IT DOES: The palette effects' entry for a frame: runs EndingEffectStep.
; HOW: As the original.
; Entry: nothing. Exit: as EndingEffectStep.
EndingEffectEntry:
.a8
.i8
    jmp EndingEffectStep


; @original EndingEffectStep 6C:82AE
; WHAT IT DOES: One frame of the ending's palette effects: while the game is paused (bit 0 of zPaused) only slots 2 and $0B are run; otherwise,
; unless slot 3 holds type 5 (which runs as the original code with X 3), every slot from $0B down to 0 that has a type is run through
; EndingEffectDispatch.
; HOW: As the original; the jump to the label another overlay gives the handler at 6C:856F is a JUMP to that routine (EffectFlash0111).
; Entry: nothing. Exit: X $FF, N set, Z clear; A the last type loaded or what the last handler left; C, Y and V as the last handler left them.
EndingEffectStep:
.a8
.i8
    lda <zPaused
    lsr a
    bcc @at0
    ldx #$02
    jsr @at1
    ldx #$0B
@at1:
    lda ScriptSlotKind,x
    bne EndingEffectDispatch
    rts
@at2:
    ldx #$03
    JUMP EffectFlash0111
@at0:
    lda ScriptSlotKind+3
    cmp #$05
    beq @at2
    ldx #$0B
@at4:
    lda ScriptSlotKind,x
    beq @at3
    stx <zRichterObject
    jsr EndingEffectDispatch
    ldx <zRichterObject
@at3:
    dex
    bpl @at4
    rts


; @original EndingEffectDispatch 6C:82DA
; WHAT IT DOES: Sends a palette effect slot to the handler its type names: the table at $82EA holds one address per type, type 1 first.
; HOW: The handler word (a native address of EffectTable) goes to zTemp00/01 in one 16-bit load and store and is jumped through; XBA makes A the
; word's high byte again (N and Z from it), as the original's last load left them.
; Entry: A the type (not zero), X the slot. Exit: as the handler leaves them.
EndingEffectDispatch:
.a8
.i8
    dec a
    asl a
    tay
    rep #$20
.a16
    lda EffectTable,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)


; @original EndingEffectFade 6C:8371
; WHAT IT DOES: A palette effect that fades palettes down: once its timer has run down it counts a round, gives the slot back after the
; eighth, and otherwise takes the list's palettes (an address of the VCE and a count each) and darkens every colour of them by one step
; in each of its three components, writing them back to the VCE.
; HOW: Each palette colour is one 16-bit word (SavedColoursLo/Hi, a pair a colour): its three 3-bit components (bits 0-2, 3-5, 6-8) are each taken down one step
; in the word in place (the original's LSR/ROR and ASL/ROL of the halves are the 6-bit shift of the third one); a list's pointer and palette place are words
; (zTemp00 and zTemp08/09, one 16-bit load or store each; the pointer FadePointer is read through the stack). zTemp02 is no longer used as the
; components' scratch. The fade lists are the overlay's own tables (EndingFadeLists, FadePointer, OverlayEffectFadeLists: not declared here, see snes/game/hw/ending.txt); the palette is read and written back by bg_pal's ColourReadPalette / ColourWritePalette (zTemp08/09 the palette's colour number) and the fade of the colours in SavedColoursLo is ColourFadeBuffer (SNES words, one level down in each channel); the original's jump to the slot-giving-back block of EndingEffectList is to the block copied below (EndingEffectSlotFree).
; Entry: X the slot. Exit: while waiting, A the timer, N and Z from its new value; at a list's end A $FF, Z and C set, X $20 when a palette
; was changed (else the slot), Y the list's place, V from the last subtract run (else kept).
EndingEffectFade:
.a8
.i8
    lda ScriptSlotTimer,x
    beq @at0
    dec ScriptSlotTimer,x
    rts
@at0:
    inc ScriptSlotField24,x
    lda ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp EndingEffectSlotFree
@at1:
    lda ScriptSlotScript,x
    asl a
    tay
    bcc @at2
    rep #$20
.a16
    lda EndingFadeLists,y
    sta <zTemp00
    sep #$20
.a8
    bra @at3
@at2:
    rep #$20
.a16
    lda FadePointer
    pha
    lda ($01,s),y
    sta <zTemp00
    pla
    sep #$20
.a8
@at3:
    ldy #$00
    lda (<zTemp00),y
    sta ScriptSlotTimer,x
    lda ScriptSlotScript,x      ; native: the list's background palettes faded on the set's CGRAM entries (snes/native/story.s StoryFadeLoad; StFadeDone 1)
    CALL StoryFadeLoad          ; (X, Y, zTemp00-02 kept)
    iny
@at9:
    lda (<zTemp00),y
    cmp #$FF
    bne @at4
    rts
@at4:
    rep #$20
.a16
    lda (<zTemp00),y
    sta <zTemp08
    sep #$20
.a8
    iny
    iny
    lda f:StFadeDone            ; faded natively: a background palette (address below $100) is done; sprite palettes as before
    beq @old
    lda <zTemp09
    beq @at9
@old:
    CALL ColourReadPalette      ; the palette at zTemp08/09: its 16 colours, SNES words, into SavedColoursLo
    CALL ColourFadeBuffer       ; each one step down (the SNES levels of the game's levels one lower)
    ldx #$20                    ; the original's loop leaves X $20
    CALL ColourWritePalette
    jmp @at9
EndingEffectSlotFree:
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts


; @original EndingBegin1E61 6B:800B
; WHAT IT DOES: Starts the ending of the overlay at sector 1E61: the game state is wiped, bit 3 of ProgressCharacter is set,
; the script runs from the address the table at $802D gives for the character, its frame counter is set to $FFFF and the
; state goes on.
; HOW: The script pointer is a word of the overlay's table EndingScripts1E61 (not declared here: the sector's data is not on any loaded scene), loaded
; and stored whole to zScriptPtr; the frame counter zWaitTimer3/4 is stored $FFFF in the same 16-bit run (ASL's carry and Y are untouched by it).
; Entry: X the doubled sub-mode and Y kept (ResetGameState saves them). Exit: A $FF, X 0, Y the character doubled, N and
; Z from the new state, C bit 7 of zCharacter (the ASL).
EndingBegin1E61:
.a8
.i8
    CALL VecResetGameState
    lda ProgressCharacter
    ora #$08
    sta ProgressCharacter
    lda <zCharacter
    asl a
    tay
    phb                         ; the script's bank: this file's (the pointer is native, EndingScriptData1E61)
    pla
    sta zScriptPtrBank
    rep #$20
.a16
    lda EndingScripts1E61,y
    sta <zScriptPtr
    lda #$FFFF
    sta <zWaitTimer3
    sep #$20
.a8
    inc <zGameSubMode
    rts


; @original EndingCommandSubModeTwo 6B:808A
; WHAT IT DOES: A script command: puts the ending in sub-mode 2.
; HOW: As the original.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandSubModeTwo:
.a8
.i8
    lda #$02
    sta <zGameSubMode
    jmp EndingScriptAdvance


; @original EndingCommandStartListOnly 6B:80A4
; WHAT IT DOES: A script command: starts list channel 0 with the operand's list. No entry of the command table found names it.
; HOW: As the original.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandStartListOnly:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    jmp EndingScriptAdvance


; @original EndingCommandStartScript3 6B:80BA
; WHAT IT DOES: A script command: starts script slot 0 as kind 3 with the operand's script.
; HOW: As the original.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandStartScript3:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind3
    jmp EndingScriptAdvance


; @original EndingCommandSkip 6B:80C2
; WHAT IT DOES: A script command that does nothing.
; HOW: As the original.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandSkip:
.a8
.i8
    jmp EndingScriptAdvance


; @original EndingCommandPlaceTitleObjectA 6B:8157
; WHAT IT DOES: A script command: as ScriptPlaceTitleObjectA (the attract scene's), in the ending's script.
; HOW: As the original; the Y low byte by the slot doubled in Y (the script index is not used again).
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandPlaceTitleObjectA:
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
    SLOT_Y2
    sta OBJ_Y,y
    jmp EndingScriptAdvance


; @original EndingCommandPlaceTitleObjectB 6B:817E
; WHAT IT DOES: A script command: as ScriptPlaceTitleObjectB (the attract scene's), in the ending's script.
; HOW: As EndingCommandPlaceTitleObjectA, object $2F.
; Entry: from EndingScriptStep, Y 3. Exit: as EndingScriptAdvance.
EndingCommandPlaceTitleObjectB:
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
    SLOT_Y2
    sta OBJ_Y,y
    jmp EndingScriptAdvance


; @original EndingScrollByState 6B:8528
; WHAT IT DOES: An object handler: goes to the step the object's state names in the table at $853A.
; HOW: The step's word (a native address of EndingScrollSteps853A) goes to zTemp00/01 in one 16-bit load and store and is jumped through; XBA makes
; A the word's high byte again (N and Z from it); Y and C are as the ASL and TAY left them.
; Entry: X the object. Exit: as the step; A the table's high byte, Y the doubled state and C its bit 7 where the step
; leaves them.
EndingScrollByState:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda EndingScrollSteps853A,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; the ending overlay at sector 1E61/1E65: script table and scripts, fade pointer and fade lists
; @disc load raw 1E61 6B 12
; @disc ptrs EndingScripts1E61 6B:802D 2
; @disc bytes EndingScriptData1E61 6B:851C 1335
; @disc ptrs FadePointer 6C:9402 1
; @disc ptrs EndingFadeTable 6C:9412 2
; @disc bytes EndingFadeListData 6C:9416 35
; @disc bytes EndingFadeLists 6C:9442 4
