; The score and the save's event flags: asm/rondo/system/progress.s converted for the SA-1 (AddScoreWord and
; RecordObjectEvent, which Stage 0 runs, and RecordEvent, which it runs into). AddScoreByte and BitOfIndex are
; not run by Stage 0 and not converted (BitOfIndex is pending, snes/game/pending.d/batch5.inc). The score and the
; flags are in snes/game/map.d/batch5.map. Conventions: snes/game/player_input.s's head; snes/game/huc.inc.

.p816
.include "state.inc"

.export AddScoreWord, RecordObjectEvent, RecordEvent, AddScoreByte, BitOfIndex

.segment "CODE"
.a8
.i8

; @original AddScoreWord 69:55A4
; WHAT IT DOES: Adds up to 9999 points to the score, which stops at 999999, and says whether that crossed the
; mark the middle digits watch for.
; HOW: A decimal sum through zScore0-2 (the SA-1's decimal mode, as the HuC6280's), old middle byte kept in
; zTemp00. The answer is whether bits 7 and 5 of that byte differ afterward.
; Entry: zTemp00-01 points in BCD. Exit: C the answer, A those differing bits, N and Z from them, D 0. V, X and Y
; kept. Clobbers zTemp00.
AddScoreWord:
.a8
.i8
    sed
    lda <zTemp00
    clc
    adc zScore0
    sta zScore0
    lda zScore1
    sta <zTemp00
    lda <zTemp01
AddScoreWord_at0:
    adc zScore1
    sta zScore1
    lda #$00                    ; the original's CLA; the carry is kept
    adc zScore2
    sta zScore2
    bcc @at1
    lda #$99
    sta zScore0
    sta zScore1
    sta zScore2
@at1:
    cld
    lda <zTemp00
    eor zScore1
    and #$A0
    beq @at2
    sec
    rts
@at2:
    clc
    rts

; @original RecordObjectEvent 69:5B19
; WHAT IT DOES: If an object is one the save remembers, marks its event.
; HOW: Bit 7 of the object's flags says it is; its event field says which.
; Entry: X object. Exit: unmarked, A 0, N 0, Z 1, the rest kept; else as RecordEvent.
RecordObjectEvent:
.a8
.i8
    lda OBJ_SCROLL_BAND,x
    and #$80
    beq RecordEvent_at0
    lda OBJ_EVENT_ID,x

; @original RecordEvent 69:5B23
; WHAT IT DOES: Marks an event as having happened, in the bit set the save keeps: an object so marked does not
; come back.
; HOW: BitOfIndex, then ORs the mask into its byte of EventFlags.
; Entry: A event. Exit: A the byte stored, Y its index, N and Z from it, C as BitOfIndex. X and V kept.
RecordEvent:
.a8
.i8
    CALL BitOfIndex
    ora EventFlags,y
    sta EventFlags,y
RecordEvent_at0:
    rts

; @original AddScoreByte 69:5597
; WHAT IT DOES: Adds up to 99 points to the score, which stops at 999999, and says whether that crossed the mark the
; middle digits watch for.
; HOW: A decimal sum through zScore0-2, old middle byte kept in zTemp00; the middle and high bytes are AddScoreWord's
; (a jump to its label with the carry kept, the high byte to add being zero).
; Entry: A points in BCD. Exit: C the answer, A those differing bits, N and Z from them, D 0. V, X and Y kept.
AddScoreByte:
.a8
.i8
    sed
    clc
    adc zScore0
    sta zScore0
    lda zScore1
    sta <zTemp00
    lda #$00                    ; the original's CLA; the carry is kept
    jmp AddScoreWord_at0

; @original BitOfIndex 69:5B03
; WHAT IT DOES: Turns an index into a bit set into its byte and mask.
; HOW: The byte is the index over 8; the mask a one shifted by the low bits.
; Entry: A index. Exit: A mask, Y byte, C 1 for bit 0 else 0, X kept with N and Z from it. V kept.
BitOfIndex:
.a8
.i8
    phx
    pha
    lsr a
    lsr a
    lsr a
    tay
    pla
    and #$07
    tax
    lda #$01
    cpx #$00
    beq BitOfIndex_at0
BitOfIndex_at1:
    asl a
    dex
    bne BitOfIndex_at1
BitOfIndex_at0:
    plx
    rts
