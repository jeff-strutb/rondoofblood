; The file select screen's routines (pad repeat, cursor objects, page and step, glyph helpers, save slot bits and flags):
; asm/rondo/menu/file_select.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head.
; The video chip's writes (tile and map rows, glyph drawing, digit tiles) are hardware: routines that are only that are not converted,
; those that mix a decision with it call a hardware half (snes/game/hw/file_select.txt). The save buffer and the menu's bytes are
; in BW-RAM bank $42 (24-bit, `f:`; long addressing has no Y index, so X carries the index there).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
GlyphPlacesRam = $400000 + $5100 + $E0   ; menu_defs.inc nGlyphPlaces (MenuStage + $E0 of BW-RAM bank $40): the glyph objects' tile places of the loaded screen, written by scenes.s at a set load
.include "batch1.inc"

.export IncrementTempWord, WriteGlyphRowsTwice, PadRepeatReset, MenuBackOnButtonII, MenuBackToPageEight, PadRepeatUpdate
.export ShiftObjectsByScrollChange, SetCursorValue, CursorMoveByPad, PlaceCursorObjects, PlaceCursorObject
.export GlideCursorObjects, GlideCursorObject, JitterCursorObjects, JitterCursorObject, SetCursorTargets, SetCursorTarget
.export HalveObjectVelocity, ObjectFrameFromTick, MenuPageAdvance, SetMenuPage, MenuStepAdvance, SetMenuStep
.export ClearVramBlock, GlyphPassByStep, ShiftGlyphBufferRight, GlideObjectUp, WaitThenStartGlide, GlideObjectDown
.export PlaceObjectList, SlotToWorkArea, EventFlagsClear, EventBitClear, EventBitSet, EventBitTest, EventBitMask
.export SlotCompletionPercent, CountSetBits, SlotLastClearedFlag, SlotClearedFlags
.export StartScriptSlotKind6B, StartScriptSlotKind7B, ClearScriptSlotB

.segment "CODE"
.a8
.i8

; @disc load scene
; @disc bytes CursorFirstItems 6B:9CBE 6
; @disc bytes CursorLastItems 6B:9CC4 6
; @disc bytes CursorFrames 6B:9D55 4
; @disc bytes SlotOffsets 6B:9252 3
; @disc code GlyphPasses 6F:A0F2 4
; @disc ptrs ObjectLists 6F:A55A 8
; @disc bytes ObjectListData 6F:A56A 303
; @disc bytes CursorPlaces 6F:AD1F 176
; @disc bytes ClearedTableOffsets 6F:AFD6 13
; @disc bytes ClearedTableMasks 6F:AFE3 13


; @original IncrementTempWord 6B:8228
; WHAT IT DOES: Adds one to the 16-bit pointer in zTemp00 and zTemp01, the place the text
; printer reads its next byte from.
; HOW: One 16-bit INC of the word. N and Z are the word's, not the byte last incremented: its callers (DrawGlyphText, DrawGlyphPair) load
; A next. C and the registers kept. Also 16-bit: zTemp00 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: N and Z from the byte last incremented, C and the registers kept.
IncrementTempWord:
.a8
.i8
    rep #$20
.a16
    inc <zTemp00                ; the word zTemp00-01
    sep #$20
.a8
    rts


; @original WriteGlyphRowsTwice 6B:85CA
; WHAT IT DOES: Writes the same eight glyph rows twice, so a glyph fills two tiles' worth.
; HOW: X kept across the first call; the original runs on into WriteGlyphRows (hardware, not converted): a JUMP.
; Entry, exit: as WriteGlyphRows.
WriteGlyphRowsTwice:
.a8
.i8
    phx
    CALL WriteGlyphRows
    plx
    JUMP WriteGlyphRows


; @original PadRepeatReset 6B:92E7
; WHAT IT DOES: Starts the menu's key repeat afresh: no button is down, and each of the eight
; buttons waits the full first delay.
; HOW: The menu's bytes are in BW-RAM bank $42 (24-bit); MenuPadRepeatBits is zeroed through A.
; Entry: nothing. Exit: A $18, X $FF, N set, Z clear; Y and C kept.
PadRepeatReset:
.a8
.i8
    lda #$00
    sta f:MenuPadRepeatBits
    ldx #$07
    lda #$18
@at0:
    sta f:PadRepeat,x
    dex
    bpl @at0
