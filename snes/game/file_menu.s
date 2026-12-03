; The file menu's pages and steps: asm/rondo/menu/file_menu.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md and
; snes/game/player_input.s's head. The video chip's writes (the tile rows, the digits, the video addresses), the bank mapping, the
; CD, the sound driver, the backup memory and the colour fade are hardware (snes/game/hw/file_menu.txt): a routine that mixes them
; with decisions is split and CALLs the hardware half; a routine that is only hardware is not converted.
;
; The save buffer and the menu's bytes (SaveBuffer, SaveScoreTotal, MenuSlot*, MenuName..., MenuPadRepeatBits) are in BW-RAM bank
; $42, reached with 24-bit f: addressing. Long addressing has no Y index and no LDX, LDY, STZ, INC or DEC: X carries the index
; (PHX, TYX, PLX in the macros below) and the value goes through A. The page routines' tables (the original's words after the JSR to
; MenuStepDispatch) are written after the JSR, as the routines' addresses. Strings and animation lists the original points at are
; this file's tables (@disc below): the glyph strings are drawn by DrawGlyphText and the lists stepped by StepObjectFrames from the
; pointer in zTemp00-01 / zTemp10-11, both read in this file's data bank.

.p816
.include "state.inc"
.include "build/snes/native/scenes/scenes_text.inc"   ; the text layer's SNES constants (tools/snes/native/scenes.py)
.include "huc.inc"
.include "batch1.inc"
.include "slot.inc"

; sta f:name,y: the long form has no Y index, so X carries it. A, X, Y and every flag kept.
.macro STA_LONG_Y name
    php
    phx
    tyx
    sta f:name,x
    plx
    plp
.endmacro

; lda f:name,y: A, N and Z from the byte, X, Y, C, V and the other flags kept.
.macro LDA_LONG_Y name
    php
    phx
    tyx
    lda f:name,x
    plx
    plp
    ora #$00
.endmacro

; The original's $3D00 and $3D10: the map's flags and the position the map was entered with.
MapStart = StageVramBuffer+16

.export FileMenuReadSave, FileMenuStartScreen, FileMenuPickEmpty, FileMenuPickUsed
.export FileMenuEraseStart, FileMenuEraseWait, FileMenuCopyPickFrom, FileMenuCopyDrawRows
.export FileMenuCopyPickTo, FileMenuCopyCancel, FileMenuCopyMake, FileMenuCharacterPage
.export NameEntryStart, NameEntryType, NameEntryEnd, NameUseDefault
.export FileMenuListStart, FileMenuListDraw, FileMenuListLeave, FileMenuSlideStart
.export FileMenuSlideDraw, FileMenuSlideLeft, FileMenuSlideEnd, FileMenuReturnPage
.export FileMenuBackStart, FileMenuSlidePrepare, FileMenuSlideBackStart, FileMenuSlideBack
.export FileMenuBackToStart, FileMenuOpenStart, FileMenuOpenSlots, FileMenuOpenPick
.export DrawSlotMenu, OfferSlotCommands, DrawSlotMenuGreyed, DrawUsedSlotRows
.export DrawSlotRows, DrawSlotMark, SlotScoreReaches, DrawSlotRecord
.export SlotEntryTest, DrawRecordList, DrawUnknownName, DrawEntryName
.export AnimateCharacterChoice, AnimateCharacterPortrait, FileMenuReadSavePage, FileMenuErasePage
.export FileMenuCopyPage, FileMenuNamePage, FileMenuListPage, FileMenuSlidePage
.export FileMenuBackPage, FileMenuBackToStartPage, FileMenuOpenPage, PlaceMenuPortraits
.export PlaceMenuMarks, AnimateMenuMarks, MusicSelectStep, FileMenuLeaveStep
.export FileMenuNoticePage, FileMenuNoticeStart, FileMenuNoticeDraw, FileMenuNoticeWait
.export DrawMenuNotice, FileMenuShopPage, FileMenuShopStart, PlaceShopCursor
.export FileMenuShopStep, MoveShopCursor, ShowShopLine, HideShopLine
.export FileMenuMapPage, FileMenuMapStart, FileMenuMapDraw, FileMenuMapStep
.export FileMenuMapLeaveStart, FileMenuMapLeaveObjects, FileMenuMapLeaveList, FileMenuMapLeaveDraw
.export MoveOnMap, PlaceMapBackground, PlaceMapMarks, LightMapMarks
.export PlaceMapPath, PutOutMapMarks, MoveMapCursor, BlinkMapMarks
.export AnimateMapPath, DrawMapStrings, FileMenuFrame

.segment "CODE"
.a8
.i8

; @disc load scene
; @disc bytes SlotOffsets 6B:9252 3
; @disc bytes StartStages 6B:9574 13
; @disc bytes StartStagesHeld 6B:9581 13
; @disc bytes NameCheat 6B:97EF 8
; @disc bytes DefaultNames 6B:980D 24
; @disc bytes ListByItem 6B:9964 8
; @disc bytes KindByItem 6B:9A30 8
; @disc bytes PictureByCharacter 6B:9A38 2
; @disc bytes CursorByItem 6B:9AFF 8
; @disc bytes RecordScores 6F:AD01 30
; @disc bytes EntryOffsets 6F:B90A 13
; @disc bytes EntryMasks 6F:B917 13
; @disc bytes ClearedMasks 6F:B993 14
; @disc bytes PortraitXs 6F:B049 2
; @disc bytes MarkXs 6F:B066 2
; @disc bytes MusicTracks 6F:B705 13
; @disc bytes ShopStages 6F:B881 14
; @disc bytes ShopFrames 6F:B8E9 2
; @disc bytes MapObjectFrames 6F:AEDF 2
; @disc bytes MapCursorX 6F:AFF0 14
; @disc bytes MapCursorY 6F:AFFE 14
; @disc bytes MapPaths 6F:B0EF 13
; @disc bytes MapPathX 6F:B0FC 13
; @disc bytes MapPathY 6F:B109 13
; @disc bytes MapLinks 6F:B13B 13
; @disc bytes MapBlinkFrames 6F:B1A8 14
; @disc bytes MapCursorList 6F:B177 5
; @disc bytes MapNeighbourData 6F:AF55 78
; @disc ptrs MapNeighbours 6F:AF49 6
; @disc bytes MapPathListData 6F:B1D2 39
; @disc ptrs MapPathLists 6F:B1CC 3
; @disc bytes EntryNameData 6F:BA69 180
; @disc ptrs EntryNames 6F:BA4B 14
; @disc ptrs UnknownName 6F:BA67 1
; @disc bytes PortraitListData 6F:BC9C 120
; @disc ptrs PortraitLists 6F:BC90 4
; @disc ptrs PortraitFlashLists 6F:BC98 2


; @original FileMenuReadSave 6B:9265
; WHAT IT DOES: Page 0, step 0: the game state wiped, the backup file read. Read: the menu's music (track $0E) starts,
; the slots' characters and marks are cleared and each slot's progress found, and the step goes on. Not formatted: the
; memory is formatted, then as for no file. No file: an empty file ($90 zero bytes) is written; written, as for read;
; no room, page $0D with ContinueChoice 0. A bad file (2): page $0D with ContinueChoice 1. Any other answer to the
; write: the game stops in a loop that never ends.
; HOW: ResetGameState, BackupRead, its answer through TAX, DEC and INX; BackupFormat; a loop of STZ over SaveBuffer;
; BackupWrite; CdPlayRepeat; SlotLastClearedFlag for zSaveSlot 0, 1 and 2; MenuStepAdvance or SetMenuPage.
; WAITS: yes: in ResetGameState (the vertical blank) and CdPlayRepeat (the drive); the stack there is this routine's
; caller's return and the call's two bytes. A write that fails other than for room waits for ever (BRA to itself).
; Entry: from MenuStepDispatch. Exit, read or written: as MenuStepAdvance, X the third slot's progress, Y, C and V as
; SlotLastClearedFlag leaves them. Page $0D: A 0, N and Z from $0D, X the answer plus one (bad file) or the write's
; answer (no room), Y, C and V as BackupRead or BackupWrite leaves them.
; HOW (port): the backup calls and the music start are CALLs; the save buffer and the menu's bytes are in BW-RAM bank $42 (24-bit, f:), zeroed through A; X carries the count where the long form has no Y.
FileMenuReadSave:
.a8
.i8
    CALL VecResetGameState
    CALL VecBackupRead
    tax
    beq FileMenuReadSave_at0
    dec a
    beq FileMenuReadSave_at1
    inx
    beq FileMenuReadSave_at2
    lda #$01
    sta ContinueChoice
    lda #$0D
    JUMP SetMenuPage
FileMenuReadSave_at0:
    lda #$0E
    CALL VecCdPlayRepeat
    lda #$00
    sta f:MenuSlotCharacter
    sta f:MenuSlotCharacter+1
    sta f:MenuSlotCharacter+2
    sta f:MenuSlotMusic
    sta f:MenuSlotMusic+1
    sta f:MenuSlotMusic+2
    sta <zSaveSlot
    CALL SlotLastClearedFlag
    txa
    sta f:MenuSlotProgress
    inc <zSaveSlot
    CALL SlotLastClearedFlag
    txa
    sta f:MenuSlotProgress+1
    inc <zSaveSlot
    CALL SlotLastClearedFlag
    txa
    sta f:MenuSlotProgress+2
    JUMP MenuStepAdvance
FileMenuReadSave_at2:
    CALL VecBackupFormat
FileMenuReadSave_at1:
    ldx #$00
    lda #$00
FileMenuReadSave_at3:
    sta f:SaveBuffer,x
    inx
    cpx #$90
    bne FileMenuReadSave_at3
    CALL VecBackupWrite
    tax
    beq FileMenuReadSave_at0
    dec a
    beq FileMenuReadSave_at4
FileMenuReadSave_at5:
    bra FileMenuReadSave_at5
FileMenuReadSave_at4:
    lda #$00
    sta ContinueChoice
    lda #$0D
    JUMP SetMenuPage


; @original FileMenuStartScreen 6B:92CF
; WHAT IT DOES: Page 0, step 1: every event flag cleared, list $0D started on channel 0, lists 0 and 1 on channels 7
; and 6 as kind 3, and the menu goes on to page 1.
; HOW: EventFlagsClear, StartListChannel0Kind2, StartListChannelKind3 twice, MenuPageAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: A 0, X 6, N and Z from the new page; Y, C and V kept.
; HOW (port): the calls in turn; the tail jump is a JUMP.
FileMenuStartScreen:
.a8
.i8
    CALL EventFlagsClear
    lda #$0D
    CALL VecStartListChannel0Kind2
    ldx #$07
    lda #$00
    CALL VecStartListChannelKind3
    ldx #$06
    lda #$01
    CALL VecStartListChannelKind3
    JUMP MenuPageAdvance


; @original MenuPickSlot 6B:92F5
; WHAT IT DOES: The pick of a slot on the pages that choose one: the cursor moves by the pad and shakes; on button I over
; a slot (cursor values 9 to 11) it answers whether the slot has data. Button I over item 8, or no button I, ends the
; caller's step: back to page 8 on button II. Button I over item $0C: back to page 8.
; HOW: CursorMoveByPad (menu 1), JitterCursorObjects, the trigger's bit 0, the cursor value (OBJ->work_d of object 0)
; compared; EventBitTest with the slot number as a tail jump. The ends that leave the step pull the caller's return
; address (two PLA) and go to MenuBackOnButtonII or MenuBackToPageEight, so they return to the caller's caller.
; WAITS: no.
; Entry: nothing. Exit, a slot: as EventBitTest (Z set: no data), V from the slot number's subtract. Otherwise the
; caller's frame is dropped: as MenuBackOnButtonII or MenuBackToPageEight, X, Y, C and V as JitterCursorObjects
; left them (C set by the compare with $0C on its path).
; HOW (port): the two PLA drop the caller's return address (a JSR within this file), so the JUMPs return to the caller's caller as the original's tail jumps do; the end that falls into MenuBackOnButtonII is a JUMP to it.
MenuPickSlot:
.a8
.i8
    ldy #$01
    CALL CursorMoveByPad
    CALL JitterCursorObjects
    lda BiosJoyTrigger
    and #$01
    beq MenuPickSlot_at0
    lda OBJ_WORK_D
    cmp #$08
    beq MenuPickSlot_at0
    cmp #$0C
    beq MenuPickSlot_at1
    sec
    sbc #$08
    JUMP EventBitTest
MenuPickSlot_at1:
    pla
    pla
    JUMP MenuBackToPageEight
MenuPickSlot_at0:
    pla
    pla
    JUMP MenuBackOnButtonII


; @original FileMenuPickEmpty 6B:9327
; WHAT IT DOES: Page 3: a slot with no data is picked (one with data is refused), and becomes the selected file; page 9.
; HOW: MenuPickSlot; on Z clear MenuBackOnButtonII; the cursor value less 8 into MenuSelectedSlot; SetMenuPage 9.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuPickSlot's dropped ends, as MenuBackOnButtonII, or A 0, N and Z from 9, C
; and V from the subtract; X and Y as MenuPickSlot left them.
; HOW (port): the branch to MenuBackOnButtonII (another file) is a skip over a JUMP; FileMenuPickEmpty_end is the original's $932C, which FileMenuPickUsed branches to.
FileMenuPickEmpty:
.a8
.i8
    jsr MenuPickSlot
    beq FileMenuPickEmpty_end
    JUMP MenuBackOnButtonII
FileMenuPickEmpty_end:
    lda OBJ_WORK_D
    sec
    sbc #$08
    sta f:MenuSelectedSlot
    lda #$09
    JUMP SetMenuPage


; @original FileMenuPickUsed 6B:933A
; WHAT IT DOES: Page 4: a slot with data is picked (an empty one is refused), and becomes the selected file; page 9.
; HOW: MenuPickSlot; on Z set MenuBackOnButtonII; else the end of FileMenuPickEmpty ($932C).
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as FileMenuPickEmpty.
; HOW (port): as the original: on Z set MenuBackOnButtonII (a JUMP), else the end of FileMenuPickEmpty.
FileMenuPickUsed:
.a8
.i8
    jsr MenuPickSlot
    bne FileMenuPickEmpty_end
    JUMP MenuBackOnButtonII


; @original FileMenuEraseStart 6B:934A
; WHAT IT DOES: Page 5, step 0: a slot with data is picked for erasing; its text row is overwritten with eight tiles
; $10FF, sound $3C plays, the erase count is set to $80 frames and the step goes on.
; HOW: MenuPickSlot; on Z set MenuBackOnButtonII. The slot's row address from TEXT_ROW_ADDRESSES (rows 3 to 5) is
; written to the VDC after SelectVramWriteAddress; SelectVramData; eight ST1 $FF, ST2 $10; SoundCommand; ERASE_TIMER;
; MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuPickSlot's dropped ends, as MenuBackOnButtonII, or as MenuStepAdvance
; with Y the row index doubled, X, C and V as SoundCommand leaves them.
; HOW (port): the row's video address and the eight blank tiles are the hardware half FileMenuEraseStartRow (Y the row index doubled, kept); the count is stored through A (BW-RAM bank $42).
FileMenuEraseStart:
.a8
.i8
    jsr MenuPickSlot
    bne FileMenuEraseStart_at0
    JUMP MenuBackOnButtonII
FileMenuEraseStart_at0:
    lda OBJ_WORK_D
    sec
    sbc #$09
    asl a
    tay
    CALL FileMenuEraseStartRow
    lda #$3C
    CALL VecSoundCommand
    lda #$80
    sta f:MenuPadRepeatBits+4
    JUMP MenuStepAdvance


; @original FileMenuEraseWait 6B:937F
; WHAT IT DOES: Page 5, step 1: the cursor shakes while the erase count runs down. Button II stops it: the slot's name
; is drawn back. At zero the slot is erased: its character and mark go to zero, its $30 bytes of the backup file are
; cleared, its event bit is taken out, its row's colours set back and its text row blanked. Either way the menu goes
; back to step 0.
; HOW: JitterCursorObjects; the trigger's bit 1; ERASE_TIMER counted down; the slot number from the cursor value;
; STZ over its bytes; EventBitClear, RecolorTextRun, BlankTextRow; or DrawSlotName; zField80 counted down.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit, counting: N and Z from the count, the rest as JitterCursorObjects left them.
; Otherwise N and Z from the step, A, X, Y, C and V as BlankTextRow or DrawSlotName leaves them.
; HOW (port): the slot's bytes are reached through X (long addressing has no Y index) with Y the byte counter; the stores of the zero go through A.
FileMenuEraseWait:
.a8
.i8
    CALL JitterCursorObjects
    lda BiosJoyTrigger
    and #$02
    beq FileMenuEraseWait_at3
    jmp FileMenuEraseWait_at0
FileMenuEraseWait_at3:
    lda f:MenuPadRepeatBits+4
    dec a
    sta f:MenuPadRepeatBits+4
    bne FileMenuEraseWait_at1
    lda OBJ_WORK_D
    sec
    sbc #$08
    tay
    tax
    lda #$00
    sta f:MenuSlotProgress-1,x
    sta f:MenuSlotCharacter-1,x
    ldx SlotOffsets-1,y
    ldy #$00
