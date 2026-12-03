; The layers' scroll: asm/rondo/system/layers.s converted for the SA-1 (the routines Stage 0 runs, in the copy of
; the stage overlay it runs). The scroll quantities the original keeps as a low and a high byte array are word
; arrays here (snes/game/state.map, map.d/camera.map, map.d/batch5.map), so a layer's word is reached with the
; layer doubled; the routines take the layer in X as the original's do and keep Y (or return in it) as the
; original does. Conventions: snes/game/player_input.s's head.

.p816
.include "state.inc"
.include "xram.inc"
.include "slot.inc"

.export ClearScrollSpeeds, ScrollSpeedsFromBands, ScrollYFromLevelWord, AdvanceScrollX
.export HalveScrollStepFirstToSecond, HalveScrollStepFromFirst, HalveScrollStep, ClearScrollSpeedsB, ClearScrollSpeedsC
.export AddToListWord, ScreenMapOfEntry, ScreenMapOfEntryB, ScreenMapAt, ScreenMapAtB, ScrollXAddWrap, BitmapBitShifted
.export ScrollXPlusOffset, ScrollXPlusOffsetB, ScrollXPlusOffsetC, ScrollYPlusOffset, ScrollYPlusOffsetB
.export AdvanceScrollXB, AdvanceScrollXC, AdvanceScrollY, AdvanceScrollYB
.import AdvanceScrollXScrollXHiAdds

.segment "CODE"
.a8
.i8

; The low byte of the word `word` of entry X (X kept, Y kept): X doubled on the stack for the load; A the byte.
.macro LOADX_WORD_LO word
    phx
    txa
    asl a
    tax
    lda word,x
    plx
.endmacro

; Moves entry X's scroll along an axis by its step (AdvanceScrollX's body): `step`, `pos` the word arrays, `frac` and `screen`
; the byte arrays, `signs` the sign extension table. The scroll word gets the step's whole part sign extended by the table (one
; 16-bit add, the fraction's carry going in), and the screen byte gets the change of the word's high byte (the original's
; table byte and the carry out of the low byte); the sign stays on the stack for Y.
.macro ADVANCE_SCROLL step, frac, pos, screen, signs
    txa
    asl a
    tay                         ; Y the entry doubled
    lda step+1,y
    rol a
    rol a
    and #$01
    pha                         ; the sign (Y on exit)
    tay
    lda signs,y
    xba                         ; B the table's byte
    txa
    asl a
    tay                         ; Y the entry doubled again
    lda step+1,y                ; A the step's whole part: B:A the addend
    rep #$20
.a16
    pha                         ; the addend
    sep #$20
.a8
    lda step,y
    clc
    adc frac,x
    sta frac,x                  ; C the fraction's carry
    rep #$20
.a16
    lda pos,y
    pha                         ; the old word (its high byte at 2,s)
    adc $03,s                   ; the word plus the addend and the carry
    sta pos,y
    sep #$20
.a8
    xba                         ; A the new high byte
    sec
    sbc $02,s                   ; less the old: the original's table byte plus the carry out of the low byte
    ply
    ply
    ply
    ply
    ply                         ; Y the sign
    clc
    adc screen,x
    and #$0F                    ; N and Z from the AND, C and V are the add's
    sta screen,x
.endmacro

; The point on the level from a scroll entry and an offset: the offset word is in B:A (high byte table byte in B, low byte in A);
; the entry's screen byte and its scroll word's low byte are added to it as one word, the screen kept to 4 bits, the result stored
; to the zero-page pair `dest`. A the screen, N and Z from it, C and V from the add. X, Y kept.
.macro PLACE_PLUS_OFFSET word, screen, dest
    rep #$20
.a16
    sta <dest                   ; the offset word
    sep #$20
.a8
    lda screen,x
    xba
    LOADX_WORD_LO word          ; A the low byte of the scroll word, B the screen
    rep #$20
.a16
    clc
    adc <dest
    and #$0FFF
    sta <dest
    sep #$20
.a8
    xba
.endmacro

; @original ClearScrollSpeeds 6F:A067
; WHAT IT DOES: Stops every layer's scroll: the eight X speeds and the eight Y speeds go to zero.
; HOW: A loop from entry 7 down to 0, the X column then the Y column each time.
; Entry: nothing. Exit: X $FF, N set, Z clear. A, C and V kept.
ClearScrollSpeeds:
.a8
.i8
    ldx #$07