PadRepeatReset_at1:
    rts


; @original MenuBackOnButtonII 6B:931B
; WHAT IT DOES: Takes the menu back to its page 8 when button II has just been pressed.
; HOW: As the original; the branch to the RTS of PadRepeatReset is to its label.
; Entry: nothing. Exit: not pressed: A 0, Z set, N clear, C kept. Pressed: as
; MenuBackToPageEight with N and Z clear.
MenuBackOnButtonII:
.a8
.i8
    lda BiosJoyTrigger
    and #$02
    beq PadRepeatReset_at1


; @original MenuBackToPageEight 6B:9322
; WHAT IT DOES: Puts the menu on its page 8, at its first step.
; HOW: As the original.
; Entry: nothing. Exit: A 0, N and Z clear (the 8 loaded), C kept.
MenuBackToPageEight:
.a8
.i8
    lda #$08
    jmp SetMenuPage


; @original PadRepeatUpdate 6B:9825
; WHAT IT DOES: Gives the menu a pad with key repeat: for each of the eight pad bits, a bit in
; $7DFA that is set on the frame the button goes down and then every 12 frames after 24 held.
; HOW: As the original; DEC and ROR on the menu's bytes (BW-RAM bank $42) go through A.
; Entry: nothing. Exit: A the last value the counter loop loaded (24, 12, 0, or the held byte if
; no counter was loaded), X 8, Z and C set, N clear. Clobbers zTemp00 and zTemp01.
PadRepeatUpdate:
.a8
.i8
    lda BiosJoyTrigger
    sta <zTemp00
    lda BiosPadState
    sta <zTemp01
    ldx #$00
@at4:
    lsr <zTemp00
    bcc @at0
    lda #$18
    lsr <zTemp01
    sec
    bra @at1
@at0:
    lsr <zTemp01
    bcc @at2
    lda f:PadRepeat,x
    dec a
    sta f:PadRepeat,x
    clc
    bne @at3
    lda #$0C
    sec
    bra @at1
@at2:
    lda #$00
    clc
@at1:
    sta f:PadRepeat,x
@at3:
    lda f:MenuPadRepeatBits
    ror a
    sta f:MenuPadRepeatBits
    inx
    cpx #$08
    bne @at4
    rts


; @original ShiftObjectsByScrollChange 6B:9BF6
; WHAT IT DOES: Moves the menu's objects 16 to 63 sideways by what the menu's scroll has moved
; since the last time, so they stay where they are on the screen.
; HOW: The 16-bit sums are single 16-bit operations: the speed word (ScrollSpeedY over ScrollSpeedX, put together with xba) less the scroll
; word, then plus each object's X word (the slot doubled in Y, kept); A the high byte of the sum by xba, V and the rest as the add leaves them. Also 16-bit: ScrollX, OBJ_X handled as words (rep/sep around the run). Flags: where A, N or Z are read after the run they are made the original's by xba.
; Entry: nothing. Exit: A the last high byte sum, V from that sum, X $40, Z and C set, N clear.
ShiftObjectsByScrollChange:
.a8
.i8
    lda ScrollSpeedY
    xba
    lda ScrollSpeedX
    rep #$20
.a16
    sec
    sbc ScrollX                 ; the speed word (ScrollSpeedY over ScrollSpeedX) less the scroll word
    sep #$20
.a8
    sta ScrollSpeedX
    xba
    sta ScrollSpeedY
    phy
    ldx #$10
@at0:
    SLOT_Y2
    lda ScrollSpeedY
    xba
    lda ScrollSpeedX
    rep #$20
.a16
    clc
    adc OBJ_X,y
    sta OBJ_X,y
    sep #$20
.a8
    xba                         ; A the high byte of the sum
    inx
    cpx #$40
    bne @at0
    ply
    rts


; @original SetCursorValue 6B:9C6A
; WHAT IT DOES: Puts both cursors on the cursor value A and sends them to its place.
; HOW: As the original.
; Entry: A the cursor value. Exit: as SetCursorTargets.
SetCursorValue:
.a8
.i8
    sta OBJ_WORK_D
    sta OBJ_WORK_D+1
    jmp SetCursorTargets


