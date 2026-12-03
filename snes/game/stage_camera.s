; asm/rondo/system/stage_camera.s converted for the SA-1: the camera modes and the scroll helpers of the stage overlay at
; $A000 (bank 7) as the stage 0 copy holds them (disc sector 0255). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc, snes/game/slot.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export CameraStep, StageCameraModeDispatch, ScrollStepXHalfOf0To1, ScrollStepXHalfOf0, ScrollStepXHalf, CameraMode1B
.export CameraMode19, CameraMode17, CameraMode16, CameraMode15, CameraWaterWave, CameraMode14
.export CameraMode13, CameraMode12, CameraMode11, CameraMode10, CameraMode0F, CameraMode0D
.export CameraMode03, CameraMode1C, CameraMode04, CameraMode06, CameraMode07, ScrollYHeldByX
.export ScrollYAtTop, ScrollYSlideDown, ScrollYAtBottom, ScrollYSlideBy84, ScrollYSlideBy4, CameraMode1A
.export CameraMode00KeepY, CameraMode08, CameraMode1D, CameraMode0E, CameraMode09, CameraMode0C
.export CameraMode0B, CameraMode0A, CameraBandsBlocks, CameraBandsY, CameraParallaxSteps, CameraParallaxAdvance
.export CameraMode00Set, CameraMode00, CameraMode01, CameraMode02, ScreenMapAtEntry, ColumnDueLeft
.export ColumnDue
.import AdvanceScrollX, ClearScrollSpeeds, ScrollSpeedsFromBands, ScrollYFromLevelWord

.segment "CODE"
.a8
.i8

; XDBL_F: X doubled for a word array, the old X on the stack (XKEEP gives it back); A lost, every other flag kept.
.macro XDBL_F
    phx
    php
    txa
    asl a
    tax
    plp
.endmacro

; XYKEEP: X and Y back from the stack (X pushed first, then Y); A and every flag kept.
.macro XYKEEP
    php
    pha
    lda 4,s
    tax
    lda 3,s
    tay
    lda 2,s
    sta 4,s
    lda 1,s
    sta 3,s
    pla
    plp
    pla
    plp
.endmacro