@loop:
    stz ScrollSpeedX,x
    stz ScrollSpeedY,x
    dex
    bpl @loop
    rts

; @original ScrollSpeedsFromBands 6F:A073
; WHAT IT DOES: Sets each layer's scroll speed this frame to how far the game's wanted scroll is from the band's:
; X and Y, for all eight entries.
; HOW: From entry 7 down to 0, the speed along X is ScrollX's low byte less ScrollBgx's, then the speed along Y is
; ScrollY's less ScrollBgy's, each a subtract of the low bytes with carry set; the words by the entry doubled in Y,
; which the routine keeps on the stack (the original keeps Y). 16-bit: none; the speeds are bytes (the low bytes of ScrollX and ScrollBgx less each other, byte data).
; Entry: nothing. Exit: A the last Y speed, X $FF, N set, Z clear, C and V from its subtract. Y kept.
ScrollSpeedsFromBands:
.a8
.i8
    phy
    ldx #$07
@loop:
    txa
    asl a
    tay
    lda ScrollX,y
    sec
    sbc ScrollBgx,y
    sta ScrollSpeedX,x
    lda ScrollY,y
    sec
    sbc ScrollBgy,y
    sta ScrollSpeedY,x
    dex
    bpl @loop
    ply                         ; PLY takes N and Z; LDX gives them back (X $FF), C and V untouched
    ldx #$FF
    rts

; @original ScrollYFromLevelWord 6F:A122
; WHAT IT DOES: Takes the level's own scroll Y word as the scroll Y the game wants.
; HOW: Two bytes copied, low then high, each read then written. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last). Also 16-bit: LevelScrollY, ScrollY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: A the high byte, N and Z from it. X, Y, C and V kept.
ScrollYFromLevelWord:
.a8
.i8
    rep #$20
.a16
    lda LevelScrollY
    sta ScrollY
    sep #$20
.a8
    xba
    rts

; @original AdvanceScrollX 6F:A6F4
; WHAT IT DOES: Moves entry X's scroll along X by its step.
; HOW: The step's sign (bit 7 of its high byte) is the index into the sign extension table (AdvanceScrollX's
; $A727, from the disc by gamedata.py), kept on the stack while Y is the entry doubled; the byte sums as the
; original's. Y ends as the original's: the step's sign. 16-bit: ADVANCE_SCROLL: the scroll word gets the sign extended step and the fraction's carry in one 16-bit add; the screen byte gets the high byte's change (new less old) in place of the table byte plus carry; flags: N and Z from the AND, C and V from the add, Y the sign, as the original.
; Entry: X the entry. Exit: A the screen, N and Z from it, C and V from its add. X kept; Y the step's sign.
AdvanceScrollX:
.a8
.i8
    ADVANCE_SCROLL ScrollStepX, ScrollXFrac, ScrollX, ScrollXHiScreen, AdvanceScrollXScrollXHiAdds
    rts