FileMenuEraseWait_t93A0:
    sta f:SaveBuffer,x
    inx
    iny
    cpy #$30
    bne FileMenuEraseWait_t93A0
    lda OBJ_WORK_D
    sec
    sbc #$08
    CALL EventBitClear
    lda OBJ_WORK_D
    dec a
    dec a
    ldy #$00
    CALL RecolorTextRun
    lda OBJ_WORK_D
    sec
    sbc #$06
    CALL BlankTextRow
FileMenuEraseWait_at2:
    dec <zField80
FileMenuEraseWait_at1:
    rts
FileMenuEraseWait_at0:
    lda OBJ_WORK_D
    sec
    sbc #$06
    CALL DrawSlotName
    bra FileMenuEraseWait_at2


; @original FileMenuCopyPickFrom 6B:93E2
; WHAT IT DOES: Page 6, step 0: the cursor moves by the pad over the copy page's items; button I over a slot with data
; (cursor values $0E to $10) makes it the slot copied from, draws the copy list for it and goes on a step. Item $11, or
; an empty slot, or no button I: back to page 8 (an empty slot and no press only on button II).
; HOW: CursorMoveByPad (menu 2), the trigger's bit 0, the cursor value compared with $11; less $0D to MenuCopyFrom;
; EventBitTest; StartListChannelKind3 with the value less $0C on channel 0; MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuBackOnButtonII, MenuBackToPageEight (C set from the compare) or
; MenuStepAdvance (X 0, Y the event byte, C and V from the subtract).
; HOW (port): the branches to MenuBackOnButtonII and MenuBackToPageEight (other files) are JUMPs.
FileMenuCopyPickFrom:
.a8
.i8
    ldy #$02
    CALL CursorMoveByPad
    lda BiosJoyTrigger
    and #$01
    bne FileMenuCopyPickFrom_at0
    JUMP MenuBackOnButtonII
FileMenuCopyPickFrom_at0:
    lda OBJ_WORK_D
    cmp #$11
    bne FileMenuCopyPickFrom_at1
    JUMP MenuBackToPageEight
FileMenuCopyPickFrom_at1:
    sec
    sbc #$0D
    sta f:MenuCopyFrom
    CALL EventBitTest
    bne FileMenuCopyPickFrom_at2
    JUMP MenuBackOnButtonII
FileMenuCopyPickFrom_at2:
    ldx #$00
    lda OBJ_WORK_D
    sec
    sbc #$0C
    CALL VecStartListChannelKind3
    JUMP MenuStepAdvance


; @original FileMenuCopyDrawRows 6B:9416
; WHAT IT DOES: Page 6, step 1: the slots' rows drawn with the colours swapped, and the step goes on.
; HOW: DrawSlotRows with 1; MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance, the rest as DrawSlotRows leaves them.
; HOW (port): DrawSlotRows (this file) then MenuStepAdvance.
FileMenuCopyDrawRows:
.a8
.i8
    lda #$01
    jsr DrawSlotRows
    JUMP MenuStepAdvance


; @original FileMenuCopyPickTo 6B:941E
; WHAT IT DOES: Page 6, step 2: the cursor moves by the pad; button I over an empty slot (cursor values $0E to $10)
; makes it the slot copied to, draws the copy list for it, sets the copy's wait to $80 frames and goes on a step.
; Item $11: back to page 8. A slot with data, or no button I: FileMenuCopyCancel.
; HOW: CursorMoveByPad (menu 2), the trigger's bit 0, the cursor value compared with $11; less $0D to MenuCopyTo;
; EventBitTest; StartListChannelKind3 with the value less 9 on channel 0; OBJ->work_d of object $26 the wait;
; MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as FileMenuCopyCancel, MenuBackToPageEight, or MenuStepAdvance (X 0, Y the
; event byte, C and V from the subtract).
; HOW (port): as the original; the far branches to FileMenuCopyCancel are jumps.
FileMenuCopyPickTo:
.a8
.i8
    ldy #$02
    CALL CursorMoveByPad
    lda BiosJoyTrigger
    and #$01
    bne FileMenuCopyPickTo_at2
    jmp FileMenuCopyCancel
FileMenuCopyPickTo_at2:
    lda OBJ_WORK_D
    cmp #$11
    bne FileMenuCopyPickTo_at0
    JUMP MenuBackToPageEight
FileMenuCopyPickTo_at0:
    sec
    sbc #$0D
    sta f:MenuCopyTo
    CALL EventBitTest
    beq FileMenuCopyPickTo_at1
    jmp FileMenuCopyCancel
FileMenuCopyPickTo_at1:
    ldx #$00
    lda OBJ_WORK_D
    sec
    sbc #$09
    CALL VecStartListChannelKind3
    lda #$80
    sta OBJ_WORK_D+38
    JUMP MenuStepAdvance


; @original FileMenuCopyCancel 6B:9454
; WHAT IT DOES: The end of the copy page's second pick: on button II the copy is given up (the rows drawn again, list
; $17, the page's step 0); otherwise nothing.
; HOW: The trigger's bit 1; DrawSlotRows with 0, StartListChannel0Kind2, SetMenuStep 0 by JSR.
; WAITS: no.
; Entry: from FileMenuCopyPickTo. Exit, no button: A 0, Z set, N clear. Given up: A 0, X 0, N and Z clear (from the
; list start), Y and C as DrawSlotRows leaves them.
; HOW (port): as the original; FileMenuCopyCancel_giveup is its $945B (the original's cla after the branch) and FileMenuCopyCancel_at0 its RTS ($9468), both reached by FileMenuCopyMake.
FileMenuCopyCancel:
.a8
.i8
    lda BiosJoyTrigger
    and #$02
    beq FileMenuCopyCancel_at0
FileMenuCopyCancel_giveup:
    lda #$00
    jsr DrawSlotRows
    lda #$17
    CALL VecStartListChannel0Kind2
    lda #$00
    CALL SetMenuStep
FileMenuCopyCancel_at0:
    rts


; @original FileMenuCopyMake 6B:9469
; WHAT IT DOES: Page 6, step 3: when the copy's wait has run out, the slot copied from is copied to the slot copied to:
; its $30 bytes of the backup file, its progress, its character and its mark; list $18 starts on channel 1, the slot
; copied to gets its event bit, and the copy ends as FileMenuCopyCancel's (the rows, list $17, step 0).
; HOW: OBJ->work_d of object $26 counted down; the slots' offsets from SLOT_OFFSETS; zTemp00 counts the bytes; the three
; per-slot bytes; StartListChannelKind2, EventBitSet; the end at $945B.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit, waiting: N and Z from the count; A, X, Y and C kept. Copied: as FileMenuCopyCancel.
; HOW (port): the 48 bytes are copied through A with X the source and Y the destination: the long forms have no Y index, so each store moves the destination into X for a moment (PHX, TYX, PLX); the three per-slot bytes likewise.
FileMenuCopyMake:
.a8
.i8
    dec OBJ_WORK_D+38
    bne FileMenuCopyCancel_at0
    lda f:MenuCopyFrom
    tay
    ldx SlotOffsets-1,y
    lda f:MenuCopyTo
    tay
    lda SlotOffsets-1,y
    tay
    lda #$30
    sta <zTemp00
FileMenuCopyMake_at0:
    lda f:SaveBuffer,x
    phx
    tyx
    sta f:SaveBuffer,x
    plx
    inx
    iny
    dec <zTemp00
    bne FileMenuCopyMake_at0
    lda f:MenuCopyFrom
    tax
    lda f:MenuCopyTo
    tay
    lda f:MenuSlotProgress-1,x
    phx
    tyx
    sta f:MenuSlotProgress-1,x
    plx
    lda f:MenuSlotCharacter-1,x
    phx
    tyx
    sta f:MenuSlotCharacter-1,x
    plx
    lda f:MenuShowRecords,x
    phx
    tyx
    sta f:MenuShowRecords,x
    plx
    ldx #$01
    lda #$18
    CALL VecStartListChannelKind2
    lda f:MenuCopyTo
    CALL EventBitSet
    bra FileMenuCopyCancel_giveup


; @original FileMenuCharacterPage 6B:94B2
; WHAT IT DOES: Page 7, the slot's game page: the character objects animate; without button I the cursor moves and
; shakes, now and then one of objects $2F to $32 turns round (every 32 frames, one time in 16), and button II goes back
; to page 8. Button I picks the item: $14 swaps the slot's character (and the picture's), $15 page $0C, $16 and $17
; set and clear SLOT_MARK's first byte and go to page 9, $13 starts the game: Maria on a slot with no progress is
; refused (sound $41); otherwise zCharacter is the slot's, zStage the start stage for its progress (from the other
; table when pads 1 and 3 hold nothing but button I and pad 2 holds $8E), a slot's first game asks for the intro
; scenes (bit 3 of zModeEvents), and the menu goes to page $10. Any other item is taken as no press.
; HOW: AnimateCharacterChoice; the trigger's bit 0; CursorMoveByPad (menu 3), JitterCursorObjects; zFrameTick, two
; NextRandom; OBJ->facing_left EOR 1; MenuBackOnButtonII by JSR. The item compared; MenuSlotCharacter, OBJ->start_arg of
; the picture, OBJ->work_d of $34; SetMenuPage; SoundCommand; START_STAGES; BiosPadState; the slot's byte $24.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as the arm that ran last (MenuBackOnButtonII, SetMenuPage, SoundCommand, or the
; swap: A the character, X 2, N and Z from 2).
; HOW (port): the slot's bytes by X (the long forms have no Y index; Y kept as the original holds it); smb3 is TSB with the mask; the far branches to other files are JUMPs.
FileMenuCharacterPage:
.a8
.i8
    jsr AnimateCharacterChoice
    lda BiosJoyTrigger
    and #$01
    bne FileMenuCharacterPage_at0
FileMenuCharacterPage_at6:
    ldy #$03
    CALL CursorMoveByPad
    CALL JitterCursorObjects
    lda <zFrameTick
    and #$1F
    bne FileMenuCharacterPage_at1
    CALL VecNextRandom
    and #$0F
    bne FileMenuCharacterPage_at1
    CALL VecNextRandom
    and #$03
    clc
    adc #$2F
    tax
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
FileMenuCharacterPage_at1:
    JUMP MenuBackOnButtonII
FileMenuCharacterPage_at0:
    lda OBJ_WORK_D
    cmp #$15
    beq FileMenuCharacterPage_at2
    cmp #$16
    beq FileMenuCharacterPage_at3
    cmp #$17
    beq FileMenuCharacterPage_at4
    cmp #$13
    beq FileMenuCharacterPage_at5
    cmp #$14
    bne FileMenuCharacterPage_at6
    ldx <zSaveSlot
    lda f:MenuSlotCharacter,x
    eor #$01
    sta f:MenuSlotCharacter,x
    sta OBJ_START_ARG+51
    ldx #$02
    stx OBJ_WORK_D+52
    rts
FileMenuCharacterPage_at2:
    lda #$0C
    JUMP SetMenuPage
FileMenuCharacterPage_at3:
    lda #$01
    sta f:MenuShowRecords
    lda #$09
    JUMP SetMenuPage
FileMenuCharacterPage_at4:
    lda #$00
    sta f:MenuShowRecords
    lda #$09
    JUMP SetMenuPage
FileMenuCharacterPage_at5:
    ldy <zSaveSlot
    ldx <zSaveSlot
    lda f:MenuSlotCharacter,x
    beq FileMenuCharacterPage_at7
    lda f:MenuSlotProgress,x
    bne FileMenuCharacterPage_at7
    lda #$41
    JUMP VecSoundCommand
FileMenuCharacterPage_at7:
    ldy <zSaveSlot
    ldx <zSaveSlot
    lda f:MenuSlotCharacter,x
    sta <zCharacter
    lda f:MenuSlotProgress,x
    tax
    lda StartStages,x
    sta <zStage
    lda BiosPadState
    ora BiosPadState+2
    and #$FE
    bne FileMenuCharacterPage_at8
    lda BiosPadState+1
    cmp #$8E
    bne FileMenuCharacterPage_at8
    ldx <zSaveSlot
    lda f:MenuSlotProgress,x
    tax
    lda StartStagesHeld,x
    sta <zStage
FileMenuCharacterPage_at8:
    ldy <zSaveSlot
    ldx SlotOffsets,y
    lda f:SaveScoreTotal+5,x
    bne FileMenuCharacterPage_at9
    inc a
    sta f:SaveScoreTotal+5,x
    lda #$08
    tsb <zModeEvents
FileMenuCharacterPage_at9:
    lda #$10
    JUMP SetMenuPage


; @original NameEntryStart 6B:9599
; WHAT IT DOES: The name page's first step: the grid cursor (objects 2 and 3) is emptied, given its picture set and put
; at the middle of the screen, sent to its grid place, the key repeat started afresh, the name buffer filled with
; spaces, the count cleared and the first blank tile drawn; then the step goes on.
; HOW: ClearObject twice, six stores, NameCursorTarget, PadRepeatReset, a loop over MenuName, ShowNameCursor,
; MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: A the new step, N and Z from it, X $FF, Y the count, C and V from ShowNameCursor.
; HOW (port): the cursor objects are 2 and 3, so the word fields of slots 2 and 3 are at OBJ_X and OBJ_Y plus 4 and 6 (the slot doubled); the name buffer is in BW-RAM bank $42 (f:).
NameEntryStart:
.a8
.i8
    ldx #$03
    CALL VecClearObject
    ldx #$02
    CALL VecClearObject
    lda #$04
    sta OBJ_SPRITE_SET,x
    sta OBJ_SPRITE_SET+1,x
    lda #$80
    sta OBJ_X+4
    sta OBJ_Y+4
    sta OBJ_X+6
    sta OBJ_Y+6
    CALL NameCursorTarget
    CALL PadRepeatReset
    lda #$20
    ldx #$07
NameEntryStart_at0:
    sta f:MenuName,x
    dex
    bpl NameEntryStart_at0
    pha
    lda #$00
    sta f:MenuNameLength
    pla
    CALL ShowNameCursor
    JUMP MenuStepAdvance


; @original NameEntryType 6B:96A3
; WHAT IT DOES: The name page's typing step: the pad with repeat moves the grid cursor (left and right by column,
; except on the last row; up and down by row, five rows), the cursor objects glide and shake. Button I types the
; character (sound $3B; a full name moves the cursor to the last row, keeping the place it came from, and goes on a
; step), or on the last row accepts the name; button II erases the last character, or with an empty name leaves.
; HOW: PadRepeatUpdate; MenuPadRepeatBits shifted out a bit at a time with PHA and PLA; NameCursorTarget on any
; direction; GlideCursorObjects, JitterCursorObjects; NameTypeCharacter, NameBackspace, the ends at $9763 and $97C1.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as the arm that ran last leaves them.
; HOW (port): as the original: PHA and PLA around the shifted-out pad bits; NameEntryEnd+21 and +115 are the labels NameEntryEnd_accept and NameEntryEnd_leave, NameEntryType+170 is NameEntryType_at9 (the RTS); the far branches are jumps.
NameEntryType:
.a8
.i8
    CALL PadRepeatUpdate
    ldx #$02
    lda f:MenuPadRepeatBits
    and #$F0
    bne NameEntryType_at10
    jmp NameEntryType_at0
NameEntryType_at10:
    asl a
    bcc NameEntryType_at1
    pha
    lda OBJ_WORK_H,x
    cmp #$04
    beq NameEntryType_at2
    lda OBJ_WORK_D,x
    dec a
    and #$07
    sta OBJ_WORK_D,x
NameEntryType_at2:
    pla
NameEntryType_at1:
    asl a
    bcc NameEntryType_at3
    pha
    lda OBJ_WORK_H,x
    inc a
    cmp #$05
    bne NameEntryType_at4
    lda #$00
NameEntryType_at4:
    sta OBJ_WORK_H,x
    pla
NameEntryType_at3:
    asl a
    bcc NameEntryType_t96EA
    pha
    lda OBJ_WORK_H,x
    cmp #$04
    beq NameEntryType_at5
    lda OBJ_WORK_D,x
    inc a
    and #$07
    sta OBJ_WORK_D,x
NameEntryType_at5:
    pla
NameEntryType_t96EA:
    asl a
    bcc NameEntryType_at6
    lda OBJ_WORK_H,x
    dec a
    bpl NameEntryType_at7
    lda #$04
NameEntryType_at7:
    sta OBJ_WORK_H,x
NameEntryType_at6:
    CALL NameCursorTarget
NameEntryType_at0:
    CALL GlideCursorObjects
    CALL JitterCursorObjects
    lda BiosJoyTrigger
    and #$01
    beq NameEntryType_at8
    lda OBJ_WORK_H+2
    cmp #$04
    bne NameEntryType_at11
    jmp NameEntryEnd_accept