; @original CameraStep 6F:A08D
; WHAT IT DOES: The camera's frame: the layers' speeds cleared, the section's camera mode run, the speeds taken from
; the bands, and in the camera modes 4, 5, 7, 9, $0D, $13, $15, $16 and $1C the player moved against the scroll
; along Y.
; HOW: ClearScrollSpeeds, StageCameraModeDispatch, ScrollSpeedsFromBands, a CMP chain on CameraMode read once; the speed's negative sign extended to 16 bits and added to the player's Y as one word add (C and V are the add's; A reloaded as the Y high byte by XBA for N and Z).
; Entry: nothing. Exit: another mode: A CameraMode, N, Z and C from the last compare, X, Y and V as the calls left
; them; moving: A the player's Y high byte, N, Z, C and V from its add, Y the negated speed.
CameraStep:
    .a8
    .i8
    CALL ClearScrollSpeeds
    jsr StageCameraModeDispatch
    CALL ScrollSpeedsFromBands
    lda CameraMode
    cmp #$04
    beq @at0
    cmp #$05
    beq @at0
    cmp #$07
    beq @at0
    cmp #$09
    beq @at0
    cmp #$0D
    beq @at0
    cmp #$13
    beq @at0
    cmp #$15
    beq @at0
    cmp #$16
    beq @at0
    cmp #$1C
    beq @at0
    rts
@at0:
    lda ScrollSpeedY
    eor #$FF
    inc a
    tay                         ; Y the negated speed
    rep #$20
    .a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080                  ; the negated speed, sign extended to 16 bits
    clc
    adc OBJ_Y
    sta OBJ_Y                   ; the player's Y moved against the scroll: one word add (C, V identical)
    sep #$20
    .a8
    xba                         ; A the player's Y high byte, N and Z from it, as the original
    rts

; @original StageCameraModeDispatch 6F:A0DB
; WHAT IT DOES: Runs the section's camera mode; a mode of $80 or more does nothing.
; HOW: CameraMode doubled; the bit out of the double returns; else TAX and the jump through CameraModes.
; Entry: nothing. Exit, mode $80 up: A the mode doubled, N and Z from it, C 1; else as the mode leaves them, entered
; with A and X the mode doubled, C 0.
StageCameraModeDispatch:
    .a8
    .i8
    lda CameraMode
    asl a
    bcc @at0
    rts
@at0:
    tax
    jmp (CameraModes,x)


; The camera modes' handlers by CameraMode, as the disc's table at $A0E6 holds them (gamedata.py checks its words); every
; mode is in this file now, so the words are the routines' own addresses.
CameraModes:
    .addr CameraMode00, CameraMode01, CameraMode02, CameraMode03, CameraMode04
    .addr CameraMode04, CameraMode06, CameraMode07, CameraMode08, CameraMode09
    .addr CameraMode0A, CameraMode0B, CameraMode0C, CameraMode0D, CameraMode0E
    .addr CameraMode0F, CameraMode10, CameraMode11, CameraMode12, CameraMode13
    .addr CameraMode14, CameraMode15, CameraMode16, CameraMode17, CameraMode01
    .addr CameraMode19, CameraMode1A, CameraMode1B, CameraMode1C, CameraMode1D

; @original ScrollStepXHalfOf0To1 6F:A12F
; WHAT IT DOES: Sets entry 1's step along X to half entry 0's.
; HOW: LDY #1, then ScrollStepXHalfOf0 by running into it.
; Entry: nothing. Exit: as ScrollStepXHalf, X 0, Y 1.
ScrollStepXHalfOf0To1:
    .a8
    .i8
    ldy #$01

; @original ScrollStepXHalfOf0 6F:A131
; WHAT IT DOES: Sets entry Y's step along X to half entry 0's.
; HOW: CLX, then ScrollStepXHalf by running into it.
; Entry: Y the entry set. Exit: as ScrollStepXHalf, X 0.
ScrollStepXHalfOf0:
    .a8
    .i8
    ldx #$00

; @original ScrollStepXHalf 6F:A132
; WHAT IT DOES: Sets entry Y's step along X to half entry X's, its sign kept.
; HOW: Sets entry Y's step along X to half entry X's, its sign kept: one 16-bit arithmetic shift right of the word (cmp #$8000 / ror), the steps doubled in X and Y; N and Z set again from the low byte written (C is the bit shifted out). X and Y are put back with their flags (XYKEEP).
; Entry: X the entry halved, Y the one set. Exit: A the low byte written, N and Z from it, C its bit shifted out. X, Y
; and V kept.
ScrollStepXHalf:
    .a8
    .i8
    phx
    phy
    txa
    asl a
    tax                         ; X and Y doubled: the steps are words here
    tya
    asl a
    tay
    rep #$20
    .a16
    lda ScrollStepX,x
    cmp #$8000                  ; C the sign: an arithmetic shift right of the whole word
    ror a
    sta ScrollStepX,y
    sep #$20
    .a8
    ora #$00                    ; N and Z from the low byte written, as the original (C the bit shifted out)
    XYKEEP
    rts

; @original CameraMode1B 6F:A145
; WHAT IT DOES: Camera mode $1B: camera mode 0 with columns of eight blocks at scroll Y 0; entry 1 at scroll Y $BF
; with an X step of -$40, moved.
; HOW: CameraMode00Set; STZ ScrollYLo; the stores; the tail JMP to AdvanceScrollX with X 1. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: as AdvanceScrollX of entry 1, X 1.
CameraMode1B:
    .a8
    .i8
    lda #$08
    ldy #$00
    jsr CameraMode00Set
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    lda #$BF
    sta ScrollY+2
    rep #$20
    .a16
    lda #$FFC0
    sta ScrollStepX+2           ; entry 1's X step -$40, one word
    sep #$20
    .a8
    ldx #$01
    JUMP AdvanceScrollX

; @original CameraMode19 6F:A167
; WHAT IT DOES: Camera mode $19: camera mode 0 with three blocks a column at scroll Y $40; entries 4, 5 and 6's X steps are entries 1, 2 and 3's less $40, $20 and $10; entries 1 and 2 are moved with six blocks a column at their own scroll Y and their columns drawn; then entries 3 to 6 move.
; HOW: CameraMode00, ScrollStepXHalfOf0To1, the subtracts with the borrow into the high bytes, ScrollStepXHalf, AdvanceScrollX and ColumnDue, the last AdvanceScrollX by a tail JMP. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: as AdvanceScrollX of entry 6, X 6.
CameraMode19:
    .a8
    .i8
    lda #$03
    sta ScrollColumnBlocks
    lda #$40
    sta ScrollY
    jsr CameraMode00
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To1
    rep #$20
    .a16
    lda ScrollStepX+2
    sec
    sbc #$0040
    sta ScrollStepX+8
    sep #$20
    .a8
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf
    rep #$20
    .a16
    lda ScrollStepX+4
    sec
    sbc #$0020
    sta ScrollStepX+10
    sep #$20
    .a8
    ldx #$02
    ldy #$03
    jsr ScrollStepXHalf
    rep #$20
    .a16
    lda ScrollStepX+6
    sec
    sbc #$0010
    sta ScrollStepX+12
    sep #$20
    .a8
    lda #$06
    sta ScrollColumnBlocks+1
    lda #$C0
    sta ScrollY+2
    ldx #$01
    CALL AdvanceScrollX
    jsr ColumnDue
    stz ScrollY+2
    lda #$06
    sta ScrollColumnBlocks+2
    lda #$A0
    sta ScrollY+4
    ldx #$02
    CALL AdvanceScrollX
    jsr ColumnDue
    stz ScrollY+4
    ldx #$03
    CALL AdvanceScrollX
    inx
    CALL AdvanceScrollX
    inx
    CALL AdvanceScrollX
    inx
    JUMP AdvanceScrollX

; @original CameraMode17 6F:A1FB
; WHAT IT DOES: Camera mode $17: entry 0 moves along both axes with the column and the row it crosses drawn, and ScrollYOffset takes its scroll Y.
; HOW: AdvanceScrollX, ColumnDue, AdvanceScrollY, RowDueAt with the registers AdvanceScrollY leaves.
; Entry: nothing. Exit: A ScrollYLo, N and Z from it; X 0, the rest as RowDueAt left them.
CameraMode17:
    .a8
    .i8
    ldx #$00
    CALL AdvanceScrollX
    jsr ColumnDue
    ldx #$00
    CALL AdvanceScrollY
    CALL RowDueAt
    lda ScrollY
    sta ScrollYOffset
    rts

; @original CameraMode16 6F:A210
; WHAT IT DOES: Camera mode $16: entry 2's screen from entry 0's, its low byte crept along every fourth wave count, then camera mode $15.
; HOW: TST of zWaveCounter (V from its bit 6), the INC and AND of entry 2's ScrollXLo; running into CameraMode15.
; Entry: nothing. Exit: as CameraMode15.
CameraMode16:
    .a8
    .i8
    lda ScrollX+1
    sta ScrollX+5
    TST_KEEP $03, <zWaveCounter
    bne CameraMode15
    lda ScrollX+4
    inc a
    and #$3F
    sta ScrollX+4

; @original CameraMode15 6F:A224
; WHAT IT DOES: Camera mode $15: the water wave, camera mode 0 at scroll Y 0, the scroll Y from the level word, and entry 0's screen row rounded up to an even one.
; HOW: CameraWaterWave, STZs, CameraMode00, ScrollYFromLevelWord, INC and AND of ScrollYHiScreen. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: A the screen row written, N and Z from it; C, V and Y as ScrollYFromLevelWord and the calls left them.
CameraMode15:
    .a8
    .i8
    jsr CameraWaterWave
    rep #$20
    .a16
    stz ScrollY
    sep #$20
    .a8
    jsr CameraMode00
    CALL ScrollYFromLevelWord
    lda ScrollYHiScreen
    inc a
    and #$FE
    sta ScrollYHiScreen
    rts

; @original CameraWaterWave 6F:A23D
; WHAT IT DOES: Moves the water line the game wants on a wave: $0C00 scaled by the sine of the wave phase less $40, its high byte plus $0C into the word at RasterWaterWanted, and the phase counted on.
; HOW: zTemp00-01 the value $0C00 (one word store), ScaleBySine with the phase plus $C0, zProduct2 sign extended to 16 bits plus $0C into the word at RasterWaterWanted (one word add and store), the phase's add.
; Entry: nothing. Exit: A the new phase, N, Z, C and V from its add; Y as ScaleBySine left it (0). X kept.
CameraWaterWave:
    .a8
    .i8
    rep #$20
    .a16
    lda #$0C00
    sta <zTemp00                ; the value $0C00, one word
    sep #$20
    .a8
    lda CameraWavePhase
    clc
    adc #$C0
    CALL VecScaleBySine
    lda <zPlaneRowsLeft
    rep #$20
    .a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080                  ; the product's high byte, sign extended to 16 bits
    clc
    adc #$000C
    sta RasterWaterWanted       ; the water line wanted (RasterWaterWanted-LevelYHi), one word
    sep #$20
    .a8
    lda #$01
    clc
    adc CameraWavePhase
    sta CameraWavePhase
    rts

; @original CameraMode14 6F:A26F
; WHAT IT DOES: Camera mode $14: camera mode 0 with columns of eight blocks at scroll Y 0, entry 4's scroll Y high 1,
; then the parallax steps.
; HOW: CameraMode00Set; STZ ScrollYLo; the stores; the tail JMP to CameraParallaxSteps.
; Entry: nothing. Exit: as CameraParallaxSteps.
CameraMode14:
    .a8
    .i8
    lda #$08
    ldy #$00
    jsr CameraMode00Set
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    lda #$01
    sta ScrollY+9
    jmp CameraParallaxSteps

; @original CameraMode13 6F:A285
; WHAT IT DOES: Camera mode $13: the parallax steps of entries 3 to 5 halved from entry 0's, entries 2 and 1 the sums of their pairs, entry 1's plus $10; camera mode 0 with three blocks a column at scroll Y $A0, entry 2 moved and drawn, the scroll Y from the level word, and entry 1 moved.
; HOW: ScrollStepXHalfOf0 and ScrollStepXHalf, two-byte adds, CameraMode00Set, AdvanceScrollX, ColumnDue, ScrollYFromLevelWord, the tail JMP. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: as AdvanceScrollX of entry 1, X 1.
CameraMode13:
    .a8
    .i8
    ldy #$03
    jsr ScrollStepXHalfOf0
    ldx #$03
    ldy #$04
    jsr ScrollStepXHalf
    ldx #$04
    ldy #$05
    jsr ScrollStepXHalf
    rep #$20
    .a16
    lda ScrollStepX+8
    clc
    adc ScrollStepX+10
    sta ScrollStepX+4
    lda ScrollStepX+6
    clc
    adc ScrollStepX+10
    sta ScrollStepX+2
    clc
    adc #$0010
    sta ScrollStepX+2           ; entry 1's step plus $10
    sep #$20
    .a8
    lda #$03
    ldy #$A0
    jsr CameraMode00Set
    ldx #$02
    lda #$05
    sta ScrollColumnBlocks+2
    CALL AdvanceScrollX
    jsr ColumnDue
    CALL ScrollYFromLevelWord
    lda #$01
    sta ScrollY+1
    lda ScrollY
    sta ScrollY+4
    ldx #$01
    JUMP AdvanceScrollX

; @original CameraMode12 6F:A2F5
; WHAT IT DOES: Camera mode $12: entries 3 and 4's steps from entries 0 and 6's, entry 4 with 6's added again, entry 6 stopped; entry 1 half of 0 and entries 5 and 2 halves again; camera mode 0 at its own rows, then entries 3, 1, 4 and 2 moved with their columns.
; HOW: Two-byte adds, ScrollStepXHalfOf0To1 and ScrollStepXHalf, CameraMode00Set, AdvanceScrollX and ColumnDue, the last by a tail JMP. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: as ColumnDue of entry 2.
CameraMode12:
    .a8
    .i8
    rep #$20
    .a16
    lda ScrollStepX
    clc
    adc ScrollStepX+12
    sta ScrollStepX+6
    sta ScrollStepX+8
    clc
    adc ScrollStepX+12
    sta ScrollStepX+8           ; entry 4's step: entry 6's added again
    stz ScrollStepX+12          ; entry 6 stopped
    sep #$20
    .a8
    jsr ScrollStepXHalfOf0To1
    rep #$20
    .a16
    lda #$013F
    sta ScrollY+2               ; entry 1's scroll Y, one word
    sep #$20
    .a8
    ldx #$01
    ldy #$05
    jsr ScrollStepXHalf
    ldx #$05
    ldy #$02
    jsr ScrollStepXHalf
    rep #$20
    .a16
    lda ScrollStepX+10
    clc
    adc ScrollStepX+4
    sta ScrollStepX+4
    sep #$20
    .a8
    lda #$02
    ldy #$C0
    jsr CameraMode00Set
    ldx #$03
    lda #$04
    sta ScrollColumnBlocks+3
    lda #$40
    sta ScrollY+6
    CALL AdvanceScrollX
    jsr ColumnDue
    lda #$47
    sta ScrollY+6
    ldx #$01
    CALL AdvanceScrollX
    ldx #$04
    CALL AdvanceScrollX
    ldx #$02
    lda #$02
    sta ScrollColumnBlocks+2
    stz ScrollY
    CALL AdvanceScrollX
    jmp ColumnDue

; @original CameraMode11 6F:A38D
; WHAT IT DOES: Camera mode $11: entry 0 moves along X, then the parallax steps.
; HOW: AdvanceScrollX of entry 0, the tail JMP to CameraParallaxSteps.
; Entry: nothing. Exit: as CameraParallaxSteps.
CameraMode11:
    .a8
    .i8
    ldx #$00
    CALL AdvanceScrollX
    jmp CameraParallaxSteps

; @original CameraMode10 6F:A394
; WHAT IT DOES: Camera mode $10: camera mode 0 with eight blocks a column at scroll Y 0; entry 1 half of 0, entries 4, 2, 5, 3 and 6 set, then the parallax entries moved.
; HOW: CameraMode00Set, ScrollStepXHalfOf0To1 and ScrollStepXHalf with the low bytes of entries 4 to 6 stored between, the tail JMP to CameraParallaxAdvance.
; Entry: nothing. Exit: as CameraParallaxAdvance.
CameraMode10:
    .a8
    .i8
    lda #$08
    ldy #$00
    jsr CameraMode00Set
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To1
    lda #$80
    sta ScrollStepX+8
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf
    lda #$40
    sta ScrollStepX+10
    ldx #$02
    ldy #$03
    jsr ScrollStepXHalf
    lda #$20
    sta ScrollStepX+12
    jmp CameraParallaxAdvance

; @original CameraMode0F 6F:A3C5
; WHAT IT DOES: Camera mode $0F: as mode $0D, then entry 2's X step low $40 and the high steps of entries 3 to 6 1, 4,
; 8 and $0A, and the parallax entries moved.
; HOW: AdvanceScrollX, ScrollYFromLevelWord, STZ ScrollYOffset, five stores, the tail JMP to CameraParallaxAdvance.
; Entry: nothing. Exit: as CameraParallaxAdvance.
CameraMode0F:
    .a8
    .i8
    CLX_KEEP
    CALL AdvanceScrollX
    CALL ScrollYFromLevelWord
    stz ScrollYOffset
    lda #$40
    sta ScrollStepX+4
    lda #$01
    sta ScrollStepX+7
    lda #$04
    sta ScrollStepX+9
    lda #$08
    sta ScrollStepX+11
    lda #$0A
    sta ScrollStepX+13
    jmp CameraParallaxAdvance

; @original CameraMode0D 6F:A3EB
; WHAT IT DOES: Camera mode $0D: entry 0 moves along X, its scroll Y comes from the level word, and the fixed Y offset
; is cleared.
; HOW: AdvanceScrollX of entry 0, ScrollYFromLevelWord, STZ ScrollYOffset.
; Entry: nothing. Exit: A the level word's high byte, N and Z from it, X 0, Y the step's sign, C and V from the X add.
CameraMode0D:
    .a8
    .i8
    ldx #$00
    CALL AdvanceScrollX
    CALL ScrollYFromLevelWord
    stz ScrollYOffset
    rts

; @original CameraMode03 6F:A3F6
; WHAT IT DOES: Camera mode 3: camera mode 0 with one block a column at scroll Y $C0; entry 3 half of 0 and entry 4 of 3, entry 2 their sum, entry 2 moved and drawn; entry 1 at half entry 0's scroll X, row $100, and ScrollYOffset cleared.
; HOW: CameraMode00Set, the halves, a two-byte add (one 16-bit add), AdvanceScrollX, ColumnDue, then one 16-bit LSR of entry 0's scroll X into entry 1 and the word $0100 into its scroll Y.
; Entry: nothing. Exit: A 1, N and Z from it, C ScrollXLo's bit 0; X, Y and V as the calls left them.
CameraMode03:
    .a8
    .i8
    lda #$01
    ldy #$C0
    jsr CameraMode00Set
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    ldy #$03
    jsr ScrollStepXHalfOf0
    ldx #$03
    ldy #$04
    jsr ScrollStepXHalf
    rep #$20
    .a16
    lda ScrollStepX+6
    clc
    adc ScrollStepX+8
    sta ScrollStepX+4
    sep #$20
    .a8
    lda #$06
    sta ScrollColumnBlocks+2
    ldx #$02
    CALL AdvanceScrollX
    jsr ColumnDue
    rep #$20
    .a16
    lda ScrollX
    lsr a
    sta ScrollX+2               ; entry 1's scroll X half entry 0's: one 16-bit shift right (C the bit shifted out)
    lda #$0100
    sta ScrollY+2               ; entry 1's scroll Y, one word
    sep #$20
    .a8
    xba                         ; A 1, as the original's last load
    stz ScrollYOffset
    rts

; @original CameraMode1C 6F:A44B
; WHAT IT DOES: Camera mode $1C: camera mode 0 at scroll Y $100, the scroll Y from the level word when it is not zero, and ScrollYOffset 1.
; HOW: STZ and store of the scroll Y, CameraMode00, ORA of the word's two bytes, ScrollYFromLevelWord.
; Entry: nothing. Exit: A 1, N and Z from it; X, Y, C and V as the calls left them.
CameraMode1C:
    .a8
    .i8
    rep #$20
    .a16
    lda #$0100
    sta ScrollY                 ; entry 0's scroll Y $0100, one word
    sep #$20
    .a8
    jsr CameraMode00
    rep #$20
    .a16
    lda RasterWaterWanted       ; the level's Y word: zero?
    sep #$20
    .a8
    beq CameraMode1C_at0
    CALL ScrollYFromLevelWord
CameraMode1C_at0:
    lda #$01
    sta ScrollYOffset
    rts

; @original CameraMode04 6F:A467
; WHAT IT DOES: Camera modes 4 and 5: camera mode 0 at scroll Y 0, then the scroll Y from the level word and ScrollYOffset cleared.
; HOW: Two STZs, CameraMode00, ScrollYFromLevelWord, STZ. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: A the level word's high byte, N and Z from it; X, Y, C and V as the calls left them.
CameraMode04:
    .a8
    .i8
    rep #$20
    .a16
    stz ScrollY
    sep #$20
    .a8
    jsr CameraMode00
    CALL ScrollYFromLevelWord
    stz ScrollYOffset
    rts

; @original CameraMode06 6F:A477
; WHAT IT DOES: Camera mode 6: band 1's scroll X from entry 1's, camera mode 0, then entry 1 at half entry 0's scroll X and ScrollYOffset cleared.
; HOW: A copy to ScrollBgxLo+1 (a low byte), CameraMode00, one 16-bit LSR of entry 0's scroll X into entry 1 (N and Z set again from the low byte written).
; Entry: nothing. Exit: A the low byte written, N and Z from it, C ScrollXLo's bit 0; X, Y and V as CameraMode00 left them.
CameraMode06:
    .a8
    .i8
    lda ScrollX+2
    sta ScrollBgx+2
    jsr CameraMode00
    rep #$20
    .a16
    lda ScrollX
    lsr a
    sta ScrollX+2               ; entry 1's scroll X half entry 0's: one 16-bit shift right (C the bit shifted out)
    sep #$20
    .a8
    ora #$00                    ; A the low byte written, N and Z from it
    stz ScrollYOffset
    rts

; @original CameraMode07 6F:A492
; WHAT IT DOES: Camera mode 7: camera mode 0 with the scroll Y kept, then the scroll Y by the screen entry 0 is on: below 3 at the top, 3 held until past $F8, 4 plus 4, 5 plus $84, 6 at the bottom, else ScrollYOffset takes it.
; HOW: As CameraMode00KeepY inline; CPYs of ScrollXHiScreen in A in turn; the branches into the shared pieces. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: as the piece it goes to; past screen 6 A the scroll Y, N and Z from it, C from the compare with 6.
CameraMode07:
    .a8
    .i8
    rep #$20
    .a16
    lda ScrollY
    pha                         ; entry 0's scroll Y word kept
    sep #$20
    .a8
    lda ScrollYHiScreen
    pha
    jsr CameraMode00
    pla
    sta ScrollYHiScreen
    rep #$20
    .a16
    pla
    sta ScrollY
    sep #$20
    .a8
    ora #$00                    ; A the low byte, N and Z from it, as the original
    lda ScrollXHiScreen
    cmp #$03
    beq ScrollYHeldByX
    bcc ScrollYAtTop
    cmp #$04
    beq ScrollYSlideBy4
    cmp #$05
    beq ScrollYSlideBy84
    cmp #$06
    beq ScrollYAtBottom
    lda ScrollY
    sta ScrollYOffset
    rts

; @original ScrollYHeldByX 6F:A4C9
; WHAT IT DOES: Holds the scroll Y at the top until entry 0's scroll X passes $F8, past which it slides down (ScrollYSlideDown).
; HOW: CMP #$F8 of ScrollXLo; the BCS, else running into ScrollYAtTop.
; Entry: nothing. Exit: as the routine it goes to; entered with C from the compare.
ScrollYHeldByX:
    .a8
    .i8
    lda ScrollX
    cmp #$F8
    bcs ScrollYSlideDown

; @original ScrollYAtTop 6F:A4D0
; WHAT IT DOES: The scroll Y and its screen cleared, with ScrollYOffset.
; HOW: Four STZs. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: every register and flag kept.
ScrollYAtTop:
    .a8
    .i8
    rep #$20
    .a16
    stz ScrollY                 ; the scroll Y word cleared
    sep #$20
    .a8
    stz ScrollYOffset
    stz ScrollYHiScreen
    rts

; @original ScrollYSlideDown 6F:A4DD
; WHAT IT DOES: The scroll Y half of entry 0's scroll X past $F8, ScrollYOffset the same, on the top screen.
; HOW: SEC, SBC #$F8, LSR into ScrollYLo and ScrollYOffset. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: A entry 0's scroll X. Exit: A the scroll Y, N and Z from it, C bit 0 of the difference, V from the subtract. X and Y kept. Entered with A the scroll X.
ScrollYSlideDown:
    .a8
    .i8
    sec
    sbc #$F8
    lsr a
    sta ScrollYOffset
    rep #$20
    .a16
    and #$00FF
    sta ScrollY                 ; the scroll Y word: the byte, high byte 0 (N is 0 either way, Z the byte's)
    sep #$20
    .a8
    stz ScrollYHiScreen
    rts

; @original ScrollYAtBottom 6F:A4EE
; WHAT IT DOES: The scroll Y $100 (screen row 1) with ScrollYOffset cleared.
; HOW: Stores of 1, STZs. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: A 1, N and Z from it; X, Y, C and V kept.
ScrollYAtBottom:
    .a8
    .i8
    rep #$20
    .a16
    lda #$0100
    sta ScrollY                 ; the scroll Y $0100, one word
    sep #$20
    .a8
    lda #$01
    sta ScrollYHiScreen
    stz ScrollYOffset
    rts

; @original ScrollYSlideBy84 6F:A4FD
; WHAT IT DOES: The scroll Y half of entry 0's scroll X plus $84, at the bottom (ScrollYAtBottom) past $F8.
; HOW: CMP #$F8; the BCS to ScrollYAtBottom; LSR, CLC, ADC #$84. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: past $F8 as ScrollYAtBottom; else A the scroll Y, N, Z, C and V from the add. X and Y kept.
ScrollYSlideBy84:
    .a8
    .i8
    lda ScrollX
    cmp #$F8
    bcs ScrollYAtBottom
    lsr a
    clc
    adc #$84
    sta ScrollYOffset
    php                         ; N, Z, C, V of the add are exit values
    rep #$20
    .a16
    and #$00FF
    sta ScrollY                 ; the scroll Y word: the byte, high byte 0
    sep #$20
    .a8
    plp
    stz ScrollYHiScreen
    rts

; @original ScrollYSlideBy4 6F:A515
; WHAT IT DOES: The scroll Y half of entry 0's scroll X plus 4, on the top screen.
; HOW: LSR, CLC, ADC #4. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: A the scroll Y, N, Z, C and V from the add. X and Y kept.
ScrollYSlideBy4:
    .a8
    .i8
    lda ScrollX
    lsr a
    clc
    adc #$04
    sta ScrollYOffset
    php                         ; N, Z, C, V of the add are exit values
    rep #$20
    .a16
    and #$00FF
    sta ScrollY                 ; the scroll Y word: the byte, high byte 0
    sep #$20
    .a8
    plp
    stz ScrollYHiScreen
    rts

; @original CameraMode1A 6F:A529
; WHAT IT DOES: Camera mode $1A: as mode 7 with the screens four further along.
; HOW: CameraMode00KeepY, then the compares with 7 to $0A.
; Entry: nothing. Exit: as the piece it goes to; past screen $0A A the scroll Y, N and Z from it.
CameraMode1A:
    .a8
    .i8
    jsr CameraMode00KeepY
    lda ScrollXHiScreen
    cmp #$07
    bne CameraMode1A_at0
    jmp ScrollYHeldByX
CameraMode1A_at0:
    bcc ScrollYAtTop
    cmp #$08
    beq ScrollYSlideBy4
    cmp #$09
    beq ScrollYSlideBy84
    cmp #$0A
    beq ScrollYAtBottom
    lda ScrollY
    sta ScrollYOffset
    rts

; @original CameraMode00KeepY 6F:A54A
; WHAT IT DOES: Camera mode 0 with entry 0's scroll Y and screen row kept as they were.
; HOW: ScrollY (a word) and ScrollYHiScreen of entry 0 pushed, CameraMode00, pulled back in turn (the word by one 16-bit push and pull; N and Z set again from the low byte).
; Entry: nothing. Exit: A entry 0's ScrollYLo, N and Z from it; X, Y, C and V as CameraMode00 left them.
CameraMode00KeepY:
    .a8
    .i8
    rep #$20
    .a16
    lda ScrollY
    pha                         ; entry 0's scroll Y word kept
    sep #$20
    .a8
    lda ScrollYHiScreen
    pha
    jsr CameraMode00
    pla
    sta ScrollYHiScreen
    rep #$20
    .a16
    pla
    sta ScrollY
    sep #$20
    .a8
    ora #$00                    ; A the low byte, N and Z from it, as the original
    rts

; @original CameraMode08 6F:A566
; WHAT IT DOES: Camera mode 8: camera mode 0 with eight blocks a column at scroll Y 0; entry 1 at row $200 and half of entry 0's scroll X, with its step the distance to there, moved and drawn.
; HOW: CameraMode00Set, the row stores, ScrollXLo into the step's high byte, ROR from the screen's bit 0, SBC of entry 1's scroll X. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: as ColumnDue of entry 1; ScrollYOffset cleared.
CameraMode08:
    .a8
    .i8
    lda #$08
    ldy #$00
    jsr CameraMode00Set
    lda #$02
    sta ScrollYHiScreen+1
    stz ScrollY+3
    lda #$10
    sta ScrollColumnBlocks
    lda ScrollXHiScreen
    lsr a
    lda ScrollX
    ror a                       ; entry 0's scroll X halved, the screen's bit 0 shifted in
    sec
    sbc ScrollX+2               ; less entry 1's low byte: the step's high byte
    rep #$20
    .a16
    and #$00FF
    xba
    sta ScrollStepX+2           ; entry 1's X step: that byte as the high byte, low byte 0 (one word)
    sep #$20
    .a8
    lda #$04
    sta ScrollColumnBlocks+1
    ldx #$01
    CALL AdvanceScrollX
    jsr ColumnDue
    stz ScrollYOffset
    rts

; @original CameraMode1D 6F:A5A4
; WHAT IT DOES: Camera mode $1D: camera mode 0 with eight blocks a column at scroll Y 0, then entry 1 at half entry 0's scroll X, its screen one past the half.
; HOW: Stores, CameraMode00, INC, LSR, INC of ScrollXHiScreen and ROR of ScrollXLo. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: A the low byte written, N and Z from it, C ScrollXLo's bit 0; X, Y and V as CameraMode00 left them.
CameraMode1D:
    .a8
    .i8
    lda #$08
    sta ScrollColumnBlocks
    lda #$00
    sta ScrollY
    jsr CameraMode00
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    lda ScrollXHiScreen
    inc a
    lsr a
    inc a
    xba                         ; the high byte kept in B while the low byte is made
    lda ScrollX
    ror a                       ; C the bit shifted out of the screen byte
    rep #$20
    .a16
    sta ScrollX+2               ; entry 1's scroll X: the two bytes as one word
    sep #$20
    .a8
    rts

; @original CameraMode0E 6F:A5C9
; WHAT IT DOES: Camera mode $0E: camera mode 0 with eight blocks a column at scroll Y 0; entry 1 at row $100, half entry 0's speed, moved and drawn.
; HOW: CameraMode00Set, the rows, ScrollStepXHalfOf0To1, AdvanceScrollX, ColumnDue.
; Entry: nothing. Exit: as ColumnDue of entry 1; ScrollYOffset cleared.
CameraMode0E:
    .a8
    .i8
    lda #$08
    ldy #$00
    jsr CameraMode00Set
    lda #$01
    sta ScrollYHiScreen+1
    sta ScrollY+3
    lda #$10
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To1
    lda #$05
    sta ScrollColumnBlocks+1
    ldx #$01
    CALL AdvanceScrollX
    jsr ColumnDue
    stz ScrollYOffset
    rts

; @original CameraMode09 6F:A5F0
; WHAT IT DOES: Camera mode 9: camera mode 0 with eight blocks a column at scroll Y 0; entry 2 a quarter of entry 0's speed, entries 1 and 2 at row $100 and moved, the scroll Y from the level word.
; HOW: CameraMode00Set, ScrollStepXHalf twice, AdvanceScrollX of 1 and 2 (INX between), ScrollYFromLevelWord.
; Entry: nothing. Exit: A the level word's high byte, N and Z from it; X 2, Y, C and V as the calls left them.
CameraMode09:
    .a8
    .i8
    lda #$08
    ldy #$00
    jsr CameraMode00Set
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks
    jsr ScrollStepXHalfOf0To1
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf
    stz ScrollY+1
    lda #$01
    sta ScrollY+3
    sta ScrollY+5
    ldx #$01
    CALL AdvanceScrollX
    inx
    CALL AdvanceScrollX
    CALL ScrollYFromLevelWord
    stz ScrollYOffset
    rts

; @original CameraMode0C 6F:A623
; WHAT IT DOES: Camera mode $0C: entry 0 in columns of eight blocks at scroll Y 0, then the parallax.
; HOW: STA ScrollColumnBlocks of 8, CLA (no flags), BRA into CameraBandsY.
; Entry: nothing. Exit: as CameraBandsY.
CameraMode0C:
    .a8
    .i8
    lda #$08
    sta ScrollColumnBlocks
    CLA_KEEP
    bra CameraBandsY

; @original CameraMode0B 6F:A62B
; WHAT IT DOES: Camera mode $0B: as mode $0A with columns of four blocks.
; HOW: LDA #4, BRA into CameraBandsBlocks.
; Entry: nothing. Exit: as CameraBandsY.
CameraMode0B:
    .a8
    .i8
    lda #$04
    bra CameraBandsBlocks

; @original CameraMode0A 6F:A62F
; WHAT IT DOES: Camera mode $0A: entry 0 in columns of three blocks at scroll Y $60, then the parallax.
; HOW: LDA #3, running into CameraBandsBlocks.
; Entry: nothing. Exit: as CameraBandsY.
CameraMode0A:
    .a8
    .i8
    lda #$03

; @original CameraBandsBlocks 6F:A631
; WHAT IT DOES: Entry 0's column blocks set, then CameraBandsY with scroll Y $60.
; HOW: STA ScrollColumnBlocks, LDA #$60, running into CameraBandsY.
; Entry: A the blocks. Exit: as CameraBandsY.
CameraBandsBlocks:
    .a8
    .i8
    sta ScrollColumnBlocks
    lda #$60

; @original CameraBandsY 6F:A636
; WHAT IT DOES: Camera mode 0 run with entry 0's scroll Y set for it, then cleared, entry 0's column blocks 8, and the
; parallax steps.
; HOW: STA ScrollYLo; CameraMode00; STZ ScrollYLo; then CameraParallaxSteps by running into it.
; Entry: A the scroll Y's low byte. Exit: as CameraParallaxSteps.
CameraBandsY:
    .a8
    .i8
    sta ScrollY
    jsr CameraMode00
    stz ScrollY
    lda #$08
    sta ScrollColumnBlocks

; @original CameraParallaxSteps 6F:A644
; WHAT IT DOES: Sets the parallax steps from entry 0's: entries 1, 2 and 3 each half the one before, entries 4, 5 and 6
; entries 1, 2 and 3 plus $40, $20 and $10 in the low byte; then moves them all.
; HOW: ScrollStepXHalfOf0To1, the adds with CLA, ADC of the high bytes, ScrollStepXHalf twice; CameraParallaxAdvance by
; running into it. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: as CameraParallaxAdvance.
CameraParallaxSteps:
    .a8
    .i8
    jsr ScrollStepXHalfOf0To1
    rep #$20
    .a16
    lda ScrollStepX+2
    clc
    adc #$0040
    sta ScrollStepX+8
    sep #$20
    .a8
    ldx #$01
    ldy #$02
    jsr ScrollStepXHalf
    rep #$20
    .a16
    lda ScrollStepX+4
    clc
    adc #$0020
    sta ScrollStepX+10
    sep #$20
    .a8
    ldx #$02
    ldy #$03
    jsr ScrollStepXHalf
    rep #$20
    .a16
    lda ScrollStepX+6
    clc
    adc #$0010
    sta ScrollStepX+12
    sep #$20
    .a8

; @original CameraParallaxAdvance 6F:A685
; WHAT IT DOES: Moves the parallax entries 1 to 6 along X by their steps.
; HOW: AdvanceScrollX for X 1 to 6, the last by a tail JMP.
; Entry: nothing. Exit: as AdvanceScrollX of entry 6, X 6.
CameraParallaxAdvance:
    .a8
    .i8
    ldx #$01
    CALL AdvanceScrollX
    inx
    CALL AdvanceScrollX
    inx
    CALL AdvanceScrollX
    inx
    CALL AdvanceScrollX
    inx
    CALL AdvanceScrollX
    inx
    JUMP AdvanceScrollX

; @original CameraMode00Set 6F:A69E
; WHAT IT DOES: Sets entry 0's column blocks and scroll Y, then camera mode 0.
; HOW: Two stores, then CameraMode00 by running into it.
; Entry: A the blocks a column, Y the scroll Y's low byte. Exit: as CameraMode00.
CameraMode00Set:
    .a8
    .i8
    sta ScrollColumnBlocks
    sty ScrollY

; @original CameraMode00 6F:A6A4
; WHAT IT DOES: Camera mode 0: entry 0 moves along X by its step, the map byte of its screen is kept, and the column
; it crosses is drawn.
; HOW: AdvanceScrollX of entry 0; ScreenMapAtEntry into CameraScreenByte; the tail JMP to ColumnDue with the step's
; sign in Y.
; Entry: nothing. Exit: as ColumnDue, X 0.
CameraMode00:
    .a8
    .i8
    ldx #$00
    CALL AdvanceScrollX
    jsr ScreenMapAtEntry
    sta CameraScreenByte
    jmp ColumnDue

; @original CameraMode01 6F:A6AF
; WHAT IT DOES: Camera modes 1 and $18: entry 0 moves along Y by its step, the map byte of its screen is kept, and
; the row it crosses is drawn.
; HOW: AdvanceScrollY of entry 0; ScreenMapAtEntry into CameraScreenByte; the tail JMP to RowDueAt with the step's
; sign in Y.
; Entry: nothing. Exit: as RowDueAt, X 0.
CameraMode01:
    .a8
    .i8
    ldx #$00
    CALL AdvanceScrollY
    jsr ScreenMapAtEntry
    sta CameraScreenByte
    JUMP RowDueAt

; @original CameraMode02 6F:A6BA
; WHAT IT DOES: Camera mode 2: entry 0 moves along X and along Y, the map byte of its screen is kept, and the column
; and then the row it crosses are drawn, each by the sign of its step.
; HOW: AdvanceScrollX, AdvanceScrollY, ScreenMapAtEntry into CameraScreenByte; the X step's sign (one 16-bit ASL and ROL: C the sign bit of the word) for ColumnDue, the Y step's for the tail JMP to RowDueAt.
; Entry: nothing. Exit: as RowDueAt, X 0.
CameraMode02:
    .a8
    .i8
    ldx #$00
    CALL AdvanceScrollX
    CALL AdvanceScrollY
    jsr ScreenMapAtEntry
    sta CameraScreenByte
    XDBL_F                      ; X doubled for the step words
    rep #$20
    .a16
    lda ScrollStepX,x
    asl a                       ; C the step's sign
    lda #$0000
    rol a
    sep #$20
    .a8
    XKEEP
    tay                         ; Y 1 for a negative step
    jsr ColumnDue
    XDBL_F
    rep #$20
    .a16
    lda ScrollStepY,x
    asl a
    lda #$0000
    rol a
    sep #$20
    .a8
    XKEEP
    tay
    JUMP RowDueAt

; @original ScreenMapAtEntry 6F:A6DA
; WHAT IT DOES: Reads the level map's byte for the screen layer entry X has reached.
; HOW: ScrollXHiScreen into zTemp00 as the column, ScrollYHiScreen as the row, then ScreenMapAt by running into it. The tail run into ScreenMapAt is a JUMP to it.
; Entry: X the entry. Exit: as ScreenMapAt: A the byte, N and Z from it, C 0, V 0. X and Y kept.
ScreenMapAtEntry:
    .a8
    .i8
    lda ScrollXHiScreen,x
    sta <zTemp00
    lda ScrollYHiScreen,x
    JUMP ScreenMapAt

; @original ColumnDueLeft 6F:A784
; WHAT IT DOES: For an entry moving left: when one less than its scroll X and one less than its band's have bit 5
; different, it crossed a column, which is drawn.
; HOW: The two values less one in zTemp09 and A, EOR, AND #$20; the BNE and BRA to DrawBlockColumn. As ColumnDue.
; Entry: X the entry, Y its index for DrawBlockColumn. Exit: not crossed: A 0, N 0, Z 1, X, Y, C and V kept; else as
; DrawBlockColumn.
ColumnDueLeft:
    .a8
    .i8
    XDBL_F                      ; X doubled for the words, kept on the stack
    lda ScrollBgx,x
    dec a
    sta <zTemp09
    lda ScrollX,x
    dec a
    eor <zTemp09
    and #$20
    XKEEP
    bne ColumnDueLeft_at0
    rts
ColumnDueLeft_at0:
    JUMP DrawBlockColumn

; @original ColumnDue 6F:A797
; WHAT IT DOES: Draws the column an entry has crossed, if it has: moving left (Y zero) as ColumnDueLeft; else when
; its scroll X and its band's differ in bit 5.
; HOW: TYA; EOR of the two, AND #$20; the BNE to DrawBlockColumn. The scroll words are reached with X doubled and put back (XDBL_F, XKEEP); DrawBlockColumn is another file's.
; Entry: X the entry, Y 0 moving left, 1 moving right. Exit: not crossed: A 0, N 0, Z 1, X, Y, C and V kept; else as
; DrawBlockColumn.
ColumnDue:
    .a8
    .i8
    tya
    beq ColumnDueLeft
    XDBL_F
    lda ScrollX,x
    eor ScrollBgx,x
    and #$20
    XKEEP
    bne ColumnDue_at0
    rts
ColumnDue_at0:
    JUMP DrawBlockColumn