; ---- The rest of asm/rondo/system/layers.s. ----
; CopyWordsToVdc (the video memory's block writer) is hardware, not converted (snes/game/hw/layers.txt).
; ScrollOffsetSwitch (the original's $3EBA, an unnamed byte of ram.inc) is MISSING STATE: see snes/game/hw/layers.txt.


; The place offsets of the overlay of Stage 0 (6F:A77E: the alternate low bytes, the low bytes by the index 0 ahead and
; 1 behind, then the high bytes), and the copies of the two other groups of overlays (B: the stage at 1081, C: the stage at 1291).
; @disc load stage 0
; @disc bytes LayerPlaceOffsetsLoAlt 6F:A77E 6
; @disc bytes AdvanceScrollYSteps 6F:A727 2
; @disc load stage 27
; @disc bytes OffsetsB 6F:AB0E 6
; @disc bytes AdvanceScrollXBSteps 6F:AAB7 2
; @disc load stage 12
; @disc bytes OffsetsC 6F:AB07 6
; @disc bytes AdvanceScrollXCSigns 6F:AAB0 2
LayerPlaceOffsetsLo = LayerPlaceOffsetsLoAlt+2
LayerPlaceOffsetsHi = LayerPlaceOffsetsLoAlt+4

; @original HalveScrollStepFirstToSecond 6F:A12F
; WHAT IT DOES: Sets entry 1 of this frame's X scroll step to half of entry 0's.
; HOW: Y to 1, then the next routine's CLX and HalveScrollStep (they follow, as the original's bytes do).
; Entry: nothing. Exit: as HalveScrollStep, X 0 and Y 1.
HalveScrollStepFirstToSecond:
.a8
.i8
    ldy #$01

; @original HalveScrollStepFromFirst 6F:A131
; WHAT IT DOES: Sets entry Y of this frame's X scroll step to half of entry 0's.
; HOW: The one byte is a CLX that runs on into HalveScrollStep.
; Entry: Y the entry that gets the result. Exit: as HalveScrollStep, X 0.
HalveScrollStepFromFirst:
.a8
.i8
    ldx #$00

; @original HalveScrollStep 6F:A132
; WHAT IT DOES: Sets one entry of this frame's X scroll step to half another's, so a layer behind the first moves at half
; its speed.
; HOW: A signed 16-bit shift right: the high byte keeps its sign (the first read of it only gives the sign, the second is
; shifted), and the bit it loses goes into the low byte's top. The high byte is written before the low byte is read. X and Y
; are doubled for the words (ScrollStepX) and halved again at the end, with A and the flags put back through the stack. 16-bit: one 16-bit load, CMP #$8000 / ROR, one store (arithmetic shift right of the word); N and Z from the low byte written are made by ORA #0 after SEP (C the bit shifted out is the ROR's). Also 16-bit: ScrollStepX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the entry to halve, Y the entry that gets the result. Exit: A the low byte written, N and Z from it, C the low
; bit shifted out. X and Y kept.
HalveScrollStep:
.a8
.i8
    txa
    asl a
    tax
    tya
    asl a
    tay
    rep #$20
.a16
    lda ScrollStepX,x
    cmp #$8000                  ; C the sign
    ror a
    sta ScrollStepX,y
    sep #$20
.a8
    ora #$00                    ; N and Z from the low byte written (the original's last ROR); C the bit shifted out
    php
    pha
    txa
    lsr a
    tax
    tya
    lsr a
    tay
    pla
    plp
    rts

; @original ClearScrollSpeedsB 6F:A3F7
; WHAT IT DOES: ClearScrollSpeeds, as the stage at 10C1 has its own copy of it.
; HOW: The same body.
; Entry, exit: as ClearScrollSpeeds.
ClearScrollSpeedsB:
.a8
.i8
    ldx #$07
@loop:
    stz ScrollSpeedX,x
    stz ScrollSpeedY,x
    dex
    bpl @loop
    rts

; @original ClearScrollSpeedsC 6F:A3F0
; WHAT IT DOES: ClearScrollSpeeds, as the stage at 1291 has its own copy of it.
; HOW: The same body.
; Entry, exit: as ClearScrollSpeeds.
ClearScrollSpeedsC:
.a8
.i8
    ldx #$07
@loop:
    stz ScrollSpeedX,x
    stz ScrollSpeedY,x
    dex
    bpl @loop
    rts

; @original AddToListWord 6C:8133
; WHAT IT DOES: Adds a byte to entry X of a list's 16-bit counter, carrying into the high byte.
; HOW: The word (ListWord) is reached with Y doubled from X (SLOT2, the old Y put back with every flag by YKEEP); the low
; byte is read and written, then the high byte gets the carry. 16-bit: the amount (and #$00FF) added to the word ListWord in one add; A the high byte, N and Z from it, by xba (C and V are the add's). Also 16-bit: ListWord handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the amount, X the entry. Exit: A the high byte, N Z C V from its add. X, Y kept.
AddToListWord:
.a8
.i8
    phy
    pha
    txa
    asl a
    tay
    pla
    rep #$20
.a16
    and #$00FF
    clc
    adc ListWord,y
    sta ListWord,y
    sep #$20
.a8
    ply
    xba                         ; A the high byte, N and Z from it; C and V are the add's
    rts

; @original ScreenMapOfEntry 6F:A6DA
; WHAT IT DOES: Reads the level map's byte for the screen entry X of the scroll stands on.
; HOW: Its column goes to zTemp00, its row is loaded, and the original's eight bytes run on into ScreenMapAt (a jump here).
; Entry: X the entry. Exit: as ScreenMapAt.
ScreenMapOfEntry:
.a8
.i8
    lda ScrollXHiScreen,x
    sta <zTemp00
    lda ScrollYHiScreen,x
    jmp ScreenMapAt

; @original ScreenMapAt 6F:A6E2
; WHAT IT DOES: Reads the level map's byte for the screen at row A, column zTemp00.
; HOW: A shifted up four bits and or'd with zTemp00 is the place; it goes back to zTemp00 with $3D in zTemp01 (the
; original's pointer to $3D00, kept as the byte it is) and the byte is read by the place: StageVramBuffer, which is the
; original's $3D00 (state.inc), by X borrowed. 16-bit: the pointer zTemp00-01 (place in the low byte, $3D in the high) is stored as one word; C and V clear from the CLC / ADC #0 are kept (AND and ORA do not touch them).
; Entry: A the row, zTemp00 the column. Exit: A the byte, N and Z from it, C and V clear. X and Y kept. Clobbers zTemp00
; and zTemp01.
ScreenMapAt:
.a8
.i8
    asl a
    asl a
    asl a
    asl a
    ora <zTemp00
    clc
    adc #$00
    rep #$20
.a16
    and #$00FF
    ora #$3D00
    sta <zTemp00
    sep #$20
.a8
    phx
    ldx <zTemp00
    lda StageVramBuffer,x
    plx
    ora #$00
    rts

; @original ScreenMapOfEntryB 6F:AA6A
; WHAT IT DOES: ScreenMapOfEntry, as the stage at 1081 has its own copy of it.
; HOW: The same body, running on into ScreenMapAtB.
; Entry, exit: as ScreenMapOfEntry.
ScreenMapOfEntryB:
.a8
.i8
    lda ScrollXHiScreen,x
    sta <zTemp00
    lda ScrollYHiScreen,x

; @original ScreenMapAtB 6F:AA72
; WHAT IT DOES: ScreenMapAt, as the stage at 1081 has it, run at $AA72.
; HOW: The same bytes as ScreenMapAt at another run address. 16-bit: as ScreenMapAt.
; Entry, exit: as ScreenMapAt.
ScreenMapAtB:
.a8
.i8
    asl a
    asl a
    asl a
    asl a
    ora <zTemp00
    clc
    adc #$00
    rep #$20
.a16
    and #$00FF
    ora #$3D00
    sta <zTemp00
    sep #$20
.a8
    phx
    ldx <zTemp00
    lda StageVramBuffer,x
    plx
    ora #$00
    rts

; @original ScrollXAddWrap 6F:A980
; WHAT IT DOES: Adds A to entry X of the scroll X the game wants, and moves its screen back by two plus the carry,
; wrapping within sixteen screens.
; HOW: The low byte is read and written; the level position's screen byte gets $FE and the carry, is masked to four bits,
; and goes to both ScrollXHiScreen and the high byte of ScrollX. The word is reached with Y doubled from X (SLOT2, YKEEP). 16-bit: the screen and the scroll's low byte are one word, added to $FE:amount (the carry chain) in one 16-bit add, masked $0FFF, stored to ScrollX; the high byte is also stored to ScrollXHiScreen (A, N, Z by xba; C and V are the add's). Also 16-bit: ScrollX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the amount, X the entry. Exit: A the screen written, N and Z from it, C and V from the add of $FE. X, Y kept.
ScrollXAddWrap:
.a8
.i8
    phy
    pha                         ; the amount
    txa
    asl a
    tay
    lda #$FE
    xba
    pla                         ; B:A the addend, $FE amount
    rep #$20
.a16
    pha
    sep #$20
.a8
    lda ScrollXHiScreen,x
    xba
    lda ScrollX,y               ; B:A the screen and the scroll's low byte
    rep #$20
.a16
    clc
    adc $01,s
    and #$0FFF
    sta ScrollX,y
    sep #$20
.a8
    ply
    ply
    ply                         ; Y as it was; C and V are the add's
    xba                         ; A the screen, N and Z from it
    sta ScrollXHiScreen,x
    rts

; @original BitmapBitShifted 6F:A878
; WHAT IT DOES: Looks up bit (Y and 7) of the bitmap's byte Y/8 and leaves it in the carry. The bitmap is read through
; the pointer in zTemp0C.
; HOW: The byte goes to zTemp0E and is shifted right (Y and 7) plus one times; the last bit out is the carry. X and Y are
; saved on the stack and put back.
; Entry: Y the bit number, zTemp0C the bitmap. Exit: A Y and 7; C the bit; N and Z from X; X and Y kept. Clobbers zTemp0E.
; The pointer in zTemp0C is made by SelectBlockTablesA (vram_update.s): its bank is the caller's data bank here.
; @db caller
BitmapBitShifted:
.a8
.i8
    phy
    tya
    lsr a
    lsr a
    lsr a
    and #$07
    tay
    XLD_IZY <zTemp0C
    sta <zTemp0E
    ply
    tya
    and #$07
    phx
    tax
    inx
@shift:
    lsr <zTemp0E
    dex
    bne @shift
    plx
    rts

; @original ScrollXPlusOffset 6F:A75C
; WHAT IT DOES: The scroll X of entry X plus an offset from a table of the overlay (word Y), as a point on the level: the
; low byte to zTemp02, the screen (kept to 4 bits) to zTemp03.
; HOW: The offset's low byte is added to ScrollXLo, and its high byte with the carry to ScrollXHiScreen. When the switch
; at $3EBA is set the low byte comes from the word before. The word is read with X doubled on the stack (LOADX_WORD_LO). 16-bit: PLACE_PLUS_OFFSET: the screen byte and the scroll's low byte, and the offset's two bytes, are made one word each (xba), added in one 16-bit add, masked $0FFF and stored to zTemp02-03 as a word; A the screen, N and Z by xba, C and V the add's.
; Entry: X the entry, Y the table index. Exit: A the screen, N and Z from it, C and V from its add. X and Y kept.
ScrollXPlusOffset:
.a8
.i8
    lda ScrollOffsetSwitch
    beq ScrollXPlusOffset_at0
    lda LayerPlaceOffsetsHi,y
    xba
    lda LayerPlaceOffsetsLoAlt,y
    bra ScrollXPlusOffset_at1
ScrollXPlusOffset_at0:
    lda LayerPlaceOffsetsHi,y
    xba
    lda LayerPlaceOffsetsLo,y
ScrollXPlusOffset_at1:
    PLACE_PLUS_OFFSET ScrollX, ScrollXHiScreen, zTemp02
    rts

; @original ScrollXPlusOffsetB 6F:AAEC
; WHAT IT DOES: ScrollXPlusOffset with the offsets of the stage at 1081.
; HOW: The body is ScrollXPlusOffset's; the table (the original's $AB0E, six bytes) is read from the disc. 16-bit: as ScrollXPlusOffset.
; Entry, exit: as ScrollXPlusOffset.
ScrollXPlusOffsetB:
.a8
.i8
    lda ScrollOffsetSwitch
    beq ScrollXPlusOffsetB_at0
    lda OffsetsB+4,y
    xba
    lda OffsetsB,y
    bra ScrollXPlusOffsetB_at1