NameEntryType_at11:
    CALL NameTypeCharacter
    lda #$3B
    CALL VecSoundCommand
    lda f:MenuNameLength
    cmp #$08
    bne NameEntryType_at9
    ldx #$02
    lda OBJ_WORK_D,x
    sta f:MenuCopyFrom
    lda OBJ_WORK_H,x
    sta f:MenuCopyTo
    lda #$04
    sta OBJ_WORK_H,x
    CALL NameCursorTarget
    JUMP MenuStepAdvance
NameEntryType_at8:
    lda BiosJoyTrigger
    and #$02
    beq NameEntryType_at9
    lda OBJ_WORK_H+2
    cmp #$04
    beq NameEntryType_at9
    lda f:MenuNameLength
    bne NameEntryType_at12
    jmp NameEntryEnd_leave
NameEntryType_at12:
    CALL NameBackspace
NameEntryType_at9:
    rts


; @original NameEntryEnd 6B:974E
; WHAT IT DOES: The name page's last step, with the cursor on the last row: button I accepts the name; button II goes
; back to typing: the cursor returns to the grid place it came from, the last character is dropped and the step goes
; back one.
; HOW: PadRepeatUpdate, GlideCursorObjects, JitterCursorObjects, the trigger's bits 0 and 1 (LSR gives I); the end at
; $9763, or MenuCopyFrom and MenuCopyTo restored, NameCursorTarget, MenuNameLength counted down, ShowNameCursor, zField80
; counted down.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as the arm that ran last leaves them.
; HOW (port): as the original; NameEntryEnd_accept ($9763) and NameEntryEnd_leave ($97C1) are entered also from NameEntryType; the save buffer is written through Y by X (PHX, TYX, PLX: the long forms have no Y index) in STA_LONG_Y.
NameEntryEnd:
.a8
.i8
    CALL PadRepeatUpdate
    ldx #$02
    CALL GlideCursorObjects
    CALL JitterCursorObjects
    lda BiosJoyTrigger
    and #$03
    bne NameEntryEnd_go
    rts                         ; the original's branch to NameEntryType's RTS ($974D)
NameEntryEnd_go:
    lsr a
    bcs NameEntryEnd_accept
    jmp NameEntryEnd_at0
NameEntryEnd_accept:
    lda f:MenuNameLength
    bne NameEntryEnd_at1
    jsr NameUseDefault
NameEntryEnd_at1:
    lda f:MenuSelectedSlot
    tax
    ldy SlotOffsets-1,x
    lda f:MenuChosenItem
    cmp #$05
    beq NameEntryEnd_at2
    lda #$01
    STA_LONG_Y SaveBuffer+1
NameEntryEnd_at2:
    stz <zBiosAl
    ldx #$00
NameEntryEnd_at4:
    lda f:MenuName,x
    STA_LONG_Y SaveBuffer+21
    cmp NameCheat,x
    bne NameEntryEnd_at3
    inc <zBiosAl
NameEntryEnd_at3:
    iny
    inx
    cpx #$08
    bne NameEntryEnd_at4
    lda <zBiosAl
    cmp #$08
    bne NameEntryEnd_at5
    lda f:MenuSelectedSlot
    tax
    ldy SlotOffsets-1,x
    lda #$C5
    STA_LONG_Y SaveBuffer+1
    lda #$FF
    STA_LONG_Y SaveBuffer+2
    lda #$7F
    STA_LONG_Y SaveBuffer+3
    lda #$45
    STA_LONG_Y SaveBuffer+4
    lda #$01
    STA_LONG_Y SaveBuffer+5
NameEntryEnd_at5:
    lda f:MenuSelectedSlot
    CALL EventBitSet
    jsr DrawUsedSlotRows
NameEntryEnd_leave:
    stz OBJ_SPRITE_ATTR
    stz OBJ_SPRITE_ATTR+1
    ldx #$02
    CALL VecClearObject
    inx
    CALL VecClearObject
    lda #$0A
    JUMP SetMenuPage
NameEntryEnd_at0:
    ldx #$02
    lda f:MenuCopyFrom
    sta OBJ_WORK_D,x
    lda f:MenuCopyTo
    sta OBJ_WORK_H,x
    CALL NameCursorTarget
    lda f:MenuNameLength
    dec a
    sta f:MenuNameLength
    CALL ShowNameCursor
    dec <zField80
    rts


; @original NameUseDefault 6B:97F7
; WHAT IT DOES: Fills the name buffer with the selected slot's default name.
; HOW: Slot less one times eight indexes DEFAULT_NAMES; eight bytes copied.
; WAITS: no.
; Entry: nothing. Exit: A the last character, X 8, Y past it, Z and C set, N clear.
; HOW (port): the default name is copied to the buffer (BW-RAM bank $42, f:) through X, Y the table index.
NameUseDefault:
.a8
.i8
    lda f:MenuSelectedSlot
    dec a
    asl a
    asl a
    asl a
    tay
    ldx #$00
NameUseDefault_t9800:
    lda DefaultNames,y
    sta f:MenuName,x
    iny
    inx
    cpx #$08
    bne NameUseDefault_t9800
    rts


; @original FileMenuListStart 6B:9865
; WHAT IT DOES: Page 9, step 0: starts the list for the chosen item (list $11 for items 4 and up, else $1A plus the
; page's first mark flag), keeps the scroll's high byte plus one in SCROLL_TARGET, puts the cursor on item 0 and goes
; on a step.
; HOW: StartListChannel0Kind2; SCROLL x_hi plus one; SetCursorValue; JitterCursorObjects; MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): as the original; the menu's bytes are in BW-RAM bank $42 (f:), ScrollXHi is the high byte of the word ScrollX.
FileMenuListStart:
.a8
.i8
    lda f:MenuChosenItem
    cmp #$04
    bcc FileMenuListStart_at0
    lda #$11
    bra FileMenuListStart_t9876
FileMenuListStart_at0:
    lda #$1A
    clc
    adc f:MenuShowRecords
FileMenuListStart_t9876:
    CALL VecStartListChannel0Kind2
    lda ScrollX+1
    inc a
    sta f:MenuPadRepeatBits+1
    lda #$00
    CALL SetCursorValue
    CALL JitterCursorObjects
    JUMP MenuStepAdvance


; @original FileMenuListDraw 6B:988A
; WHAT IT DOES: Page 9, step 1: draws what the chosen item shows: items 4 and up the selected slot's number (object
; list 4); else the slot's mark (list 6), or, with the first mark flag set, the item number, the slot's name, its
; score and its record list (list 7). Then the scroll's step is cleared and the step goes on.
; HOW: DrawSelectedFileDigit, DrawSlotMark, or DrawChosenItemDigit, DrawSlotName at the slot plus 12, DrawSlotScore,
; the cursor object's line and page zeroed and DrawRecordList; PlaceObjectList; two stores to the scroll step;
; JitterCursorObjects; MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): as the original; DrawSelectedFileDigit, DrawChosenItemDigit, DrawSlotScore (video) and the slot's text are CALLs; ScrollStepXLo/Hi are the word ScrollStepX.
FileMenuListDraw:
.a8
.i8
    lda f:MenuChosenItem
    cmp #$04
    bcc FileMenuListDraw_at0
    CALL DrawSelectedFileDigit
    lda #$04
    bra FileMenuListDraw_t98BD
FileMenuListDraw_at0:
    lda f:MenuShowRecords
    bne FileMenuListDraw_at1
    jsr DrawSlotMark
    lda #$06
    bra FileMenuListDraw_t98BD
FileMenuListDraw_at1:
    CALL DrawChosenItemDigit
    lda <zSaveSlot
    clc
    adc #$0C
    CALL DrawSlotName
    CALL DrawSlotScore
    stz OBJ_WORK_D
    stz OBJ_WORK_H
    jsr DrawRecordList
    lda #$07
FileMenuListDraw_t98BD:
    CALL PlaceObjectList
    stz ScrollStepX
    stz ScrollStepX+1
    CALL JitterCursorObjects
    JUMP MenuStepAdvance


; Not converted: DrawChosenItemDigit (6B:98F1) is hardware only (snes/game/hw/file_menu.txt); the routines CALL it.

; @original FileMenuListLeave 6B:98F8
; WHAT IT DOES: Page 9, step 3: where the chosen item leads: items 4 and up to page $0B (cursor on item $18, objects 0
; and 1 given attribute $88); else page $0E (cursor on item $1C, $7DDA cleared) or, with the first mark flag set, page
; $0F (cursor on item $1D).
; HOW: JitterCursorObjects, SetCursorValue, the stores, SetMenuPage.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: A 0, N and Z from the page, X 1, Y and C as SetCursorValue leaves them.
; HOW (port): as the original; the page set by SetMenuPage as a tail JUMP.
FileMenuListLeave:
.a8
.i8
    CALL JitterCursorObjects
    lda f:MenuChosenItem
    cmp #$04
    bcc FileMenuListLeave_t9914
    lda #$18
    CALL SetCursorValue
    lda #$88
    sta OBJ_SPRITE_ATTR
    sta OBJ_SPRITE_ATTR+1
    lda #$0B
    JUMP SetMenuPage
FileMenuListLeave_t9914:
    lda f:MenuShowRecords
    bne FileMenuListLeave_at0
    lda #$1C
    CALL SetCursorValue
    lda #$00
    sta f:MenuMusicPlaying
    lda #$0E
    JUMP SetMenuPage
FileMenuListLeave_at0:
    lda #$1D
    CALL SetCursorValue
    lda #$0F
    JUMP SetMenuPage


; @original FileMenuSlideStart 6B:993D
; WHAT IT DOES: The first step of the page that slides the screen on: starts the item's list (LIST_BY_ITEM; where that
; is 0, list $13 when the slot has data and $12 when not), keeps the scroll's high byte plus one as the target, puts
; the cursor on item 0 and goes on.
; HOW: LIST_BY_ITEM, the slot's first byte shifted right; StartListChannel0Kind2; SetCursorValue; JitterCursorObjects;
; MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): as the original; the slot's first byte is read through X (long addressing).
FileMenuSlideStart:
.a8
.i8
    lda f:MenuChosenItem
    tay
    lda ListByItem,y
    bne FileMenuSlideStart_at0
    ldx SlotOffsets-1,y
    lda f:SaveBuffer,x
    lsr a
    lda #$13
    bcs FileMenuSlideStart_at0
    dec a
FileMenuSlideStart_at0:
    CALL VecStartListChannel0Kind2
    lda ScrollX+1
    inc a
    sta f:MenuPadRepeatBits+1
    lda #$00
    CALL SetCursorValue
    CALL JitterCursorObjects
    JUMP MenuStepAdvance


; @original FileMenuSlideDraw 6B:996C
; WHAT IT DOES: Draws the next screen of the chosen item off to the side: item 7 the copy rows, items 4 to 6 their list
; ($14 to $16) and the used slots' rows, items 1 to 3 the slot (its number made zSaveSlot): list $1C when its byte $01
; has no bit 2, its details, name and percentage; then the item's objects (list 3 or 5 for a slot with and without
; data, or the item's kind), and the slot's character picture and marks. The scroll's step is cleared and the step
; goes on.
; HOW: StartListChannel0Kind2, DrawUsedSlotRows, DrawSlotRows, DrawSlotDetails, DrawCursorRowDigit, DrawSlotName,
; DrawSlotPercent, PlaceObjectList; the object frames of $2B and $2F to $34 and the start arguments of $33 and $34.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): as the original (MenuBlocked is the original's SlotNotFull, $7DDB, the name file_select.s gives it): the BW-RAM bank $42 bytes through f: (X, or LDA_LONG_Y where the original indexes by Y); the draws and the text are CALLs or this file's routines.
FileMenuSlideDraw:
.a8
.i8
    lda #$00
    sta f:MenuBlocked
    lda f:MenuChosenItem
    cmp #$07
    beq FileMenuSlideDraw_at0
    cmp #$04
    bcc FileMenuSlideDraw_at1
    clc
    adc #$10
    CALL VecStartListChannel0Kind2
    jsr DrawUsedSlotRows
    bra FileMenuSlideDraw_at2
FileMenuSlideDraw_at0:
    lda #$00
    jsr DrawSlotRows
    bra FileMenuSlideDraw_at2
FileMenuSlideDraw_at1:
    lda f:MenuChosenItem
    tay
    dey
    ldx SlotOffsets,y
    lda f:SaveBuffer+1,x
    and #$04
    bne FileMenuSlideDraw_at2
    lda #$1C
    CALL VecStartListChannel0Kind2
    lda f:MenuBlocked
    inc a
    sta f:MenuBlocked
FileMenuSlideDraw_at2:
    lda f:MenuChosenItem
    cmp #$04
    bcs FileMenuSlideDraw_at3
    lda f:MenuChosenItem
    dec a
    sta <zSaveSlot
    CALL DrawSlotDetails
    CALL DrawCursorRowDigit
    lda <zSaveSlot
    clc
    adc #$06
    CALL DrawSlotName
    lda <zSaveSlot
    clc
    adc #$06
    CALL DrawSlotPercent
FileMenuSlideDraw_at3:
    lda f:MenuChosenItem
    tay
    lda KindByItem,y
    bne FileMenuSlideDraw_at4
    ldx SlotOffsets-1,y
    lda f:SaveBuffer,x
    lsr a
    lda #$03
    bcs FileMenuSlideDraw_at4
    lda #$05
FileMenuSlideDraw_at4:
    CALL PlaceObjectList
    lda f:MenuBlocked
    beq FileMenuSlideDraw_at5
    stz OBJ_FRAME+43
FileMenuSlideDraw_at5:
    lda f:MenuChosenItem
    tay
    lda KindByItem,y
    bne FileMenuSlideDraw_at6
    LDA_LONG_Y MenuSlotCharacter-1
    sta OBJ_START_ARG+51
    sta OBJ_WORK_D+51
    tax
    phx
    ldx SlotOffsets-1,y
    lda f:SaveBuffer,x
    plx
    lsr a
    bcc FileMenuSlideDraw_at7
    lda PictureByCharacter,x
    sta OBJ_FRAME+52
FileMenuSlideDraw_at7:
    ldx SlotOffsets-1,y
    lda f:SaveBuffer,x
    lsr a
    bcs FileMenuSlideDraw_at8
    stz OBJ_FRAME+49
FileMenuSlideDraw_at8:
    lsr a
    bcs FileMenuSlideDraw_at9
    stz OBJ_FRAME+50
FileMenuSlideDraw_at9:
    lsr a
    bcs FileMenuSlideDraw_at10
    stz OBJ_FRAME+47
FileMenuSlideDraw_at10:
    lsr a
    bcs FileMenuSlideDraw_at6
    stz OBJ_FRAME+48
FileMenuSlideDraw_at6:
    stz ScrollStepX
    stz ScrollStepX+1
    CALL JitterCursorObjects
    JUMP MenuStepAdvance


; @original FileMenuSlideLeft 6B:9A3A
; WHAT IT DOES: Slides the screen to the next page a frame: the step along X ramps by $40 a frame (up while the
; scroll's middle byte is positive, down after), the 24-bit scroll moves by it, and at the target page the scroll's low
; bytes are zeroed and the step goes on. The objects move with the scroll.
; HOW: AnimateCharacterChoice, JitterCursorObjects; the ramp; SCROLL x_frac, x_lo and x_hi added (x_lo and x_hi kept
; in the speed bytes); x_hi compared with SCROLL_TARGET; ShiftObjectsByScrollChange; MenuStepAdvance.
; WAITS: no. The step's up-ramp is one 16-bit add ($0040 to ScrollStepX); the scroll's carry chain (the fraction's carry, ScrollStepX's high byte, ScrollX as one word) is one 16-bit add, the new high byte (A, N, Z) reproduced by xba for the compare.
; Entry: from MenuStepDispatch. Exit: not there: N, Z and C from the compare with the target; there: as
; MenuStepAdvance.
; HOW (port): as the original; ScrollXLo/Hi are the word ScrollX (low byte ScrollX, high byte ScrollX+1), likewise ScrollStepX.
FileMenuSlideLeft:
.a8
.i8
    jsr AnimateCharacterChoice
    CALL JitterCursorObjects
    lda ScrollX
    bmi FileMenuSlideLeft_at0
    rep #$20
    .a16
    clc
    lda ScrollStepX
    adc #$0040
    sta ScrollStepX
    sep #$20
    .a8
    bra FileMenuSlideLeft_at2
FileMenuSlideLeft_at0:
    lda ScrollStepX
    sec
    sbc #$40
    sta ScrollStepX
    bcs FileMenuSlideLeft_at2
    inc ScrollStepX+1
FileMenuSlideLeft_at2:
    lda ScrollXFrac
    clc
    adc ScrollStepX
    sta ScrollXFrac
    lda ScrollX
    sta ScrollSpeedX
    lda ScrollX+1
    sta ScrollSpeedY
    rep #$20
    .a16
    lda ScrollStepX+1
    and #$00FF
    adc ScrollX
    sta ScrollX
    sep #$20
    .a8
    xba
    cmp f:MenuPadRepeatBits+1
    bne FileMenuSlideLeft_at3
    stz ScrollX
    stz ScrollXFrac
FileMenuSlideLeft_at3:
    CALL ShiftObjectsByScrollChange
    lda ScrollX+1
    cmp f:MenuPadRepeatBits+1
    bne FileMenuSlideLeft_at4
    JUMP MenuStepAdvance
FileMenuSlideLeft_at4:
    rts


; @original FileMenuSlideEnd 6B:9A9E
; WHAT IT DOES: After the slide: puts the cursor where the item's page has it (CURSOR_BY_ITEM; for value $13 as it is,
; else moved down to the first slot with data, or for item 4 to the first empty one) and goes to the item's page.
; HOW: AnimateCharacterChoice; the table; EventBitTest on slots 1 and 2, counted in zTemp00; SetCursorValue; runs into
; FileMenuReturnPage.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as FileMenuReturnPage.
; HOW (port): as the original; it runs on into FileMenuReturnPage.
FileMenuSlideEnd:
.a8
.i8
    jsr AnimateCharacterChoice
    lda f:MenuChosenItem
    tay
    lda CursorByItem,y
    cmp #$13
    beq FileMenuSlideEnd_at0
    cpy #$04
    beq FileMenuSlideEnd_at1
    lda #$01
    sta <zTemp00
    CALL EventBitTest
    bne FileMenuSlideEnd_at2
    inc <zTemp00
    lda <zTemp00
    CALL EventBitTest
    bne FileMenuSlideEnd_at2
    inc <zTemp00
FileMenuSlideEnd_at2:
    lda f:MenuChosenItem
    tay
    lda CursorByItem,y
    dec a
    clc
    adc <zTemp00
    bra FileMenuSlideEnd_at0
FileMenuSlideEnd_at1:
    lda #$01
    sta <zTemp00
    CALL EventBitTest
    beq FileMenuSlideEnd_at3
    inc <zTemp00
    lda <zTemp00
    CALL EventBitTest
    beq FileMenuSlideEnd_at3
    inc <zTemp00
FileMenuSlideEnd_at3:
    lda f:MenuChosenItem
    tay
    lda CursorByItem,y
    dec a
    clc
    adc <zTemp00
FileMenuSlideEnd_at0:
    CALL SetCursorValue


; @original FileMenuReturnPage 6B:9AF0
; WHAT IT DOES: Goes to the page an item returns to: page 7 for the slots (items 1 to 3), else the page the item less
; one.
; HOW: JitterCursorObjects, MenuChosenItem compared with 4, DEC, SetMenuPage.
; WAITS: no.
; Entry: nothing. Exit: A 0, N and Z from the page, C from the compare; the rest as JitterCursorObjects leaves them.
; HOW (port): as the original.
FileMenuReturnPage:
.a8
.i8
    CALL JitterCursorObjects
    lda f:MenuChosenItem
    cmp #$04
    bcs FileMenuReturnPage_at0
    lda #$08
FileMenuReturnPage_at0:
    dec a
    JUMP SetMenuPage


; @original FileMenuBackStart 6B:9B12
; WHAT IT DOES: Leaves a slot page without sliding: list $0F, the cursor on item $17 or $16 by the first mark flag
; (slots), or on the selected slot plus 8, and the item's page.
; HOW: StartListChannel0Kind2; SetCursorValue; a tail jump to FileMenuReturnPage.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as FileMenuReturnPage.
; HOW (port): as the original; the tail jump to FileMenuReturnPage is in this file.
FileMenuBackStart:
.a8
.i8
    lda #$0F
    CALL VecStartListChannel0Kind2
    lda f:MenuChosenItem
    cmp #$04
    bcs FileMenuBackStart_at0
    lda f:MenuShowRecords
    bne FileMenuBackStart_at1
    lda #$17
    bra FileMenuBackStart_at2
FileMenuBackStart_at1:
    lda #$16
    bra FileMenuBackStart_at2
FileMenuBackStart_at0:
    lda f:MenuSelectedSlot
    clc
    adc #$08
FileMenuBackStart_at2:
    CALL SetCursorValue
    jmp FileMenuReturnPage


; @original FileMenuSlidePrepare 6B:9B42
; WHAT IT DOES: The first step of the page that slides back to the opening page: the character objects animate and the
; slot list is drawn; then, as FileMenuSlideBackStart, which it runs into.
; HOW: AnimateCharacterChoice, DrawSlotMenu, the bytes of FileMenuSlideBackStart.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): as the original; it runs on into FileMenuSlideBackStart.
FileMenuSlidePrepare:
.a8
.i8
    jsr AnimateCharacterChoice
    jsr DrawSlotMenu


