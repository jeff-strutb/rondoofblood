; asm/rondo/menu/attract.s converted for the SA-1: the attract mode's script, its command routines and the scene objects' handlers.
; Conventions: snes/game/player_input.s head; snes/game/huc.inc, snes/game/slot.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export ModeDoneAdd, AttractBegin, AttractRestart, AttractFrameTick, AttractEndCountdown, AttractHoldBeforeEnd
.export ScriptAdvance, ScriptStep, ScriptSaveReadAndState, ScriptSound, ScriptStartListAndClear, ScriptStartList
.export ScriptStartSlotKind1, ScriptStartSlotKind2, ScriptStartSlotKind3, ScriptPlayAdpcm, ScriptPlayTrack, ScriptPlaceObjectState
.export ScriptPlaceObjectKind2, ScriptPlaceObjectFrame, ScriptPlaceObjectTimed, ClearAllObjects, ScriptPlaceObject, ScriptPlaceTitleObjectA
.export ScriptPlaceTitleObjectB, PlayFrameListOnce, SlideForCount, AnimateAndCueSeven, AnimateList1AndCueSeven, AnimateAndCueNine
.export AnimateList9AndCueNine, BlinkScrollFlag, NudgeScrollIn, DropAndShakeScreen, BreakApartOnFrame, ScatterDebris
.export FallAndClear, IntroSceneObject, RiseAndFallObject, DriftAndClearObject, SplitScreenObject, FlingObjectRight
.export FlingObjectLeft, ObjectFrameList

.segment "CODE"
.a8
.i8

; The slot doubled: Y (WY) or X (WX) := 2 * X, the old register on the stack for YKEEP / XKEEP (slot.inc); A and every flag kept.
.macro WY
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
.endmacro
.macro WX
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
.endmacro

; The scene's own tables (the title overlay's, in 6B:87F0 to 6B:91DD, as the kernel's start loads them).
; @disc load scene
; @disc bytes ScriptLengths 6B:87F0 16
; @disc code ScriptCommands 6B:8827 16 pick=8859:ScriptStartListAndClear,88A2:ScriptPlaceObjectKind2
; @disc bytes DebrisTable 6B:8BFE 108
; @disc bytes SlideSpeedsX 6B:89E8 2
; @disc bytes SlideSpeedsY 6B:89EA 2
; @disc ptrs FrameLists 6B:8EED 15
; The frame lists (stepped by StepObjectFrames through zTemp10-11) and the two scripts (AttractScript at $8F98, AttractRestartScript at $9192).
; @disc bytes AttractData 6B:8F0B 722 at=AttractScript:141,AttractRestartScript:647


; @original ModeDoneAdd 6B:8265
; WHAT IT DOES: Adds one to zModeDone, the count the mode loop reads to learn that the mode has
; finished.
; HOW: One increment.
; Entry: nothing. Exit: N and Z from the new value, C and the registers kept. No script reaches
; it; it is compared with the draft only.
ModeDoneAdd:
.a8
.i8
    inc <zModeDone
    rts

; @original AttractBegin 6B:871A
; WHAT IT DOES: Starts the attract scene: the game state is wiped, the scene's script is set to
; run from $8F98, its frame counter to $FFFF (so that the first tick brings it to 0) and the
; mode goes on to its next state.
; HOW: ResetGameState; the script pointer (the two bytes at $7E) and the frame counter are.
; written; zGameSubMode goes up by one.
; the stack there is this routine's return address and the call's. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: nothing. Exit: A $FF, X and Y as ResetGameState leaves them, N and Z from the new state,
; C as ResetGameState leaves it. The comparison with the draft shows its first difference
; inside ResetGameState (its C does not yet place the frame of its own call to the vblank wait);
; this routine's own accesses agree up to that call.
AttractBegin:
.a8
.i8
    CALL VecResetGameState
    rep #$20
.a16
    lda #.loword(AttractScript)
    sta <zScriptPtr
    sep #$20
.a8
    lda #^AttractScript         ; the script's bank (the pointer is native): its own, as every script start sets it
    sta zScriptPtrBank
    lda #$FF
    sta <zWaitTimer3
    sta <zWaitTimer4
    inc <zGameSubMode
    rts