ScrollXPlusOffsetB_at0:
    lda OffsetsB+4,y
    xba
    lda OffsetsB+2,y
ScrollXPlusOffsetB_at1:
    PLACE_PLUS_OFFSET ScrollX, ScrollXHiScreen, zTemp02
    rts

; @original ScrollXPlusOffsetC 6F:AAE5
; WHAT IT DOES: ScrollXPlusOffset with the offsets of the stage at 1291.
; HOW: The body is ScrollXPlusOffset's; the table (the original's $AB07, six bytes) is read from the disc. 16-bit: as ScrollXPlusOffset.
; Entry, exit: as ScrollXPlusOffset.
ScrollXPlusOffsetC:
.a8
.i8
    lda ScrollOffsetSwitch
    beq ScrollXPlusOffsetC_at0
    lda OffsetsC+4,y
    xba
    lda OffsetsC,y
    bra ScrollXPlusOffsetC_at1
ScrollXPlusOffsetC_at0:
    lda OffsetsC+4,y
    xba
    lda OffsetsC+2,y
ScrollXPlusOffsetC_at1:
    PLACE_PLUS_OFFSET ScrollX, ScrollXHiScreen, zTemp02
    rts

; @original ScrollYPlusOffset 6F:A892
; WHAT IT DOES: ScrollXPlusOffset along Y: ScrollYLo and ScrollYHiScreen plus the table's word, the result in zTemp06 and
; zTemp07.
; HOW: The body is ScrollXPlusOffset's; the table is at $A780 (LayerPlaceOffsetsLo). 16-bit: as ScrollXPlusOffset, to zTemp06-07.
; Entry, exit: as ScrollXPlusOffset.
ScrollYPlusOffset:
.a8
.i8
    lda ScrollOffsetSwitch
    beq ScrollYPlusOffset_at0
    lda LayerPlaceOffsetsHi,y
    xba
    lda LayerPlaceOffsetsLoAlt,y
    bra ScrollYPlusOffset_at1