; @original FileMenuSlideBackStart 6B:9B48
; WHAT IT DOES: Starts the slide back: the scroll's step and the distance travelled cleared, the target the page the
; scroll is on, the cursor on item 0, and the step goes on.
; HOW: Five STZ, SCROLL x_hi to SCROLL_TARGET, SetCursorValue, JitterCursorObjects, MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): as the original; the five bytes cleared are ScrollStepX and MenuPadRepeatBits+2 to +4 (BW-RAM bank $42, f:).
FileMenuSlideBackStart:
.a8
.i8
    stz ScrollStepX
    stz ScrollStepX+1
    lda #$00
    sta f:MenuPadRepeatBits+4
    sta f:MenuPadRepeatBits+3
    sta f:MenuPadRepeatBits+2
    lda ScrollX+1
    sta f:MenuPadRepeatBits+1
    lda #$00
    CALL SetCursorValue
    CALL JitterCursorObjects
    JUMP MenuStepAdvance


; @original FileMenuSlideBack 6B:9B67
; WHAT IT DOES: Slides the screen back a page a frame: the step ramps by $40 (up while the distance's middle byte is
; positive, down after) and adds to the 24-bit distance, cleared to a whole page once it reaches one; the scroll is the
; target less the distance; at a whole page the step goes on. The objects move with the scroll.
; HOW: AnimateCharacterChoice, JitterCursorObjects; the ramp; the distance; SCROLL x_lo and x_hi kept in the speed
; bytes; the scroll as a subtraction; ShiftObjectsByScrollChange; MenuStepAdvance when the distance's high byte is set.
; WAITS: no. The step's up-ramp is one 16-bit add; the scroll (ScrollX as one word) is one 16-bit subtract of the menu's two distance bytes built into a word (xba), C from the fraction's subtract.
; Entry: from MenuStepDispatch. Exit: not there: A 0, Z set; there: as MenuStepAdvance.
; HOW (port): as the original; the carry runs through the long adds of the menu's bytes.
FileMenuSlideBack:
.a8
.i8
    jsr AnimateCharacterChoice
    CALL JitterCursorObjects
    lda f:MenuPadRepeatBits+3
    bmi FileMenuSlideBack_at0
    rep #$20
    .a16
    clc
    lda ScrollStepX
    adc #$0040
    sta ScrollStepX
    sep #$20
    .a8
    bra FileMenuSlideBack_t9B90
FileMenuSlideBack_at0:
    lda ScrollStepX
    sec
    sbc #$40
    sta ScrollStepX
    bcs FileMenuSlideBack_t9B90
    inc ScrollStepX+1
FileMenuSlideBack_t9B90:
    lda f:MenuPadRepeatBits+4
    clc
    adc ScrollStepX
    sta f:MenuPadRepeatBits+4
    lda f:MenuPadRepeatBits+3
    adc ScrollStepX+1
    sta f:MenuPadRepeatBits+3
    lda f:MenuPadRepeatBits+2
    adc #$00
    sta f:MenuPadRepeatBits+2
    beq FileMenuSlideBack_at2
    lda #$00
    sta f:MenuPadRepeatBits+3
    sta f:MenuPadRepeatBits+4
FileMenuSlideBack_at2:
    lda ScrollX
    sta ScrollSpeedX
    lda ScrollX+1
    sta ScrollSpeedY
    lda #$00
    sec
    sbc f:MenuPadRepeatBits+4
    sta ScrollXFrac
    lda f:MenuPadRepeatBits+2
    xba
    lda f:MenuPadRepeatBits+3
    rep #$20
    .a16
    pha
    sep #$20
    .a8
    lda f:MenuPadRepeatBits+1
    xba
    lda #$00
    rep #$20
    .a16
    sbc 1,s
    sta ScrollX
    pla
    sep #$20
    .a8
    CALL ShiftObjectsByScrollChange
    lda f:MenuPadRepeatBits+2
    beq FileMenuSlideBack_at3
    JUMP MenuStepAdvance
FileMenuSlideBack_at3:
    rts


; @original FileMenuBackToStart 6B:9BE3
; WHAT IT DOES: After the slide back to the first page: the cursor on the item chosen, page 1 at its step 2.
; HOW: AnimateCharacterChoice, SetCursorValue, SetMenuPage by JSR, then SetMenuStep.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: A 2, N and Z clear, X 1, Y and C as SetCursorValue leaves them.
; HOW (port): as the original; SetMenuPage is a CALL (then SetMenuStep as a tail JUMP).
FileMenuBackToStart:
.a8
.i8
    jsr AnimateCharacterChoice
    lda f:MenuChosenItem
    CALL SetCursorValue
    lda #$01
    CALL SetMenuPage
    lda #$02
    JUMP SetMenuStep


; @original FileMenuOpenStart 6B:9C2F
; WHAT IT DOES: The opening page's first step: list $0F, the objects of object list 0, the cursor objects put on item 1,
; and the step goes on.
; HOW: StartListChannel0Kind2, PlaceObjectList, PlaceCursorObjects, MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): the calls in turn.
FileMenuOpenStart:
.a8
.i8
    lda #$0F
    CALL VecStartListChannel0Kind2
    lda #$00
    CALL PlaceObjectList
    lda #$01
    CALL PlaceCursorObjects
    JUMP MenuStepAdvance


; @original FileMenuOpenSlots 6B:9C40
; WHAT IT DOES: The opening page's second step: script $0E, the slot list drawn, and the step goes on.
; HOW: StartScriptSlot0Kind1, DrawSlotMenu, MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): the calls in turn.
FileMenuOpenSlots:
.a8
.i8
    lda #$0E
    CALL VecStartScriptSlot0Kind1
    jsr DrawSlotMenu
    JUMP MenuStepAdvance


; @original FileMenuOpenPick 6B:9C4B
; WHAT IT DOES: The opening page's pick: button I on an item whose event is set makes it MenuChosenItem and goes to
; the next page; otherwise the cursor moves by the pad and shakes.
; HOW: The trigger's bit 0, EventBitTest, MenuPageAdvance; or CursorMoveByPad (menu 0) and a tail jump to
; JitterCursorObjects.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuPageAdvance, or as JitterCursorObjects.
; HOW (port): as the original; the tail jumps are JUMPs.
FileMenuOpenPick:
.a8
.i8
    lda BiosJoyTrigger
    and #$01
    beq FileMenuOpenPick_at0
    lda OBJ_WORK_D
    CALL EventBitTest
    beq FileMenuOpenPick_at0
    lda OBJ_WORK_D
    sta f:MenuChosenItem
    JUMP MenuPageAdvance
FileMenuOpenPick_at0:
    ldy #$00
    CALL CursorMoveByPad
    JUMP JitterCursorObjects


; @original DrawSlotMenu 6F:A6D0
; WHAT IT DOES: Draws the slot list and its commands: each of the three slots with data gets its event, name and
; percentage, one without has its event cleared and its row blanked, and the row is coloured by it. Then the command
; rows: with no slot used, only item 3 is offered and items 4 to 6 are greyed with their events cleared; with one or
; two used, items 4, 5, 6 and 3 are offered; with all three, items 4 and 5 are offered and 3 is greyed.
; HOW: bios_b low counts the slots with data (bit 0 of each slot's byte $01); per slot EventBitSet or EventBitClear,
; DrawSlotName or BlankTextRow, DrawSlotPercent, RecolorTextRun; then the commands.
; WAITS: no.
; Entry: nothing. Exit: as the last EventBitSet or EventBitClear.
; HOW (port): as the original: the slot's second byte is read through X by LDA_LONG_Y; DrawSlotMenuGreyed_none is the original's DrawSlotMenuGreyed+13 ($A74A); it runs on into OfferSlotCommands.
DrawSlotMenu:
.a8
.i8
    stz <zBiosBl
    ldx #$00
DrawSlotMenu_at2:
    ldy SlotOffsets,x
    LDA_LONG_Y SaveBuffer+1
    and #$01
    tay
    phy
    bne DrawSlotMenu_at0
    txa
    inc a
    CALL EventBitClear
    txa
    CALL BlankTextRow
    bra DrawSlotMenu_at1
DrawSlotMenu_at0:
    txa
    inc a
    CALL EventBitSet
    txa
    CALL DrawSlotName
    inc <zBiosBl
DrawSlotMenu_at1:
    txa
    CALL DrawSlotPercent
    ply
    txa
    CALL RecolorTextRun
    inx
    cpx #$03
    bne DrawSlotMenu_at2
    lda <zBiosBl
    bne DrawSlotMenu_at3
    jmp DrawSlotMenuGreyed_none
DrawSlotMenu_at3:
    ldy #$01
    lda #$04
    CALL RecolorTextRun
    lda #$05
    CALL EventBitSet
    ldy #$01
    lda #$05
    CALL RecolorTextRun
    lda #$06
    CALL EventBitSet
    lda <zBiosBl
    cmp #$03
    bne DrawSlotMenu_at4
    jmp DrawSlotMenuGreyed
DrawSlotMenu_at4:
    ldy #$01
    lda #$06
    CALL RecolorTextRun
    lda #$07
    CALL EventBitSet


; @original OfferSlotCommands 6F:A731
; WHAT IT DOES: Draws menu item 3 in palette 1 and makes event 4 pickable.
; HOW: RecolorTextRun with Y 1 on row 3; EventBitSet 4 as a tail.
; WAITS: no.
; Entry: nothing. Exit: as EventBitSet; Y the event's byte.
; HOW (port): as the original; the tail jump is a JUMP.
OfferSlotCommands:
.a8
.i8
    ldy #$01
    lda #$03
    CALL RecolorTextRun
    lda #$04
    JUMP EventBitSet


; @original DrawSlotMenuGreyed 6F:A73D
; WHAT IT DOES: DrawSlotMenu's two arms that grey commands: with three slots used ($A73D), item 3 greyed and event 4
; cleared; with none ($A74A), OfferSlotCommands first and then items 4 and 5 greyed and events 5 and 6 cleared. Both
; end greying item 6 and clearing event 7.
; HOW: RecolorTextRun with palette 0, EventBitClear; the last as a tail jump.
; WAITS: no.
; Entry: branched to from DrawSlotMenu. Exit: as EventBitClear.
; HOW (port): as the original; the dead bytes after its first arm's branch are the second arm, entered at DrawSlotMenuGreyed_none.
DrawSlotMenuGreyed:
.a8
.i8
    ldy #$00
    lda #$03
    CALL RecolorTextRun
    lda #$04
    CALL EventBitClear
    bra DrawSlotMenuGreyed_at0
DrawSlotMenuGreyed_none:
    jsr OfferSlotCommands
    ldy #$00
    lda #$04
    CALL RecolorTextRun
    lda #$05
    CALL EventBitClear
    ldy #$00
    lda #$05
    CALL RecolorTextRun
    lda #$06
    CALL EventBitClear
DrawSlotMenuGreyed_at0:
    ldy #$00
    lda #$06
    CALL RecolorTextRun
    lda #$07
    JUMP EventBitClear


; @original DrawUsedSlotRows 6F:A76D
; WHAT IT DOES: Draws the three slots' rows of the slot list: a slot with data gets its name; each row is coloured
; with palette 0 or 1 by whether it has data, swapped unless the page row (MenuChosenItem) is 4.
; HOW: zTemp01 0 or 1 from MenuChosenItem; zTemp00 counted down from 3; EventBitTest; DrawSlotName at the slot plus 2;
; RecolorTextRun at the slot plus 6.
; WAITS: no.
; Entry: nothing. Exit: as RecolorTextRun leaves the last row, Z set, N clear (the count).
; HOW (port): as the original.
DrawUsedSlotRows:
.a8
.i8
    stz <zTemp01
    lda f:MenuChosenItem
    cmp #$04
    beq DrawUsedSlotRows_at0
    inc <zTemp01
DrawUsedSlotRows_at0:
    lda #$03
    sta <zTemp00
DrawUsedSlotRows_at3:
    lda <zTemp00
    CALL EventBitTest
    beq DrawUsedSlotRows_at1
    lda <zTemp00
    clc
    adc #$02
    CALL DrawSlotName
    lda #$00
    bra DrawUsedSlotRows_at2
DrawUsedSlotRows_at1:
    lda #$01
DrawUsedSlotRows_at2:
    eor <zTemp01
    tay
    lda <zTemp00
    clc
    adc #$06
    CALL RecolorTextRun
    dec <zTemp00
    bne DrawUsedSlotRows_at3
    rts


; @original DrawSlotRows 6F:A7A0
; WHAT IT DOES: Draws the three slots' rows of the copy page, from the third up: a slot with data gets its name and its
; percentage; each row is coloured with palette 1 or 0 by whether the slot has data, swapped when the argument is 1.
; HOW: zTemp01 the argument, zTemp00 the slot counted down from 3; EventBitTest; DrawSlotName and DrawSlotPercent at
; the slot plus 8; RecolorTextRun at the slot plus 9 with the data bit EOR the argument.
; WAITS: no.
; Entry: A 0 or 1. Exit: A $30, Y and C as RecolorTextRun leaves them, Z set, N clear (the last count); X kept.
; HOW (port): as the original.
DrawSlotRows:
.a8
.i8
    sta <zTemp01
    lda #$03
    sta <zTemp00
DrawSlotRows_at2:
    lda <zTemp00
    CALL EventBitTest
    beq DrawSlotRows_at0
    lda <zTemp00
    clc
    adc #$08
    CALL DrawSlotName
    lda <zTemp00
    clc
    adc #$08
    CALL DrawSlotPercent
    lda #$01
    bra DrawSlotRows_at1
DrawSlotRows_at0:
    lda #$00
DrawSlotRows_at1:
    eor <zTemp01
    tay
    lda <zTemp00
    clc
    adc #$09
    CALL RecolorTextRun
    dec <zTemp00
    bne DrawSlotRows_at2
    rts


; @original DrawSlotMark 6F:A91D
; WHAT IT DOES: Draws the selected slot's SLOT_MARK plus one as a BCD number at $02C4, and the mark's string.
; HOW: The mark plus one, adjusted past 9 by subtracting $FA with the carry set; WriteHexByteTiles; the string pointer
; from MARK_TEXTS in zTemp00 and zTemp01; DrawGlyphText.
; WAITS: no.
; Entry: nothing. Exit: as DrawGlyphText leaves them.
; HOW (port): the video address ($02C4) is the hardware half DrawSlotMarkAddress; the mark byte is read through X by LDA_LONG_Y; the digits and the string are CALLs (WriteHexByteTiles, DrawGlyphText); the string is in this file's bank (MarkTexts points into MarkTextData).
DrawSlotMark:
.a8
.i8
    CALL DrawSlotMarkAddress
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotMusic
    inc a
    cmp #$0A
    bcc DrawSlotMark_at0
    sbc #$FA
DrawSlotMark_at0:
    CALL WriteHexByteTiles
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotMusic
    asl a
    tax
    rep #$20
    .a16
    lda MarkTexts,x
    sta <zTemp00
    sep #$20
    .a8
    JUMP DrawGlyphText


; Not converted: DrawSlotScore (6F:A94A) is hardware only (snes/game/hw/file_menu.txt); the routines CALL it.

; @original SlotScoreReaches 6F:AC63
; WHAT IT DOES: Tells whether the selected slot's total score reaches the score of entry Y/2 in RECORD_SCORES.
; HOW: PHX, PHY, SXY (X becomes the entry's byte index); the slot's offset; the score's third byte non-zero answers
; yes; else the second and first bytes compared with the entry's high and low. PLY and PLX.
; WAITS: no.
; Entry: Y the entry times two. Exit: C set when reached; A the last byte read; X and Y kept, N and Z from X.
; HOW (port): as the original; SXY is a TYX (the old Y is dead after it); the score bytes are read through X by LDA_LONG_Y (X, the entry, is kept).
SlotScoreReaches:
.a8
.i8
    phx
    phy
    tyx
    ldy <zSaveSlot
    lda SlotOffsets,y
    tay
    LDA_LONG_Y SaveScoreTotal+2
    bne SlotScoreReaches_at0
    LDA_LONG_Y SaveScoreTotal+1
    cmp RecordScores+1,x
    beq SlotScoreReaches_at1
    bcs SlotScoreReaches_at0
    bra SlotScoreReaches_at2
SlotScoreReaches_at1:
    LDA_LONG_Y SaveScoreTotal
    cmp RecordScores,x
    bcs SlotScoreReaches_at0
SlotScoreReaches_at2:
    ply
    plx
    clc
    rts
SlotScoreReaches_at0:
    ply
    plx
    sec
    rts


; @original DrawSlotRecord 6F:AC8D
; WHAT IT DOES: Draws the score line at $0556 for the entry the cursor is on: the object's page (OBJ->work_h) plus 7
; when its line (OBJ->work_d) is not 0, or 14 for page 7. An entry the slot has cleared (its bit in bytes $22 and
; $23) shows "00" and the score at index 14; else the entry's score, bright when the slot's total reaches it and with
; palette 6 when it does not.
; HOW: The entry number in zTemp (bios_b low); the slot's cleared bit tested with CLEARED_MASKS; PHX, PLX around it;
; SlotScoreReaches; WriteHexByteTiles or WriteDimHexByte.
; WAITS: no.
; Entry: X the cursor object. Exit: A the last digit tile, N and Z clear, C bit 3 of the last byte, X kept, Y the
; entry's byte index, V from the page add when it was made.
; HOW (port): the video address ($0556) is the hardware half DrawSlotRecordAddress (X kept); the slot's bytes by LDA_LONG_Y; the digits are CALLs (WriteHexByteTiles, WriteDimHexByte).
DrawSlotRecord:
.a8
.i8
    CALL DrawSlotRecordAddress
    lda OBJ_WORK_H,x
    cmp #$07
    bne DrawSlotRecord_at0
    lda #$0E
    bra DrawSlotRecord_at1
DrawSlotRecord_at0:
    ldy OBJ_WORK_D,x
    beq DrawSlotRecord_at1
    clc
    adc #$07
DrawSlotRecord_at1:
    sta <zBiosBl
    phx
    tax
    ldy <zSaveSlot
    lda SlotOffsets,y
    tay
    cpx #$08
    bcc DrawSlotRecord_tACB9
    iny
DrawSlotRecord_tACB9:
    LDA_LONG_Y SaveScoreTotal+3
    and ClearedMasks,x
    bne DrawSlotRecord_at2
    plx
    lda <zBiosBl
    asl a
    tay
    jsr SlotScoreReaches
    bcc DrawSlotRecord_at3
DrawSlotRecord_at4:
    lda #$00
    CALL WriteHexByteTiles
    lda RecordScores+1,y
    CALL WriteHexByteTiles
    lda RecordScores,y
    JUMP WriteHexByteTiles
DrawSlotRecord_at2:
    plx
    ldy #$1C
    bra DrawSlotRecord_at4
DrawSlotRecord_at3:
    lda #$00
    CALL WriteDimHexByte
    lda RecordScores+1,y
    CALL WriteDimHexByte
    lda RecordScores,y
    JUMP WriteDimHexByte


; Not converted: WriteDimHexByte (6F:ACEF) is hardware only (snes/game/hw/file_menu.txt); the routines CALL it.

; @original SlotEntryTest 6F:B8EB
; WHAT IT DOES: Tells whether the selected slot has reached entry X of the record list: entry 13 is bit 0 of the
; slot's first byte; the others are a bit of a pair of its flag bytes.
; HOW: The slot's offset; ENTRY_OFFSETS added, the byte at $01 ORed with the one at $06, ANDed with ENTRY_MASKS.
; WAITS: no.
; Entry: X the entry. Exit: A the bit or 0, N and Z from it; Y the offset used; X kept; C from the compare with 13, or
; C and V from the offset's add.
; HOW (port): as the original; the slot's flag bytes are read through X by LDA_LONG_Y and a PHX/TYX/PLX around the ORA (X, the entry, is kept).
SlotEntryTest:
.a8
.i8
    ldy <zSaveSlot
    lda SlotOffsets,y
    cpx #$0D
    beq SlotEntryTest_tB903
    clc
    adc EntryOffsets,x
    tay
    LDA_LONG_Y SaveBuffer+1
    phx
    tyx
    ora f:SaveBuffer+6,x
    plx
    and EntryMasks,x
    rts
SlotEntryTest_tB903:
    tay
    LDA_LONG_Y SaveBuffer
    and #$01
    rts


; @original DrawRecordList 6F:B9A1
; WHAT IT DOES: Draws the selected slot's list of 14 entries and the score line: an entry not reached shows the unknown
; string (attribute $41), entry 0 its name with attribute $11, a reached entry its name with $51 when the slot's
; cleared bit for it is set and $41 when not. Then the score line (DrawSlotRecord) with the X the last entry left.
; HOW: The entry counted in the card's zero page word A (bios_a low); SlotEntryTest; CLEARED_MASKS against bytes $22
; and $23; DrawUnknownName or DrawEntryName; a tail jump to DrawSlotRecord.
; WAITS: no.
; Entry: nothing. Exit: as DrawSlotRecord, X the attribute of entry 13.
; HOW (port): as the original; DrawUnknownName and DrawEntryName are this file's; the final jump leaves X the attribute of entry 13 as the original does.
DrawRecordList:
.a8
.i8
    stz <zBiosAl
DrawRecordList_at5:
    ldx <zBiosAl
    jsr SlotEntryTest
    beq DrawRecordList_at0
    lda <zBiosAl
    beq DrawRecordList_at1
    ldy <zSaveSlot
    lda SlotOffsets,y
    tay
    cpx #$08
    bcc DrawRecordList_tB9B9
    iny
DrawRecordList_tB9B9:
    LDA_LONG_Y SaveScoreTotal+3
    and ClearedMasks,x
    beq DrawRecordList_at2
    ldx #SC_HI_CLEARED  ; X: the SNES palette bits of the name's words (scenes_text.inc), as DrawEntryTiles writes them
    bra DrawRecordList_tB9C7
DrawRecordList_at2:
    ldx #SC_HI_HILITE  ; X: the SNES palette bits of the name's words (scenes_text.inc), as DrawEntryTiles writes them
DrawRecordList_tB9C7:
    lda <zBiosAl
    bra DrawRecordList_at3
DrawRecordList_at0:
    ldx #SC_HI_HILITE  ; X: the SNES palette bits of the name's words (scenes_text.inc), as DrawEntryTiles writes them
    lda <zBiosAl
    jsr DrawUnknownName
    bra DrawRecordList_at4
DrawRecordList_at1:
    ldx #SC_HI_NORMAL  ; X: the SNES palette bits of the name's words (scenes_text.inc), as DrawEntryTiles writes them
DrawRecordList_at3:
    jsr DrawEntryName
DrawRecordList_at4:
    inc <zBiosAl
    lda <zBiosAl
    cmp #$0E
    bne DrawRecordList_at5
    jmp DrawSlotRecord


; @original DrawUnknownName 6F:B9E2
; WHAT IT DOES: Draws the string for an entry not reached at entry A's place.
; HOW: The place from ENTRY_PLACES, the string pointer from UNKNOWN_NAME, then the twelve tiles at $BA20.
; WAITS: no.
; Entry: A the entry, X the tiles' high byte. Exit: A the last tile, Y $0C, Z and C set, N clear; X kept.
; HOW (port): the video address from the entry's place is the hardware half DrawEntryPlace (Y the entry doubled), the twelve tiles the hardware half DrawEntryTiles (the string through zTemp00-01, in this file's bank; X the tiles' high byte); the string pointer is in UnknownName.
DrawUnknownName:
.a8
.i8
    asl a
    tay
    CALL DrawEntryPlace
    rep #$20
    .a16
    lda UnknownName
    sta <zTemp00
    sep #$20
    .a8
    bra DrawEntryName_tiles


; @original DrawEntryName 6F:BA02
; WHAT IT DOES: Draws entry A's name at its place.
; HOW: As DrawUnknownName, the string pointer from ENTRY_NAMES by the entry.
; WAITS: no.
; Entry, exit: as DrawUnknownName.
; HOW (port): as DrawUnknownName, the string pointer from EntryNames by the entry; DrawEntryName_tiles is the original's DrawEntryName+30 ($BA20).
DrawEntryName:
.a8
.i8
    asl a
    tay
    CALL DrawEntryPlace
    rep #$20
    .a16
    lda EntryNames,y
    sta <zTemp00
    sep #$20
    .a8
DrawEntryName_tiles:
    ldy #$00
    CALL DrawEntryTiles
    rts


; @original AnimateCharacterChoice 6F:BC0A
; WHAT IT DOES: The character page's two objects for a frame: object $33 (the character picture) is animated while it
; is on the screen (its Y low byte not zero); object $34 plays the list for the picture's character (bit 0 of $33's
; start argument) while its OBJ->work_d is not zero: 2 starts the list afresh, 1 goes on, and the list's end sets 0.
; HOW: PHX and PLX around it; AnimateCharacterPortrait; OBJ->work_d of $34 counted down from 2, its animation cleared;
; the list from PORTRAIT_FLASH_LISTS through zTemp10 and zTemp11; StepObjectFrames.
; WAITS: no.
; Entry: nothing. Exit: X kept, N and Z from it (the PLX); A, Y, C and V as the last step left them.
; HOW (port): as the original; object $33's Y word is at OBJ_Y plus $66 (the slot doubled); the list pointer is into PortraitFlashListData (this file's bank), stepped by StepObjectFrames.
AnimateCharacterChoice:
.a8
.i8
    phx
    ldx #$33
    lda OBJ_Y+$66
    beq AnimateCharacterChoice_at0
    jsr AnimateCharacterPortrait
    inx
    lda OBJ_WORK_D,x
    beq AnimateCharacterChoice_at0
    dec a
    beq AnimateCharacterChoice_at1
    stz OBJ_ANIM_TIMER,x
    stz OBJ_ANIM_STEP,x
    dec OBJ_WORK_D,x
AnimateCharacterChoice_at1:
    lda OBJ_START_ARG-1,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda PortraitFlashLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    tay
    bne AnimateCharacterChoice_at0
    stz OBJ_WORK_D,x
AnimateCharacterChoice_at0:
    plx
    rts


; @original AnimateCharacterPortrait 6F:BC43
; WHAT IT DOES: Steps the animation of the menu's character picture (the object whose start argument the character
; page sets to the slot's character). When the start argument has changed from the one shown (OBJ->work_d), the
; turning animation of the new one (start argument plus 2) starts; at its end the picture rests on its character's
; own (start argument less 2). Frames $31 and $37 of the turn play sounds $79 and $78.
; HOW: OBJ->start_arg against OBJ->work_d; OBJ->anim_timer and OBJ->anim_step cleared; the list from PORTRAIT_LISTS
; through zTemp10 and zTemp11; StepObjectFrames; OBJ->frame compared; SoundCommand as a tail jump.
; WAITS: no.
; Entry: X the object. Exit: Y A as StepObjectFrames left it (TAY); then held: A $FF, C clear, N set; ended: A the
; start argument less 2, N and Z from it, C clear; changed: A the frame, N, Z and C from its last compare, or as
; SoundCommand leaves them. X and V kept (V as StepObjectFrames keeps it).
; HOW (port): as the original; the list pointer is into PortraitListData (this file's bank), stepped by StepObjectFrames.
AnimateCharacterPortrait:
.a8
.i8
    lda OBJ_START_ARG,x
    cmp OBJ_WORK_D,x
    beq AnimateCharacterPortrait_tBC59
    stz OBJ_ANIM_TIMER,x
    stz OBJ_ANIM_STEP,x
    inc a
    inc a
    sta OBJ_WORK_D,x
    sta OBJ_START_ARG,x
AnimateCharacterPortrait_tBC59:
    asl a
    tay
    rep #$20
    .a16
    lda PortraitLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    tay
    beq AnimateCharacterPortrait_at0
    bcc AnimateCharacterPortrait_at1
    lda OBJ_FRAME,x
    cmp #$31
    beq AnimateCharacterPortrait_at2
    cmp #$37
    bne AnimateCharacterPortrait_at1
    lda #$78
    JUMP VecSoundCommand
AnimateCharacterPortrait_at0:
    lda OBJ_START_ARG,x
    dec a
    dec a
    bmi AnimateCharacterPortrait_at1
    sta OBJ_START_ARG,x
    sta OBJ_WORK_D,x
AnimateCharacterPortrait_at1:
    rts
AnimateCharacterPortrait_at2:
    lda #$79
    JUMP VecSoundCommand


; @original FileMenuReadSavePage 6B:9255
; @stop 925A
; WHAT IT DOES: Page 0: the save read, then the start screen.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: yes, in the steps that wait (the page of the save read).
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): the step in A and a JSR to MenuStepDispatch, the table of the page's steps after it (the original's table at $925A, written here as its routines' addresses).
FileMenuReadSavePage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuReadSave, FileMenuStartScreen


; @original FileMenuErasePage 6B:9341
; @stop 9346
; WHAT IT DOES: Page 5: erasing a slot.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: no.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $9346).
FileMenuErasePage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuEraseStart, FileMenuEraseWait


; @original FileMenuCopyPage 6B:93D2
; @stop 93DA
; WHAT IT DOES: Page 6: copying a slot; the cursor shakes each frame.
; HOW: JitterCursorObjects, then zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: no.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $93DA).
FileMenuCopyPage:
.a8
.i8
    CALL JitterCursorObjects
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuCopyPickFrom, FileMenuCopyDrawRows, FileMenuCopyPickTo, FileMenuCopyMake


; @original FileMenuNamePage 6B:958E
; @stop 9593
; WHAT IT DOES: Page 11: the name entry.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: no.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $9593).
FileMenuNamePage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr NameEntryStart, NameEntryType, NameEntryEnd