; @original CursorMoveByPad 6B:9C73
; WHAT IT DOES: Moves the menu cursor up or down by the pad's new presses, wrapping within the
; menu's first and last item, and over the items that cannot be picked: item $14 when the file
; has no data (bit 0 of its first byte clear), item $15 when $7DDB is not zero.
; HOW: As the original; the save buffer byte is read through X (long addressing), Y kept on the stack as the original does.
; Entry: Y the menu (the table index). Exit: as the last test left them: A 0 (no press, or the
; last test was $7DDB), or the value tested last; X 1 (kept when no press moved the cursor), Y
; the table index SetCursorValue left (kept when none).
CursorMoveByPad:
.a8
.i8
    lda BiosJoyTrigger
    and #$50
    beq @at0
    and #$40
    bne @at1
    lda OBJ_WORK_D
    dec a
    cmp CursorFirstItems,y
    bne @at2
    lda CursorLastItems,y
    dec a
    bra @at2
@at1:
    lda OBJ_WORK_D
    inc a
    cmp CursorLastItems,y
    bne @at2
    lda CursorFirstItems,y
    inc a
@at2:
    jsr SetCursorValue
    lda OBJ_WORK_D
    cmp #$14
    bne @at3
    phy
    ldy <zSaveSlot
    ldx SlotOffsets,y
    lda f:SaveBuffer,x
    ply
    lsr a
    bcc CursorMoveByPad
@at3:
    lda OBJ_WORK_D
    cmp #$15
    bne @at0
    lda f:MenuBlocked
    bne CursorMoveByPad
@at0:
    rts


; @original PlaceCursorObjects 6B:9CCA
; WHAT IT DOES: PlaceCursorObject for both cursor objects, 0 then 1, with the same value.
; HOW: As the original; it runs on into PlaceCursorObject.
; Entry: A the cursor value. Exit: as PlaceCursorObject for object 1, X 1.
PlaceCursorObjects:
.a8
.i8
    ldx #$00
    pha
    jsr PlaceCursorObject
    pla
    inx


; @original PlaceCursorObject 6B:9CD0
; WHAT IT DOES: Makes a cursor object afresh at the place its cursor value names.
; HOW: The place's two bytes go to the object's X and Y words (low bytes) by the slot doubled; the cleared object is the kernel's ClearObject.
; Entry: A the cursor value, X the object (0 or 1). Exit: A the Y place, N and Z from it, C
; bit 6 of the cursor value, Y the table index. X kept.
PlaceCursorObject:
.a8
.i8
    pha
    CALL VecClearObject
    lda #$04
    sta OBJ_SPRITE_SET,x
    txa
    lsr a
    pla
    sta OBJ_WORK_D,x
    rol a
    asl a
    tay
    lda CursorPlaces+1,y
    pha
    lda CursorPlaces,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_X,y
    pla
    sta OBJ_Y,y
    rts


; @original GlideCursorObjects 6B:9CEF
; WHAT IT DOES: GlideCursorObject for the two name cursor objects, 2 and then 3.
; HOW: As the original; it runs on into GlideCursorObject.
; Entry: nothing. Exit: as GlideCursorObject for object 3, X 3.
GlideCursorObjects:
.a8
.i8
    ldx #$02
    jsr GlideCursorObject
    inx


; @original GlideCursorObject 6B:9CF4
; WHAT IT DOES: Moves a cursor object a quarter of the way to its target each frame, and
; stops it there; shows its picture frame while it is moving, or the frame that turns with the
; tick once it has arrived.
; HOW: The speeds are words (the slot doubled in Y): the high byte is the shifted difference, the low byte its carry in bit 7; the kernel's ApplyVelocity moves; Y is made again from X after each call.
; Entry: X the object. Exit: A, N, Z and C as the frame turn or its compare leaves them (V from
; the move when it moved); Y the table index when it moved; X kept.
GlideCursorObject:
.a8
.i8
    lda OBJ_WORK_E,x
    beq @at0
    SLOT_Y2
    lda OBJ_WORK_F,x
    sec
    sbc OBJ_X,y
    ror a
    eor #$80
    sta OBJ_VX+1,y
    lda #$00
    ror a
    sta OBJ_VX,y
    lda OBJ_WORK_G,x
    sec
    sbc OBJ_Y,y
    ror a
    eor #$80
    sta OBJ_VY+1,y
    lda #$00
    ror a
    sta OBJ_VY,y
    jsr HalveObjectVelocity
    CALL VecApplyVelocity
    SLOT_Y2
    lda OBJ_Y,y
    cmp #$B0
    lda #$00
    rol a
    cpx #$03
    rol a
    tay
    lda CursorFrames,y
    sta OBJ_FRAME,x
    SLOT_Y2
    lda OBJ_X,y
    cmp OBJ_WORK_F,x
    bne @at0
    lda OBJ_Y,y
    cmp OBJ_WORK_G,x
    bne @at0
    stz OBJ_WORK_E,x
@at0:
    lda OBJ_FRAME,x
    dec a
    cmp #$08
    bcs @at1
    jsr ObjectFrameFromTick
@at1:
    rts


; @original JitterCursorObjects 6B:9D59
; WHAT IT DOES: JitterCursorObject for both cursor objects, 0 then 1.
; HOW: As the original; it runs on into JitterCursorObject.
; Entry: nothing. Exit: as JitterCursorObject for object 1, X 1.
JitterCursorObjects:
.a8
.i8
    ldx #$00
    jsr JitterCursorObject
    inx


; @original JitterCursorObject 6B:9D5D
; WHAT IT DOES: GlideCursorObject's way of moving, aimed at a point a few pixels off the
; target, chosen at random on each axis each frame, so the cursor looks to shake as it
; settles; its picture frame always turns with the tick.
; HOW: As GlideCursorObject, aimed at a random point a few pixels off the target; the random byte is the kernel's NextRandom.
; Entry: X the object. Exit: as ObjectFrameFromTick; V from the move when it moved; X kept.
JitterCursorObject:
.a8
.i8
    lda OBJ_WORK_E,x
    beq @at0
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    clc
    adc OBJ_WORK_F,x
    SLOT_Y2
    sec
    sbc OBJ_X,y
    ror a
    eor #$80
    sta OBJ_VX+1,y
    lda #$00
    ror a
    sta OBJ_VX,y
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    clc
    adc OBJ_WORK_G,x
    SLOT_Y2
    sec
    sbc OBJ_Y,y
    ror a
    eor #$80
    sta OBJ_VY+1,y
    lda #$00
    ror a
    sta OBJ_VY,y
    jsr HalveObjectVelocity
    CALL VecApplyVelocity
    SLOT_Y2
    lda OBJ_X,y
    cmp OBJ_WORK_F,x
    bne @at0
    lda OBJ_Y,y
    cmp OBJ_WORK_G,x
    bne @at0
    stz OBJ_WORK_E,x
@at0:
    jmp ObjectFrameFromTick


; @original SetCursorTargets 6B:9DB6
; WHAT IT DOES: SetCursorTarget for both cursor objects, 0 then 1.
; HOW: As the original; it runs on into SetCursorTarget.
; Entry: nothing. Exit: as SetCursorTarget for object 1, X 1.
SetCursorTargets:
.a8
.i8
    ldx #$00
    jsr SetCursorTarget
    inx


; @original SetCursorTarget 6B:9DBA
; WHAT IT DOES: Sends a cursor object to the place its cursor value names: the target is
; read from a table of places, one pair for each value and each of the two cursors.
; HOW: As the original.
; Entry: X the cursor object (0 or 1). Exit: A 1, N and Z clear, C bit 6 of the cursor value, Y
; the table index. X kept.
SetCursorTarget:
.a8
.i8
    txa
    lsr a
    lda OBJ_WORK_D,x
    rol a
    asl a
    tay
    lda CursorPlaces,y
    sta OBJ_WORK_F,x
    lda CursorPlaces+1,y
    sta OBJ_WORK_G,x
    lda #$01
    sta OBJ_WORK_E,x
    rts


; @original HalveObjectVelocity 6B:9DD4
; WHAT IT DOES: Halves an object's speed along both axes, keeping the sign.
; HOW: Both speeds are words: the arithmetic shift right of the original's ASL / ROR pairs is a 16-bit CMP #$8000 / ROR; Y kept. Also 16-bit: OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: A the Y speed's high byte shifted left once, N and Z from the Y
; speed's new low byte, C the bit it lost. X and Y kept.
HalveObjectVelocity:
.a8
.i8
    phy
    SLOT_Y2
    rep #$20
.a16
    lda OBJ_VX,y
    cmp #$8000
    ror a
    sta OBJ_VX,y
    lda OBJ_VY,y
    cmp #$8000
    ror a
    sta OBJ_VY,y
    sep #$20
.a8
    ply
    rts