ScrollYPlusOffset_at0:
    lda LayerPlaceOffsetsHi,y
    xba
    lda LayerPlaceOffsetsLo,y
ScrollYPlusOffset_at1:
    PLACE_PLUS_OFFSET ScrollY, ScrollYHiScreen, zTemp06
    rts

; @original ScrollYPlusOffsetB 6F:AC22
; WHAT IT DOES: ScrollYPlusOffset with the offsets of the stage at 1081.
; HOW: The body is ScrollXPlusOffset's; the table is the one of ScrollXPlusOffsetB. 16-bit: as ScrollXPlusOffset, to zTemp06-07.
; Entry, exit: as ScrollXPlusOffset.
ScrollYPlusOffsetB:
.a8
.i8
    lda ScrollOffsetSwitch
    beq ScrollYPlusOffsetB_at0
    lda OffsetsB+4,y
    xba
    lda OffsetsB,y
    bra ScrollYPlusOffsetB_at1
ScrollYPlusOffsetB_at0:
    lda OffsetsB+4,y
    xba
    lda OffsetsB+2,y
ScrollYPlusOffsetB_at1:
    PLACE_PLUS_OFFSET ScrollY, ScrollYHiScreen, zTemp06
    rts

; @original AdvanceScrollXB 6F:AA84
; WHAT IT DOES: AdvanceScrollX with the sign table of the stage at 1081 ($AAB7).
; HOW: AdvanceScrollX's body (ADVANCE_SCROLL).
; Entry, exit: as AdvanceScrollX.
AdvanceScrollXB:
.a8
.i8
    ADVANCE_SCROLL ScrollStepX, ScrollXFrac, ScrollX, ScrollXHiScreen, AdvanceScrollXBSteps
    rts