; @original FileMenuListPage 6B:9858
; @stop 985D
; WHAT IT DOES: Page 9: a slot's list.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: no.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $985D).
FileMenuListPage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuListStart, FileMenuListDraw, FileMenuSlideLeft, FileMenuListLeave


; @original FileMenuSlidePage 6B:9930
; @stop 9935
; WHAT IT DOES: Page 2: sliding to the item chosen.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: no.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $9935).
FileMenuSlidePage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuSlideStart, FileMenuSlideDraw, FileMenuSlideLeft, FileMenuSlideEnd


; @original FileMenuBackPage 6B:9B07
; @stop 9B0C
; WHAT IT DOES: Page 10: sliding back.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: no.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $9B0C).
FileMenuBackPage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuSlideBackStart, FileMenuSlideBack, FileMenuBackStart


; @original FileMenuBackToStartPage 6B:9B37
; @stop 9B3C
; WHAT IT DOES: Page 8: sliding back to the opening page.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: no.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $9B3C).
FileMenuBackToStartPage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuSlidePrepare, FileMenuSlideBack, FileMenuBackToStart


; @original FileMenuOpenPage 6B:9C24
; @stop 9C29
; WHAT IT DOES: Page 1: the opening page.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: no.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $9C29).
FileMenuOpenPage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuOpenStart, FileMenuOpenSlots, FileMenuOpenPick


; @original MenuStepDispatch 6B:9DF4
; WHAT IT DOES: Goes to the handler the table after the caller's JSR names for step A: the file menu's pages and their steps.
; HOW: A doubled plus one in X; the return address pulled into the operand of its own JMP, which then reads the word at that address plus X.
; WAITS: no.
; Entry: A the step, the table's address less one on the stack. Exit: the target; A the operand's high byte, N and Z from it, X twice the step plus one, C bit 7 of the step.
; HOW (port): the caller's table follows its JSR: the return address on the stack points one before the table, so the word at that address plus 2 * step + 1 is the handler. It is read through the stack (stack-relative indirect, indexed by Y) and put over the return address less one, the caller's Y kept; RTS then goes to the handler with the page's caller's return address below it. Entry: A the step, the call's return address on the stack. Exit: the handler runs; X twice the step plus one, A 16-bit word's low byte.
MenuStepDispatch:
.a8
.i8
    asl a
    inc a
    tax
    phy
    txy
    rep #$20
.a16
    lda (2,s),y
    dec a
    sta 2,s
    sep #$20
.a8
    ply
    rts


; @original PlaceMenuPortraits 6F:B027
; WHAT IT DOES: Puts objects $0E and $0F on the screen at Y $D8, X from $B049, frames 2 and 1.
; HOW: ClearObject, three stores and TYA, INC, EOR 3 to the frame, twice (the second falls through).
; WAITS: no.
; Entry: nothing. Exit: A 1, N and Z from it, X $0F, Y 1, C kept.
; HOW (port): as the original; the word fields of the object (OBJ_Y, OBJ_X) are stored by their low bytes (byte data) with the slot doubled in Y (SLOT2F/YKEEP: A, X, Y and the flags kept); BSR is a JSR.
PlaceMenuPortraits:
.a8
.i8
    ldx #$0E
    ldy #$00
    jsr PlaceMenuPortraits_at0
    inx
    iny
PlaceMenuPortraits_at0:
    CALL VecClearObject
    lda #$05
    sta OBJ_SPRITE_SET,x
    lda PortraitXs,y
    xba
    SLOT2F
    lda #$D8
    sta OBJ_Y,y
    xba
    sta OBJ_X,y
    YKEEP
    tya
    inc a
    eor #$03
    sta OBJ_FRAME,x
    rts


; @original PlaceMenuMarks 6F:B04B
; WHAT IT DOES: Puts objects $0C and $0D on the screen at Y $C0, X from $B066.
; HOW: ClearObject and three stores, twice (the second falls through).
; WAITS: no.
; Entry: nothing. Exit: A the second X, N and Z from it, X $0D, Y 1, C kept.
; HOW (port): as PlaceMenuPortraits.
PlaceMenuMarks:
.a8
.i8
    ldx #$0C
    ldy #$00
    jsr PlaceMenuMarks_at0
    inx
    iny
PlaceMenuMarks_at0:
    CALL VecClearObject
    lda #$05
    sta OBJ_SPRITE_SET,x
    lda MarkXs,y
    xba
    SLOT2F
    lda #$C0
    sta OBJ_Y,y
    xba
    sta OBJ_X,y
    YKEEP
    rts


; @original AnimateMenuMarks 6F:B17C
; WHAT IT DOES: Turns objects $0C and $0D through frames 5 to 12, one every four frames.
; HOW: zFrameTick shifted right twice, ANDed with 7, plus 5, into both frames.
; WAITS: no.
; Entry: nothing. Exit: A the frame, N and Z from it, C and V clear; X and Y kept.
; HOW (port): as the original; AnimateMenuMarks_rts is its RTS ($B18B).
AnimateMenuMarks:
.a8
.i8
    lda <zFrameTick
    lsr a
    lsr a
    and #$07
    clc
    adc #$05
    sta OBJ_FRAME+12
    sta OBJ_FRAME+13
AnimateMenuMarks_rts:
    rts


; @original MusicSelectStep 6F:B68B
; WHAT IT DOES: The slot page's frame. Button II, or button I on item $1E, leaves for page $0A (the track playing
; started again, repeating, if one was). Button I on item $1D pauses the CD and marks it paused; on item $1C pauses it
; and plays the slot's chosen track once. Left and right change the slot's choice among 13 and draw it. Otherwise the
; cursor moves by the pad and shakes.
; HOW: The trigger's bits one at a time; MenuSlotMusic of zSaveSlot; DrawSlotMark; CdPlayRepeat, cd_pause, CdPlayOnce
; with the track from $B705; CursorMoveByPad (menu 5), JitterCursorObjects.
; WAITS: yes, on the drive, in the CD calls.
; Entry: from the menu's page table. Exit: as the arm that ran last leaves them.
; HOW (port): as the original; the slot's mark byte (BW-RAM bank $42) is read and written through X by LDA_LONG_Y and STA_LONG_Y; the CD calls are CALLs; STY of the playing track goes through A.
MusicSelectStep:
.a8
.i8
    lda BiosJoyTrigger
    and #$01
    beq MusicSelectStep_at2
    jmp MusicSelectStep_tB6CD
MusicSelectStep_at2:
    lda BiosJoyTrigger
    and #$02
    beq MusicSelectStep_at3
    jmp MusicSelectStep_tB6DD
MusicSelectStep_at3:
    lda BiosJoyTrigger
    and #$80
    bne MusicSelectStep_at0
    lda BiosJoyTrigger
    and #$20
    bne MusicSelectStep_at1
    ldy #$05
    CALL CursorMoveByPad
    CALL JitterCursorObjects
    rts
MusicSelectStep_at0:
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotMusic
    dec a
    bpl MusicSelectStep_tB6C7
    lda #$0C
    bra MusicSelectStep_tB6C7
MusicSelectStep_at1:
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotMusic
    inc a
    cmp #$0D
    bne MusicSelectStep_tB6C7
    lda #$00
MusicSelectStep_tB6C7:
    STA_LONG_Y MenuSlotMusic
    jmp DrawSlotMark
MusicSelectStep_tB6CD:
    lda OBJ_FLASH_FRAMES
    cmp #$1E
    beq MusicSelectStep_tB6DD
    cmp #$1D
    beq MusicSelectStep_tB6EC
    cmp #$1C
    beq MusicSelectStep_tB6F4
    rts
MusicSelectStep_tB6DD:
    lda f:MenuMusicPlaying
    beq MusicSelectStep_tB6E7
    lda #$0E
    CALL VecCdPlayRepeat
MusicSelectStep_tB6E7:
    lda #$0A
    JUMP SetMenuPage
MusicSelectStep_tB6EC:
    lda #$FF
    sta f:MenuMusicPlaying
    JUMP BiosCdPause
MusicSelectStep_tB6F4:
    CALL BiosCdPause
    ldx <zSaveSlot
    lda f:MenuSlotMusic,x
    tay
    sta f:MenuMusicPlaying
    lda MusicTracks,y
    JUMP VecCdPlayOnce


; @original FileMenuLeaveStep 6F:BB1D
; WHAT IT DOES: The page that leaves the file menu for the game. First: the saved colours cleared, all colours saved
; to super RAM (script slot 0 as kind 6), nine fade steps set up and the CD faded. Then, a frame at a time: when the
; step's frames are out, the 512 saved colours are faded one step and written back (kind 7); after the ninth step the
; screen's first row at $1100 is blanked, the game state wiped, the slot copied to the work area, the backup written
; (unless there is no slot), and the mode is done.
; HOW: Two TAIs from the zero bytes at $4003; StartScriptSlotKind6B and 7B; cd_fade; bank $12 (or $30 when bit 0 of
; zIdleFlag is set) plus the base at MPR6; the fade of $D000 to $D3FF; SelectVramWriteAddress and ST; ResetGameState,
; SlotToWorkArea, BackupWrite.
; WAITS: yes, in ResetGameState (the vertical blank) on the last step.
; Entry: from the menu's page table. Exit: as the arm that ran last leaves them.
; HOW (port): as the original; the two block clears (TAI from KernelZeros) are CALL ClearListChannels and FileMenuClearScriptSlots (this file's, X and flags kept); the bank mapping (TAM #$40) of the saved colours is gone (the saved colours are the engine's SNES-colour area) and the 512-colour fade is bg_pal's ColourFadeSaved (A 0: every colour); the blank first row at $1100 is the hardware half FileMenuBlankFirstRow. Y as JitterCursorObjects leaves it is the script StartScriptSlotKind6B starts, as in the original.
FileMenuLeaveStep:
.a8
.i8
    CALL JitterCursorObjects
    lda <zField80
    bne FileMenuLeaveStep_tBB48
    CALL ClearListChannels
    jsr FileMenuClearScriptSlots
    ldx #$00
    CALL StartScriptSlotKind6B
    lda #$09
    sta OBJ_WORK_D+16
    lda #$01
    sta OBJ_WORK_E+16
    lda #$0C
    CALL BiosCdFade
    inc <zField80
FileMenuLeaveStep_at0:
    rts
FileMenuLeaveStep_tBB48:
    dec OBJ_WORK_E+16
    bne FileMenuLeaveStep_at0
    lda #$00
    CALL ColourFadeSaved        ; every saved colour (the SNES colours kind 6 saved) one step down
    ldx #$00
    CALL StartScriptSlotKind7B
    lda #$08
    sta OBJ_WORK_E+16
    dec OBJ_WORK_D+16
    bne FileMenuLeaveStep_at5
    CALL FileMenuBlankFirstRow
    CALL VecResetGameState
    CALL SlotToWorkArea
    lda <zSaveSlot
    bmi FileMenuLeaveStep_at7
    CALL VecBackupWrite
FileMenuLeaveStep_at7:
    inc <zModeDone
FileMenuLeaveStep_at5:
    rts

; The original's TAI from the kernel's zeros over the script slots' 96 bytes: A, X, Y and the flags kept.
FileMenuClearScriptSlots:
.a8
.i8
    php
    phx
    CLEAR_ORIG_3C00_96                  ; the 96 bytes from ScriptSlotKind, by the original's addresses
    plx
    plp
    rts


; @original FileMenuNoticePage 6F:BD14
; @stop BD19
; WHAT IT DOES: Page 13: the backup notice.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: yes, in the first step.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $BD19).
FileMenuNoticePage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuNoticeStart, FileMenuNoticeDraw, FileMenuNoticeWait


; @original FileMenuNoticeStart 6F:BD1F
; WHAT IT DOES: The backup notice page's first step: the game state wiped, list $19 and script $0E started, the page's
; objects placed.
; HOW: ResetGameState, StartListChannel0Kind2, StartScriptSlot0Kind1, PlaceMenuMarks, PlaceMenuPortraits,
; MenuStepAdvance.
; WAITS: yes, in ResetGameState (the vertical blank).
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): the calls in turn.
FileMenuNoticeStart:
.a8
.i8
    CALL VecResetGameState
    lda #$19
    CALL VecStartListChannel0Kind2
    lda #$0E
    CALL VecStartScriptSlot0Kind1
    jsr PlaceMenuMarks
    jsr PlaceMenuPortraits
    JUMP MenuStepAdvance


; @original FileMenuNoticeDraw 6F:BD35
; WHAT IT DOES: The notice page's second step: script $0F and the strings drawn.
; HOW: StartScriptSlot0Kind1, DrawMenuNotice, MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): the calls in turn.
FileMenuNoticeDraw:
.a8
.i8
    lda #$0F
    CALL VecStartScriptSlot0Kind1
    jsr DrawMenuNotice
    JUMP MenuStepAdvance


; @original FileMenuNoticeWait 6F:BD40
; WHAT IT DOES: The notice stays up until button I: then the mode is done with no save slot, and the intro scenes are
; asked for.
; HOW: AnimateMenuMarks, the trigger's bit 0; SMB3 zModeEvents, zSaveSlot $FF, zModeDone counted up.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: no button: A 0, Z set; else A $FF, N and Z from zModeDone.
; HOW (port): as the original; SMB3 is a TSB with the mask (A is loaded next).
FileMenuNoticeWait:
.a8
.i8
    jsr AnimateMenuMarks
    lda BiosJoyTrigger
    and #$01
    beq FileMenuNoticeWait_at0
    lda #$08
    tsb <zModeEvents
    lda #$FF
    sta <zSaveSlot
    inc <zModeDone
FileMenuNoticeWait_at0:
    rts


; @original DrawMenuNotice 6F:BD53
; WHAT IT DOES: Draws the notice of the backup memory: the string for ContinueChoice (0 or 1), then two more.
; HOW: The string pointers at $BD6D, drawn by two BSR and a fall through, the Y index 0 or 2, then 4, then 6.
; WAITS: no.
; Entry: nothing. Exit: as the last DrawGlyphText leaves them.
; HOW (port): as the original (BSR is JSR); the strings are in this file's bank, MenuMessages points into MenuMessageData.
DrawMenuNotice:
.a8
.i8
    lda ContinueChoice
    asl a
    tay
    jsr DrawMenuNotice_at0
    ldy #$04
    jsr DrawMenuNotice_at0
    ldy #$06
DrawMenuNotice_at0:
    rep #$20
    .a16
    lda MenuMessages,y
    sta <zTemp00
    sep #$20
    .a8
    JUMP DrawGlyphText


; @original FileMenuShopPage 6F:B712
; @stop B717
; WHAT IT DOES: Page 15: the shop.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: no.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $B717).
FileMenuShopPage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuShopStart, FileMenuShopStep


; @original FileMenuShopStart 6F:B71B
; WHAT IT DOES: The shop page's first step: the cursor objects to the screen's middle, row and column 0, sent to the
; row's places, the entry's line shown; the step goes on.
; HOW: Four stores, two STZ, PlaceShopCursor, ShowShopLine, MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): as the original; X is 0, so the objects' word fields are OBJ_X and OBJ_Y plus 0 and 2.
FileMenuShopStart:
.a8
.i8
    ldx #$00
    lda #$80
    sta OBJ_X
    sta OBJ_Y
    sta OBJ_X+2
    sta OBJ_Y+2
    stz OBJ_FLASH_FRAMES,x
    stz OBJ_WORK_H,x
    jsr PlaceShopCursor
    jsr ShowShopLine
    JUMP MenuStepAdvance


; @original PlaceShopCursor 6F:B739
; WHAT IT DOES: Sends the shop's two cursor objects to the row's places: Y $88 and X $08 and $F8, or, on the last
; row, Y $C8 and X $60 and $A0; both marked moving.
; HOW: OBJ->work_h compared with 7; the targets in OBJ->work_f (X) and OBJ->work_g (Y); OBJ->work_e 1.
; WAITS: no.
; Entry: X the first object. Exit: A 1, N and Z clear, Y the row, C from the compare; X kept.
; HOW (port): as the original.
PlaceShopCursor:
.a8
.i8
    ldy OBJ_WORK_H,x
    cpy #$07
    bne PlaceShopCursor_at0
    lda #$C8
    sta OBJ_WORK_G,x
    sta OBJ_WORK_G+1,x
    lda #$60
    sta OBJ_TALLY_STEP,x
    lda #$A0
    sta OBJ_TALLY_STEP+1,x
    bra PlaceShopCursor_at1
PlaceShopCursor_at0:
    lda #$88
    sta OBJ_WORK_G,x
    sta OBJ_WORK_G+1,x
    lda #$08
    sta OBJ_TALLY_STEP,x
    lda #$F8
    sta OBJ_TALLY_STEP+1,x
PlaceShopCursor_at1:
    lda #$01
    sta OBJ_TALLY_WAIT,x
    sta OBJ_TALLY_WAIT+1,x
    rts