; @original AttractRestart 6B:872E
; WHAT IT DOES: The attract mode's sub-mode 3: the game state is wiped, the scene's script goes back to $9192 (where
; AttractWaitStart sets it when start is pressed), its frame counter to $FFFF, and the mode steps back to sub-mode 2
; (AttractStartCheck). No script or routine found sets sub-mode 3.
; HOW: ResetGameState; the script pointer and the frame counter are written; zGameSubMode goes down by one.
; routine's return address and the call's. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X the doubled sub-mode and Y kept (ResetGameState sees them). Exit: A $FF, X 0, Y $FF (ResetGameState's), N and
; Z from the new sub-mode, C kept.
AttractRestart:
.a8
.i8
    CALL VecResetGameState
    rep #$20
.a16
    lda #.loword(AttractRestartScript)
    sta <zScriptPtr
    sep #$20
.a8
    lda #^AttractRestartScript
    sta zScriptPtrBank
    lda #$FF
    sta <zWaitTimer3
    sta <zWaitTimer4
    dec <zGameSubMode
    rts

; @original AttractFrameTick 6B:87CC
; WHAT IT DOES: Counts one frame of the attract scene on its 16-bit frame counter.
; HOW: Adds one to the word zWaitTimer3-4 (one 16-bit INC). N and Z are the word's, not the byte last incremented: both callers
; (the title's start steps) call ScriptStep next, which reads neither. Also 16-bit: zWaitTimer3 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: N and Z from the byte last incremented (the low byte, or the high byte
; when the low one wrapped), C and the registers kept.
AttractFrameTick:
.a8
.i8
    rep #$20
.a16
    inc <zWaitTimer3            ; the word zWaitTimer3-4
    sep #$20
.a8
    rts

; @original AttractEndCountdown 6B:87D3
; WHAT IT DOES: The attract scene's last state: counts the frame counter down, and when it
; runs out wipes the game state and takes the scene's done mark back off.
; HOW: Subtracts one from the low byte of the frame counter and returns while it is not zero.
; At zero it calls ResetGameState and subtracts one from zModeDone.
; the stack there is this routine's return address and the call's. The comparison with the draft
; shows its first difference inside ResetGameState (its C does not yet place the frame of its
; own call to the vblank wait), not in this routine's own accesses: its own are the frame, the
; call and a decrement of zModeDone, and agree up to that point.
; Entry: nothing. Exit: N and Z from the byte last decremented, C and the registers as
; ResetGameState leaves them (kept when the count has not run out).
AttractEndCountdown:
.a8
.i8
    dec <zWaitTimer3
    bne AttractEndCountdown_at0
    CALL VecResetGameState
    dec <zModeDone
AttractEndCountdown_at0:
    rts

; @original AttractHoldBeforeEnd 6B:87DD
; WHAT IT DOES: The attract script's closing command: the scene goes to state 4, its counter to $40,
; two object state bytes are cleared, and script slot 0 starts script 7.
; HOW: Stores, then StartScriptSlot0Kind2 with 7 as a tail jump.
; Entry: from ScriptStep. Exit: as StartScriptSlot0Kind2: A and Y 7, X 0, N and Z clear.
AttractHoldBeforeEnd:
.a8
.i8
    lda #$04
    sta <zGameSubMode
    lda #$40
    sta <zWaitTimer3
    stz OBJ_KIND+8
    stz OBJ_KIND+9
    lda #$07
    JUMP VecStartScriptSlot0Kind2

; @original ScriptAdvance 6B:8800
; WHAT IT DOES: Steps the scene script past the command it is at, and runs on into ScriptStep.
; HOW: The command byte indexes a table of lengths, which is added to the pointer (one 16-bit add, the carry into the high byte
; included; C and Z of it are overwritten by ScriptStep's compare); then it runs into ScriptStep. Also 16-bit: zScriptPtr handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: as ScriptStep, X the command that was stepped past (when ScriptStep left
; X alone), V from the pointer's add (when it set none).
ScriptAdvance:
.a8
.i8
    lda (<zScriptPtr)
    tax
    lda f:ScriptLengths,x       ; this file's table, read with the data bank the script's
    rep #$20
.a16
    and #$00FF
    clc
    adc <zScriptPtr             ; the pointer is the word zScriptPtr-Hi: one 16-bit add
    sta <zScriptPtr
    sep #$20
.a8
    bra ScriptStepBody

; @original ScriptStep 6B:880F
; WHAT IT DOES: Runs the scene script's next command if its time has come: the two time bytes
; after the command byte equal the scene's frame counter.
; HOW: Compares the first time byte with zWaitTimer3 and the second with zWaitTimer4, and
; returns on a difference; otherwise the command, doubled, indexes a table of handlers and it
; is jumped to with X the doubled command and Y 3. 16-bit: the command's time word is compared with zWaitTimer3-4 in one 16-bit CMP (equality); the flags and A on a mismatch differ as the Exit says. Also 16-bit: zWaitTimer3 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit, the time differs: Y 1, A the time word's low byte, N, Z and C from the 16-bit compare (the byte-by-byte
; original left them from the byte that differed, A that byte, Y 1 or 2: no caller reads them), X kept. Otherwise as the handler leaves them.
ScriptStep:
.a8
.i8
    phb                         ; the script is in the bank zScriptPtrBank names (the file that set the pointer), not this file's
    lda zScriptPtrBank
    pha
    plb
    jsr ScriptStepBody
    plb                         ; N and Z are the bank's: the commands and the time compare do not hand them on
    rts
ScriptStepBody:
    ldy #$01
    rep #$20
.a16
    lda (<zScriptPtr),y         ; the command's time word against the frame counter word
    cmp <zWaitTimer3
    sep #$20
.a8
    bne AttractEndCountdown_at0
    lda (<zScriptPtr)
    asl a
    tax
    ldy #$03
    jmp (ScriptCommands,x)      ; the program bank, not the data bank, picks the table

; @original ScriptSaveReadAndState 6B:8847
; WHAT IT DOES: A script command: marks that the title has read the save ($3F83 is set to 1) and
; puts the mode in its state 2.
; HOW: Two stores, then back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptSaveReadAndState:
.a8
.i8
    lda #$01
    sta TitleSaveRead
    lda #$02
    sta <zGameSubMode
    bra ScriptAdvance

; @original ScriptSound 6B:8852
; WHAT IT DOES: A script command: gives the sound driver the command's operand.
; HOW: The byte at Y 3 goes to SoundCommand; back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptSound:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecSoundCommand
    bra ScriptAdvance

; @original ScriptStartListAndClear 6B:8859
; WHAT IT DOES: A script command: starts list channel 0 with the operand's list, clears the
; screen's state and all the object slots.
; HOW: StartListChannel0Kind2, ClearScreenState, ClearAllObjects; back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptStartListAndClear:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    CALL VecClearScreenState
    jsr ClearAllObjects
    bra ScriptAdvance

; @original ScriptStartList 6B:8866
; WHAT IT DOES: A script command: starts list channel 0 with the operand's list.
; HOW: StartListChannel0Kind2; back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptStartList:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    bra ScriptAdvance

; @original ScriptStartSlotKind1 6B:886D
; WHAT IT DOES: A script command: starts script slot 0 as kind 1 with the operand's script.
; HOW: StartScriptSlot0Kind1; back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptStartSlotKind1:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind1
    bra ScriptAdvance

; @original ScriptStartSlotKind2 6B:8874
; WHAT IT DOES: A script command: starts script slot 0 as kind 2 with the operand's script.
; HOW: StartScriptSlot0Kind2; back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptStartSlotKind2:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind2
    bra ScriptAdvance

; @original ScriptStartSlotKind3 6B:887B
; WHAT IT DOES: A script command: starts script slot 0 as kind 3 with the operand's script.
; HOW: StartScriptSlot0Kind3; back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptStartSlotKind3:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartScriptSlot0Kind3
    jmp ScriptAdvance

; @original ScriptPlayAdpcm 6B:8883
; WHAT IT DOES: A script command: plays the operand's sound straight from the disc as ADPCM.
; HOW: AdpcmPlayFromDisc; back to ScriptAdvance.
; call's two bytes.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptPlayAdpcm:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecAdpcmPlayFromDisc
    jmp ScriptAdvance

; @original ScriptPlayTrack 6B:888B
; WHAT IT DOES: A script command: plays the operand's CD track once.
; HOW: CdPlayOnce, with X the doubled command and Y 3 as ScriptStep enters it, which it keeps on
; the stack; back to ScriptAdvance.
; call's two bytes and X and Y pushed (2).
; Entry: from ScriptStep, X the doubled command, Y 3. Exit: as ScriptAdvance.
ScriptPlayTrack:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecCdPlayOnce
    jmp ScriptAdvance

; @original ScriptPlaceObjectState 6B:8893
; WHAT IT DOES: A script command: places an object (the operand's slot) and gives it the state
; the next operand names.
; HOW: ScriptPlaceObject, then one more byte to the object's first state byte (OBJ->f2750); back
; to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptPlaceObjectState:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr ScriptPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_KIND,x
    jmp ScriptAdvance

; @original ScriptPlaceObjectKind2 6B:88A2
; WHAT IT DOES: A script command: places an object, gives it the next two operands (OBJ->f3040
; and OBJ->f2a10) and starts it in state 2.
; HOW: ScriptPlaceObject, two bytes, a 2 in OBJ->f2750; back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptPlaceObjectKind2:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr ScriptPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_START_ARG,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    lda #$02
    sta OBJ_KIND,x
    jmp ScriptAdvance

; @original ScriptPlaceObjectFrame 6B:88BC
; WHAT IT DOES: A script command: places an object and gives it a picture frame and a kind of
; picture (OBJ->f2a68 and OBJ->f2a10) from the next two operands.
; HOW: ScriptPlaceObject, two bytes; back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptPlaceObjectFrame:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr ScriptPlaceObject
    iny
    lda (<zScriptPtr),y
    sta OBJ_FRAME,x
    iny
    lda (<zScriptPtr),y
    sta OBJ_SPRITE_SET,x
    jmp ScriptAdvance

; @original ScriptPlaceObjectTimed 6B:88D1
; WHAT IT DOES: A script command: places an object, gives it a frame, a kind of picture, a start argument and a work
; byte (OBJ->frame, sprite_set, start_arg and work_d) from the next four operands, and its kind 3.
; HOW: ScriptPlaceObject, four bytes, a 3 in OBJ->kind; back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptPlaceObjectTimed:
.a8
.i8
    lda (<zScriptPtr),y
    tax
    jsr ScriptPlaceObject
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
    jmp ScriptAdvance

; @original ClearAllObjects 6B:88F7
; WHAT IT DOES: Empties all 88 object slots, the scene script's way of clearing the scene.
; HOW: A loop over the slots from 0 up, each through ClearObject.
; Entry: nothing. Exit: X $58, C and Z set, N clear (the loop's last compare); A and Y kept.
ClearAllObjects:
.a8
.i8
    CLX_KEEP
ClearAllObjects_at0:
    CALL VecClearObject
    inx
    cpx #$58
    bne ClearAllObjects_at0
    rts

; @original ScriptPlaceObject 6B:8901
; WHAT IT DOES: Empties an object and gives it the place four script bytes name.
; HOW: ClearObject; then the bytes at Y plus 1 to 4 go to the object's X and Y words, one 16-bit load and store each (A the last byte
; read, N and Z from it, by xba). Also 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object, Y the script byte before the four. Exit: A the last byte read, Y plus 4,
; N and Z from A; X and C kept.
ScriptPlaceObject:
.a8
.i8
    CALL VecClearObject
    php                         ; C kept
    phx
    txa
    asl a
    tax                         ; X the slot doubled
    iny
    rep #$20
.a16
    lda (<zScriptPtr),y         ; the script's two bytes: X low and high
    sta OBJ_X,x
    iny
    iny
    lda (<zScriptPtr),y         ; Y low and high
    sta OBJ_Y,x
    sep #$20
.a8
    iny
    plx
    plp
    xba                         ; A the last byte read (Y high), N and Z from it; C kept
    rts

; @original ScriptPlaceTitleObjectA 6B:891D
; WHAT IT DOES: A script command: starts object $2E (a title object) with the next four operands
; and its Y at $C8.
; HOW: ClearObject, one added to its state, the four bytes to OBJ->f3040, f34b8, f3510 and
; f3568, $C8 to its Y low; back to ScriptAdvance.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptPlaceTitleObjectA:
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
    WY
    sta OBJ_Y,y
    YKEEP
    jmp ScriptAdvance

; @original ScriptPlaceTitleObjectB 6B:8944
; WHAT IT DOES: As ScriptPlaceTitleObjectA for object $2F, its Y at $D8.
; HOW: The same body, shared through script_place_title_object.
; Entry: from ScriptStep, Y 3. Exit: as ScriptAdvance.
ScriptPlaceTitleObjectB:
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
    WY
    sta OBJ_Y,y
    YKEEP
    jmp ScriptAdvance

; @original PlayFrameListOnce 6B:89B0
; WHAT IT DOES: An object handler: once the object has no state yet, plays the animation the
; object's next kind names until it ends, then moves the object to its next state.
; HOW: OBJ->state nonzero returns; ObjectFrameList with OBJ->start_arg; at its end (A 0), state +1.
; Entry: X the object. Exit: as the last test left them.
PlayFrameListOnce:
.a8
.i8
    lda OBJ_STATE,x
    bne PlayFrameListOnce_at0
    lda OBJ_START_ARG,x
    jsr ObjectFrameList
    bne PlayFrameListOnce_at0
    inc OBJ_STATE,x
PlayFrameListOnce_at0:
    rts

; @original SlideForCount 6B:89C1
; WHAT IT DOES: An object handler: on its first frame the object is given a speed of one dot a frame, up for a start
; argument of 0 and left for 1; then it moves for as many frames as OBJ->work_d holds, and goes to its next state.
; HOW: OBJ->state 0: OBJ->start_arg indexes the speeds at $89E8 (OBJ->vx_hi) and $89EA (OBJ->vy_hi), state +1. State 1:
; ApplyVelocity, OBJ->work_d counted down, state +1 at zero. Any other state returns.
; Entry: X the object. Exit, state 0: A the Y speed, Y the start argument, N and Z from the new state; X and C kept.
; State 1: A, C and V from ApplyVelocity, N and Z from the count or the new state; X and Y kept. Other states: A the
; state less one, N and Z from it; X, Y and C kept.
SlideForCount:
.a8
.i8
    lda OBJ_STATE,x
    bne SlideForCount_at0
    ldy OBJ_START_ARG,x
    lda SlideSpeedsX,y
    WY
    sta OBJ_VX+1,y
    YKEEP
    lda SlideSpeedsY,y
    WY
    sta OBJ_VY+1,y
    YKEEP
    inc OBJ_STATE,x
    rts
SlideForCount_at0:
    dec a
    bne SlideForCount_at1
    CALL VecApplyVelocity
    dec OBJ_WORK_D,x
    bne SlideForCount_at1
    inc OBJ_STATE,x
SlideForCount_at1:
    rts

; @original AnimateAndCueSeven 6B:89EC
; WHAT IT DOES: An object handler: on its first frame gives the object picture kind 3 and state 1;
; then steps frame list 0, and when the picture changes to a nonzero frame starts script 7 on
; slot 1.
; HOW: OBJ->state, OBJ->sprite_set; ObjectFrameList(0); OBJ->frame; StartScriptSlotKind1 with X and
; A kept on the stack.
; Entry: X the object. Exit: as the last test left them.
AnimateAndCueSeven:
.a8
.i8
    lda OBJ_STATE,x
    bne AnimateAndCueSeven_at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
AnimateAndCueSeven_at0:
    CLA_KEEP
AnimateAndCueSeven_list:
    jsr ObjectFrameList
    bcc AnimateAndCueSeven_at1
    lda OBJ_FRAME,x
    beq AnimateAndCueSeven_at1
    phx
    ldx #$01
    lda #$07
    CALL VecStartScriptSlotKind1
    plx
AnimateAndCueSeven_at1:
    rts

; @original AnimateList1AndCueSeven 6B:8A0E
; WHAT IT DOES: As AnimateAndCueSeven with frame list 1.
; HOW: The same first-frame set-up, then frame_list_then_cue with A 1.
; Entry: X the object. Exit: as the last test left them.
AnimateList1AndCueSeven:
.a8
.i8
    lda OBJ_STATE,x
    bne AnimateList1AndCueSeven_at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
AnimateList1AndCueSeven_at0:
    lda #$01
    bra AnimateList1AndCueSeven_to_AnimateAndCueSeven_list
AnimateList1AndCueSeven_to_AnimateAndCueSeven_list:
    jmp AnimateAndCueSeven_list

; @original AnimateAndCueNine 6B:8A1F
; WHAT IT DOES: An object handler: on its first frame gives the object picture kind 3 and state 1;
; then, while the scroll is still ($3E10, $3E28 and $3E20 all zero), steps frame list 8 and, when
; the picture changes to a nonzero frame and script slot 0 is idle, starts script 9 on slot 1.
; HOW: OBJ->state, OBJ->sprite_set; the three scroll bytes ORed; ObjectFrameList(8);
; OBJ->frame; SLOTS->kind[0]; StartScriptSlotKind1. 16-bit: the scroll test is the word ScrollY (one 16-bit load, Z kept through SEP) and ScrollX's high byte on its own (byte data); A and N differ from the OR of three bytes and no caller reads them.
; Entry: X the object. Exit: as the last test left them.
AnimateAndCueNine:
.a8
.i8
    lda OBJ_STATE,x
    bne AnimateAndCueNine_at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
AnimateAndCueNine_at0:
    rep #$20
.a16
    lda ScrollY
    sep #$20
.a8
    bne AnimateAndCueNine_at1
    lda ScrollX+1
    bne AnimateAndCueNine_at1
    lda #$08
AnimateAndCueNine_list:
    jsr ObjectFrameList
    bcc AnimateAndCueNine_at1
    lda OBJ_FRAME,x
    beq AnimateAndCueNine_at1
    lda ScriptSlotKind
    bne AnimateAndCueNine_at1
    phx
    ldx #$01
    lda #$09
    CALL VecStartScriptSlotKind1
    plx
AnimateAndCueNine_at1:
    rts

; @original AnimateList9AndCueNine 6B:8A52
; WHAT IT DOES: As AnimateAndCueNine with frame list 9.
; HOW: The same body, shared through scroll_idle_cue. 16-bit: as AnimateAndCueNine.
; Entry: X the object. Exit: as the last test left them.
AnimateList9AndCueNine:
.a8
.i8
    lda OBJ_STATE,x
    bne AnimateList9AndCueNine_at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc OBJ_STATE,x
AnimateList9AndCueNine_at0:
    rep #$20
.a16
    lda ScrollY
    sep #$20
.a8
    bne AnimateAndCueNine_at1
    lda ScrollX+1
    bne AnimateAndCueNine_at1
    lda #$09
    bra AnimateList9AndCueNine_to_AnimateAndCueNine_list
AnimateList9AndCueNine_to_AnimateAndCueNine_list:
    jmp AnimateAndCueNine_list

; @original BlinkScrollFlag 6B:8A6E
; WHAT IT DOES: An object handler: counts frames in OBJ->f34b8 and sets the scroll's X high byte
; to 1 once the count's low seven bits reach $78, else 0.
; HOW: OBJ->state set to 1 on the first frame; OBJ->f34b8 counted; the compare's carry rotated in.
; Entry: X the object. Exit: A 0 or 1, N and Z from it, C clear.
BlinkScrollFlag:
.a8
.i8
    lda OBJ_STATE,x
    bne BlinkScrollFlag_at0
    inc OBJ_STATE,x
BlinkScrollFlag_at0:
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    and #$7F
    cmp #$78
    CLA_KEEP
    rol a
    sta ScrollX+1
    rts

; @original NudgeScrollIn 6B:8AF0
; WHAT IT DOES: An object handler with three states: the first frame only advances; state 1 adds one
; to the scroll's X low byte and, when it wraps, one to the Y high byte and goes on; state 2 adds one
; a frame until it reaches $80 and goes on.
; HOW: OBJ->state decremented by the original's DEC A to tell the states apart; the scroll bytes by
; INC.
; Entry: X the object. Exit: as the last test left them.
NudgeScrollIn:
.a8
.i8
    lda OBJ_STATE,x
    bne NudgeScrollIn_at0
    inc OBJ_STATE,x
    rts
NudgeScrollIn_at0:
    dec a
    bne NudgeScrollIn_at1
    inc ScrollX
    bne NudgeScrollIn_at2
    inc ScrollY+1
    inc OBJ_STATE,x
NudgeScrollIn_at2:
    rts
NudgeScrollIn_at1:
    dec a
    bne NudgeScrollIn_at3
    inc ScrollX
    lda ScrollX
    cmp #$80
    bne NudgeScrollIn_at2
    inc OBJ_STATE,x
NudgeScrollIn_at3:
    rts

; @original DropAndShakeScreen 6B:8B19
; WHAT IT DOES: An object handler with three states: the first frame gives the object a downward
; speed and the scroll's Y low byte $FF; state 1 speeds the object up and moves the scroll and
; the object down until the scroll runs out, then cues script 10 and waits $10 frames; state 2
; shakes the scroll sideways by a random amount each frame until the wait ends, then clears it.
; HOW: OBJ->state; OBJ->vy and OBJ->y_frac; SCROLL->y_lo, x_lo and x_hi; StartScriptSlotKind1;
; NextRandom; OBJ->f34b8 the wait. 16-bit: the speed's add of $0040 is one 16-bit add; the fraction and the scroll's low byte (put together with xba) less the speed word are one 16-bit subtract, C (no borrow) kept to the BCS by YKEEP; ScrollX and ScrollY are written by byte (byte data). Also 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: as the last test left them.
DropAndShakeScreen:
.a8
.i8
    lda OBJ_STATE,x
    bne DropAndShakeScreen_at0
    inc OBJ_STATE,x
    lda #$02
    WY
    sta OBJ_VY+1,y
    YKEEP
    lda #$FF
    sta ScrollY
    rts
DropAndShakeScreen_at0:
    dec a
    beq :+
    jmp DropAndShakeScreen_at1
:
    WY
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0040                  ; the speed down by $40: one 16-bit add
    sta OBJ_VY,y
    sep #$20
.a8
    lda ScrollY
    xba
    lda OBJ_Y_FRAC,x            ; B:A the scroll's low byte over the fraction
    rep #$20
.a16
    sec
    sbc OBJ_VY,y                ; less the speed word
    sep #$20
.a8
    sta OBJ_Y_FRAC,x
    xba
    sta ScrollY
    YKEEP                       ; C (no borrow) and the other flags kept
    bcs DropAndShakeScreen_at3
    stz ScrollY
    phx
    ldx #$01
    lda #$0A
    CALL VecStartScriptSlotKind1
    plx
    lda #$10
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
DropAndShakeScreen_at3:
    rts
DropAndShakeScreen_at1:
    dec a
    bne DropAndShakeScreen_at3
    CALL VecNextRandom
    and #$07
    asl a
    sta ScrollX
    stz ScrollX+1
    dec OBJ_WORK_D,x
    bne DropAndShakeScreen_at3
    stz ScrollX
    stz ScrollX+1
    inc OBJ_STATE,x
    rts

; @original BreakApartOnFrame 6B:8B85
; WHAT IT DOES: An object handler: on its first frame sets picture kind 3; then steps frame list 2
; and when the picture reaches frame $0D starts script 8 on slot 1 and scatters debris.
; HOW: OBJ->state; ObjectFrameList(2); OBJ->frame; StartScriptSlotKind1; ScatterDebris.
; Entry: X the object. Exit: as the last test left them.
BreakApartOnFrame:
.a8
.i8
    lda OBJ_STATE,x
    bne BreakApartOnFrame_at0
    lda #$03
    sta OBJ_SPRITE_SET,x
BreakApartOnFrame_at2:
    inc OBJ_STATE,x
    rts
BreakApartOnFrame_at0:
    dec a
    bne BreakApartOnFrame_at1
    lda #$02
    jsr ObjectFrameList
    beq BreakApartOnFrame_at2
    bcc BreakApartOnFrame_at1
    lda OBJ_FRAME,x
    cmp #$0D
    bne BreakApartOnFrame_at1
    phx
    ldx #$01
    lda #$08
    CALL VecStartScriptSlotKind1
    plx
    jmp ScatterDebris
BreakApartOnFrame_at1:
    rts

; @original ScatterDebris 6B:8BB3
; WHAT IT DOES: Fills the objects from 4 to $1E with pieces flying out, each from a table of four
; bytes: its X place and speed, its Y place and speed, a random Y fraction, a frame.
; HOW: Per object, from $1E down to 4: ClearObject, the table's bytes into OBJ->x_lo, vx, y_lo, vy_hi,
; the frame; NextRandom into OBJ->vy_lo; the object's picture kind 3 and kind 8. 16-bit: the X speed (table byte less $80, sign extended and doubled) is one 16-bit shift stored as a word; the places and the Y speed's high byte are byte stores into the words (byte data). Also 16-bit: OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X kept on the stack across it (a typed caller passes its own). Exit: A 8, Z clear, N
; clear, C as the last compare left it (set), Y 4 less than the table's last index; X kept.
ScatterDebris:
.a8
.i8
    phx
    ldx #$1E
    CLY_KEEP
ScatterDebris_at1:
    CALL VecClearObject
    phx
    txa
    asl a
    tax                         ; X the slot doubled for the words
    lda DebrisTable,y
    sta OBJ_X,x                 ; the low byte (the high byte is 0 from ClearObject)
    sec
    sbc #$80
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc ScatterDebris_at0
    ora #$FF00                  ; the speed sign extended
ScatterDebris_at0:
    asl a                       ; and doubled: one 16-bit shift
    sta OBJ_VX,x
    sep #$20
.a8
    iny
    lda DebrisTable,y
    sta OBJ_Y,x
    iny
    lda DebrisTable,y
    sta OBJ_VY+1,x
    plx
    CALL VecNextRandom
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VY,x
    plx
    iny
    lda DebrisTable,y
    sta OBJ_FRAME,x
    iny
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$08
    sta OBJ_KIND,x
    dex
    cpx #$03
    beq :+
    jmp ScatterDebris_at1
:
    plx
    rts

; @original FallAndClear 6B:8C6A
; WHAT IT DOES: An object handler: after its first frame the object moves by its speed, its Y speed
; grows by $20 a frame, and once it is below the screen's middle, past $80, the object is cleared.
; HOW: OBJ->state; ApplyVelocity; OBJ->vy; OBJ->y_hi and OBJ->y_lo; ClearObject as a tail jump. 16-bit: the speed's add of $0020 is one 16-bit add; OBJ_Y's high byte and low byte are tested on their own (byte data). Also 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: as the last test left them.
FallAndClear:
.a8
.i8
    lda OBJ_STATE,x
    bne FallAndClear_at0
    inc OBJ_STATE,x
FallAndClear_rts:
    rts
FallAndClear_at0:
    CALL VecApplyVelocity
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0020                  ; the speed down by $20: one 16-bit add
    sta OBJ_VY,y
    sep #$20
.a8
    ply
    WY
    lda OBJ_Y+1,y
    YKEEP
    bmi FallAndClear_rts
    beq FallAndClear_rts
    WY
    lda OBJ_Y,y
    YKEEP
    cmp #$80
    bcs :+
    jmp FallAndClear_rts
:
    JUMP VecClearObject

; @original IntroSceneObject 6B:8C95
; WHAT IT DOES: An object handler of five states: it starts script 11 on slot 2 and script 6 on slot 1
; and swaps two script slots' scripts, then rises, steps frame list 3, and eases the scroll in two
; stages by $E steps.
; HOW: OBJ->state; StartScriptSlotKind1 and StartScriptSlotKind4 with X on the stack;
; ApplyVelocity; ObjectFrameList(3); SCROLL->y_lo counted down by two.
; Entry: X the object. Exit: as the last test left them.
IntroSceneObject:
.a8
.i8
    lda OBJ_STATE,x
    bne IntroSceneObject_at0
    inc OBJ_STATE,x
    lda #$FF
    WY
    sta OBJ_VY+1,y
    YKEEP
    lda #$2F
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc ScrollX+1
    inc ScrollY+1
    phx
    ldx #$02
    lda #$0B
    CALL VecStartScriptSlotKind1
    ldx #$01
    lda #$06
    CALL VecStartScriptSlotKind4
    lda ScriptSlotScript+2
    ldx ScriptSlotScript
    stx ScriptSlotScript+2
    sta ScriptSlotScript
    plx
    rts
IntroSceneObject_at0:
    dec a
    bne IntroSceneObject_at1
    CALL VecApplyVelocity
    WY
    lda OBJ_Y,y
    YKEEP
    bmi IntroSceneObject_at2
    inc OBJ_STATE,x
    rts
IntroSceneObject_at1:
    dec a
    bne IntroSceneObject_at4
    lda #$03
    jsr ObjectFrameList
    bne IntroSceneObject_at2
    inc OBJ_STATE,x
    rts
IntroSceneObject_at4:
    dec a
    bne IntroSceneObject_at3
    CALL VecApplyVelocity
    stz ScrollY+1
    dec ScrollY
    dec ScrollY
    bne IntroSceneObject_at2
    dec ScrollX+1
    inc ScrollY+1
    inc OBJ_STATE,x
IntroSceneObject_at2:
    rts
IntroSceneObject_at3:
    dec a
    bne IntroSceneObject_at2
    CALL VecApplyVelocity
    stz ScrollY+1
    dec ScrollY
    dec ScrollY
    bne IntroSceneObject_at2
    inc OBJ_STATE,x
    rts

; @original RiseAndFallObject 6B:8D1C
; WHAT IT DOES: An object handler of five stages: it shows picture kind 3 and moves the scroll in,
; waits $10 frames, steps frame list 4 and then 5 (stopping to set a cue), and from then on steps
; list 6 and moves the object until it is above the screen, when it is cleared.
; HOW: OBJ->state; OBJ->life_timer; ObjectFrameList; ApplyVelocity; ClearObject as a tail jump.
; Entry: X the object. Exit: as the last test left them.
RiseAndFallObject:
.a8
.i8
    lda OBJ_STATE,x
    bne RiseAndFallObject_at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    inc ScrollX+1
    lda #$FF
    WY
    sta OBJ_VY+1,y
    YKEEP
    lda #$10
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts
RiseAndFallObject_at0:
    dec a
    bne RiseAndFallObject_at1
    dec OBJ_WORK_D,x
    bne RiseAndFallObject_at2
    lda #$04
    sta OBJ_WORK_D,x
    stz ScrollX+1
RiseAndFallObject_at4:
    inc OBJ_STATE,x
RiseAndFallObject_at2:
    rts
RiseAndFallObject_at1:
    dec a
    bne RiseAndFallObject_at3
    lda #$04
    jsr ObjectFrameList
    beq RiseAndFallObject_at4
    rts
RiseAndFallObject_at3:
    dec a
    bne RiseAndFallObject_at5
    lda #$05
    jsr ObjectFrameList
    bne RiseAndFallObject_at2
    dec OBJ_WORK_D,x
    bne RiseAndFallObject_at2
    lda #$0B
    sta OBJ_KIND+30
    inc OBJ_STATE,x
    rts
RiseAndFallObject_at5:
    dec a
    bne RiseAndFallObject_at5
    lda #$06
    jsr ObjectFrameList
    CALL VecApplyVelocity
    WY
    lda OBJ_Y+1,y
    YKEEP
    bpl RiseAndFallObject_at2
    JUMP VecClearObject

; @original DriftAndClearObject 6B:8D81
; WHAT IT DOES: An object handler: on its first frame it sets a slow rightward speed; after that it
; steps frame list 6 (7 once it is past $50 down), moves, slows its upward speed by 4 a frame,
; and clears itself once above the screen.
; HOW: OBJ->state; OBJ->y_lo; ObjectFrameList; ApplyVelocity; OBJ->vy; ClearObject as a tail jump. 16-bit: the upward speed slowed by 4 is one 16-bit subtract (OBJ_VX's high byte is incremented as a byte). Also 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: as the last test left them.
DriftAndClearObject:
.a8
.i8
    lda OBJ_STATE,x
    bne DriftAndClearObject_at0
    WX
    inc OBJ_VX+1,x
    XKEEP
    lda #$40
    WY
    sta OBJ_VX,y
    YKEEP
    inc OBJ_STATE,x
DriftAndClearObject_at4:
    rts
DriftAndClearObject_at0:
    WY
    lda OBJ_Y,y
    YKEEP
    cmp #$50
    bcs DriftAndClearObject_at1
    lda #$06
    bra DriftAndClearObject_at2
DriftAndClearObject_at1:
    lda #$07
DriftAndClearObject_at2:
    jsr ObjectFrameList
    CALL VecApplyVelocity
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    sec
    sbc #$0004                  ; the upward speed slowed by 4: one 16-bit subtract
    sta OBJ_VY,y
    sep #$20
.a8
    ply
    WY
    lda OBJ_Y+1,y
    YKEEP
    bmi :+
    jmp DriftAndClearObject_at4
:
    JUMP VecClearObject

; @original SplitScreenObject 6B:8DBB
; WHAT IT DOES: An object handler of four states: it starts a raster effect and the two halves of
; the scene (objects $10 and $11) drifting apart, waits for them, then moves both, counts the effect
; and the scroll down, clears both and moves the scroll, and last counts the scroll out.
; HOW: OBJ->state; ZP->raster_effect; SCROLL->y_lo and x_hi; ApplyVelocity and ClearObject on $10
; and $11 with X on the stack.
; Entry: X the object. Exit: as the last test left them.
SplitScreenObject:
.a8
.i8
    lda OBJ_STATE,x
    bne SplitScreenObject_at0
    inc OBJ_STATE,x
    dec OBJ_VX+33
    inc OBJ_VX+35
    lda #$40
    sta OBJ_WORK_D,x
    lda #$12
    sta <zRasterEffect
    stz <zRasterArg
    lda #$38
    sta ScrollY+4
    inc ScrollX+1
    lda #$68
    sta ScrollY
    rts
SplitScreenObject_at0:
    dec a
    bne SplitScreenObject_at1
    dec OBJ_WORK_D,x
    bne SplitScreenObject_at2
    inc OBJ_STATE,x
    rts
SplitScreenObject_at1:
    dec a
    bne SplitScreenObject_at3
    phx
    ldx #$10
    CALL VecApplyVelocity
    inx
    CALL VecApplyVelocity
    plx
    lda <zRasterEffect
    beq SplitScreenObject_at4
    dec ScrollY+4
    bne SplitScreenObject_at4
    stz <zRasterEffect
SplitScreenObject_at4:
    dec ScrollY
    bne SplitScreenObject_at2
    phx
    ldx #$10
    CALL VecClearObject
    inx
    CALL VecClearObject
    plx
    stz ScrollX+1
    inc ScrollY+1
    inc OBJ_STATE,x
SplitScreenObject_at2:
    rts
SplitScreenObject_at3:
    dec a
    bne SplitScreenObject_at5
    stz ScrollY+1
    dec ScrollY
    bne SplitScreenObject_at2
    inc OBJ_STATE,x
    rts
SplitScreenObject_at5:
    dec a
    bne SplitScreenObject_at5
    rts

; @original FlingObjectRight 6B:8E34
; WHAT IT DOES: An object handler: it shows picture kind 3 with a rightward speed, then moves while
; stepping frame lists $0A and $0B in turn, flicks its speed to a hard upward one, and ends on
; list $0D.
; HOW: OBJ->state; ApplyVelocity; ObjectFrameList; OBJ->life_timer counted down to 0 between lists. 16-bit: the flick's Y speed $FFFF is one 16-bit store (the X speed's low byte is a byte store). Also 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: as the last test left them.
FlingObjectRight:
.a8
.i8
    lda OBJ_STATE,x
    bne FlingObjectRight_at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$70
    WY
    sta OBJ_VX,y
    YKEEP
FlingObjectRight_at5:
    lda #$08
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
FlingObjectRight_at2:
    rts
FlingObjectRight_at0:
    dec a
    bne FlingObjectRight_at1
    CALL VecApplyVelocity
    lda #$0A
    jsr ObjectFrameList
    bne FlingObjectRight_at2
    dec OBJ_WORK_D,x
    bne :+
    jmp FlingObjectLeft_at0
:
    rts
FlingObjectRight_at1:
    dec a
    bne FlingObjectRight_at3
    CALL VecApplyVelocity
    lda #$0B
    jsr ObjectFrameList
    bne FlingObjectRight_at2
    dec OBJ_WORK_D,x
    beq FlingObjectRight_at4
    rts
FlingObjectRight_at3:
    lda #$0D
    jmp ObjectFrameList
FlingObjectRight_at4:
    lda #$01
    WY
    sta OBJ_VX,y
    YKEEP
    WY
    rep #$20
.a16
    lda #$FFFF
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    jmp FlingObjectRight_at5

; @original FlingObjectLeft 6B:8E86
; WHAT IT DOES: The mirror of FlingObjectRight: leftward, with frame lists $0A, $0C and $0D.
; HOW: OBJ->state; ApplyVelocity; ObjectFrameList; OBJ->life_timer counted down to 0 between lists. 16-bit: as FlingObjectRight (the Y speed $FFFF); the decrements of the high bytes are byte operations. Also 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: as the last test left them.
FlingObjectLeft:
.a8
.i8
    lda OBJ_STATE,x
    bne FlingObjectLeft_at1
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$90
    WY
    sta OBJ_VX,y
    YKEEP
    WX
    dec OBJ_VX+1,x
    XKEEP
FlingObjectLeft_at2:
    lda #$08
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
FlingObjectLeft_at4:
    rts
FlingObjectLeft_at0:
    lda #$B0
    WY
    sta OBJ_VY,y
    YKEEP
    WX
    dec OBJ_VY+1,x
    XKEEP
    bra FlingObjectLeft_at2
FlingObjectLeft_at1:
    dec a
    bne FlingObjectLeft_at3
    CALL VecApplyVelocity
    lda #$0A
    jsr ObjectFrameList
    bne FlingObjectLeft_at4
    dec OBJ_WORK_D,x
    beq FlingObjectLeft_at0
    rts
FlingObjectLeft_at3:
    dec a
    beq :+
    jmp FlingObjectRight_at3
:
    CALL VecApplyVelocity
    lda #$0C
    jsr ObjectFrameList
    bne FlingObjectLeft_at4
    dec OBJ_WORK_D,x
    beq FlingObjectLeft_at5
    rts
FlingObjectLeft_at5:
    lda #$FF
    WY
    sta OBJ_VX,y
    rep #$20
.a16
    lda #$FFFF
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    jmp FlingObjectLeft_at2

; @original ObjectFrameList 6B:8EDE
; WHAT IT DOES: Steps an object's animation along the list a scene table names: the list's
; address is read from a table by A, and StepObjectFrames runs on it.
; HOW: A doubled indexes the table; its two bytes go to zTemp10 and zTemp11; StepObjectFrames as a.
; tail jump. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: A the list, X the object. Exit: as StepObjectFrames; X kept.
ObjectFrameList:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda FrameLists,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames
