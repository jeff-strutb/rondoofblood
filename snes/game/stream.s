; The object stream's step Stage 0 runs: asm/rondo/object/stream.s converted for the SA-1. Conventions:
; snes/game/player_input.s's head. Every routine of the original is here.

.p816
.include "state.inc"

.include "slot.inc"

; The object stream is in its own bank (the stage loader's image at its original $A000-$DFFF addresses; LevelStreamBank, snes/engine/bg_load_NOTES.txt):
; a read through the stream pointer in zTemp10-11 takes the data bank from it for that one read. A takes the byte, N and Z from it as the original's LDA,
; C and V kept; Y kept.
.macro LDA_STREAM_IZY
    phb
    lda LevelStreamBank
    pha
    plb
    lda (<zTemp10),y
    plb
    ora #$00
.endmacro

; The record's position, its first two bytes, as one word read through the stream pointer zTemp10-11 in the stream's bank, into
; zTemp12-13 (zTemp12 and zProduct0): the original's two byte reads. Y is 1 at the end, as the original leaves it; C and V kept.
.macro RDREC_POS
    ldy #$00
    phb
    lda LevelStreamBank
    pha
    plb
    rep #$20
    .a16
    lda (<zTemp10),y
    sta <zTemp12
    sep #$20
    .a8
    plb
    iny
.endmacro

.export StreamScrollStep
.export StreamFullWalk
.export StreamWalkLines
.export StreamEdgeRight
.export StreamEdgeLeft
.export StreamEdgeDown
.export StreamEdgeUp
.export StreamWalkForward
.export StreamDistance
.export StreamWalkBack
.export RunStreamRecord
.export StreamSpawnIfFree
.export StreamPlaceObject
.export StreamSpawnEnd
.export StreamStartScript
.export RecordIfMarked
.export StreamStartListKind2
.export StreamStartListKind3
.export StreamClearObject
.export StreamSpawnIfOther
.export StreamCallOverlay
.export JumpThroughRecord
.export StreamCallSetField92, StreamCallSelectRasterStage6, StreamCallHitboxOnSlot0, StreamCallSoundFE, StreamCallMariaSlot65Step

.segment "CODE"
.a8
.i8

; @original StreamScrollStep 69:5E2E
; WHAT IT DOES: Each frame, walks the stream at whichever screen edge the scroll moved toward.
; HOW: Picks the axis the level runs along and goes by the sign of its scroll speed; no speed returns. The stream's position (LevelStream, an address of the stream on the SNES) is copied to zTemp10-11 as one word and the record's first two bytes read as one word into zTemp12-13 (zTemp12, zProduct0), for the walk.
; Entry: X the caller's. Exit: as the walk; no speed, A 0, N 0, Z 1, Y 1. C and V from the compare and what came before.
; @proof pointer LevelStreamLo StreamData
; @proof pointer zTemp10 StreamData
StreamScrollStep:
    .a8
    .i8
    rep #$20
    .a16
    lda LevelStreamLo
    sta <zTemp10                ; the stream pointer, one word
    sep #$20
    .a8
    RDREC_POS
    lda LevelAxis
    cmp #$01
    beq @vertical
    lda ScrollSpeedX
    beq @none
    bpl @right
    JUMP StreamEdgeLeft
@right:
    JUMP StreamEdgeRight
@vertical:
    lda ScrollSpeedY
    beq @none
    bmi @up
    JUMP StreamEdgeDown
@up:
    JUMP StreamEdgeUp
@none:
    rts

; @original StreamFullWalk 69:5D3E
; WHAT IT DOES: Walks the stream across the screen and back when a level section is
; entered, so everything that belongs on screen comes into being, with the full-walk
; flag up for handlers that act only then.
; HOW: A forward walk of $141 lines and a backward walk of $41 from the scroll on the axis the level runs along. The scroll bytes are the low byte of the word ScrollX / ScrollY (slot 0) and the screen byte of its own array, so the walk position (zTemp04-05) is built a half at a time; the step and the count are word stores (the count is kept high byte first: WorkByteA then WorkByteB).
; Entry: LevelAxis, X the caller's. Exit: as StreamWalkLines; the flag down.
; Clobbers zTemp04-06.
StreamFullWalk:
    .a8
    .i8
    lda LevelAxis
    cmp #$01
    beq StreamFullWalk_at0
    lda #$01
    sta LevelFullWalk
    rep #$20
    .a16
    lda #$0001
    sta StreamStepLo            ; the step +1, one word
    sep #$20
    .a8
    lda ScrollXHiScreen
    sta <zTemp05
    lda ScrollX
    sta <zTemp04
    rep #$20
    .a16
    lda #$4101
    sta WorkByteA               ; the count $0141: its high byte first, as the stage state keeps the pair
    sep #$20
    .a8
    lda #$01
    sta <zTemp06
    jsr StreamWalkLines
    rep #$20
    .a16
    lda #$FFFF
    sta StreamStepLo            ; the step -1, one word
    sep #$20
    .a8
    lda ScrollXHiScreen
    sta <zTemp05
    lda ScrollX
    sta <zTemp04
    rep #$20
    .a16
    lda #$4100
    sta WorkByteA               ; the count $0041: its high byte first, as the stage state keeps the pair
    sep #$20
    .a8
    lda #$01
    sta <zTemp06
    jsr StreamWalkLines
    stz LevelFullWalk
    rts
StreamFullWalk_at0:
    lda #$01
    sta LevelFullWalk
    rep #$20
    .a16
    lda #$0001
    sta StreamStepLo            ; the step +1, one word
    sep #$20
    .a8
    lda ScrollYHiScreen
    sta <zTemp05
    lda ScrollY
    sta <zTemp04
    rep #$20
    .a16
    lda #$4101
    sta WorkByteA               ; the count $0141: its high byte first, as the stage state keeps the pair
    sep #$20
    .a8
    lda #$01
    sta <zTemp06
    jsr StreamWalkLines
    rep #$20
    .a16
    lda #$FFFF
    sta StreamStepLo            ; the step -1, one word
    sep #$20
    .a8
    lda ScrollYHiScreen
    sta <zTemp05
    lda ScrollY
    sta <zTemp04
    rep #$20
    .a16
    lda #$4100
    sta WorkByteA               ; the count $0041: its high byte first, as the stage state keeps the pair
    sep #$20
    .a8
    lda #$01
    sta <zTemp06
    jsr StreamWalkLines
    stz LevelFullWalk
    rts

; @original StreamWalkLines 69:5DE7
; WHAT IT DOES: Walks the stream line by line across a span, a walk at every step.
; HOW: From the stream position, StreamWalkForward or Back by the sign of the step (its low byte); then adds the step to the position (a word add) and counts the word in WorkByteA and B down (a 16-bit subtract on the pair read by XBA, as the pair is kept high byte first).
; Entry: zTemp04-05 position, zTemp06 range, StreamStep the step, WorkByteA-B the
; count, X the caller's. Exit: A 0, N 0, Z 1, C from the count's borrow, V from the last
; subtract, Y as the last walk left it. X kept.
StreamWalkLines:
    .a8
    .i8
    rep #$20
    .a16
    lda LevelStreamLo
    sta <zTemp10                ; the stream pointer, one word
    sep #$20
    .a8
    RDREC_POS
    lda StreamStepLo
    bmi StreamWalkLines_at0
    jsr StreamWalkForward
    bra StreamWalkLines_at1
StreamWalkLines_at0:
    jsr StreamWalkBack
StreamWalkLines_at1:
    rep #$20
    .a16
    lda <zTemp04
    clc
    adc StreamStepLo
    sta <zTemp04                ; the position moved on by the step: one word add
    lda WorkByteA
    xba                         ; the count: low half WorkByteB, high half WorkByteA (kept high byte first)
    sec
    sbc #$0001
    xba
    sta WorkByteA               ; the count less one: one word subtract (C and V are the original's)
    lda WorkByteA               ; Z set when the whole count is zero
    sep #$20
    .a8
    bne StreamWalkLines
    rts

; @original StreamEdgeRight 69:5E64
; WHAT IT DOES: Scrolling right: walks the stream at the screen's right edge.
; HOW: Scroll plus $140 as the position, the scroll speed as the range.
; Entry: zTemp10-11 and the record position set, X the caller's. Exit: as StreamWalkForward.
StreamEdgeRight:
    .a8
    .i8
    lda ScrollX
    clc
    adc #$40
    sta <zTemp04
    lda ScrollXHiScreen
    adc #$01
    sta <zTemp05
    lda ScrollSpeedX
    sta <zTemp06
    jmp StreamWalkForward

; @original StreamEdgeLeft 69:5E7B
; WHAT IT DOES: Scrolling left: walks the stream back at the screen's left edge,
; unless that lies before the level's start.
; HOW: Scroll less $40 as the position, the scroll speed negated as the range.
; Entry: as StreamEdgeRight. Exit: as StreamWalkBack; before the start, A the
; position's high byte, N 1, Z 0, C and V from its add.
StreamEdgeLeft:
    .a8
    .i8
    lda ScrollX
    clc
    adc #$C0
    sta <zTemp04
    lda ScrollXHiScreen
    adc #$FF
    bmi StreamEdgeLeft_at0
    sta <zTemp05
    lda ScrollSpeedX
    eor #$FF
    inc a
    sta <zTemp06
    jmp StreamWalkBack
StreamEdgeLeft_at0:
    rts

; @original StreamEdgeDown 69:5E98
; WHAT IT DOES: Scrolling down: walks the stream at the screen's bottom edge.
; HOW: As StreamEdgeRight on Y.
; Entry and exit: as StreamEdgeRight.
StreamEdgeDown:
    .a8
    .i8
    lda ScrollY
    clc
    adc #$40
    sta <zTemp04
    lda ScrollYHiScreen
    adc #$01
    sta <zTemp05
    lda ScrollSpeedY
    sta <zTemp06
    jmp StreamWalkForward

; @original StreamEdgeUp 69:5EAF
; WHAT IT DOES: Scrolling up: walks the stream back at the screen's top edge, unless
; that lies before the level's start.
; HOW: As StreamEdgeLeft on Y.
; Entry and exit: as StreamEdgeLeft.
StreamEdgeUp:
    .a8
    .i8
    lda ScrollY
    clc
    adc #$C0
    sta <zTemp04
    lda ScrollYHiScreen
    adc #$FF
    bmi StreamEdgeUp_at0
    sta <zTemp05
    lda ScrollSpeedY
    eor #$FF
    inc a
    sta <zTemp06
    jmp StreamWalkBack
StreamEdgeUp_at0:
    rts

; @original StreamWalkForward 69:5ECC
; WHAT IT DOES: Walks the stream forward from the record it stands on: acts on each
; record in range, skips those behind, stops at the first too far ahead or at the
; end mark, where the stream position stays on the last real record.
; HOW: StreamDistance against the range in zTemp06 (the distance's high byte, then its low byte against the byte range), then the record position compared with the walk's as words. The stream position moves by one word add.
; Entry: zTemp10-11 the record, zTemp12, zProduct0 its position, zTemp04-05 the
; position, zTemp06 the range, X the caller's. Exit: A, Y and flags as the last step left
; them: Y 1 once a record has been stepped to. X kept. Clobbers what the handlers do.
StreamWalkForward:
    .a8
    .i8
    jsr StreamDistance
    lda <zProduct2
    bne StreamWalkForward_at0
    lda <zProduct1
    cmp <zTemp06
    bcs StreamWalkForward_at0
    jsr RunStreamRecord
StreamWalkForward_at2:
    rep #$20
    .a16
    lda <zTemp10
    clc
    adc #$000A                  ; on to the next record: one word add
    sta <zTemp10
    sta LevelStreamLo
    sep #$20
    .a8
    RDREC_POS
    bra StreamWalkForward
StreamWalkForward_at0:
    rep #$20
    .a16
    lda <zTemp12
    cmp #$FFFF                  ; both bytes $FF: the end mark
    sep #$20
    .a8
    beq StreamWalkForward_at1
    rep #$20
    .a16
    lda <zTemp12
    cmp <zTemp04                ; the record's position against the walk's, as words
    sep #$20
    .a8
    bcc StreamWalkForward_at2
    bra StreamWalkForward_at3
StreamWalkForward_at1:
    rep #$20
    .a16
    lda <zTemp10
    sec
    sbc #$000A
    sta LevelStreamLo           ; the stream position back on the last real record
    sep #$20
    .a8
StreamWalkForward_at3:
    rts

; @original StreamDistance 69:5F23
; WHAT IT DOES: Gives how far the record is from the walk's position, as a word.
; HOW: Subtracts the walk's position (one word subtract), and negates a negative result (0 less it: C, V identical to the original's chain; A, N and Z reloaded as the high byte by XBA).
; Entry: zTemp12, zProduct0 record position, zTemp04-05 walk position. Exit:
; zProduct1-2 the distance; A its high byte, N, Z, C and V from the last add or
; subtract. X and Y kept.
StreamDistance:
    .a8
    .i8
    rep #$20
    .a16
    lda <zTemp12
    sec
    sbc <zTemp04
    sta <zProduct1              ; the record's position less the walk's: one word subtract
    bcs StreamDistance_at0
    lda #$0000
    sec
    sbc <zProduct1              ; a negative result negated: the same borrow chain, C and V identical
    sta <zProduct1
StreamDistance_at0:
    sep #$20
    .a8
    xba                         ; A the distance's high byte, N and Z from it, as the original
    rts

; @original StreamWalkBack 69:5F44
; WHAT IT DOES: Walks the stream backward from the record it stands on, as
; StreamWalkForward does forward: stops at the first record behind the position, at
; the end mark, or before the stream's start, where a record's position has its top
; bit set.
; HOW: The same tests the other way, on words. The stream position moves only onto a record that passes the top-bit test (the record's position high byte alone).
; Entry and exit: as StreamWalkForward.
StreamWalkBack:
    .a8
    .i8
    jsr StreamDistance
    lda <zProduct2
    bne StreamWalkBack_at0
    lda <zProduct1
    cmp <zTemp06
    bcs StreamWalkBack_at0
    jsr RunStreamRecord
StreamWalkBack_at3:
    rep #$20
    .a16
    lda <zTemp10
    sec
    sbc #$000A                  ; back to the previous record: one word subtract
    sta <zTemp10
    sep #$20
    .a8
    ldy #$01
    LDA_STREAM_IZY
    bmi StreamWalkBack_at1
    rep #$20
    .a16
    lda <zTemp10
    sta LevelStreamLo
    sep #$20
    .a8
    RDREC_POS
    bra StreamWalkBack
StreamWalkBack_at0:
    rep #$20
    .a16
    lda <zTemp12
    cmp #$FFFF                  ; both bytes $FF: the end mark
    sep #$20
    .a8
    beq StreamWalkBack_at2
    rep #$20
    .a16
    lda <zTemp12
    cmp <zTemp04                ; the record's position against the walk's, as words
    sep #$20
    .a8
    bcc StreamWalkBack_at1
    bra StreamWalkBack_at3
StreamWalkBack_at2:
    rep #$20
    .a16
    lda <zTemp10
    clc
    adc #$000A
    sta LevelStreamLo
    sep #$20
    .a8
StreamWalkBack_at1:
    rts

; @original RunStreamRecord 69:5FA5
; WHAT IT DOES: Acts on the record the walk stands on, unless its event has already
; happened.
; HOW: Copies its eight bytes to zero page, the slot with $10 added past the player's
; own slots. Tests the event's bit in EventFlags, and goes through the handler table
; (StreamHandlers, the words at 69:5FEB, the handlers of this file), whose entry it keeps in zTemp00-01.
; Entry: zTemp10-11 the record, X the caller's, which the handlers keep on the stack.
; Exit: event done, A the bit found, N and Z from it, Y its byte, C as BitOfIndex. Else as the
; handler, with Y its table index if the handler leaves it. X kept. Clobbers zTemp00-01,
; zTemp08-0F.
; @disc code StreamHandlers 69:5FEB 7
RunStreamRecord:
    .a8
    .i8
    ldy #$02
    LDA_STREAM_IZY
    sta <zTemp08
    iny
    LDA_STREAM_IZY
    sta <zTemp09
    iny
    LDA_STREAM_IZY
    sta <zTemp0A
    iny
    LDA_STREAM_IZY
    clc
    adc #$10
    sta <zTemp0B
    iny
    LDA_STREAM_IZY
    sta <zTemp0C
    iny
    LDA_STREAM_IZY
    sta <zTemp0D
    iny
    LDA_STREAM_IZY
    sta <zTemp0E
    iny
    LDA_STREAM_IZY
    sta <zTemp0F
    CALL VecBitOfIndex
    and EventFlags,y
    beq RunStreamRecord_at0
    rts
RunStreamRecord_at0:
    lda <zTemp08
    asl a
    tay
    rep #$20
    .a16
    lda StreamHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (zTemp00)

; @original StreamSpawnIfFree 69:5FF9
; WHAT IT DOES: Record handler 0: starts an object in the record's slot, if that slot
; is empty.
; HOW: The slot's type must be zero. The object is placed at the record's position
; less the scroll, on the axis the level runs along.
; Entry: the record in zTemp09-0F, zTemp12, zProduct0; X kept on the stack. Exit: A zTemp0F (or
; the slot's type, if taken), X and Y kept, N and Z from X, C and V from the last step.
StreamSpawnIfFree:
    .a8
    .i8
    phx
    ldx <zTemp0B
    lda OBJ_KIND,x
    beq StreamPlaceObject
    jmp StreamSpawnEnd

; @original StreamPlaceObject 6A:6004
; WHAT IT DOES: The body of the spawning record handlers, entered with the slot in X.
; HOW: As StreamSpawnIfFree, past its check. The position words (OBJ_X, OBJ_Y) are reached by Y
; holding the slot doubled (SLOT2, the old Y on the stack, pulled back at _at1).
; Entry: X slot, on the stack the caller's X. Exit: as StreamSpawnIfFree.
StreamPlaceObject:
    .a8
    .i8
    CALL VecClearObject
    lda <zTemp0C
    sta OBJ_KIND,x
    SLOT2
    lda LevelAxis
    cmp #$01
    beq StreamPlaceObject_at0
    lda <zTemp12
    sec
    sbc ScrollX
    sta OBJ_X,y
    lda <zProduct0
    sbc ScrollXHiScreen
    sta OBJ_X+1,y
    lda <zTemp09
    sec
    sbc ScrollYOffset
    sta OBJ_Y,y
    lda <zTemp0A
    sbc ScrollYHiScreen
    sta OBJ_Y+1,y
    lda LevelAxis
    cmp #$02
    beq StreamPlaceObject_at1
    stz <zTemp09
    lda ScrollY
    bpl StreamPlaceObject_at2
    dec <zTemp09
StreamPlaceObject_at2:
    lda OBJ_Y,y
    sec
    sbc ScrollY
    sta OBJ_Y,y
    lda OBJ_Y+1,y
    sbc <zTemp09
    sta OBJ_Y+1,y
    bra StreamPlaceObject_at1
StreamPlaceObject_at0:
    lda <zTemp12
    sec
    sbc ScrollY
    sta OBJ_Y,y
    lda <zProduct0
    sbc ScrollYHiScreen
    sta OBJ_Y+1,y
    lda <zTemp09
    sec
    sbc ScrollX
    sta OBJ_X,y
    lda <zTemp0A
    sbc ScrollXHiScreen
    sta OBJ_X+1,y
StreamPlaceObject_at1:
    ply
    lda <zTemp0D
    sta OBJ_START_ARG,x
    lda <zTemp0E
    sta OBJ_SCROLL_BAND,x
    lda <zTemp0F
    sta OBJ_EVENT_ID,x

; @original StreamSpawnEnd 6A:608A
; WHAT IT DOES: The end of the spawning record handlers: gives back the caller's X.
; HOW: Pulls X, which the handler kept on the stack.
; Entry: the caller's X on the stack. Exit: X that, N and Z from it. A, Y, C and V kept.
StreamSpawnEnd:
    .a8
    .i8
    plx
    rts

; @original StreamStartScript 6A:608C
; WHAT IT DOES: Record handler 1: starts a script slot, kind 1.
; HOW: Slot and script from the record; then RecordIfMarked.
; Entry: zTemp09 script, zTemp0A slot. Exit: as RecordIfMarked, with Y the script
; if nothing else set it.
StreamStartScript:
    .a8
    .i8
    phx
    lda <zTemp09
    ldx <zTemp0A
    CALL VecStartScriptSlotKind1
    plx

; @original RecordIfMarked 6A:6095
; WHAT IT DOES: The end of the record handlers: if this record's flags ask for it,
; marks its event.
; HOW: Bit 7 of zTemp0E, event in zTemp0F.
; Entry: zTemp0E, zTemp0F. Exit: unmarked, A zTemp0E, N and Z from it, C, Y kept.
; Else as RecordEvent. X and V kept.
RecordIfMarked:
    .a8
    .i8
    lda <zTemp0E
    bpl RecordIfMarked_at0
    lda <zTemp0F
    CALL VecRecordEvent
RecordIfMarked_at0:
    rts

; @original StreamStartListKind2 6A:609F
; WHAT IT DOES: Record handler 2: starts a list channel as kind 2, only while the
; full-walk flag is up: that is, when a level section is first entered.
; HOW: Tests LevelFullWalk; then list and channel from the record, and RecordIfMarked.
; Entry: zTemp09 list, zTemp0A channel. Exit: flag down, A 0, N 0, Z 1. Else as
; RecordIfMarked.
StreamStartListKind2:
    .a8
    .i8
    lda LevelFullWalk
    beq StreamStartListKind2_at0
    phx
    lda <zTemp09
    ldx <zTemp0A
    CALL VecStartListChannelKind2
    plx
    bra RecordIfMarked
StreamStartListKind2_at0:
    rts

; @original StreamStartListKind3 6A:60B0
; WHAT IT DOES: Record handler 3: starts a list channel as kind 3.
; HOW: List and channel from the record; then RecordIfMarked.
; Entry: zTemp09 list, zTemp0A channel. Exit: as RecordIfMarked.
StreamStartListKind3:
    .a8
    .i8
    phx
    lda <zTemp09
    ldx <zTemp0A
    CALL VecStartListChannelKind3
    plx
    bra RecordIfMarked

; @original StreamClearObject 6A:60BB
; WHAT IT DOES: Record handler 4: empties an object slot.
; HOW: ClearObject on the record's slot; then RecordIfMarked.
; Entry: zTemp09 slot. Exit: as RecordIfMarked.
StreamClearObject:
    .a8
    .i8
    phx
    ldx <zTemp09
    CALL VecClearObject
    plx
    bra RecordIfMarked

; @original StreamSpawnIfOther 6A:60C4
; WHAT IT DOES: Record handler 5: starts an object in the record's slot unless that
; slot already holds the object for this same event, so one spawned earlier stays.
; HOW: Empty, or a different event id, places the object.
; Entry: as StreamSpawnIfFree. Exit: placed, as StreamSpawnIfFree. Same event: A the
; event id, N and Z from X, C 1. X and Y kept. An inner entry at $6004 places directly.
StreamSpawnIfOther:
    .a8
    .i8
    phx
    ldx <zTemp0B
    lda OBJ_KIND,x
    bne StreamSpawnIfOther_at0
    jmp StreamPlaceObject
StreamSpawnIfOther_at0:
    lda OBJ_EVENT_ID,x
    cmp <zTemp0F
    beq StreamSpawnIfOther_at1
    jmp StreamPlaceObject
StreamSpawnIfOther_at1:
    plx
    rts

; @original StreamCallOverlay 6A:60DB
; WHAT IT DOES: Record handler 6: calls the code the record points to.
; HOW: JMP through the pointer in zTemp09-0A, as a call; then RecordIfMarked.
; Entry: zTemp09-0A code. Exit: as RecordIfMarked.
StreamCallOverlay:
    .a8
    .i8
    phx
    jsr JumpThroughRecord
    plx
    jmp RecordIfMarked

; @original JumpThroughRecord 6A:60E3
; WHAT IT DOES: The jump StreamCallOverlay reaches a record's code by: runs the stage's own code the record's address names.
; HOW: The record's address (zTemp09-0A) is the original's address in the stream's first bank ($6F at $A000, or the window the stage's
; stream bank map gives it), which is not a native address; the code at each such address on the disc (read from every
; handler 6 record of every stage's stream: stage 4 $BD8B, 5 $BFF2, 6 $DFF8, 7 $BA9F, $0A $BCD7 and $BCDC, $0B $BE7A and $BE7F, $0E $BC38;
; no secret stage's stream has one) is converted below or in its stage's own file, and the address is compared with each. The
; addresses are all different from stage to stage. An address that none of them names ends the call (no stream holds one).
; Entry: zTemp09-0A the record's address. Exit: as that code leaves it.
JumpThroughRecord:
    .a8
    .i8
    rep #$20
    .a16
    lda <zTemp09
    cmp #$BD8B
    beq @bd8b
    cmp #$BFF2
    beq @bff2
    cmp #$DFF8
    beq @dff8
    cmp #$BA9F
    beq @ba9f
    cmp #$BCD7
    beq @bcd7
    cmp #$BCDC
    beq @bcdc
    cmp #$BE7A
    beq @be7a
    cmp #$BE7F
    beq @be7f
    cmp #$BC38
    beq @bc38
    sep #$20
    .a8
    rts
@bd8b:
    sep #$20
    .a8
    jmp StreamCallSetField92
@bff2:
    sep #$20
    .a8
    JUMP SelectRasterStage1
@dff8:
    sep #$20
    .a8
    jmp StreamCallSelectRasterStage6
@ba9f:
    sep #$20
    .a8
    jmp StreamCallHitboxOnSlot0
@bcd7:
    sep #$20
    .a8
    JUMP PlaySound58A
@bcdc:
    sep #$20
    .a8
    jmp StreamCallSoundFE
@be7a:
    sep #$20
    .a8
    JUMP PlaySound58B
@be7f:
    sep #$20
    .a8
    jmp StreamCallSoundFE
@bc38:
    sep #$20
    .a8
    jmp StreamCallMariaSlot65Step

; @original StreamCallSetField92 6F:BD8B
; WHAT IT DOES: Stage 4's stream call (section 3, the boss): sets zField92 to 1 (read by the shards' wait, BossSetUp07DD and the
; stage-clear test).
; HOW: LDA #1, STA, RTS, as the disc has it.
; Entry: nothing. Exit: A 1, N and Z clear; X, Y, C and V kept.
StreamCallSetField92:
    .a8
    .i8
    lda #$01
    sta <zField92
    rts

; @original StreamCallSelectRasterStage6 74:DFF8
; WHAT IT DOES: Stage 6's stream call (section 2, at stream positions $0010 and $05E0): sets the raster stage (the sprite draw order)
; to 1, as SelectRasterStage1 does for stage 5.
; HOW: LDA #1, STA zRasterStage, RTS.
; Entry: nothing. Exit: A 1, N and Z clear; X, Y, C and V kept.
StreamCallSelectRasterStage6:
    .a8
    .i8
    lda #$01
    sta <zRasterStage
    rts

; @original StreamCallHitboxOnSlot0 6F:BA9F
; WHAT IT DOES: Stage 7's stream call: sets slot 0's hit-test byte (OBJ_HITBOX_ON) to 1.
; HOW: LDA #1, STA, RTS, as the disc has it (the absolute store at $3250).
; Entry: nothing. Exit: A 1, N and Z clear; X, Y, C and V kept.
StreamCallHitboxOnSlot0:
    .a8
    .i8
    lda #$01
    sta OBJ_HITBOX_ON
    rts

; @original StreamCallSoundFE 6F:BCDC
; WHAT IT DOES: Stage $0A's and stage $0B's stream call (at $BCDC and $BE7F): plays sound $FE.
; HOW: LDA #$FE and a tail jump into SoundCommand, as PlaySound58A does with $58.
; Entry: Y kept for the sound. Exit: as SoundCommand.
StreamCallSoundFE:
    .a8
    .i8
    lda #$FE
    JUMP VecSoundCommand

; @original StreamCallMariaSlot65Step 6F:BC38
; WHAT IT DOES: Stage $0E's stream call: when Maria is playing (zCharacter not 0), adds 8 to the low byte of slot $41's X position
; ($2C09), the carry dropped.
; HOW: One test of zCharacter, then LDA, CLC, ADC, STA on the low byte of the word OBJ_X[$41] (the slot doubled, $82).
; Entry: nothing. Exit: Richter: A zCharacter's value (0), Z set. Maria: A the new low byte, N, Z, C, V from the add; X, Y kept.
StreamCallMariaSlot65Step:
    .a8
    .i8
    lda <zCharacter
    beq @at0
    lda OBJ_X+$82
    clc
    adc #$08
    sta OBJ_X+$82
@at0:
    rts