; @original FileMenuShopStep 6F:B76F
; WHAT IT DOES: The shop's frame. The pad moves the cursor (left and right change column, except on the last row; up
; and down change row) and the old and new entries' lines are redrawn; the objects move. Button I: on the last row,
; back to page $0A; else an entry already bought starts its stage; one not bought is bought if the slot's total score
; reaches its price and the slot has reached it (the price taken from the score in decimal, the slot's record redrawn),
; else sound $41. Button II: back to page $0A.
; HOW: HideShopLine, the pad's bits, PlaceShopCursor, ShowShopLine; MoveShopCursor; the entry doubled in the card's
; zero page A; SlotScoreReaches, SlotEntryTest; ORA into the bought bits; SED, three SBCs, CLD; DrawSlotScore; the
; stage from $B881, sound $3F, SMB4 zModeEvents, page $10.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as the arm that ran last.
; HOW (port): as the original; the slot's score and flag bytes (BW-RAM bank $42) by LDA_LONG_Y and STA_LONG_Y (X kept; the carry kept through them, so the three decimal subtracts chain); SMB4 is a TSB with the mask; the far branches are jumps.
FileMenuShopStep:
.a8
.i8
    ldx #$00
    lda BiosJoyTrigger
    and #$F0
    bne FileMenuShopStep_at14
    jmp FileMenuShopStep_tB7CA
FileMenuShopStep_at14:
    jsr HideShopLine
    lda BiosJoyTrigger
    and #$A0
    beq FileMenuShopStep_at0
    lda OBJ_WORK_H,x
    cmp #$07
    beq FileMenuShopStep_at0
    lda OBJ_FLASH_FRAMES,x
    eor #$01
    sta OBJ_FLASH_FRAMES,x
FileMenuShopStep_at0:
    lda BiosJoyTrigger
    and #$40
    beq FileMenuShopStep_at1
    lda OBJ_WORK_H,x
    inc a
    cmp #$08
    bne FileMenuShopStep_at2
    lda #$00
FileMenuShopStep_at2:
    sta OBJ_WORK_H,x
FileMenuShopStep_at1:
    lda BiosJoyTrigger
    and #$10
    beq FileMenuShopStep_at3
    lda OBJ_WORK_H,x
    dec a
    bpl FileMenuShopStep_at4
    lda #$07
FileMenuShopStep_at4:
    sta OBJ_WORK_H,x
FileMenuShopStep_at3:
    lda OBJ_WORK_H,x
    cmp #$07
    beq FileMenuShopStep_tB7C4
    ldy OBJ_FLASH_FRAMES,x
    beq FileMenuShopStep_tB7C4
    clc
    adc #$07
FileMenuShopStep_tB7C4:
    jsr PlaceShopCursor
    jsr ShowShopLine
FileMenuShopStep_tB7CA:
    jsr MoveShopCursor
    lda BiosJoyTrigger
    and #$01
    bne FileMenuShopStep_at5
    jmp FileMenuShopStep_tB86F
FileMenuShopStep_at5:
    ldx #$00
    lda OBJ_WORK_H,x
    cmp #$07
    bne FileMenuShopStep_at6
    jmp FileMenuShopStep_at7
FileMenuShopStep_at6:
    ldy OBJ_FLASH_FRAMES,x
    beq FileMenuShopStep_at8
    clc
    adc #$07
FileMenuShopStep_at8:
    asl a
    sta <zBiosAl
    lda <zBiosAl
    lsr a
    tax
    ldy <zSaveSlot
    lda SlotOffsets,y
    tay
    cpx #$08
    bcc FileMenuShopStep_tB7FC
    iny
FileMenuShopStep_tB7FC:
    LDA_LONG_Y SaveScoreTotal+3
    and ClearedMasks,x
    beq FileMenuShopStep_at15
    jmp FileMenuShopStep_at9
FileMenuShopStep_at15:
    ldy <zBiosAl
    jsr SlotScoreReaches
    bcs FileMenuShopStep_at16
    jmp FileMenuShopStep_at10
FileMenuShopStep_at16:
    ldy <zBiosAl
    jsr SlotEntryTest
    bne FileMenuShopStep_at17
    jmp FileMenuShopStep_at10
FileMenuShopStep_at17:
    lda <zBiosAl
    lsr a
    tax
    ldy <zSaveSlot
    lda SlotOffsets,y
    tay
    cpx #$08
    bcc FileMenuShopStep_at11
    iny
FileMenuShopStep_at11:
    LDA_LONG_Y SaveScoreTotal+3
    ora ClearedMasks,x
    STA_LONG_Y SaveScoreTotal+3
    ldx <zBiosAl
    ldy <zSaveSlot
    lda SlotOffsets,y
    tay
    sed
    LDA_LONG_Y SaveScoreTotal
    sec
    sbc RecordScores,x
    STA_LONG_Y SaveScoreTotal
    LDA_LONG_Y SaveScoreTotal+1
    sbc RecordScores+1,x
    STA_LONG_Y SaveScoreTotal+1
    LDA_LONG_Y SaveScoreTotal+2
    sbc #$00
    STA_LONG_Y SaveScoreTotal+2
    cld
    CALL DrawSlotScore
FileMenuShopStep_at9:
    lda #$00
    sta <zCharacter
    lda <zBiosAl
    lsr a
    tay
    cpy #$0D
    bne FileMenuShopStep_at12
    inc <zCharacter
FileMenuShopStep_at12:
    lda ShopStages,y
    sta <zStage
    lda #$10
    tsb <zModeEvents
    lda #$3F
    CALL VecSoundCommand
    lda #$10
    JUMP SetMenuPage
FileMenuShopStep_tB86F:
    lda BiosJoyTrigger
    and #$02
    beq FileMenuShopStep_at13
FileMenuShopStep_at7:
    lda #$0A
    JUMP SetMenuPage
FileMenuShopStep_at10:
    lda #$41
    CALL VecSoundCommand
FileMenuShopStep_at13:
    rts


; @original MoveShopCursor 6F:B88F
; WHAT IT DOES: Moves the two cursor objects: each, while moving, takes a velocity of half the distance left (signed
; halving by ROR and EOR), halved again, applies it, and stops on its place; both take their frame from the tick.
; HOW: BSR for object 0, INX, and the same code falls through for object 1.
; WAITS: no. The speeds are 16-bit: (target - position) as the low byte's difference with the carry rotated in from the top is one 16-bit ror of that byte placed in the high half (xba, and #$FF00, ror a, eor #$8000), stored as one word.
; Entry: nothing. Exit: A object 1's frame, N and Z from it, C bit 1 of the tick, X 1; Y and V as the moves left them.
; HOW (port): as the original (BSR is JSR; the first object, then X plus one runs the same code); the velocity words (OBJ_VX, OBJ_VY) and the position words are reached by the slot doubled in Y (SLOT_Y2), the sign-extending halves built through A with the carry of the ROR.
MoveShopCursor:
.a8
.i8
    ldx #$00
    jsr MoveShopCursor_tB893
    inx
MoveShopCursor_tB893:
    lda OBJ_TALLY_WAIT,x
    beq MoveShopCursor_at0
    lda OBJ_TALLY_STEP,x
    sec
    SLOT_Y2
    sbc OBJ_X,y
    xba
    rep #$20
    .a16
    and #$FF00
    ror a
    eor #$8000
    sta OBJ_VX,y
    sep #$20
    .a8
    lda OBJ_WORK_G,x
    sec
    sbc OBJ_Y,y
    xba
    rep #$20
    .a16
    and #$FF00
    ror a
    eor #$8000
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL HalveObjectVelocity
    CALL VecApplyVelocity
    SLOT_Y2
    lda OBJ_Y,y
    cmp #$B0
    lda #$00
    rol a
    tay
    lda ShopFrames,y
    sta OBJ_FRAME,x
    SLOT_Y2
    lda OBJ_X,y
    cmp OBJ_TALLY_STEP,x
    bne MoveShopCursor_at0
    lda OBJ_Y,y
    cmp OBJ_WORK_G,x
    bne MoveShopCursor_at0
    stz OBJ_TALLY_WAIT,x
MoveShopCursor_at0:
    JUMP ObjectFrameFromTick


; @original ShowShopLine 6F:B924
; WHAT IT DOES: Draws the score line for the cursor's entry and its name highlighted (attribute $11); an entry not
; reached shows the unknown string.
; HOW: PHX; DrawSlotRecord; the entry; SlotEntryTest; DrawUnknownName or DrawEntryName; PLX.
; WAITS: no.
; Entry: X the cursor object. Exit: X kept, N and Z from it; A, Y, C and V as the last call left them.
; HOW (port): as the original.
ShowShopLine:
.a8
.i8
    phx
    jsr DrawSlotRecord
    lda OBJ_WORK_H,x
    cmp #$07
    beq ShowShopLine_at0
    ldy OBJ_FLASH_FRAMES,x
    beq ShowShopLine_at1
    clc
    adc #$07
ShowShopLine_at1:
    sta <zBiosAl
    tax
    jsr SlotEntryTest
    bne ShowShopLine_at2
    ldx #SC_HI_NORMAL  ; X: the SNES palette bits of the name's words (scenes_text.inc), as DrawEntryTiles writes them
    lda <zBiosAl
    jsr DrawUnknownName
    bra ShowShopLine_at0
ShowShopLine_at2:
    lda <zBiosAl
    ldx #SC_HI_NORMAL  ; X: the SNES palette bits of the name's words (scenes_text.inc), as DrawEntryTiles writes them
    jsr DrawEntryName
ShowShopLine_at0:
    plx
    rts


; @original HideShopLine 6F:B951
; WHAT IT DOES: Draws the cursor's entry back in its plain look: the unknown string when not reached, else its name,
; $51 when bought and $41 when not.
; HOW: PHX; the entry; SlotEntryTest; the bought bit; SAX to put the attribute in X and the entry in A; DrawEntryName;
; PLX.
; WAITS: no.
; Entry: X the cursor object. Exit: as ShowShopLine.
; HOW (port): as the original; SAX (A and X swapped) is PHA, TXA, PLX.
HideShopLine:
.a8
.i8
    phx
    lda OBJ_WORK_H,x
    cmp #$07
    beq HideShopLine_at0
    ldy OBJ_FLASH_FRAMES,x
    beq HideShopLine_at1
    clc
    adc #$07
HideShopLine_at1:
    sta <zBiosAl
    tax
    jsr SlotEntryTest
    bne HideShopLine_at2
    ldx #SC_HI_HILITE  ; X: the SNES palette bits of the name's words (scenes_text.inc), as DrawEntryTiles writes them
    lda <zBiosAl
    jsr DrawUnknownName
    bra HideShopLine_at0
HideShopLine_at2:
    lda <zBiosAl
    tax
    ldy <zSaveSlot
    lda SlotOffsets,y
    tay
    cpx #$08
    bcc HideShopLine_tB980
    iny
HideShopLine_tB980:
    LDA_LONG_Y SaveScoreTotal+3
    and ClearedMasks,x
    beq HideShopLine_at3
    lda #$51
    bra HideShopLine_at4
HideShopLine_at3:
    lda #$41
HideShopLine_at4:
    pha
    txa
    plx
    jsr DrawEntryName
HideShopLine_at0:
    plx
    rts


; @original FileMenuMapPage 6F:AD9B
; @stop ADA0
; WHAT IT DOES: Page 12: the stage map.
; HOW: zField80 in A and a JSR to MenuStepDispatch, the table after it.
; WAITS: yes, in the steps that wipe the game state.
; Entry: from the menu's page table. Exit: as the step leaves them.
; HOW (port): as FileMenuReadSavePage (the table at $ADA0). MapFlags and MapStart are the original's $3D00 and $3D10: StageVramBuffer and StageVramBuffer+16.
FileMenuMapPage:
.a8
.i8
    lda <zField80
    jsr MenuStepDispatch
    .addr FileMenuMapStart, FileMenuMapDraw, FileMenuMapStep, FileMenuMapLeaveStart
    .addr FileMenuMapLeaveObjects, FileMenuMapLeaveList, FileMenuMapLeaveDraw


; @original FileMenuMapStart 6F:ADAE
; WHAT IT DOES: The map page's first step: the game state wiped, list $19 and script $0F, the position kept in
; MAP_START, the open positions found, and the map's objects placed.
; HOW: ResetGameState and the calls in order; MenuStepAdvance.
; WAITS: yes, in ResetGameState (the vertical blank).
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): the calls in turn; the slot's progress byte (BW-RAM bank $42) is read through X by LDA_LONG_Y.
FileMenuMapStart:
.a8
.i8
    CALL VecResetGameState
    lda #$19
    CALL VecStartListChannel0Kind2
    lda #$0F
    CALL VecStartScriptSlot0Kind1
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotProgress
    sta MapStart
    CALL SlotClearedFlags
    jsr PlaceMapBackground
    jsr PlaceMenuMarks
    jsr PlaceMenuPortraits
    jsr PlaceMapMarks
    jsr LightMapMarks
    jsr PlaceMapPath
    JUMP MenuStepAdvance


; @original FileMenuMapDraw 6F:ADDB
; WHAT IT DOES: The map page's second step: the position's strings drawn.
; HOW: DrawMapStrings, MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): DrawMapStrings, MenuStepAdvance.
FileMenuMapDraw:
.a8
.i8
    jsr DrawMapStrings
    JUMP MenuStepAdvance


; @original FileMenuMapStep 6F:ADE1
; WHAT IT DOES: The map's frame: the objects animate and the pad moves the position. Button I goes on a step with sound
; $3F; button II goes on a step with the entry position put back, bit 7 set.
; HOW: MoveMapCursor, AnimateMenuMarks, BlinkMapMarks, AnimateMapPath, MoveOnMap; the trigger's bits 0 and 1.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as the arm that ran last.
; HOW (port): as the original; MenuStepAdvance is called (the original's JSR) and the routine goes on.
FileMenuMapStep:
.a8
.i8
    jsr MoveMapCursor
    jsr AnimateMenuMarks
    jsr BlinkMapMarks
    jsr AnimateMapPath
    jsr MoveOnMap
    lda BiosJoyTrigger
    and #$03
    beq FileMenuMapStep_at0
    CALL MenuStepAdvance
    lda BiosJoyTrigger
    and #$01
    bne FileMenuMapStep_at1
    lda MapStart
    ldy <zSaveSlot
    ora #$80
    STA_LONG_Y MenuSlotProgress
    bra FileMenuMapStep_at0
FileMenuMapStep_at1:
    lda #$3F
    CALL VecSoundCommand
FileMenuMapStep_at0:
    rts


; @original FileMenuMapLeaveStart 6F:AE13
; WHAT IT DOES: The map page's step after the pick: the game state wiped, the start screen's lists again.
; HOW: ResetGameState, list $0D on channel 0, lists 0 and 1 as kind 3 on channels 7 and 6, MenuStepAdvance.
; WAITS: yes, in ResetGameState (the vertical blank).
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): the calls in turn.
FileMenuMapLeaveStart:
.a8
.i8
    CALL VecResetGameState
    lda #$0D
    CALL VecStartListChannel0Kind2
    ldx #$07
    lda #$00
    CALL VecStartListChannelKind3
    ldx #$06
    lda #$01
    CALL VecStartListChannelKind3
    JUMP MenuStepAdvance


; @original FileMenuMapLeaveObjects 6F:AE2B
; WHAT IT DOES: Puts the slot page's objects back; the cursor on item $15 when button II left the map (the bit
; cleared), else on $13.
; HOW: List $0F, object list 0, bit 7 of MenuSlotProgress, PlaceCursorObjects, MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): as the original; the progress byte through X by LDA_LONG_Y and STA_LONG_Y (N from the byte kept).
FileMenuMapLeaveObjects:
.a8
.i8
    lda #$0F
    CALL VecStartListChannel0Kind2
    lda #$00
    CALL PlaceObjectList
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotProgress
    bpl FileMenuMapLeaveObjects_at0
    and #$7F
    STA_LONG_Y MenuSlotProgress
    lda #$15
    bra FileMenuMapLeaveObjects_tAE46
FileMenuMapLeaveObjects_at0:
    lda #$13
FileMenuMapLeaveObjects_tAE46:
    CALL PlaceCursorObjects
    JUMP MenuStepAdvance


; @original FileMenuMapLeaveList 6F:AE4C
; WHAT IT DOES: Draws the slot menu and starts list $13 for a slot with data, $12 without.
; HOW: DrawSlotMenu, bit 0 of the slot's first byte, StartListChannel0Kind2, MenuStepAdvance.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: as MenuStepAdvance.
; HOW (port): as the original.
FileMenuMapLeaveList:
.a8
.i8
    jsr DrawSlotMenu
    ldy <zSaveSlot
    ldx SlotOffsets,y
    lda f:SaveBuffer,x
    lsr a
    lda #$13
    bcs FileMenuMapLeaveList_at0
    dec a
FileMenuMapLeaveList_at0:
    CALL VecStartListChannel0Kind2
    JUMP MenuStepAdvance