; @original ObjectFrameFromTick 6B:9DE9
; WHAT IT DOES: Gives an object the picture frame (1 to 8) that the frame counter says: a
; frame lasts four ticks, and the eight frames go round.
; HOW: As the original.
; Entry: X the object. Exit: A the frame, N and Z clear, C bit 1 of the tick. X and Y kept.
ObjectFrameFromTick:
.a8
.i8
    lda <zFrameTick
    lsr a
    lsr a
    and #$07
    inc a
    sta OBJ_FRAME,x
    rts


; @original MenuPageAdvance 6B:9E02
; WHAT IT DOES: Moves the menu on to the first step of the next page.
; HOW: As the original; it runs on into SetMenuPage.
; Entry: nothing. Exit: A 0, N and Z from the new page, C kept.
MenuPageAdvance:
.a8
.i8
    lda <zGameSubMode
    inc a


; @original SetMenuPage 6B:9E05
; WHAT IT DOES: Puts the menu on page A, at its first step.
; HOW: As the original.
; Entry: A the page. Exit: A 0, the flags kept.
SetMenuPage:
.a8
.i8
    sta <zGameSubMode
    CLA_KEEP
    bra SetMenuStep


; @original MenuStepAdvance 6B:9E0A
; WHAT IT DOES: Moves the menu on to the next step of its page.
; HOW: As the original; it runs on into SetMenuStep.
; Entry: nothing. Exit: A the new step, N and Z from it, C kept.
MenuStepAdvance:
.a8
.i8
    lda <zField80
    inc a


; @original SetMenuStep 6B:9E0D
; WHAT IT DOES: Puts the menu in step A of its page.
; HOW: As the original.
; Entry: A the step. Exit: A and the flags kept.
SetMenuStep:
.a8
.i8
    sta <zField80
    rts


; @original ClearVramBlock 6F:A01C
; WHAT IT DOES: Blanks 1024 words of VRAM at the place the object's kind names, and moves the
; object on to its next state.
; HOW: The place of the block is read from GlyphPlaces and handed to the hardware half ClearVramBlockWipe in zTemp08/09; the object's state is moved on as the original. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: A 4, X kept, N and Z from the new state, C bit 7 of the kind, Y the
; kind doubled. Clobbers zTemp00.
ClearVramBlock:
.a8
.i8
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
.a16
    phx
    tyx
    lda f:GlyphPlacesRam,x      ; the object's place of the loaded screen (the build's, per screen)
    plx
    sta <zTemp08
    sep #$20
.a8
    xba
    CALL ClearVramBlockWipe
    inc OBJ_STATE,x
    rts


; @original GlyphPassByStep 6F:A0DC
; WHAT IT DOES: Chooses how the object's glyph is drawn this step: the object's step (OBJ->f35c0)
; low two bits pick OverlayGlyphPass (steps 0 and 3) or OverlayGlyphPassBoth (steps 1 and 2).
; HOW: The handler word of GlyphPasses (native addresses; the passes are hardware routines, not converted) goes to zTemp00/01 and is jumped through. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: as the handler chosen.
GlyphPassByStep:
.a8
.i8
    lda OBJ_WORK_G,x
    and #$03
    asl a
    tay
    rep #$20
.a16
    lda GlyphPasses,y
    sta <zTemp00
    sep #$20
.a8
    xba
    stz <zTemp08
    jmp (zTemp00)


; @original ShiftGlyphBufferRight 6F:A17B
; WHAT IT DOES: Shifts the glyph buffer's twelve words right by one bit, to move a glyph a pixel
; along, and sets the column offset zTemp08 to $10.
; HOW: As the original (X kept on the stack); each word is read, turned (xba), shifted by one 16-bit LSR, turned back and stored (the
; words are big-endian in the buffer); the C of the shifts is overwritten by the loop's compare. Also 16-bit: StageMaskBuffer handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X kept on the stack across it (a typed caller passes its own). Exit: A $10, N and Z
; clear, C set; X kept.
ShiftGlyphBufferRight:
.a8
.i8
    phx
    ldx #$00
    rep #$20
.a16
@at0:
    lda StageMaskBuffer+4,x     ; a word with its high byte first in memory
    xba
    lsr a
    xba
    sta StageMaskBuffer+4,x
    inx
    inx
    cpx #$18
    bne @at0
    sep #$20
.a8
    plx
    lda #$10
    sta <zTemp08
    rts