; @original AdvanceScrollXC 6F:AA7D
; WHAT IT DOES: AdvanceScrollX with the sign table of the stage at 1291 ($AAB0).
; HOW: AdvanceScrollX's body (ADVANCE_SCROLL).
; Entry, exit: as AdvanceScrollX.
AdvanceScrollXC:
.a8
.i8
    ADVANCE_SCROLL ScrollStepX, ScrollXFrac, ScrollX, ScrollXHiScreen, AdvanceScrollXCSigns
    rts

; @original AdvanceScrollY 6F:A729
; WHAT IT DOES: Moves entry X's scroll along Y by its step.
; HOW: AdvanceScrollX's body along Y (ADVANCE_SCROLL). The table at $A727 gives the sign extension.
; Entry, exit: as AdvanceScrollX.
AdvanceScrollY:
.a8
.i8
    ADVANCE_SCROLL ScrollStepY, ScrollYFrac, ScrollY, ScrollYHiScreen, AdvanceScrollYSteps
    rts

; @original AdvanceScrollYB 6F:AAB9
; WHAT IT DOES: AdvanceScrollY with the sign table of the stage at 1081 ($AAB7).
; HOW: AdvanceScrollX's body along Y (ADVANCE_SCROLL).
; Entry, exit: as AdvanceScrollX.
AdvanceScrollYB:
.a8
.i8
    ADVANCE_SCROLL ScrollStepY, ScrollYFrac, ScrollY, ScrollYHiScreen, AdvanceScrollXBSteps
    rts