; @original FileMenuMapLeaveDraw 6F:AE63
; WHAT IT DOES: Draws the slot page a screen to the left of the map and goes back to page 7: script $0E, the slot's
; details, name and percentage, its objects and character picture, then objects $10 to $3F moved a screen left and the
; scroll a screen right.
; HOW: As the end of FileMenuSlideDraw for a slot, with frame $34 from $AEDF; DEC of x_hi over objects $10 to $3F, INC
; of the scroll's high byte; SetMenuPage 7.
; WAITS: no.
; Entry: from MenuStepDispatch. Exit: A 0, N and Z from 7, X $40, the rest as the draws leave them.
; HOW (port): as the original; the loop over objects $10 to $3F moves their X words' high bytes with X the slot doubled ($20 to $7E, then X $40 again), the scroll's high byte is ScrollX+1.
FileMenuMapLeaveDraw:
.a8
.i8
    lda #$0E
    CALL VecStartScriptSlot0Kind1
    CALL DrawSlotDetails
    CALL DrawCursorRowDigit
    lda <zSaveSlot
    clc
    adc #$06
    CALL DrawSlotName
    lda <zSaveSlot
    clc
    adc #$06
    CALL DrawSlotPercent
    ldy <zSaveSlot
    ldx SlotOffsets,y
    lda f:SaveBuffer,x
    lsr a
    lda #$03
    bcs FileMenuMapLeaveDraw_at0
    lda #$05
FileMenuMapLeaveDraw_at0:
    CALL PlaceObjectList
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotCharacter
    sta OBJ_START_ARG+51
    sta OBJ_WORK_D+51
    tax
    phx
    ldx SlotOffsets,y
    lda f:SaveBuffer,x
    plx
    lsr a
    bcc FileMenuMapLeaveDraw_at1
    lda MapObjectFrames,x
    sta OBJ_FRAME+52
FileMenuMapLeaveDraw_at1:
    ldy <zSaveSlot
    ldx SlotOffsets,y
    lda f:SaveBuffer,x
    lsr a
    bcs FileMenuMapLeaveDraw_at2
    stz OBJ_FRAME+49
FileMenuMapLeaveDraw_at2:
    lsr a
    bcs FileMenuMapLeaveDraw_at3
    stz OBJ_FRAME+50
FileMenuMapLeaveDraw_at3:
    lsr a
    bcs FileMenuMapLeaveDraw_at4
    stz OBJ_FRAME+47
FileMenuMapLeaveDraw_at4:
    lsr a
    bcs FileMenuMapLeaveDraw_at5
    stz OBJ_FRAME+48
FileMenuMapLeaveDraw_at5:
    ldx #$20
FileMenuMapLeaveDraw_tAECF:
    dec OBJ_X+1,x
    inx
    inx
    cpx #$80
    bne FileMenuMapLeaveDraw_tAECF
    ldx #$40
    inc ScrollX+1
    lda #$07
    JUMP SetMenuPage


; @original MoveOnMap 6F:AEE1
; WHAT IT DOES: Moves the slot's position by the pad: to the neighbour in the direction pressed when it is open; for
; left or right, when that one is closed, to the one the fifth or sixth table gives, if open.
; HOW: The first set bit of the pad's top four (a loop of ASL) picks the table; ($00),Y; PutOutMapMarks, the new
; position, PlaceMapPath, LightMapMarks, DrawMapStrings, sound $22.
; WAITS: no.
; Entry: nothing. Exit: as the arm that ran last.
; HOW (port): as the original; the neighbour tables are this file's (MapNeighbours points into MapNeighbourData), read through (zTemp00),Y in this file's bank; the progress byte by LDA_LONG_Y and STA_LONG_Y.
MoveOnMap:
.a8
.i8
    lda BiosJoyTrigger
    and #$F0
    bne MoveOnMap_at4
    rts
MoveOnMap_at4:
    ldy #$FF
MoveOnMap_at1:
    iny
    asl a
    bcc MoveOnMap_at1
    tya
    asl a
    tay
    rep #$20
    .a16
    lda MapNeighbours,y
    sta <zTemp00
    sep #$20
    .a8
    ldx <zSaveSlot
    lda f:MenuSlotProgress,x
    tay
    lda (<zTemp00),y
    tax
    lda StageVramBuffer,x
    beq MoveOnMap_tAF22
MoveOnMap_at3:
    phx
    jsr PutOutMapMarks
    plx
    txa
    ldy <zSaveSlot
    STA_LONG_Y MenuSlotProgress
    jsr PlaceMapPath
    jsr LightMapMarks
    jsr DrawMapStrings
    lda #$22
    CALL VecSoundCommand
MoveOnMap_at0:
    rts
MoveOnMap_tAF22:
    lda BiosJoyTrigger
    and #$A0
    beq MoveOnMap_at0
    ldy #$08
    and #$80
    bne MoveOnMap_at2
    ldy #$0A
MoveOnMap_at2:
    rep #$20
    .a16
    lda MapNeighbours,y
    sta <zTemp00
    sep #$20
    .a8
    ldx <zSaveSlot
    lda f:MenuSlotProgress,x
    tay
    lda (<zTemp00),y
    tax
    lda StageVramBuffer,x
    beq MoveOnMap_at5
    jmp MoveOnMap_at3
MoveOnMap_at5:
    rts


; @original PlaceMapBackground 6F:B01A
; WHAT IT DOES: Puts object 0 on the map screen: picture set 5, frame 1.
; HOW: ClearObject, a store and an INC.
; WAITS: no.
; Entry: nothing. Exit: A 5, X 0, N and Z from the frame, C kept.
; HOW (port): as the original.
PlaceMapBackground:
.a8
.i8
    ldx #$00
    CALL VecClearObject
    lda #$05
    sta OBJ_SPRITE_SET,x
    inc OBJ_FRAME,x
    rts


; @original PlaceMapMarks 6F:B068
; WHAT IT DOES: Puts the map's 14 marks (objects $20 to $2D) and their shadows (objects $10 to $1D) at their places;
; a mark whose position is open gets frame $0D.
; HOW: A loop over X; ClearObject; stores with X and X less $10; the flag at $3CE0+X.
; WAITS: no.
; Entry: nothing. Exit: A the last flag or $0D, X $2E, Z and C set, N clear.
; HOW (port): as the original; the marks' word fields (X and Y of objects X and X less $10) are reached by the slot doubled in Y (SLOT_Y2; Y kept by PHY and PLY, the exit flags as the last compare leaves them); MapMarkX and MapMarkY are the tables MapCursorX and MapCursorY read from slot $20 on, MapFlags is StageVramBuffer.
PlaceMapMarks:
.a8
.i8
    phy
    ldx #$20
PlaceMapMarks_at1:
    CALL VecClearObject
    lda #$05
    sta OBJ_SPRITE_SET,x
    sta OBJ_SPRITE_SET-16,x
    lda MapCursorX-32,x
    SLOT_Y2
    sta OBJ_X,y
    sta OBJ_X-32,y
    lda MapCursorY-32,x
    sta OBJ_Y,y
    sta OBJ_Y-32,y
    lda StageVramBuffer-32,x
    beq PlaceMapMarks_at0
    lda #$0D
    sta OBJ_FRAME,x
PlaceMapMarks_at0:
    inx
    cpx #$2E
    bne PlaceMapMarks_at1
    ply
    cpx #$2E
    rts


; @original LightMapMarks 6F:B097
; WHAT IT DOES: Lights the marks beside the slot's position.
; HOW: The position's link from $B13B (position 1 the mark 3 too): INC of start_arg, frame $0D and attribute $10 on a
; closed one.
; WAITS: no.
; Entry: nothing. Exit: X the link, Y the position, A and the flags as the last test or store left them.
; HOW (port): as the original (the progress byte through X).
LightMapMarks:
.a8
.i8
    ldx <zSaveSlot
    lda f:MenuSlotProgress,x
    tay
    cpy #$01
    bne LightMapMarks_at0
    ldx #$03
    inc OBJ_START_ARG+16,x
    lda StageVramBuffer,x
    bne LightMapMarks_at0
    lda #$0D
    sta OBJ_FRAME+32,x
    lda #$10
    sta OBJ_SPRITE_ATTR+32,x
LightMapMarks_at0:
    ldx MapLinks,y
    inc OBJ_START_ARG+16,x
    lda StageVramBuffer,x
    bne LightMapMarks_at1
    lda #$0D
    sta OBJ_FRAME+32,x
    lda #$10
    sta OBJ_SPRITE_ATTR+32,x
LightMapMarks_at1:
    rts


; @original PlaceMapPath 6F:B0CA
; WHAT IT DOES: Puts object $30, the path from the slot's position, on the map, when the position has one.
; HOW: ClearObject; $B0EF by position to start_arg; the place from $B0FC and $B109; picture set 5.
; WAITS: no.
; Entry: nothing. Exit: X $30, Y the position; none: A 0, Z set; else A 5, N and Z clear. C kept.
; HOW (port): as the original; object $30's word fields are OBJ_X and OBJ_Y plus $60 (the slot doubled).
PlaceMapPath:
.a8
.i8
    ldx #$30
    CALL VecClearObject
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotProgress
    tay
    lda MapPaths,y
    beq PlaceMapPath_at0
    sta OBJ_START_ARG,x
    lda MapPathX,y
    sta OBJ_X+$60
    lda MapPathY,y
    sta OBJ_Y+$60
    lda #$05
    sta OBJ_SPRITE_SET,x
PlaceMapPath_at0:
    rts


; @original PutOutMapMarks 6F:B116
; WHAT IT DOES: Puts out the marks beside the slot's position.
; HOW: STZ of start_arg, and of the frame on a closed one.
; WAITS: no.
; Entry: nothing. Exit: as LightMapMarks.
; HOW (port): as LightMapMarks.
PutOutMapMarks:
.a8
.i8
    ldx <zSaveSlot
    lda f:MenuSlotProgress,x
    tay
    cpy #$01
    bne PutOutMapMarks_at0
    ldx #$03
    stz OBJ_START_ARG+16,x
    lda StageVramBuffer,x
    bne PutOutMapMarks_at0
    stz OBJ_FRAME+32,x
PutOutMapMarks_at0:
    ldx MapLinks,y
    stz OBJ_START_ARG+16,x
    lda StageVramBuffer,x
    bne PutOutMapMarks_at1
    stz OBJ_FRAME+32,x
PutOutMapMarks_at1:
    rts


; @original MoveMapCursor 6F:B148
; WHAT IT DOES: Animates object 0, the map's cursor, and puts it at the slot's position with a vertical wave.
; HOW: StepObjectFrames with the list at $B177; ScaleBySine of 5 by the frame counter times four; the Y of the
; position plus the product's middle byte, and the X.
; WAITS: no.
; Entry: nothing. Exit: A the X place, N and Z from it, Y the position, X 0; C and V from the Y add.
; HOW (port): as the original; X is 0 (object 0), so its word fields are OBJ_X and OBJ_Y; the list is this file's (MapCursorList), stepped by StepObjectFrames; the progress byte by LDA_LONG_Y.
MoveMapCursor:
.a8
.i8
    ldx #$00
    rep #$20
    .a16
    lda #.loword(MapCursorList)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$05
    sta <zTemp00
    stz <zTemp01
    lda <zFrameTick
    asl a
    asl a
    CALL VecScaleBySine
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotProgress
    tay
    lda MapCursorY,y
    clc
    adc <SpriteFlipMask
    sta OBJ_Y
    lda MapCursorX,y
    sta OBJ_X
    rts


; @original BlinkMapMarks 6F:B18C
; WHAT IT DOES: Blinks the lit marks (objects $10 to $1D): an object with a start argument shows its frame on every
; other 16 frames.
; HOW: STZ of the frame; start_arg and bit 4 of zFrameTick; the frame from $B198+X.
; WAITS: no.
; Entry: nothing. Exit: X $1E, Z and C set, N clear, A the last value read.
; HOW (port): as the original; MapBlinkFrames is read from slot $10 on.
BlinkMapMarks:
.a8
.i8
    ldx #$10
BlinkMapMarks_tB18E:
    stz OBJ_FRAME,x
    lda OBJ_START_ARG,x
    beq BlinkMapMarks_tB1A2
    lda <zFrameTick
    and #$10
    beq BlinkMapMarks_tB1A2
    lda MapBlinkFrames-16,x
    sta OBJ_FRAME,x
BlinkMapMarks_tB1A2:
    inx
    cpx #$1E
    bne BlinkMapMarks_tB18E
    rts


; @original AnimateMapPath 6F:B1B6
; WHAT IT DOES: Steps the path object's animation, when it has one.
; HOW: start_arg doubled indexes the list pointers at $B1CA; a tail jump to StepObjectFrames; none returns.
; WAITS: no.
; Entry: nothing. Exit: none: A 0, Z set, X $30; else as StepObjectFrames.
; HOW (port): as the original; the branch to AnimateMenuMarks+15 (an RTS) is to the RTS here; the list pointer is into MapPathListData (this file's bank), stepped by StepObjectFrames; the pointer table is read from entry 1 (MapPathLists at $B1CC, the original's base $B1CA).
AnimateMapPath:
.a8
.i8
    ldx #$30
    lda OBJ_START_ARG,x
    beq AnimateMapPath_rts
    asl a
    tay
    rep #$20
    .a16
    lda MapPathLists-2,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames
AnimateMapPath_rts:
    rts


; @original DrawMapStrings 6F:B1F9
; WHAT IT DOES: Draws the strings of the map's position: its name, then the character's text for it.
; HOW: The position doubled indexes MAP_NAMES; DrawGlyphText; then MAP_TEXTS_B or MAP_TEXTS_A by MenuSlotCharacter.
; WAITS: no.
; Entry: nothing. Exit: as DrawGlyphText.
; HOW (port): as the original; the strings are in this file's bank (MapNames, MapTextsA and MapTextsB point into MapNameData, MapTextAData, MapTextBData), drawn by DrawGlyphText.
DrawMapStrings:
.a8
.i8
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotProgress
    asl a
    tax
    rep #$20
    .a16
    lda MapNames,x
    sta <zTemp00
    sep #$20
    .a8
    CALL DrawGlyphText
    ldy <zSaveSlot
    LDA_LONG_Y MenuSlotCharacter
    beq DrawMapStrings_tB227
    LDA_LONG_Y MenuSlotProgress
    asl a
    tax
    rep #$20
    .a16
    lda MapTextsB,x
    sta <zTemp00
    sep #$20
    .a8
    JUMP DrawGlyphText
DrawMapStrings_tB227:
    LDA_LONG_Y MenuSlotProgress
    asl a
    tax
    rep #$20
    .a16
    lda MapTextsA,x
    sta <zTemp00
    sep #$20
    .a8
    JUMP DrawGlyphText


; @original FileMenuFrame 6B:91E2
; @stop 9230
; WHAT IT DOES: A frame of the file menu (mode 4): the menu's second overlay bank mapped; away from pages 0 and 12,
; when object $26 shows, objects $26 and $27 given attribute $88 and the tick's frame, and likewise $3A to $3D when
; $3A shows; then the handler of page zGameSubMode.
; HOW: Bank 7 plus zRamBaseBank at MPR5; ObjectFrameFromTick; zGameSubMode in A and a JSR to MenuStepDispatch, the 17
; pages' words after it.
; WAITS: yes, where a page waits.
; Entry: from the overlay's $800C. Exit: as the page leaves them.
; HOW (port): as the original; the bank mapping (TAM #$20, the bank in A) is the hardware half MapMenuOverlayBank; the 17 pages' routines follow the JSR.
FileMenuFrame:
.a8
.i8
    lda #$07
    clc
    adc <zRamBaseBank
    CALL MapMenuOverlayBank
    lda <zGameSubMode
    beq FileMenuFrame_at0
    cmp #$0C
    beq FileMenuFrame_at0
    lda OBJ_FRAME+38
    beq FileMenuFrame_at0
    lda #$88
    sta OBJ_SPRITE_ATTR+38
    sta OBJ_SPRITE_ATTR+39
    ldx #$26
    CALL ObjectFrameFromTick
    inx
    CALL ObjectFrameFromTick
    lda OBJ_FRAME+58
    beq FileMenuFrame_at0
    lda #$88
    sta OBJ_SPRITE_ATTR+58
    sta OBJ_SPRITE_ATTR+59
    sta OBJ_SPRITE_ATTR+60
    sta OBJ_SPRITE_ATTR+61
    ldx #$3A
    CALL ObjectFrameFromTick
    inx
    CALL ObjectFrameFromTick
    inx
    CALL ObjectFrameFromTick
    inx
    CALL ObjectFrameFromTick
FileMenuFrame_at0:
    lda <zGameSubMode
    jsr MenuStepDispatch
    .addr FileMenuReadSavePage, FileMenuOpenPage, FileMenuSlidePage, FileMenuPickEmpty
    .addr FileMenuPickUsed, FileMenuErasePage, FileMenuCopyPage, FileMenuCharacterPage
    .addr FileMenuBackToStartPage, FileMenuListPage, FileMenuBackPage, FileMenuNamePage
    .addr FileMenuMapPage, FileMenuNoticePage, MusicSelectStep, FileMenuShopPage
    .addr FileMenuLeaveStep

; the glyph strings and their pointer tables, headers in SNES form (tools/snes/native/scenes.py; were the @disc tables MapNameData, MapNames, MapTextAData, MapTextBData, MapTextsA, MapTextsB, MarkTextData, MarkTexts, MenuMessageData, MenuMessages)
.include "build/snes/native/scenes/scenes_glyph_fm.inc"