; @original GlideObjectUp 6F:A1E3
; WHAT IT DOES: One frame of a short slide: on every other frame the object moves up one pixel
; (its Y goes down by one), the step counter counts down, and at zero the object goes on to its
; next state.
; HOW: The object's Y low byte is counted down alone, as the original (X doubled for the word, pushed).
; Entry: X the object. Exit: A the counter shifted right, X kept, C the counter's bit 0, N and Z
; from the counter after the decrement (from the new state when it reached zero).
GlideObjectUp:
.a8
.i8
    lda OBJ_WORK_G,x
    lsr a
    bcs @at0
    phx
    txa
    asl a
    tax
    dec OBJ_Y,x
    plx
@at0:
    dec OBJ_WORK_G,x
    bne @at1
    inc OBJ_STATE,x
@at1:
    rts


; @original WaitThenStartGlide 6F:A1F5
; WHAT IT DOES: Waits out the object's two-byte count, then starts the object's glide (file_select.c).
; HOW: As the original.
; Entry: X the object.
WaitThenStartGlide:
.a8
.i8
    dec OBJ_WORK_E,x
    bne WaitThenStartGlide_done
    dec OBJ_WORK_F,x
    bpl WaitThenStartGlide_done
    cpx #$2E
    bne @set
    phx
    lda #$06
    ldx #$07
    CALL VecStartScriptSlotKind2
    plx
@set:
    lda #$10
    sta OBJ_WORK_G,x
    inc OBJ_STATE,x
WaitThenStartGlide_done:
    rts


; @original GlideObjectDown 6F:A215
; WHAT IT DOES: One frame of a short slide down: on every other frame the object moves down one
; pixel, the step counter counts down, and at zero the object is cleared away.
; HOW: As GlideObjectUp, downwards; the end clears the object (a JUMP to the kernel's ClearObject).
; Entry: X the object. Exit: A the counter shifted right, X kept, C the counter's bit 0, N and Z
; from the counter after the decrement, Y kept.
GlideObjectDown:
.a8
.i8
    lda OBJ_WORK_G,x
    lsr a
    bcs @at0
    phx
    txa
    asl a
    tax
    inc OBJ_Y,x
    plx
@at0:
    dec OBJ_WORK_G,x
    bne WaitThenStartGlide_done
    JUMP VecClearObject


; @original PlaceObjectList 6F:A50A
; WHAT IT DOES: Puts a list of scene objects on the screen: each is cleared and given a place and
; a picture frame, all the same X high byte, in consecutive slots from the one the list names.
; HOW: The list (a pointer of ObjectLists, native, to the lists of ObjectListData) is read through zTemp00/01 as the original; each object's X word and Y low byte are stored by the slot doubled (pushed), the original's branch to the label another overlay gives the INX is to the INX. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ObjectLists, zTemp00, OBJ_X handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the list. Exit: A 0, Z set, N clear; X the slot after the last placed; Y 2 (1 for an
; empty list); C and V from the last pointer add.
PlaceObjectList:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ObjectLists,y
    sta <zTemp00
    sep #$20
.a8
    lda (<zTemp00)
    tax
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp08
    rep #$20
.a16
    lda <zTemp00
    clc
    adc #$0002                  ; the pointer past the two header bytes
    sta <zTemp00
    sep #$20
.a8
@at0:
    CALL VecClearObject
    lda <zTemp08
    xba
    lda (<zTemp00)              ; B:A the object's X (the list's high byte over its low byte)
    beq @at1
    phx
    rep #$20
.a16
    pha
    sep #$20
.a8
    txa
    asl a
    tax
    rep #$20
.a16
    pla
    sta OBJ_X,x
    sep #$20
.a8
    ldy #$01
    lda (<zTemp00),y
    sta OBJ_Y,x
    plx
    iny
    lda (<zTemp00),y
    sta OBJ_FRAME,x
    lda #$04
    sta OBJ_SPRITE_SET,x
    rep #$20
.a16
    lda <zTemp00
    clc
    adc #$0003
    sta <zTemp00
    sep #$20
.a8
    inx
    bra @at0
@at1:
    rts


; @original SlotToWorkArea 6F:A699
; WHAT IT DOES: Copies the chosen save slot's bytes that the file menu shows into a work area
; ($3F40 up): the first byte, the two at $1D and $1E, and four groups of five bytes (at $01,
; $06, $0B and $10) as four runs of five.
; HOW: As the original; the save buffer is read through X (long addressing) with Y the counter. 16-bit: SaveContinues, Continues handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: A the last byte copied, X the slot offset plus 5, Y 5, Z and C set, N
; clear.
SlotToWorkArea:
.a8
.i8
    ldy <zSaveSlot
    ldx SlotOffsets,y
    lda f:SaveBuffer,x
    sta ProgressCharacter
    rep #$20
.a16
    lda f:SaveContinues,x
    sta Continues
    sep #$20
.a8
    ldy #$00
@at0:
    lda f:SaveBuffer+1,x
    sta StagesReached,y
    lda f:SaveBuffer+6,x
    sta StagesReached+5,y
    lda f:SaveBuffer+11,x
    sta StagesVisited,y
    lda f:SaveBuffer+16,x
    sta StagesVisited+5,y
    inx
    iny
    cpy #$05
    bne @at0
    rts


; @original EventFlagsClear 6F:A9D8
; WHAT IT DOES: Forgets every event: the 32 bytes of event flags go to zero.
; HOW: As the original.
; Entry: nothing. Exit: X $FF, N set, Z clear; A, Y and C kept.
EventFlagsClear:
.a8
.i8
    ldx #$1F
@at0:
    stz EventFlags,x
    dex
    bpl @at0
    rts


; @original EventBitClear 6F:A9E1
; WHAT IT DOES: Takes one event out of the flags the save remembers.
; HOW: As the original (SXY by the macro).
; Entry: A the event number. Exit: A the byte written, N and Z from it, C clear, Y the flag byte
; index; X kept.
EventBitClear:
.a8
.i8
    jsr EventBitMask
    eor #$FF
    SXY_KEEP
    and EventFlags,x
    sta EventFlags,x
    SXY_KEEP
    rts


; @original EventBitSet 6F:A9EE
; WHAT IT DOES: Puts one event into the flags the save remembers.
; HOW: As the original.
; Entry: A the event number. Exit: as EventBitClear.
EventBitSet:
.a8
.i8
    jsr EventBitMask
    SXY_KEEP
    ora EventFlags,x
    sta EventFlags,x
    SXY_KEEP
    rts


; @original EventBitTest 6F:A9F9
; WHAT IT DOES: Tells whether one event is in the flags the save remembers.
; HOW: As the original.
; Entry: A the event number. Exit: A the bit if the event is set, else 0, N and Z from it, C
; clear, Y the flag byte index; X kept.
EventBitTest:
.a8
.i8
    jsr EventBitMask
    SXY_KEEP
    and EventFlags,x
    SXY_KEEP
    rts


; @original EventBitMask 6F:AA01
; WHAT IT DOES: Turns an event number into the byte of the event flags that holds it and the bit
; in that byte.
; HOW: The shift count the original keeps in zBiosDl (a BIOS byte) is X (kept on the stack).
; Entry: A the event number. Exit: A the bit, N and Z from it, C clear, Y the byte; X kept;
; zBiosDl zero.
EventBitMask:
.a8
.i8
    pha
    lsr a
    lsr a
    lsr a
    tay
    pla
    and #$07
    phx
    tax
    inx
    lda #$01
@at0:
    asl a
    dex
    bne @at0
    plx
    ror a
    rts


; @original SlotCompletionPercent 6F:AA16
; WHAT IT DOES: Works out how complete a save slot is, as a decimal number for the file menu: two
; for each bit set in the slot's first byte, and four for each bit set in the OR of its five
; pairs of bytes at offsets $0B and $10.
; HOW: As the original (decimal mode around the sums); the save buffer through X. 16-bit: zTemp0B, zTemp08 handled as words (rep/sep around the run). Flags: where A, N or Z are read after the run they are made the original's by xba.
; Entry: Y the slot (0 to 2). Exit: A zTemp09, C from the last decimal add, N clear and Z set (the
; pair counter reached zero), V as the caller left it, D clear; X the slot's offset plus 5; Y the
; last count.
SlotCompletionPercent:
.a8
.i8
    sed
    ldx SlotOffsets,y
    lda f:SaveBuffer,x
    jsr CountSetBits
    sta <zTemp08
    clc
    adc <zTemp08
    sta <zTemp08
    stz <zTemp09
    lda #$05
    sta <zTemp0A
@at0:
    lda f:SaveBuffer+11,x
    ora f:SaveBuffer+16,x
    jsr CountSetBits
    sta <zTemp0B
    rep #$20
.a16
    lda <zTemp0B
    and #$00FF
    clc
    adc <zTemp08
    sta <zTemp08                ; the sum is the BCD word zTemp08-09
    lda <zTemp0B
    and #$00FF
    clc
    adc <zTemp08
    sta <zTemp08
    lda <zTemp0B
    and #$00FF
    clc
    adc <zTemp08
    sta <zTemp08
    lda <zTemp0B
    and #$00FF
    clc
    adc <zTemp08
    sta <zTemp08
    sep #$20
.a8
    xba                         ; A the sum's high byte (zTemp09); C the last add's
    inx
    dec <zTemp0A
    bne @at0
    cld
    rts


; @original CountSetBits 6F:AA6D
; WHAT IT DOES: Counts the bits set in a byte.
; HOW: As the original.
; Entry: A the byte, X kept on the stack across it (a typed caller passes its own X). Exit: A and
; Y the count, N and Z from X (the PLX that gives it back is the last to set them), C the byte's
; bit 7; X kept.
CountSetBits:
.a8
.i8
    ldy #$00
    phx
    ldx #$08
@at1:
    lsr a
    bcc @at0
    iny
@at0:
    dex
    bne @at1
    tya
    plx
    rts


; @original SlotLastClearedFlag 6F:AFA3
; WHAT IT DOES: Finds the highest of the 13 things SlotClearedFlags marks that the chosen slot
; has, or 0 if it has none.
; HOW: As the original.
; Entry: nothing. Exit: X the number found (0 to 12; 0 too when none), A the byte read last (zero when
; none), N and Z from the read (from the last decrement of X when none), C set, V from
; SlotClearedFlags; Y as it left it.
SlotLastClearedFlag:
.a8
.i8
    jsr SlotClearedFlags
    ldx #$0C
@at1:
    lda StageVramBuffer,x
    bne @at0
    dex
    bpl @at1
    ldx #$00
@at0:
    rts


; @original SlotClearedFlags 6F:AFB1
; WHAT IT DOES: For the chosen save slot, marks which of 13 things it has: a byte for each, in a
; list that ends in a zero byte, set when the slot has any of the bits a table names for it.
; HOW: As the original; the save buffer's two bytes are read through X (long addressing), the loop's X pushed.
; Entry: nothing. Exit: A the last AND, X 13, Y the last slot byte index, Z and C set, N clear, V
; from the last offset add (the slot's offset plus the table's).
SlotClearedFlags:
.a8
.i8
    ldx #$00
@at1:
    stz StageVramBuffer,x
    ldy <zSaveSlot
    lda SlotOffsets,y
    clc
    adc ClearedTableOffsets,x
    tay
    phx
    tyx
    lda f:SaveBuffer+1,x
    ora f:SaveBuffer+6,x
    plx
    and ClearedTableMasks,x
    beq @at0
    inc StageVramBuffer,x
@at0:
    inx
    cpx #$0D
    bne @at1
    stz StageVramBuffer,x
    rts


; @original StartScriptSlotKind6B 6F:BBDF
; WHAT IT DOES: Starts a script on a script slot as kind 6.
; HOW: As the original; it runs on into the store of StartScriptSlotKind7B.
; Entry: X the slot, Y the script. Exit: A the script, N and Z from it; X and Y kept.
StartScriptSlotKind6B:
.a8
.i8
    jsr ClearScriptSlotB
    lda #$06
    bra StartScriptSlotKind7B_store


; @original StartScriptSlotKind7B 6F:BBE5
; WHAT IT DOES: Starts a script on a script slot as kind 7.
; HOW: As the original (the branch of 6B goes to the store).
; Entry: X the slot, Y the script. Exit: A the script, N and Z from it; X and Y kept.
StartScriptSlotKind7B:
.a8
.i8
    jsr ClearScriptSlotB
    lda #$07
StartScriptSlotKind7B_store:
    sta ScriptSlotKind,x
    tya
    sta ScriptSlotScript,x
    rts


; @original ClearScriptSlotB 6F:BBF1
; WHAT IT DOES: Empties a script slot (the overlay's copy of ClearScriptSlot).
; HOW: As the original.
; Entry: X slot. Exit: all registers and flags kept.
ClearScriptSlotB:
.a8
.i8
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts

